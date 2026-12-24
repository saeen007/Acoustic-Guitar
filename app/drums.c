/* SPDX-License-Identifier: MPL-2.0 */
#include "drums.h"
#include "guitar.h"
#include "plat.h"
#include "fastmath.h"

#define N GT_TICK
#define W(hz) ((hz) * 6.2831853f / GT_FS)
static struct {
    float a[NDR];                        /* each voice's level now, 0 silent */
    float kph, kf, kclk;                 /* the kick's phase, pitch and beater */
    float s1, s2, sn, slp, shp;          /* the snare: two head tones, its wires */
    float t1, t2;                        /* the stick's two tones */
    float hp1, hp2, sh1, sh2, at;        /* hats' and shaker's filters; the shaker's way in */
    uint32_t rnd;
} d;

static float noise(void)
{
    d.rnd = d.rnd * 1664525u + 1013904223u;
    return (float)(int32_t)d.rnd * 4.6566129e-10f;
}

void dr_reset(void)
{
    uint32_t i;
    for (i = 0; i < NDR; i++)
        d.a[i] = 0.0f;
    d.kph = d.kf = d.kclk = d.s1 = d.s2 = d.sn = d.slp = d.shp = d.t1 = d.t2 = d.hp1 = d.hp2 = d.sh1 = d.sh2 = d.at = 0.0f;
    d.rnd = 12345u;
}

void dr_hit(int v, int vel)
{
    float x = (float)vel / 127.0f;
    x *= x;
    switch (v) {
    case DR_KICK: d.kph = 0.0f; d.kf = 1.0f; d.kclk = x; break;
    case DR_SNARE: d.s1 = d.s2 = 0.0f; d.sn = x; break;
    case DR_STICK: d.t1 = d.t2 = 0.0f; break;
    case DR_HAT: d.a[DR_OPEN] *= 0.1f; break;    /* the pedal comes down */
    case DR_SHAKER: d.at = 0.0f; break;
    default: break;
    }
    d.a[v] = x;
}

void dr_tick(float *l, float *r, float gain)
{
    uint32_t k;
    if (d.a[DR_KICK] > 1e-4f)
        for (k = 0; k < N; k++) {        /* a skin struck: it falls from 148 to 58 Hz */
            float y;
            d.kph += (58.0f + 90.0f * d.kf) / GT_FS;
            d.kph -= d.kph >= 1.0f ? 1.0f : 0.0f;
            d.kf *= 0.9985f;
            d.kclk *= 0.992f;
            y = 0.85f * d.a[DR_KICK] * fm_sin_turns(d.kph) + 0.20f * d.kclk * noise();
            d.a[DR_KICK] *= 0.99975f;    /* 0.6 s to -60 dB */
            l[k] += gain * y;
            r[k] += gain * y;
        }
    if (d.a[DR_SNARE] > 1e-4f)
        for (k = 0; k < N; k++) {        /* the head, 186 and 330 Hz, and the wires under it */
            float n = noise(), y;
            d.s1 += W(186.0f);
            d.s2 += W(330.0f);
            d.s1 -= d.s1 > 6.2831853f ? 6.2831853f : 0.0f;
            d.s2 -= d.s2 > 6.2831853f ? 6.2831853f : 0.0f;
            d.slp += (n - d.slp) * 0.62f;
            d.shp += (d.slp - d.shp) * 0.17f;
            y = 0.62f * d.a[DR_SNARE] * (fm_sin_turns(d.s1 * 0.15915494f) + 0.6f * fm_sin_turns(d.s2 * 0.15915494f));
            y += 0.95f * d.sn * (d.slp - d.shp);
            d.a[DR_SNARE] *= 0.9985f;    /* 0.1 s */
            d.sn *= 0.99925f;            /* 0.2 s */
            if (d.sn > d.a[DR_SNARE] && d.a[DR_SNARE] < 2e-4f)
                d.a[DR_SNARE] = d.sn > 1e-3f ? 2e-4f : 0.0f;     /* kept going for the wires */
            l[k] += gain * y * 0.95f;
            r[k] += gain * y;
        }
    if (d.a[DR_STICK] > 1e-4f)
        for (k = 0; k < N; k++) {        /* wood on the rim */
            float y;
            d.t1 += 1720.0f / GT_FS;
            d.t2 += 815.0f / GT_FS;
            d.t1 -= d.t1 >= 1.0f ? 1.0f : 0.0f;
            d.t2 -= d.t2 >= 1.0f ? 1.0f : 0.0f;
            y = 0.50f * d.a[DR_STICK] * (0.6f * fm_sin_turns(d.t1) + fm_sin_turns(d.t2) + 0.25f * noise());
            d.a[DR_STICK] *= 0.9958f;
            l[k] += gain * y;
            r[k] += gain * y * 0.9f;
        }
    if (d.a[DR_HAT] > 1e-4f || d.a[DR_OPEN] > 1e-4f)
        for (k = 0; k < N; k++) {        /* thin metal: noise above 7 kHz */
            float n = noise(), y;
            d.hp1 += (n - d.hp1) * 0.60f;
            n -= d.hp1;
            d.hp2 += (n - d.hp2) * 0.60f;
            y = (n - d.hp2) * (0.62f * d.a[DR_HAT] + 0.50f * d.a[DR_OPEN]);
            d.a[DR_HAT] *= 0.9968f;
            d.a[DR_OPEN] *= 0.99965f;
            l[k] += gain * y * 0.75f;
            r[k] += gain * y;
        }
    if (d.a[DR_SHAKER] > 1e-4f)
        for (k = 0; k < N; k++) {        /* seeds: they swell, then stop */
            float n = noise(), y;
            d.sh1 += (n - d.sh1) * 0.55f;
            d.sh2 += (d.sh1 - d.sh2) * 0.36f;
            d.at += (1.0f - d.at) * 0.0035f;
            y = 1.05f * (d.sh1 - d.sh2) * d.a[DR_SHAKER] * d.at;
            d.a[DR_SHAKER] *= 0.9985f;
            l[k] += gain * y;
            r[k] += gain * y * 0.8f;
        }
}
