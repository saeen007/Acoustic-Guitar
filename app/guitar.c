/* SPDX-License-Identifier: MPL-2.0 */
/* Six strings, each a pair of digital waveguides (the string moves in two directions, which decay at different
 * rates and are a hair apart in pitch), struck by a shaped pluck, driving a bank of resonances for the body, then
 * a small room. After Karplus and Strong (1983), Jaffe and Smith (1983) and Valimaki et al. (1996). */
#include "guitar.h"
#include "plat.h"
#include "fastmath.h"

#define DL 1024u                         /* a power of two; the lowest note needs 602 */
#define DM (DL - 1u)
#define FTZ 1e-15f
#define TWO_PI 6.2831853f

const uint8_t GT_OPEN[GT_STRINGS] = {40, 45, 50, 55, 59, 64};
gt_params_t gt_p = {GT_JUMBO, 45, 55, 70, 25};

typedef struct {
    float len;                           /* the loop's delay now, samples */
    float g, a, z;                       /* its loss: gain and one-pole */
} pol_t;
typedef struct {
    pol_t pol[2];
    uint32_t w;
    float was;                           /* env as the finger landed for the next pluck */
    float env;                           /* peak follower */
    float bend, bend_now, tens;          /* cents: asked, gliding, and the pluck's own tension */
    float t0, t4;                        /* decay times (T60) at the bottom and at 4 kHz */
    uint8_t note, on, open;              /* open: ringing in sympathy only */
    /* a pluck that waits */
    uint8_t p_note, p_vel, p_mute, p_set;
    uint32_t p_wait;
    float p_gain;
    uint8_t p_over;
    int32_t fade;                        /* the finger's touch before a new pluck: ticks left */
    /* the pluck going into the string */
    uint32_t e_n, e_len, e_wide;
    float e_amp, e_lp, e_z1, e_z2, e_noise, e_click;
} str_t;
static str_t st[GT_STRINGS];
static float line[GT_STRINGS][2][DL] PLAT_POOL;
static uint32_t rnd = 0x1234567u;

/* decay in seconds: at the bottom, at 4 kHz; low E first */
static const float T0[2][6] = {{7.5f, 7.0f, 6.0f, 5.0f, 4.2f, 3.6f}, {4.6f, 4.2f, 3.6f, 2.8f, 2.3f, 2.0f}};
static const float T4[2][6] = {{1.30f, 1.30f, 1.20f, 1.10f, 1.30f, 1.20f}, {0.32f, 0.34f, 0.36f, 0.48f, 0.48f, 0.46f}};

/* ------------------------------------------------------------------ body --- */
/* resonances: Hz, Q, level left and right. The first are where a guitar's air and top resonate (about 100 and 200 Hz
 * on a big steel-string), the rest a denser field, as a real top has. */
#define NM 26
typedef struct { float f, q, l, r; } mode_t;
static const mode_t MODE[NM] = {
    {101, 16, .60f, .60f},  {196, 20, .62f, .56f},  {251, 24, .20f, .26f},  {368, 26, .34f, .28f},
    {427, 30, .24f, -.30f}, {512, 30, .26f, .22f},  {589, 32, -.24f, .26f}, {676, 34, .24f, .24f},
    {771, 34, .25f, -.20f}, {893, 34, -.22f, .24f}, {1012, 32, .24f, .22f}, {1163, 32, .22f, -.24f},
    {1322, 30, -.24f, .22f},{1489, 30, .24f, .22f}, {1702, 28, .22f, -.24f},{1934, 28, -.24f, -.20f},
    {2190, 26, .24f, .24f}, {2466, 26, .22f, -.22f},{2811, 24, -.22f, .22f},{3170, 24, .20f, .22f},
    {3620, 22, .18f, -.20f},{4090, 22, -.18f, .16f},{4650, 20, .15f, .15f}, {5300, 20, .13f, -.13f},
    {6100, 18, -.10f, .11f},{7100, 18, .08f, .08f}};
static struct { float b, a1, a2, y1, y2; } md[NM];
static float md_x1, md_x2, dir_z;
static float md_l[NM], md_r[NM], dir_g;
static uint8_t body_type = 255;

static void body_set(uint32_t type)
{
    /* a parlor is smaller: its resonances higher, less bass; a classical's top is lighter and duller */
    static const float SC[GT_NTYPES] = {1.0f, 1.21f, 1.05f}, LOW[GT_NTYPES] = {1.0f, .72f, 1.05f},
                       HIGH[GT_NTYPES] = {1.7f, 1.75f, 1.1f}, DIR[GT_NTYPES] = {.72f, .78f, .42f};
    uint32_t i;
    for (i = 0; i < NM; i++) {
        float f = MODE[i].f * SC[type], w = TWO_PI * f / GT_FS, rr = fm_expf(-w / (2.0f * MODE[i].q));
        float g = f < 300.0f ? LOW[type] : f > 1500.0f ? HIGH[type] : 1.0f;
        md[i].a1 = 2.0f * rr * fm_cosf(w);
        md[i].a2 = -rr * rr;
        md[i].b = (1.0f - rr * rr) * 0.5f;       /* 1 at the peak */
        md_l[i] = MODE[i].l * g;
        md_r[i] = MODE[i].r * g;
    }
    dir_g = DIR[type];
    body_type = (uint8_t)type;
}

/* ------------------------------------------------------------------ room --- */
static float rm[4][2048] PLAT_POOL;
static const uint16_t RM_LEN[4] = {1031, 1327, 1601, 1933};
static float rm_z[4], rm_now;
static uint32_t rm_w;

/* --------------------------------------------------------------- strings --- */
static float noise(void)
{
    rnd = rnd * 1664525u + 1013904223u;
    return (float)(int32_t)rnd * 4.6566129e-10f;
}
static float hz(float note) { return 440.0f * fm_exp2f((note - 69.0f) * (1.0f / 12.0f)); }

/* the loop's loss for decay times t0 (low) and t4 (4 kHz) at period n */
static void loss(pol_t *p, float n, float t0, float t4)
{
    const float c = 0.841930f;                   /* cos(2 pi 4000 / fs) */
    float g0 = fm_exp2f(-9.965784f * n / (GT_FS * t0)), g4 = fm_exp2f(-9.965784f * n / (GT_FS * t4));
    float r2 = g4 / g0, b, d, a;
    r2 *= r2;
    if (r2 > 0.99999f)
        r2 = 0.99999f;
    b = (1.0f - r2 * c) / (1.0f - r2);           /* a^2 - 2 b a + 1 = 0 */
    d = b * b - 1.0f;
    a = b - (d > 0.0f ? fm_sqrtf(d) : 0.0f);
    p->a = fm_clampf(a, 0.0f, 0.92f);
    p->g = g0;
}

static void string_set(str_t *s, float t0, float t4)
{
    float n = GT_FS / hz((float)s->note);
    s->t0 = t0;
    s->t4 = t4;
    loss(&s->pol[0], n, t0 * 0.62f, t4);         /* up and down: into the top, loud and shorter */
    loss(&s->pol[1], n, t0 * 1.25f, t4 * 1.15f); /* sideways: quieter, longer */
}

static void times(int i, int note, float *t0, float *t4)
{
    int ny = gt_p.type == GT_NYLON, fret = note - GT_OPEN[i];
    float sus = (float)gt_p.sustain, k, f = 1.0f - 0.022f * (float)clamp(fret, 0, 24);
    k = fm_exp2f((sus - 70.0f) * (sus < 70.0f ? 0.075f : 0.035f));    /* 70: natural; 0: about 1/38 */
    *t0 = fm_maxf(T0[ny][i] * f * k, 0.09f);
    *t4 = fm_maxf(T4[ny][i] * f * fm_minf(k, 1.0f), 0.02f);
}

void gt_reset(void)
{
    uint32_t i, k;
    for (i = 0; i < GT_STRINGS; i++) {
        str_t *s = &st[i];
        for (k = 0; k < DL; k++)
            line[i][0][k] = line[i][1][k] = 0.0f;
        s->pol[0].z = s->pol[1].z = 0.0f;
        s->on = s->p_set = 0;
        s->fade = 0;
        s->env = s->bend = s->bend_now = s->tens = 0.0f;
        s->e_n = s->e_len = 0;
        s->e_click = 0.0f;
        s->p_gain = 1.0f;
        s->p_over = 0;
        s->note = GT_OPEN[i];
    }
    for (i = 0; i < NM; i++)
        md[i].y1 = md[i].y2 = 0.0f;
    md_x1 = md_x2 = dir_z = 0.0f;
    for (i = 0; i < 4u; i++) {
        rm_z[i] = 0.0f;
        for (k = 0; k < 2048u; k++)
            rm[i][k] = 0.0f;
    }
}

void gt_pluck(int i, int note, int vel, uint32_t wait, int mute)
{
    str_t *s = &st[i];
    s->p_set = 0;
    s->p_note = (uint8_t)clamp(note, 38, 96);
    s->p_vel = (uint8_t)clamp(vel, 1, 127);
    s->p_mute = (uint8_t)mute;
    s->p_wait = wait;
    s->p_set = 1;
}

void gt_vol(int i, float gain, int over)
{
    st[i].p_gain = gain;
    st[i].p_over = (uint8_t)over;
}

void gt_damp(int i, float t60)
{
    str_t *s = &st[i];
    s->p_set = 0;
    if (s->on && t60 < s->t0)
        string_set(s, t60, fm_minf(s->t4, t60 * 0.5f));
}

void gt_bend(int i, float cents) { st[i].bend = cents; }
float gt_level(int i) { return fm_minf(st[i].env * 1.6f, 1.0f); }

/* the pluck itself: a string pulled aside at one point and let go gives the bridge a wide pulse, as wide as the
 * pluck's place on the string; the finger or pick rounds it off, more so when soft */
static void strike(int i)
{
    str_t *s = &st[i];
    float v = (float)s->p_vel / 127.0f, t0, t4, n, beta, fc;
    float tone = (float)gt_p.tone * 0.01f;
    int ny = gt_p.type == GT_NYLON;
    s->note = s->p_note;
    s->open = 0;
    times(i, s->note, &t0, &t4);
    if (s->p_mute) {
        t0 = 0.10f;
        t4 = 0.03f;
    }
    string_set(s, t0, t4);
    n = GT_FS / hz((float)s->note);
    beta = 0.045f + 0.0030f * (float)gt_p.pluck;             /* 1/22 .. about 1/3 of the string */
    beta *= 1.0f + 0.10f * noise();                          /* no two plucks land on the same place */
    s->e_len = (uint32_t)n;
    s->e_n = 0;
    s->e_wide = (uint32_t)(n * beta) + 1u;
    fc = (1000.0f + 7500.0f * tone * tone + 4200.0f * tone) * (0.40f + 0.95f * v) * (ny ? 0.50f : 1.0f);
    fc *= 1.0f + 0.12f * noise();
    s->e_lp = 1.0f - fm_expf(-TWO_PI * fc / GT_FS);
    s->e_z1 = s->e_z2 = 0.0f;
    s->e_amp = (0.14f + 0.86f * v * v) * 0.62f * (1.0f + 0.06f * noise()) * s->p_gain;
    if (s->p_over && s->on && !s->open && !s->p_mute)
        s->e_amp = fm_maxf(s->e_amp, fm_minf(s->was, 1.6f));
    s->e_noise = s->e_amp * (0.03f + 0.10f * tone);
    s->e_click = s->e_amp * (0.05f + 0.16f * tone) * (s->p_mute ? 2.2f : 1.0f);
    s->tens = ny ? 5.0f * v * v : 7.0f * v * v;              /* pulled tight, it starts a little sharp */
    s->bend_now = s->bend;
    s->pol[0].z = s->pol[1].z = 0.0f;
    s->was = 0.0f;
    if (!s->on)
        s->env = 0.0f;
    s->on = 1;
}

/* one tick of string i: its force on the bridge added to `out`, the pick's noise to `clk` */
static void string_tick(int i, float *out, float *clk, const float *symp, float *feed)
{
    str_t *s = &st[i];
    uint32_t k, w = s->w, pick = s->e_n < s->e_len;
    float n, f0, c[2][4], amp0 = 0.62f, amp1 = 0.38f, peak = 0.0f, fade = 1.0f, fstep = 0.0f, keep;
    int32_t at[2];
    float *d0 = line[i][0], *d1 = line[i][1];
    pol_t *p0 = &s->pol[0], *p1 = &s->pol[1];
    float z0 = p0->z, z1 = p1->z, a0 = p0->a, a1 = p1->a, g0, g1, n0, sy = s->open ? 0.0045f : 0.0f;

    s->bend_now += (s->bend - s->bend_now) * 0.05f;
    s->tens *= 0.9935f;                          /* gone in about 0.1 s */
    f0 = (float)s->note + (s->bend_now + s->tens) * 0.01f;
    n = GT_FS / hz(f0);
    n0 = n;
    for (k = 0; k < 2u; k++) {                   /* 4-point Lagrange around the delay, the loss filter's own taken off */
        float a = s->pol[k].a, w0 = TWO_PI / n0, dd, x;
        dd = n0 * (k ? 1.00022f : 0.99995f) - a * (1.0f - w0 * w0 * 0.25f) / (1.0f - a);
        at[k] = (int32_t)dd - 1;
        x = dd - (float)at[k];                   /* 1..2 */
        c[k][0] = -(x - 1.0f) * (x - 2.0f) * (x - 3.0f) * (1.0f / 6.0f);
        c[k][1] = x * (x - 2.0f) * (x - 3.0f) * 0.5f;
        c[k][2] = -x * (x - 1.0f) * (x - 3.0f) * 0.5f;
        c[k][3] = x * (x - 1.0f) * (x - 2.0f) * (1.0f / 6.0f);
    }
    if (s->fade > 0) {                           /* the finger lands on a ringing string before it plucks it */
        fade = (float)(s->fade - 1) * (1.0f / 3.0f);     /* 4, 3, 2: from 1 to 0, then the pluck */
        fstep = -1.0f / (3.0f * (float)GT_TICK);
    }
    keep = pick ? 0.0f : 1.0f;                   /* the old vibration goes while the new one comes in */
    g0 = p0->g * (1.0f - a0);
    g1 = p1->g * (1.0f - a1);
    for (k = 0; k < GT_TICK; k++) {
        uint32_t r0 = w - (uint32_t)at[0], r1 = w - (uint32_t)at[1];
        float x0 = c[0][0] * d0[r0 & DM] + c[0][1] * d0[(r0 - 1u) & DM] + c[0][2] * d0[(r0 - 2u) & DM]
                   + c[0][3] * d0[(r0 - 3u) & DM];
        float x1 = c[1][0] * d1[r1 & DM] + c[1][1] * d1[(r1 - 1u) & DM] + c[1][2] * d1[(r1 - 2u) & DM]
                   + c[1][3] * d1[(r1 - 3u) & DM];
        float e = 0.0f, y;
        if (pick) {
            if (s->e_n < s->e_len) {
                float wide = (float)s->e_wide / (float)s->e_len;
                e = (s->e_n < s->e_wide ? 1.0f - wide : -wide) * s->e_amp;
                if (s->e_n < 220u)
                    e += noise() * s->e_noise;
                s->e_n++;
            } else {
                keep = 1.0f;                     /* the loop is round: the string is free */
            }
            s->e_z1 += (e - s->e_z1) * s->e_lp;
            s->e_z2 += (s->e_z1 - s->e_z2) * s->e_lp;
            e = s->e_z2;
        }
        z0 = g0 * x0 * keep + a0 * z0 + FTZ;
        z1 = g1 * x1 * keep + a1 * z1 + FTZ;
        e += sy * symp[k];
        d0[w & DM] = z0 + e;
        d1[w & DM] = z1 + e;
        w++;
        y = (amp0 * (z0 + e) + amp1 * (z1 + e)) * fade;
        fade += fstep;
        out[k] += y;
        if (!s->open)
            feed[k] += y;
        y = fm_fabsf(y);
        if (y > peak)
            peak = y;
        if (s->e_click > 1e-5f) {                /* the pick's or nail's own tick, straight to the body */
            clk[k] += noise() * s->e_click;
            s->e_click *= 0.982f;
        }
    }
    s->w = w;
    p0->z = z0;
    p1->z = z1;
    s->env = peak > s->env ? peak : s->env + (peak - s->env) * 0.02f;
}

static void clear_line(int i)
{
    uint32_t k;
    for (k = 0; k < DL; k++)
        line[i][0][k] = line[i][1][k] = 0.0f;
    st[i].pol[0].z = st[i].pol[1].z = 0.0f;
    st[i].env = 0.0f;
}

void gt_tick(float *l, float *r)
{
    static float symp[GT_TICK];                  /* what the bridge did last tick: it stirs the open strings */
    float in[GT_TICK], clk[GT_TICK], feed[GT_TICK];
    uint32_t k, m;
    int i;
    if (body_type != gt_p.type)
        body_set(gt_p.type < GT_NTYPES ? gt_p.type : 0u);
    for (k = 0; k < GT_TICK; k++)
        in[k] = clk[k] = feed[k] = 0.0f;
    for (i = 0; i < GT_STRINGS; i++) {
        str_t *s = &st[i];
        if (s->p_set) {
            if (s->p_wait)
                s->p_wait--;
            else if (s->on && s->env > 0.003f && s->fade == 0) {
                s->fade = 4;                     /* 2 ms of finger first */
                s->was = s->env;
            } else if (s->fade <= 1) {
                s->fade = 0;
                s->p_set = 0;
                strike(i);
            } else
                s->fade--;
        } else
            s->fade = 0;
        if (s->on)
            string_tick(i, in, clk, symp, feed);
        if (s->on && !s->open && !s->p_set && s->e_n >= s->e_len && s->env < 0.00004f) {
            float t0, t4;                        /* died away: an open string again, free to ring along */
            clear_line(i);
            s->note = GT_OPEN[i];
            s->open = 1;
            s->bend = s->tens = 0.0f;
            times(i, s->note, &t0, &t4);
            string_set(s, t0, t4);
        }
    }
    for (k = 0; k < GT_TICK; k++)
        symp[k] = feed[k];

    {   /* the body: every resonance over the whole tick, then the string's own sound past it */
        float x[GT_TICK + 2u];
        x[0] = md_x2;
        x[1] = md_x1;
        for (k = 0; k < GT_TICK; k++) {
            x[k + 2u] = in[k] + clk[k];
            l[k] = r[k] = 0.0f;
        }
        for (m = 0; m < NM; m++) {
            float b = md[m].b, a1 = md[m].a1, a2 = md[m].a2, y1 = md[m].y1, y2 = md[m].y2, gl = md_l[m], gr = md_r[m];
            for (k = 0; k < GT_TICK; k++) {
                float y = b * (x[k + 2u] - x[k]) + a1 * y1 + a2 * y2 + FTZ;
                y2 = y1;
                y1 = y;
                l[k] += gl * y;
                r[k] += gr * y;
            }
            md[m].y1 = y1;
            md[m].y2 = y2;
        }
        md_x2 = x[GT_TICK];
        md_x1 = x[GT_TICK + 1u];
        for (k = 0; k < GT_TICK; k++) {          /* high-passed at ~350 Hz: a string alone moves little air */
            float y;
            dir_z += (x[k + 2u] - dir_z) * 0.049f;
            y = (x[k + 2u] - dir_z) * dir_g;
            l[k] += y;
            r[k] += y;
        }
    }
    {   /* the room: four crossed delays, their tops rolled off */
        float wet = (float)gt_p.room * 0.0042f;
        rm_now += (wet - rm_now) * 0.02f;
        for (k = 0; k < GT_TICK; k++) {
            float a = rm[0][(rm_w - RM_LEN[0]) & 2047u], b = rm[1][(rm_w - RM_LEN[1]) & 2047u],
                  c = rm[2][(rm_w - RM_LEN[2]) & 2047u], d = rm[3][(rm_w - RM_LEN[3]) & 2047u], h;
            rm_z[0] += (a - rm_z[0]) * 0.45f;
            rm_z[1] += (b - rm_z[1]) * 0.42f;
            rm_z[2] += (c - rm_z[2]) * 0.40f;
            rm_z[3] += (d - rm_z[3]) * 0.38f;
            h = 0.5f * (rm_z[0] + rm_z[1] + rm_z[2] + rm_z[3]);
            rm[0][rm_w & 2047u] = l[k] + 0.80f * (rm_z[0] - h) + FTZ;
            rm[1][rm_w & 2047u] = r[k] + 0.80f * (rm_z[1] - h) + FTZ;
            rm[2][rm_w & 2047u] = l[k] + 0.80f * (rm_z[2] - h) + FTZ;
            rm[3][rm_w & 2047u] = r[k] + 0.80f * (rm_z[3] - h) + FTZ;
            rm_w++;
            l[k] += (a + c * 0.8f) * rm_now;
            r[k] += (b + d * 0.8f) * rm_now;
        }
    }
}
