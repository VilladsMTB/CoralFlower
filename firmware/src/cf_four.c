/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the four that matter most, at hand on every screen, and ALGORITHM, the player's own knob.
 *
 * FX tapped: the knobs are BLOOM, EMBER, ECHO and TIDE (cf_fx.c cfx_amt), in a picture of their own where the knobs' cells
 * were (cf_fourv.c), and stay so on every screen until FX is tapped again. SAVE lets all four rest, SELECT goes on to the
 * chain of effects. FX held: the live effects (cf_liveui.c), KNOB 1 and 2 theirs.
 *
 * ALGORITHM turns nothing until the player says what (GLOBAL > ALGO): one of the settings below, another one with the
 * chords, in Keys and in the drone if they like. It is turned at once, no page opens. Most of them are a knob on some screen:
 * that screen's own code turns it, called as if it were up (algo_via). Included by cf_ui.c before its knobs. */

static const uint8_t FOUR_H[4] = {CFX_H_BLOOM, CFX_H_EMBER, CFX_H_ECHO, CFX_H_TIDE};   /* KNOB 1 .. 4 */
static const char *const FOUR_NAME[CFX_H_N] = {"BLOOM", "TIDE", "ECHO", "EMBER", "BREATH"};
static const char *four_word(int h)              /* where it stands, in a word */
{
    static const char *const SIDE[CFX_H_N][2] = {{"closed", "open"}, {"fast", "slow"}, {"reverse", ""}, {"dusty", "warm"}, {"light", "deep"}};
    int m = cfx_amt[h];
    return !m ? "off" : h == CFX_H_ECHO && m > 0 ? cfx_echo_name() : SIDE[h][m > 0];
}
static void four_hand(int h, int d)              /* one of them by hand (AUTO leaves it there) */
{
    cfx_turn(h, d);
    drn_by_hand(-2 - h);
}
static void four_still(void)                     /* over the drone's whole picture: it stays that */
{
    four.keep |= dru.open > 128u;
}
static void four_tap(void)
{
    if (cu.scr == SCR_FX) {                      /* (the chain: back to where SELECT left for it) */
        ui_open(four.from);
        return;
    }
    four.on ^= 1u;
    cu.pop = POP_NONE;
    four_still();
}
static void four_rest(void)
{
    int i;
    for (i = 0; i < 4; i++)
        four_hand(FOUR_H[i], -cfx_amt[FOUR_H[i]]);
    cf_message("All four at rest");
}

/* ------------------------------------------------------------ ALGORITHM --- */
enum { AC_NONE, AC_THEME, AC_COLOR, AC_BACKDROP, AC_TEMPO, AC_CLICK, AC_KEY, AC_SCALE, AC_QUANTIZE, AC_OCTAVE, AC_SUSTAIN, AC_GLIDE,
       AC_RELEASE, AC_VELOCITY, AC_BASS, AC_FILTER, AC_REVERB, AC_DELAY, AC_BREATH, AC_BLOOM, AC_EMBER, AC_TIDE, AC_ECHO, AC_ARP,
       AC_HUMAN, AC_LIGHTS, AC_DRONE, AC_VOLUME, AC_N };
#define VIA(scr, page, knob) (uint16_t)(0x8000u | (scr) << 8 | (page) << 4 | (knob))
static const struct { const char *name; uint16_t via; } ALGO[AC_N] = {   /* via: the screen, its page and the knob that does it */
    {"None", 0}, {"Theme", VIA(SCR_GLO, GLO_LOOK, 0)}, {"Color", VIA(SCR_GLO, GLO_LOOK, 1)},
    {"Backdrop", VIA(SCR_GLO, GLO_LOOK, 2)}, {"Tempo", VIA(SCR_ARP, 1, 0)}, {"Click", 0}, {"Key", 0}, {"Scale", 0},
    {"Quantize", VIA(SCR_HOME, 0, 0)}, {"Octave", 0}, {"Sustain", VIA(SCR_HOME, 0, 0)}, {"Glide", VIA(SCR_HOME, 0, 3)},
    {"Release", VIA(SCR_ENV, 0, 3)}, {"Velocity", VIA(SCR_GLO, GLO_PLAY, 0)}, {"Bass level", VIA(SCR_BASS, 0, 1)}, {"Filter", 0},
    {"Reverb", 0}, {"Delay", 0}, {"Breath", 0}, {"Bloom", 0}, {"Ember", 0}, {"Tide", 0}, {"Echo", 0},
    {"Arp speed", VIA(SCR_ARP, 0, 3)}, {"Human", 0}, {"Lights", VIA(SCR_GLO, GLO_PLAY, 2)}, {"Drone level", VIA(SCR_GLO, GLO_MIX, 2)},
    {"Volume", 0},
};
static uint8_t *ui_page(void);
static int mix_at(int k);
static void mix_turn(int k, int d);
static void scr_knob_info(int k, cf_knob_t *o);
static void scr_knob_turn(int k, int d);
static int algo_place(void) { return cu.scr == SCR_DRONE ? 2 : cs.chord.keys ? 1 : 0; }   /* the chords, Keys, the drone */
static uint32_t algo_at(int place) { return drk.rsv[place] < AC_N ? drk.rsv[place] : AC_NONE; }   /* (kept with the drone's) */
static int algo_fits(uint32_t c, int place)      /* place 3: all of them */
{
    return c == AC_SUSTAIN ? place == 1 : c != AC_QUANTIZE || !(place & 1);
}
static uint32_t algo_next(uint32_t c, int d, int place)
{
    uint32_t was = c;
    do                                           /* (None on the left; Volume, wanted most, all the way to the right) */
        c += d > 0 ? 1u : ~0u;
    while (c < AC_N && !algo_fits(c, place));
    return c < AC_N ? c : was;
}
static int algo_hand(uint32_t c) { return c == AC_BREATH ? CFX_H_BREATH : c < AC_BLOOM || c > AC_ECHO ? -1 : FOUR_H[c < AC_TIDE ? c - AC_BLOOM : 3u - (c - AC_TIDE)]; }
static int algo_fx(uint32_t c) { return c == AC_FILTER ? CFX_FILTER : c == AC_REVERB ? CFX_REVERB : c == AC_DELAY ? CFX_DELAY : -1; }
static void algo_via(uint32_t v, int d, cf_knob_t *o)   /* that screen's knob: turned, or what it says */
{
    uint8_t scr = cu.scr, last = cu.knob_last, *page, was;
    uint32_t k = v & 3u, ms = cu.knob_ms[k];
    cu.scr = (uint8_t)(v >> 8 & 15u);
    page = ui_page();
    was = *page;
    *page = (uint8_t)(cu.scr == SCR_ENV ? !cs.env_link : v >> 4 & 15u);
    if (d)
        scr_knob_turn((int)k, d);
    else
        scr_knob_info((int)k, o);
    *page = was;
    cu.scr = scr;
    cu.knob_ms[k] = ms;
    cu.knob_last = last;
}
static void algo_turn(uint32_t c, int d)
{
    int h = algo_hand(c), e = algo_fx(c);
    if (ALGO[c].via)
        algo_via(ALGO[c].via, d, 0);
    else if (h >= 0)
        four_hand(h, d);
    else if (e >= 0) {                           /* the effect comes on as it is turned up from nothing, and goes with it */
        uint8_t *v = cs.fx.v[e], top = (uint8_t)(e == CFX_FILTER ? 99u : 100u);
        int at = e == CFX_FILTER ? 1 : 2, on = (cs.fx.on >> e) & 1;
        if (e == CFX_FILTER && (!on || v[0]))
            v[0] = 0, v[1] = 99;
        v[at] = (uint8_t)clampi((e != CFX_FILTER && !on ? 0 : v[at]) + d * 2, 0, top);
        on = e == CFX_FILTER ? v[1] < 99u : v[2] != 0;
        cs.fx.on = (uint8_t)((cs.fx.on & ~(1u << e)) | (uint32_t)on << e);
        cf_fx_apply(&cs.fx);
    } else if (c == AC_KEY || c == AC_SCALE) {
        if (c == AC_KEY)
            cs.chord.tonic = (uint8_t)wrapi(cs.chord.tonic + d, 12);
        else
            cs.chord.scale = (uint8_t)wrapi(cs.chord.scale + d, CF_NSCALES);
        if (cs.chord.quantize == CF_Q_OFF)       /* (it would not be heard) */
            cs.chord.quantize = CF_Q_BASIC;
        cu_spell_update();
        cf_send_config();
    } else if (c == AC_OCTAVE && cu.scr == SCR_DRONE) {
        dru.oct = (int8_t)clampi(dru.oct + (d > 0 ? 1 : -1), -1, 2);
    } else if (c == AC_OCTAVE) {
        cs.chord.octave = (int8_t)clampi(cs.chord.octave + (d > 0 ? 1 : -1), -3, 3);
        cf_send_config();
    } else if (c == AC_VOLUME) {                 /* (HOME's: the chords, the bass with them) */
        int was = mix_at(0), b = mix_at(1);
        mix_turn(0, d);
        if (was)
            b = (b * mix_at(0) + was / 2) / was;
        cs.bass_level = (uint8_t)((clampi(was ? b : mix_at(0), 0, 100) * 127 + 50) / 100);
        cf_send_config();
    } else if (c == AC_CLICK) {
        cs.metro_level = (uint8_t)clampi(cs.metro_level + d * 5, 0, 100);
        cf_send_metro();
    } else if (c == AC_HUMAN) {
        cx.human = (uint8_t)clampi(cx.human + d * 2, 0, 100);
        cf_send_config();
    }
}
static void algo_info(uint32_t c, cf_knob_t *o)
{
    int h = algo_hand(c), e = algo_fx(c), v = 0;
    memset(o, 0, sizeof *o);
    o->bar = -1;
    if (ALGO[c].via)
        algo_via(ALGO[c].via, 0, o);
    else if (h >= 0) {
        kfmt(o->val, 14, four_word(h));
        o->bar = (int16_t)((cfx_amt[h] + CFX_BLOOM_MAX) * 255 / (2 * CFX_BLOOM_MAX));
    } else if (c == AC_KEY)
        kpc(o->val, cs.chord.tonic);
    else if (c == AC_SCALE)
        kfmt(o->val, 14, CF_SCALES[cs.chord.scale].shrt);
    else if (c == AC_OCTAVE) {
        v = cu.scr == SCR_DRONE ? dru.oct : cs.chord.octave;
        if (v > 0)
            o->val[0] = '+';
        kint(o->val + (v > 0), v, 0);
    } else if (c) {
        v = e == CFX_FILTER ? (cs.fx.on & 1u << e && !cs.fx.v[e][0] ? cs.fx.v[e][1] * 100 / 99 : 100) :
            e >= 0 ? (cs.fx.on >> e & 1u ? cs.fx.v[e][2] : 0) : c == AC_CLICK ? cs.metro_level : c == AC_VOLUME ? mix_at(0) : cx.human;
        kint(o->val, v, "%");
        o->bar = (int16_t)(v * 255 / 100);
        if (v == (e == CFX_FILTER ? 100 : 0))
            kfmt(o->val, 14, "Off");
    }
    kfmt(o->name, 12, ALGO[c].name);
}
/* two of the drone's knobs are everybody's: TEMPO, and SPACE, the reverb */
static void drn_else(int i, int d, cf_knob_t *o)
{
    if (o)
        algo_info(i == DV_TEMPO ? AC_TEMPO : AC_REVERB, o);
    else
        algo_turn(i == DV_TEMPO ? AC_TEMPO : AC_REVERB, d);
}
/* GLOBAL > ALGO: what it turns with the chords, in Keys, in the drone; KNOB 4 all three */
static void algo_pick(int k, int d)
{
    uint32_t c = algo_next(algo_at(k == 3 ? 0 : k), d, k);
    int i;
    for (i = 0; i < 3; i++)
        if (k == 3 || i == k)
            drk.rsv[i] = (uint8_t)c;
}
static void algo_pick_info(int k, cf_knob_t *o)
{
    static const char *const PLACE[4] = {"CHORDS", "KEYS", "DRONE", "ALL"};
    kfmt(o->name, 12, PLACE[k & 3]);
    if (k == 3 && (algo_at(0) != algo_at(1) || algo_at(0) != algo_at(2)))
        kfmt(o->val, 14, "Mixed");
    else
        kfmt(o->val, 14, ALGO[algo_at(k % 3)].name);
}

/* ------------------------------------------------- the knobs of every screen --- */
static void ui_knob_info(int k, cf_knob_t *o)
{
    if (lvu.up) {
        o->bar = -1;
        lvu_knob_info(k, o);
    } else if (four.on) {
        o->bar = -1;
        kfmt(o->name, 12, FOUR_NAME[FOUR_H[k & 3]]);
        kfmt(o->val, 14, four_word(FOUR_H[k & 3]));
    } else
        scr_knob_info(k, o);
}
static void ui_knob_turn(int k, int d)
{
    if (!lvu.up && !four.on) {
        scr_knob_turn(k, d);
        return;
    }
    CFU_ENCODER(3u + (uint32_t)k, d);
    cu.knob_ms[k] = cu.now ? cu.now : 1u;
    cu.knob_last = (uint8_t)k;
    if (lvu.up)
        lvu_knob_turn(k, d);
    else
        four_hand(FOUR_H[k & 3], d);
    four_still();
}