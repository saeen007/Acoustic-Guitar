/* SPDX-License-Identifier: MPL-2.0 */
#include "fx.h"
#include "guitar.h"
#include "plat.h"
#include "fastmath.h"

#define FTZ 1e-15f
#define N GT_TICK

/* the EQ: one knob, tilted about 700 Hz: warm to the left, bright and thin to the right, up to 9 dB each way */
static float eq_l, eq_r, eq_now;
static void eq_tick(float *l, float *r, float amt)
{
    uint32_t k;
    float to = (amt - 50.0f) * 0.02f, gh, gl, even;
    if (to == 0.0f && fm_fabsf(eq_now) < 0.002f) {
        eq_now = 0.0f;
        eq_l = l[N - 1u];                /* (near enough when it comes back: it comes back gliding from flat) */
        eq_r = r[N - 1u];
        return;
    }
    eq_now += (to - eq_now) * 0.03f;
    even = -3.5f * fm_fabsf(eq_now);     /* tone, not loudness */
    gh = fm_db2lin(9.0f * eq_now + even);
    gl = fm_db2lin(-9.0f * eq_now + even);
    for (k = 0; k < N; k++) {
        eq_l += (l[k] - eq_l) * 0.095f + FTZ;
        eq_r += (r[k] - eq_r) * 0.095f + FTZ;
        l[k] = gl * eq_l + gh * (l[k] - eq_l);
        r[k] = gl * eq_r + gh * (r[k] - eq_r);
    }
}

/* the chorus: two copies drifting in time, opposite ways, one a side */
#define CL 1024u
static float ch_buf[CL] PLAT_POOL;
static uint32_t ch_w;
static float ch_ph, ch_now, ch_z;
static void chorus_tick(float *l, float *r, float amt)
{
    uint32_t k;
    float to = amt * 0.01f, a, d[2], dd[2], next[2];
    static float at[2] = {520.0f, 520.0f};
    if (to == 0.0f && ch_now < 0.002f) {
        ch_now = 0.0f;
        return;
    }
    if (ch_now == 0.0f)
        for (k = 0; k < CL; k++)
            ch_buf[k] = 0.0f;
    ch_now += (to - ch_now) * 0.03f;
    ch_ph += 0.62f * (float)N / GT_FS;
    ch_ph -= ch_ph >= 1.0f ? 1.0f : 0.0f;
    a = fm_sin_turns(ch_ph) * (40.0f + 90.0f * ch_now);          /* 1 to 3 ms each way about 12 ms */
    next[0] = 530.0f + a;
    next[1] = 530.0f - a;
    for (k = 0; k < 2u; k++) {
        d[k] = at[k];
        dd[k] = (next[k] - at[k]) * (1.0f / (float)N);
        at[k] = next[k];
    }
    a = ch_now * 0.75f;
    for (k = 0; k < N; k++) {
        uint32_t i0 = (uint32_t)d[0], i1 = (uint32_t)d[1];
        float f0 = d[0] - (float)i0, f1 = d[1] - (float)i1, x = 0.5f * (l[k] + r[k]);
        ch_z += (x - ch_z) * 0.035f + FTZ;                       /* the bass stays where it is */
        ch_buf[ch_w & (CL - 1u)] = x - ch_z;
        l[k] += a * (ch_buf[(ch_w - i0) & (CL - 1u)] * (1.0f - f0) + ch_buf[(ch_w - i0 - 1u) & (CL - 1u)] * f0);
        r[k] += a * (ch_buf[(ch_w - i1) & (CL - 1u)] * (1.0f - f1) + ch_buf[(ch_w - i1 - 1u) & (CL - 1u)] * f1);
        ch_w++;
        d[0] += dd[0];
        d[1] += dd[1];
    }
}

/* the echo: a dotted eighth of the tempo, each repeat duller. Kept at half the rate in 16 bits */
#define EL 16384u
static int16_t ec_buf[EL] PLAT_POOL;
static uint32_t ec_w, ec_len, ec_tail;
static float ec_now, ec_gain, ec_z, ec_hp, ec_l;
static void echo_tick(float *l, float *r, float amt, uint32_t bpm)
{
    uint32_t k, want = (uint32_t)(0.5f * GT_FS * 45.0f / (float)(bpm ? bpm : 96u));
    float to = amt * 0.01f, fb, sg;
    while (want > EL - 8u)
        want /= 2u;                      /* (too slow for the memory: half the time) */
    if (to > 0.0f)
        ec_tail = 8u * 1378u;            /* once off, its repeats may take 8 s */
    else if (!ec_tail) {
        ec_now = 0.0f;
        return;
    } else if (--ec_tail == 0u) {
        for (k = 0; k < EL; k++)
            ec_buf[k] = 0;
        ec_z = ec_hp = ec_l = 0.0f;
        return;
    }
    if (!ec_len)
        ec_len = want;
    sg = want == ec_len ? 1.0f : 0.0f;   /* a new tempo: out, over, and in again */
    ec_gain += (sg - ec_gain) * 0.08f;
    if (!(want == ec_len) && ec_gain < 0.01f)
        ec_len = want;
    ec_now += (to - ec_now) * 0.03f;     /* what goes in: turned off, the repeats already going fade on */
    fb = 0.30f + 0.28f * to;
    for (k = 0; k < N; k += 2u) {
        float x = 0.25f * (l[k] + r[k] + l[k + 1u] + r[k + 1u]) * ec_now, b, y;
        b = (float)ec_buf[(ec_w - ec_len) & (EL - 1u)] * (1.0f / 16000.0f);
        ec_z += (b - ec_z) * 0.42f + FTZ;
        ec_hp += (ec_z - ec_hp) * 0.025f + FTZ;
        y = x + fb * (ec_z - ec_hp);
        ec_buf[ec_w & (EL - 1u)] = (int16_t)(fm_clampf(y, -2.0f, 2.0f) * 16000.0f);
        ec_w++;
        b *= ec_gain * 0.85f;
        l[k] += 0.5f * (ec_l + b);
        r[k] += 0.4f * (ec_l + b);
        l[k + 1u] += b;
        r[k + 1u] += 0.8f * b;
        ec_l = b;
    }
}

/* the hall: the input smeared by two all-passes, then four long crossed delays losing their tops */
static float hl[4][4096] PLAT_POOL, hd[2][512] PLAT_POOL;
static const uint16_t H_LEN[4] = {2243, 2749, 3251, 3847}, D_LEN[2] = {347, 487};
static float h_z[4], h_now, h_hp;
static uint32_t h_w, h_tail;
static void hall_tick(float *l, float *r, float amt)
{
    uint32_t k, i;
    float to = amt * 0.01f, g;
    if (to > 0.0f)
        h_tail = 5u * 1378u;
    else if (!h_tail) {
        h_now = 0.0f;
        return;
    } else if (--h_tail == 0u) {
        for (i = 0; i < 4u; i++) {
            h_z[i] = 0.0f;
            for (k = 0; k < 4096u; k++)
                hl[i][k] = 0.0f;
        }
        for (k = 0; k < 512u; k++)
            hd[0][k] = hd[1][k] = 0.0f;
        return;
    }
    h_now += (to - h_now) * 0.03f;
    g = 0.80f + 0.10f * to;              /* 2 s to 4 s */
    for (k = 0; k < N; k++) {
        float x = 0.5f * (l[k] + r[k]) * h_now, y[4], h;
        h_hp += (x - h_hp) * 0.022f + FTZ;                       /* no boom from the low strings */
        x -= h_hp;
        for (i = 0; i < 2u; i++) {
            float b = hd[i][(h_w - D_LEN[i]) & 511u], v = x - 0.6f * b + FTZ;
            hd[i][h_w & 511u] = v;
            x = b + 0.6f * v;
        }
        for (i = 0; i < 4u; i++) {
            y[i] = hl[i][(h_w - H_LEN[i]) & 4095u];
            h_z[i] += (y[i] - h_z[i]) * 0.40f;
        }
        h = 0.5f * (h_z[0] + h_z[1] + h_z[2] + h_z[3]);
        for (i = 0; i < 4u; i++)
            hl[i][h_w & 4095u] = (i & 1u ? -x : x) + g * (h_z[i] - h) + FTZ;
        h_w++;
        l[k] += 0.24f * (y[0] + y[2]);
        r[k] += 0.24f * (y[1] + y[3]);
    }
}

void fx_reset(void)
{
    uint32_t i, k;
    for (k = 0; k < EL; k++)
        ec_buf[k] = 0;
    for (k = 0; k < 4096u; k++)
        for (i = 0; i < 4u; i++)
            hl[i][k] = 0.0f;
    for (k = 0; k < 512u; k++)
        hd[0][k] = hd[1][k] = 0.0f;
    ec_tail = h_tail = ec_len = 0;
    ch_now = ec_now = h_now = eq_now = ec_z = ec_hp = ec_l = h_hp = 0.0f;
    h_z[0] = h_z[1] = h_z[2] = h_z[3] = 0.0f;
}

void fx_tick(float *l, float *r, const volatile uint8_t *amt, uint32_t bpm)
{
    eq_tick(l, r, (float)amt[FX_EQ]);
    chorus_tick(l, r, (float)amt[FX_CHORUS]);
    echo_tick(l, r, (float)amt[FX_ECHO], bpm);
    hall_tick(l, r, (float)amt[FX_HALL]);
}
