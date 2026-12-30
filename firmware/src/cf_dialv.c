/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the drone's dials (cf_drone.c DK_), four under the keys, and over the picture what the one
 * that turns does: the drone's overtones under FILTER, the two sounds BLEND lies between, the chords JOURNEY goes to,
 * MELODY's notes, a bar of PULSE. The dials AUTO has are paler, and a point on their rim says where it turns them.
 * Included by cf_screens.c */

static int dk_shows(int i)                       /* the dial i has just been turned */
{
    return dkt.ms && dkt.i == i && cu.scr == SCR_DRONE && dru.page == i / 4u && cu.now - dkt.ms < (i == DK_JOURNEY ? 4000u : 1500u);
}
static void dk_dot(int cx, int cy, int r, int v, uint8_t c, int z)   /* on the dial, v 0 .. 100 */
{
    int a = (v * 768 / 100 - 384) & 1023;
    fb_rect(cx + (fl_fsin(a) * r >> 14) - z / 2, cy - (fl_fcos(a) * r >> 14) - z / 2, z, z, c);
}
static void dk_dial(int cx, int cy, int i, int lit, int no)
{
    int q, v = dk_at(i), n = dk_places(i), a = (v * 768 / 100 - 384) & 1023, r = 10, own = dk_auto(i), to = dk_goal(i);
    uint8_t c = no ? FL_BG3 : cf_bare ? C_FOUR(i & 3, own ? 2 : lit ? 0 : 1) : C_ACC(own ? 2 : lit ? 0 : 1);
    for (q = 0; q < n; q++) {                    /* (its places) */
        int on = q == dru.v[DK_DV[i][0]];
        dk_dot(cx, cy, r, q * 100 / (n - 1), on ? c : FL_INK3, on ? 4 : 2);
    }
    for (q = 0; q <= 100 && !n; q += 2) {
        uint8_t k = v && q <= v ? c : FL_BG3;
        dk_dot(cx, cy, r, q, k, 1);
        dk_dot(cx, cy, r - 1, q, k, 1);
    }
    for (q = r / 4; q < r - 3; q++)
        fb_rect(cx + (fl_fsin(a) * q >> 14), cy - (fl_fcos(a) * q >> 14), 2, 2, no ? FL_BG3 : FL_INK);
    if (to >= 0)
        dk_dot(cx, cy, r + 3, to, FL_INK, 3);
}
static int drn_dials(void)                       /* 0: the knobs are a screen's like the others */
{
    int k;
    if (cu.scr != SCR_DRONE || drn_pads())
        return 0;
    for (k = 0; k < 4; k++) {
        int i = dru.page * 4 + k, x = k * 60, lit = cu.knob_ms[k] && (int32_t)(cu.now - cu.knob_ms[k]) < 900 && dkt.i == i, no = i == DK_LOOK && cf_bare;
        char b[14];
        if (!cf_bare)
            fb_rbox(x + 2, Y_KNOBS, 56, 37, 2, cf_panel(lit ? 2 : 1));
        dk_dial(x + 30, Y_KNOBS + 13, i, lit, no);
        dk_word(i, b);                           /* (while it turns its value has the name's place) */
        fb_text_c(&CF_FONT_UI, x + 30, Y_KNOBS + 24, lit && !no ? b : DK_NAME[i], no ? FL_BG3 : lit ? C_ACC(0) : dk_auto(i) ? FL_INK2 : FL_INK, 1);
    }
    return 1;
}
static void dk_box(int y, int h, int i)          /* the panel's frame, what it is, and where it stands */
{
    char b[14];
    fb_rbox(16, y, 208, h, 3, FL_BG);
    fb_rframe(16, y, 208, h, FL_BG3);
    fb_text(&CF_FONT_UI, 24, y + 3, DK_NAME[i], C_ACC(0), 1);
    dk_word(i, b);
    fb_text_r(&CF_FONT_UI, 217, y + 3, b, FL_INK, 1);
}
static void dk_filter(int y)                     /* what it lets through: the drone's own overtones under its curve */
{
    int i, x, f = dru.v[DV_TONE], s = dru.v[DV_SOUND] % DRN_NTYPE, b = dru.v[DV_BLEND], n = s + 1 < DRN_NTYPE ? s + 1 : s;
    dk_box(y, 62, DK_FILTER);
    for (i = 0; i < DRN_NHARM; i++) {
        int lo = DRN_TYPE[s].dark[i] * (DRN_BLEND - b) + DRN_TYPE[n].dark[i] * b, hi = DRN_TYPE[s].bright[i] * (DRN_BLEND - b) + DRN_TYPE[n].bright[i] * b;
        int h = (lo * (100 - f) + hi * f) / (100 * DRN_BLEND) * 34 / 100;
        fb_rect(26 + i * 16, y + 57 - h, 12, h + 1, i * 100 / DRN_NHARM < f ? C_ACC(1) : C_ACC(3));
    }
    for (x = 0; x < 192; x++) {
        int d = x - f * 192 / 100, h = d < 0 ? 38 : 38 - d * d / 26;
        if (h > 0)
            fb_rect(24 + x, y + 57 - h, 1, 2, FL_INK);
    }
}
static void dk_blend(int y)                      /* the two it lies between, how far, and which of the six they are */
{
    int i, at = dk_at(DK_BLEND), s = clampi(at / DRN_BLEND, 0, DRN_NTYPE - 2), x = (at - s * DRN_BLEND) * 184 / DRN_BLEND;
    fb_rbox(16, y, 208, 44, 3, FL_BG);
    fb_rframe(16, y, 208, 44, FL_BG3);
    fb_text(&CF_FONT_UI, 24, y + 3, DRN_TYPE[s].name, x < 184 ? FL_INK : FL_INK3, 1);
    fb_text_r(&CF_FONT_UI, 217, y + 3, DRN_TYPE[s + 1].name, x ? FL_INK : FL_INK3, 1);
    fb_rect(24, y + 23, 192, 3, FL_BG3);
    fb_rect(24, y + 23, x + 4, 3, C_ACC(1));
    fb_rbox(24 + x, y + 19, 9, 11, 2, FL_INK);
    for (i = 0; i < DRN_NTYPE; i++)
        fb_rect(84 + i * 13, y + 35, 6, 3, (i == s && x < 184) || (i == s + 1 && x) ? C_ACC(1) : FL_BG3);
}
static void dk_journey(int y)                    /* the chord it is on, how long still, and the ones that come */
{
    uint32_t j = dru.v[DV_JOURNEY] % DRN_NJOURNEY, sec = DRN_SEC[j] * 1000u, left = dru.trip - cu.now;
    uint8_t nt[DRN_N];
    char nm[20], b[20];
    int i, n;
    dk_box(y, 44, DK_JOURNEY);
    if (!dru.on || !j) {
        fb_text(&CF_FONT_UI, 24, y + 24, j ? "waits for PLAY" : "it stays on its chord", FL_INK2, 1);
        return;
    }
    for (i = 0; i <= (sec ? (int)dru.nplan : 0); i++) {
        int x = 24 + i * 51, w;
        n = drn_notes(i ? dru.plan[i - 1].jo : 0, nt);
        if (!drn_called(nt, n, nm, b))
            str_cpy(nm, b, sizeof nm);
        for (w = (int)str_len(nm); w > 1 && fb_text_w(&CF_FONT_UI, nm, 1) > 37; w--)   /* (a long one: as far as it goes) */
            nm[w - 1] = 0;
        if (i) {
            fb_rect(x - 10, y + 30, 8, 1, FL_INK3);
            fb_rect(x - 5, y + 28, 1, 5, FL_INK3);
            fb_rect(x - 4, y + 29, 1, 3, FL_INK3);
        }
        fb_rbox(x, y + 23, 38, 15, 2, i ? cf_panel(2) : C_ACC(1));
        fb_text_c(&CF_FONT_UI, x + 19, y + 24, nm, i ? FL_INK2 : FL_BG, 1);
        if (!i && sec)
            fb_rect(x, y + 40, 38 * (int)(left > sec ? 0u : left / 10u) / (int)(sec / 10u), 1, C_ACC(1));
    }
    if (!sec)
        fb_text(&CF_FONT_UI, 72, y + 24, "goes with your chords", FL_INK2, 1);
}
static void dk_melody(int y)                     /* the more, the closer the notes: nothing, single ones, phrases, runs */
{
    static const uint8_t N[3][14][3] = {         /* (a place, a height, a length) */
        {{14, 6, 14}, {74, 9, 14}, {112, 4, 14}, {166, 8, 14}},
        {{0, 5, 8}, {10, 7, 8}, {20, 9, 18}, {68, 5, 8}, {78, 3, 8}, {88, 5, 24}, {134, 10, 8}, {144, 9, 8}, {154, 8, 8}, {164, 5, 22}},
        {{0, 2, 8}, {10, 4, 8}, {20, 6, 8}, {30, 8, 8}, {40, 10, 8}, {80, 10, 8}, {90, 8, 8}, {100, 6, 8}, {110, 4, 8}, {144, 3, 8}, {154, 5, 8},
         {164, 7, 8}, {174, 9, 8}}};
    int i, v = dk_at(DK_MELODY);
    const uint8_t (*p)[3] = N[dru.v[DV_MELODY] % DRN_NMELODY];
    dk_box(y, 58, DK_MELODY);
    for (i = 0; v && i < 14 && p[i][2]; i++) {
        fb_rect(24 + p[i][0], y + 52 - p[i][1] * 3, p[i][2], 3, C_ACC(1));
        fb_rect(24 + p[i][0], y + 52 - p[i][1] * 3, 2, 3, FL_INK);
    }
    for (i = 0; i < 3; i++)                      /* (how far in which of the three) */
        fb_rect(24 + i * 65, y + 54, clampi((v - i * 34) * 60 / 33, 0, 60), 1, C_ACC(2));
}
static void dk_pulse(int y)                      /* a bar of it */
{
    static const uint8_t N[DRN_NPULSE] = {0, 1, 2, 4, 8, 16, 32};
    int i, x, n = N[dru.v[DV_PULSE] % DRN_NPULSE], w = n ? 192 / n : 0;
    dk_box(y, 50, DK_PULSE);
    for (i = 0; i < n; i++)
        for (x = 0; x < w - (n > 8 ? 1 : 2); x++) {
            int h = 1 + (w - x) * (w - x) * 23 / (w * w);
            fb_rect(24 + i * w + x, y + 45 - h, 1, h, C_ACC(i & 1 && n > 1 ? 2 : 1));
        }
    if (!n)
        fb_rect(24, y + 44, 192, 1, FL_BG3);
}
static int drn_panel(void)
{
    if (drn_pads() || !dk_shows(dkt.i) || cf_bare)
        return 0;
    switch (dkt.i) {
    case DK_FILTER: dk_filter(Y_VIEW + 74); return 1;
    case DK_BLEND: dk_blend(Y_VIEW + 90); return 1;
    case DK_JOURNEY: dk_journey(Y_VIEW + 90); return 1;
    case DK_MELODY: dk_melody(Y_VIEW + 78); return 1;
    case DK_PULSE: dk_pulse(Y_VIEW + 86); return 1;
    default: return 0;
    }
}