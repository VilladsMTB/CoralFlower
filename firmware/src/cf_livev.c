/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the live effects' picture (cf_liveui.c): a flower bed over the sixteen lower keys, each
 * effect's flower over its key, its name on the way down to it, the three in one colour. Held, the flower opens and stands
 * tall; one of the time's drops its petals each time its slice comes round. Included in cf_screens.c after cf_presetv.c. */

static void draw_live(void)
{
    static const char *const NAME[16] = {"1/4", "1/8", "1/16", "1/32", "Back", "Slow", "Fast", "Stop",
                                         "Gate", "Chop", "Pump", "Dive", "Rise", "Tele", "Bits", "Cut"};
    static const char *const ALONE[16] = {"Loop 1/4", "Loop 1/8", "Loop 1/16", "Loop 1/32", "Backwards", "Half speed", "Double speed",
                                          "Tape stop", "Gate 1/8", "Gate 1/16", "Pump", "Dive", "Rise", "Telephone", "Few bits",
                                          "Silence"};
    static const uint8_t PART[8] = {0, 1, 2, 3, 1, 0, 2, 0};     /* (a slice is a beat >> this: cf_live.c) */
    const int yn = Y_VIEW + H_VIEW - 28, yg = yn - 2;            /* the names' first row; the ground */
    char b[24];
    int i;
    fl_backdrop(&flo, &fl_cv);
    draw_plant(Y_VIEW);
    fb_veil(Y_VIEW, H_VIEW, FL_BG);
    if (lvu.now[0] && lvu.now[1]) {
        str_cpy(b, NAME[(lvu.now[0] - 1) & 7], sizeof b);
        str_cpy(b + str_len(b), " + ", 4);
        str_cpy(b + str_len(b), NAME[8 + ((lvu.now[1] - 1) & 7)], 8);
        draw_head(b);
    } else if (lvu.now[0] | lvu.now[1]) {
        draw_head(ALONE[(lvu.now[0] ? lvu.now[0] - 1 : 7 + lvu.now[1]) & 15]);
    } else {
        draw_head("Live FX");
        fb_text_halo(&CF_FONT_UI, 6, HEAD_LINE, lvu.latch ? "a key: on, again: off" : "as long as you hold a key", FL_INK2, FL_BG, 1);
    }
    for (i = 0; i < 16; i++) {
        int px = i * 15 + 7, e = lvu.g[i], y;
        const uint32_t hue = (uint32_t)i % 12u;
        fb_rect(px, yg, 1, i & 1 ? 4 : 18, FL_C(FL_R_LIME, 3));
        y = pv_stem(px, yg, (uint32_t)i, 10 + i * 7 % 4 * 5 + e * (34 - i * 7 % 4 * 5) / 255, e > 90 ? 7 : 5, 1 + (e > 90) + (e > 200), hue,
                    i < 8 ? 2 : 1);
        if (e == 255 && i < 7) {
            uint32_t each = 60000u / (cs.bpm < 20u ? 20u : cs.bpm) >> PART[i];
            pv_petals(px, y, (cu.now - lvu.t) % (each ? each : 1u), hue);
        }
    }
    for (i = 0; i < 16; i++) {
        int w = fb_text_w(&CF_FONT_UI, NAME[i], 1), x = clampi(i * 15 + 7 - w / 2, 0, 240 - w);
        fb_text_halo(&CF_FONT_UI, x, i & 1 ? yn : yn + 13, NAME[i], lvu.g[i] > 90 ? FL_INK : FL_C(fl_plant_ramp((uint32_t)i % 12u), 0),
                     FL_BG, 1);
    }
}
