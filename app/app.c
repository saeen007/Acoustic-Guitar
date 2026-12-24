/* SPDX-License-Identifier: MPL-2.0 */
/* ACOUSTIC GUITAR for the M-VAVE FM-1: the panel and the screen. The sound is guitar.c, the hands player.h.
 * Part of the unity build, after the platform: gfx.c and announce.c are in scope. */
#include "fastmath.h"
#include "guitar.h"
#include "player.h"

#define SET_MAGIC 0x31544741u            /* "AGT1" */
enum { M_CHORD, M_NOTE };
typedef struct {
    uint32_t magic;
    gt_params_t snd;
    uint8_t mode, automatic, ring, capo, pattern, bpm, root;
    int8_t octave;
    uint8_t qual[12];                    /* each root's chord, by pitch class from C */
    uint8_t ver, vol_chord, vol_note;    /* ver 0: saved by 0.1, before the two volumes */
} settings_t;
static settings_t set;
static uint8_t set_dirty, intro_due;     /* unsaved changes; the camp fire not shown yet */

/* ----------------------------------------------------------------- audio --- */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float now, lim = 1.0f;        /* the volume and the limiter's gain, gliding */
    float l[GT_TICK], r[GT_TICK], gain = (float)master_q12 * (1.0f / 4096.0f);
    uint32_t i, k;
    float drive = gt_p.type == GT_NYLON ? 2.4f : 1.5f;
    midi_in();
    player_events();
    for (i = 0; i + GT_TICK <= n; i += GT_TICK) {
        player_tick();
        gt_tick(l, r);
        {   /* the limiter: this tick's peak is known before it sounds, so the gain is down in time */
            float pk = 0.0f, to, st;
            for (k = 0; k < GT_TICK; k++)
                pk = fm_maxf(pk, fm_maxf(fm_fabsf(l[k]), fm_fabsf(r[k])));
            pk *= drive;
            to = pk > 0.72f ? 0.72f / pk : 1.0f;
            to = to < lim ? to : lim + (to - lim) * 0.004f;      /* back up in about 0.2 s */
            st = (to - lim) / (float)GT_TICK;
            for (k = 0; k < GT_TICK; k++) {
                lim += st;
                l[k] *= lim;
                r[k] *= lim;
            }
        }
        for (k = 0; k < GT_TICK; k++) {
            float a = l[k] * drive, b = r[k] * drive;
            if (fm_fabsf(a) > 0.7f)              /* a hard strum's peaks, rounded */
                a = (a > 0.0f ? 0.7f : -0.7f) + 0.28f * fm_tanhf((a - (a > 0.0f ? 0.7f : -0.7f)) * 3.5714f);
            if (fm_fabsf(b) > 0.7f)
                b = (b > 0.0f ? 0.7f : -0.7f) + 0.28f * fm_tanhf((b - (b > 0.0f ? 0.7f : -0.7f)) * 3.5714f);
            now += (gain - now) * 0.004f;
            lr[2u * (i + k)] = (int32_t)(a * now * 8300000.0f);
            lr[2u * (i + k) + 1u] = (int32_t)(b * now * 8300000.0f);
        }
    }
}

void app_panic(void)
{
    gt_reset();
    player_reset();
}

/* -------------------------------------------------------------- settings --- */
static void settings_defaults(void)
{
    static const uint8_t Q[12] = {Q_MAJ, Q_MIN, Q_MAJ, Q_MAJ, Q_MIN, Q_MAJ, Q_MIN, Q_MAJ, Q_MIN, Q_MIN, Q_MAJ, Q_MIN};
    uint32_t i;
    set = (settings_t){.magic = SET_MAGIC, .snd = {GT_JUMBO, 45, 55, 70, 25}, .automatic = 1, .bpm = 96, .root = 7,
                       .ver = 1, .vol_chord = 55, .vol_note = 90};
    for (i = 0; i < 12u; i++)
        set.qual[i] = Q[i];
}
static int settings_ok(void)
{
    uint32_t i;
    for (i = 0; i < 12u; i++)
        if (set.qual[i] >= NQ)
            return 0;
    return set.magic == SET_MAGIC && set.snd.type < GT_NTYPES && set.snd.pluck <= 100u && set.snd.tone <= 100u
           && set.snd.sustain <= 100u && set.snd.room <= 100u && set.mode <= 1u && set.automatic <= 1u && set.ring <= 1u
           && set.capo <= 7u && set.pattern < NPAT && set.bpm >= 40u && set.bpm <= 220u && set.root < 12u
           && set.vol_chord <= 100u && set.vol_note <= 100u && set.octave >= -1 && set.octave <= 1;
}
static void settings_use(void)
{
    gt_p = set.snd;
    hands.capo = set.capo;
    hands.pattern = set.pattern;
    hands.bpm = set.bpm;
    hands.ring = set.ring;
    hands.vol_chord = set.vol_chord;
    hands.vol_note = set.vol_note;
}

void app_init(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || !settings_ok())
        settings_defaults();
    if (!set.ver) {
        set.ver = 1;
        set.vol_chord = 55;
        set.vol_note = 90;
    }
    player_reset();
    gt_reset();
    settings_use();
    intro_due = 1;
    post(HE_CHORD, set.root, set.qual[set.root], 0);
}

/* -------------------------------------------------------------------- UI --- */
#define C_WOOD RGB(84, 48, 28)
#define C_WOOD2 RGB(58, 32, 20)
#define C_FRET RGB(176, 164, 140)
#define C_STR RGB(226, 200, 150)
#define C_DOT RGB(255, 176, 72)
#define C_CREAM RGB(250, 236, 208)
#define C_MUTED RGB(150, 130, 108)

#include "scene.h"
#define INTRO_MS 5200u

static struct {
    char msg[2][24];
    uint32_t msg_until, keys, btn, drawn;
    uint8_t note_of[NKEYS], prs[NKEYS];  /* the note each held key plays (0: none) */
    uint8_t playing, cpu, redraw, moving;
    uint8_t mix;                         /* EDIT: K1 and K2 are the two volumes */
    uint32_t fresh, far, key_at[NKEYS];  /* keys pressed this pass; a remote's; when each was pressed */
    uint8_t touched;
    uint32_t lit;                        /* the keys lit now */
    uint8_t intro;                       /* the camp fire is on */
    uint32_t intro_at;
    int32_t step;                        /* the pattern's step on the screen */
} ui;
static const char *const TYPE_NAME[GT_NTYPES] = {"JUMBO", "PARLOR", "NYLON"};

static void cat(char *d, const char *s)
{
    while (*d)
        d++;
    while ((*d++ = *s++))
        ;
}
static void cat_int(char *d, int v)
{
    char t[8];
    int n = 7;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    t[7] = 0;
    do
        t[--n] = (char)('0' + u % 10u);
    while ((u /= 10u) && n > 1);
    if (v < 0)
        t[--n] = '-';
    cat(d, t + n);
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {
        char t[50] = "";
        cat(t, ui.msg[0]);
        cat(t, " ");
        cat(t, ui.msg[1]);
        ann_say(t, 0, ANN_NOW);
    }
}
static void say_int(const char *a, int v)
{
    char t[10] = "";
    cat_int(t, v);
    app_say(a, t);
}
static void chord_name(char *t)
{
    t[0] = 0;
    cat(t, PC_NAME[set.root]);
    cat(t, Q_NAME[set.qual[set.root]]);
}
static void chord_post(void)
{
    char t[12];
    post(HE_CHORD, set.root, set.qual[set.root], 0);
    ui.redraw = 1;
    if (ann_on()) {
        chord_name(t);
        ann_say(t, 0, ANN_NOW);
    }
}

/* CHORD mode: the lower octave picks the chord (F3 to E4: F to E); above it the white keys are the six strings, then
 * strum down, strum up and the muted chuck, and the black keys the chord's kind */
#define K_MUTE 26u
static const uint8_t STR_KEY[6] = {12, 14, 16, 18, 19, 21};
static const uint8_t Q_KEY[6] = {13, 15, 17, 20, 22, 25};    /* m 7 maj7 m7 sus4 sus2; again: major */

static void chord_key(uint32_t k, uint32_t v)
{
    uint32_t i;
    if (k < 12u) {
        set.root = (uint8_t)((k + 5u) % 12u);
        chord_post();
        if (set.automatic && !ui.playing)
            post(HE_STRUM, ST_DOWN, v, 0);
        return;
    }
    for (i = 0; i < 6u; i++) {
        if (k == STR_KEY[i])
            post(HE_STRING, i, v, 0);
        if (k == Q_KEY[i]) {
            uint8_t *q = &set.qual[set.root];
            *q = *q == i + 1u ? Q_MAJ : (uint8_t)(i + 1u);
            set_dirty = 1;
            chord_post();
            if (set.automatic && !ui.playing)
                post(HE_STRUM, ST_DOWN, v, 0);
        }
    }
    if (k == 23u)
        post(HE_STRUM, ST_DOWN, v, 0);
    else if (k == 24u)
        post(HE_STRUM, ST_UP, v, 0);
    else if (k == K_MUTE)
        post(HE_STRUM, ST_MUTE, v, 0);
}

static void step_u8(uint8_t *p, int d, int lo, int hi, const char *name)
{
    int v = clamp(*p + d, lo, hi);
    if (v != *p)
        set_dirty = 1;
    *p = (uint8_t)v;
    if (name)
        say_int(name, v);
}

static void button(uint32_t k)
{
    int v;
    switch (k) {
    case B_SEL:
        set.mode ^= 1u;
        set_dirty = 1;
        app_say("MODE", set.mode == M_CHORD ? "CHORDS" : "NOTES");
        break;
    case B_PLAY:
        ui.playing ^= 1u;
        post(HE_PLAY, ui.playing, 0, 0);
        app_say(ui.playing ? "PLAY" : "STOP", PAT[set.pattern].name);
        break;
    case B_ARP:
        set.automatic ^= 1u;
        set_dirty = 1;
        app_say("CHORD KEYS", set.automatic ? "STRUM" : "SILENT");
        break;
    case B_ENV:
        set.ring ^= 1u;
        set_dirty = 1;
        app_say("NOTES", set.ring ? "RING ON" : "STOP");
        break;
    case B_EDIT:
        ui.mix ^= 1u;
        app_say("KNOBS", ui.mix ? "VOLUMES" : "SOUND");
        break;
    case B_HOME:
        ui.playing = 0;
        post(HE_PLAY, 0, 0, 0);
        post(HE_HUSH, 0, 0, 0);
        app_say("STRINGS", "DAMPED");
        break;
    case B_GLO:
        ui.cpu ^= 1u;
        ui.redraw = 1;
        break;
    case B_SAVE:
        if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
            set_dirty = 0;
            app_say("SAVED", "");
        } else
            app_say("SAVE", "FAILED");
        break;
    case B_OCTDN: case B_OCTUP:
        v = k == B_OCTUP ? 1 : -1;
        if (set.mode == M_CHORD)
            step_u8(&set.capo, v, 0, 7, "CAPO");
        else {
            v = clamp(set.octave + v, -1, 1);
            set_dirty |= v != set.octave;
            set.octave = (int8_t)v;
            say_int("OCTAVE", v);
        }
        break;
    default: break;
    }
}

static void turn(int k, int e)
{
    switch (k) {
    case EN_SELECT: step_u8(&set.bpm, e, 40, 220, "TEMPO"); break;
    case EN_ALGO:
        step_u8(&set.snd.type, e, 0, GT_NTYPES - 1, 0);
        app_say("GUITAR", TYPE_NAME[set.snd.type]);
        break;
    case EN_PRESET:
        step_u8(&set.pattern, e, 0, NPAT - 1, 0);
        app_say("PATTERN", PAT[set.pattern].name);
        break;
    case EN_K1:
        if (ui.mix) {
            step_u8(&set.vol_chord, 2 * e, 0, 100, "CHORD VOL");
            break;
        }
        step_u8(&set.snd.pluck, 2 * e, 0, 100, "PLUCK AT"); break;
    case EN_K2:
        if (ui.mix) {
            step_u8(&set.vol_note, 2 * e, 0, 100, "NOTE VOL");
            break;
        }
        step_u8(&set.snd.tone, 2 * e, 0, 100, "TONE"); break;
    case EN_K3: step_u8(&set.snd.sustain, 2 * e, 0, 100, "SUSTAIN"); break;
    case EN_K4: step_u8(&set.snd.room, 2 * e, 0, 100, "ROOM"); break;
    default: break;
    }
}

static void key_down(uint32_t k, uint32_t v)
{
    uint32_t now = plat_ms();
    if (ui.intro)
        post(HE_INTRO, 0, 0, 0);         /* before what was pressed plays */
    ui.fresh |= 1u << k;
    if ((ui.keys >> k & 1u) && now - ui.key_at[k] < 45u)
        return;                          /* the contact bounced: one press */
    ui.key_at[k] = now;
    ui.prs[k] = 0;
    if (ui.note_of[k])
        post(HE_OFF, ui.note_of[k], 0, 0);
    ui.note_of[k] = 0;
    if (set.mode == M_CHORD)
        chord_key(k, v);
    else {
        ui.note_of[k] = (uint8_t)(53 + (int)k + 12 * set.octave);
        post(HE_NOTE, ui.note_of[k], v, 0);
    }
}
static void key_up(uint32_t k)
{
    if (ui.note_of[k])                   /* the note it started, whatever the mode or octave now */
        post(HE_OFF, ui.note_of[k], 0, 0);
    ui.note_of[k] = 0;
}

/* Every press and release, in order. The sensed keys come as events, queued by the scan: a key let go and pressed
 * again while the screen was being drawn is two notes, where reading what is held would see nothing change. The top
 * row has no queue, so this is called between the pieces of a drawing too. */
static void keys_poll(void)
{
    touch_ev_t e;
    uint32_t k, now_held = plat_keys(), far = plat_remote_keys();
    while (touch_take(&e)) {
        if (e.type == TOUCH_PRESS) {
            key_down(e.key, e.vel);
            ui.keys |= 1u << e.key;
        } else if (ui.keys >> e.key & 1u) {
            key_up(e.key);
            ui.keys &= ~(1u << e.key);
        }
    }
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k, was = ui.keys & bit, on;
        if (touch_sensed(k)) {           /* (a remote's or the mirror's key has no event) */
            on = far & bit;
            if (on == (ui.far & bit))
                continue;
        } else
            on = now_held & bit;
        if (on && !was) {
            uint32_t v = touch_sensed(k) ? 90u : touch_vel(k);
            key_down(k, v ? v : 90u);
            ui.keys |= bit;
        } else if (!on && was) {
            key_up(k);
            ui.keys &= ~bit;
        }
    }
    ui.far = far;
    touch_update();
    for (k = 0; k < NKEYS; k++)
        if ((ui.keys >> k & 1u) && ui.note_of[k] && touch_pressure(k) != ui.prs[k]) {
            ui.prs[k] = touch_pressure(k);
            post(HE_PRESS, ui.note_of[k], ui.prs[k], 0);
        }
}

static void input(void)
{
    uint32_t btn = plat_buttons(), k, lit, dim = 0, before = ui.keys;
    int32_t e;
    ui.fresh = 0;
    if (ui.intro && (btn & ~ui.btn))
        post(HE_INTRO, 0, 0, 0);
    keys_poll();
    for (k = 0; k < NB; k++)
        if ((btn >> k & 1u) && !(ui.btn >> k & 1u))
            button(k);
    for (k = 0; k < NE; k++)
        if ((e = plat_enc((int)k)) != 0)
            turn((int)k, e);
    settings_use();
    if (before != ui.keys || ui.fresh || btn != ui.btn)
        ui.redraw = 1;
    if (ui.fresh)
        ui.touched = 1;
    ui.btn = btn;
    lit = ui.keys;
    if (set.mode == M_CHORD) {
        lit |= 1u << ((set.root + 7u) % 12u);
        if (set.qual[set.root])
            lit |= 1u << Q_KEY[set.qual[set.root] - 1u];
        for (k = 0; k < 6u; k++)         /* the strings this chord uses; the others make no sound and stay dark */
            if (shape_fret(set.qual[set.root], set.root, (int)k) >= 0)
                lit |= 1u << STR_KEY[k];
        dim |= 1u << 23 | 1u << 24 | 1u << K_MUTE;
    }
    ui.lit = lit;
    plat_lights(btn | (ui.mix ? 1u << B_EDIT : 0u) | (set_dirty ? 1u << B_SAVE : 0u) | (ui.playing ? LED_PLAY_GREEN : 0u)
                    | (set.mode == M_CHORD && set.automatic ? 1u << B_ARP : 0u)
                    | (set.mode == M_NOTE && set.ring ? 1u << B_ENV : 0u),
                lit, 1u << B_SEL | 1u << B_PLAY | 1u << B_ARP | 1u << B_ENV | 1u << B_HOME | 1u << B_SAVE | 1u << B_EDIT | 1u << B_OCTDN
                    | 1u << B_OCTUP, dim & ~lit, 1);
}
void app_input_only(void) { input(); }

static void disc(int x, int y, int r, uint16_t c)
{
    int i;
    for (i = -r; i <= r; i++) {
        int w = 0;
        while ((w + 1) * (w + 1) + i * i <= r * r + r / 2)
            w++;
        cv_rect(x - w, y + i, 2 * w + 1, 1, c);
    }
}

#define NX 26                            /* the nut */
#define FW 41                            /* a fret's width */
#define SY(s) (104 - (s) * 17)           /* string s on the canvas: high e at the top, as in tab */
static void draw_neck(void)              /* the canvas from screen row 62: 240 x 118 */
{
    int s, f, base = 0, lo = 99, hi = 0, fr[6];
    static uint8_t flip;
    char t[8];
    flip ^= 1u;
    for (s = 0; s < 6; s++) {
        float lev = gt_level(s);
        fr[s] = set.mode == M_CHORD ? shape_fret(set.qual[set.root], set.root, s) : -1;
        if (set.mode == M_NOTE && pl.held[s] >= 0 && lev > 0.002f) {
            int n = pl.held[s];
            while (n < GT_OPEN[0]) n += 12;
            while (n > GT_OPEN[5] + 24) n -= 12;
            fr[s] = n - GT_OPEN[s];
        }
        if (fr[s] > 0) {
            lo = fr[s] < lo ? fr[s] : lo;
            hi = fr[s] > hi ? fr[s] : hi;
        }
    }
    if (hi > 5)
        base = lo - 1;
    cv_begin(240, 118, C_BLACK);
    cv_rect(NX, 10, 240 - NX, 103, C_WOOD);
    for (f = 0; f <= 5; f++)
        cv_rect(NX + f * FW, 10, f == 0 && !base ? 4 : 2, 103, f == 0 && !base ? C_CREAM : C_FRET);
    for (f = 1; f <= 5; f++) {           /* the neck's inlays, where a guitar has them */
        int g = (f + base) % 12;
        if (g == 3 || g == 5 || g == 7 || g == 9)
            disc(NX + f * FW - FW / 2, 61, 4, C_WOOD2);
        else if (g == 0) {
            disc(NX + f * FW - FW / 2, 45, 4, C_WOOD2);
            disc(NX + f * FW - FW / 2, 78, 4, C_WOOD2);
        }
    }
    ui.moving = 0;
    for (s = 0; s < 6; s++) {
        float lev = gt_level(s);
        int y = SY(s), x, from = fr[s] > base ? NX + (fr[s] - base) * FW - FW / 2 : NX, amp = (int)(lev * 14.0f + 0.7f);
        uint16_t c = fr[s] < 0 && lev < 0.004f ? C_MUTED : C_STR;
        amp = amp > 6 ? 6 : amp;
        if (amp)
            ui.moving = 1;
        cv_rect(NX, y, from - NX, s < 3 ? 2 : 1, c);
        for (x = from; x < 240; x += 4) {    /* swinging between the finger and the bridge, off the right edge */
            float ph = (float)(x - from) / (float)(300 - from);
            int dy = (int)((float)amp * fm_sinf(3.14159f * ph) + 0.5f);
            cv_rect(x, y + (flip ^ (s & 1) ? dy : -dy), 4, s < 3 ? 2 : 1, c);
        }
        if (fr[s] < 0 && set.mode == M_CHORD)
            cv_text(9, y - 7, &FONT_XS, "x", C_MUTED);
        else if (fr[s] == 0)
            disc(13, y, 4, C_DOT);
        else if (fr[s] > base && fr[s] - base <= 5)
            disc(from, y, 7, C_DOT);
    }
    if (base) {
        t[0] = 0;
        cat_int(t, base + 1);
        cat(t, "fr");
        cv_text(NX + FW / 2 - text_w(&FONT_XS, t) / 2, -3, &FONT_XS, t, C_CREAM);
    }
    cv_blit(0, 62);
}

/* the pattern, a mark a sixteenth: arrows for strums (the way the hand goes), x a chuck, a dot a picked string; the one
 * playing now lit */
static void draw_steps(void)
{
    const char *p = PAT[set.pattern].step;
    int i, k;
    cv_begin(240, 14, C_BLACK);
    for (i = 0; p[i] && set.mode == M_CHORD; i++) {
        int x = 15 + i * 14;
        char c = p[i];
        uint16_t col = ui.playing && i == ui.step ? C_WHITE : c == 'D' || c == 'U' || c == 'B' ? C_DOT : C_MUTED;
        if (c == '.')
            cv_rect(x - 1, 6, 2, 2, ui.playing && i == ui.step ? C_WHITE : C_WOOD2);
        else if (c == 'D' || c == 'd' || c == 'U' || c == 'u')
            for (k = 0; k < 5; k++)
                cv_rect(x - 4 + k, c == 'D' || c == 'd' ? 3 + 2 * k : 10 - 2 * k, 9 - 2 * k, 2, col);
        else if (c == 'X') {
            cv_line(x - 4, 2, x + 4, 10, col);
            cv_line(x - 4, 10, x + 4, 2, col);
            cv_line(x - 3, 2, x + 5, 10, col);
            cv_line(x - 3, 10, x + 5, 2, col);
        } else
            disc(x, 6, 3, col);
    }
    cv_blit(0, 226);
}

static void draw(void)
{
    char t[32] = "";
    int i, x;
    uint32_t now = plat_ms();
    static const char *const KN[4] = {"PLUCK", "TONE", "SUSTAIN", "ROOM"};
    static const char *const MN[2] = {"CHORDS", "NOTES"};
    const uint8_t kv[4] = {ui.mix ? set.vol_chord : set.snd.pluck, ui.mix ? set.vol_note : set.snd.tone, set.snd.sustain, set.snd.room};
    cv_begin(240, 62, C_BLACK);
    x = cv_text(8, 3, &FONT_XS, TYPE_NAME[set.snd.type], C_DOT);
    if (set.capo && set.mode == M_CHORD) {
        cat(t, "CAPO ");
        cat_int(t, set.capo);
        cv_text(x + 12, 3, &FONT_XS, t, C_CREAM);
    }
    t[0] = 0;
    if (ui.cpu) {
        cat(t, "CPU ");
        cat_int(t, (int)plat_cpu_pct());
        cat(t, "%");
    } else
        cat(t, set.mode == M_CHORD ? "CHORDS" : "NOTES");
    cv_text(232 - text_w(&FONT_XS, t), 3, &FONT_XS, t, C_MUTED);
    if (now < ui.msg_until) {
        x = cv_text(8, 28, &FONT_B, ui.msg[0], C_CREAM);
        cv_text(x + 8, 28, &FONT_B, ui.msg[1], C_DOT);
    } else {
        t[0] = 0;
        if (set.mode == M_CHORD) {
            chord_name(t);
            cv_text(8, 21, &FONT_L, t, C_CREAM);
            if (ui.playing) {
                t[0] = 0;
                cat(t, PAT[set.pattern].name);
                cv_text(232 - text_w(&FONT_XS, t), 24, &FONT_XS, t, C_DOT);
                t[0] = 0;
                cat_int(t, set.bpm);
                cat(t, " BPM");
                cv_text(232 - text_w(&FONT_XS, t), 40, &FONT_XS, t, C_MUTED);
            }
        } else {
            for (i = 0, x = 8; i < 6; i++)
                if (pl.held[i] >= 0 && x < 190) {
                    t[0] = 0;
                    cat(t, PC_NAME[pl.held[i] % 12]);
                    cat_int(t, pl.held[i] / 12 - 1);
                    x = cv_text(x, 21, &FONT_L, t, C_CREAM) + 10;
                }
            if (x == 8)
                cv_text(8, 28, &FONT_B, "PLAY A NOTE", C_MUTED);
        }
    }
    cv_blit(0, 0);
    keys_poll();
    draw_neck();
    keys_poll();
    cv_begin(240, 46, C_BLACK);
    for (i = 0; i < 4; i++) {
        x = 8 + i * 58;
        cv_text(x, 2, &FONT_XS, ui.mix && i < 2 ? MN[i] : KN[i], ui.mix && i < 2 ? C_CREAM : C_MUTED);
        cv_rect(x, 19, 50, 5, C_WOOD2);
        cv_rect(x, 19, (50 * kv[i] + 50) / 100, 5, C_DOT);
    }
    t[0] = 0;
    if (set.mode == M_CHORD) {
        cat(t, PAT[set.pattern].name);
        cat(t, "  ");
        cat_int(t, set.bpm);
        cat(t, " BPM");
    } else {
        cat(t, "OCTAVE ");
        cat_int(t, set.octave);
        cat(t, set.ring ? "   RING ON" : "");
    }
    cv_text(8, 27, &FONT_XS, t, C_CREAM);
    t[0] = 0;
    cat(t, "VOL ");
    cat_int(t, (int)(plat_master() * 100u / 4096u));
    cv_text(232 - text_w(&FONT_XS, t), 27, &FONT_XS, t, C_MUTED);
    cv_blit(0, 180);
    draw_steps();
}

void app_splash(void) { scene_all(0.0f); }

void app_ui_init(void)
{
    touch_on(1);
    ui.redraw = 1;
    if (intro_due) {                /* once a power-on: this is also called to show the screen again */
        intro_due = 0;
        ui.intro = 1;
        ui.touched = 0;
        ui.msg_until = 0;
        scene_all(0.0f);
        ui.intro_at = ui.drawn = plat_ms();
        post(HE_INTRO, 1, 0, 0);
        return;
    }
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

/* the fire burns until its time is up, or anything is touched: that key or knob does its work at once */
static int intro(uint32_t now)
{
    int touched = ui.touched || ui.btn || ui.msg_until;
    if (!ui.intro)
        return 0;
    if (touched || now - ui.intro_at >= INTRO_MS) {
        ui.intro = 0;
        ui.redraw = 1;
        return 0;
    }
    if (now - ui.drawn >= 60u) {
        ui.drawn = now;
        scene_fire((float)(now - ui.intro_at) * 0.001f);
    }
    return 1;
}

void app_frame(void)
{
    static uint32_t last_pct, last_cpu;
    uint32_t now = plat_ms(), pct = plat_master() * 100u / 4096u;
    int s;
    input();
    if (ann_on() && ann_where()) {
        char t[48] = APP_NAME ". ", c[12];
        chord_name(c);
        cat(t, set.mode == M_CHORD ? "CHORDS. " : "NOTES. ");
        cat(t, set.mode == M_CHORD ? c : "");
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(now);
    if (intro(now))
        return;
    if (pct != last_pct || (ui.msg_until && now >= ui.msg_until) || (ui.cpu && now - last_cpu > 500u)) {
        last_pct = pct;
        last_cpu = now;
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        ui.redraw = 1;
    }
    s = pl.playing && pl.step ? (int)pl.step - 1 : -1;
    if (s != ui.step) {
        ui.step = s;
        if (!ui.redraw)
            draw_steps();
    }
    if (ui.redraw) {
        ui.redraw = 0;
        draw();
        ui.drawn = now;
        return;
    }
    for (s = 0; s < 6 && !ui.moving; s++)
        ui.moving = gt_level(s) > 0.022f;
    if (ui.moving && now - ui.drawn >= 50u) {    /* the strings swing: the neck alone, 20 times a second */
        ui.drawn = now;
        draw_neck();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    int s, n = 0;
    if (!strcmp(what, "root")) *got = set.root;
    else if (!strcmp(what, "qual")) *got = set.qual[set.root];
    else if (!strcmp(what, "mode")) *got = set.mode;
    else if (!strcmp(what, "capo")) *got = set.capo;
    else if (!strcmp(what, "dirty")) *got = set_dirty;
    else if (!strcmp(what, "playing")) *got = pl.playing;
    else if (!strcmp(what, "volc")) *got = set.vol_chord;
    else if (!strcmp(what, "voln")) *got = set.vol_note;
    else if (!strcmp(what, "strings_lit")) {   /* a bit a string, low E first */
        for (s = 0; s < 6; s++) n |= (int)(ui.lit >> STR_KEY[s] & 1u) << s;
        *got = n;
    } else if (!strcmp(what, "pattern")) *got = set.pattern;
    else if (!strcmp(what, "tone")) *got = set.snd.tone;
    else if (!strcmp(what, "ringing")) {     /* strings that sound */
        for (s = 0; s < 6; s++) n += gt_level(s) > 0.03f;   /* (open strings hum along below that) */
        *got = n;
    } else if (!strcmp(what, "owed")) {      /* MIDI notes sent and not ended */
        for (s = 0; s < 6; s++) n += pl.out[s] >= 0;
        *got = n;
    } else if (!strncmp(what, "note", 4)) *got = pl.out[atoi(what + 4) % 6];
    else return 0;
    return 1;
}
#endif
