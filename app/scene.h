/* SPDX-License-Identifier: MPL-2.0 */
/* The start: a camp at night, a fire, a tent and a guitar against a tree. All drawn by code; the rows from SC_SPLIT
 * down move (the fire and its light), the sky above is drawn once. Included by app.c. */
#define SC_SPLIT 96
#define SC_FX 116                        /* the fire's foot */
#define SC_FY 204
#define SC_R 100                         /* how far its light reaches: short of SC_SPLIT */

static int sc_y0, sc_flick;              /* the strip's first row; the light now, 0..256 */

static uint32_t sc_glow(int x, int y)    /* the fire's light at a place, 0..256 */
{
    int dx = x - SC_FX, dy = y - (SC_FY - 8), d = SC_R * SC_R - dx * dx - dy * dy;
    if (d <= 0)
        return 0;
    d = d * 256 / (SC_R * SC_R);
    return (uint32_t)((d * d >> 8) * sc_flick >> 8);
}
static uint16_t sc_rgb(int r, int g, int b) { return RGB(clamp(r, 0, 255), clamp(g, 0, 255), clamp(b, 0, 255)); }
/* a surface of this colour, by night and by the fire */
static uint16_t sc_lit(int r, int g, int b, uint32_t l)
{
    int k = 46 + (int)l;
    return sc_rgb(r * k >> 8, g * (k - (int)(l >> 3)) >> 8, (b * (k - (int)(l >> 2)) >> 8) + 6);
}
static void sc_row(int x0, int x1, int y, uint16_t c) { cv_rect(x0, y - sc_y0, x1 - x0 + 1, 1, c); }

static void sc_back(int h)               /* sky, far hills and ground, dithered so the light has no steps */
{
    static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    int x, i, hill[240];
    for (x = 0; x < 240; x++)
        hill[x] = 152 - (int)(11.0f * fm_sinf((float)x * 0.021f + 0.6f) + 6.0f * fm_sinf((float)x * 0.057f));
    for (i = 0; i < h; i++) {
        int y = i + sc_y0;
        uint16_t *p = cv_px + i * 240;
        for (x = 0; x < 240; x++) {
            int l = (int)sc_glow(x, y), r, g, b, d = BAYER[(y & 3) * 4 + (x & 3)];
            if (y >= 180) {
                r = 16 + (l * 150 >> 8);
                g = 17 + (l * 74 >> 8);
                b = 20 + (l * 14 >> 8);
            } else if (y >= hill[x]) {
                r = 12 + (l * 62 >> 8);
                g = 16 + (l * 28 >> 8);
                b = 30 + (l * 4 >> 8);
            } else {
                r = 7 + y / 7 + (l * 74 >> 8);
                g = 10 + y / 9 + (l * 28 >> 8);
                b = 34 + y / 4 + (l * 2 >> 8);
            }
            p[x] = swap16(RGB(clamp(r + d / 2, 0, 255), clamp(g + d / 4, 0, 255), clamp(b + d / 2, 0, 255)));
        }
    }
}

static void sc_pine(int cx, int top, int foot)
{
    int y, tall = foot - top;
    for (y = top; y < foot; y++) {
        int t = (y - top) * 256 / tall, tier = (t * 5) & 255, w = (t * tall / 5 >> 8) + (tier * tall / 9 >> 8);
        int near = cx < SC_FX ? cx + w : cx - w;
        sc_row(cx - w, cx + w, y, RGB(8, 16, 20));
        if (y >= sc_y0 && sc_glow(near, y) > 6u)     /* the side to the fire catches it */
            sc_row(cx < SC_FX ? cx + w - 2 : cx - w, cx < SC_FX ? cx + w : cx - w + 2, y,
                   sc_lit(120, 104, 50, sc_glow(near, y)));
    }
}

static void sc_tent(void)
{
    int y;
    for (y = 142; y <= 202; y++) {
        int t = y - 142, l = 48 - t * 40 / 60, r = 48 + t * 36 / 60, x;
        for (x = l; x <= r; x += 4)
            sc_row(x, x + 3 < r ? x + 3 : r, y, sc_lit(212, 128, 66, sc_glow(x + 14, y)));
        if (t > 12)                      /* the way in, and its flap folded back */
            sc_row(48 - (t - 12) * 11 / 48, 48 + (t - 12) * 15 / 48, y, RGB(18, 12, 14));
        sc_row(48 + (t > 12 ? (t - 12) * 15 / 48 : 0), 48 + (t > 12 ? (t - 12) * 21 / 48 : 0), y,
               sc_lit(250, 176, 100, sc_glow(70, y)));
        sc_row(r - 1, r, y, sc_lit(255, 214, 150, sc_glow(r, y)));
    }
}

static void sc_guitar(void)              /* leaning on the tree: u along the neck, v across it */
{
    const float C = 0.9613f, S = 0.2756f;        /* 16 degrees */
    int x, y;
    for (y = 104; y < 224; y++)
        for (x = 160; x < 224; x++) {
            float dx = (float)(x - 183), dy = (float)(200 - y), u = dx * S + dy * C, v = dx * C - dy * S;
            float av = fm_fabsf(v), a = u * u + v * v, b = (u - 25.0f) * (u - 25.0f) + v * v, h;
            int r = 0, g = 0, bl = 0, on = 1;
            int waist = u > 8.0f && u < 20.0f && av < 12.4f;
            if (u > 86.0f && u < 99.0f && av < 4.6f) {
                r = 104, g = 62, bl = 40;                                 /* the head and its tuners */
                if (av > 3.4f && ((int)u & 3) == 0)
                    r = 230, g = 214, bl = 180;
            } else if (u > 30.0f && u <= 86.0f && av < 2.7f) {
                r = 92, g = 54, bl = 36;                                  /* the neck: frets, a glint of strings */
                if ((int)u % 5 == 0 || av < 0.6f)
                    r = 214, g = 190, bl = 140;
            } else if (a < 400.0f || b < 232.0f || waist) {
                h = (u - 21.0f) * (u - 21.0f) + v * v;
                r = 226, g = 146, bl = 72;                                /* the top */
                if (!(a < 335.0f || b < 184.0f || (waist && av < 10.8f)))
                    r = 118, g = 62, bl = 32;                             /* its binding */
                else if (h < 30.0f)
                    r = 26, g = 14, bl = 10;                              /* the soundhole and its ring */
                else if (h < 52.0f)
                    r = 140, g = 74, bl = 36;
                if (u > -9.0f && u < -5.5f && av < 8.0f)
                    r = 70, g = 38, bl = 24;                              /* the bridge */
                else if (av < 0.6f && u > -6.0f && h >= 30.0f)
                    r = 250, g = 214, bl = 150;
            } else
                on = 0;
            if (on) {
                uint32_t l = sc_glow(x - 34, y);                          /* turned to the fire */
                cv_pset(x, y - sc_y0, sc_lit(r, g, bl, l + 64u - (uint32_t)clamp((int)v, -13, 13)));
            }
        }
}

static void sc_flame(int cx, int foot, int tall, int wide, float ph, const uint16_t *col, int n)
{
    int k, i;
    for (k = 0; k < n; k++) {            /* red outside to near white inside */
        int hh = tall * (n + 1 - k) / (n + 1) - (k ? 3 : 0);
        float ww = (float)(wide * (n - k)) / (float)n;
        for (i = 0; i < hh; i++) {
            float q = (float)i / (float)hh, w = ww * (1.0f - q) * (0.72f + 1.5f * q);
            float sway = q * (5.0f * fm_sinf(ph - q * 4.2f) + 2.4f * fm_sinf(ph * 1.7f - q * 8.0f));
            w += q * (1.0f - q) * 3.4f * fm_sinf(ph * 2.3f - (float)i * 0.42f);
            if (w > 0.4f)
                sc_row((int)((float)cx + sway - w), (int)((float)cx + sway + w), foot - i, col[k]);
        }
    }
}

static void sc_fire(float t)
{
    static const uint16_t COL[4] = {RGB(206, 52, 14), RGB(250, 120, 22), RGB(255, 192, 56), RGB(255, 244, 196)};
    int i, k, grow = (int)(6.0f * fm_sinf(t * 6.1f) + 4.0f * fm_sinf(t * 9.7f));
    for (i = 0; i < 9; i++) {            /* stones round it, the far ones first */
        static const int8_t SX[9] = {-22, -8, 8, 22, -31, 31, -20, 0, 20}, SY_[9] = {-3, -6, -6, -3, 3, 3, 10, 12, 10};
        int cx = SC_FX + SX[i], cy = SC_FY + SY_[i];
        if (i == 4) {                    /* the wood and the flames stand inside the ring */
            for (k = -24; k <= 24; k++) {
                cv_rect(SC_FX + k, SC_FY - 2 + k / 5 - sc_y0, 1, 6, k > 21 ? RGB(236, 170, 96) : RGB(98, 48, 24));
                cv_rect(SC_FX + k, SC_FY - 2 - k / 5 - sc_y0, 1, 6, k < -21 ? RGB(236, 170, 96) : RGB(124, 60, 28));
            }
            sc_flame(SC_FX - 13, SC_FY - 1, 30 - grow / 2, 9, t * 7.3f + 2.0f, COL, 3);
            sc_flame(SC_FX + 13, SC_FY - 1, 34 + grow / 2, 9, t * 6.7f + 4.0f, COL, 3);
            sc_flame(SC_FX, SC_FY, 62 + grow, 16, t * 6.0f, COL, 4);
        }
        for (k = -5; k <= 5; k++) {
            int w = k * k > 16 ? 4 : k * k > 4 ? 6 : 7;
            sc_row(cx - w, cx + w, cy + k, k < -2 ? (i < 4 ? RGB(84, 62, 54) : RGB(206, 128, 74)) : RGB(58, 46, 46));
        }
    }
    for (i = 0; i < 12; i++) {           /* sparks */
        float p = t * (0.34f + 0.05f * (float)(i % 5)) + (float)i * 0.377f, x, y;
        p -= fm_floorf(p);
        x = (float)SC_FX + fm_sinf((float)i * 2.4f + p * 5.0f) * (5.0f + 24.0f * p);
        y = 168.0f - 70.0f * p;
        if (p < 0.92f)
            cv_rect((int)x, (int)y - sc_y0, p < 0.5f ? 2 : 1, p < 0.5f ? 2 : 1,
                    sc_rgb(255 - (int)(120.0f * p), 200 - (int)(150.0f * p), 90 - (int)(60.0f * p)));
    }
}

static void sc_strip(int y0, int h, float t)
{
    int i, y;
    sc_y0 = y0;
    sc_flick = 226 + (int)(17.0f * fm_sinf(t * 7.9f) + 12.0f * fm_sinf(t * 13.3f));
    cv_begin(240, (uint32_t)h, C_BLACK);
    sc_back(h);
    if (y0 < SC_SPLIT) {
        uint32_t s = 4u;
        for (i = 0; i < 46; i++) {       /* stars, the same every night */
            int b;
            s = s * 1664525u + 1013904223u;
            b = 90 + (int)(s >> 8 & 127u);
            cv_rect((int)(s >> 16) % 240, (int)(s >> 24) * 94 / 255 - y0, i % 9 ? 1 : 2, i % 9 ? 1 : 2, sc_rgb(b, b, b + 24));
        }
        for (y = -11; y <= 11; y++)      /* a crescent moon */
            for (i = -11; i <= 11; i++)
                if (i * i + y * y <= 121 && (i - 5) * (i - 5) + (y + 3) * (y + 3) > 100)
                    cv_pset(34 + i, 76 + y - y0, RGB(250, 236, 200));
    }
    sc_pine(12, 92, 186);
    sc_pine(88, 122, 182);
    sc_pine(152, 112, 182);
    sc_pine(176, 126, 182);
    for (y = 0; y < 206; y++) {          /* the tree the guitar leans on */
        int w = y > 186 ? (y - 186) / 3 : 0;
        sc_row(206 - w, 226 + w, y, RGB(20, 15, 18));
        if (y >= 36)
            for (i = 0; i < 9; i++)
                sc_row(206 - w + i * 2, 207 - w + i * 2, y,
                       sc_lit(150 - ((y + i * 5) % 11 < 3 ? 50 : 0), 96, 62, sc_glow(150 + i * 8, y)));
    }
    if (y0 < SC_SPLIT)
        for (i = 0; i < 4; i++)          /* its lowest boughs */
            for (y = 0; y < 26; y++)
                sc_row(206 - 34 + y + i * 9, 206 + 40 - y / 2, y / 2 + 4 + i * 12 - 10, RGB(8, 15, 19));
    if (y0 + h > SC_SPLIT) {
        sc_tent();
        sc_guitar();
        sc_fire(t);
    }
}

static void scene_all(float t)
{
    sc_strip(0, SC_SPLIT, t);
    cv_text(104 - text_w(&FONT_L, "Acoustic") / 2, 6, &FONT_L, "Acoustic", C_CREAM);
    cv_text(104 - text_w(&FONT_L, "Guitar") / 2, 40, &FONT_L, "Guitar", C_DOT);
    cv_blit(0, 0);
    sc_strip(SC_SPLIT, 240 - SC_SPLIT, t);
    cv_blit(0, SC_SPLIT);
}
static void scene_fire(float t)
{
    sc_strip(SC_SPLIT, 240 - SC_SPLIT, t);
    cv_blit(0, SC_SPLIT);
}
