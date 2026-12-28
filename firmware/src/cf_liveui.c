/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the live effects' hands (cf_live.c has the sound, cf_livev.c the picture). FX held, on any
 * screen: the sixteen lower keys are effects on all that sounds, each for as long as it is held; the first eight do
 * something to the time, the others to the tone, one of each at once: the last one touched, and as that comes up an earlier
 * one still held. The upper keys stay what they are, chords or the drums' pads. FX tapped does what it does there; held a
 * moment, the effects' names come up; let go after a key, the screen it was pressed on is back. Included in cf_ui.c after
 * cf_sequi.c. */

#define LVU_UP_MS 280u
static struct {
    uint32_t down, t;            /* when FX went down (0: up), when the last key did */
    uint32_t mine;               /* the keys that are an effect's: no note's, as they come up too */
    uint8_t from, up, used;      /* the screen FX was pressed on; the names are up; a key was touched */
    uint8_t latch;               /* KNOB 2: a key turns its effect on, and off again */
    uint8_t now[2];              /* each half's effect: 1 .. 8 */
    uint8_t g[16];               /* the flowers, how far open */
} lvu;
static struct { uint8_t on, keep, from; } four;         /* FX tapped (cf_four.c): the knobs are BLOOM, EMBER, ECHO and TIDE; the drone's
                                                  * picture is not to go */
static void four_tap(void);
static void four_still(void);
static void cf_led(uint8_t *m, uint32_t id, int on);
static int lvu_slot(int key) { return cf_key_is_upper(key) ? -1 : cf_key_place(key) & 15; }
static int lvu_mine(int key) { return (int)(lvu.mine >> key & 1u); }
static int lvu_key(int key, int down)            /* 1: it is an effect's */
{
    int i = lvu_slot(key), k;
    if (i < 0 || !(down ? (int)(fm1_in.buttons >> panel.btn[B_FX] & 1u) : lvu_mine(key)))
        return 0;
    if (down) {
        lvu.mine |= 1u << key;
        lvu.now[i >> 3] = lvu.latch && lvu.now[i >> 3] == (i & 7) + 1 ? 0 : (uint8_t)((i & 7) + 1);
        lvu.used = 1;
        lvu.t = cu.now;
    } else {
        lvu.mine &= ~(1u << key);
        if (!lvu.latch && lvu.now[i >> 3] == (i & 7) + 1) {
            lvu.now[i >> 3] = 0;
            for (k = 0; k < CF_NKEYS; k++)
                if (lvu_mine(k) && lvu_slot(k) >> 3 == i >> 3)
                    lvu.now[i >> 3] = (uint8_t)((lvu_slot(k) & 7) + 1);
        }
    }
    lv_time = lvu.now[0];
    lv_tone = lvu.now[1];
    return 1;
}
/* the knobs while FX is held: FADE, how long an effect takes to end (cf_live.c), kept in three bits of the settings; LATCH */
#define LVU_NFADE 5
static const uint8_t LVU_FADE[LVU_NFADE] = {0, 1, 2, 4, 8};
static int lvu_fade(void)
{
    int f = ((cs.seq_hint & CF_HINT_FADE) >> 3) ^ 2;   /* (kept so that nothing there is one beat) */
    return f < LVU_NFADE ? f : 2;
}
static void lvu_off(void)                        /* what is latched ends */
{
    lvu.latch = lvu.now[0] = lvu.now[1] = lv_time = lv_tone = 0;
}
static void lvu_knob_info(int k, cf_knob_t *o)
{
    static const char *const LONG[LVU_NFADE] = {"At once", "1/2 beat", "1 beat", "2 beats", "4 beats"};
    if (k == 0) {
        kfmt(o->name, 12, "FADE");
        kfmt(o->val, 14, LONG[lvu_fade()]);
    } else if (k == 1) {
        kfmt(o->name, 12, "LATCH");
        kfmt(o->val, 14, lvu.latch ? "On" : "Off");
    }
}
static void lvu_knob_turn(int k, int d)
{
    if (k == 0)
        cs.seq_hint = (uint8_t)((cs.seq_hint & ~CF_HINT_FADE) | (clampi(lvu_fade() + (d > 0 ? 1 : -1), 0, LVU_NFADE - 1) ^ 2) << 3);
    else if (k == 1 && d > 0)
        lvu.latch = 1;
    else if (k == 1 && lvu.latch)
        lvu_off();
}
static void lvu_press(void)                      /* FX goes down, before it does what it does */
{
    lvu.down = cu.now ? cu.now : 1u;
    lvu.from = cu.scr;
    lvu.used = lvu.mine != 0;                    /* (a key may have been quicker than the frame) */
}
static void lvu_poll(void)                       /* every frame */
{
    uint32_t k, lost = lvu.mine & ~cu.pkeys;
    for (k = 0; lost >> k; k++)                  /* (one that came up unseen) */
        if (lost >> k & 1u)
            lvu_key((int)k, 0);
    lv_fade = LVU_FADE[lvu_fade()];
    if (lvu.down | lvu.mine) {
        cu.idle_ms = 0;
        if (!lvu.up && !lvu.used)
            four_still();
    }
    if (lvu.down && (fm1_in.buttons >> panel.btn[B_FX] & 1u)) {
        if (!lvu.up && (lvu.used || cu.now - lvu.down >= LVU_UP_MS)) {
            lvu.up = 1;
            cu.pop = POP_NONE;                   /* (what was said before is over) */
        }
    } else if (lvu.down) {
        int tap = !lvu.up && !lvu.used;
        lvu.down = lvu.up = 0;
        if (tap)
            four_tap();
        else if (lvu.used && cu.scr != lvu.from)
            ui_open(lvu.from);
    }
    for (k = 0; k < 16u; k++) {
        int to = lvu.now[k >> 3] == (k & 7u) + 1u ? 255 : 0, d = (to - lvu.g[k]) * (int)(cu.frame_dt > 90u ? 90u : cu.frame_dt) / 90;
        lvu.g[k] = (uint8_t)(d ? lvu.g[k] + d : to);
    }
}
static int lvu_keycap(int key, cf_keycap_t *o)   /* each in its flower's colour */
{
    int i = lvu_slot(key);
    if (i < 0 || !(lvu.up || lvu_mine(key)))
        return 0;
    o->style = lvu.now[i >> 3] == (i & 7) + 1 ? KC_ON : KC_OFF;
    o->glow = (uint8_t)(fl_plant_ramp((uint32_t)i % 12u) + 1);
    return 1;
}
static int lvu_led(uint32_t k, uint8_t *lit, uint8_t *dim)
{
    int i = lvu_slot((int)k);
    if (i < 0 || !(lvu.up || lvu_mine((int)k)))
        return 0;
    cf_led(lvu.now[i >> 3] == (i & 7) + 1 ? lit : dim, 14u + k, 1);
    return 1;
}
