/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower, Custom Edition: a loop's picture (its controls: cf_loopui.c), and the plaque on the top line. Included by
 * cf_screens.c after cf_seqv.c, whose flowers and colours it uses.
 *
 * Four beds under each other, a track each: its sound's name, and one bar of it, a place a step. What is played there grows
 * out of the soil on a stem, what lasts lies along it; the light goes over all four at once. The letters over them are the
 * ten loops. SEQ held: the track in the frame alone, large, each step over its own key */

static struct {
    uint32_t bars, at, first;                    /* the loop's bars; where it is now (1/24 of a beat); this time round
                                                  * began with this bar since it plays */
    uint8_t on, grow;                            /* it plays; its first take: it is as long as it has got */
} lpv;
static const uint8_t LPV_R[SQ_NTRK] = {TR0, TR0 + 1, TR0 + 2, TR0 + 3}, LPV_WHAT[SQ_NTRK] = {0, 1, 3, 2};
static sq_ink_t lpv_ink(uint32_t r)
{
    sq_ink_t k;
    k.ramp = LPV_R[r];
    k.eye = r == SQ_LAYER ? FL_R_COPPER : FL_R_FIRE;
    return k;
}
static void lpv_clock(const sq_pat_t *p)
{
    uint32_t bar = 0, tick = 0, ticks = 1;
    lpv.on = (uint8_t)sq_cursor_clock(&bar, &tick, &ticks);
    lpv.grow = sqk.on == 1u && sqk.pat == squ.pat && sqk.rolled;
    lpv.bars = lpv.grow || !sq_has(squ.pat) ? SQ_BARS : sq_len(p);
    lpv.first = lpv.on ? bar - bar % lpv.bars : 0u;
    lpv.at = lpv.on ? (bar % lpv.bars) * SQ_U + tick * SQ_U / ticks : 0u;
}
/* the angle of a cell, dx along and dy up from the middle, in the first quarter (0 .. 63) */
static uint32_t lpv_turn(uint32_t dx, uint32_t dy)
{
    int over = dx > dy;
    uint32_t t = over ? (dy << 8) / dx : (dx << 8) / dy, a = t * (8192u + (2847u * (256u - t) >> 8)) >> 16;
    a = over ? 64u - a : a;
    return a > 63u ? 63u : a;
}
/* the title, the ten letters (the one that is up in a box, those with something in them, the empty ones dim; under the one
 * that plays a line, under the one that comes next a blinking one), the tempo: the Click's place */
static void lpv_top(const char *t)
{
    char b[8];
    int i;
    fb_text_halo(&CF_FONT_UI, 6, Y_VIEW - 1, t, FL_INK, FL_BG, 2);
    b[1] = 0;
    for (i = 0; i < (int)SQ_NSEQ; i++) {
        int x = 86 + i * 12, up = i == squ.pat;
        b[0] = (char)('A' + i);
        if (up)
            fb_rbox(x, Y_VIEW + 4, 12, 15, cf_bare ? 0 : 3, C_ACC(1));
        fb_text_halo(&CF_FONT_UI, x + 6 - fb_text_w(&CF_FONT_UI, b, 1) / 2, Y_VIEW + 5, b,
                     up ? FL_BG : sq_has((uint32_t)i) ? FL_INK : FL_INK3, up ? C_ACC(1) : FL_BG, 1);
        if (cf_sn.sq_on && (cf_sn.sq_pat == i || (cf_sn.sq_next == i && (cu.now / 250u) & 1u)))
            fb_rect(x + 2, Y_VIEW + 20, 8, 2, FL_C(FL_R_SAND, cf_sn.sq_pat == i ? 0 : 1));
    }
    kint(b, cs.bpm, 0);
    i = fb_text_w(&CF_FONT_UI, b, 1);
    if (lpu.click)
        fb_rbox(231 - i, Y_VIEW + 5, i + 7, 13, 3, C_ACC(1));
    fb_text_halo(&CF_FONT_UI, 235 - i, Y_VIEW + 5, b, lpu.click ? FL_BG : FL_INK2, lpu.click ? C_ACC(1) : FL_BG, 1);
}
static const char *lpv_name(const sq_pat_t *p, uint32_t r)
{
    uint32_t e, pos;
    static cf_snd_t m;
    if (r == SQ_DRUMS)
        return sq_kit_name(p);
    if (sq_cur_pat() == squ.pat)
        return cf_snd[r].name;
    if (cfps_where(squ.pat, r, &e, &pos))
        return sq_snd_name(squ.pat, r);
    sq_home_at(sq_loopy(p) || sq_empty(p) ? CF_PART_CHORD : r, &e, &pos);   /* (none of its own yet: HOME's) */
    cf_snd_meta(e, pos, &m);
    return m.name;
}
static const char *lpv_says(const sq_pat_t *p, uint32_t r)   /* a bed with nothing in it, in the frame */
{
    if (sqk.on)
        return "play: it begins with you";
    if (r == SQ_DRUMS)
        return "[REC] tap a beat  [KNOB2] pick one";
    if (r == SQ_BASS && !sq_loopy(p))
        return "follows the chords  [REC] its own";
    return sq_has(squ.pat) ? "[REC] one more  [OCT-] for a bass" : "[REC] a loop begins";
}
static void lpv_bed(const sq_pat_t *p, uint32_t r, int y)
{
    int sel = !lpu.click && squ.trk == r, g = y + 25, st = (int)sq_dsteps(), w = 226 / st, all = st * w, i, pass;
    int has = sq_track_has(p, r), mute = (p->mute >> r) & 1, rec = sqk.on && sqk.trk == r && sqk.pat == squ.pat;
    uint32_t bar = 0, at = lpv.on ? lpv.at % SQ_U : 0xFFFFu, b0, e, n = sq_empty(p) ? 1u : sq_tbars(p, r);
    int now = lpv.on ? (int)(at * (uint32_t)st / SQ_U) : -1;
    sq_ink_t k = lpv_ink(r);
#define LPV_X(u) (7 + (int)((u) * (uint32_t)all / SQ_U))
    if (!sq_empty(p))
        bar = lpv.on ? sq_trk_bar(p, r, lpv.first + lpv.at / SQ_U) : sq_trk_plays(p, r, squ.bar) ? squ.bar : sq_ts(p, r);
    b0 = bar * SQ_U;
    fb_rect(0, y, FB_W, 27, sel ? C_BED(r) : FL_BG);
    for (i = 0; i < (int)cs.beats; i += 2)       /* (every other beat a shade up: one counts without counting) */
        fb_rect(7 + i * all / (int)cs.beats, y, all / (int)cs.beats, 25, sel ? FL_C(LPV_R[r], 3) : FL_BG1);
    fb_rect(0, y, 4, 27, FL_C(LPV_R[r], sel ? 1 : 2));
    if (sel && r == SQ_DRUMS && sq_roll_says())
        draw_chip_text(9, y - 2, sq_roll_says(), FL_INK);
    else
        fb_text(&CF_FONT_UI, 9, y - 2, lpv_name(p, r), mute ? FL_INK3 : sel ? FL_INK : FL_INK2, 1);
    for (i = 0; i < st; i++)                     /* the soil, lighter where a beat begins */
        fb_rect(7 + i * w, g, w - 1, 2, i == now ? FL_INK : FL_C(FL_R_COPPER, i * cs.beats % st ? 3 : 2));
    sq_dim = (uint8_t)mute;
    for (pass = 0; pass < 2 && (has || rec) && (r != SQ_DRUMS || lpv.grow); pass++)   /* what lasts, then the flowers over
                                                  * it (a free take's drums too) */
        for (e = 0; e < p->nev; e++) {
            const sq_ev_t *v = &p->ev[e];
            uint32_t s, z, a;
            int lit, x;
            if (v->trk != r || !sq_ev_on(v))
                continue;
            s = sq_ev_start(p, v);
            z = sq_ev_end(p, v);
            if (squ.ropen && squ.rtrk == r && squ.rpat == squ.pat && v->bar == squ.rbar && v->pos == squ.rpos && lpv.on && z < b0 + at)
                z = b0 + at;                     /* (held in the take: it grows) */
            if (z <= b0 || s >= b0 + SQ_U)
                continue;
            lit = !mute && lpv.on && b0 + at >= s && b0 + at < z;
            a = s > b0 ? s - b0 : 0u;
            x = LPV_X(a) + (s >= b0 ? 6 : 0);
            if (!pass) {
                if (z - s > SQ_U / (uint32_t)st)
                    fb_rect(x, g - 3, LPV_X((z < b0 + SQ_U ? z : b0 + SQ_U) - b0) - 3 - x, 3, sq_shade(LPV_R[r], lit ? 1 : 2));
            } else if (s >= b0 && lit && !cf_bare) {         /* it sounds: light round it, the bloom at its brightest */
                fb_rbox(x - 7, g - 15, 15, 15, 4, FL_C(LPV_R[r], 3));
                sq_flower(x, g - SQG_GND - 1, 14, LPV_WHAT[r], k, 0);
                fb_rect(x - 1, g - 11, 3, 3, FL_INK);
            } else if (s >= b0) {
                sq_flower(x, g - SQG_GND, 14, LPV_WHAT[r], k, lit * 2);
            }
        }
    for (i = 0; has && r == SQ_DRUMS && i < st; i++) {   /* the drums: what carries the beat tall, the rest low */
        int big = 0, any = 0, x = 7 + i * w + 6 + (i & 1 ? p->swing * w / 200 : 0);
        for (e = 0; e < SQ_NLANE; e++)
            if (p->hit[e][bar] & SQ_HIT(i)) {
                any = 1;
                big |= e < 3u || p->hit[e][bar] & SQ_ACC(i) ? 1 : 0;
            }
        if (any && i == now && !mute && !cf_bare)
            fb_rbox(x - 7, g - 15, 15, 15, 4, FL_C(LPV_R[r], 3));
        if (any)
            sq_flower(x, g - SQG_GND, 14, LPV_WHAT[r], k, cf_bare && i == now && !mute ? 2 : !big);
    }
    sq_dim = 0;
    if (sel && !has && (!rec || cf_sn.sq_hold))
        draw_chip_text(12, y + 11, lpv_says(p, r), FL_INK2);
    if (rec) {
        char b[8];
        str_cpy(b, "REC", sizeof b);
        if (cf_sn.sq_hold)
            str_cpy(b, "..", sizeof b);
        else if (cf_sn.sq_cin)                   /* (its count-in) */
            kint(b, (int)((cf_sn.sq_cin + 95u) / 96u), 0);
        fb_rbox(208, y, 27, 11, 2, C_WARN(sqk.rolled ? 2 : 3));
        fb_text_c(&CF_FONT_UI, 222, y - 1, b, FL_INK, 1);
    } else {
        fb_rect(210, y + (squ.mix ? 3 : 4), 24, squ.mix ? 5 : 3, FL_BG3);
        fb_rect(210, y + (squ.mix ? 3 : 4), (int)sq_level_in(squ.pat, r) * 24 / 127, squ.mix ? 5 : 3,
                squ.mix || sel ? FL_C(LPV_R[r], 1) : FL_INK3);
    }
    if (mute)
        fb_text_r(&CF_FONT_UI, 204, y - 2, "off", C_ACC(1), 1);
    else if (has && n > 1u)                      /* its bars, the one shown bright */
        for (e = 0; e < n; e++)
            fb_rect(204 - 5 * (int)(n - e), y + 4, 4, 3, e + sq_ts(p, r) == bar ? FL_INK2 : FL_BG3);
#undef LPV_X
}
/* SEQ held: a bar of the track in the frame, its steps over the keys that are them */
static void lpv_steps(const sq_pat_t *p)
{
    uint32_t held = 0, m, r = squ.trk;
    int st = (int)sq_dsteps(), w = 240 / st, g = Y_VIEW + 118, i, now = -1;
    sq_ink_t k = r == SQ_DRUMS ? sq_lane_ink(squ.lane) : lpv_ink(r);
    char b[24];
    m = sq_empty(p) ? 0u : r == SQ_DRUMS ? p->hit[squ.lane % SQ_NLANE][squ.bar] : sq_bar_mask(p, r, squ.bar, &held);
    if (lpv.on && !sq_empty(p) && sq_trk_bar(p, r, lpv.first + lpv.at / SQ_U) == squ.bar)
        now = (int)(lpv.at % SQ_U * (uint32_t)st / SQ_U);
    fb_rbox(4, Y_VIEW + 27, 232, 16, 3, cf_panel(1));
    fb_rect(4, Y_VIEW + 29, 3, 12, FL_C(LPV_R[r], 1));
    fb_text(&CF_FONT_UI, 12, Y_VIEW + 28, lpv_name(p, r), FL_INK, 1);
    b[0] = 0;
    if (r == SQ_DRUMS)
        str_cpy(b, sq_lane_name(squ.lane), 14);
    str_cpy(b + str_len(b), r == SQ_DRUMS ? "  bar " : "bar ", 7);
    kint(b + str_len(b), sq_empty(p) ? 1 : (int)(squ.bar - sq_ts(p, r)) + 1, 0);
    fb_text_r(&CF_FONT_UI, 230, Y_VIEW + 28, b, FL_C(LPV_R[r], 1), 1);
    fb_rect(0, Y_VIEW + 45, FB_W, 95, FL_BG);
    draw_chip_text_c(Y_VIEW + 46, "[SELECT] bar  [ALGO] track  [EDIT] more", FL_INK3);
    for (i = 0; i < st; i++) {
        int x = i * w, cx = x + w / 2, h;
        if (i * cs.beats % st == 0) {
            char d[4];
            kint(d, i * cs.beats / st + 1, 0);
            fb_text_c(&CF_FONT_UI, cx + 1, g + 6, d, FL_INK2, 1);
        }
        fb_rect(x + 1, g, w - 2, 3, FL_C(FL_R_COPPER, i * cs.beats % st ? 3 : 2));
        if ((held >> i) & 1u)
            fb_rect(x - w / 2, g - 3, w, 3, FL_C(FL_R_LIME, 2));
        if ((m >> i) & 1u) {
            h = r != SQ_DRUMS || m & SQ_ACC(i) ? 38 : 26;
            if (cf_bare) {
                fb_rect(x + 1, g - 30, w - 2, 28, FL_C(LPV_R[r], h > 30 || r != SQ_DRUMS ? 1 : 2));
                goto lit;
            }
            fb_rect(cx - 1, g - h + 8, 2, h - 8, FL_C(FL_R_LIME, 1));
            fb_rect(cx + 1, g - 8, 3, 2, FL_C(FL_R_LIME, 0));
            sq_sprite_z(cx - 7, g - h - 4, sq_head(LPV_WHAT[r], 1), 7, 7, k, 2);
        } else if (!((held >> i) & 1u)) {
            fb_rect(cx, g - 3, 1, 3, FL_C(FL_R_LIME, 3));
        }
    lit:
        if (i == now)
            fb_rect(x + 1, g + 4, w - 2, 2, FL_INK);
    }
}
static void draw_loop(void)
{
    static const char *const H[2] = {"GLO", "help"};
    const sq_pat_t *p = sq_cur();
    char t[8];
    uint32_t r;
    draw_land();
    lpv_clock(p);
    str_cpy(t, squ.stp ? "Steps" : lpu.click ? "Click" : "Loop", sizeof t);
    if (squ.ocpy) {                              /* (OCT+ held, SELECT turned: the copy's way) */
        str_cpy(t, "A to A", sizeof t);
        t[0] = (char)('A' + squ.ofrom % SQ_NPAT);
        t[5] = (char)('A' + squ.pat % SQ_NPAT);
    }
    lpv_top(t);
    if (squ.stp) {
        lpv_steps(p);
    } else {
        fb_rect(0, Y_VIEW + 26, FB_W, 114, FL_BG);
        for (r = 0; r < SQ_NTRK; r++)
            lpv_bed(p, r, Y_VIEW + 27 + (int)r * 28);
    }
    draw_sq_clearing(p);
    draw_hints(H, 1);
    if (squ.help || squ.help_hold)
        draw_sq_help();
}

/* ------------------------------------------------------------ the plaque --- */
/* its right edge at xr: a take red, its count-in a red frame's; what would play pale. Returns its left edge */
static int lp_plaque_chip(int xr, const char *b, uint32_t kind)
{
    int rec = kind == LPQ_REC || kind == LPQ_RECIN, w = fb_text_w(&CF_FONT_UI, b, 1) + (rec ? 12 : 14), x = xr - w;
    uint8_t c = kind == LPQ_REC ? FL_INK : rec ? C_WARN(1) : kind == LPQ_PALE ? FL_INK3 : C_ACC(0);
    fb_rbox(x, Y_TOP + 2, w, 11, 2, kind == LPQ_REC ? C_WARN(2) : kind == LPQ_PLAY ? cf_panel(2) : FL_BG2);
    if (rec)
        fb_rect(x + 3, Y_TOP + 5, 4, 4, c);
    else
        draw_icon1(x + 2, Y_TOP + 4, SCR_SEQ, c);
    fb_text(&CF_FONT_UI, x + (rec ? 9 : 11), Y_TOP + 1, b, kind == LPQ_REC ? FL_INK : kind == LPQ_PALE ? FL_INK3 : FL_INK2, 1);
    return x;
}
static int lp_plaque_top(void)                   /* a take on a loop's page, over the hints. 1: it is there */
{
    char b[24];
    if (tabs_up())
        return 0;
    uint32_t kind = lp_plaque(b, sizeof b);
    if ((kind != LPQ_REC && kind != LPQ_RECIN) || !sq_page(cu.scr))
        return 0;
    lp_plaque_chip(top_edge() - 4, b, kind);
    return 1;
}
