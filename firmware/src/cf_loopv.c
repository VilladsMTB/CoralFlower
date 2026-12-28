/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower, Custom Edition: LOOP's picture (its controls: cf_loopui.c), and the plaque on the top line. Included by
 * cf_screens.c after cf_seqv.c, whose signs and colours it uses.
 *
 * A loop is a ring: its time goes round clockwise from the top. Each layer is a band of it, the first outermost, inside
 * the third the Drums, in three rows (what rings, what cracks, what thumps). A chord or a note is an arc in the
 * colour its root gives the plant's blooms, brighter where it begins; a drum's hit a dot in the drum's. A layer shorter
 * than the loop is drawn again as often as it goes round, dimmer. In the middle a lily pad floats on the beat */

#define LR_X 172                                 /* the middle; the cells are 2 x 2 px, as the plant's, LR_N out */
#define LR_Y (Y_VIEW + 64)
#define LR_N 29
enum { LB_CHORDS, LB_BASS, LB_LAYER, LB_RING, LB_CRACK, LB_THUMP, LB_N };
#define lpv_map sq_drn.room.map                  /* a band's colour by the angle, 256 round (cf_seqp.c) */
_Static_assert(LB_N == 6, "its bands");
static struct {
    uint32_t all;                                /* the time once round, as drawn: it glides to the loop's own */
    uint32_t bars, at, first;                    /* the loop's bars; where it is now (1/24 of a beat); this time round
                                                  * began with this bar since it plays */
    uint32_t ms;
    uint8_t on, grow;                            /* it plays; its first take: it is as long as it has got */
} lpv;
static void draw_frog(int x, int y);              /* (cf_nightv.c) */
static uint32_t lpv_a(uint32_t u) { u = u * 256u / lpv.all; return u < 256u ? u : 256u; }

static void lpv_clock(const sq_pat_t *p)
{
    uint32_t bar = 0, tick = 0, ticks = 1, to, dt = cu.now - lpv.ms;
    int32_t d;
    lpv.on = (uint8_t)sq_cursor_clock(&bar, &tick, &ticks);
    lpv.grow = sqk.on == 1u && sqk.pat == squ.pat && sqk.rolled;
    lpv.bars = lpv.grow || !sq_has(squ.pat) ? SQ_BARS : sq_len(p);
    lpv.first = lpv.on ? bar - bar % lpv.bars : 0u;
    lpv.at = lpv.on ? (bar % lpv.bars) * SQ_U + tick * SQ_U / ticks : 0u;
    to = lpv.bars * SQ_U;
    d = (int32_t)(to - lpv.all);
    if (dt > 400u || !lpv.all || (d < 4 && d > -4))
        lpv.all = to;                            /* (just opened: there) */
    else
        lpv.all = (uint32_t)((int32_t)lpv.all + d * (int32_t)(dt < 90u ? dt : 90u) / 120);
    lpv.ms = cu.now;
}
static void lpv_arc(uint8_t *m, uint32_t u0, uint32_t u1, uint8_t c)
{
    uint32_t a = lpv_a(u0), z = lpv_a(u1);
    for (; a < z; a++)
        m[a] = c;
}
static uint8_t lpv_lit(uint8_t c)                /* a shade lighter: where the time has just been */
{
    return c >= FL_BG1 && c < FL_BG3 ? (uint8_t)(c + 1u) : c >= FL_C(0, 0) && ((c - FL_C(0, 0)) & 3u) ? (uint8_t)(c - 1u) : c;
}
/* a band before anything grows in it: a groove, a notch at every bar line; what a first take has not reached yet dark */
static void lpv_groove(uint8_t *m, uint8_t c)
{
    uint32_t b;
    lpv_arc(m, 0, lpv.all, FL_BG1);
    lpv_arc(m, 0, lpv.grow ? lpv.at : lpv.bars * SQ_U, c);
    for (b = 0; b < lpv.bars; b++)
        if (lpv_a(b * SQ_U) < 256u)
            m[lpv_a(b * SQ_U)] = FL_BG;
}
static void lpv_notes(const sq_pat_t *p, uint32_t trk, uint8_t *m)
{
    uint32_t b, i, own = sq_tbars(p, trk);
    int mute = (p->mute >> trk) & 1;
    for (b = 0; b < lpv.bars; b++) {
        uint32_t tb = sq_trk_bar(p, trk, lpv.first + b);
        for (i = 0; i < p->nev; i++) {
            const sq_ev_t *e = &p->ev[i];
            uint32_t s, z, a, sh, r;
            if (e->trk != trk || e->bar != tb || !sq_ev_on(e))
                continue;
            s = b * SQ_U + e->pos;
            z = s + e->len;
            if (squ.ropen && squ.rtrk == trk && squ.rpat == squ.pat && e->bar == squ.rbar && e->pos == squ.rpos && lpv.at > z)
                z = lpv.at;                      /* (held in the take: it grows) */
            r = sq_root_ink(sqv_root(i)).ramp;
            sh = b >= own ? 3u : lpv.on && lpv.at >= s && lpv.at < z ? 1u : 2u;
            lpv_arc(m, s, z, mute ? FL_BG3 : FL_C(r, sh));
            a = lpv_a(z);
            if (a < 256u && a > lpv_a(s) + 4u)
                m[a - 1u] = FL_BG;               /* (its end) */
            for (a = lpv_a(s), z = a + 3u; a < z && a < 256u; a++)
                m[a] = mute ? FL_INK3 : FL_C(r, sh - 1u);
        }
    }
}
static void lpv_drums(const sq_pat_t *p)
{
    static const uint8_t ROW[SQ_NLANE] = {LB_THUMP, LB_CRACK, LB_CRACK, LB_RING, LB_RING, LB_THUMP, LB_CRACK, LB_CRACK,
                                          LB_CRACK, LB_RING, LB_RING};
    uint32_t b, l, i, k, st = sq_dsteps(), su = SQ_U / st, own = sq_tbars(p, SQ_DRUMS);
    int mute = (p->mute >> SQ_DRUMS) & 1;
    for (b = 0; b < lpv.bars; b++) {
        uint32_t tb = sq_trk_bar(p, SQ_DRUMS, lpv.first + b);
        for (l = SQ_NLANE; l--;) {               /* (the kick, the snare and the hat over what shares their rows) */
            uint32_t h = p->hit[l][tb], r = sq_lane_ink(l).ramp;
            for (i = 0; i < st; i++) {
                uint32_t a;
                if (!(h & SQ_HIT(i)))
                    continue;
                a = lpv_a(b * SQ_U + i * su + (i & 1u ? p->swing * su / 200u : 0u));
                for (k = 0; k < 3u && a + k < 256u; k++)
                    lpv_map[ROW[l]][a + k] = mute ? FL_INK3 : FL_C(r, (h & SQ_ACC(i) ? 0u : 1u) + (b >= own ? 1u : 0u));
            }
        }
    }
}
static void lpv_cell(int i, int j, uint8_t c)
{
    if (c != FL_BG)
        fb_rect(LR_X + 2 * i, LR_Y + 2 * j, 2, 2, c);
}
/* the angle of a cell, dx along and dy up from the middle, in the first quarter (0 .. 63) */
static uint32_t lpv_turn(uint32_t dx, uint32_t dy)
{
    int over = dx > dy;
    uint32_t t = over ? (dy << 8) / dx : (dx << 8) / dy, a = t * (8192u + (2847u * (256u - t) >> 8)) >> 16;
    a = over ? 64u - a : a;
    return a > 63u ? 63u : a;
}
static void lpv_ring(const sq_pat_t *p)
{
    /* the bands' edges, their distance from the middle squared, in half cells */
    static const uint16_t IN[LB_N] = {2401, 1681, 1024, 676, 502, 353}, OUT[LB_N] = {3364, 2116, 1444, 864, 666, 493};
    uint32_t b, i, j, a, q;
    for (b = 0; b < LB_N; b++) {
        uint32_t trk = b < SQ_DRUMS ? b : SQ_DRUMS;
        lpv_groove(lpv_map[b], sqk.on && sqk.trk == trk && sqk.pat == squ.pat ? C_WARN(3) :
                   !lpu.click && squ.trk == trk ? FL_BG3 : FL_BG2);
        if (trk < SQ_DRUMS && !sq_empty(p))
            lpv_notes(p, trk, lpv_map[b]);
    }
    if (!sq_empty(p))
        lpv_drums(p);
    for (b = 0; lpv.on && b < LB_N; b++)         /* (the time's glow, brightest where it is) */
        for (i = 0; i < 12u; i++) {
            uint8_t *c = &lpv_map[b][(lpv_a(lpv.at) - i) & 255u];
            *c = lpv_lit(i < 4u ? lpv_lit(*c) : *c);
        }
    for (j = 0; j <= LR_N; j++) {                /* (dark behind it, a cell more all round) */
        for (i = LR_N + 1; i && (2u * i - 1u) * (2u * i - 1u) + (2u * j + 1u) * (2u * j + 1u) > 3500u; i--)
            ;
        fb_rect(LR_X - 2 * (int)i, LR_Y + 2 * (int)j, 4 * (int)i, 2, FL_BG);
        fb_rect(LR_X - 2 * (int)i, LR_Y - 2 - 2 * (int)j, 4 * (int)i, 2, FL_BG);
    }
    for (j = 0; j < LR_N; j++)
        for (i = 0; i < LR_N; i++) {
            q = (2u * i + 1u) * (2u * i + 1u) + (2u * j + 1u) * (2u * j + 1u);
            for (b = 0; b < LB_N && q < IN[b]; b++)
                ;
            if (b == LB_N || q >= OUT[b])
                continue;
            a = lpv_turn(2u * i + 1u, 2u * j + 1u);
            lpv_cell((int)i, -1 - (int)j, lpv_map[b][a]);
            lpv_cell((int)i, (int)j, lpv_map[b][127u - a]);
            lpv_cell(-1 - (int)i, (int)j, lpv_map[b][128u + a]);
            lpv_cell(-1 - (int)i, -1 - (int)j, lpv_map[b][255u - a]);
        }
}
/* the middle: the lily pad, its flower in the loop's colour; a count-in's beats, a first take's bars, a take's red dot */
static void lpv_pad(void)
{
    int beat = cf_sn.running && (int32_t)(cf_sn.now_ms - cf_sn.beat_ms) < 130, i, j, rec = sqk.on && sqk.pat == squ.pat;
    uint32_t q, r = beat ? 256u : 225u;
    sq_ink_t k = sq_root_ink(squ.pat * 7u);
    char d[4];
    d[0] = 0;
    if (cf_sn.sq_rec != 0xFFu && cf_sn.sq_cin)
        kint(d, (int)((cf_sn.sq_cin + 95u) / 96u), 0);
    else if (lpv.grow)
        kint(d, (int)(lpv.at / SQ_U) + 1, 0);
    for (j = -8; j < 8; j++)
        for (i = -8; i < 8; i++) {
            q = (uint32_t)((2 * i + 1) * (2 * i + 1) + (2 * j + 1) * (2 * j + 1));
            if (rec && !d[0] && q < (beat ? 60u : 36u))
                lpv_cell(i, j, C_WARN(beat && q < 20u ? 0 : 1));
            else if (q < r && !(j < -1 && i >= 0 && i <= (-j - 1) / 2))   /* (the pad's notch) */
                lpv_cell(i, j, FL_C(FL_R_LIME, q > r - 64u ? 2 : 3));
        }
    if (d[0]) {
        fb_text_halo(&CF_FONT_UI, LR_X - fb_text_w(&CF_FONT_UI, d, 2) / 2, LR_Y - 14, d, C_WARN(1), FL_BG, 2);
    } else if (!rec && ngt_frog()) {
        draw_frog(LR_X - 11, LR_Y - 10);
    } else if (!rec) {
        for (j = 0; j < 7; j++)
            for (i = 0; i < 7; i++) {
                char c = SQ_BLOOM7[j][i];
                if (c != '.')
                    fb_rect(LR_X - 7 + 2 * i, LR_Y - 7 + 2 * j, 2, 2, c >= 'e' ? FL_C(k.eye, c - 'e') :
                            FL_C(k.ramp, c - 'a' + (sq_has(squ.pat) ? 0 : 2)));
            }
    }
}
/* a metronome, 11 x 11, its hand from side to side with the beat */
static void lpv_click(int x, int y, uint8_t c, uint8_t hand)
{
    int side = !cf_sn.running ? 0 : cf_sn.beats_done & 1u ? 3 : -3;
    fb_line(x + 4, y, x + 1, y + 10, c);
    fb_line(x + 6, y, x + 9, y + 10, c);
    fb_hline(x + 4, y, 3, c);
    fb_hline(x + 1, y + 10, 9, c);
    fb_line(x + 5, y + 8, x + 5 + side, y + 2, hand);
}
/* the layers and the Click, the one in the frame lit; a layer's bars a square each, the one that sounds bright */
static void lpv_rows(const sq_pat_t *p)
{
    uint32_t r, blink = (cu.now / 250u) & 1u;
    for (r = 0; r <= SQ_NTRK; r++) {
        int y = Y_VIEW + 50 + (int)r * 15, click = r == SQ_NTRK, sel = click ? lpu.click : !lpu.click && squ.trk == r;
        int mute = click ? !cf_click_level() : (p->mute >> r) & 1, has = click || sq_track_has(p, r);
        int rec = sqk.on && sqk.trk == r && sqk.pat == squ.pat;
        char s[8];
        uint32_t i, n;
        uint8_t under = sel ? cf_panel(2) : FL_BG;
        if (sel)
            fb_rbox(4, y, 106, 14, 3, under);
        if (click)
            lpv_click(9, y + 2, FL_INK3, mute ? FL_INK3 : C_ACC(0));
        else
            sq_track_icon(9, y + 2, r == SQ_DRUMS ? r : SQ_LAYER, r == SQ_DRUMS ? sq_lane_ink(0) : sq_root_ink(r * 4u));
        fb_text_halo(&CF_FONT_UI, 24, y - 1, click ? "Click" : sq_trk_name(r), sel ? FL_INK : mute ? FL_INK3 : FL_INK2, under, 1);
        if (rec) {
            if (sqk.rolled || blink)
                fb_rbox(98, y + 4, 6, 6, 2, C_WARN(1));
            continue;
        }
        if (has && !click && !mute) {
            n = sq_tbars(p, r);
            for (i = 0; i < n; i++)
                fb_rect(106 - 5 * (int)(n - i), y + 5, 4, 4, lpv.on && i + sq_ts(p, r) ==
                        sq_trk_bar(p, r, lpv.first + lpv.at / SQ_U) ? C_ACC(0) : FL_INK3);
            continue;
        }
        if (mute)
            str_cpy(s, "off", sizeof s);             /* (as the click's; "muted" ran into the layer's name) */
        else if (click)
            kint(s, (int)cf_click_level(), "%");
        else
            continue;                            /* (nothing there yet: nothing to say) */
        fb_text_halo(&CF_FONT_UI, 106 - fb_text_w(&CF_FONT_UI, s, 1), y - 1, s, mute && !click ? C_ACC(1) : FL_INK2, under, 1);
    }
}
static const char *lpv_caption(const sq_pat_t *p)
{
    if (sqk.on)
        return !sqk.rolled ? "[REC] call it off" : sqk.on == 1u ? "[REC] the loop is this long" : "[REC] done  hold [REC]: drop it";
    if (sq_roll_says() && !lpu.click)
        return sq_roll_says();
    if (!lpu.click && !sq_has(squ.pat) && squ.trk != SQ_DRUMS)
        return "[REC] a loop begins";
    if (!lpu.click && (p->mute >> squ.trk) & 1u)
        return "[SEL] heard again";
    return 0;                                    /* (the rest is said once, as the layer is taken) */
}
static const char *lpv_says(const sq_pat_t *p)
{
    if (lpu.click)
        return cf_sn.running ? "[PLAY] stop  [EDIT] tap a tempo" : "[PLAY] a metronome  [EDIT] tap it";
    if (!sq_track_has(p, squ.trk))
        return squ.trk == SQ_DRUMS ? "[REC] tap a beat  [KNOB2] a ready one" : "[REC] one more  [OCT-] for a bass";
    return "[ALGO] layer  [SEL] mute  [EDIT] sound";
}
static void draw_loop(void)
{
    static const char *const H[2] = {"GLO", "help"};
    const sq_pat_t *p = sq_cur();
    char t[12];
    draw_land();
    sqv_update(p);
    lpv_clock(p);
    fb_text_halo(&CF_FONT_UI, 6, HEAD_Y - 3, "Looper", FL_INK, FL_BG, 2);
    draw_icon(234, HEAD_Y + 5, cu.scr, C_ACC(1));
    if (sq_has(SQ_FREE) && !lpv.grow) {          /* (how long it is) */
        kint(t, (int)lpv.bars, lpv.bars == 1u ? " bar" : " bars");
        fb_text_halo(&CF_FONT_UI, 7, HEAD_LINE - 5, t, FL_INK2, FL_BG, 1);
    }
    lpv_rows(p);
    lpv_ring(p);
    lpv_pad();
    if (lpv.on) {                                /* a firefly where the time is, on the rim */
        int32_t a = (int32_t)(lpv.at * 1024u / lpv.all);
        sq_firefly(LR_X - 1 + (int)(fl_fsin(a) * 60 >> 14), LR_Y - 1 - (int)(fl_fcos(a) * 60 >> 14));
    }
    kint(t, cs.bpm, 0);
    fb_text_r(&CF_FONT_UI, 236, Y_VIEW + 109, t, FL_INK3, 1);   /* (the tempo, in the corner under the ring) */
    if (lpv_caption(p))
        draw_chip_text_c(Y_VIEW + H_VIEW - 14, lpv_caption(p), FL_INK2);
    else
        cap_c(Y_VIEW + H_VIEW - 14, lpv_says(p));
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
static int lp_plaque_top(void)                   /* a take on LOOP or the SEQUENCER, over the hints. 1: it is there */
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
