/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower, Custom Edition: the garden left alone, and what lives in it (GLOBAL > Garden; the pictures: cf_nightv.c).
 * Included by cf_ui.c.
 *
 * Nothing touched and nothing heard for NIGHT's minutes (or only the drone, in its Sleep): the screen goes dark, and then
 * there is only the garden, with fireflies that light what they fly past. The first touch brings everything back, and does what it always does.
 * Some things have to be found (the README says where, at its very end): they are on the page once they are. */
enum { CG_SNOW = 1, CG_ROCKETS = 2, CG_FROG = 4, CG_GOLD = 8, CG_FROG_OUT = 16, CG_GOLDEN = 32, CG_STILL = 64 };   /* cx.garden */
static const uint8_t NGT_MIN[5] = {3, 0, 1, 10, 30};   /* cx.night: how many minutes; 0 it never gets dark */
static const uint8_t NGT_ORDER[5] = {1, 2, 0, 3, 4};   /* .. as the knob has them */
#define NGT_DUSK 7000u                           /* getting dark takes so long, .. */
#define NGT_EYES 5000u                           /* .. the eyes getting used to it .. */
#define NGT_SEEN 216u                            /* .. so far (cf_dark), .. */
#define NGT_WAKE 260u                            /* .. and getting light this */
#define GLD_OUT 900u                             /* the golden flower: the screen goes dark first, .. */
#define GLD_MS 36000u                            /* .. and so long it stays */
static struct {
    uint32_t still;                              /* ms since anything was touched or heard */
    uint32_t gold;                               /* the golden flower: ms since it was called, 0 it is not there */
    uint32_t when;                               /* .. it comes by itself so far into this night (0: not tonight) */
    uint32_t hop;                                /* when the frog jumped last */
    uint32_t turn_ms;                            /* BACKDROP turned last */
    uint32_t keys;                               /* down in the frame before */
    int8_t turns;                                /* BACKDROP: so many on in one direction, without a rest */
    uint8_t beat, own;                           /* the beat it jumped on; the golden flower came by itself */
    uint16_t dark;                               /* how dark it is: cf_dark follows in steps (each a whole screen sent) */
} ngt;

static uint32_t ngt_limit(void) { return NGT_MIN[cx.night % 5u] * 60000u; }
static uint32_t ngt_since(uint32_t ms)           /* how long ago dusk was ms old, 0: it is not yet */
{
    uint32_t at = ngt_limit() + ms;
    return ngt_limit() && ngt.still > at ? ngt.still - at : 0u;
}
static int ngt_dark(void) { return ngt_since(NGT_DUSK) != 0u; }

static void ngt_gold_call(void)                  /* with its bells, in the key it is in */
{
    ngt.gold = 1;
    ngt.own = 0;
    cf_boot_go = (uint8_t)(16 + wrapi(cs.chord.tonic + 5, 12) - 5);
}
static void ngt_tick(uint32_t dt)                /* every frame */
{
    uint32_t to = 0, t, was = ngt.dark, step;
    int touch = (cu.keys & ~ngt.keys) || (cu.idle_ms <= dt && cu.keys == ngt.keys);
    ngt.keys = cu.keys;
    if (cs.click == CF_CLICK_FROG && !(cx.garden & CG_FROG)) {
        cx.garden |= CG_FROG;
        cf_message("A frog has moved in!\n[GLO] Garden");
    }
    if ((uint8_t)cf_sn.beats_done != ngt.beat) {
        ngt.beat = (uint8_t)cf_sn.beats_done;
        ngt.hop = cu.now;
    }
    if (touch || cu.idle_ms <= dt || !ngt_limit() || cf_sn.out.sounding || cf_sn.running || cf_sn.sq_on || (dru.on && !drn_sleeps()) ||
        cu.upd_left || cfr.go)
        ngt.still = 0;
    else
        ngt.still += dt;
    t = ngt_since(NGT_DUSK);
    if (t && t <= dt) {                          /* (a night in three: some time after the first six minutes of it) */
        uint32_t h = fl_hash32(cu.now);
        ngt.when = h % 3u ? 0u : 360000u + (h >> 4) % 900000u;
    }
    if (ngt.gold) {
        ngt.gold += dt;
        if ((touch && ngt.gold > GLD_OUT) || ngt.gold > GLD_OUT + GLD_MS) {
            ngt.gold = 0;
            if (!(cx.garden & CG_GOLD) && (touch || !ngt.own)) {   /* (somebody saw it) */
                cx.garden |= CG_GOLD;
                cf_message("The golden flower is yours\n[GLO] Garden");
            }
        }
    } else if (ngt.when && t > ngt.when) {
        ngt.when = 0;
        ngt.gold = ngt.own = 1;
    }
    if (ngt.gold)
        to = 256;
    else if (t)
        to = t < NGT_EYES ? 256u - (256u - NGT_SEEN) * t / NGT_EYES : NGT_SEEN;
    else if (ngt_since(0))
        to = ngt_since(0) * 256u / NGT_DUSK;
    step = 1u + dt * 256u / (to < was ? NGT_WAKE : GLD_OUT);
    to = to > was + step ? was + step : to + step < was ? was - step : to;
    ngt.dark = (uint16_t)to;
    if (to != cf_dark && (to == 0u || to == 256u || to == NGT_SEEN || (to ^ cf_dark) >> 3)) {
        cf_dark = (uint16_t)to;
        cf_palette_show();
    }
}

/* ------------------------------------------------ GLOBAL > Display > BACKDROP --- */
static int bd_there(uint32_t bd)
{
    return bd == cs.backdrop || ((bd != FL_BD_SNOW || (cx.garden & CG_SNOW)) && (bd != FL_BD_ROCKETS || (cx.garden & CG_ROCKETS)));
}
static uint32_t bd_next(uint32_t bd, int d)
{
    int at = 0;
    while (at < FL_NBD - 1 && CF_BD_ORDER[at] != bd)
        at++;
    do
        at = wrapi(at + (d > 0 ? 1 : -1), FL_NBD);
    while (!bd_there(CF_BD_ORDER[at]));
    return CF_BD_ORDER[at];
}
static void bd_turn(int d)                       /* .. and on, twice round without a rest: one more than there was */
{
    static const uint8_t FIND[2] = {FL_BD_SNOW, FL_BD_ROCKETS};
    int way = d > 0 ? 1 : -1, k, n = 0;
    if (cu.now - ngt.turn_ms > 2500u || ngt.turns * way < 0)
        ngt.turns = 0;
    ngt.turn_ms = cu.now;
    for (; d; d -= way) {
        cs.backdrop = (uint8_t)bd_next(cs.backdrop, way);
        ngt.turns = (int8_t)(ngt.turns + way);
    }
    for (k = 0; k < FL_NBD; k++)
        n += bd_there((uint32_t)k);
    for (k = 0; k < 2; k++)
        if (ngt.turns * way >= 2 * n && !(cx.garden & (CG_SNOW << k))) {
            cx.garden |= (uint8_t)(CG_SNOW << k);
            cs.backdrop = FIND[k];
            ngt.turns = 0;
            cf_message(k ? "You found the fireworks!\nThey stay on this knob" : "You found the snow!\nIt stays on this knob");
            break;
        }
}

/* -------------------------------------------------------- GLOBAL > Garden --- */
static void ngt_info(int k, cf_knob_t *o)
{
    if (k == 0) {
        kfmt(o->name, 12, "NIGHT");
        if (ngt_limit())
            kint(o->val, NGT_MIN[cx.night % 5u], " min");
        else
            kfmt(o->val, 14, "Never");
    } else if (k == 1) {
        kfmt(o->name, 12, "BREATH");
        kfmt(o->val, 14, cx.garden & CG_STILL ? "Off" : "On");
    } else if (k == 2 && (cx.garden & CG_FROG)) {
        kfmt(o->name, 12, "FROG");
        kfmt(o->val, 14, cx.garden & CG_FROG_OUT ? "Out" : "Home");
    } else if (k == 3 && (cx.garden & CG_GOLD)) {
        kfmt(o->name, 12, "FLOWER");
        kfmt(o->val, 14, cx.garden & CG_GOLDEN ? "Golden" : "Theme");
    }
}
static void ngt_knob(int k, int d)
{
    if (k == 0) {
        int at = 0;
        while (at < 4 && NGT_ORDER[at] != cx.night % 5u)
            at++;
        cx.night = NGT_ORDER[clampi(at + (d > 0 ? 1 : -1), 0, 4)];
    } else if (k == 1)
        cx.garden = (uint8_t)(d > 0 ? cx.garden & ~CG_STILL : cx.garden | CG_STILL);
    else if (k == 2 && (cx.garden & CG_FROG))
        cx.garden = (uint8_t)(d > 0 ? cx.garden & ~CG_FROG_OUT : cx.garden | CG_FROG_OUT);
    else if (k == 3 && (cx.garden & CG_GOLD)) {
        if (d > 0 && !(cx.garden & CG_GOLDEN))
            ngt_gold_call();
        cx.garden = (uint8_t)(d > 0 ? cx.garden | CG_GOLDEN : cx.garden & ~CG_GOLDEN);
    }
}
static int ngt_frog(void) { return (cx.garden & (CG_FROG | CG_FROG_OUT)) == CG_FROG; }
