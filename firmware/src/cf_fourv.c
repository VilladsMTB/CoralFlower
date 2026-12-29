/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: BLOOM, EMBER, ECHO and TIDE (cf_four.c) in the knobs' cells, a small landscape each, in a
 * colour of its own, that shows how it is set: a flower of three crowns on its hill, from bud to wide open, a fire from
 * ashes to flames, a mountain that comes again and again, ever further off, a sea from short choppy waves to long slow
 * ones. Under the picture its name, or while it is turned the value, and at the very bottom how far it is from its
 * middle. Included in cf_screens.c. */
#define FV_H 25                                  /* the picture's rows */
/* ECHO turns round: the picture that looks the other way comes over it from the side, with a soft edge. fv_edge: how far it
 * has come; fv_side: which of the two is being drawn, 0 all of one */
static int16_t fv_edge;
static uint8_t fv_side, fv_x0;
static void fv_put(int x, int y, uint8_t c)
{
    if (!fv_side || (x - fv_x0 + fl_bayer[(y & 3) * 4 + (x & 3)] < fv_edge) == (fv_side == 2u))
        fb_pset(x, y, c);
}
static void fv_disc(int cx, int cy, int r, uint8_t c)    /* (r in quarters of a pixel) */
{
    int i, j, n = r / 4 + 1;
    for (j = -n; j <= n; j++)
        for (i = -n; i <= n; i++)
            if (i * i * 16 + j * j * 16 <= r * r)
                fv_put(cx + i, cy + j, c);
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
                        C_OWN(0, j == -6 || j == 6 ? 3 : l == 2 ? 0 : l == 1 ? 1 : 2));
            }
        }
    }
    if (open > 8)
        fv_disc(cx, cy, 6 + open / 4, C_OWN(1, 0));
    for (i = 0; i < m / 2; i++) {                /* wide open: pollen */
        uint32_t p = t / 20u + (uint32_t)i * 171u;
        fb_pset(cx - 26 + (int)((p * 7u / 9u + (uint32_t)i * 13u) % 53u), y + 22 - (int)(p % 22u), C_OWN(0, i & 1));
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
            fb_pset(cx + x, y + FV_H - 1 - j, C_OWN(1, clampi(s / 14, 0, 3)));
        }
    }
    for (i = 0; i < 2 + a; i++) {                /* sparks fly up, dust floats across */
        uint32_t p = t / (m < 0 ? 60u : 34u) + (uint32_t)i * 91u;
        if (m < 0)
            fb_pset(cx - 27 + (int)((p + (uint32_t)i * 29u) % 55u), y + 3 + (int)((uint32_t)i * 7u % 17u) + (int)(fsin_ui((int)(p * 9u) & 1023) >> 13),
                    i & 1 ? FL_INK3 : FL_INK2);
        else
            fb_pset(cx - 18 + (int)((uint32_t)i * 23u % 37u) + (int)(fsin_ui((int)(p * 40u) & 1023) * 3 >> 14), y + 20 - (int)(p % 21u),
                    C_OWN(1, p % 21u > 13u ? 2 : (uint32_t)i & 1u));
    }
}
static void fv_tide(int cx, int y, int m, uint32_t t)
{
    int l, x, j, a = m < 0 ? -m : m, step = m < 0 ? 26 + a * 3 : 26 - m;
    for (j = -3; j <= 3; j++)                    /* the moon draws it: a crescent, the air shows through */
        for (x = -3; x <= 3; x++)
            if (x * x + j * j <= 10 && (x + 2) * (x + 2) + (j + 1) * (j + 1) > 7)
                fb_pset(cx + 16 + x, y + 5 + j, C_OWN(2, 0));
    for (l = 0; l < 3; l++) {
        int k = (int)(t / (m < 0 ? 3u : 5u + (uint32_t)m / 2u)) * (l == 1 ? -1 : 1) + l * 370, amp = 1 + a * (l + 2) / 5;
        for (x = -28; x < 28; x++) {
            int top = y + 13 + l * 3 - (int)((fsin_ui((x * (step + l * 5) + k) & 1023) * amp) >> 14);
            for (j = top < y + 1 ? y + 1 : top; j < y + FV_H; j++)
                fb_pset(cx + x, j, j == top ? C_OWN(2, l < 2) : C_OWN(2, (j - top) * 5 + fl_bayer[(j & 3) * 4 + (x & 3)] > 12 + l * 8 ? 3 : 2));
        }
    }
}
static void fv_flower(int cx, int cy, int r)     /* a small one */
{
    int i;
    if (r < 3) {
        fb_rect(cx - 1, cy - 2, 3, 4, C_OWN(0, 2));
        fb_rect(cx, cy - 3, 1, 3, C_OWN(0, 1));
        return;
    }
    for (i = 0; i < 5; i++) {
        int a = 768 + i * 1024 / 5;
        fv_disc(cx + (int)((fcos_ui(a & 1023) * r) >> 15), cy + (int)((fsin_ui(a & 1023) * r) >> 15), r * 2 + 1, C_OWN(0, i & 1 ? 2 : 1));
    }
    fv_disc(cx, cy, r + 1, C_OWN(1, 0));
}
static void fv_meadow(int cx, int y, int m, uint32_t t)
{
    static const int8_t X[6] = {-22, 22, -14, 14, -26, 26}, H[6] = {9, 8, 6, 7, 5, 5}, S[6] = {4, 4, 3, 3, 2, 2};
    int i, j, x, open = m + CFX_BLOOM_MAX;
    for (x = -28; x < 28; x++) {                 /* a hill, higher the more */
        int top = 22 - open / 8 + x * x / 200 + (int)((fsin_ui((x * 60 + 200) & 1023) + 16384) >> 14) / 2;
        for (j = top; j < FV_H; j++)
            fb_pset(cx + x, y + j, C_OWN(0, j > top && (j - top) * 3 + 1 > fl_bayer[(j & 3) * 4 + (x & 3)] ? 3 : 2));
    }
    for (i = 5; i >= 0; i--) {
        int sway = (int)((fsin_ui((int)(t / 4u + (uint32_t)i * 170u) & 1023) * 5) >> 16), h = H[i] * (16 + open) / 32 + 2;
        fb_line(cx + X[i], y + 23, cx + X[i] + sway, y + 22 - h, FL_C(FL_R_LIME, 2));
        fv_flower(cx + X[i] + sway, y + 21 - h, S[i] * (open + 2) / 24);
    }
    fv_bloom(cx, y, m, t);
}
/* the same mountain again and again, paler each time, more of them and closer; the call goes from one to the next, its
 * snow lights up. To the left it all looks the other way, and the call comes back to where it was made */
static void fv_hill(int cx, int y, int m, int back, uint32_t t)
{
    int i, j, x, a = m < 0 ? -m : m, gap = back ? 12 : 13 - a / 2, fast = gap < 10, n = 1 + (a * (fast ? 6 : 4) + 6) / 12;
    uint32_t at = t / (back ? 230u : 240u - (uint32_t)a * 10u) % (uint32_t)(n + 3);
    if (back)
        at = (uint32_t)n + 2u - at;
    fv_disc(cx + (back ? -20 : 20), y + 5, 9, C_OWN(3, 0));
    for (x = -28; x < 28; x++)                   /* the valley */
        for (j = 20 + x * x / 300; j < FV_H; j++)
            fv_put(cx + x, y + j, C_OWN(3, (j - 18) * 3 > fl_bayer[(j & 3) * 4 + (x & 3)] ? 3 : 2));
    for (i = n - 1; i >= 0; i--) {
        int ox = i * gap - 17 - (fast ? 0 : i * i / 2), pk = fast ? 17 - i * 2 : 20 - i * 3, on = (uint32_t)i == at;
        for (x = -28; x < 28; x++) {
            int d = x < ox ? ox - x : x - ox, lit = x < ox, h;
            h = pk - d * (fast ? 5 : 4) / 3 + ((d * 7 + i * 3) % 5 == 2) - ((d * 3 + i) % 7 == 4);
            for (j = 0; j <= h; j++) {
                int s = (lit ? 1 : 2) + (i > 1) + (j * 3 / 2 + i > fl_bayer[(j & 3) * 4 + (x & 3)] + 7);
                if (j < 4 - d / 2 - i / 2 || (on && j < 2))
                    s = !on && !lit;
                fv_put(back ? cx - 1 - x : cx + x, y + 24 - h + j, C_OWN(3, s > 3 ? 3 : s));
            }
        }
    }
}
static void fv_hills(int mid, int y, int m, uint32_t t)
{
    static uint32_t ms;
    uint32_t dt = cu.now - ms;
    int to = m < 0 ? 72 : 0, d = (int)dt / 6;    /* (0.4 s from one to the other) */
    ms = cu.now;
    if (dt > 400u || (cx.garden & CG_STILL))
        fv_edge = (int16_t)to;
    fv_edge = (int16_t)(fv_edge < to ? fv_edge + d > to ? to : fv_edge + d : fv_edge - d < to ? to : fv_edge - d);
    fv_x0 = (uint8_t)(mid - 28);
    for (fv_side = 1; fv_side < 3u; fv_side++)
        if (fv_side == 2u ? fv_edge > 0 : fv_edge < 72)
            fv_hill(mid, y, m, fv_side == 2u, t);
    fv_side = 0;
}
static void fv_glow(int x, int y, int m, uint32_t t)
{
    int i, j, h = m < 0 ? 12 - m : 14 + m * 3 / 2, k = (int)(t / 5u);
    for (j = 0; j < h; j++)
        for (i = 0; i < 56; i++) {
            int e = i < 28 ? i : 55 - i, lick = (int)((fsin_ui((j * 90 + i * 31 + k) & 1023) * 3) >> 14);
            int v = (h - j) * 17 / h + 6 - e * (m > 0 ? 5 : 8) / 6 + lick;   /* (most at the bottom and in the corners) */
            if (v > fl_bayer[(j & 3) * 4 + (i & 3)])
                fb_pset(x + i, y + 36 - j, m < 0 && (i + j) % 3 ? FL_BG3 : C_OWN(1, v > 17 ? 2 : 3));
        }
}
/* its ground, under the name: earth, moss, water; the more it is turned, the higher */
static void fv_ground(int x, int y, int c, int m, int lit, uint32_t t)
{
    int i, j, a = c ? m < 0 ? -m : m : m + CFX_BLOOM_MAX, up = c == 2 ? (3 + a) * 5 : c ? (3 + a) * 4 : 16 + a * 2;
    for (i = 0; i < 56; i++)
        for (j = 0; j < 37; j++) {
            int b = fl_bayer[(j & 3) * 4 + (i & 3)];
            if (c != 1 && j > 23)
                fb_pset(x + i, y + j, C_OWN(c, (36 - j) * up / 20 + 1 + (c == 2) > b + 4 ? 2 : 3));
            else if (j * 17 / 30 + (lit ? 9 : 2) > b)   /* (over it the air is in its colour too, more while it is turned) */
                fb_pset(x + i, y + j, C_OWN(c, 3));
        }
    for (i = 0; c == 2 && i < 2 + a; i++) {      /* bubbles up its sides */
        int up = (int)((t / 60u + (uint32_t)i * 37u) % 34u), px = 2 + i * 5 % 9;
        fb_pset(x + (i & 1 ? 55 - px : px), y + 35 - up, C_OWN(2, up > 20 ? 1 : 0));
    }
    if (c == 1)
        fv_glow(x, y, m, t);
}
static int draw_four(void)                       /* 0: the knobs are a screen's */
{
    static void (*const FIG[4])(int, int, int, uint32_t) = {fv_meadow, fv_ember, fv_hills, fv_tide};
    uint32_t t = cx.garden & CG_STILL ? 4000u : cu.now / 50u * 50u;   /* (twenty pictures a second are enough) */
    int k, whole = dru.open == 256u, y = whole ? drn_foot() + 5 : Y_KNOBS;   /* (over the drone's whole picture it comes up
                                                  * from below, and goes down again) */
    if (lvu.up || !(four.on || (whole && dru.room)))
        return 0;
    fb_unclip();
    fb_rect(0, y - 5, FB_W, FB_H - y + 5, cf_panel(0));
    for (k = 0; k < 4; k++) {
        int c = k < 2 ? k : 5 - k, h = FOUR_H[k], m = cfx_amt[h], x = k * 60, w = (m < 0 ? -m : m) * 21 / CFX_BLOOM_MAX;
        int lit = cu.knob_ms[k] && cu.now - cu.knob_ms[k] < 1200u;
        const char *s = lit ? four_word(h) : FOUR_NAME[h];
        if (cf_bare) {
            fb_text_c(&CF_FONT_UI, x + 30, y + 3, FOUR_NAME[h], FL_INK2, 1);
            fb_text_c(&CF_FONT_UI, x + 30, y + 16, four_word(h), FL_INK, 1);
            fb_rect(x + 9, y + 32, 42, 2, FL_BG3);
            fb_rect(m > 0 ? x + 30 : x + 30 - w, y + 32, w, 2, C_OWN(c, 1));
            fb_rect(x + 29, y + 32, 2, 2, C_OWN(c, 0));
            continue;
        }
        fb_rbox(x + 2, y, 56, 37, 2, cf_panel(1));
        fb_clip(x + 3, y, x + 57, y + 37 > FB_H ? FB_H : y + 37);
        fv_ground(x + 2, y, c, m, lit, t);
        fb_clip(x + 3, y, x + 57, y + FV_H > FB_H ? FB_H : y + FV_H);
        FIG[k](x + 30, y, m, t);
        fb_unclip();
        fb_text_halo(&CF_FONT_UI, x + 30 - fb_text_w(&CF_FONT_UI, s, 1) / 2, y + 22, s, lit ? FL_INK : C_OWN(c, 0), C_OWN(c, 3), 1);
        fb_rect(x + 9, y + 35, 42, 2, FL_BG3);
        fb_rect(m > 0 ? x + 30 : x + 30 - w, y + 35, w, 2, C_OWN(c, 1));
        fb_rect(x + 29, y + 35, 2, 2, C_OWN(c, 0));
    }
    return 1;
}/* ALGORITHM: what it turned, low in the picture */
static void draw_algo_pill(void)
{
    cf_knob_t o;
    int y0, h, w, y = Y_VIEW + H_VIEW - 26;
    algo_info(algo_at(algo_place()), &o);
    if (drn_opened(&y0, &h) && h > H_VIEW + 60)
        y = drn_foot() - 28;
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