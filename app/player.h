/* SPDX-License-Identifier: MPL-2.0 */
/* The hands: chord shapes, strums, patterns, and which string plays a note. All of it runs in the audio interrupt;
 * the main loop only posts events (post). Included by app.c. */
enum { Q_MAJ, Q_MIN, Q_7, Q_MAJ7, Q_MIN7, Q_SUS4, Q_SUS2, Q_DIM, NQ };
static const char *const Q_NAME[NQ] = {"", "m", "7", "maj7", "m7", "sus4", "sus2", "dim"};
static const char *const PC_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

/* the frets, low E to high e, as guitarists finger them; x: not played; a, b: 10, 11 */
static const char SHAPE[NQ][12][7] = {
    {"x32010", "x46664", "xx0232", "x68886", "022100", "133211", "244322", "320003", "466544", "x02220", "x13331", "x24442"},
    {"x35543", "x46654", "xx0231", "x68876", "022000", "133111", "244222", "355333", "466444", "x02210", "x13321", "x24432"},
    {"x32310", "x46464", "xx0212", "x68686", "020100", "131211", "242322", "320001", "464544", "x02020", "x13131", "x21202"},
    {"x32000", "x46564", "xx0222", "x68786", "021100", "xx3210", "2x332x", "320002", "4x554x", "x02120", "x13231", "x24342"},
    {"x35343", "x46454", "xx0211", "x68676", "022030", "131111", "242222", "353333", "464444", "x02010", "x13121", "x20202"},
    {"x33011", "x46674", "xx0233", "x68896", "022200", "133311", "244422", "330013", "466644", "x02230", "x13341", "x24452"},
    {"x30033", "x46644", "xx0230", "x68866", "024400", "xx3011", "x9bb99", "300033", "xbddbb", "x02200", "x13311", "x24422"},
    {"x3454x", "x4565x", "xx0131", "xx1242", "xx2353", "xx3464", "xx4575", "xx5686", "xx6797", "x0121x", "x1232x", "x2343x"},
};
static int shape_fret(int q, int pc, int s)
{
    char c = SHAPE[q][pc][s];
    return c == 'x' ? -1 : c >= 'a' ? c - 'a' + 10 : c - '0';
}

/* patterns, a character a sixteenth: D d strum down (d softer), U u up, X the muted chuck, B the chord's bass string,
 * b its other bass string, 1..4 that string (1: high e); '.' nothing */
typedef struct { const char *name, *step; } pat_t;
static const pat_t PAT[] = {
    {"FOLK", "D...d.u...u.d.u."},
    {"BALLAD", "D...d...D.u.d.u."},
    {"ROCK", "D.d.D.d.D.d.D.d."},
    {"COUNTRY", "B...d.u.b...d.u."},
    {"WALTZ", "D...d...d..."},
    {"CHUCK", "D...X.u...u.X.u."},
    {"TRAVIS", "B...3.2.b.1.3.2."},
    {"ARPEGGIO", "B.3.2.3.1.3.2.3."},
    {"BASS+ARP", "B.3.2.1.b.3.2.1."},
};
#define NPAT ((int)(sizeof PAT / sizeof PAT[0]))

/* the drums' grooves: a bar of four beats, and one of three for a pattern in three. Kick x o (softer); snare x o, r the
 * side stick; hats x o, O open, shaker s i. swing: at least this much of it */
typedef struct { const char *name; uint8_t swing; const char *k4, *s4, *h4, *k3, *s3, *h3; } groove_t;
static const groove_t GROOVE[] = {
    {"OFF", 0, "", "", "", "", "", ""},
    {"SOFT", 0, "x.......x.o.....", "....r.......r...", "s.i.s.i.s.i.s.i.", "x...........", "....r...r...", "s.i.s.i.s.i."},
    {"POP", 0, "x.....x.x.......", "....x.......x...", "x.o.x.o.x.o.x.o.", "x.........o.", "....x...x...", "x.o.x.o.x.o."},
    {"ROCK", 0, "x.......x.x.....", "....x.......x...", "x.x.x.x.x.x.x.x.", "x.....x.....", "........x...", "x.x.x.x.x.x."},
    {"SHUFFLE", 100, "x.......x.....o.", "....x.......x...", "x.o.x.o.x.o.x.o.", "x.....o.....", "....x...x...", "x.o.x.o.x.o."},
    {"COUNTRY", 0, "x.......x.......", "o.oxo.oxo.oxo.ox", "", "x...........", "o.oxo.oxo.ox", ""},
    {"FUNK", 0, "x.x.......x..x..", "....x..o.o..x..o", "xoxoxoxoxoxoxoO.", "x.x.....x...", "....x..o.o..", "xoxoxoxoxoxo"},
};
#define NGROOVE ((int)(sizeof GROOVE / sizeof GROOVE[0]))

typedef struct {                         /* what the UI sets and the render reads: single bytes */
    volatile uint8_t capo, pattern, bpm, ring;
    volatile uint8_t click;              /* the metronome, 0 off .. 100 */
    volatile uint8_t groove, vol_drum, swing, fills;
    volatile uint8_t vol_chord, vol_note;    /* 0..100: strums and patterns; single strings and notes */
} hands_t;
static hands_t hands = {.bpm = 96, .vol_drum = 60, .vol_chord = 55, .vol_note = 90};
#define VOL_UNITY 63

/* the chord lists: what the guitar plays over and over while someone practises. The main loop changes one only while it
 * is not playing */
#define NLISTS 8
#define LIST_MAX 32
typedef struct { uint8_t root, qual, half; } step_t;             /* half: how long, in half bars, 1..16 */
typedef struct { uint8_t n, pattern, bpm, capo; step_t st[LIST_MAX]; } list_t;
typedef struct { uint32_t magic; uint8_t cur, click, rsv[2]; list_t l[NLISTS]; } lists_t;
static lists_t lists;

enum { HE_CHORD, HE_STRUM, HE_STRING, HE_NOTE, HE_OFF, HE_PRESS, HE_PLAY, HE_HUSH, HE_INTRO };
enum { ST_DOWN, ST_UP, ST_MUTE };
typedef struct { uint8_t t, a, b, c; } ev_t;
static ev_t evq[64];
static volatile uint32_t ev_w, ev_r;
static void post(uint32_t t, uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t w = ev_w;
    if (w - ev_r >= 64u)
        return;
    evq[w & 63u] = (ev_t){(uint8_t)t, (uint8_t)a, (uint8_t)b, (uint8_t)c};
    __asm__ volatile("" ::: "memory");
    ev_w = w + 1u;
}

static struct {
    int8_t fret[6];                      /* the chord shape now, -1 not played */
    int16_t held[6];                     /* the key or MIDI note holding a string, -1 none */
    int16_t out[6];                      /* the MIDI note sent for it, -1 none */
    uint16_t age[6];                     /* ticks since its pluck */
    uint8_t press[6];
    uint16_t picked[6];                  /* ticks since a hand picked this string on its own */
    uint8_t by_pattern;                  /* the pattern is plucking, not a hand */
    uint8_t chorded, playing, sustain;
    uint32_t step;
    uint8_t from_list;                   /* playing the list, not one chord */
    volatile uint8_t pos;                /* the list's chord now */
    volatile uint16_t left, count;       /* sixteenths left of it; of the count-in */
    uint32_t bar;                        /* bars played, for the drums' fills */
    uint8_t filled;                      /* the last bar ended in one */
    float clk_amp, clk_ph, clk_inc;      /* the click sounding now */
    float clock, lfo, wheel, hand;
    uint32_t rnd;
    int32_t intro;                       /* ticks into the start's phrase, -1 not playing */
} pl;

/* what the guitar plays by the fire: C with its D and G on top, picked, then a G let ring. ms, string, fret, velocity */
static const struct { uint16_t ms; uint8_t s, f, v; } INTRO[] = {
    {0, 1, 3, 84},     {300, 3, 0, 60},   {600, 4, 3, 72},   {900, 5, 3, 80},   {1200, 4, 3, 62},  {1500, 3, 0, 58},
    {1800, 0, 3, 88},  {2100, 3, 0, 60},  {2400, 5, 2, 80},  {2700, 5, 3, 76},
    {3150, 0, 3, 82},  {3180, 1, 2, 74},  {3210, 2, 0, 74},  {3240, 3, 0, 76},  {3272, 4, 3, 80},  {3306, 5, 3, 86},
};
#define NINTRO ((int)(sizeof INTRO / sizeof INTRO[0]))

static uint32_t pl_rand(uint32_t n) { pl.rnd = pl.rnd * 1664525u + 1013904223u; return (pl.rnd >> 16) % n; }

static void midi_off(int s)
{
    if (pl.out[s] >= 0)
        plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)pl.out[s] << 16, TO_USB);
    pl.out[s] = -1;
}
static void pluck(int s, int note, int vel, uint32_t wait, int mute, int send, int vol, int single)
{
    float g = (float)vol * 0.01f;
    vel = clamp(vel, 1, 127);
    midi_off(s);
    if (send && !mute) {
        plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)note << 16 | (uint32_t)vel << 24, TO_USB);
        pl.out[s] = (int16_t)note;
    }
    pl.age[s] = 0;
    pl.picked[s] = single ? 0 : 60000u;
    gt_vol(s, 2.5f * g * g, single);             /* 100: 8 dB over the plain model */
    gt_pluck(s, note, vel, wait, mute);
}
/* the pattern leaves a string alone for 0.35 s after a hand picks it: the note is heard, not strummed over */
static int spoken_for(int s) { return pl.by_pattern && pl.picked[s] < 480u; }
static int chord_note(int s) { return GT_OPEN[s] + hands.capo + pl.fret[s]; }

static void damp(int s, float t60)
{
    gt_damp(s, t60);
    midi_off(s);
    pl.held[s] = -1;
}
static void hush(float t60)
{
    int s;
    for (s = 0; s < 6; s++)
        damp(s, t60);
}

static void strum(int how, int vel)
{
    int s, k = 0, n = 0, first = 0, last = 5, list[6];
    uint32_t wait = 0, gap;
    if (how == ST_UP)                    /* an up strum rarely reaches the bass strings */
        first = 1 + (int)pl_rand(2);
    for (s = first; s <= last; s++)
        if ((pl.fret[s] >= 0 || how == ST_MUTE) && !spoken_for(s))
            list[n++] = s;
    if (!n)
        return;
    gap = 13u - (uint32_t)vel / 14u;     /* ticks between strings: 13 (9 ms) soft .. 4 (3 ms) hard */
    if (how != ST_DOWN)
        gap = gap * 3u / 4u;
    for (k = 0; k < n; k++) {
        int v;
        s = list[how == ST_UP ? n - 1 - k : k];
        v = vel - (how == ST_UP ? k * 5 : 0) + (int)pl_rand(13) - 6;
        pl.held[s] = -1;
        pluck(s, how == ST_MUTE ? GT_OPEN[s] + hands.capo + 2 : chord_note(s), v, wait, how == ST_MUTE, 1, hands.vol_chord, 0);
        wait += gap - 1u + pl_rand(3);
    }
}

/* the chord's bass string (which 0) or its other one: a string away, a real chord tone either way */
static int bass_string(int which)
{
    int s = 0;
    while (s < 5 && pl.fret[s] < 0)
        s++;
    if (which) {
        int t = s + 1 + (s == 0);        /* from the low E, the D string; from the A or D, the next */
        s = t < 6 && pl.fret[t] >= 0 ? t : s;
    }
    return s;
}

static void pat_step(char c)
{
    int v = 0, s = -1;
    switch (c) {
    case 'D': strum(ST_DOWN, 100 + (int)pl_rand(9)); return;
    case 'd': strum(ST_DOWN, 78 + (int)pl_rand(9)); return;
    case 'U': strum(ST_UP, 88 + (int)pl_rand(9)); return;
    case 'u': strum(ST_UP, 66 + (int)pl_rand(9)); return;
    case 'X': strum(ST_MUTE, 84 + (int)pl_rand(9)); return;
    case 'B': s = bass_string(0); v = 92; break;
    case 'b': s = bass_string(1); v = 82; break;
    case '1': case '2': case '3': case '4': s = 6 - (c - '0'); v = 74; break;
    default: return;
    }
    while (s > 0 && pl.fret[s] < 0)      /* a string this shape leaves out: the next one down */
        s--;
    if (pl.fret[s] >= 0 && !spoken_for(s)) {
        pl.held[s] = -1;
        pluck(s, chord_note(s), v + (int)pl_rand(11) - 5, pl_rand(4), 0, 1, hands.vol_chord, 0);
    }
}

static void chord(int pc, int q)
{
    int s;
    for (s = 0; s < 6; s++) {
        int f = shape_fret(q, pc, s);
        if (pl.chorded && f != pl.fret[s])
            damp(s, f < 0 ? 0.25f : 0.12f);   /* that finger moves; the strings it leaves alone ring on */
        pl.fret[s] = (int8_t)f;
    }
    pl.chorded = 1;
}

static void note_on(int note, int vel, int send)
{
    int s, best = -1;
    float low = 1e9f;
    int key = note;
    while (note < GT_OPEN[0])
        note += 12;
    while (note > GT_OPEN[5] + 24)
        note -= 12;
    for (s = 0; s < 6; s++) {
        int f = note - GT_OPEN[s];
        float c;
        if (f < 0 || f > 24)
            continue;
        c = fm_fabsf((float)f - pl.hand) + 0.35f * (float)f;
        if (f == 0)
            c = 1.0f;                    /* an open string is always in reach */
        if (f > 15 && s < 5)
            c += 20.0f;
        if (pl.held[s] >= 0)
            c += pl.held[s] == key ? -100.0f : 200.0f;
        else if (gt_level(s) > 0.02f)
            c += hands.ring ? 6.0f : 2.0f;   /* leave what still rings, if another string is near */
        if (c < low) {
            low = c;
            best = s;
        }
    }
    if (best < 0)
        return;
    if (note != GT_OPEN[best])
        pl.hand += ((float)(note - GT_OPEN[best]) - pl.hand) * 0.5f;
    pl.held[best] = (int16_t)key;
    pl.press[best] = 0;
    pluck(best, note, vel, 0, 0, send, hands.vol_note, 1);
}
static void note_off(int key)
{
    int s;
    for (s = 0; s < 6; s++)
        if (pl.held[s] == key) {
            pl.held[s] = -1;
            pl.press[s] = 0;
            if (!hands.ring && !pl.sustain)
                damp(s, 0.16f);
        }
}

static void midi_in(void)
{
    uint32_t pkt;
    while (plat_midi_in(&pkt, 0)) {
        uint32_t st = (pkt >> 8) & 0xF0u, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        int s;
        if (((pkt >> 8) & 0xFFu) >= 0xF0u)
            continue;
        if (st == 0x90u && d2)
            note_on((int)d1, (int)d2, 0);
        else if (st == 0x80u || st == 0x90u)
            note_off((int)d1);
        else if (st == 0xE0u)
            pl.wheel = ((float)(int32_t)(d2 << 7 | d1) - 8192.0f) * (200.0f / 8192.0f);
        else if (st == 0xB0u && d1 == 64u) {
            if (pl.sustain && d2 < 64u)
                for (s = 0; s < 6; s++)
                    if (pl.held[s] < 0)
                        damp(s, 0.16f);
            pl.sustain = d2 >= 64u;
        } else if (st == 0xB0u && (d1 == 120u || d1 == 123u))
            hush(0.1f);
    }
}

static void player_reset(void)
{
    int s;
    for (s = 0; s < 6; s++) {
        pl.held[s] = pl.out[s] = -1;
        pl.fret[s] = -1;
        pl.press[s] = 0;
        pl.picked[s] = 60000u;
    }
    pl.playing = pl.sustain = pl.chorded = 0;
    pl.intro = -1;
    pl.hand = 2.0f;
    pl.wheel = 0.0f;
    pl.rnd = 77u;
}

static void player_events(void)
{
    while (ev_r != ev_w) {
        ev_t e = evq[ev_r & 63u];
        int s;
        ev_r++;
        switch (e.t) {
        case HE_CHORD: chord(e.a, e.b); break;
        case HE_STRUM: strum(e.a, e.b); break;
        case HE_STRING:
            if (pl.fret[e.a] >= 0) {
                pl.held[e.a] = -1;
                pluck(e.a, chord_note(e.a), e.b, 0, 0, 1, hands.vol_note, 1);
            }
            break;
        case HE_NOTE: note_on(e.a, e.b, 1); break;
        case HE_OFF: note_off(e.a); break;
        case HE_PRESS:
            for (s = 0; s < 6; s++)
                if (pl.held[s] == e.a)
                    pl.press[s] = e.b;
            break;
        case HE_PLAY:
            pl.playing = e.a != 0;
            pl.from_list = e.a == 2u;
            pl.step = 0;
            pl.left = 0;
            pl.pos = 255;                /* (the next one is the first) */
            pl.count = 0;
            pl.bar = 0;
            pl.filled = 0;
            if (pl.from_list) {
                const char *p = PAT[hands.pattern].step;
                while (p[pl.count])
                    pl.count++;
            }
            pl.clock = 0.0f;
            break;
        case HE_HUSH: hush(0.12f); break;
        case HE_INTRO: pl.intro = e.a ? 0 : -1; break;
        default: break;
        }
    }
}

static void click(int accent, int vol)
{
    float g = (float)vol * 0.01f;
    pl.clk_amp = 0.55f * g * g * (accent ? 1.0f : 0.7f);
    pl.clk_ph = 0.0f;
    pl.clk_inc = (accent ? 1760.0f : 1320.0f) / GT_FS;
}

static char at_step(const char *p, uint32_t k)
{
    uint32_t i;
    for (i = 0; i < k && p[i]; i++)
        ;
    return p[i];
}
/* the drums' sixteenth k of a bar of n; every fourth bar ends in a fill, and an open hat marks what follows */
static void drum_step(uint32_t k, uint32_t n)
{
    const groove_t *g = &GROOVE[hands.groove < NGROOVE ? hands.groove : 0];
    int three = n == 12u, fill = hands.fills && (pl.bar & 3u) == 3u && k + 4u >= n, v = (int)pl_rand(11) - 5;
    char c;
    if (!hands.groove)
        return;
    c = at_step(three ? g->k3 : g->k4, k);
    if (c == 'x' || c == 'o')
        dr_hit(DR_KICK, (c == 'x' ? 112 : 84) + v);
    c = at_step(three ? g->s3 : g->s4, k);
    if (fill) {
        int up = (int)(k + 4u - n) * 9;
        dr_hit(hands.groove == 1u ? DR_STICK : DR_SNARE, 74 + up + v);
    } else if (c == 'x' || c == 'o')
        dr_hit(DR_SNARE, (c == 'x' ? 104 : 50) + v);
    else if (c == 'r')
        dr_hit(DR_STICK, 100 + v);
    c = at_step(three ? g->h3 : g->h4, k);
    if (k == 0 && pl.filled && hands.groove != 1u)
        c = 'O';
    if (c == 'x' || c == 'o')
        dr_hit(DR_HAT, (c == 'x' ? 96 : 66) + v);
    else if (c == 'O')
        dr_hit(DR_OPEN, 96 + v);
    else if (c == 's' || c == 'i')
        dr_hit(DR_SHAKER, (c == 's' ? 98 : 72) + v);
    if (k == 0)
        pl.filled = 0;
    if (fill)
        pl.filled = 1;
    if (k + 1u == n)
        pl.bar++;
}

/* a sixteenth of the list, a bar of n: the count-in, then its chords in turn, each from the pattern's start */
static void list_step(const char *p, uint32_t n)
{
    const list_t *l = &lists.l[lists.cur];
    if (!l->n) {
        pl.playing = 0;
        return;
    }
    if (pl.count) {
        if (!(pl.count & 3u))
            click(pl.count == n, hands.click > 60u ? hands.click : 60);
        pl.count--;
        return;
    }
    if (!pl.left) {
        const step_t *t;
        pl.pos = pl.pos == 255u || pl.pos + 1u >= l->n ? 0 : (uint8_t)(pl.pos + 1u);
        t = &l->st[pl.pos];
        chord(t->root, t->qual);
        pl.left = (uint16_t)(t->half * n / 2u);
        if (!pl.pos)
            pl.bar = 0;                  /* the fills keep to the list's own fours */
        pl.step = 0;
    }
    pl.step %= n;
    if (hands.click && !(pl.step & 3u))
        click(pl.step == 0, hands.click);
    drum_step(pl.step, n);
    pat_step(p[pl.step]);
    pl.step++;
    pl.left--;
}

static void player_tick(void)
{
    int s;
    pl.lfo += 5.4f * (float)GT_TICK / GT_FS;
    if (pl.lfo >= 1.0f)
        pl.lfo -= 1.0f;
    for (s = 0; s < 6; s++) {
        float p = pl.press[s] > 20u ? (float)(pl.press[s] - 20u) / 107.0f : 0.0f;
        gt_bend(s, pl.wheel + (p > 0.0f ? p * 32.0f * fm_sin_turns(pl.lfo) : 0.0f));
        if (pl.age[s] < 60000u)
            pl.age[s]++;
        if (pl.picked[s] < 60000u)
            pl.picked[s]++;
        if (pl.out[s] >= 0 && pl.held[s] < 0 && pl.age[s] > 300u && gt_level(s) < 0.002f)
            midi_off(s);
    }
    if (pl.intro >= 0) {
        for (s = 0; s < NINTRO; s++)
            if ((int32_t)((float)INTRO[s].ms * (0.001f * GT_FS / (float)GT_TICK)) == pl.intro)
                pluck(INTRO[s].s, GT_OPEN[INTRO[s].s] + INTRO[s].f, INTRO[s].v, 0, 0, 0, VOL_UNITY, 0);
        if (++pl.intro > 6000)
            pl.intro = -1;
    }
    if (pl.playing) {
        if (pl.clock <= 0.0f) {
            const char *p = PAT[hands.pattern].step;
            uint32_t n = 0, counting = pl.count;
            while (p[n])
                n++;
            pl.by_pattern = 1;
            if (pl.from_list)
                list_step(p, n);
            else {
                pl.step %= n;
                drum_step(pl.step, n);
                pat_step(p[pl.step]);
                pl.step++;
            }
            pl.by_pattern = 0;
            {   /* swung, the first half of each beat is the longer: at 100, two thirds of it */
                uint32_t sw = GROOVE[hands.groove < NGROOVE ? hands.groove : 0].swing, at = (pl.step + 3u) & 3u;
                float f = (float)(sw > hands.swing ? sw : hands.swing) * (1.0f / 300.0f);
                if (counting)
                    f = 0.0f;
                pl.clock += 15.0f * GT_FS / ((float)hands.bpm * (float)GT_TICK) * (at < 2u ? 1.0f + f : 1.0f - f);
            }
        }
        pl.clock -= 1.0f;
    }
}
