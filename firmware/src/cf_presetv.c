/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the presets' picture (cf_preset.c): a window sill, sixteen pots on it, each over its key.
 * What is kept grows in its pot, every sound its own flower; the last one taken stands tallest, in the interface's
 * colour. A key held: the flower grows as long as it has to be held. Included in cf_screens.c, after cf_loopv.c. */

#define PV_SILL (Y_VIEW + 119)

static int draw_tag(int x, const char *s)        /* a small lit label that ends at x; where the next one ends */
{
    int w = fb_text_w(&CF_FONT_UI, s, 1) + 6;
    fb_rbox(x - w, HEAD_LINE + 1, w, 11, 2, C_ACC(1));
    fb_text(&CF_FONT_UI, x - w + 3, HEAD_LINE, s, FL_BG, 1);
    return x - w - 4;
}
static void pv_pot(int cx, int on, int here)     /* 11 wide, on the sill */
{
    static const char *const POT[9] = {"aaaaaaaaaab", "abbbbbbbbbc", ".abbbbbbbc.", ".abbbbbbbc.", ".abbbbbbcc.",
                                       ".abbbbbbcc.", "..abbbbcc..", "..abbbbcc..", "..bbbcccc.."};
    int i, j;
    if (cf_bare) {
        fb_rect(cx - 5, PV_SILL - 5, 11, 3, on ? FL_INK3 : FL_BG3);
        return;
    }
    for (j = 0; j < 9; j++)
        for (i = 0; i < 11; i++) {
            int s = POT[j][i] - 'a';
            if (s < 0)
                continue;
            fb_pset(cx - 5 + i, PV_SILL - 9 + j, here ? C_ACC(s) : on ? FL_C(FL_R_COPPER, s + 1) : s ? FL_BG2 : FL_BG3);
        }
}
/* a flower h tall on its stem from px, y, the i-th of them (each sways in its own time); its head n x n, z pixels to one of
 * its (0: none yet). Its head's middle row */
static int pv_stem(int px, int y, uint32_t i, int h, int n, int z, uint32_t hue, int kind)
{
    int bow = fl_fsin((int)(cu.now >> 3) + (int)i * 157) * (n > 5 ? 6 : 3) / 16384, top = px, j;
    h &= ~1;
    if (cf_bare) {
        fb_rect(px - 5, y + 2 - h, 11, h, FL_C(sq_root_ink(hue).ramp, 1));
        return y - h;
    }
    for (j = 0; j < h; j += 2) {
        top = px + bow * j / h;
        fb_rect(top - 1, y - j - 2, 2, 2, FL_C(FL_R_LIME, j < 6 ? 2 : 1));
        if (j % 12 == 6 && j + 6 < h) {          /* a leaf on this side, then on that */
            int s = j % 24 == 6 ? 1 : -1;
            fb_rect(top - 1 + 2 * s, y - j - 2, 2, 2, FL_C(FL_R_LIME, 1));
            fb_rect(top - 1 + 4 * s, y - j - 4, 2, 2, FL_C(FL_R_LIME, 0));
        }
    }
    y -= h + n * z / 2;
    if (z)
        sq_sprite_z(top - n * z / 2, y - n * z / 2, sq_head(kind, n > 5), n, n, sq_root_ink(hue), z);
    return y;
}
/* GLOBAL > Mix: a pot for each part, its flower as tall as the part is loud */
static void draw_sill(void)
{
    fb_rect(0, PV_SILL, FB_W, 1, FL_C(FL_R_COPPER, 1));
    fb_rect(0, PV_SILL + 1, FB_W, 2, FL_C(FL_R_COPPER, 2));
    fb_rect(0, PV_SILL + 3, FB_W, 1, FL_C(FL_R_COPPER, 3));
}
static void view_mix(int x0)
{
    static const uint8_t HUE[4] = {0, 5, 8, 3};
    int i;
    draw_sill();
    for (i = 0; i < 4; i++) {
        int x = x0 + 18 + 60 * i, here = cu.knob_ms[i] && (cu.knob_last & 3u) == (uint32_t)i;
        const char *s = i < 2 ? cf_snd[i ? CF_PART_BASS : CF_PART_CHORD].name : i == 2 ? DRN_TYPE[dru.v[DV_SOUND] % DRN_NTYPE].name : sq_kit_name(&sq_drn.p);
        char b[9];
        str_cpy(b, s, sizeof b);
        if (cf_bare) {
            int h2 = mix_at(i) * 3 / 4;
            fb_rect(x - 9, PV_SILL - 77, 18, 75, FL_BG2);
            fb_rect(x - 9, PV_SILL - 2 - h2, 18, h2, FL_C(LPV_R[i], 1));
        } else {
        pv_pot(x, 1, here);
        pv_stem(x, PV_SILL - 9, (uint32_t)i, mix_at(i) * 58 / 100, mix_at(i) ? 7 : 5, mix_at(i) ? 2 : 1, HUE[i], i & 1);
        }
        fb_text_c(&CF_FONT_UI, x, PV_SILL + 5, b, here ? FL_INK : FL_INK2, 1);
    }
}
static int pv_flower(int px, uint32_t i, int g, int here)   /* pot i's, grown g of 256 */
{
    const pre_ix_t *x = &pre.ix[i];
    return pv_stem(px, PV_SILL - 9, i, (here ? 40 : 14 + x->hue % 4 * 6) * g >> 8, here ? 7 : 5, g > 150 ? 2 : g > 60, x->hue, x->kind);
}
static void pv_petals(int x, int y, uint32_t ms, uint32_t hue)   /* they fly off as it opens, and fall */
{
    int k, r = 8 + (int)ms / 24, s = ms < 260u ? 0 : ms < 480u ? 1 : 2;
    for (k = 0; k < 11 && ms < 700u; k++)
        fb_rect(x + (fl_fcos(k * 93) * (r + (k & 3) * 2) >> 14), y + (fl_fsin(k * 93) * r >> 14) + (int)(ms * ms / 30000u),
                s < 2 ? 2 : 1, s < 2 ? 2 : 1, FL_C(sq_root_ink(hue).ramp, s));
}
static void draw_presets(void)
{
    static const char *const HELP[] = {"tap a key: take its preset", "tap it again: all as before",
                                       "hold a key: keep all as it is", "hold [SAVE], tap a key: silent",
                                       "[PRESETS] the next one", "[SEL] empty it  again: back",
                                       "one sound alone: [EDIT] [SAVE]", "[GLO] close", 0};
    static const char *const TOP[2] = {"GLO", "help"};
    const uint32_t at = pre.at % PRE_N, held = pre.key && !pre.fired ? cu.now - pre.t : 0u;
    const pre_ix_t *x = &pre.ix[at];
    uint32_t i;
    char b[16];
    draw_land();
    /* the one last touched: its sound's name, how it plays; none yet: what this is */
    if (cx.preset || pre.used || pre.back) {
        draw_head(x->on ? x->name : held ? "New" : "Empty");
        if (x->on) {
            int xr = 234;
            if (x->keys || x->quant == CF_Q_OFF) {
                str_cpy(b, x->keys ? "Keys" : "every key", sizeof b);
            } else {
                kpc(b, x->tonic);
                str_cpy(b + str_len(b), " ", 2);
                str_cpy(b + str_len(b), CF_SCALES[x->scale].shrt, 8);
            }
            fb_text_halo(&CF_FONT_UI, 6, HEAD_LINE, b, FL_INK2, FL_BG, 1);
            if (x->rings)
                xr = draw_tag(xr, "DRONE");
            if (x->arp)
                draw_tag(xr, "ARP");
        }
    } else {
        draw_head("Presets");
        fb_text_halo(&CF_FONT_UI, 6, HEAD_LINE, "A pot keeps it all: the sounds,", FL_INK2, FL_BG, 1);
        fb_text_halo(&CF_FONT_UI, 6, HEAD_LINE + 14, "the key, effects, arp and drone", FL_INK2, FL_BG, 1);
    }
    /* the sill, the pots */
    draw_sill();
    for (i = 0; i < PRE_N; i++) {
        int px = (int)i * 15 + 7, here = cx.preset == i + 1u && pre.ix[i].on, g = pre.ix[i].on ? 256 : 0, y;
        uint32_t since = cu.now - pre.act;
        if (held && i == at) {                   /* (what was there goes first, then it grows) */
            int p = held >= PRE_HOLD_MS ? 256 : (int)(held * 256u / PRE_HOLD_MS);
            g = pre.ix[i].on ? (p < 90 ? 256 - p * 256 / 90 : (p - 90) * 200 / 166) : p * 200 >> 8;
        } else if (i == at && g && pre.act && since < 260u) {
            g = 200 + (int)since * 56 / 260;
        }
        pv_pot(px, pre.ix[i].on || (held && i == at), here || (held && i == at));
        y = pv_flower(px, i, g, here || (held && i == at));
        if (i == at && here && pre.act && since < 700u)
            pv_petals(px, y, since, pre.ix[i].hue);
    }
    if (pre.help) {
        draw_help(HELP);
        return;
    }
    draw_hints(TOP, 1);
    draw_chip_text_c(Y_VIEW + H_VIEW - 14, held > 200u ? "hold on .." :
                     pre.changed && cx.preset == at + 1u ? "changed   hold: keep it" :
                     pre.back == 2 ? (x->on ? "kept!  [SEL] undoes it" : "[SEL] brings it back") :
                     !x->on ? "hold the key to fill this pot" :
                     cx.preset != at + 1u ? "tap: take it   hold: keep yours" :
                     pre.back == 1 ? "tap it again: all as before" : "[SAVE] back and play", FL_INK2);
}
