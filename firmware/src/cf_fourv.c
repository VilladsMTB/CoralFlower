/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: BLOOM, EMBER, TIDE and ECHO (cf_four.c) in the knobs' cells, a living picture each, in a
 * colour of its own, that shows how it is set: a flower of three crowns from bud to wide open, a fire from ashes to
 * flames, a sea from short choppy waves to long slow ones, a sound with ever more repeats. The further, the more it takes
 * its cell over: vines climb round it, embers creep up its sides, the water stands higher, rings run in from its rim. Under the picture its name, or
 * while it is turned the value, and at the very bottom how far it is from its middle. Included in cf_screens.c. */

#define FV_H 25                                  /* the picture's rows */
static void fv_disc(int cx, int cy, int r, uint8_t c)    /* (r in quarters of a pixel) */
{
    int i, j, n = r / 4 + 1;
    for (j = -n; j <= n; j++)
        for (i = -n; i <= n; i++)
            if (i * i * 16 + j * j * 16 <= r * r)
                fb_pset(cx + i, cy + j, c);
}
static void fv_ring(int cx, int cy, int r, uint8_t c)
{
    int i;
    for (i = 0; i < 1024; i += 24)
        fb_pset(cx + (int)((fcos_ui(i) * r + 8192) >> 14), cy + (int)((fsin_ui(i) * r + 8192) >> 14), c);
}
static void fv_bloom(int cx, int y, int m, uint32_t t)
{
    static const uint8_t N[3] = {9, 7, 5};
    int l, i, j, open = m + CFX_BLOOM_MAX, cy = y + 13, sway = (int)((fsin_ui((int)(t / 4u) & 1023) * 10) >> 14);
    fb_rect(cx - 1, cy, 2, y + FV_H - cy, FL_C(FL_R_LIME, 2));
    for (i = -1; i < 2; i += 2)                  /* two leaves */
        for (j = 0; j < 5; j++)
            fb_rect(i > 0 ? cx + 1 + j : cx - 2 - j, y + 22 - j / 2, 1, 2, FL_C(FL_R_LIME, 1 + (j > 2)));
    for (l = 0; l < 3; l++) {
        int n = N[l], r = (l ? l > 1 ? 5 : 8 : 10) + open * (l ? l > 1 ? 1 : 3 : 5) / 24, fan = 150 + open * (l ? 36 : 37);
        fan = fan > 1024 ? 1024 : fan;
        for (i = 0; i < n; i++) {
            int mid = 768 + sway + (2 * i - n + 1) * fan / (2 * n) + (l & 1) * 20, w = fan / n / 2;
            w = w < 26 ? 26 : w;
            for (j = -6; j <= 6; j++) {
                int a = mid + j * w / 6, rr = r * (64 - j * j) / 64;
                fb_line(cx, cy, cx + (int)((fcos_ui(a) * rr * 5 / 4) >> 14), cy + (int)((fsin_ui(a) * rr) >> 14),
                        C_FOUR(0, j == -6 || j == 6 ? 3 : l == 2 ? 0 : l == 1 ? 1 : 2));
            }
        }
    }
    if (open > 8)
        fv_disc(cx, cy, 6 + open / 4, C_FOUR(1, 0));
    for (i = 0; i < m / 2; i++) {                /* wide open: pollen */
        uint32_t p = t / 20u + (uint32_t)i * 171u;
        fb_pset(cx - 26 + (int)((p * 7u / 9u + (uint32_t)i * 13u) % 53u), y + 22 - (int)(p % 22u), C_FOUR(0, i & 1));
    }
}
static void fv_ember(int cx, int y, int m, uint32_t t)
{
    int x, j, i, a = m < 0 ? -m : m, k = (int)(t / 3u);
    for (x = -26; x <= 26; x++) {
        int e = 1024 - x * x * 3 / 2;            /* highest in the middle, and never still */
        int n = (int)((fsin_ui((x * 97 + k) & 1023) + fsin_ui((x * 61 - k * 2) & 1023) + fsin_ui((x * 173 + k * 3) & 1023)) >> 8);
        int h = m < 0 ? 4 - a / 5 + n / 90 : 4 + (6 + m * 13 / 12) * e / 1024 + n * (3 + m / 2) / 192;
        if (e < 60)
            continue;
        h = clampi(h, 1, FV_H - 1);
        for (j = 0; j < h; j++) {
            int s = j * 48 / h + fl_bayer[(j & 3) * 4 + (x & 3)] - (m < 0 ? -10 : 8);
            fb_pset(cx + x, y + FV_H - 1 - j, C_FOUR(1, clampi(s / 14, 0, 3)));
        }
    }
    for (i = 0; i < 2 + a; i++) {                /* sparks fly up, dust floats across */
        uint32_t p = t / (m < 0 ? 60u : 34u) + (uint32_t)i * 91u;
        if (m < 0)
            fb_pset(cx - 27 + (int)((p + (uint32_t)i * 29u) % 55u), y + 3 + (int)((uint32_t)i * 7u % 17u) + (int)(fsin_ui((int)(p * 9u) & 1023) >> 13),
                    i & 1 ? FL_INK3 : FL_INK2);
        else
            fb_pset(cx - 18 + (int)((uint32_t)i * 23u % 37u) + (int)(fsin_ui((int)(p * 40u) & 1023) * 3 >> 14), y + 20 - (int)(p % 21u),
                    C_FOUR(1, p % 21u > 13u ? 2 : (uint32_t)i & 1u));
    }
}
static void fv_tide(int cx, int y, int m, uint32_t t)
{
    int l, x, j, a = m < 0 ? -m : m, step = m < 0 ? 26 + a * 3 : 26 - m;
    fv_disc(cx + 16, y + 5, 13, C_FOUR(2, 0));   /* the moon draws it */
    fv_disc(cx + 14, y + 4, 11, cf_panel(1));
    for (l = 0; l < 3; l++) {
        int k = (int)(t / (m < 0 ? 3u : 5u + (uint32_t)m / 2u)) * (l == 1 ? -1 : 1) + l * 370, amp = 1 + a * (l + 2) / 5;
        for (x = -28; x < 28; x++) {
            int top = y + 13 + l * 3 - (int)((fsin_ui((x * (step + l * 5) + k) & 1023) * amp) >> 14);
            for (j = top < y + 1 ? y + 1 : top; j < y + FV_H; j++)
                fb_pset(cx + x, j, j == top ? C_FOUR(2, l < 2) : C_FOUR(2, (j - top) * 5 + fl_bayer[(j & 3) * 4 + (x & 3)] > 12 + l * 8 ? 3 : 2));
        }
    }
}
static void fv_echo(int cx, int y, int m, uint32_t t)
{
    int i, a = m < 0 ? -m : m, n = 1 + (a * 7 + 6) / 12, gap = n > 1 ? 44 / n : 0, cy = y + 13;
    uint32_t each = m < 0 ? 110u : 190u, at = t / each % (uint32_t)(n + 4), f = t % each;
    for (i = n - 1; i >= 0; i--) {
        int r = 26 - n - i * (22 - n) / (n > 1 ? n : 2), x = cx - 18 + i * gap;
        fv_disc(x, cy, r, C_FOUR(3, i * 3 / n + 1 > 2 ? 2 : i * 3 / n + 1));
        if ((uint32_t)i == at) {                 /* it goes from one to the next, each paler */
            fv_disc(x, cy, r * 3 / 4, C_FOUR(3, 0));
            fv_ring(x, cy, r / 4 + 1 + (int)(f * 7u / each), C_FOUR(3, i * 3 / n + 1 > 2 ? 2 : i * 3 / n + 1));
        }
    }
}
/* what grows into the cell (x, y its corner, 56 x 37): under the picture */
static void fv_vines(int x, int y, int m, uint32_t t)
{
    int s, i, n = 7 + (m + CFX_BLOOM_MAX) * 53 / (2 * CFX_BLOOM_MAX);   /* up a side (34), then in along the top */
    for (s = 0; s < 2; s++)
        for (i = 0; i < n; i++) {
            int w = (int)((fsin_ui((i * 75 + s * 300 + (int)(t / 9u)) & 1023) * 3) >> 15), up = i < 34, k = i + s * 3;
            int px = up ? 2 + w : 2 + i - 34, py = up ? 34 - i : 1 + (w > 0), in = up ? 1 : 0;
            px = s ? 55 - px : px;
            fb_pset(x + px, y + py, FL_C(FL_R_LIME, i > n - 6 ? 1 : 2));
            if (k % 6 == 3) {                    /* leaves, by turns; the oldest wood in flower */
                int d = (s ? -1 : 1) * (k % 12 == 3 ? 1 : up ? -1 : 1);
                fb_rect(x + px + (d > 0 ? 1 : -2), y + py + !in, 2, 1 + (i < n - 8), FL_C(k % 4 ? FL_R_JADE : FL_R_LIME, 1));
                if (m > 3 && k % 12 == 9 && i < n - 9) {
                    fb_rect(x + px - 1, y + py - in, 3, 3, C_FOUR(0, 1));
                    fb_pset(x + px, y + py - in + 1, C_FOUR(1, 0));
                }
            }
        }
}
static void fv_glow(int x, int y, int m, uint32_t t)
{
    int i, j, h = m < 0 ? 12 - m : 14 + m * 3 / 2, k = (int)(t / 5u);
    for (j = 0; j < h; j++)
        for (i = 0; i < 56; i++) {
            int e = i < 28 ? i : 55 - i, lick = (int)((fsin_ui((j * 90 + i * 31 + k) & 1023) * 3) >> 14);
            int v = (h - j) * 17 / h + 6 - e * (m > 0 ? 5 : 8) / 6 + lick;   /* (most at the bottom and in the corners) */
            if (v > fl_bayer[(j & 3) * 4 + (i & 3)])
                fb_pset(x + i, y + 36 - j, m < 0 && (i + j) % 3 ? FL_BG3 : C_FOUR(1, v > 17 ? 2 : 3));
        }
}
static void fv_water(int x, int y, int m, uint32_t t)
{
    int i, j, a = m < 0 ? -m : m;
    for (i = 0; i < 56; i++)
        for (j = 24; j < 37; j++)
            fb_pset(x + i, y + j, C_FOUR(2, (36 - j) * (3 + a) / 4 + 2 > fl_bayer[(j & 3) * 4 + (i & 3)] + 4 ? 2 : 3));
    for (i = 0; i < 2 + a; i++) {                /* bubbles up its sides */
        int s = i & 1, up = (int)((t / 60u + (uint32_t)i * 37u) % 34u), px = 2 + i * 5 % 9;
        fb_pset(x + (s ? 55 - px : px), y + 35 - up, C_FOUR(2, up > 20 ? 1 : 0));
    }
}
static void fv_rims(int x, int y, int m, uint32_t t)
{
    int i, a = m < 0 ? -m : m, n = 1 + (a + 2) / 4;
    uint32_t at = t / (m < 0 ? 110u : 190u) % (uint32_t)(n + 2);
    for (i = 0; i < n; i++) {
        uint8_t c = C_FOUR(3, (uint32_t)i == at ? 1 : i < 2 ? 2 : 3);
        if (i < 2) {
            fb_rframe(x + i * 2, y + i * 2, 56 - i * 4, 37 - i * 4, c);
            continue;
        }
        fb_hline(x + i * 2 + 1, y + i * 2, 54 - i * 4, c);   /* (the inner ones leave the name alone) */
        fb_vline(x + i * 2, y + i * 2 + 1, 22 - i * 2, c);
        fb_vline(x + 55 - i * 2, y + i * 2 + 1, 22 - i * 2, c);
    }
}
static int draw_four(void)                       /* 0: the knobs are a screen's */
{
    static void (*const FIG[4])(int, int, int, uint32_t) = {fv_bloom, fv_ember, fv_tide, fv_echo};
    static void (*const GROW[4])(int, int, int, uint32_t) = {fv_vines, fv_glow, fv_water, fv_rims};
    uint32_t t = cx.garden & CG_STILL ? 4000u : cu.now / 50u * 50u;   /* (twenty pictures a second are enough) */
    int k;
    if (!four.on || lvu.up)
        return 0;
    fb_unclip();
    fb_rect(0, Y_KNOBS, FB_W, FB_H - Y_KNOBS, cf_panel(0));
    for (k = 0; k < 4; k++) {
        int h = FOUR_H[k], m = cfx_amt[h], a = m < 0 ? -m : m, x = k * 60, w, lit = cu.knob_ms[k] && cu.now - cu.knob_ms[k] < 1200u;
        const char *s = lit ? four_word(h) : FOUR_NAME[h];
        fb_rbox(x + 2, Y_KNOBS, 56, 37, 2, cf_panel(lit ? 2 : 1));
        fb_clip(x + 3, Y_KNOBS, x + 57, Y_KNOBS + 37);
        GROW[k](x + 2, Y_KNOBS, m, t);
        fb_clip(x + 3, Y_KNOBS, x + 57, Y_KNOBS + FV_H);
        FIG[k](x + 30, Y_KNOBS, m, t);
        fb_unclip();
        fb_text_halo(&CF_FONT_UI, x + 30 - fb_text_w(&CF_FONT_UI, s, 1) / 2, Y_KNOBS + 22, s, lit ? FL_INK : C_FOUR(k, 0), k == 2 ? C_FOUR(2, 3) : cf_panel(1), 1);
        w = a * 21 / CFX_BLOOM_MAX;
        fb_rect(x + 9, Y_KNOBS + 35, 42, 2, FL_BG3);
        fb_rect(m > 0 ? x + 30 : x + 30 - w, Y_KNOBS + 35, w, 2, C_FOUR(k, 1));
        fb_rect(x + 29, Y_KNOBS + 35, 2, 2, C_FOUR(k, 0));
    }
    return 1;
}
/* ALGORITHM: what it turned, low in the picture */
static void draw_algo_pill(void)
{
    cf_knob_t o;
    int y0, h, w, y = Y_VIEW + H_VIEW - 26;
    algo_info(algo_at(algo_place()), &o);
    if (drn_opened(&y0, &h) && h > H_VIEW + 60)
        y = (four.on ? Y_KNOBS : FB_H) - 28;
    w = fb_text_w(&CF_FONT_UI, o.name, 1) + 8 + fb_text_w(&CF_FONT_UI, o.val, 1);
    w = w < 84 ? 84 : w;
    draw_panel(120 - w / 2 - 8, y, w + 16, 22);
    fb_text(&CF_FONT_UI, 120 - w / 2, y + 3, o.name, C_ACC(0), 1);
    fb_text_r(&CF_FONT_UI, 120 + w / 2, y + 3, o.val, FL_INK, 1);
    if (o.bar >= 0) {
        fb_rect(120 - w / 2, y + 18, w, 2, FL_BG3);
        fb_rect(120 - w / 2, y + 18, w * o.bar / 255, 2, C_ACC(1));
    }
}