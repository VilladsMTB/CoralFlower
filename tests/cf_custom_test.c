/* SPDX-License-Identifier: GPL-3.0-only */
/* CoralFlower Custom Edition: Keys on HOME, BLOOM on ALGORITHM, Lock on HOLD's key and GLO > Controls, the kept USB choice, the themes
 * and the backdrops, through the real UI on the simulated panel.
 * cc -std=gnu11 -O1 -g -w -fsanitize=address,undefined -DEMU_WEB -Itools/emu/web/compat -Ibuild/gen -Ifirmware/src
 *    tests/cf_custom_test.c -o build/host/cf_custom_test -lm
 * cf_custom_test DIR: the screens go to DIR as .ppm (tests/cf_custom_sheet.py puts them on one page) */
#include "../tools/emu/web/emu_web.c"
#include <stdio.h>
#include <math.h>
/* the firmware's own memory functions, beside the C library's that all else here uses */
#define memset fw_memset
#define memcpy fw_memcpy
#define memcmp fw_memcmp
#define str_eq fw_str_eq
#define str_len fw_str_len
#define str_cpy fw_str_cpy
#define fmt_fix fw_fmt_fix
#define fmt_int fw_fmt_int
#define rng fw_rng
#define rng_state fw_rng_state
#include "../firmware/src/libc.c"
#undef memset
#undef memcpy
#undef memcmp
#undef str_eq
#undef str_len
#undef str_cpy
#undef fmt_fix
#undef fmt_int
#undef rng
#undef rng_state

static unsigned checks, failed;
#define CHECK(c, m) do { checks++; if (!(c)) { failed++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, m); } } while (0)
static const char *out_dir;

static void seen(void)                           /* no tile that changed was left out */
{
    uint32_t i, n = 0;
    for (i = 0; i < 240u * 240u; i++)
        n += emu_hal.lcd[i] != fb_lut[fb[i]];
    CHECK(!n, "what the panel shows is the picture");
}
static void shot(const char *name)
{
    char path[512];
    FILE *f;
    seen();
    if (!out_dir)
        return;
    snprintf(path, sizeof path, "%s/%s.ppm", out_dir, name);
    f = fopen(path, "wb");
    if (!f) {
        CHECK(0, "a picture opens");
        return;
    }
    fprintf(f, "P6\n240 240\n255\n");
    for (uint32_t i = 0; i < 240u * 240u; i++) {
        uint16_t v = emu_hal.lcd[i], c = (uint16_t)(v >> 8 | v << 8);
        uint8_t rgb[3] = {(uint8_t)((c >> 11) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}
static void button(uint32_t b) { web_buttons(1u << b); web_step(40); web_buttons(0); web_step(40); }
static void turn(int k, int n) { web_enc(k, n); web_step(40); }
static void press(int key, int ms) { web_keys(1u << key); web_step((uint32_t)ms); web_keys(0); web_step(60); }
static int hold_key(void)
{
    int k, idx;
    for (k = 0; k < CF_NKEYS; k++)
        if (cf_key_role_cfg(&cs.chord, k, &idx) == CF_ROLE_BUTTON && cf_is_off(&cs.chord, idx))
            return k;
    return -1;
}

static void glo_to(uint32_t page)                /* GLOBAL, this page of it */
{
    int i;
    if (cu.scr != SCR_GLO)
        button(EMU_B_GLO);
    for (i = 0; i < 20 && cu.page[SCR_GLO] != page; i++)
        turn(EMU_E_SELECT, cu.page[SCR_GLO] < page ? 1 : -1);
    CHECK(cu.scr == SCR_GLO && cu.page[SCR_GLO] == page, "GLO, its page");
}
#define LOOP_A 0u                                /* the loop most tests make */
static void seq_to(uint32_t scr)                 /* the loops, or the song after them */
{
    int i;
    if (!sq_page(cu.scr))
        button(EMU_B_SEQ);
    for (i = 0; i < 20 && cu.scr != scr; i++)
        turn(EMU_E_SELECT, scr == SCR_SQ ? 1 : -1);
    CHECK(cu.scr == scr, "SEQ, SELECT: a loop or the song");
}
static int env_near(void)                        /* the bass's attack is the chords', as near as its engine has it */
{
    int a = (int)cf_env_val(CF_PART_BASS, 0), b = (int)cf_env_val(CF_PART_CHORD, 0);
    return abs(a - b) * 5 <= b + 50;
}
static void open_track(void)                     /* SEQ held, EDIT: the track's own page */
{
    web_buttons(1u << EMU_B_SEQ);
    web_step(100);
    web_buttons(1u << EMU_B_SEQ | 1u << EMU_B_EDIT);
    web_step(60);
    web_buttons(0);
    web_step(60);
}
static void held(uint32_t b, uint32_t ms) { web_buttons(1u << b); web_step(ms); web_buttons(0); web_step(60); }
static int gated(void)                           /* the chord part's voices whose key is down, or kept by SUSTAIN */
{
    int i, n = 0;
    for (i = 0; i < (int)NVOICE; i++)
        n += trk[0].v[i].active && trk[0].v[i].gate;
    return n;
}
static void sustain(void)
{
    int k, sound = cs.snd[0], i;
    CHECK(cs.chord.keys == 1 && trk[0].p[P_VOICE] == V_POLY, "SUSTAIN starts Off, on a polyphonic sound");
    press(7, 100);
    CHECK(!gated() && !cfp_ped.n, "Off: a key let go lets go");
    turn(EMU_E_K1, 1);
    CHECK(cs.chord.keys == 3, "K1 right: Half");
    press(7, 100);
    CHECK(gated() == 1 && !cf_sn.out.sounding, "Half: the note stays, the key is up");
    web_step(1100);
    CHECK(!gated() && !cfp_ped.n, "Half: under a second");
    turn(EMU_E_K1, 3);
    CHECK(cs.chord.keys == 5, "K1 right: On, and it stops there");
    shot("26-keys-sustain");
    press(7, 100);
    press(9, 100);
    press(11, 100);
    web_step(1500);
    CHECK(gated() == 3 && cfp_ped.n == 3, "On: all three ring on");
    web_keys(1u << 7);
    web_step(100);
    CHECK(gated() == 3 && cfp_ped.n == 2, "struck again: once, not twice");
    turn(EMU_E_K1, -1);
    turn(EMU_E_K1, -1);
    CHECK(cs.chord.keys == 1 && gated() == 1 && !cfp_ped.n, "the pedal up: only the key held is left");
    web_keys(0);
    web_step(60);
    CHECK(!gated(), "and that one lets go");
    turn(EMU_E_K1, 1);
    turn(EMU_E_K1, 1);
    for (k = 0; k < CF_NKEYS; k++)
        press(k, 40);
    CHECK(cfp_ped.n == CFP_PED && gated() <= (int)CFP_PED, "a run over all the keys: the last sixteen");
    web_step(6200);
    CHECK(!gated() && !cfp_ped.n, "On: six seconds at most");
    press(7, 60);
    button(EMU_B_HOME);
    CHECK(!cs.chord.keys && !gated() && !cfp_ped.n, "back to chords: nothing hangs");
    button(EMU_B_HOME);
    CHECK(cs.chord.keys == 5, "Keys again: SUSTAIN as it was");
    press(7, 60);
    turn(EMU_E_PRESETS, 1);
    web_step(200);
    turn(EMU_E_PRESETS, -1);
    turn(EMU_E_K1, -1);
    turn(EMU_E_K1, -1);
    web_step(200);
    CHECK(!gated() && !cfp_ped.n && cs.snd[0] == sound, "another sound while it rings: nothing hangs");
    /* a held key is not struck again by the next one */
    web_keys(1u << 7);
    web_step(300);
    for (i = 0, k = -1; i < (int)NVOICE; i++)
        if (trk[0].v[i].active && trk[0].v[i].gate)
            k = i;
    {
        uint32_t age = k >= 0 ? trk[0].v[k].age : 0;
        web_keys(1u << 7 | 1u << 9);
        web_step(100);
        CHECK(k >= 0 && trk[0].v[k].gate && trk[0].v[k].age == age && gated() == 2, "a second key: the first sounds on");
    }
    web_keys(0);
    web_step(200);
}

static void hold_human(int d)                    /* HUMAN: KNOB 4 on the Drums while SEQ is held */
{
    web_buttons(1u << EMU_B_SEQ);
    web_step(400);
    turn(EMU_E_K4, d);
    web_buttons(0);
    web_step(100);
}
static void keys_mode(void)
{
    int k, last = -1;
    CHECK(!cs.chord.keys && cs.chord.algo == CF_ALG_TOP_LOCK, "a new unit plays chords, Top with Lock");
    button(EMU_B_HOME);
    CHECK(cs.chord.keys == 1 && cu.pop == POP_ALGO, "HOME on HOME: Keys, said on the screen");
    shot("20-keys-popup");
    web_step(2600);
    shot("20-keys-corner");
    for (k = 0, last = 0; k < CF_NKEYS; k++)
        last += cf_key_role_cfg(&cs.chord, k, 0) == CF_ROLE_BUTTON;
    CHECK(last == 7, "the seven on the left are chord keys");
    last = -1;
    web_keys(1u << 14);
    web_step(100);
    CHECK(cf_sn.out.single && cf_sn.out.n == 1, "alone: one note");
    web_keys(1u << 14 | 1u << 3);                /* (m) */
    web_step(150);
    CHECK(!cf_sn.out.single && cf_sn.out.n >= 3 && cf_sn.out.type == CF_T_MIN && cf_sn.out.root_pc == 7, "with m held: G minor, whatever the scale");
    shot("20-keys-corner-chord");
    web_keys(1u << 14);
    web_step(150);
    CHECK(cf_sn.out.single, "m let go: nothing latches");
    web_keys(0);
    web_step(200);
    CHECK(!cf_sn.out.sounding, "and quiet");
    button(EMU_B_SEL);
    CHECK(cu.scr == SCR_HOME && cs.chord.keys == (1u | CF_KEYS_BARE) && cu.pop == POP_ALGO, "SEL: the chord keys away");
    shot("20-keys-bare-popup");
    web_step(1600);
    for (k = 0; k < CF_NKEYS; k++) {
        web_keys(1u << k);
        web_step(60);
        CHECK(cf_sn.out.sounding && cf_sn.out.single && cf_sn.out.n == 1, "a key plays one note");
        CHECK(last < 0 || cf_sn.out.note[0] == last + 1, "the next key is a semitone up");
        last = cf_sn.out.note[0];
        web_keys(0);
        web_step(60);
    }
    CHECK(last % 12 == 7, "the last key is a G, as printed");
    web_keys(1u << 7 | 1u << 11 | 1u << 14);
    web_step(1500);
    CHECK(cf_sn.out.n == 3, "several keys: several notes");
    shot("21-keys-home");
    web_keys(0);
    web_step(200);
    CHECK(!cf_sn.out.sounding, "all let go");
    button(EMU_B_HOME);
    CHECK(!cs.chord.keys, "chords");
    web_step(900);
    button(EMU_B_HOME);
    CHECK(cs.chord.keys == (1u | CF_KEYS_BARE), "Keys again: as they were, no chord keys");
    web_step(900);
    button(EMU_B_SEL);
    CHECK(cs.chord.keys == 1, "SEL again: they are back");
    web_step(900);
    {
        int o = cs.chord.octave, v = cs.vel;
        sustain();
        turn(EMU_E_K2, -1);
        CHECK(cs.vel == v - 4, "K2 in Keys: the velocity");
        turn(EMU_E_K2, 1);
        turn(EMU_E_K3, 1);
        turn(EMU_E_K3, -1);
        CHECK(cs.chord.octave == o && cs.chord.tonic == 0, "KEY is not touched there");
    }
    held(EMU_B_SEL, 700);
    CHECK(cu.scr == SCR_SEL && fnd.on && cs.chord.keys == (1u | CF_KEYS_BARE), "SEL held in Keys: which chord is it?, on a whole piano");
    turn(EMU_E_SELECT, 1);
    CHECK(cu.scr == SCR_SEL && !fnd.on && cs.chord.keys == 1, "SELECT: the chord keys, each to be edited");
    press(5, 100);
    CHECK(cu.sel_btn == 2 && sel_form() == &cs.chord.side[2], "the third one");
    shot("20-keys-sel");
    button(EMU_B_GLO);
    button(EMU_B_HOME);
    CHECK(cu.scr == SCR_HOME && cs.chord.keys, "HOME from another screen only goes home");
    web_step(700);
    button(EMU_B_HOME);
    CHECK(!cs.chord.keys && cs.chord.algo == CF_ALG_TOP_LOCK, "HOME again: chords, the layout as it was");
    web_buttons(1u << EMU_B_OCTDN | 1u << EMU_B_OCTUP);
    web_step(60);
    web_buttons(1u << EMU_B_OCTDN | 1u << EMU_B_OCTUP | 1u << EMU_B_HOME);
    web_step(200);
    web_buttons(0);
    web_step(100);
    CHECK(!cs.chord.keys, "the way into update mode does not touch Keys");
    button(EMU_B_HOME);
    button(EMU_B_HOME);
    web_step(100);
    shot("22-chords-popup");
    web_step(1600);
}

static int pad_key(uint32_t lane);
static void settle(void) { web_step(900); }        /* the four: the sound follows the knob in small steps */
static void hand(int h, int d)                   /* one of the four turned, FX tapped before if they are not up; BREATH by ALGORITHM */
{
    int k;
    if (h == CFX_H_BREATH) {
        uint8_t *a = &drk.rsv[algo_place()], was = *a;
        *a = ALGO[AC_BREATH].was;
        turn(EMU_E_ALGO, d);
        *a = was;
        return;
    }
    if (!four.on)
        button(EMU_B_FX);
    CHECK(four.on, "FX: the four");
    for (k = 0; k < 4; k++)
        if (FOUR_H[k] == h)
            turn(EMU_E_K1 + k, d);
}
static void hand_down(void)                      /* .. and away */
{
    if (four.on)
        button(EMU_B_FX);
    CHECK(!four.on, "FX again: the knobs of the page");
}
static void fx_page(void)                        /* the chain of effects */
{
    button(EMU_B_FX);
    turn(EMU_E_SELECT, 1);
    CHECK(cu.scr == SCR_FX && !four.on, "FX, SELECT: the effects' pages");
}
static void bloom(void)
{
    cf_fx_t was = cs.fx;
    int i, e, bad = 0;
    CHECK(!memcmp(&cfx_set, &cs.fx, sizeof was), "BLOOM in the middle: the player's own effects");
    web_keys(1u << 11);
    web_step(100);
    hand(CFX_H_BLOOM, 6);
    hand(CFX_H_BLOOM, 20);
    CHECK(cfx_amt[0] == CFX_BLOOM_MAX && !cfx_amt[1] && !cfx_amt[2] && !cfx_amt[3] && !cfx_amt[4], "right to the end");
    CHECK(cfx_at[0] < CFX_FULL, "the sound is on its way");
    settle();
    CHECK(cfx_set.v[CFX_REVERB][2] == 85 && (cfx_set.on >> CFX_CHORUS & 1u) && (cfx_set.on >> CFX_REVERB & 1u), "open: a big room");
    web_step(400);
    shot("24-bloom-open");
    hand(CFX_H_BLOOM, -20);
    settle();
    CHECK(cfx_amt[0] == 0 && !memcmp(&cfx_set, &cs.fx, sizeof was), "a fast turn back rests in the middle");
    hand(CFX_H_BLOOM, -20);
    settle();
    CHECK(cfx_amt[0] == -CFX_BLOOM_MAX && cfx_set.v[CFX_FILTER][1] < 30 && (cfx_set.on & 1u), "left: closed");
    web_step(400);
    shot("25-bloom-closed");
    web_keys(0);
    hand(CFX_H_BLOOM, 20);
    hand_down();
    CHECK(!memcmp(&was, &cs.fx, sizeof was), "the settings were never touched");
    for (i = 0; i < 25 * 25 * 25; i++) {         /* every place of the three together */
        cfx_amt[0] = (int8_t)(i % 25 - 12);
        cfx_amt[1] = (int8_t)(i / 25 % 25 - 12);
        cfx_amt[2] = (int8_t)(i / 625 - 12);
        for (e = 0; e < 3; e++)
            cfx_at[e] = (int16_t)(cfx_amt[e] * CFX_FINE);
        cf_fx_apply(&cs.fx);
        for (e = 0; e < CFX_N; e++)
            bad += cfx_set.v[e][0] > 100 || cfx_set.v[e][1] > 100 || cfx_set.v[e][2] > 100;
        bad += cfx_set.v[CFX_FILTER][1] > 99;
    }
    CHECK(!bad, "values in range");
    memset(cfx_amt, 0, sizeof cfx_amt);
    memset(cfx_at, 0, sizeof cfx_at);
    cf_fx_apply(&cs.fx);
    web_step(2800);
}

static double level(int ms, double *top)         /* what comes out: its RMS, 1.0 full scale, and its peak */
{
    double sum = 0;
    unsigned n = 0, i, c;
    *top = 0;
    while (ms--) {
        web_step(1);
        while (web_avail() >= 128) {
            web_render(128);
            for (i = 0; i < 128; i++)
                for (c = 0; c < 2; c++, n++) {
                    double v = c ? web_out_r()[i] : web_out_l()[i];
                    sum += v * v;
                    v = v < 0 ? -v : v;
                    *top = v > *top ? v : *top;
                }
        }
    }
    return n ? sum / n : 0;                      /* (the square of it: compared, never shown) */
}
static void together(void)                       /* the four at once, and Breath: all are kept, SAVE lets them rest */
{
    cf_fx_t was = cs.fx;
    cf_chord_cfg_t c = cs.chord;
    double top, dry, wet;
    int i;
    web_keys(1u << 11);
    level(400, &top);
    dry = level(1500, &top);
    hand(CFX_H_BLOOM, 4);
    hand(CFX_H_BREATH, 7);
    hand(CFX_H_TIDE, 9);
    hand(CFX_H_ECHO, -5);
    hand(CFX_H_EMBER, 3);
    CHECK(cfx_amt[CFX_H_BLOOM] == 4 && cfx_amt[CFX_H_BREATH] == 7 && cfx_amt[CFX_H_TIDE] == 9 && cfx_amt[CFX_H_ECHO] == -5 &&
          cfx_amt[CFX_H_EMBER] == 3, "one after another, all kept");
    settle();
    CHECK((cfx_set.on >> CFX_REVERB & 1u) && (cfx_set.on >> CFX_PHASER & 1u) && xf.d_rev && brt_deep() > 100, "all are heard");
    shot("28-fx-together");
    hand(CFX_H_ECHO, 20);
    CHECK(!cfx_amt[CFX_H_ECHO], "it stops in its middle");
    hand(CFX_H_ECHO, 20);
    hand(CFX_H_BLOOM, 20);
    hand(CFX_H_TIDE, 20);
    hand(CFX_H_EMBER, 20);
    hand(CFX_H_BREATH, -20);
    hand(CFX_H_BREATH, -20);
    CHECK(cfx_amt[CFX_H_BREATH] == -12 && cfx_amt[CFX_H_TIDE] == 12 && cfx_amt[CFX_H_EMBER] == 12, "Breath to the left, the others to the right");
    settle();
    shot("29-fx-all");
    CHECK(!memcmp(&c, &cs.chord, sizeof c), "no octave and no key was moved");
    level(1500, &top);
    wet = level(4400, &top);
    printf("ALL out: peak %.3f, power %.2f of the dry sound (%.5f)\n", top, dry > 0 ? wet / dry : 0, dry);
    CHECK(dry > 0 && wet > dry / 16 && wet < dry * 9 && top < 1.0, "loud enough, never clipped");
    CHECK(four.on, "they stay till FX is tapped");
    button(EMU_B_OCTUP);
    CHECK(cs.chord.octave == 1, "OCT is the octave there too");
    button(EMU_B_OCTDN);
    hand_down();
    CHECK(cfx_amt[1] == 12, "the sound stays");
    turn(EMU_E_K2, 1);
    CHECK(cs.chord.tonic != c.tonic && cfx_amt[1] == 12, "the knobs are HOME's");
    turn(EMU_E_K2, -1);
    button(EMU_B_FX);
    button(EMU_B_SAVE);
    for (i = 0; i < 4; i++)
        CHECK(!cfx_amt[FOUR_H[i]], "SAVE: all four at rest");
    CHECK(cu.scr == SCR_HOME && four.on, "and no other page");
    hand(CFX_H_BREATH, 20);
    settle();
    hand_down();
    CHECK(!memcmp(&cfx_set, &was, sizeof was) && !memcmp(&cs.fx, &was, sizeof was), "as it was set");
    web_step(1500);
    CHECK(!cfw.g && !cfw.k && !cfw.side[0] && !cfw.side[1], "nothing breathes or waves any more");
    CHECK(!cs.chord.octave, "and the octave as it was");
    web_keys(0);
    web_step(2800);
}
static void sides(int ms, double *l, double *r)  /* the power on each side */
{
    unsigned n = 0, i;
    *l = *r = 0;
    while (ms--) {
        web_step(1);
        while (web_avail() >= 128) {
            web_render(128);
            for (i = 0; i < 128; i++, n++) {
                *l += (double)web_out_l()[i] * web_out_l()[i];
                *r += (double)web_out_r()[i] * web_out_r()[i];
            }
        }
    }
    *l /= n ? n : 1;
    *r /= n ? n : 1;
}
static void breath_and_tide(void)                /* ALGORITHM's Breath: louder and softer with the lungs. Tide: from side to side */
{
    double top, v, lo, hi, l, r, most[2] = {0, 0};
    int i, s, at_lo = 0, at_hi = 0;
    web_keys(1u << 7 | 1u << 11);
    web_step(400);
    for (s = 1; s >= -1; s -= 2) {
        uint8_t turns;
        hand(CFX_H_BREATH, 20 * s);
        settle();
        turns = brt.turns;
        for (i = 0, lo = 1e9, hi = 0; i < (s > 0 ? 170 : 40); i++) {
            v = level(100, &top);
            CHECK(top < 1.0, "never clipped");
            if (v > hi)
                hi = v, at_hi = brt.lung;
            if (v < lo)
                lo = v, at_lo = brt.lung;
        }
        turns = (uint8_t)(brt.turns - turns);
        printf("BREATH %s: %d breaths, the fullest %.0f times the emptiest (lungs %d and %d)\n", s > 0 ? "deep" : "light", turns, hi / (lo + 1e-9), at_hi, at_lo);
        CHECK(at_hi > 170 && at_lo < 90, "loudest full, softest empty");
        CHECK(s > 0 ? hi > lo * 60 && turns >= 1 && turns <= 2 : hi > lo * 3 && turns >= 1 && turns <= 3, "deep and slow, light and fast");
        hand(CFX_H_BREATH, s);
        web_step(400);
        shot(s > 0 ? "24-breath-deep" : "24-breath-light");
        hand(CFX_H_BREATH, -20 * s);
        settle();
        web_step(700);
        CHECK(!cfw.g && !cfw.k, "the middle: nothing");
    }
    hand(CFX_H_TIDE, 20);
    settle();
    for (i = 0; i < 80; i++) {
        sides(100, &l, &r);
        most[0] = l / (r + 1e-9) > most[0] ? l / (r + 1e-9) : most[0];
        most[1] = r / (l + 1e-9) > most[1] ? r / (l + 1e-9) : most[1];
    }
    printf("TIDE: left %.1f times the right, right %.1f times the left\n", most[0], most[1]);
    CHECK(most[0] > 4 && most[1] > 4, "a wave from one side to the other");
    hand(CFX_H_TIDE, -20);
    settle();
    hand_down();
    web_keys(0);
    web_step(3500);
}

static void hold_home(void)
{
    web_buttons(1u << EMU_B_HOME);
    web_step(900);
    web_buttons(0);
    web_step(60);
}
static void page(int p)                          /* the drone's knobs, page p */
{
    while (dru.page != p)
        turn(EMU_E_SELECT, 1);
}
static void dknob(int v, int n)                  /* the dial that sets v, wherever it is, turned; AUTO is ALGORITHM's */
{
    int i, k;
    for (i = 0; i < DK_N; i++)
        for (k = 0; k < 3; k++)
            if (DK_DV[i][k] == v) {
                page(i / 4);
                turn(EMU_E_K1 + i % 4, n);
                return;
            }
    if (v == DV_CHORD) {
        drn_set(v, wrapi(dru.v[v] + n, DRN_NMOOD));
        drn_by_hand(v);
        web_step(40);
        return;
    }
    CHECK(v == DV_AUTO, "a dial for it");
    turn(EMU_E_ALGO, n);
}
static void pads_in(void) { page(DRN_PADS); }    /* the drone's page of drums */
static int row_key(int upper, int n);
static uint32_t lcd_sum(int y0, int y1)
{
    uint32_t h = 2166136261u;
    int i;
    for (i = y0 * 240; i < y1 * 240; i++)
        h = (h ^ emu_hal.lcd[i]) * 16777619u;
    return h;
}
/* ------------------------------------------------------------- the drone --- */
/* each part starts on the drone's screen, ringing in a plain scene, and leaves it silent on HOME */
static void drone_in(void)
{
    int k;
    hold_home();
    CHECK(cu.scr == SCR_DRONE, "HOME held: the drone");
    for (k = 0; k < DV_N; k++)
        dru.v[k] = DRN_SCENE[0].v[k];
    dru.v[DV_LEVEL] = 70;
    dru.v[DV_CHORD] = 4;
    dru.v[DV_GARDEN] = 100;
    drn_harmony();
    drn_start();
}
static void drone_out(void)
{
    if (cu.scr == SCR_DRONE)
        button(EMU_B_HOME);
    web_step(900);
    drn_quit();
    web_step(1200);
    dru.grow = 0;
    CHECK(cu.scr == SCR_HOME && !dru.on, "HOME, silent");
}
static void drone_first(void)                    /* HOME held: the drone; PLAY; HOME over it; PLAY again */
{
    int keys = cs.chord.keys;
    double top, loud, chord;
    web_step(3000);
    level(500, &top);
    web_keys(1u << 11);
    level(400, &top);
    chord = level(1500, &top);
    web_keys(0);
    web_step(3000);
    level(1000, &top);
    hold_home();
    CHECK(cu.scr == SCR_DRONE && cs.chord.keys == keys, "HOME held: the drone, not Keys");
    shot("85-drone-off");
    CHECK(level(500, &top) < 1e-7, "silent until it starts");
    button(EMU_B_PLAY);
    CHECK(dru.on && drn_count() == 3 && !cf_sn.sq_on, "PLAY: a harmony over HOME's KEY");
    level(6000, &top);
    loud = level(4000, &top);
    printf("DRONE: peak %.3f, power %.5f, a chord's %.5f\n", top, loud, chord);
    CHECK(loud > chord / 20 && loud < chord * 6 && top < 0.95, "about as loud as a chord");
    shot("86-drone-rings");
    button(EMU_B_GLO);
    CHECK(cu.scr == SCR_DRONE && dru.help, "GLO: its help");
    shot("86-drone-help");
    button(EMU_B_GLO);
    CHECK(!dru.help, "and away");
    button(EMU_B_HOME);
    CHECK(cu.scr == SCR_HOME && dru.on, "HOME: it rings on");
    web_keys(1u << 11);
    level(1500, &top);
    CHECK(cf_sn.n > 0 && top < 1.0, "a chord over it");
    shot("91-drone-under-home");
    web_keys(0);
    web_step(3000);
    button(EMU_B_PLAY);
    CHECK(!dru.on && !cf_sn.running, "PLAY on HOME, nothing else to play: it stops");
    hold_home();
    button(EMU_B_PLAY);
    button(EMU_B_HOME);
    web_step(700);
    hold_home();
    button(EMU_B_PLAY);
    CHECK(!dru.on, "PLAY again: it goes out");
    web_step(3000);
    level(9000, &top);
    CHECK(level(1000, &top) < 1e-7, "all the way");
    press(0, 100);
    press(7, 100);
    CHECK(dru.on && drn_count() > 0, "a key starts it");
    web_buttons(1u << EMU_B_OCTDN | 1u << EMU_B_OCTUP);
    web_step(100);
    web_buttons(0);
    web_step(100);
    CHECK(!dru.on, "OCT- and OCT+ together stop everything");
    drone_out();
    CHECK(cs.chord.keys == keys && !cs.chord.octave, "HOME as it was");
}
static void drone_scenes(void)
{
    int i, snd = cs.snd[0];
    double top, most = 0;
    char name[48];
    drone_in();
    for (i = 1; i <= DRN_NSCENE; i++) {
        turn(EMU_E_PRESETS, 1);
        web_step(2500);
        CHECK(dru.scene == i % DRN_NSCENE && !dru.morph && dru.v[DV_LEVEL] == 70, "PRESETS: another scene, the LEVEL stays");
        level(2500, &top);
        most = top > most ? top : most;
        CHECK(top > 0.005 && top < 0.95, "heard, never clipped");
        snprintf(name, sizeof name, "87-scene-%d-%s", dru.scene, DRN_SCENE[dru.scene].name);
        shot(name);
    }
    printf("DRONE: the loudest scene peaks at %.3f\n", most);
    CHECK(cs.snd[0] == snd, "the chord's sound stays");
    drone_out();
}
static void drone_knobs(void)                    /* every knob, both ends, nothing out of range */
{
    int i, k;
    double top;
    char name[48];
    drone_in();
    for (i = 0; i < DK_N; i++) {
        page(i / 4);
        for (k = -1; k <= 1; k += 2) {
            int n, j;
            for (n = 0; n < 40; n++)
                web_enc(EMU_E_K1 + i % 4, k), web_step(5);
            web_step(300);
            CHECK(dk_at(i) == (k < 0 ? 0 : 100), "a dial goes from end to end");
            for (j = 0; j < DV_N; j++) {
                const char *s;
                n = drn_named(j, &s);
                CHECK(dru.v[j] < (n ? n : 101), "what it sets stays in its range");
            }
        }
        level(700, &top);
        CHECK(top < 0.95, "not even then");
        if (i % 4 == 3) {
            snprintf(name, sizeof name, "88-page-%s", DRN_PAGE[i / 4]);
            shot(name);
        }
    }
    drone_out();
    for (k = 0; k < CFX_H_N; k++)
        cfx_amt[k] = 0;
}
/* one dial, two or three settings: there and back they are as they were; BLEND glides from sound to sound; MELODY has
 * silence, single notes, phrases and runs, one after the other */
static void drone_dials(void)
{
    uint8_t v[DV_N];
    int i, k, z = 0, bad = 0;
    cf_fx_t fx = cs.fx;
    drone_in();
    memcpy(v, dru.v, DV_N);
    page(0);
    for (k = 0; k < 8; k++)
        turn(EMU_E_K4, 1);
    CHECK(dru.v[DV_MOTION] == v[DV_MOTION] + 32 && dru.v[DV_BREATH] > v[DV_BREATH] && dru.v[DV_PACE] > v[DV_PACE], "MOTION: the breath with it");
    for (k = 0; k < 8; k++)
        turn(EMU_E_K4, -1);
    CHECK(!memcmp(v, dru.v, DV_N), "and back: as it was");
    for (k = 0; k < 40; k++)
        turn(EMU_E_K4, -1);
    CHECK(!dru.v[DV_MOTION] && !dru.v[DV_BREATH] && !dru.v[DV_PACE], "all the way down: still");
    i = dk_at(DK_SPACE);
    k = dru.v[DV_WIDE];
    turn(EMU_E_K3, 6);
    CHECK(dk_at(DK_SPACE) == clampi(i + 24, 0, 100) && ((cs.fx.on >> CFX_REVERB) & 1u) && dru.v[DV_WIDE] > k, "SPACE: the reverb, and wider");
    turn(EMU_E_K3, -6);
    CHECK(dk_at(DK_SPACE) == i && dru.v[DV_WIDE] == k, "and back");
    CHECK(!dk_at(DK_BLEND), "Velvet");
    for (k = 0; k < 25; k++) {
        turn(EMU_E_K2, 1);
        CHECK(dk_at(DK_BLEND) == 4 * (k + 1) && dru.v[DV_SOUND] < DRN_NTYPE && dru.v[DV_BLEND] < DRN_BLEND, "BLEND: a little further");
        if (k == 2) {
            web_step(200);
            CHECK(!dru.morph, "there");
            shot("88-blend");
        }
    }
    turn(EMU_E_K2, 1);
    CHECK(dru.v[DV_SOUND] == DT_BELL && !dru.v[DV_BLEND], "Bell: the end");
    page(2);
    turn(EMU_E_K2, -30);
    CHECK(!dru.v[DV_SPARKS] && !dk_at(DK_MELODY), "MELODY: none");
    for (k = 0; k < 26; k++) {
        int was = dk_at(DK_MELODY);
        turn(EMU_E_K2, 1);
        bad += was < 96 && dk_at(DK_MELODY) != was + 4;
        bad += dru.v[DV_MELODY] < z;
        z = dru.v[DV_MELODY];
        if (k == 14)
            shot("88-melody");
    }
    CHECK(!bad && z == DM_ARP && dru.v[DV_SPARKS] == 100, "notes, phrases, runs, each closer than the last");
    CHECK(dk_at(DK_ECHO) == 0, "no echo yet");
    page(1);
    turn(EMU_E_K1, 3);
    CHECK(cfx_amt[CFX_H_ECHO] == 3 && dk_at(DK_ECHO) == 25, "ECHO: the four's");
    turn(EMU_E_K1, -5);
    CHECK(!cfx_amt[CFX_H_ECHO], "Off, not reverse");
    cfx_amt[CFX_H_EMBER] = -4;
    turn(EMU_E_K2, -2);
    CHECK(cfx_amt[CFX_H_EMBER] == -4 && !dk_at(DK_WARMTH), "dusty from FX: no further here");
    turn(EMU_E_K2, 6);
    CHECK(!cfx_amt[CFX_H_EMBER], ".. but out of it, to its middle");
    turn(EMU_E_K2, 2);
    CHECK(cfx_amt[CFX_H_EMBER] == 2 && dk_at(DK_WARMTH) == 16, "and warm");
    memset(cfx_amt, 0, CFX_H_N);
    cs.fx = fx;
    cf_fx_apply(&cs.fx);
    drone_out();
}
/* the row of chords on LIFE is true: what it shows comes, in that order */
static void drone_plans(void)
{
    char want[DRN_NPLAN][20], nm[20], b[20];
    uint8_t nt[DRN_N];
    int i, k, n = 0, good = 0;
    drone_in();
    dru.v[DV_SPARKS] = 0;                        /* (WANDER would step beside it) */
    page(2);
    turn(EMU_E_K1, 1);
    turn(EMU_E_K1, 1);
    turn(EMU_E_K1, 1);
    CHECK(dru.v[DV_JOURNEY] == DJ_FAST, "a click a place");
    web_step(400);
    CHECK(dru.nplan == DRN_NPLAN, "three chords ahead");
    shot("88-journey");
    for (k = 0; k < 4; k++) {
        uint8_t was = dru.serial;
        for (i = 0; i < DRN_NPLAN; i++)
            if (!drn_called(nt, drn_notes(dru.plan[i].jo, nt), want[i], b))
                str_cpy(want[i], b, 20);
        for (i = 0; i < DRN_NPLAN; i++) {
            for (n = 0; n < 900 && dru.serial == was; n++)
                web_step(10);
            was = dru.serial;
            if (!drn_names(nm, b))
                str_cpy(nm, b, 20);
            good += !strcmp(nm, want[i]);
            if (strcmp(nm, want[i]))
                printf("PLAN: %s, not %s\n", nm, want[i]);
        }
    }
    CHECK(good == 4 * DRN_NPLAN, "every chord it named came");
    cs.chord.tonic = (uint8_t)((cs.chord.tonic + 5) % 12);
    i = (int)dru.pkey;
    press(9, 100);
    web_step(200);
    CHECK(dru.nplan == DRN_NPLAN && (int)dru.pkey != i, "another note: another plan");
    cs.chord.tonic = (uint8_t)((cs.chord.tonic + 7) % 12);
    turn(EMU_E_K1, -1);
    turn(EMU_E_K1, -1);
    turn(EMU_E_K1, -1);
    web_step(100);
    CHECK(!dru.nplan && !dru.at, "Stay: none, and home");
    drone_out();
}
static void drone_pictures(int from, int to)     /* the looks: the keys' picture and the whole screen's */
{
    int i;
    uint32_t h;
    char name[48];
    drone_in();
    dru.v[DV_GARDEN] = 0;
    for (i = from; i < to && i < DRN_NLOOK - 1; i++) {
        dru.v[DV_LOOK] = (uint8_t)i;
        dru.v[DV_COLOR] = (uint8_t)(i % DRN_NCOLOR);
        web_step(2200);
        turn(EMU_E_SELECT, 1);
        turn(EMU_E_SELECT, -1);
        web_step(1400);
        CHECK(!drn_full(), "touched: the keys and the knobs");
        snprintf(name, sizeof name, "89-look-%s", DRN_LOOK[i]);
        shot(name);
        h = lcd_sum(16, 156);
        web_step(700);
        CHECK(h != lcd_sum(16, 156), "it moves");
        web_step(8000);
        CHECK(drn_full(), "left alone: the whole screen");
        h = lcd_sum(200, 240);
        snprintf(name, sizeof name, "90-full-%s", DRN_LOOK[i]);
        shot(name);
        web_step(900);
        if (i != DL_RINGS)
            CHECK(h != lcd_sum(200, 240), "down to its foot");
    }
    turn(EMU_E_SELECT, 1);
    web_step(200);
    CHECK(!drn_full(), "one touch: the keys are back");
    drone_out();
}
static void drone_looks_a(void) { drone_pictures(0, 2); }
static void drone_looks_b(void) { drone_pictures(2, 9); }
static void old_numbers(void)                    /* what custom11 kept: its LOOKs by number, the backdrops that are gone */
{
    static const uint8_t WANT[8] = {DL_RINGS, DL_TUNNEL, DL_KALEIDO, DL_RIDGES, DL_RIDGES, DL_RINGS, DL_TUNNEL, DL_AUTO};
    uint32_t i;
    dru.used = 1;
    dru.live = 0;
    for (i = 0; i < DRN_NLOOK; i++) {
        dru.v[DV_LOOK] = (uint8_t)i;
        drn_keep();
        dru.v[DV_LOOK] = 0;
        drn_recall();
        CHECK(dru.v[DV_LOOK] == i, "today's: as it was");
    }
    for (i = 0; i < 8; i++) {
        dru.v[DV_LOOK] = (uint8_t)i;
        drn_keep();
        drk.b[14] = 7;
        drk.b[15] = drn_check(drk.a, drk.b);
        drn_recall();
        CHECK(dru.v[DV_LOOK] == WANT[i], "custom11's: the one it was, or one that is there");
    }
    for (i = 0; i < DRN_NSCENE; i++)
        CHECK(DRN_SCENE[i].v[DV_LOOK] < DRN_NLOOK, "every scene has a picture");
    for (i = 0; i < 256; i++)
        CHECK(cf_bd(i) < FL_NBD && CF_BD_NAME[cf_bd(i)], "a backdrop that is there");
    CHECK(cf_bd(FL_BD_GLOW) == FL_BD_SCENE && cf_bd(FL_BD_DRIFT) == FL_BD_SCENE && cf_bd(FL_BD_ROCKETS) == FL_BD_SCENE &&
          cf_bd(FL_BD_COMET) == FL_BD_COMET, "the ones gone: the scene");
    dru.v[DV_LOOK] = DL_RINGS;
}
static void drone_dice(void)                     /* REC: the dice */
{
    int i, k, bad = 0;
    double top;
    drone_in();
    for (i = 0; i < 12; i++) {
        uint8_t was[DV_N];
        memcpy(was, dru.v, DV_N);
        button(EMU_B_REC);
        CHECK(memcmp(was, dru.v, DV_N) && dru.on && dru.v[DV_LEVEL] == was[DV_LEVEL] && cu.scr == SCR_DRONE, "REC: a surprise");
        level(2500, &top);
        CHECK(top < 0.95, "never clipped");
        for (k = 0; k < DV_N; k++) {
            const char *s;
            int n = drn_named(k, &s);
            bad += dru.v[k] >= (n ? n : 101);
        }
    }
    CHECK(!bad, "all in range");
    drone_out();
}
static void drone_wanders(void)                  /* WANDER, SPARKS and JOURNEY */
{
    int i, k, bad = 0, moved = 0, took = 0;
    uint8_t sparks;
    drone_in();
    dknob(DV_CHORD, 1);
    CHECK(!dru.own, "CHORD: a harmony picked");
    while (dru.v[DV_JOURNEY] < DJ_FAST)
        dknob(DV_JOURNEY, 1);
    dru.v[DV_SPARKS] = 100;
    sparks = dru.nsp;
    for (i = 0; i < 400; i++) {
        web_step(100);
        took |= dru.at;
        for (k = 0; k < DRN_N; k++) {
            moved |= dru.off[k];
            bad += dru.off[k] && k == drn_lowest();
            if (dru.note[k] && drn_note(k) >= DRN_LOW && drn_note(k) < DRN_LOW + CF_NKEYS)
                bad += !drn_has(drn_note(k) - DRN_LOW);
        }
    }
    CHECK((uint8_t)(dru.nsp - sparks) >= 4 && moved && took && !bad, "sparks fall, notes move, the lit keys follow");
    for (i = 0; i < 5; i++)
        dknob(DV_JOURNEY, -1);
    web_step(200);
    CHECK(!dru.at && !dru.jo[0] && !dru.jo[1] && !dru.jo[2] && !dru.jo[3], "Stay: home again");
    drone_out();
}
static void drone_keys(void)                     /* the keys are its notes; OCT; the effects; kept over a power-off */
{
    int k;
    double top;
    uint8_t v[DV_N], n[DRN_N];
    drone_in();
    for (k = 0; k < DRN_N; k++)
        dru.note[k] = 0, dru.off[k] = 0;
    press(7, 100);
    press(11, 100);
    press(14, 100);
    press(18, 100);
    press(21, 100);
    CHECK(drn_count() == 4 && drn_has(7) && drn_has(21) && !cf_sn.n && dru.own, "a fifth key: another goes, the lowest stays");
    press(21, 100);
    CHECK(!drn_has(21) && drn_count() == 3, "again: it leaves");
    turn(EMU_E_PRESETS, 1);
    CHECK(drn_has(7) && drn_count() == 3 && dru.own, "a scene keeps the player's own notes");
    button(EMU_B_OCTUP);
    CHECK(dru.oct == 1 && !cs.chord.octave, "OCT is the drone's here");
    button(EMU_B_OCTUP);
    CHECK(dru.oct == 2, "two up");
    CHECK(drn_inc(103) == drn_inc(91), "too high: an octave down, in tune");
    button(EMU_B_OCTDN);
    button(EMU_B_OCTDN);
    hand(CFX_H_BLOOM, 12);
    hand(CFX_H_TIDE, 12);
    level(4000, &top);
    CHECK(top < 1.0, "BLOOM and TIDE on it");
    web_step(2500);
    dru.v[DV_BREATH] = 91;
    dru.v[DV_PACE] = 13;
    dru.v[DV_WIND] = 7;
    dru.v[DV_AUTO] = DA_FREE;
    dru.on = 0;
    web_step(100);
    memcpy(v, dru.v, DV_N);
    memcpy(n, dru.note, DRN_N);
    memset(&dru, 0, sizeof dru);
    web_step(100);
    CHECK(!memcmp(v, dru.v, DV_N) && !memcmp(n, dru.note, DRN_N) && dru.own && !dru.on, "power-on: as it was left, silent");
    {                                            /* (what custom5 and custom6 kept: no breath, no AUTO) */
        uint8_t *b = drk.b;
        dru.used = 0;
        b[14] = 5;
        b[6] = 1;
        b[11] = b[12] = b[13] = 0;
        b[15] = drn_check(drk.a, drk.b);
        memset(&dru, 0, sizeof dru);
        web_step(100);
        v[DV_SPARKS] = 0;                        /* (its WANDER was at 0: nothing by itself) */
        CHECK(!memcmp(v, dru.v, DV_BREATH) && !memcmp(n, dru.note, DRN_N) && dru.own, "an older record: all it had");
        CHECK(dru.v[DV_BREATH] == DRN_SCENE[dru.scene].v[DV_BREATH] && dru.v[DV_PACE] == DRN_SCENE[dru.scene].v[DV_PACE] &&
              !dru.v[DV_AUTO], ".. and the new ones from its scene");
    }
    {                                            /* (custom7 to 9: WANDER, AIR and SPEED had knobs of their own) */
        uint8_t *b = drk.b;
        dru.used = 0;
        b[14] = 6;
        drk.a[DV_WANDER] = 40;
        drk.a[DV_SPARKS] = 60;
        drk.a[DV_WIND] = 10;
        drk.a[DV_BLEND] = 13;
        b[7 + DV_AIR - DRN_KIT_KEPT] = 30;
        b[15] = drn_check(drk.a, drk.b);
        memset(&dru, 0, sizeof dru);
        web_step(100);
        CHECK(dru.v[DV_SPARKS] == 50 && dru.v[DV_WIND] == 30 && !dru.v[DV_WANDER] && !dru.v[DV_AIR] && !dru.v[DV_BLEND],
              "9.1's: two knobs in one");
    }
    drk.a[13] ^= 1u;
    dru.used = 0;
    memset(&dru, 0, sizeof dru);
    web_step(100);
    CHECK(!drn_count() && dru.v[DV_LEVEL] == 70, "a record that is not whole: a new one");
    button(EMU_B_PLAY);
    button(EMU_B_HOME);
    web_step(700);
    hand(CFX_H_BLOOM, -20);
    hand(CFX_H_TIDE, -20);
    hand_down();
    for (k = 0; k < CFX_H_N; k++)
        CHECK(!cfx_amt[k], "the effects back");
    drone_out();
}
static void drone_theory(void)                   /* where JOURNEY leads: in the scale, by the shortest way, and home */
{
    int c, i, k, j, bad = 0, rub = 0, far = 0, off = 0, homes = 0, kinds, moves = 0, steps = 0;
    drone_in();
    for (c = 0; c < DRN_NMOOD; c++) {
        uint32_t seen = 0;
        uint8_t was[DRN_N];
        for (k = 0; k < DRN_N; k++)
            dru.note[k] = 0;
        dru.v[DV_CHORD] = (uint8_t)c;
        drn_harmony();
        for (i = 0; i < 300; i++) {
            int now[DRN_N], low = drn_lowest(), to, octaves = 1;   /* (one note in octaves: they go together) */
            uint32_t sc = drn_scale();
            for (k = 0; k < DRN_N; k++) {
                now[k] = drn_note(k);
                octaves &= !dru.note[k] || (dru.note[k] - dru.note[low]) % 12 == 0;
            }
            to = drn_where(dru.at, dru.away);
            dru.away = (uint8_t)(to ? dru.away + 1 : 0);
            drn_lead(to, 0);
            seen |= 1u << to;
            homes += !to;
            for (k = 0; k < DRN_N; k++) {
                int m = drn_note(k), d = m - now[k];
                if (!dru.note[k])
                    continue;
                d = d < 0 ? -d : d;
                bad += !((sc >> ((m + 120 - dru.note[low]) % 12)) & 1u) || m < 20 || m > 100;
                far += k != low && d > (octaves ? 12 : 9);
                if (!((sc >> ((m + 120 - dru.note[low]) % 12)) & 1u) || (k != low && m <= drn_note(low)))
                    printf("JOURNEY bad: chord %d, to %d, voice %d on %d, bass %d, scale %03x\n", c, to, k, m, drn_note(low), (unsigned)sc);
                if (k != low)
                    moves += d, steps++;
                off += !to && m != dru.note[k];
                bad += k != low && m <= drn_note(low);
                for (j = 0; j < k; j++)
                    if (dru.note[j]) {
                        int e = drn_note(j) - m;
                        rub += e == 0 || e == 1 || e == -1;
                    }
            }
        }
        for (k = 0, kinds = 0; k < 12; k++)
            kinds += (int)(seen >> k & 1u);
        CHECK(kinds >= 4, "JOURNEY knows more than one way");
        memcpy(was, dru.note, sizeof was);
        drn_lead(0, 0);
        CHECK(!memcmp(was, dru.note, sizeof was), "home is where it was");
    }
    printf("JOURNEY: a voice moves %.2f semitones, home %d of %d\n", steps ? (double)moves / steps : 0.0, homes, 300 * DRN_NMOOD);
    CHECK(!bad, "JOURNEY keeps to the scale, the bass under the rest");
    CHECK(!rub, "no two voices on one note or a semitone apart");
    CHECK(!far && !off && moves < steps * 3, "the voices go short ways");
    drone_out();
}
static double changed(void)                      /* how much of the screen is not as it was the last time, 0 .. 1 */
{
    static uint8_t last[FB_W * FB_H];
    int i, n = 0;
    for (i = 0; i < FB_W * FB_H; i++)
        n += fb[i] != last[i];
    memcpy(last, fb, sizeof last);
    return (double)n / (FB_W * FB_H);
}
static double flower_free(int low)               /* how much of the flower's head nothing is drawn over, 0 .. 1; low: of its stem under it */
{
    int x, y, n = 0, all = 0, up = drf.cy - dru.hy;
    for (y = dru.hy + (low ? 5 : -9); y < dru.hy + (low ? 25 : 0); y++)
        for (x = dru.hx - 11; x <= dru.hx + 11; x++) {
            if (y < 1 || y >= FLH - 3 || fl_px[y * FLW + x] == FL_BG)
                continue;
            all++;
            n += fb[(drf.y0 + 2 * (y + up)) * FB_W + 2 * x] == fl_px[y * FLW + x];
        }
    return all ? (double)n / all : 1.0;
}
static void drone_orbits(void)                   /* the flower in the middle, the rings behind it and before it */
{
    int i;
    double back = 1.0, front = 1.0;
    char name[48];
    drone_in();
    dru.v[DV_GARDEN] = 0;
    dru.v[DV_SPARKS] = 0;
    dru.v[DV_TONE] = 20;
    dru.v[DV_LOOK] = DL_RINGS;
    web_step(16000);
    CHECK(!dru.grow && drn_full() && dru.open == 256, "left alone: the whole screen");
    printf("HEAD: %d %d on the whole screen's 120 x 120\n", drf.cx, drf.cy);
    CHECK(drf.cx > 44 && drf.cx < 76 && drf.cy > 48 && drf.cy < 72, "the flower is in the middle");
    for (i = 0; i < 40; i++) {
        double a, b;
        web_step(230);
        a = flower_free(0);
        b = flower_free(1);
        back = a < back ? a : back;
        front = b < front ? b : front;
        if (i % 13 == 0) {
            snprintf(name, sizeof name, "91-orbits-%d", i / 13);
            shot(name);
        }
    }
    printf("ORBITS: at least %.0f %% of the head free, %.0f %% of the stem\n", back * 100.0, front * 100.0);
    CHECK(back > 0.97, "the further half of a ring is behind the flower");
    CHECK(front < 0.95 && front > 0.3, "the nearer one before its stem");
    drone_out();
}
static void drone_breathes(void)                 /* BREATH, PACE and AIR: one breath for the sound, the rings and the flower */
{
    double top, v, lo = 1e9, hi = 0, air = 0, tone;
    int i, k, at_lo = 0, at_hi = 0, rad[2] = {0, 0}, was, jump = 0;
    uint8_t turns;
    drone_in();
    dru.v[DV_GARDEN] = dru.v[DV_SPARKS] = dru.v[DV_MOTION] = dru.v[DV_WIND] = 0;
    dru.v[DV_LOOK] = DL_RINGS;
    dknob(DV_MOTION, 40);
    dknob(DV_MOTION, -40);
    web_step(3000);
    CHECK(!dru.v[DV_BREATH] && drx.q > 4090, "MOTION Off: level");
    dru.v[DV_BREATH] = 100;
    dru.v[DV_PACE] = 0;
    CHECK(drn_pace() == 20000u, "twenty seconds a breath");
    dru.v[DV_PACE] = 100;
    CHECK(drn_pace() < 3200u, "or three");
    web_step(1000);
    turns = brt.turns;
    web_step(15000);
    turns = (uint8_t)(brt.turns - turns);
    CHECK(turns == 4 || turns == 5, "so many of them");
    dru.v[DV_PACE] = 72;
    for (i = 0; i < 70; i++) {
        v = level(100, &top);
        if (v > hi)
            hi = v, at_hi = brt.lung;
        if (v < lo)
            lo = v, at_lo = brt.lung;
    }
    printf("DRONE BREATH: the fullest %.0f times the emptiest (lungs %d and %d)\n", hi / (lo + 1e-12), at_hi, at_lo);
    CHECK(hi > lo * 20 && at_hi > 170 && at_lo < 90, "it breathes");
    for (i = 0; i < 900 && !(brt.lung > 250); i++)
        web_step(20);
    {
        rad[1] = drs.r[3];
        shot("98-breath-full");
        CHECK(flo.air > 200, "the flower too");
        for (i = 0; i < 900 && !(brt.lung < 4); i++)
            web_step(20);
        web_step(300);
        rad[0] = drs.r[3];
        shot("98-breath-empty");
        CHECK(flo.air < 20, "and back");
    }
    printf("DRONE BREATH: a ring %d wide empty, %d full\n", rad[0], rad[1]);
    CHECK(rad[1] > rad[0] * 5 / 4, "the rings with it");
    for (i = 0, was = brt.lung; i < 300; i++) {  /* (PACE turned while it breathes: no step) */
        if (i % 10 == 0)
            dru.v[DV_PACE] = (uint8_t)(i / 10 % 2 * 100);
        web_step(20);
        k = brt.lung - was;
        jump = (k < 0 ? -k : k) > jump ? (k < 0 ? -k : k) : jump;
        was = brt.lung;
    }
    CHECK(jump < 24, "PACE turned: no jump");
    dru.v[DV_PACE] = 50;
    dru.v[DV_BREATH] = 100;
    web_step(2500);
    tone = level(1500, &top);
    dru.v[DV_WIND] = 100;
    for (i = 0; i < 900 && brt.flow < 170; i++)
        web_step(20);
    for (i = 0; i < 300; i++) {
        int32_t l[32], r[32];
        memset(l, 0, sizeof l);
        memset(r, 0, sizeof r);
        drn_noise(l, r, 32, drx.s, drx.f, drx.ag >> 8, 2, 1);
        for (k = 0; k < 32; k++)
            air += (double)l[k] * l[k] / (300.0 * 32.0);
    }
    printf("AIR: %.0f (of 32768) at its loudest; the drone's power %.6f\n", sqrt(air), tone);
    CHECK(air > 300.0 * 300.0 && air < 5000.0 * 5000.0, "AIR is heard");
    dru.v[DV_PACE] = 100;                        /* (every other breath without: the drone's own beating evens out) */
    for (k = 0, tone = v = 0; k < 12; k++) {
        dru.v[DV_WIND] = k & 1 ? 100 : 0;
        for (i = 0; i < 900 && brt.lung > 20; i++)
            web_step(20);
        for (i = 0; i < 900 && brt.flow < 170; i++)
            web_step(20);
        *(k & 1 ? &v : &tone) += level(400, &top);
    }
    printf("AIR: with it %.2f times the power\n", v / tone);
    CHECK(v > tone * 1.1 && v < tone * 6, "and no louder than the drone by much");
    level(9000, &top);
    CHECK(top < 0.95, "never clipped");
    drone_out();
}
static void drone_pulses(void)                   /* PULSE: its note values, on the beat; a slide from one to the next */
{
    int i, k, bpm = cs.bpm;
    drone_in();
    cs.bpm = 120;
    cf_send_config();
    dru.v[DV_SPARKS] = 0;
    dknob(DV_PULSE, -9);
    CHECK(!dru.v[DV_PULSE], "Off");
    for (k = 1; k < DRN_NPULSE; k++) {
        static const double HZ[DRN_NPULSE] = {0, 0.5, 1, 2, 4, 8, 16};
        uint32_t was, pos;
        int turns = 0, off = 0, on = 0;
        double hz;
        was = drx.inc;
        dknob(DV_PULSE, 1);
        web_step(60);
        CHECK(dru.v[DV_PULSE] == k, "one further");
        CHECK(k == 1 || (drx.inc > was && drx.inc < (was + drn.pinc) * 6u / 10u), "a slide, not a jump");
        web_step(3500);
        CHECK(drx.inc - drn.pinc + drn.pinc / 500u < drn.pinc / 250u, "there");
        for (i = 0, was = drn.pp, pos = drb.pos; i < 6000; i++) {
            web_step(1);
            turns += drn.pp < was && was - drn.pp > 0x80000000u;
            was = drn.pp;
            if (drb.pos != pos) {
                pos = drb.pos;
                if (pos % drx.every == 0) {
                    int32_t e = (int32_t)drn.pp;
                    on++;
                    off += (e < 0 ? -e : e) > 0x14000000;
                }
            }
        }
        hz = turns / 6.0;
        printf("PULSE %s: %.2f a second, %d of %d off the beat\n", DRN_PULSE[k], hz, off, on);
        CHECK(hz > HZ[k] * 0.9 - 0.2 && hz < HZ[k] * 1.1 + 0.2, "its speed");
        CHECK(on > 1 && off * 10 <= on, "on the beat");
    }
    dknob(DV_PULSE, 1);
    CHECK(dru.v[DV_PULSE] == DRN_NPULSE - 1, "1/32: the end");
    cs.bpm = (uint16_t)bpm;
    cf_send_config();
    drone_out();
}
static void drone_auto(int how, int ms)          /* AUTO turns the dials, gives them back, and keeps off what is the player's */
{
    uint8_t v[DV_N], kit[16], swing[16];
    static const int8_t HAND[CFX_H_N] = {2, -3, 1, 4};
    int i, k, bad = 0, moved = 0, hands = 0, far = 0, seen = 0, lied = 0, was[DK_N], tone;
    double top, most = 0;
    drone_in();
    dknob(DV_LEVEL, 1);
    memcpy(cfx_amt, HAND, CFX_H_N);
    web_step(600);
    for (i = 0; i < how; i++)
        dknob(DV_AUTO, 1);
    CHECK(cu.pop == POP_MSG && cu.scr == SCR_DRONE, "ALGORITHM: AUTO, and what it does in words");
    web_step(300);
    shot(how == DA_CALM ? "99-auto-calm" : "99-auto-on");
    memcpy(v, dru.mine, DV_N);
    v[DV_AUTO] = (uint8_t)how;
    memcpy(kit, drk.a, 16);
    memcpy(swing, drk.b, 16);
    CHECK(dru.live == 1 && dru.v[DV_AUTO] == how, "AUTO on");
    page(0);
    for (i = 0; i < ms / 1000; i++) {
        int to[DK_N];
        for (k = 0; k < DK_N; k++)
            was[k] = dk_at(k), to[k] = dk_goal(k);
        level(1000, &top);
        most = top > most ? top : most;
        for (k = 0; k < DV_N; k++) {
            const char *s;
            int n = drn_named(k, &s);
            bad += dru.v[k] >= (n ? n : 101);
        }
        for (k = 0; k < DK_N; k++) {
            int own = dk_of(v, HAND, k), d = dk_at(k) - own;
            moved |= (d != 0) << k;
            if (!dk_places(k) && dk_fx(k) < 0)
                far = (d < 0 ? -d : d) > far ? (d < 0 ? -d : d) : far;
            if (to[k] >= 0 && dk_goal(k) == to[k]) {   /* (the point on its rim: there it goes, and nowhere else) */
                seen++;
                lied += abs(to[k] - dk_at(k)) > abs(to[k] - was[k]);
            }
        }
        for (k = 0; k < CFX_H_N; k++)
            hands |= (cfx_amt[k] != HAND[k]) << k;
        if (i == 12)
            shot(how == DA_CALM ? "99-auto-calm-dials" : "99-auto-dials");
    }
    for (i = k = 0; i < DK_N; i++)
        k += moved >> i & 1;
    printf("AUTO %s: %d dials moved (%x), up to %d, hands %x, peak %.3f, a goal seen %d times\n", DRN_AUTO[how], k, moved, far, hands, most, seen);
    CHECK(!bad && most < 0.95 && k >= 3, "it turns the dials, none out of range");
    CHECK(seen > 5 && !lied, "each where its point says");
    CHECK(how != DA_CALM || (!hands && far <= 18 && !(moved & ~(1 << DK_FILTER | 1 << DK_BLEND | 1 << DK_MOTION | 1 << DK_MELODY)) &&
          dru.v[DV_WIND] == v[DV_WIND]), "Calm: near the player's own, nothing that blows or is louder");
    CHECK(!(hands >> CFX_H_BLOOM & 1) && !(hands >> CFX_H_TIDE & 1), "never what has no dial here");
    CHECK(!(moved >> DK_LEVEL & 1) && !(moved >> DK_SPACE & 1), "never LEVEL or SPACE");
    CHECK(!memcmp(kit, drk.a, 16) && !memcmp(swing, drk.b, 16), "nothing of it is kept");
    dknob(DV_TONE, dru.v[DV_TONE] > 50 ? -3 : 3);
    v[DV_TONE] = dru.v[DV_TONE];
    tone = 0;
    for (i = 0; i < 20; i++) {
        web_step(1000);
        tone |= dru.v[DV_TONE] != v[DV_TONE] || dk_auto(DK_FILTER);
    }
    CHECK(!tone && dru.mine[DV_TONE] == v[DV_TONE], "a dial turned by hand is the player's: it stays there");
    for (i = 0; i < how; i++)
        dknob(DV_AUTO, -1);
    v[DV_AUTO] = 0;
    CHECK(!dru.v[DV_AUTO], "AUTO off");
    web_step(9000);
    CHECK(!dru.live && !memcmp(v, dru.v, DV_N), "all of it back to the player's own");
    CHECK(!memcmp(cfx_amt, HAND, CFX_H_N), "and the four");
    memset(cfx_amt, 0, CFX_H_N);
    drone_out();
}
/* AUTO Manual: nothing by itself, HOME's keys pick the chord */
static void drone_manual(void)
{
    uint8_t v[DV_N], n[DRN_N];
    cf_set_t was = cs;
    int i, k, stay = 1, seen = 0;
    cs.chord.algo = CF_ALG_TOP;
    cs.chord.quantize = CF_Q_BASIC;
    cs.chord.tonic = 0;
    cs.chord.scale = CF_SC_MAJOR;
    cs.chord.keys = 0;
    cf_send_config();
    drone_in();
    for (i = 0; i < 3; i++)
        dknob(DV_JOURNEY, 1);
    dknob(DV_SPARKS, 9);
    memcpy(v, dru.v, DV_N);
    dknob(DV_AUTO, -1);
    CHECK(drn_manual() && cu.pop == POP_MSG, "left of Off: Manual, and a word");
    shot("99-manual-says");
    web_step(2600);
    CHECK(!dru.v[DV_JOURNEY] && !dru.v[DV_SPARKS] && dru.mine[DV_JOURNEY] == DJ_FAST, "nothing goes its own way");
    for (i = 0; i < CF_NKEYS; i++) {             /* every root in turn: the scale's chord, the bass on it, four notes at most */
        int idx, low, third;
        if (cf_key_role_cfg(&dru.man.cfg, i, &idx) != CF_ROLE_ROOT)
            continue;
        press(i, 60);
        low = drn_note(drn_lowest());
        third = 0;
        for (k = 0; k < DRN_N; k++)
            third |= dru.note[k] ? 1 << (drn_note(k) - low) % 12 : 0;
        seen++;
        stay &= low % 12 == cf_key_root_note(&dru.man.cfg, i) % 12 && low >= 24 && low <= 52 && (third & 24) && drn_count() >= 3;
        CHECK(drn_scaled(), "in HOME's KEY and SCALE");
    }
    CHECK(seen == 16 && stay && dru.on, "sixteen keys, sixteen chords");
    press(row_key(0, 4), 60);                    /* C */
    memcpy(n, dru.note, DRN_N);
    CHECK(dru.note[drn_lowest()] % 12 == 0, "C");
    web_step(600);
    shot("99-manual");
    for (i = 0; i < CF_NKEYS; i++) {             /* an upper key alone: the same root, another kind */
        int idx;
        if (cf_key_role_cfg(&dru.man.cfg, i, &idx) != CF_ROLE_BUTTON || cf_is_off(&dru.man.cfg, idx))
            continue;
        press(i, 60);
        CHECK(dru.note[drn_lowest()] % 12 == 0 && drn_count() >= 3 && dru.mbtn == 1u << idx, "C still, with that button's chord");
        seen += memcmp(n, dru.note, DRN_N) != 0;
    }
    CHECK(seen >= 16 + 8, "they change it");
    press(row_key(0, 4), 60);
    CHECK(!memcmp(n, dru.note, DRN_N) && !dru.mbtn, "the key alone: the scale's own again");
    for (i = 0; i < CF_NKEYS && !(cf_key_role_cfg(&dru.man.cfg, i, &k) == CF_ROLE_BUTTON && cf_is_off(&dru.man.cfg, k)); i++)
        ;
    press(i, 60);
    CHECK(!memcmp(n, dru.note, DRN_N) && !dru.man.hold, "HOLD: nothing, it holds in any case");
    memcpy(n, dru.note, DRN_N);
    for (i = 0; i < 300; i++) {                  /* half a minute: it stays */
        web_step(100);
        stay &= !memcmp(n, dru.note, DRN_N) && !dru.jo[0] && !dru.jo[1] && !dru.jo[2] && !dru.jo[3] && !dru.off[0] && !dru.off[1] && !dru.off[2] &&
                !dru.off[3];
    }
    CHECK(stay && dru.live == 1 && !(cf_sn.out.sounding), "it holds what was picked, and HOME stays silent");
    cs.chord.algo = CF_ALG_TOP_LOCK;             /* Lock: the button stays for the chords after it, once more: gone */
    cf_send_config();
    web_step(60);
    for (i = 0; !cf_key_is_upper(i); i++)
        ;
    press(i, 60);
    k = dru.mbtn;
    press(row_key(0, 0), 60);
    CHECK(k && dru.mbtn == k, "Lock: the next chord is of its kind too");
    press(i, 60);
    CHECK(!dru.mbtn, "the button again: the scale's own");
    drn_presets(1);
    web_step(100);
    CHECK(!dru.v[DV_JOURNEY] && !dru.v[DV_SPARKS] && drn_count() >= 3, "a scene meanwhile: its sound, still nothing by itself");
    drn_presets(-1);
    memcpy(dru.mine, v, DV_N);
    dknob(DV_AUTO, 1);
    CHECK(!dru.v[DV_AUTO], "Off");
    web_step(3000);
    CHECK(!dru.live && dru.v[DV_JOURNEY] == v[DV_JOURNEY] && dru.v[DV_SPARKS] == v[DV_SPARKS], "left: they are back");
    drone_out();
    cs = was;
    cf_send_config();
    cu_spell_update();
    web_step(60);
}
static void drone_auto_calm(void) { drone_auto(DA_CALM, 45000); }
static void drone_auto_free(void) { drone_auto(DA_FREE, 40000); }
static void drone_auto_wild(void)
{
    uint8_t v[DV_N], notes[DRN_N];
    drone_auto(DA_WILD, 30000);
    drone_in();                                  /* (PLAY while it is on: the drone goes out, and the knobs are back) */
    web_step(40);
    memcpy(v, dru.v, DV_N);
    memcpy(notes, dru.note, DRN_N);
    dru.v[DV_AUTO] = v[DV_AUTO] = DA_WILD;
    web_step(9000);
    CHECK(dru.live == 1 && memcmp(v, dru.v, DV_N), "on its way");
    drn_set(DV_CHORD, (v[DV_CHORD] + 3) % DRN_NMOOD);
    web_step(40);
    CHECK(memcmp(notes, dru.note, DRN_N) && !memcmp(notes, drk.b, DRN_N), "another chord: the player's notes are the ones kept");
    drn_presets(1);
    web_step(40);
    CHECK(!memcmp(dru.note, drk.b, DRN_N), ".. and the notes of a scene picked meanwhile");
    drn_presets(-1);
    memcpy(dru.v, v, DV_N);
    memcpy(dru.mine, v, DV_N);
    drn_harmony();
    web_step(3000);
    button(EMU_B_PLAY);
    web_step(6000);
    CHECK(!dru.on && !dru.live && !memcmp(v, dru.v, DV_N), "PLAY: silent, the knobs back, AUTO as it is set");
    CHECK(!cfx_amt[0] && !cfx_amt[1] && !cfx_amt[2] && !cfx_amt[3], "ALGORITHM too");
    dru.v[DV_AUTO] = 0;
    drone_out();
}
/* AUTO's Sleep: calmer, darker and softer, silent after twenty minutes; the night may come over it */
static void drone_sleep(void)
{
    static const int8_t HAND[CFX_H_N] = {6, 0, -4, 2};
    uint8_t v[DV_N];
    double top, full, soft;
    int i;
    drone_in();
    dru.v[DV_TONE] = 90;
    dru.v[DV_SPARKS] = 60;
    dru.v[DV_MOTION] = 0;
    dru.v[DV_BREATH] = 0;
    memcpy(v, dru.v, DV_N);
    memcpy(cfx_amt, HAND, CFX_H_N);
    for (i = 0; i < DA_SLEEP; i++)
        dknob(DV_AUTO, 1);
    CHECK(dru.v[DV_AUTO] == DA_SLEEP, "the last of AUTO's");
    dknob(DV_AUTO, 1);
    CHECK(dru.v[DV_AUTO] == DA_SLEEP, "an end, not round to Manual");
    shot("24-sleep-says");
    web_step(2600);
    CHECK(drn_sleeps() && drn_awake() > 1190000u && !dru.hush, "twenty minutes to go");
    shot("24-sleep");
    web_step(17000);
    CHECK(dru.v[DV_TONE] < 90 && dru.v[DV_TONE] >= 86 && dru.v[DV_BREATH] >= 1 && dru.v[DV_BREATH] <= 4, "slowly, slowly");
    CHECK(dru.v[DV_LEVEL] == 70, "LEVEL as it was");
    dknob(DV_TONE, 2);
    CHECK(dru.mine[DV_TONE] == dru.v[DV_TONE], "a knob turned meanwhile is the player's");
    v[DV_TONE] = dru.v[DV_TONE];
    for (i = 0; i < 90; i++) {                   /* (time flies) */
        dru.go[0].t = cu.now;
        web_step(20);
    }
    CHECK(dru.v[DV_TONE] == 14 && !dru.v[DV_SPARKS] && dru.v[DV_BREATH] == 85, "dark, no sparks, a deep breath");
    CHECK(!cfx_amt[0] && !cfx_amt[1] && !cfx_amt[2] && !cfx_amt[3], "nothing from ALGORITHM");
    ngt.still = ngt_limit() - 500u;
    web_step(16000);
    CHECK(cf_dark == NGT_SEEN && dru.on, "it rings on in the dark");
    shot("24-sleep-night");
    full = level(14000, &top);
    dru.turn = cu.now + DRN_HUSH_MS / 2u;
    web_step(400);
    soft = level(14000, &top);
    printf("SLEEP: power %.5f, half the way down %.5f\n", full, soft);
    CHECK(soft < full * 0.7 && drn_loud() >= 33 && drn_loud() <= 37, "LEVEL half of what it was, and heard");
    CHECK(!dru.v[DV_PULSE] && dru.v[DV_JOURNEY] == DJ_STAY, "no beat any more, and it stays where it is");
    dru.turn = cu.now + 4000u;
    web_step(3000);
    CHECK(dru.on && dru.hush > 250u, "all but silent");
    web_step(9000);
    CHECK(!dru.on && !dru.v[DV_AUTO] && !dru.live && !dru.hush, "good night");
    CHECK(level(500, &top) < 0.000001, "silent");
    v[DV_AUTO] = 0;
    CHECK(!memcmp(v, dru.v, DV_N) && !memcmp(cfx_amt, HAND, CFX_H_N), "the knobs are the player's again");
    CHECK(cf_dark == NGT_SEEN, "and the night goes on");
    button(EMU_B_PLAY);
    web_step(900);
    CHECK(!cf_dark && dru.on, "a touch, and all of it is back");
    memset(cfx_amt, 0, CFX_H_N);
    drone_out();
}
/* the garden goes with the music: a calm drone has half of one, a wild one more, and it goes back */
static void drone_dress(int wild)
{
    dru.v[DV_LOOK] = DL_RINGS;
    dru.v[DV_SPARKS] = wild ? 100 : 0;
    dru.v[DV_MELODY] = wild ? 2 : 0;
    dru.v[DV_TONE] = wild ? 80 : 20;
    if (!wild)
        dru.mleft = 0;
}
static void drone_calm(void)                     /* from nothing: a minute grows the calm one's garden */
{
    uint32_t t, at[3];
    drone_in();
    drone_dress(0);
    CHECK(!dru.grow, "silent: no garden");
    for (t = 0; t < 3u; t++) {
        web_step(20000);
        at[t] = dru.grow;
    }
    shot("91-garden-calm");
    printf("GARDEN: calm %u %u %u of 1000, heat %d\n", (unsigned)(at[0] / 64u), (unsigned)(at[1] / 64u), (unsigned)(at[2] / 64u), drn_heat());
    CHECK(at[0] < at[1] && at[2] > 20000u && at[2] < 50000u, "a quiet drone: half a garden");
    drone_out();
}
static void drone_wild(void)                     /* from the calm one's: more, and back to it */
{
    uint32_t wild;
    int heat, i;
    char name[48];
    drone_in();
    drone_dress(0);
    web_step(2000);
    heat = drn_heat();
    dru.grow = 34000u;
    drone_dress(1);
    for (i = 0; i < 4; i++) {
        web_step(7000);
        snprintf(name, sizeof name, "91-garden-wild-%d", i);
        shot(name);
    }
    wild = dru.grow;
    printf("GARDEN: heat %d; wild %u of 1000, heat %d\n", heat, (unsigned)(wild / 64u), drn_heat());
    CHECK(wild > 42000u && drn_heat() > heat + 40, "more goes on: more garden");
    dru.v[DV_COLOR] = DRN_MOODY;
    web_step(1500);
    shot("91-mood-wild");
    drone_dress(0);
    web_step(24000);
    CHECK(dru.grow < wild - 5000u && dru.grow > 20000u, "and calmer again");
    shot("91-mood-calm");
    drn_quit();
    web_step(15000);
    CHECK(!dru.grow, "silent: the garden goes");
    drone_out();
}
static void drone_garden(void)                   /* the scenes' own garden over a minute and more; rings shot out */
{
    static const int AT[4] = {4, 18, 36, 58};
    int i;
    uint32_t t;
    char name[48];
    drone_in();
    for (i = 0, t = 0; i < 4; i++) {
        web_step((uint32_t)AT[i] * 1000u - t);
        t = (uint32_t)AT[i] * 1000u;
        snprintf(name, sizeof name, "92-garden-%03ds", AT[i]);
        shot(name);
        printf("GARDEN: %d s, %u of 1000\n", AT[i], (unsigned)(dru.grow / 64u));
    }
    CHECK(dru.grow > 30000u, "overgrown");
    drn_kick();
    for (i = 0; i < 4; i++) {
        web_step(700);
        snprintf(name, sizeof name, "93-ring-out-%d", i);
        shot(name);
    }
    turn(EMU_E_SELECT, 1);
    web_step(300);
    shot("94-garden-keys");
    drone_out();
}
/* the rings are one figure: as many petals as the lowest note gives, never one line over another however wild it gets, and
 * they lie round the flower as Saturn's do: behind it, more than one of them, and before its stem */
static void drone_rosette(void)
{
    int i, j, k, a, x, y, gap = 9999, apart = 9999, out = 0, back = 0, behind[3] = {0}, before = 0;
    drone_in();
    for (i = 0; i < 40; i++) {
        int up, over = 0;
        web_step(i ? 260 : 4000);
        up = drf.cy - dru.hy;
        for (k = 0; k < 3; k++) {
            drn_ring_t g = drn_line(drs.r[k + 1], drs.ph + drs.late * (k + 1));
            int hid = 0;
            for (a = 0; a < 1024; a++) {
                uint8_t p, q;
                drn_ring_xy(a, drn_ring_r(&g, a * drs.lobes), &x, &y);
                if (x < 1 || x >= FLW - 1 || y <= up || y >= up + FLH - 2)
                    continue;
                p = fl_px[(y - up) * FLW + x];
                q = fb[(drf.y0 + 2 * y) * FB_W + 2 * x];
                hid += y < drf.mid && p != FL_BG && q == p;
                over += y >= drf.mid && p != FL_BG && q != p;
            }
            behind[k] += hid > 0;
        }
        before += over > 0;
    }
    printf("RINGS: behind the flower in %d, %d and %d of 40 pictures, before its stem in %d\n", behind[0], behind[1], behind[2], before);
    CHECK(behind[0] > 34 && behind[1] > 34 && before > 34, "they go round the flower");
    dru.v[DV_TONE] = 100;
    dru.v[DV_MOTION] = 100;
    for (i = 0; i < 4; i++) {
        char name[32];
        dru.own = 1;
        for (k = 0; k < DRN_N; k++) {
            dru.note[k] = (uint8_t)(36 + i + 5 * k);
            dru.off[k] = dru.jo[k] = 0;
        }
        web_step(300);
        for (j = 0; j < 60; j++) {
            dru.act = 1000;
            web_step(60);
            for (a = 0; a < 1024; a += 16) {
                int last = -1;
                for (k = 0; k < 2 * DRN_N; k++) {
                    drn_ring_t g = drn_line(drs.r[k / 2] + (drs.r[k / 2 + 1] - drs.r[k / 2]) * (k % 2 + 1) / 2, drs.ph + drs.late * (k + 1) / 2);
                    int r = drn_ring_r(&g, a);
                    if (dru.lvl[k / 2] < 128)
                        continue;
                    gap = last >= 0 && r - last < gap ? r - last : gap;
                    last = r;
                }
                for (k = 0; k < DRN_NWAVE; k++) {   /* .. those on their way: over the next one out, or over the rim */
                    drn_ring_t g, h;
                    int m;
                    if (drn_wave_at(k, &g) < 0)
                        continue;
                    out++;
                    back += drn_ring_r(&g, a) < last;
                    for (m = 0; m < DRN_NWAVE; m++)
                        if (m != k && drn_wave_at(m, &h) >= 0 && h.r > g.r) {
                            x = drn_ring_r(&h, a) - drn_ring_r(&g, a);
                            apart = x < apart ? x : apart;
                        }
                }
            }
        }
        CHECK(dru.petals == 5 + (36 + i) % 4 && dru.fold == 255, "as many petals as the lowest note gives");
        snprintf(name, sizeof name, "93-rosette-%d", dru.petals);
        shot(name);
    }
    printf("RINGS: never closer than %d sixteenths of a pixel, those on their way %d (%d seen), heat %d\n", gap, apart, out, drn_heat());
    CHECK(gap > 4 && apart > 4, "no line over another");
    CHECK(out > 1000 && !back, "those that leave go outwards from the rim");
    drone_out();
}
/* the sky goes on over the land when there is the whole screen for it: as dark as it gets at the top, stars in all of it,
 * and they twinkle; and the land has depth: seen from the right, from the left, what is far off is somewhere else */
static int slid(const uint8_t *a, const uint8_t *b)   /* .. how far a ridge has gone to the right from a to b */
{
    int s, x, best = 1 << 30, at = 99;
    for (s = -14; s <= 14; s++) {
        int d = 0;
        for (x = 16; x < FLW - 16; x++)
            d += abs((b[x + s] & 127) - (a[x] & 127));
        if (d < best)
            best = d, at = s;
    }
    return at;
}
static int moon_x(void)                          /* .. where the moon is on the canvas */
{
    int x, y, n = 0, sum = 0;
    for (y = 12; y < 38; y++)
        for (x = 76; x < FLW; x++)
            if (fl_px[y * FLW + x] == FL_C(FL_R_SAND, 0))
                n++, sum += x;
    return n ? sum / n : -99;
}
static void drone_sky(void)
{
    static uint8_t was[2][3][FL_BW], seen[FLW * FL_UP];
    int i, k, x, y, up, dark[3] = {0, 0, 0}, stars = 0, places = 0, glints = 0, none = 0, moon[2];
    drone_in();
    dru.v[DV_GARDEN] = 0;
    web_step(15000);
    CHECK(drn_full() && drf.h == FLW, "the whole screen");
    up = drf.h - FLH;
    for (x = 0; x < FLW; x++)
        for (y = 0; y < 8; y++) {                /* (the top; the last rows of the sky's canvas, the first of the land's) */
            dark[0] += fb[(2 * y) * FB_W + 2 * x] == FL_BG;
            dark[1] += fb[(2 * (up - 8 + y)) * FB_W + 2 * x] == FL_BG;
            dark[2] += fb[(2 * (up + y)) * FB_W + 2 * x] == FL_BG;
        }
    printf("SKY: dark %d %% at the top, %d and %d %% where the land's begins\n", dark[0] * 100 / 960, dark[1] * 100 / 960, dark[2] * 100 / 960);
    CHECK(dark[0] < 958 && dark[0] > dark[1] && dark[1] - dark[2] < 160 && dark[1] - dark[2] > -160, "one sky, without a seam");
    for (i = 0; i < 160; i++) {
        int now = 0;
        web_step(130);
        for (y = 1; y < up - 6; y++)
            for (x = 1; x < 76; x++) {           /* (left of the moon) */
                const uint8_t *p = fb + (2 * y) * FB_W + 2 * x;
                uint8_t c = p[0], r = p[2];
                stars += i == 0 && c >= FL_C(0, 0) && (c == FL_INK || c < FL_PAL_SIZE);
                if (r == p[-2] && r == p[2 * FB_W] && r == p[-2 * FB_W] && r != c && r >= FL_C(0, 0) &&
                    (c == FL_INK || c == r - 1 || c == r - 2)) {   /* (four rays alike, brighter in the middle) */
                    now++;
                    places += !seen[y * FLW + x];
                    seen[y * FLW + x] = 1;
                }
            }
        glints += now;
        none += !now;
    }
    shot("94-sky-whole");
    printf("STARS: %d there, %.1f of them glint at a time, none in %d of 160 pictures, %d places in 20 s\n", stars, glints / 160.0, none, places);
    CHECK(glints > 160 && glints < 160 * 8 && none < 40 && places >= 10, "they twinkle, now here, now there");
    for (k = 0; k < 2; k++) {
        flo.pan = k ? 256 : -256;
        flo.rise = 0;
        flo.backdrop = FL_BD_SCENE;
        fl_backdrop(&flo, &fl_cv);
        memcpy(was[k], fl_bg.ridge, sizeof was[k]);
        moon[k] = moon_x();
    }
    printf("DEPTH: from one side to the other the moon goes %d, the range %d, the hills %d, the ground %d\n", moon[1] - moon[0],
           slid(was[0][0], was[1][0]), slid(was[0][1], was[1][1]), slid(was[0][2], was[1][2]));
    CHECK(moon[1] - moon[0] >= 9 && slid(was[0][0], was[1][0]) == 8 && slid(was[0][1], was[1][1]) == 4 && !slid(was[0][2], was[1][2]),
          "the further off, the more it goes along");
    {
        int lo = 999, hi = -999, low = 999, up = -999;
        for (i = 0; i < 300; i++) {
            web_step(130);
            lo = flo.pan < lo ? flo.pan : lo, hi = flo.pan > hi ? flo.pan : hi;
            low = flo.rise < low ? flo.rise : low, up = flo.rise > up ? flo.rise : up;
        }
        printf("LOOKED AT from %d to %d, and from %d to %d high\n", lo, hi, low, up);
        CHECK(hi - lo > 280 && hi < 360 && lo > -360, "the drone rocks one to and fro");
        CHECK(low < -30 && up > 30, "and lifts one with its breath");
    }
    drone_out();
    web_step(9000);
    CHECK(!flo.pan && !flo.rise, "HOME, nothing sounds: straight before it");
    for (i = 0; i < 3; i++) {                    /* the middle of the keys, their right end, their left one */
        static const uint8_t KEY[3] = {14, 26, 0};
        web_keys(1u << KEY[i]);
        web_step(5000);
        moon[0] = flo.pan;
        printf("CHORD on %d: from %d\n", flo.chord.root, flo.pan);
        CHECK(i == 0 ? abs(flo.pan) < 30 : i == 1 ? flo.pan > 150 : flo.pan < -150, "from the side the hand plays on");
        web_keys(0);
        web_step(300);
    }
    web_step(17000);
    CHECK(abs(flo.pan) < 10, "and back, in no hurry");
    for (i = 0, k = 999; i < 60; i++) {          /* a cloud that passes before the moon dims it, it does not cut it in two */
        int n = 0;
        web_step(1500);
        for (y = 14; y < 34; y++)
            for (x = 84; x < 108; x++)
                n += fl_px[y * FLW + x] >= FL_C(FL_R_SAND, 0) && fl_px[y * FLW + x] < FL_C(FL_R_SAND, 3);
        k = n < k ? n : k;
    }
    printf("MOON: never fewer than %d points of it\n", k);
    CHECK(k > 45, "the moon is whole, clouds or not");
}
/* the more goes on, the bigger the flower gets: longer, wider petals and one more ring of them; and slowly back. A quiet
 * drone's, and HOME's, is as it always was; and there is room for it */
static int bloom_wide(int *top)                  /* .. the crown's width on the canvas, and its highest tip */
{
    int i, lo = 999, hi = -999;
    for (i = 0; i < flo.nseg; i++) {
        const fl_seg_t *s = &flo.seg[i];
        if (s->slot < FL_SLOT_CROWN || s->kind != FL_K_PETAL || !s->alive || s->sx < 0)
            continue;
        lo = s->sx < lo ? s->sx : lo;
        hi = s->sx > hi ? s->sx : hi;
        *top = s->sy < *top ? s->sy : *top;
    }
    return hi - lo;
}
static int bloom_mean(int hot, int *top)
{
    int i, sum = 0;
    for (i = 0; i < 40; i++) {
        if (hot)
            dru.act = 1000;
        web_step(100);
        sum += bloom_wide(top);
    }
    return sum / 40;
}
static void drone_blooms(void)
{
    int i, k, calm, wild, after, top = 99, shown = 0;
    drone_in();
    dru.v[DV_SPARKS] = 0;
    web_step(9000);
    calm = bloom_mean(0, &top);
    CHECK(!flo.lush, "a quiet drone: as it always was");
    for (i = 0; i < flo.nseg; i++)
        shown += flo.seg[i].slot == FL_SLOT_OUTER && flo.seg[i].sx >= 0;
    CHECK(!shown, "its outer ring not out");
    shot("96-bloom-calm");
    bloom_mean(1, &top);
    top = 99;
    wild = bloom_mean(1, &top);
    shot("96-bloom-wild");
    CHECK(flo.lush > 240, "all of it");
    CHECK(top > 0, "there is room for it");
    for (i = 0; i < 120 && flo.lush; i++)
        web_step(100);
    CHECK(i > 20 && i < 120, "it goes slowly");
    after = bloom_mean(0, &k);
    printf("BLOOMS: %d wide, %d when much goes on (its highest tip %d from the top), %d after %d ms\n", calm, wild, top, after, i * 100);
    CHECK(wild * 10 > calm * 14 && wild < 60, "much bigger");
    CHECK(abs(after - calm) <= 3, "and it is the old one again");
    button(EMU_B_HOME);                          /* .. on HOME too while the drone goes on, whatever is played over it */
    top = 99;
    for (i = 0; i < 6; i++) {
        web_keys(1u << (i * 2) | 1u << 17);      /* (a ninth: the tallest plant) */
        bloom_mean(1, &top);
        web_keys(0);
        web_step(200);
    }
    printf("BLOOMS on HOME: the highest tip %d from the top\n", top);
    CHECK(top >= 0, "never cut off at the top");
    shot("96-bloom-home");
    drone_out();
    web_step(9000);
    CHECK(!flo.wild && !flo.lush, "gone with the drone");
}
/* .. and with what is played on HOME: now and then a chord leaves it as it is, the faster they come the bigger it gets */
static int bloom_played(int n, int ms, int *top)   /* n chords, one in so many ms: how wide it is at the last ones */
{
    static const uint8_t KEY[4] = {7, 4, 0, 14};
    int i, wide = 0;
    for (i = 0; i < n; i++) {
        web_keys(1u << KEY[i & 3] | 1u << 3);    /* (with M7) */
        web_step((uint32_t)(ms * 2 / 3));
        web_keys(0);
        web_step((uint32_t)(ms - ms * 2 / 3));
        if (i >= n - 8)
            wide += bloom_wide(top);
    }
    return wide / 8;
}
static void home_blooms(void)
{
    int calm, beat, fast, i, top = 99, big;
    calm = bloom_played(12, 2400, &top);
    CHECK(!flo.lush && !flo.wild, "a chord every other second: as it always was");
    beat = bloom_played(24, 500, &top);
    big = flo.lush;
    fast = bloom_played(60, 200, &top);
    shot("16-home-blooms");
    printf("BLOOMS as it is played: %d wide, %d with a chord a beat (%d), %d with five a second (%d); the highest tip %d\n", calm,
           beat, big, fast, flo.lush, top);
    CHECK(big > 60 && big < 200 && flo.lush > 210, "the faster the bigger");
    CHECK(beat > calm + 2 && fast > beat + 4 && fast * 10 > calm * 14, "and one sees it");
    CHECK(top >= 0, "there is room for it");
    button(EMU_B_ENV);
    CHECK(cu.scr == SCR_ENV && !flo.wild, "not behind words");
    button(EMU_B_HOME);
    web_step(200);
    CHECK(flo.wild > 150, "back on HOME: again");
    for (i = 0; i < 150 && flo.lush; i++)
        web_step(100);
    CHECK(i > 20 && i < 150, "slowly back");
}
static void drone_garden_looks(void)             /* .. over the bright pictures too */
{
    int i;
    char name[48];
    drone_in();
    dru.grow = 40000u;
    for (i = 1; i < DRN_NLOOK - 1; i++) {
        dru.v[DV_LOOK] = (uint8_t)i;
        dru.v[DV_COLOR] = (uint8_t)(i % DRN_NCOLOR);
        web_step(1500);
        drn_kick();
        web_step(7000);
        snprintf(name, sizeof name, "95-garden-%s", DRN_LOOK[i]);
        shot(name);
    }
    drone_out();
}
static void drone_sings(int from, int to)        /* phrases: in the scale, on the beat */
{
    int i, k, n, bad = 0, odd = 0;
    drone_in();
    dru.v[DV_LOOK] = DL_RINGS;
    dru.v[DV_SPARKS] = 100;
    for (k = from; k < to && k < DRN_NMELODY; k++) {
        uint8_t was = dru.nsp;
        n = 0;
        dru.v[DV_MELODY] = (uint8_t)k;
        dru.mleft = 0;
        web_step(1500);
        for (i = 0; i < 1500; i++) {
            web_step(20);
            for (; was != dru.nsp; was++, n++) {
                bad += !drn_fits(dru.sp[was % DRN_NSEEN].m ? dru.sp[was % DRN_NSEEN].m : drn_note(drn_lowest()));
                odd += k != DM_SPARKS && drb.q[was % DRN_NSPARK].at % 12u != 0 && drb.q[was % DRN_NSPARK].at != drb.tick;
            }
        }
        printf("MELODY %s: %d notes in 30 s\n", DRN_MELODY[k], n);
        CHECK(n >= 6 && n < 150, "it sings, and it leaves room");
    }
    CHECK(!bad, "every note fits");
    CHECK(odd < 4, "phrases fall on the eighths");
    drone_out();
}
static void drone_sings_a(void) { drone_sings(0, 1); }
static void drone_sings_b(void) { drone_sings(1, 2); }
static void drone_sings_c(void) { drone_sings(2, 9); }
static int row_key(int upper, int n)             /* the n-th key of a row */
{
    int k;
    for (k = 0; k < CF_NKEYS; k++)
        if (cf_key_is_upper(k) == upper && cf_key_place(k) == n)
            return k;
    return 0;
}
static void drone_beats(void)                    /* its drums: eleven keys, eleven sounds; the white ones a loop's steps */
{
    int i, l, b, bad = 0, at = 0;
    double top, most = 0, p[SQ_NLANE];
    sq_pat_t *q;
    drone_in();
    pads_in();
    CHECK(drn_pads(), "its page");
    q = sq_cur();
    CHECK(q == &sq_drn.p && q->kit == SQ_KIT_DRONE && !sq_drums(q), "its own, in its own kit");
    web_step(100);
    CHECK(ds_tune == (drn_note(drn_lowest()) + 129) % 12 - 6, "tuned to the drone's lowest note");
    shot("33-drums");
    dru.v[DV_LEVEL] = 0;
    web_step(3000);
    for (l = 0; l < SQ_NLANE; l++) {
        web_keys(1u << row_key(1, l));
        p[l] = level(900, &top);
        most = top > most ? top : most;
        CHECK(squ.lane == l, "each black key its own drum");
        web_keys(0);
        web_step(1500);
        printf("DRONE KIT %-9s power %.6f peak %.3f\n", sq_lane_name((uint32_t)l), p[l], top);
        CHECK(p[l] > 0.0000005 && top > 0.004, "heard");
    }
    CHECK(most < 0.9, "and gentle");
    dru.v[DV_LEVEL] = 100;
    dru.v[DV_SUB] = 100;
    web_keys(1u << row_key(1, 0));
    level(3000, &top);
    CHECK(top < 0.97, "never clipped");
    web_keys(0);
    dru.v[DV_LEVEL] = 70;
    dru.v[DV_SUB] = 0;
    web_step(500);
    press(row_key(0, 0), 80);
    press(row_key(0, 6), 80);
    press(row_key(0, 15), 600);
    for (b = 0; b < (int)sq_tbars(q, SQ_DRUMS); b++)
        bad += q->hit[0][sq_ts(q, SQ_DRUMS) + b] != (SQ_HIT(0) | SQ_HIT(6) | SQ_HIT(15) | SQ_ACC(15));
    CHECK(!bad, "the white keys: its steps in every bar, held: an accent");
    press(row_key(0, 6), 80);
    CHECK(!(q->hit[0][0] & SQ_HIT(6)), "again: gone");
    press(row_key(1, 9), 80);
    press(row_key(0, 4), 80);
    CHECK(q->hit[9][0] == SQ_HIT(4) && q->hit[0][0] & SQ_HIT(15), "the bowl has steps of its own");
    shot("33-drums-steps");
    q->hit[9][1] = 0;
    web_step(60);
    shot("33-drums-one-bar");
    for (i = 0; i < 4200; i++) {
        web_step(1);
        at |= sq_steps_at(q) >= 0 ? 1 << sq_steps_at(q) : 0;
        if (i % 700 == 690) {
            char nm[24];
            snprintf(nm, sizeof nm, "33-drums-%d", i);
            printf("RUN %d: step %d, bar %d\n", i, sq_steps_at(q), (int)cf_sn.sq_n);
            shot(nm);
        }
    }
    CHECK(at == 0xFFFF, "the light runs over all sixteen");
    memset(q->hit, 0, sizeof q->hit);
    web_step(300);
    drone_out();
}static void drone_home(void)                     /* HOME over it: its notes in its colour; JOURNEY Follow */
{
    int k, n, bad, keys = cs.chord.keys, low, root = -1, btn = -1, idx;
    drone_in();
    web_step(1500);
    button(EMU_B_HOME);
    web_step(900);
    if (cs.chord.keys)
        button(EMU_B_HOME);
    web_step(900);
    CHECK(!cs.chord.keys && dru.on, "chords over the drone");
    for (k = 0, n = 0, bad = 0; k < CF_NKEYS; k++) {
        cf_keycap_t c;
        memset(&c, 0, sizeof c);
        ui_keycap(k, &c);
        n += c.glow != 0;
        bad += cf_key_role_cfg(&cs.chord, k, &idx) == CF_ROLE_ROOT && !!c.glow != drn_chordal(cf_key_root_note(&cfc_shadow, k));
    }
    CHECK(n >= 3 && !bad && drn_tint() != 0xFF, "the keys show what the drone holds");
    web_step(300);
    shot("96-home-over-drone");
    web_keys(1u << 7);
    web_step(500);
    shot("96-home-over-drone-hit");
    web_keys(0);
    web_step(300);
    button(EMU_B_HOME);
    web_step(1700);
    CHECK(cs.chord.keys, "Keys over the drone");
    shot("97-keys-over-drone-rest");
    web_keys(1u << 7 | 1u << 10 | 1u << 14);
    web_step(500);
    CHECK(!strcmp(cu_name, "Cm"), "Keys names a chord");
    shot("97-keys-over-drone");
    web_keys(0);
    web_step(300);
    button(EMU_B_HOME);
    web_step(900);
    dru.v[DV_JOURNEY] = DJ_FOLLOW;
    low = drn_lowest();
    for (k = 0; k < CF_NKEYS && root < 0; k++) {
        int m = cf_key_root_note(&cfc_shadow, k);
        if (m >= 0 && (m + 120 - dru.note[low]) % 12 == 5)
            root = k;
    }
    for (k = 0; k < CF_NKEYS && btn < 0; k++)
        if (cf_key_role_cfg(&cs.chord, k, &idx) == CF_ROLE_BUTTON && !cf_is_off(&cs.chord, (uint32_t)idx))
            btn = k;
    CHECK(root >= 0 && btn >= 0, "a fourth up on the keys");
    web_keys(1u << root);
    web_step(600);
    CHECK(!dru.at, "Follow: a note alone is a tune, it stays");
    web_keys(1u << root | 1u << btn);
    web_step(600);
    web_keys(0);
    web_step(300);
    CHECK(dru.at == 5, "Follow: the drone goes where the hands go");
    dru.v[DV_JOURNEY] = 0;
    web_step(200);
    CHECK(!dru.at, "and home");
    if (!cs.chord.keys != !keys)
        button(EMU_B_HOME);
    drone_out();
}
static void drone_ways(void)                     /* from HOME to the drone and back, a little at a time */
{
    int i, keys = cs.chord.keys;
    double most = 0, part;
    char name[48];
    drone_in();
    button(EMU_B_HOME);
    web_step(2400);
    CHECK(cu.scr == SCR_HOME && dru.on, "on HOME, the drone rings");
    CHECK(!dru.show && !dru.veil, "HOME as it always is");
    web_buttons(1u << EMU_B_HOME);
    web_step(500);
    CHECK(cu.scr == SCR_HOME && dru.show && dru.veil, "HOME held: something comes");
    web_buttons(0);
    web_step(1200);
    CHECK(cu.scr == SCR_HOME && !dru.show && !dru.veil && cs.chord.keys != keys, "let go early: Keys, and it is gone");
    button(EMU_B_HOME);
    web_step(1200);
    CHECK(cs.chord.keys == keys, "and back");
    changed();
    web_buttons(1u << EMU_B_HOME);
    for (i = 0; i < 50; i++) {
        web_step(40);
        part = changed();
        most = part > most ? part : most;
        if (i % 6 == 5) {
            snprintf(name, sizeof name, "97w-in-%04d", (i + 1) * 40);
            shot(name);
        }
    }
    web_buttons(0);
    CHECK(cu.scr == SCR_DRONE && dru.show == 255 && !dru.veil, "the drone is there");
    printf("WAY IN: at most %.0f %% of the screen changes at once\n", most * 100.0);
    CHECK(most < 0.6, "no cut");
    web_step(5000);
    for (i = 0; i < 100 && !dru.open; i++)
        web_step(40);
    for (i = 0; i < 4; i++) {
        snprintf(name, sizeof name, "97w-open-%d", i);
        shot(name);
        web_step(240);
    }
    web_step(400);
    CHECK(dru.open == 256, "the whole screen");
    turn(EMU_E_SELECT, 1);
    web_step(100);
    shot("97w-touched");
    web_step(600);
    CHECK(!dru.open, "a touch: the keys are back");
    button(EMU_B_HOME);
    for (i = 0; i < 4; i++) {
        snprintf(name, sizeof name, "97w-out-%d", i);
        shot(name);
        web_step(180);
    }
    web_step(900);
    CHECK(cu.scr == SCR_HOME && !dru.show && !dru.veil && cs.chord.keys == keys, "HOME again");
    drone_out();
}
static void which_chord(void)                    /* SEL again: the keys name a chord */
{
    static const struct { const char *name; uint8_t k[6]; } C[] = {   /* (semitones over F3, the leftmost key, + 1) */
        {"C", {8, 12, 15}}, {"Cm", {8, 11, 15}}, {"C/E", {12, 15, 20}}, {"C7", {8, 12, 15, 18}}, {"Cmaj7", {8, 12, 15, 19}},
        {"Am7", {5, 8, 12, 15}}, {"C6", {8, 12, 15, 17}}, {"Bm7b5", {7, 10, 13, 17}}, {"Cdim7", {8, 11, 14, 17}},
        {"Caug", {8, 12, 16}}, {"Csus4", {8, 13, 15}}, {"Csus2", {8, 10, 15}}, {"Cadd9", {8, 12, 15, 22}},
        {"C9", {8, 12, 15, 18, 22}}, {"Dm7", {10, 13, 17, 20}}, {"C5", {8, 15}}, {"F", {1, 5, 8, 13}},
    };
    uint32_t i, k;
    int keys = cs.chord.keys, algo = cs.chord.algo, was;
    fnd_t o;
    char b[16];
    for (i = 0; i < sizeof C / sizeof C[0]; i++) {
        fnd.keys = 0;
        for (k = 0; k < 6; k++)
            if (C[i].k[k])
                fnd.keys |= 1u << (C[i].k[k] - 1);
        fnd_lit(&o);
        fnd_name(o.root, o.mask, o.bass != o.root ? o.bass : -1, b);
        CHECK(!strcmp(b, C[i].name), C[i].name);
        if (strcmp(b, C[i].name))
            fprintf(stderr, "  %s, not %s\n", b, C[i].name);
    }
    for (i = 1; i < 1u << 12; i++) {             /* anything has an answer that fits its places */
        fnd_read(i, (int)(i % 12u), &o);
        CHECK(o.root >= 0 && o.mask, "an answer");
        fnd_name(o.root, o.mask, -1, b);
    }
    if (keys)
        button(EMU_B_HOME);
    web_step(900);
    fnd.keys = 0;
    button(EMU_B_SEL);
    CHECK(cu.scr == SCR_SEL && !fnd.on, "SEL: the chord buttons");
    web_step(300);
    shot("34-sel");
    was = cu.sel_btn;
    turn(EMU_E_SELECT, 1);
    CHECK(cu.scr == SCR_SEL && fnd.on && cs.chord.keys, "SELECT: which chord is it?");
    web_step(300);
    shot("35-chord-empty");
    press(7, 120);
    shot("36-chord-one");
    press(11, 120);
    shot("36-chord-two");
    press(14, 120);
    press(18, 120);
    CHECK(fnd.keys == (1u << 7 | 1u << 11 | 1u << 14 | 1u << 18), "taps gather");
    web_step(200);
    shot("37-chord-cmaj7");
    press(18, 120);
    press(16, 120);
    web_step(200);
    shot("37-chord-c6");
    fnd_lit(&o);
    CHECK(o.root == 0 && o.other == 9, "C6 is Am7 too");
    turn(EMU_E_K4, 1);
    fnd_lit(&o);
    CHECK(o.bass == 4 && o.n == 4, "INV: the C goes up");
    turn(EMU_E_SELECT, 1);
    CHECK(!fnd.on && !cs.chord.keys, "SELECT: the button again");
    turn(EMU_E_SELECT, -1);
    CHECK(fnd.on && !fnd.keys, "and a new one to find");
    turn(EMU_E_K1, 1);
    CHECK(fnd.keys == (1u << 7 | 1u << 11 | 1u << 14), "a knob: C first");
    turn(EMU_E_K1, 2);
    turn(EMU_E_K2, 1);
    turn(EMU_E_K3, 1);
    fnd_lit(&o);
    fnd_name(o.root, o.mask, -1, b);
    printf("the knobs ask for %s\n", b);
    CHECK(o.root == 1 && (o.mask >> 3 & 1u) && o.n >= 4, "ROOT, TYPE, ADD: its keys light");
    web_step(200);
    shot("38-chord-by-knobs");
    for (k = 0; k < 12; k++) {                   /* every root, type and addition stays on the keys */
        int t, a;
        turn(EMU_E_K1, 1);
        for (t = 0; t < CF_NTYPES; t++)
            turn(EMU_E_K2, k & 1 ? -1 : 1);
        for (a = 0; a < CF_NADDS; a++) {
            turn(EMU_E_K3, k & 1 ? -1 : 1);
            CHECK(fnd.keys && !(fnd.keys >> CF_NKEYS), "on the keys");
        }
    }
    button(EMU_B_SEL);
    CHECK(cu.scr == SCR_HOME && !fnd.on && !cs.chord.keys && cs.chord.algo == algo && cu.sel_btn == was, "SEL again: HOME, chords as before");
    button(EMU_B_SEL);
    turn(EMU_E_SELECT, 1);
    button(EMU_B_ENV);
    CHECK(cu.scr == SCR_ENV && !fnd.on && !cs.chord.keys, "another page: chords again");
    button(EMU_B_HOME);
    web_step(900);
    if (keys)
        button(EMU_B_HOME);
    web_step(900);
}
static void echo_in_time(void)                   /* ECHO clicks to note values and follows the tempo */
{
    cf_fx_t was = cs.fx;
    int i, bpm = cs.bpm;
    uint32_t l, r, seen = 0;
    CHECK(!cfx_div, "the middle: the delay as it is set");
    for (i = 1; i <= CFX_BLOOM_MAX; i++) {
        hand(CFX_H_ECHO, 1);
        web_step(40);
        seen |= 1u << cfx_div;
        if (i % 3 == 1) {
            char name[48];
            snprintf(name, sizeof name, "39-echo-%d", i / 3);
            shot(name);
        }
    }
    CHECK(seen == (1u << 4 | 1u << 7 | 1u << 9 | 1u << 10) && cfx_div == 4 && !strcmp(four_word(CFX_H_ECHO), "1/16"),
          "right: a quarter, a dotted eighth, an eighth, a sixteenth: faster and faster");
    hand(CFX_H_ECHO, 3 - CFX_BLOOM_MAX);
    cs.bpm = 120;
    cf_send_config();
    web_step(300);
    xf_delay_times(&l, &r);
    CHECK(l == XD_FS / 2u && r == l && !strcmp(cfx_echo_name(), "1/4"), "a quarter at 120: half a second");
    cs.bpm = 100;
    cf_send_config();
    web_step(300);
    xf_delay_times(&l, &r);
    CHECK(l > XD_FS * 599u / 1000u && l < XD_FS * 601u / 1000u, "another tempo: it follows");
    cs.bpm = 60;
    cf_send_config();
    web_step(300);
    xf_delay_times(&l, &r);
    CHECK(l > XD_FS * 499u / 1000u && l < XD_FS * 501u / 1000u && !strcmp(cfx_echo_name(), "1/8"), "too slow for a quarter: an eighth, and it says so");
    cs.bpm = (uint16_t)bpm;
    cf_send_config();
    hand(CFX_H_ECHO, -20);
    settle();
    CHECK(!cfx_div && !memcmp(&cfx_set, &was, sizeof was), "the middle again");
    hand(CFX_H_ECHO, -20);
    settle();
    CHECK(!cfx_div && xf.d_rev && !strcmp(four_word(CFX_H_ECHO), "reverse"), "left: backwards");
    shot("39-echo-back");
    cs.bpm = 100;
    cf_send_config();
    {                                            /* one short stroke: silence, then it swells up to where it was struck */
        double top, a = level(300, &top), b, c;
        press(14, 60);
        level(180, &top);                        /* (its own tail) */
        a = level(100, &top);
        b = level(120, &top);
        c = level(120, &top);
        printf("BACK %.6f %.6f %.6f slice %u\n", a, b, c, (unsigned)xf.d_rn);
        CHECK(xf.d_rv && xf.d_rn >= 1024u && xf.d_rn <= XD_RMAX + 1024u, "a slice at a time");
        CHECK(b + c > 0.002 && (b > a || c > a), "and it comes back later, louder than what was left of it");
    }
    cs.bpm = (uint16_t)bpm;
    cf_send_config();
    hand(CFX_H_ECHO, 20);
    settle();
    press(14, 60);
    web_step(200);
    CHECK(!xf.d_rev && !xf.d_rv, "the middle: forwards again");
    hand_down();
    web_step(2600);
}
/* what 24 played users stumbled over in custom3 */
static void stumbles(void)
{
    double top, a, b;
    int i, n0, e;
    cf_fx_t was = cs.fx;
    /* a note held into EDIT let go there hung */
    web_step(2500);
    for (i = 0; i < CF_NKEYS && !cf_key_is_upper(i); i++)
        ;
    button(EMU_B_HOME);
    CHECK(cs.chord.keys, "Keys");
    web_keys(1u << i);
    web_step(200);
    button(EMU_B_ENV);
    web_keys(1u << i);
    web_step(100);
    web_keys(0);
    web_step(200);
    CHECK(cu.scr == SCR_ENV && !gated() && !cf_sn.out.sounding, "a key held into ENV lets go there");
    /* HOME twice to be sure of it */
    button(EMU_B_HOME);
    button(EMU_B_HOME);
    CHECK(cu.scr == SCR_HOME && cs.chord.keys, "HOME twice from another page: HOME, nothing switched");
    web_step(900);
    button(EMU_B_HOME);
    CHECK(!cs.chord.keys, "later: Keys and chords, as ever");
    /* the four go along to the next page; both OCT buttons over them: all stops, nothing else */
    button(EMU_B_FX);
    CHECK(four.on, "FX: the four");
    button(EMU_B_ENV);
    CHECK(four.on && cu.scr == SCR_ENV, "they go along");
    button(EMU_B_HOME);
    web_buttons(1u << EMU_B_OCTDN);
    web_step(40);
    web_buttons(1u << EMU_B_OCTDN | 1u << EMU_B_OCTUP);
    web_step(40);
    web_buttons(0);
    web_step(40);
    CHECK(four.on && !cs.chord.octave, "both OCT: they stay, and no octave");
    hand_down();
    web_step(1500);
    button(EMU_B_PLAY);
    web_step(500);
    CHECK(cf_sn.running, "the beat runs");
    web_buttons(1u << EMU_B_OCTDN | 1u << EMU_B_OCTUP);
    web_step(40);
    web_buttons(0);
    web_step(200);
    CHECK(!cf_sn.running && !cf_sn.sq_on, "both OCT: that stops too");
    web_step(2500);
    web_step(3000);
    /* a high pass turned right up let nothing through */
    fx_page();
    for (i = 0; i < CFX_N && cfx_sel() != CFX_FILTER; i++)
        turn(EMU_E_SELECT, i ? 1 : -6);
    CHECK(cfx_sel() == CFX_FILTER, "the filter");
    turn(EMU_E_K1, 1);
    turn(EMU_E_K2, 1);
    turn(EMU_E_K2, 1);
    CHECK(cs.fx.v[CFX_FILTER][0] == 2 && cs.fx.v[CFX_FILTER][1] < 40, "HPF starts where it is heard");
    turn(EMU_E_K3, 100);
    web_keys(1u << 11);
    web_step(300);
    a = level(800, &top);
    web_keys(0);
    CHECK(top > 0.0005, "HPF all the way up: thin, not gone");
    printf("HPF at its top: peak %.4f, power %.7f\n", top, a);
    cs.fx = was;
    cf_fx_apply(&cs.fx);
    button(EMU_B_HOME);
    web_step(2500);
    /* the bass goes with the chords till its own knob is turned; to look at a page changes nothing */
    button(EMU_B_ENV);
    turn(EMU_E_K2, 8);
    printf("SOFT: link %d, chords %u, bass %u (%s, %s)\n", cs.env_link, (unsigned)cf_env_val(CF_PART_CHORD, 0), (unsigned)cf_env_val(CF_PART_BASS, 0), cf_snd[0].name, cf_snd[1].name);
    CHECK(cs.env_link && env_near(), "SOFT: the bass goes along");
    button(EMU_B_LFO);
    turn(EMU_E_SELECT, 1);
    CHECK(cu.scr == SCR_BASS && cu.page[SCR_BASS] == 1 && cs.env_link, "LFO, its second page: a look");
    turn(EMU_E_K2, 25);
    e = cf_env_val(CF_PART_BASS, 0);
    CHECK(!cs.env_link && e != cf_env_val(CF_PART_CHORD, 0), "the bass's own SOFT");
    button(EMU_B_ENV);
    turn(EMU_E_K2, 3);
    CHECK(cf_env_val(CF_PART_BASS, 0) == e, "it stays when the chords' is turned");
    button(EMU_B_LFO);
    turn(EMU_E_PRESETS, 1);
    CHECK(cs.env_link && env_near(), "another bass goes along again");
    turn(EMU_E_PRESETS, -1);
    /* a sound picked after an edit is not "edited" */
    button(EMU_B_HOME);
    web_step(700);
    CHECK(cu.edited[0], "edited");
    turn(EMU_E_PRESETS, 1);
    web_step(200);
    CHECK(!cu.edited[0], "the next sound is not");
    turn(EMU_E_PRESETS, -1);
    web_step(200);
    /* M and m7 held: 7 */
    {
        int M = -1, m7 = -1, idx;
        for (i = 0; i < CF_NKEYS; i++)
            if (cf_key_role_cfg(&cs.chord, i, &idx) == CF_ROLE_BUTTON) {
                const cf_form_t *f = cf_button_form(&cs.chord, idx);
                if (f->type == CF_T_MAJ && !f->add)
                    M = i;
                if (f->type == CF_T_MIN && f->add == CF_A_b7)
                    m7 = i;
            }
        cs.chord.quantize = CF_Q_BASIC;
        cf_send_config();
        web_keys(1u << M | 1u << m7);
        web_step(100);
        web_keys(1u << 14);
        web_step(200);
        CHECK(cf_sn.out.sounding && cf_sn.out.n == 4 && cf_sn.out.type == CF_T_MAJ && ((cf_sn.out.mask >> 10) & 1u), "M with m7: a seventh chord");
        shot("33-seventh");
        web_keys(0);
        web_step(200);
        press(m7, 60);
        web_keys(1u << 9);
        web_step(200);
        CHECK(!strcmp(cu_name_sub, "ii"), "D minor in C is ii");
        web_keys(0);
        web_step(100);
        press(m7, 60);
        press(M, 60);
        web_keys(1u << 9);
        web_step(200);
        CHECK(!strcmp(cu_name_sub, "II"), "D major in C is II");
        web_keys(0);
        web_step(100);
        press(M, 60);
    }
    /* a new FM-1's PLAY is a metronome, and is heard; a rhythm turned on starts over that beat at once */
    CHECK(!cs.metro_level, "the click's LEVEL is off");
    button(EMU_B_PLAY);
    CHECK(cf_sn.running && cu.pop == POP_MSG && cf_click_level(), "PLAY: the beat, and a word");
    button(EMU_B_SEQ);
    CHECK(cu.scr == SCR_SEQ, "LOOP");
    turn(EMU_E_ALGO, 3);
    turn(EMU_E_K2, 1);
    web_step(500);
    CHECK(cf_sn.sq_on && sq_drums(sq_cur()) && !cf_click_level(), "RHYTHM there: a ready one plays, the click goes");
    button(EMU_B_PLAY);
    web_step(100);
    CHECK(!cf_sn.sq_on && !cf_sn.running, "and off");
    turn(EMU_E_K2, -1);
    CHECK(!sq_has(squ.pat), "turned back: nothing is left of it");
    turn(EMU_E_ALGO, -3);
    button(EMU_B_HOME);
    web_step(700);
    /* a pattern of chords sounds the same under Keys */
    {
        uint8_t got[2][8];
        int r, gn[2] = {0, 0};
        button(EMU_B_REC);
        web_step(2600);
        for (i = 7; i < 15; i += 4) {
            web_keys(1u << i);
            web_step(1700);
            web_keys(0);
            web_step(300);
        }
        button(EMU_B_REC);
        web_step(300);
        button(EMU_B_PLAY);
        button(EMU_B_HOME);
        web_step(900);
        for (r = 0; r < 2; r++) {
            uint32_t t;
            CHECK(!!cs.chord.keys == r && !cf_sn.sq_on, r ? "Keys" : "chords");
            button(EMU_B_PLAY);
            for (t = 0; t < 400 && !(cf_sn.sq_on && cf_sn.sq_dn); t++)
                web_step(10);
            web_step(2300);
            gn[r] = cf_sn.sq_dn;
            memcpy(got[r], cf_sn.sq_dnote, 8);
            button(EMU_B_PLAY);
            web_step(200);
            button(EMU_B_HOME);
        }
        CHECK(gn[0] && gn[0] == gn[1] && !memcmp(got[0], got[1], (size_t)gn[0]), "a pattern's chords are its own, whatever the keys are");
        CHECK(!cs.chord.keys, "chords again");
    }
    /* REC over a beat of one's own: on it, not away from it */
    n0 = squ.pat;
    sq_st.pat[n0].nev = 0;
    sq_st.pat[n0].hit[0][0] = 0x11;
    button(EMU_B_PLAY);
    web_step(600);
    CHECK(cf_sn.sq_on && cf_sn.sq_pat == n0, "the beat plays");
    button(EMU_B_REC);
    web_step(400);
    CHECK(cf_sn.sq_on && squ.pat == n0 && cu.scr == SCR_SEQ && squ.trk == SQ_CHORDS, "REC: into it, it plays on");
    b = level(200, &top);
    (void)b;
    button(EMU_B_REC);
    web_step(200);
    CHECK(cu.scr == SCR_HOME, "nothing played: back where REC was pressed");
    button(EMU_B_PLAY);
    seq_to(SCR_SEQ);
    button(EMU_B_SAVE);
    CHECK(cu.scr == SCR_SEQ && cu.pop == POP_MSG, "SAVE on a loop says why it does nothing");
    n0 = squ.pat;
    memset(&sq_st.pat[n0], 0, sizeof sq_st.pat[n0]);
    sqk.last = 0xFF;
    button(EMU_B_HOME);
    web_step(3000);
    CHECK(cu.scr == SCR_HOME && !cf_sn.running, "HOME, quiet");
}
static void algo_choices(void)                   /* ALGORITHM: nothing at first, then what the player says, place by place */
{
    cf_set_t was = cs, set;
    uint8_t own[sizeof drk.rsv];
    cf_knob_t a, b;
    int pl, c, n = 0;
    memcpy(own, drk.rsv, sizeof own);
    memset(drk.rsv, 0, sizeof drk.rsv);
    turn(EMU_E_ALGO, 1);
    CHECK(cu.pop == POP_MSG && cu.scr == SCR_HOME && !memcmp(&was.chord, &cs.chord, sizeof was.chord) && was.accent == cs.accent, "no choice yet: it says where, and turns nothing");
    shot("26-algo-none");
    web_step(2500);
    for (pl = 0; pl < 2; pl++) {
        if (pl == 1)
            cs.chord.keys = 1;
        cf_send_config();
        for (c = 1; c < AC_N; c++) {
            int8_t h[CFX_H_N];
            uint32_t scr = cu.scr;
            set = cs;
            memcpy(h, cfx_amt, sizeof h);
            drk.rsv[pl] = ALGO[c].was;
            CHECK(algo_at(pl) == (uint32_t)c, "found by its number");
            algo_info((uint32_t)c, &a);
            turn(EMU_E_ALGO, 3);
            algo_info((uint32_t)c, &b);
            if (!strcmp(a.val, b.val) && a.bar == b.bar) {
                turn(EMU_E_ALGO, -3);
                algo_info((uint32_t)c, &b);
            }
            CHECK(cu.scr == scr, "no page opens");
            if (!strcmp(a.val, b.val) && a.bar == b.bar)
                printf("ALGO %d %s: %s\n", pl, ALGO[c].name, a.val);
            CHECK(strcmp(a.val, b.val) || a.bar != b.bar, "it turns");
            if (c == AC_KEY || c == AC_TEMPO) {
                char name[24];
                snprintf(name, sizeof name, "26-algo-%d", n++);
                shot(name);
            }
            cs = set;
            memcpy(cfx_amt, h, sizeof h);
            cf_send_config();
            cf_fx_apply(&cs.fx);
        }
    }
    cs.chord.keys = 0;
    cf_send_config();
    web_step(900);
    button(EMU_B_GLO);
    glo_to(GLO_ALGO);
    memset(drk.rsv, 0, sizeof drk.rsv);
    turn(EMU_E_K1, 1);
    turn(EMU_E_K2, 1);
    turn(EMU_E_K2, 1);
    CHECK(algo_at(0) == AC_TEMPO && algo_at(1) == AC_KEY && !drk.rsv[2], "one for each place");
    CHECK(drk.rsv[0] == 4 && drk.rsv[1] == 6, "kept by custom11's numbers");
    shot("32-controls-algo");
    for (c = n = 0; c < 40; c++) {               /* custom11's twenty-seven: twelve are here, the others none */
        drk.rsv[1] = (uint8_t)c;
        CHECK(algo_at(1) < AC_N && (!algo_at(1) || ALGO[algo_at(1)].was == c), "itself, or none");
        n += algo_at(1) != AC_NONE;
    }
    CHECK(n == 12, "twelve");
    drk.rsv[1] = 0;
    for (c = 0; c < 20; c++)
        turn(EMU_E_K2, 1);
    CHECK(algo_at(1) == AC_VOLUME, "Volume all the way to the right");
    for (c = 0; c < 20; c++)
        turn(EMU_E_K2, -1);
    CHECK(!algo_at(1), "None on the left");
    turn(EMU_E_K3, 3);
    CHECK(algo_at(2) == AC_AUTO && !drk.rsv[2], "the drone's is AUTO, and stays that");
    glo_to(GLO_MIX);
    button(EMU_B_GLO);
    memcpy(drk.rsv, own, sizeof own);
    cs = was;
    cf_send_config();
    cf_fx_apply(&cs.fx);
    cu_spell_update();
    web_step(1600);
}

static void records(void)                        /* what an older record says */
{
    cf_set_t s = cs;
    s.accent = CF_COL_LIME;
    s.chord.keys = 0;
    cfs_sanitize(&s);
    CHECK(s.accent == CF_COL_LIME, "Lime picked here stays");
    s.accent = 5;
    cfs_sanitize(&s);
    CHECK(s.accent == 5, "a colour picked in 8.1 stays");
    s.accent = 0x65;
    s.chord.keys = 5;
    cfs_sanitize(&s);
    CHECK(s.accent == 0x65 && s.chord.keys == 5, "Gold in Sky, SUSTAIN On: kept");
    s.accent = 0x7F;
    s.chord.keys = 4;
    cfs_sanitize(&s);
    CHECK(s.accent == CF_COL_OWN && s.chord.keys == 0, "out of range: the defaults");
    {                                            /* .. and the whole way in: a record of 8.1 */
        cf_set_t was = cs;
        cf_own_t own = cx;
        cs.accent = CF_COL_LIME;
        cs.lights = 1;
        cf_settings_record();
        cf_rec.s = cs;                           /* (nothing of this edition's in it) */
        cf_rec.check = cfs_fnv(&cf_rec.s, sizeof cf_rec.s);
        CHECK(st_put(CF_SET_OBJ, &cf_rec, sizeof cf_rec, 0) == 0 && cf_settings_load(), "a record of 8.1");
        CHECK(cs.accent == CF_COL_OWN && !cs.lights, "8.1's Lime: the theme's own colour, and its lit keys dark");
        cs = was;
        cx = own;
        memcpy(cfx_amt, cx.amt, sizeof cfx_amt);
        cf_send_config();
        web_step(3000);
    }
}

static void lock_on_hold(void)
{
    int k = hold_key();
    CHECK(k >= 0, "Top has a HOLD key");
    press(k, 120);
    CHECK(cs.chord.algo == CF_ALG_TOP_LOCK && cf_sn.out.hold, "a tap holds, as ever");
    press(k, 120);
    CHECK(!cf_sn.out.hold, "a tap lets go");
    web_keys(1u << k);
    web_step(1100);
    CHECK(cs.chord.algo == CF_ALG_TOP, "held: Lock off");
    shot("23-lock-off");
    web_step(1200);
    CHECK(cs.chord.algo == CF_ALG_TOP, "still held: once only");
    web_keys(0);
    web_step(100);
    CHECK(!cf_sn.out.hold && !cf_sn.out.sounding, "nothing is left held");
    web_keys(1u << k);
    web_step(200);
    web_keys(1u << k | 1u << 7);
    web_step(1200);
    CHECK(cs.chord.algo == CF_ALG_TOP, "played with another key: HOLD, not Lock");
    web_keys(0);
    web_step(100);
    press(k, 120);                               /* (HOLD off again) */
    press(k, 1100);
    CHECK(cs.chord.algo == CF_ALG_TOP_LOCK, "held again: Lock on");
    web_step(2200);
}

static void controls_page(void)
{
    button(EMU_B_GLO);
    glo_to(GLO_MORE);
    web_step(300);
    shot("30-controls-top");
    turn(EMU_E_K1, -1);
    CHECK(cs.chord.algo == CF_ALG_TOP_LOCK && !cs.chord.keys && !ns_on(), "KNOB 1: NOTES off, nothing else");
    turn(EMU_E_K1, 1);
    CHECK(ns_on(), "and on");
    held(EMU_B_HOME, 900);
    CHECK(cu.scr == SCR_GLO && cs.chord.keys == 1, "HOME held: Keys, and still here");
    web_step(2600);
    shot("31-controls-side");
    held(EMU_B_HOME, 900);
    CHECK(cu.scr == SCR_GLO && !cs.chord.keys, "and back");
    button(EMU_B_GLO);
    {                                            /* a record with LAYOUT Side in it: Keys */
        cf_set_t was = cs;
        cs.chord.algo = CF_ALG_SIDE_LOCK;
        cs.chord.keys = 0;
        cfs_sanitize(&cs);
        CHECK(cs.chord.algo == CF_ALG_TOP_LOCK && cs.chord.keys == 1, "LAYOUT Side: Keys, and Lock for the chords");
        cs.chord.keys = 1u | 2u << 1 | 7u << 3;
        cfs_sanitize(&cs);
        CHECK(cs.chord.keys == (1u | 2u << 1 | CF_KEYS_BARE), "a chord for every key: gone");
        cs = was;
        cf_send_config();
    }
}

static void looks(void)
{
    char name[64];
    int i, n, seen = 0;
    button(EMU_B_GLO);
    CHECK(cu.page[SCR_GLO] == GLO_MIX, "Mix first");
    glo_to(GLO_LOOK);
    cx.garden = 0;
    for (i = 0; i < CF_NTHEMES - 1; i++) {
        seen |= 1 << CF_THEME_OF(cs.accent);
        turn(EMU_E_K1, 1);
    }
    CHECK(seen == (1 << (CF_NTHEMES - 1)) - 1 && CF_THEME_OF(cs.accent) == CF_TH_CONTRAST, "THEME: every one of them, Simple last");
    turn(EMU_E_K1, 1);
    CHECK(!CF_THEME_OF(cs.accent), "round");
    cx.garden = CG_SNOW;                         /* (found: cf_night.c) */
    for (i = seen = 0; i < CF_NBD; i++) {        /* the knob goes through every backdrop and comes round */
        seen |= 1 << cs.backdrop;
        turn(EMU_E_K3, 1);
    }
    for (i = n = 0; i < CF_NBD; i++)
        n |= 1 << CF_BD_ORDER[i];
    CHECK(seen == n && cs.backdrop == FL_BD_SCENE, "BACKDROP reaches all of them");
    for (i = seen = 0; i < CF_NTHEMES * CF_NCOLORS; i++) {   /* every colour in every theme */
        turn(EMU_E_K2, 1);
        if (i % CF_NCOLORS == CF_NCOLORS - 1) {
            CHECK(CF_COLOR_OF(cs.accent) == CF_COL_OWN && CF_THEME_OF(cs.accent) == i / CF_NCOLORS, "COLOR comes round, THEME stays");
            turn(EMU_E_K1, 1);
        }
    }
    CHECK(cs.accent == CF_COL_OWN, "THEME comes round");
    glo_to(GLO_MIX);
    button(EMU_B_GLO);
    cs.chord.algo = CF_ALG_TOP_LOCK;
    cs.accent = CF_COL_OWN;
    cf_palette_build();
    cf_send_config();
    for (i = 0; i < FL_NBD; i++) {
        if (!CF_BD_NAME[i])
            continue;
        cs.backdrop = (uint8_t)i;
        web_keys(1u << 11);
        web_step(2600);
        snprintf(name, sizeof name, "4%d-%s", i, CF_BD_NAME[i]);
        shot(name);
        web_keys(0);
        web_step(3000);
        button(EMU_B_GLO);                       /* (and small, as it is picked) */
        web_step(300);
        snprintf(name, sizeof name, "4%d-%s-pick", i, CF_BD_NAME[i]);
        shot(name);
        button(EMU_B_GLO);
    }
    for (n = 1; n < CF_NTHEMES; n++) {
        cs.accent = (uint8_t)(n << 4 | CF_COL_OWN);
        cs.backdrop = (uint8_t)(n % 2 ? FL_BD_SCENE : FL_BD_RIPPLES);
        cf_palette_build();
        web_keys(1u << 11);
        web_step(2600);
        snprintf(name, sizeof name, "5%d-%s", n, CF_THEME_NAME[n]);
        shot(name);
        web_keys(0);
        web_step(400);
        button(EMU_B_HOME);                      /* Keys: the piano in this theme, then with another colour */
        web_step(1600);
        web_keys(1u << 11);
        web_step(200);
        snprintf(name, sizeof name, "6%d-keys-%s", n, CF_THEME_NAME[n]);
        shot(name);
        web_keys(0);
        button(EMU_B_HOME);
        web_step(1600);
        cs.accent = (uint8_t)(n << 4 | (n * 3) % CF_COL_OWN);
        cf_palette_build();
        button(EMU_B_GLO);
        web_step(300);
        snprintf(name, sizeof name, "7%d-display-%s", n, CF_COLORS[(n * 3) % CF_COL_OWN].name);
        shot(name);
        button(EMU_B_GLO);
    }
    cs.accent = CF_TH_CONTRAST << 4 | CF_COL_OWN;
    cs.backdrop = FL_BD_SCENE;
    cf_palette_build();
    web_step(3000);                              /* (HOME's own card gone) */
    turn(EMU_E_K2, 2);
    web_step(200);
    CHECK(fb[(Y_VIEW + 44) * FB_W + 120] == C_ACC(2) && cu.pop == POP_NONE, "Simple: what turns is shown big");
    shot("57-Simple-knob");
    turn(EMU_E_K2, -2);
    web_step(1600);
    {                                            /* BLOOM, EMBER, ECHO and TIDE: their own colours in every theme, on every screen */
        uint16_t own[16], trk4[16], tile[CF_TH_CONTRAST * 3];
        int bad = 0, moved = 0, k;
        for (n = 0; n < CF_TH_CONTRAST; n++) {
            cs.accent = (uint8_t)(n << 4 | CF_COL_OWN);
            cf_palette_build();
            web_step(200);
            for (k = 0; k < 16; k++) {
                if (!n)
                    own[k] = fb_lut[C_OWN(0, k)];
                bad += own[k] != fb_lut[C_OWN(0, k)];
                trk4[k] = fb_lut[C_FOUR(0, k)];
            }
            button(EMU_B_GLO);
            glo_to(GLO_LOOK);
            web_step(200);
            for (k = 0; k < 16; k++)
                bad += own[k] != fb_lut[C_OWN(0, k)];
            for (k = 0; k < CF_TH_CONTRAST * 3; k++) {
                if (!n)
                    tile[k] = fb_lut[C_TILE(0, k)];
                moved += tile[k] != fb_lut[C_TILE(0, k)];
            }
            if (n == 4) {
                button(EMU_B_FX);
                web_step(300);
                CHECK(four.on && cu.scr == SCR_GLO, "the four over GLO > Look");
                shot("58-four-over-look");
                button(EMU_B_FX);
                web_step(100);
            }
            glo_to(GLO_MIX);
            button(EMU_B_GLO);
            web_step(200);
            for (k = 0; k < 16; k++)
                moved += trk4[k] != fb_lut[C_FOUR(0, k)];
            button(EMU_B_FX);
            web_step(300);
            snprintf(name, sizeof name, "58-four-%d", n);
            shot(name);
            button(EMU_B_FX);
            web_step(100);
        }
        CHECK(!bad, "the four keep their colours in every theme and on GLO > Look");
        CHECK(!moved, "the themes' tiles are right there, and the tracks' colours are back after it");
        CHECK(fb_lut[C_OWN(1, 1)] != fb_lut[C_FOUR(1, 1)], "EMBER is a fire, not the bass");
    }
    CHECK(CF_NTHEMES == 8 && fb_lut[C_WARN(1)] && fb_lut[C_SWATCH(9)] && fb_lut[C_FOUR(3, 3)], "the panel's table has every colour");
}

/* a report on 8.1 (its issue 19): the SEQUENCER stops answering while the drums' sound is changed again and again */
static void drums_kept_turning(void)
{
    uint32_t i, was;
    cs.chord.algo = CF_ALG_TOP_LOCK;
    cs.backdrop = FL_BD_SCENE;
    cf_send_config();
    seq_to(SCR_SQ);
    turn(EMU_E_ALGO, 3);
    button(EMU_B_PLAY);
    button(EMU_B_EDIT);
    web_step(200);
    shot("80-drums");
    for (i = 0; i < 600; i++) {
        web_enc(EMU_E_PRESETS, i % 50u < 40u ? 1 : -1);
        web_step(17);
    }
    was = fb_tiles_sent;
    turn(EMU_E_SELECT, 1);
    web_step(200);
    CHECK(fb_tiles_sent != was, "the picture still moves after 600 turns");
    button(EMU_B_PLAY);
    button(EMU_B_HOME);
    CHECK(cu.scr == SCR_HOME, "HOME still answers");
}

static int key_of(int note)                      /* the key that plays it (a root's, or any in Keys), -1 none */
{
    int k;
    for (k = 0; k < CF_NKEYS; k++)
        if (cf_key_root_note(&cfc_shadow, k) == note)
            return k;
    return -1;
}
static void chord_of(int a, int b, int c, int d) /* so many semitones over the lowest C, held */
{
    static const int LOW = 48;
    uint32_t m = 0;
    int i, n[4] = {a, b, c, d};
    for (i = 0; i < 4; i++)
        if (n[i] > -20 && key_of(LOW + n[i]) >= 0)
            m |= 1u << key_of(LOW + n[i]);
    web_keys(m);
    web_step(150);
    CHECK(cf_sn.out.n == (a > -20) + (b > -20) + (c > -20) + (d > -20), "every key is a note");
}
static void round_and_round(void)                /* pages and lists go round; what goes up and down has its ends */
{
    static const uint8_t PG[4][2] = {{EMU_B_LFO, SCR_BASS}, {EMU_B_FX, SCR_FX}, {EMU_B_GLO, SCR_GLO}, {EMU_B_ARP, SCR_ARP}};
    cf_set_t was = cs;
    char name[48];
    int i, k, n, at, now;
    CHECK(ui_pages(&at) == 1, "HOME: one page of knobs");
    for (i = 0; i < 4; i++) {
        if (PG[i][1] == SCR_FX)
            fx_page();
        else
            button(PG[i][0]);
        n = ui_pages(&at);
        CHECK(cu.scr == PG[i][1] && n > 1 && n <= 10, "a screen with pages");
        while (at)
            turn(EMU_E_SELECT, 1), ui_pages(&at);
        turn(EMU_E_SELECT, -1);
        ui_pages(&now);
        CHECK(now == n - 1, "back from the first: the last");
        turn(EMU_E_SELECT, 1);
        for (k = 0; k < n; k++) {
            ui_pages(&now);
            CHECK(now == k, "one after the other");
            turn(EMU_E_SELECT, 1);
        }
        ui_pages(&now);
        CHECK(!now, "and round");
        web_step(1200);
        snprintf(name, sizeof name, "13-pages-%d", cu.scr);
        shot(name);
        button(EMU_B_HOME);
    }
    web_step(900);
    cs.chord.quantize = CF_Q_BASIC;
    cf_send_config();
    turn(EMU_E_K3, -1);
    CHECK(cs.chord.scale == CF_NSCALES - 1, "SCALE: before the first the last");
    turn(EMU_E_K3, 1);
    for (i = 0; i < CF_NSCALES; i++)
        turn(EMU_E_K3, 1);
    CHECK(cs.chord.scale == was.chord.scale, "SCALE: round");
    turn(EMU_E_K1, 9);
    CHECK(cs.chord.quantize == CF_Q_FULL, "QUANTIZE: an end");
    button(EMU_B_SEL);
    {
        cf_form_t f = *sel_form();
        for (i = 0; i < CF_NTYPES; i++)
            turn(EMU_E_K1, 1);
        CHECK(sel_form()->type == f.type, "TYPE: round");
        for (i = 0; i < CF_NADDS; i++)
            turn(EMU_E_K2, -1);
        CHECK(sel_form()->add == f.add, "ADD: round");
        turn(EMU_E_K3, 9);
        CHECK(sel_form()->inv == 3, "INV: an end");
        turn(EMU_E_K3, -9);
        CHECK(sel_form()->inv == CF_INV_AUTO, "INV: the other");
        *sel_form() = f;
    }
    button(EMU_B_HOME);
    web_step(900);
    cs = was;
    cf_send_config();
    cu_spell_update();
    web_step(100);
}
static void chord_names(void)                    /* several keys held are named as the chord they make */
{
    cf_set_t was = cs;
    cs.chord.quantize = CF_Q_BASIC;
    cs.chord.tonic = 0;
    cs.chord.scale = CF_SC_MAJOR;
    cf_send_config();
    cu_spell_update();
    web_step(60);
    chord_of(0, 4, 7, -99);
    CHECK(cf_sn.out.single && cf_sn.out.n == 3 && !strcmp(cu_name, "Cmaj") && !strcmp(cu_name_sub, "I") && !cu_name_single, "C E G on the root keys: Cmaj, I");
    shot("14-name-c");
    chord_of(2, 5, 9, -99);
    CHECK(!strcmp(cu_name, "Dm") && !strcmp(cu_name_sub, "ii"), "D F A: Dm, ii");
    chord_of(-5, -1, 2, 5);
    CHECK(!strcmp(cu_name, "G7") && !strcmp(cu_name_sub, "V"), "G B D F: G7, V");
    shot("14-name-g7");
    chord_of(-3, 0, 4, 7);
    CHECK(!strcmp(cu_name, "Am7"), "A C E G: Am7");
    chord_of(4, 7, 12, -99);
    CHECK(!strcmp(cu_name, "C/E"), "E G C: C over E");
    chord_of(0, 7, -99, -99);
    CHECK(!strcmp(cu_name, "C5"), "C G: a fifth");
    chord_of(0, 4, -99, -99);
    CHECK(cu_name_single && !strcmp(cu_name, "C E"), "C E: two notes, by their names");
    chord_of(0, -99, -99, -99);
    CHECK(cu_name_single && !strcmp(cu_name, "C"), "C alone: C");
    web_keys(0);
    web_step(100);
    {                                            /* (8.1 cut the elevenths and thirteenths off) */
        uint8_t n[6] = {48, 52, 55, 58, 62, 65};
        name_set(0, 1u | 1u << 4 | 1u << 7 | 1u << 10 | 1u << 14 | 1u << 17, -1, 0, 6, n);
        CHECK(!strcmp(cu_name, "C11"), "an eleventh says so");
        name_set(0, 1u | 1u << 4 | 1u << 7, -1, 0, 3, n);
        CHECK(!strcmp(cu_name, "C"), "a chord button's major stays C");
        cs.chord.quantize = CF_Q_OFF;
        n[0] = 51, n[1] = 55, n[2] = 58;
        name_set(3, 1, -1, 1, 3, n);
        CHECK(!strcmp(cu_name, "Ebmaj"), "a flat one from single notes: Ebmaj");
        cs.chord.quantize = CF_Q_BASIC;
    }
    cu_name[0] = 0;
    cs = was;
    cf_send_config();
    cu_spell_update();
    web_step(100);
}
static void arp_phrases(void)                    /* ARP > MODE: the nine, then the garden's eight phrases; Changes */
{
    int i, n, at, steps, on = cu.arp_on, latch = cs.arp.latch, seen = 0;
    double top;
    char name[48];
    cs.arp.latch = 0;
    button(EMU_B_ARP);
    CHECK(cu.scr == SCR_ARP && !cu.page[SCR_ARP], "ARP");
    turn(EMU_E_K1, 1);
    while (cs.arp.mode != CF_ARP_UP)
        turn(EMU_E_K2, 1);
    turn(EMU_E_K2, -1);
    CHECK(cs.arp.mode == CF_ARP_GARDEN && cx.arp_style == garden_lines[GARDEN_N - 1].id, "before Up: the last phrase");
    for (i = 0; i < GARDEN_N; i++)               /* (the table that finds them) */
        CHECK(garden_line(garden_lines[i].id) == &garden_lines[i], garden_lines[i].name);
    CHECK(GARDEN_N == 8, "eight");
    turn(EMU_E_K2, 1);
    web_keys(1u << 7);
    web_step(300);
    for (i = 0; i < CF_ARP_GARDEN + GARDEN_N; i++) {
        steps = cf_sn.arp_steps;
        level(1100, &top);
        CHECK((cf_sn.arp_steps != steps || CF_ARP_STRUMMING(cs.arp.mode)) && top > 0.002 && top < 1.0, "every way plays");   /* (a strum: once, then held) */
        n = ui_pages(&at);
        CHECK(n == (cs.arp.mode == CF_ARP_GARDEN && GARDEN_VARIES(cx.arp_style) ? 3 : 2), "Changes only where there are any");
        if (cs.arp.mode == CF_ARP_GARDEN) {
            seen |= 1 << (garden_line(cx.arp_style) - garden_lines);
            snprintf(name, sizeof name, "15-phrase-%02d-%s", cx.arp_style, ui_arp_name(1));
            shot(name);
        }
        if (n == 3 && cx.arp_style == 4) {
            int c = cx.arp_change, s = cx.arp_seed;
            turn(EMU_E_SELECT, -1);
            CHECK(cu.page[SCR_ARP] == 2, "its last page: Changes");
            turn(EMU_E_K1, 1);
            turn(EMU_E_K2, -1);
            CHECK(cx.arp_change == c + 5 && cx.arp_seed == (s > 1 ? s - 1 : 99), "how often, which");
            web_step(1000);
            shot("15-phrase-changes");
            cx.arp_change = (uint8_t)c;
            cx.arp_seed = (uint8_t)s;
            cs.arp.mode = CF_ARP_UP;
            web_step(60);
            CHECK(!cu.page[SCR_ARP], "another way to play, one without them: the first page");
            cs.arp.mode = CF_ARP_GARDEN;
        }
        turn(EMU_E_K2, 1);
    }
    CHECK(cs.arp.mode == CF_ARP_UP && seen == (1 << GARDEN_N) - 1, "all of them, and round to Up");
    web_keys(0);
    web_step(400);
    CHECK(!gated() && !cf_sn.out.sounding, "let go: nothing hangs");
    turn(EMU_E_K2, -3);
    web_step(900);
    shot("15-phrase-asleep");
    turn(EMU_E_K2, 3);
    cu.arp_on = (uint8_t)on;
    cs.arp.latch = (uint8_t)latch;
    cf_send_config();
    button(EMU_B_HOME);
    web_step(3000);
}
static void kept(void)                           /* this edition's own settings, in the record 8.1 reads too */
{
    cf_set_t was = cs, rec;
    cf_own_t own = cx, a;
    uint32_t i, h;
    CHECK(!cs.lights, "no key lights by itself until it is asked for");
    cs.lights = 1;
    cs.arp.mode = CF_ARP_GARDEN;
    cx.arp_style = 13;
    cx.arp_change = 60;
    cx.arp_seed = 42;
    cx.glide = 90;
    cx.preset = 7;
    cx.how = 5;
    cfx_amt[CFX_H_TIDE] = -7;
    cfx_amt[CFX_H_ECHO] = 12;
    h = cfs_snapshot();
    a = cx;
    rec = cf_rec.s;
    CHECK(rec.arp.mode < CF_ARP_GARDEN, "8.1 finds a mode it knows");
    cs = rec;
    memset(&cx, 0, sizeof cx);
    CHECK(cfs_own_get(&cs, &cx), "there are some");
    cfs_sanitize(&cs);
    CHECK(!memcmp(&a, &cx, sizeof a) && cs.arp.mode == CF_ARP_GARDEN && cs.lights == 1, "read back as it was");
    CHECK(cx.amt[CFX_H_TIDE] == -7 && cx.amt[CFX_H_ECHO] == 12 && cx.glide == 90 && cx.preset == 7, "ALGORITHM's, GLIDE, the preset");
    CHECK(cfs_snapshot() == h, "and nothing to write again");
    for (i = 0; i < GARDEN_IDS; i++) {           /* a phrase of custom11's: itself, or the nearest that is left */
        cs = was;
        cs.arp.mode = CF_ARP_GARDEN;
        cx = a;
        cx.arp_style = (uint8_t)i;
        cfs_own_put(&cs, &cx);
        memset(&cx, 0, sizeof cx);
        CHECK(cfs_own_get(&cs, &cx) && cs.arp.mode == CF_ARP_GARDEN && cx.arp_seed == 42, "an old phrase is read");
        CHECK(cx.arp_style == garden_line(i)->id && garden_line(cx.arp_style)->id == cx.arp_style, "as one of the eight");
    }
    CHECK(garden_line(2)->id == 0 && garden_line(9)->id == GARDEN_SWAY && garden_line(15)->id == 13, "Seven: Tres, Waltz: Sway, Twin: Push");
    cs = rec;                                    /* custom6's: eight bytes of them, and something in the Side forms' spare ones */
    ((uint8_t *)&cs.chord.top[2])[1] = 0x81;
    cfs_own_get(&cs, &cx);
    CHECK(cx.arp_seed == 42 && cs.arp.mode == CF_ARP_GARDEN && !cx.glide && !cx.preset && !cx.amt[CFX_H_ECHO], "custom6's record");
    cs = rec;                                    /* an older build's record: nothing in the spare bytes */
    for (i = 0; i < 11u; i++)
        ((uint8_t *)&cs.chord.top[i])[1] = 0;
    CHECK(!cfs_own_get(&cs, &cx), "an older record has none");
    cfs_sanitize(&cs);
    CHECK(cx.arp_seed == 1 && cs.arp.mode == CF_ARP_UP, ".. the defaults");
    memset(cfx_amt, 0, sizeof cfx_amt);
    cs = was;
    cx = own;
    cf_send_config();
    web_step(100);
}

static void home_breathes(void)                  /* nothing plays: the flower on HOME breathes, faintly */
{
    int i, k, x, y, n[2] = {0, 0};
    static uint8_t was[FLW * FLH];
    double part;
    press(11, 400);
    web_step(4000);
    for (k = 0; k < 2; k++) {
        for (i = 0; i < 900 && (k ? brt.lung > 3 : brt.lung < 252); i++)
            web_step(20);
        web_step(100);
        CHECK(k ? flo.air < 4 : flo.air > 80, "with its lungs");
        shot(k ? "16-home-empty" : "16-home-full");
        for (y = 0; y < FLH; y++)
            for (x = 0; x < FLW; x++) {
                n[0] += k && fl_px[y * FLW + x] != was[y * FLW + x];
                n[1] += fl_px[y * FLW + x] != FL_BG;
            }
        memcpy(was, fl_px, sizeof was);
    }
    part = (double)n[0] / (FLW * FLH);
    printf("HOME BREATHES: %.1f %% of the picture is another\n", part * 100.0);
    CHECK(part > 0.005 && part < 0.12, "seen, and calm");
    web_step(1000);
}

/* ---- LOOP. At 120 a bar in 4/4 is two seconds */
static int loop_bpm;
static void loops_in(void)                       /* no loop kept, LOOP up */
{
    int i;
    loop_bpm = cs.bpm;
    cs.bpm = 120;
    cf_send_config();
    cf_post(CFE_SEQ, 0, 0, 0);
    web_step(100);
    for (i = 0; i < (int)SQ_NPAT; i++)
        memset(&sq_st.pat[i], 0, sizeof sq_st.pat[i]);
    memset(&sq_st.song, 0, sizeof sq_st.song);
    memset(cfps.r, 0, sizeof cfps.r);
    sqk.last = 0xFF;
    squ.pat = squ.trk = squ.bar = 0;
    lpu.click = lpu.kind = 0;
    sq_touch();
    web_step(900);
    button(EMU_B_SEQ);
    CHECK(cu.scr == SCR_SEQ && squ.pat == LOOP_A, "SEQ: the loops, on A");
    web_step(1300);
}
static void in_quiet(void)                       /* the loop is still, its page up: what the tests of its tools begin with */
{
    if (cf_sn.sq_on)
        button(EMU_B_PLAY);
    web_step(900);
    CHECK(cu.scr == SCR_SEQ && !squ.pat && !cf_sn.sq_on, "the loop, quiet");
}
static void loops_out(void)
{
    cf_post(CFE_SEQ, 0, 0, 0);
    web_step(100);
    memset(sq_st.pat, 0, sizeof sq_st.pat);
    memset(cfps.r, 0, sizeof cfps.r);
    sqk.last = 0xFF;
    squ.pat = squ.trk = 0;
    lpu.click = 0;
    sq_touch();
    cs.bpm = (uint16_t)loop_bpm;
    cf_send_config();
    if (cu.scr != SCR_HOME)
        button(EMU_B_HOME);
    web_step(3000);
}
static void roll(void)                           /* REC, its count-in over */
{
    int i;
    button(EMU_B_REC);
    for (i = 0; i < 260 && !sqk.rolled; i++)
        web_step(10);
    CHECK(sqk.on && sqk.rolled, "the take rolls");
}
static void at_bar(void)                         /* the next bar line, just past it */
{
    uint32_t n = cf_sn.sq_n, i;
    for (i = 0; i < 300 && cf_sn.sq_n == n; i++)
        web_step(10);
}
static int root_key(int from)                    /* a key that plays a root, the from-th */
{
    int k, idx;
    for (k = 0; k < CF_NKEYS; k++)
        if (cf_key_role_cfg(&cs.chord, k, &idx) == CF_ROLE_ROOT && !from--)
            return k;
    return 0;
}
static void two_bars(void)                       /* a loop of two bars, a chord in each */
{
    roll();
    press(root_key(2), 1500);
    web_step(440);
    press(root_key(5), 1500);
    web_step(200);
    button(EMU_B_REC);
    web_step(200);
}
static void power(void);
static void loop_sounds(void)                    /* a loop keeps the sounds it was recorded in; HOME has its own */
{
    char x[13], y[13], z[13];
    uint32_t gen;
    int16_t cut;
    loops_in();
    button(EMU_B_HOME);
    turn(EMU_E_PRESETS, 3);
    trk[0].p[P_ATK] = cut = (int16_t)(trk[0].p[P_ATK] > 60 ? 41 : 83);
    cfk_on[0] = 1;                               /* (tweaked, as a knob would) */
    cfk_gen[0] = cf_snd_gen[0];
    web_step(2500);
    str_cpy(x, cf_snd[0].name, sizeof x);
    gen = cf_snd_gen[0];
    two_bars();
    CHECK(sq_has(LOOP_A) && !sq_has(1) && cfps.r[LOOP_A][0].own == 1u && !strcmp(sq_snd_name(LOOP_A, 0), x), "recorded: the loop has the sound");
    printf("RECORDED: loads %u, attack %d of %d, tweak of %d\n", (unsigned)(cf_snd_gen[0] - gen), trk[0].p[P_ATK], cut, cfk_own[0]);
    CHECK(cf_snd_gen[0] == gen && trk[0].p[P_ATK] == cut && trk[1].p[P_ATK] == cut && trk[2].p[P_ATK] == cut,
          "and nothing was loaded for it, the tweak stays, on the other layers too");
    web_step(3000);
    button(EMU_B_PLAY);
    button(EMU_B_HOME);
    web_step(900);
    CHECK(!strcmp(cf_snd[0].name, x) && trk[0].p[P_ATK] == cut, "HOME as it was");
    turn(EMU_E_PRESETS, 4);
    web_step(1500);
    str_cpy(y, cf_snd[0].name, sizeof y);
    CHECK(strcmp(x, y) && !strcmp(sq_snd_name(LOOP_A, 0), x), "another sound on HOME, the loop keeps its own");
    web_buttons(1u << EMU_B_PLAY);
    web_step(20);
    CHECK(!strcmp(cf_snd[0].name, x) && trk[0].p[P_ATK] == cut, "PLAY: in its own sound at once, tweak and all");
    web_buttons(0);
    web_step(900);
    turn(EMU_E_PRESETS, 1);
    shot("61-loop-sound");
    str_cpy(z, sq_snd_name(LOOP_A, 1), sizeof z);
    CHECK(!strcmp(cf_snd[0].name, x) && strcmp(z, x) && strcmp(z, y) && !strcmp(cf_snd[1].name, z), "PRESETS while it plays: the next layer's, under the keys");
    web_step(1500);
    button(EMU_B_REC);                           /* (over it: a Layer, in the sound under the hands) */
    CHECK(cu.scr == SCR_SEQ && squ.trk == SQ_BASS && !strcmp(sq_snd_name(LOOP_A, 1), z), "REC: the next layer, in that sound");
    button(EMU_B_REC);
    button(EMU_B_PLAY);
    button(EMU_B_HOME);
    web_step(900);
    CHECK(!strcmp(cf_snd[0].name, y), "stopped: HOME's again");
    web_step(9000);
    power();
    CHECK(!strcmp(sq_snd_name(LOOP_A, 0), x) && !strcmp(cf_snd[0].name, y), "both kept over a power-off");
    /* HOME's sound tweaked on after LOOP had it lent: a new loop has it as it is now */
    loops_out();
    loops_in();
    web_step(900);
    button(EMU_B_HOME);
    web_step(900);
    for (gen = 0; gen < 2u; gen++) {
        trk[0].p[P_ATK] = cut = (int16_t)(gen ? 33 : 97);
        cfk_on[0] = 1;
        cfk_gen[0] = cf_snd_gen[0];
        web_step(200);
        button(EMU_B_SEQ);
        web_step(1500);
        printf("LENT %u: want %d, have %d %d %d, of %d, lent %d %d %d, screen %d, stores %d %d %d %d, %s\n", (unsigned)gen, cut, trk[0].p[P_ATK], trk[1].p[P_ATK], trk[2].p[P_ATK], cfk_own[0], cfps.r[LOOP_A][0].own, cfps.r[LOOP_A][1].own, cfps.r[LOOP_A][2].own, cu.scr, cfk_st[0].edited, cfk_find(11, 0), cfk_find(11, 1), cfk_find(11, 2), cf_snd[0].name);
        CHECK(cfk_own[0] == LOOP_A + 1u && trk[0].p[P_ATK] == cut && trk[1].p[P_ATK] == cut && trk[2].p[P_ATK] == cut, "every empty layer as HOME sounds now");
        button(EMU_B_HOME);
        web_step(900);
        printf("LENT %u: want %d, have %d %d %d, of %d, lent %d %d %d, screen %d, stores %d %d %d %d, %s\n", (unsigned)gen, cut, trk[0].p[P_ATK], trk[1].p[P_ATK], trk[2].p[P_ATK], cfk_own[0], cfps.r[LOOP_A][0].own, cfps.r[LOOP_A][1].own, cfps.r[LOOP_A][2].own, cu.scr, cfk_st[0].edited, cfk_find(11, 0), cfk_find(11, 1), cfk_find(11, 2), cf_snd[0].name);
        CHECK(!cfk_own[0] && trk[0].p[P_ATK] == cut, "HOME the same");
    }
    loops_out();
}
static void loop_first(void)                     /* the first take makes the loop, the next are layers over it */
{
    const sq_pat_t *p = &sq_st.pat[LOOP_A];
    double top;
    int i;
    loops_in();
    shot("60-loop-empty");
    button(EMU_B_REC);
    web_step(700);
    CHECK(sqk.on == 1u && !sqk.rolled && cf_sn.sq_cin, "REC: a bar counted in");
    shot("61-loop-count-in");
    for (i = 0; i < 260 && !sqk.rolled; i++)
        web_step(10);
    web_keys(1u << root_key(2));
    web_step(1500);
    shot("62-loop-first");
    web_keys(0);
    web_step(500);
    web_keys(1u << root_key(5));
    web_step(1500);
    shot("63-loop-first-2");
    web_keys(0);
    web_step(200);
    button(EMU_B_REC);
    web_step(200);
    CHECK(!sqk.on && cf_sn.sq_on && lp_plays(LOOP_A), "REC again: it plays on by itself");
    CHECK(sq_len(p) == 2 && sq_count(p, SQ_CHORDS) == 2, "two bars, both chords");
    shot("64-loop-hint");
    web_step(2600);
    shot("64-loop-plays");
    level(4000, &top);
    CHECK(top > 0.002 && top < 1.0, "and is heard");
    turn(EMU_E_ALGO, 1);
    CHECK(squ.trk == SQ_BASS, "ALGORITHM: the second layer");
    web_step(500);
    shot("65-loop-bass-empty");
    button(EMU_B_REC);
    CHECK(sqk.on == 2u && lp_plays(LOOP_A), "REC: over it, it plays on");
    at_bar();
    press(root_key(2), 700);
    web_step(300);
    press(root_key(3), 400);
    shot("66-loop-bass-take");
    at_bar();
    press(root_key(5), 700);
    button(EMU_B_REC);
    web_step(100);
    CHECK(!sqk.on && sq_len(p) == 2 && sq_count(p, SQ_BASS) == 3 && sq_count(p, SQ_CHORDS) == 2, "a bass over the same two bars");
    turn(EMU_E_ALGO, 1);
    button(EMU_B_REC);
    at_bar();
    for (i = 0; i < 4; i++) {
        press(root_key(4 + i), 180);
        web_step(200);
    }
    button(EMU_B_REC);
    web_step(100);
    CHECK(sq_count(p, SQ_LAYER) >= 3, "a melody on the Layer");
    turn(EMU_E_ALGO, 1);
    CHECK(squ.trk == SQ_DRUMS && sq_pads(), "the Drums: the upper keys are pads");
    shot("67-loop-pads");
    button(EMU_B_REC);
    at_bar();
    for (i = 0; i < 8; i++) {
        press(pad_key(i % 2), 100);
        web_step(80);
    }
    shot("68-loop-drums-take");
    button(EMU_B_REC);
    web_step(100);
    CHECK(sq_drums(p) && sq_len(p) == 2, "drums over it");
    web_step(1700);
    shot("69-loop-all");
    turn(EMU_E_ALGO, 1);
    CHECK(lpu.click, "after them the Click");
    web_step(300);
    shot("70-loop-click");
    turn(EMU_E_ALGO, 1);
    CHECK(!lpu.click && squ.trk == SQ_CHORDS, "and round");
    {                                            /* on every backdrop */
        int bd = cs.backdrop;
        for (i = 0; i < 7; i++) {
            char name[48];
            cs.backdrop = (uint8_t)i;
            web_step(1500);
            snprintf(name, sizeof name, "85-loop-backdrop-%d", i);
            shot(name);
        }
        cs.backdrop = (uint8_t)bd;
    }
    /* HOME: what plays is on the plaque; REC there adds to it */
    button(EMU_B_HOME);
    web_step(900);
    shot("71-home-loop-plays");
    CHECK(cf_sn.sq_on, "HOME: it plays on");
    button(EMU_B_PLAY);
    web_step(200);
    CHECK(!cf_sn.running, "PLAY: it stops");
    web_step(900);
    shot("71-home-loop-asleep");
    button(EMU_B_PLAY);
    web_step(300);
    CHECK(lp_plays(LOOP_A), "PLAY: the last loop");
    button(EMU_B_PLAY);
    loops_out();
}
static void loop_tools(void)                     /* silent, cleared, undone, copied, tidied, varied, opened */
{
    sq_pat_t *p = &sq_st.pat[LOOP_A], was;
    int i;
    loops_in();
    two_bars();
    web_step(2500);
    /* SEL */
    button(EMU_B_SEL);
    CHECK(p->mute & 1u << SQ_CHORDS, "SEL: the layer is silent");
    web_step(700);
    shot("72-loop-muted");
    button(EMU_B_SEL);
    CHECK(!p->mute, "again: heard");
    web_buttons(1u << EMU_B_SEL);
    web_step(1600);
    shot("73-loop-clearing");
    CHECK(sq_count(p, SQ_CHORDS) == 2, "held: not yet");
    web_step(2200);
    web_buttons(0);
    web_step(200);
    CHECK(!sq_count(p, SQ_CHORDS) && !p->mute, "three seconds: cleared");
    web_step(900);
    web_buttons(1u << EMU_B_REC);
    web_step(1200);
    web_buttons(0);
    web_step(200);
    CHECK(sq_count(p, SQ_CHORDS) == 2, "REC held: back");
    if (!cf_sn.sq_on)
        button(EMU_B_PLAY);
    web_step(900);
    /* a take dropped */
    turn(EMU_E_ALGO, 1);
    was = *p;
    button(EMU_B_REC);
    at_bar();
    press(root_key(1), 500);
    CHECK(sq_count(p, SQ_BASS) == 1, "a bass note");
    web_buttons(1u << EMU_B_REC);
    web_step(1200);
    web_buttons(0);
    web_step(200);
    CHECK(!sqk.on && !memcmp(p, &was, sizeof was) && lp_plays(LOOP_A), "REC held in a take: it goes, the loop plays on");
    /* and one kept, then undone */
    button(EMU_B_REC);
    at_bar();
    press(root_key(1), 500);
    button(EMU_B_REC);
    web_step(1000);
    CHECK(sq_count(p, SQ_BASS) == 1, "a bass note kept");
    web_buttons(1u << EMU_B_REC);
    web_step(1200);
    web_buttons(0);
    web_step(200);
    CHECK(!sq_count(p, SQ_BASS) && sq_count(p, SQ_CHORDS) == 2, "undone: the chords alone");
    /* tidied */
    turn(EMU_E_ALGO, -1);
    CHECK(squ.pat == LOOP_A && squ.trk == SQ_CHORDS && !lpu.click, "ALGO: the layer before");
    for (i = 0; i < (int)p->nev; i++)
        p->ev[i].pos = (uint8_t)(p->ev[i].pos + 6);
    p->ev[0].len = 30;
    sq_touch();
    web_step(900);
    was = *p;
    held(EMU_B_ENV, 700);
    CHECK(cu.scr == SCR_SEQ && sq_count(p, SQ_CHORDS) == 2 && p->ev[0].pos % 12 == 0 && p->ev[1].pos % 12 == 0, "ENV held: on the eighths");
    shot("76-loop-tidy");
    held(EMU_B_ENV, 700);
    CHECK(p->ev[0].pos % 24 == 0, "again: on the beats");
    held(EMU_B_ENV, 700);
    CHECK(sq_count(p, SQ_CHORDS) == 2 && p->ev[0].pos == was.ev[0].pos && p->ev[1].pos == was.ev[1].pos, "a third time: as played");
    web_step(900);
    turn(EMU_E_ALGO, 3);
    CHECK(squ.trk == SQ_DRUMS, "the Drums");
    hold_human(-1);
    CHECK(cx.flags & CX_TIDY, "HUMAN to its left end: every take");
    hold_human(1);
    CHECK(!(cx.flags & CX_TIDY), "Off: no longer");
    turn(EMU_E_ALGO, -3);
    CHECK(squ.trk == SQ_CHORDS, "and back");
    /* its sound opened, and back */
    button(EMU_B_ENV);
    CHECK(cu.scr == SCR_ENV && lpu.ed && cu.edit_part == CF_PART_CHORD && sq_cur_pat() == LOOP_A, "ENV: the layer's sound");
    web_step(400);
    shot("78-loop-opened");
    button(EMU_B_ENV);
    CHECK(cu.scr == SCR_SEQ && !lpu.ed && squ.pat == LOOP_A, "ENV: back on the loop");
    /* its notes, and their sound from there */
    button(EMU_B_EDIT);
    web_step(100);
    CHECK(cu.scr == SCR_SQED && squ.trk == SQ_CHORDS && squ.pat == LOOP_A, "EDIT: the layer's notes");
    button(EMU_B_ENV);
    CHECK(cu.scr == SCR_ENV && lpu.ed, "ENV in them: the same sound");
    button(EMU_B_ENV);
    CHECK(cu.scr == SCR_SQED && squ.pat == LOOP_A, "back in the notes");
    button(EMU_B_EDIT);
    web_step(100);
    CHECK(cu.scr == SCR_SEQ && !memcmp(&was, p, sizeof was), "EDIT: back on the loop, nothing moved");
    button(EMU_B_GLO);
    web_step(300);
    shot("79-loop-help");
    button(EMU_B_GLO);
    CHECK(!sq_has(1), "nothing of it in another letter");
    in_quiet();
    button(EMU_B_PLAY);
    /* copied */
    web_buttons(1u << EMU_B_OCTUP);
    web_step(100);
    web_enc(EMU_E_SELECT, 1);
    web_step(100);
    web_enc(EMU_E_SELECT, 1);
    web_step(300);
    shot("74-loop-copying");
    web_buttons(0);
    web_step(200);
    CHECK(squ.pat == 2 && sq_count(&sq_st.pat[2], SQ_CHORDS) == 2 && !sq_has(1), "OCT+ and SELECT: a copy in C");
    CHECK(!cs.chord.octave, "no octave turned by it");
    web_step(900);
    /* the letters: one that has something is queued */
    turn(EMU_E_SELECT, -2);
    CHECK(squ.pat == 0, "back on A");
    /* LFO is its page here too, and makes nothing */
    web_step(900);
    was = sq_st.pat[0];
    held(EMU_B_LFO, 900);
    web_step(200);
    CHECK(cu.scr == SCR_BASS && !sq_has(1) && !memcmp(&was, &sq_st.pat[0], sizeof was), "LFO: its page, the loop as it was");
    button(EMU_B_SEQ);
    CHECK(cu.scr == SCR_SEQ && squ.pat == 0, "SEQ: back on it");
    web_step(900);
    web_buttons(1u << EMU_B_REC);
    web_step(1200);
    web_buttons(0);
    web_step(200);
    /* opened, and back */
    turn(EMU_E_SELECT, squ.pat ? -(int)squ.pat : 0);
    open_track();
    CHECK(cu.scr == SCR_SQED && squ.trk == SQ_CHORDS && squ.pat == 0, "SEQ held, EDIT: the track opens");
    button(EMU_B_SAVE);
    CHECK(cu.scr == SCR_SEQ && !squ.pat, "SAVE: back on the loop");
    web_step(400);
    if (cf_sn.sq_on)
        button(EMU_B_PLAY);
    web_step(200);
    turn(EMU_E_SELECT, 1);
    button(EMU_B_SEQ);
    CHECK(cu.scr == SCR_HOME, "SEQ: HOME");
    button(EMU_B_SEQ);
    CHECK(cu.scr == SCR_SEQ && squ.pat == 1, "and where it was");
    turn(EMU_E_SELECT, -9);
    CHECK(cu.scr == SCR_SEQ && !squ.pat, "SELECT back: A");
    turn(EMU_E_SELECT, -1);
    CHECK(cu.scr == SCR_SEQ && !squ.pat, "the end of the row");
    turn(EMU_E_SELECT, 40);
    CHECK(cu.scr == SCR_SQ && squ.pat == SQ_SONGPG, "its other end: the song");
    turn(EMU_E_SELECT, -1);
    CHECK(cu.scr == SCR_SEQ && squ.pat == SQ_NSEQ - 1u, "J before it");
    loops_out();
}
static int layer_low(uint32_t t)                 /* a layer's lowest note */
{
    const sq_pat_t *p = &sq_st.pat[LOOP_A];
    int i, n = 999;
    for (i = 0; i < (int)p->nev; i++)
        if (p->ev[i].trk == t && p->ev[i].note[0] < n)
            n = p->ev[i].note[0];
    return n;
}
static uint32_t layer_sum(const sq_pat_t *p, uint32_t t)   /* what a layer plays, whatever order its notes are kept in */
{
    uint32_t i, s = p->tb[t];
    for (i = 0; i < p->nev; i++)
        if (p->ev[i].trk == t)
            s += cfs_fnv(&p->ev[i], sizeof p->ev[i]);
    return s;
}
static void loop_layers(void)                    /* three layers, any of them with any sound, chords or a bass */
{
    sq_pat_t *p = &sq_st.pat[LOOP_A];
    static sq_pat_t kept, seq;
    char s[3][13];
    int i, k, n, low, up = 0;
    double top, a, b;
    loops_in();
    seq = sq_st.pat[1];
    two_bars();
    CHECK(sq_count(p, SQ_CHORDS) == 2 && lp_plays(LOOP_A), "the first layer: two bars");
    str_cpy(s[0], sq_snd_name(LOOP_A, 0), sizeof s[0]);
    /* the second: an own sound, whole chords */
    turn(EMU_E_ALGO, 1);
    web_step(400);
    CHECK(squ.trk == SQ_BASS && sq_live_part() == 1u, "the second layer is under the keys");
    turn(EMU_E_PRESETS, 5);
    web_step(400);
    str_cpy(s[1], sq_snd_name(LOOP_A, 1), sizeof s[1]);
    CHECK(strcmp(s[0], s[1]) && !strcmp(cf_snd[1].name, s[1]) && !strcmp(cf_snd[0].name, s[0]), "a sound of its own, out of the same list");
    button(EMU_B_REC);
    at_bar();
    for (k = 0; k < CF_NKEYS; k++)               /* (a chord: with a button) */
        if (cf_key_role_cfg(&cs.chord, k, &i) == CF_ROLE_BUTTON && !cf_is_off(&cs.chord, i))
            break;
    web_keys(1u << k);
    web_step(60);
    web_keys(1u << k | 1u << root_key(4));
    web_step(700);
    web_keys(0);
    web_step(100);
    if (cf_sn.out.buttons)
        press(k, 60);
    button(EMU_B_REC);
    web_step(200);
    for (i = n = 0; i < (int)p->nev; i++)
        if (p->ev[i].trk == SQ_BASS) {
            printf("  %d notes, bar %d at %d, %d long\n", p->ev[i].n, p->ev[i].bar, p->ev[i].pos, p->ev[i].len);
            n = p->ev[i].n > n ? p->ev[i].n : n;
        }
    printf("LAYER 2: %s, %d notes at once\n", s[1], n);
    up = sq_count(p, SQ_BASS);
    CHECK(up >= 1 && n >= 3, "all the notes of the chord");
    /* the third: a few octaves down, single notes */
    turn(EMU_E_ALGO, 1);
    CHECK(squ.trk == SQ_LAYER, "the third");
    turn(EMU_E_K3, -1);
    turn(EMU_E_K3, -1);
    CHECK(cs.chord.octave == -2, "OCTAVE with nothing in it: the keys");
    turn(EMU_E_PRESETS, -4);
    web_step(400);
    str_cpy(s[2], sq_snd_name(LOOP_A, 2), sizeof s[2]);
    button(EMU_B_REC);
    at_bar();
    press(root_key(2), 300);
    web_step(200);
    press(root_key(5), 300);
    button(EMU_B_REC);
    web_step(200);
    low = layer_low(SQ_LAYER);
    printf("LAYER 3: %s, from note %d, the first from %d\n", s[2], low, layer_low(SQ_CHORDS));
    CHECK(sq_count(p, SQ_LAYER) == 2 && low <= layer_low(SQ_CHORDS) - 12, "a bass, by the octave alone");
    for (i = 0; i < 2; i++)                      /* (the keys back up) */
        button(EMU_B_OCTUP);
    CHECK(!cs.chord.octave, "the keys where they were");
    web_step(600);
    shot("76-loop-three-layers");
    /* OCTAVE moves what is there */
    turn(EMU_E_K3, 1);
    CHECK(layer_low(SQ_LAYER) == low + 12 && !cs.chord.octave, "OCTAVE: its notes, not the keys");
    turn(EMU_E_K3, -1);
    CHECK(layer_low(SQ_LAYER) == low, "and back");
    for (i = 0; i < 12; i++)
        turn(EMU_E_K3, -1);
    CHECK(layer_low(SQ_LAYER) >= 12, "no further than there are notes");
    for (i = 0; i < 12 && layer_low(SQ_LAYER) < low; i++)
        turn(EMU_E_K3, 1);
    CHECK(layer_low(SQ_LAYER) == low, "all the way back");
    /* BARS: each layer its own, the others as they are, and nothing lost */
    turn(EMU_E_ALGO, -2);
    CHECK(squ.trk == SQ_CHORDS, "the first");
    kept = *p;
    for (k = 0; k < 3; k++) {
        turn(EMU_E_K4, -9);
        CHECK(sq_tbars(p, (uint32_t)k) == 1u, "BARS: down to one");
        for (i = 0; i < 3; i++)
            CHECK(i == k || sq_tbars(p, (uint32_t)i) == sq_tbars(&kept, (uint32_t)i), "it alone");
        CHECK(level(2200, &top) > 1e-6 && top < 1.0 && lp_plays(LOOP_A), "it plays on");
        if (!k)
            shot("76-loop-bars");
        turn(EMU_E_K4, 20);
        CHECK(sq_tbars(p, (uint32_t)k) == 8u, "up to eight");
        turn(EMU_E_K4, (int)sq_tbars(&kept, (uint32_t)k) - 8);
        CHECK(sq_tbars(p, (uint32_t)k) == sq_tbars(&kept, (uint32_t)k) && sq_count(p, (uint32_t)k) == sq_count(&kept, (uint32_t)k), "back: with all it had");
        p->tb[k] = kept.tb[k];
        CHECK(layer_sum(p, (uint32_t)k) == layer_sum(&kept, (uint32_t)k), "note for note");
        if (k < 2)
            turn(EMU_E_ALGO, 1);
    }
    turn(EMU_E_ALGO, -2);
    /* each its own volume */
    /* each its own volume */
    a = level(4000, &top);
    turn(EMU_E_K1, -60);
    CHECK(sq_level_in(LOOP_A, 0) != sq_level_in(LOOP_A, 1), "VOLUME: this layer's");
    web_step(300);
    b = level(4000, &top);
    printf("VOLUME of a layer: all %.6f, one down %.6f\n", a, b);
    CHECK(b < a * 0.9 && b > 1e-7, "it alone is softer");
    n = (int)sq_level_in(LOOP_A, 0);
    /* the hands have the layer in the frame; ARP is the layer's */
    turn(EMU_E_ALGO, 1);
    button(EMU_B_ARP);
    CHECK(p->arp & 1u << SQ_BASS, "ARP: the second layer's");
    CHECK(level(1500, &top) > 1e-7 && top < 1.0, "it plays");
    button(EMU_B_ARP);
    CHECK(!(p->arp & 1u << SQ_BASS), "and off");
    /* full: REC on HOME says so */
    button(EMU_B_HOME);
    web_step(900);
    kept = *p;
    button(EMU_B_REC);
    CHECK(!sqk.on && cu.pop == POP_MSG && !memcmp(p, &kept, sizeof kept), "all three in use: REC on HOME takes none away");
    shot("76-loop-full");
    web_step(2500);
    /* over the power-off, and the SEQUENCER knows nothing of it */
    button(EMU_B_PLAY);
    for (i = 0; i < 30 && (sq_dirty || i < 4); i++)
        web_step(1000);
    kept = *p;
    power();
    CHECK(!memcmp(p, &kept, sizeof kept), "power on: the loop");
    CHECK(!memcmp(&sq_st.pat[1], &seq, sizeof seq), "B as it was");
    for (k = 0; k < 3; k++)
        CHECK(!strcmp(sq_snd_name(LOOP_A, k), s[k]), "every layer in its sound");
    CHECK((int)sq_level_in(LOOP_A, 0) == n, "and at its volume");
    button(EMU_B_PLAY);
    CHECK(level(4000, &top) > 1e-6 && lp_plays(LOOP_A), "PLAY: it plays");
    for (k = 0; k < 3; k++)
        CHECK(!strcmp(cf_snd[k].name, s[k]), "in them");
    button(EMU_B_PLAY);
    loops_out();
}
static void loop_rhythms(void)                   /* RHYTHM: every ready one, in every TIME SIG */
{
    static const uint8_t SIG[6] = {4, 3, 2, 5, 6, 7};
    int beats = cs.beats, i, k, n;
    double top;
    loops_in();
    turn(EMU_E_ALGO, 3);
    sq_new(&sq_st.pat[LOOP_A]);                 /* (a beat of one's own) */
    sq_st.pat[LOOP_A].hit[DM_K][0] = 0x0101;
    web_step(900);
    web_step(100);
    shot("80-rhythm-own");
    for (i = 0; i < 6; i++) {
        cs.beats = SIG[i];
        cf_send_config();
        web_step(200);
        n = (int)dm_count(cs.beats);
        printf("%d beats: %d rhythms\n", cs.beats, n);
        CHECK(n >= 1, "every TIME SIG has one");
        for (k = 1; k <= n; k++) {
            turn(EMU_E_K2, 1);
            CHECK(cf_sn.sq_on || (web_step(60), cf_sn.sq_on), "it plays at once");
            CHECK((int)lp_beat_at(sq_cur()) == k && sq_len(sq_cur()) >= DM_RHY[dm_nth(cs.beats, (uint32_t)k - 1u)].bars, "the next one");
            level(700, &top);
            CHECK(top > 0.002 && top < 1.0, "heard, and not too loud");
            if (k == 2 && !i)
                shot("81-rhythm-4");
            if (k == 1 && i == 1)
                shot("81-rhythm-3");
            if (k == 2 && i == 4)
                shot("81-rhythm-6");
        }
        k = (int)lp_beat_at(sq_cur());
        turn(EMU_E_K2, 1);
        CHECK((int)lp_beat_at(sq_cur()) == k, "the last: an end");
        turn(EMU_E_K2, -40);
        CHECK(!lp_beat_at(sq_cur()) && sq_cur()->hit[DM_K][0] == 0x0101, "all the way left: one's own again");
        button(EMU_B_PLAY);
        web_step(200);
        if (cf_sn.sq_on)
            button(EMU_B_PLAY);
        web_step(100);
    }
    cs.beats = (uint8_t)beats;
    cf_send_config();
    loops_out();
}
static void loop_click(void)                     /* the metronome */
{
    int lv = cs.metro_level;
    double top;
    loops_in();
    turn(EMU_E_ALGO, -1);
    CHECK(lpu.click, "before the Chords: the Click");
    cs.metro_level = 0;
    cf_send_metro();
    level(1200, &top);
    CHECK(top < 0.001, "asleep");
    button(EMU_B_PLAY);
    level(1200, &top);
    CHECK(cf_sn.running && top > 0.002, "PLAY: heard, its LEVEL off or not");
    shot("82-click");
    button(EMU_B_PLAY);
    web_step(700);
    CHECK(!cf_sn.running && !cs.metro_level, "PLAY: off, LEVEL as it was");
    turn(EMU_E_K1, 3);
    CHECK(cs.metro_level > lv || cs.metro_level, "K1: its LEVEL");
    button(EMU_B_SEL);
    CHECK(!cs.metro_level, "SEL: silent");
    button(EMU_B_SEL);
    CHECK(cs.metro_level, "and back");
    cs.metro_level = (uint8_t)lv;
    cf_send_metro();
    loops_out();
}
static int drd_strokes(uint32_t l, uint32_t ms)   /* how often drum l is struck in so long */
{
    uint32_t was = cf_sn.sq_lane_t[l], n = 0;
    for (; ms; ms -= 20u) {
        web_step(20);
        n += cf_sn.sq_lane_t[l] != was;
        was = cf_sn.sq_lane_t[l];
    }
    return (int)n;
}
static void loop_over_drone(void)                /* a loop over the drone, and the drone's own drums */
{
    static sq_pat_t kept, own;
    double top, a, b;
    int i, n;
    loops_in();
    button(EMU_B_HOME);
    drone_in();
    web_step(3000);
    CHECK(dru.on, "the drone rings");
    button(EMU_B_SEQ);
    CHECK(cu.scr == SCR_SEQ && squ.trk == SQ_DRUMS && sq_pads() && dru.on, "SEQ on the DRONE: LOOP, on the Drums, it rings on");
    a = level(1500, &top);
    for (i = 0, b = 0; i < 8; i++) {
        web_keys(1u << pad_key(i % 2));
        b += level(180, &top) / 8.0;
        web_keys(0);
        web_step(60);
    }
    printf("OVER THE DRONE: alone %.6f, with pads %.6f\n", a, b);
    CHECK(a > 1e-7 && b > a && dru.on, "the pads over it");
    roll();
    for (i = 0; i < 4; i++) {
        press(pad_key(i % 2), 100);
        web_step(330);
    }
    button(EMU_B_REC);
    web_step(200);
    CHECK(cf_sn.sq_on && sq_drums(sq_cur()) && dru.on, "one's own beat goes round under the drone");
    shot("83-loop-over-drone");
    kept = sq_st.pat[squ.pat];
    button(EMU_B_HOME);
    CHECK(cf_sn.sq_on, "the loop on HOME");
    hold_home();
    web_step(1500);
    CHECK(cu.scr == SCR_DRONE && !cf_sn.sq_on && dru.on, "on the DRONE: the loop ends, it rings on");
    /* its page of drums: its own, no loop's */
    pads_in();
    CHECK(drn_pads() && sq_pads() && sq_cur() == &sq_drn.p && !sq_drums(&sq_drn.p), "the drums, none yet");
    web_step(700);
    shot("84-drone-drums");
    i = drn_count();
    a = level(1500, &top);
    for (n = 0, b = 0; n < 8; n++) {
        web_keys(1u << pad_key(n % 2));
        b += level(180, &top) / 8.0;
        if (n == 4)
            shot("84-drone-drumming");
        web_keys(0);
        web_step(60);
    }
    printf("ITS PADS: alone %.6f, with pads %.6f\n", a, b);
    CHECK(b > a && drn_count() == i && dru.on, "the keys strike drums, the notes stay");
    press(row_key(1, 0), 80);
    press(row_key(0, 0), 80);
    press(row_key(0, 8), 80);
    CHECK(sq_drn.p.hit[0][0] == (SQ_HIT(0) | SQ_HIT(8)) && sq_drn.p.hit[0][1] == sq_drn.p.hit[0][0], "the white keys: its steps");
    CHECK(drd_strokes(0, 8000) == 8, "they go round with the drone");
    own = sq_drn.p;
    turn(EMU_E_K3, 12);
    CHECK(sqd.amt == 12 && drd_strokes(0, 8000) >= 8 && drd_strokes(3, 4000) > 8, "HITS to the right: soft ones in between");
    shot("84-drone-more");
    turn(EMU_E_K3, -24);
    CHECK(sqd.amt == -12 && drd_strokes(3, 4000) == 0 && !memcmp(&own.hit, &sq_drn.p.hit, sizeof own.hit), "to the left none of those, the steps as set");
    turn(EMU_E_K3, 12);
    turn(EMU_E_K1, 1);
    web_step(300);
    CHECK(lp_beat_at(sq_cur()) == 1u && !cf_sn.sq_on && sq_drn.p.kit == own.kit, "RHYTHM: a ready one, in its own kit, no loop starts");
    shot("84-drone-rhythm");
    n = drd_strokes(3, 4000);
    turn(EMU_E_K3, -9);
    CHECK(drd_strokes(3, 4000) < n && drd_strokes(0, 4000) > 0, "HITS to the left: the light ones go first");
    turn(EMU_E_K3, 9);
    button(EMU_B_REC);
    CHECK(!sq_drums(&sq_drn.p) && cu.scr == SCR_DRONE, "REC: cleared");
    web_step(200);
    shot("84-drone-cleared");
    button(EMU_B_REC);
    CHECK(lp_beat_at(&sq_drn.p) == 1u, "again: back");
    turn(EMU_E_K1, -1);
    dru.dvol = 80;
    turn(EMU_E_K3, 3);
    web_step(200);
    /* off with the drone, on with it; kept over a power-off */
    button(EMU_B_PLAY);
    CHECK(drd_strokes(0, 2000) == 0, "PLAY: they stop with it");
    button(EMU_B_PLAY);
    CHECK(drd_strokes(0, 4000) >= 3, "and start");
    own = sq_drn.p;
    web_step(200);
    memset(&sq_drn, 0, sizeof sq_drn);
    sqd.amt = 0;
    dru.dvol = 7;
    drd_recall();
    CHECK(!memcmp(own.hit, sq_drn.p.hit, sizeof own.hit) && sqd.amt == 3 && dru.dvol == 80 && sq_drn.p.kit == own.kit &&
          !memcmp(own.dlev, sq_drn.p.dlev, sizeof own.dlev) && own.tb[SQ_DRUMS] == sq_drn.p.tb[SQ_DRUMS] && own.swing == sq_drn.p.swing, "power on: as they were");
    turn(EMU_E_K3, -3);
    dru.dvol = 100;
    button(EMU_B_GLO);
    web_step(200);
    shot("84-drone-drums-help");
    button(EMU_B_GLO);
    CHECK(!memcmp(&kept, &sq_st.pat[squ.pat], sizeof kept), "and no loop was touched");
    button(EMU_B_HOME);
    CHECK(drd_strokes(0, 4000) >= 3 && dru.on, "HOME: they go on under it");
    drone_in();
    CHECK(drn_pads(), "there again");
    memset(sq_drn.p.hit, 0, sizeof sq_drn.p.hit);
    page(0);
    CHECK(!dru.page && !sq_pads(), "its knobs");
    cf_post(CFE_SEQ, 0, 0, 0);
    if (dru.on)
        button(EMU_B_PLAY);
    button(EMU_B_HOME);
    drone_out();
    loops_out();
}

static int glows(int key)                        /* a key's light: 0 dark, 1 faint, 2 dim, 3 half, 4 lit */
{
    uint8_t q = cu_led_pos[14 + key], b = (uint8_t)(1u << (q & 7u)), c = q >> 3;
    return fm1_led[c] & b ? 4 : fm1_led_dim2[c] & b ? 3 : fm1_led_dim[c] & b ? 2 : fm1_led_faint[c] & b ? 1 : 0;
}
static int glows_pc(int pc)                      /* .. the first root key of that name's */
{
    int k, idx;
    for (k = 0; k < CF_NKEYS; k++)
        if (cf_key_role_cfg(&cs.chord, k, &idx) == CF_ROLE_ROOT && cf_key_root_note(&cfc_shadow, k) % 12 == pc)
            return glows(k);
    return -1;
}
static void next_chords(void)                    /* LIGHTS: dark by itself; the key's note; what fits next */
{
    static const uint8_t WHITE[7] = {0, 2, 4, 5, 7, 9, 11};
    cf_set_t was = cs;
    int i, k, n, any = 0;
    cs.chord.quantize = CF_Q_BASIC;
    cs.chord.tonic = 0;
    cs.chord.scale = CF_SC_MAJOR;
    cs.lights = 0;
    cf_send_config();
    web_step(7000);
    for (i = 0; i < 7; i++)
        any |= glows_pc(WHITE[i]);
    CHECK(!any, "Played: every root key dark till it is played");
    for (i = 0; i < 6; i++) {                    /* GLO > Play */
        button(EMU_B_GLO);
        while (cu.page[SCR_GLO] != GLO_PLAY)
            turn(EMU_E_SELECT, 1);
        if (i < 2)
            turn(EMU_E_K3, 1);
        web_step(1300);
        if (i < 2)
            shot(i ? "90-lights-next" : "90-lights-key");
        button(EMU_B_HOME);
        CHECK(cs.lights == (i ? 2 : 1), "K3: Key note, Next, an end");
        if (!i)
            CHECK(glows_pc(0) == 2 && !glows_pc(7), "the key's own note");
    }
    web_step(7000);
    CHECK(!glows_pc(0) && !glows_pc(7), "Next: nothing yet");
    for (k = 0; k < CF_NKEYS; k++)               /* (alone it is a note, with a button a chord) */
        if (cf_key_role_cfg(&cs.chord, k, &i) == CF_ROLE_ROOT && cf_key_root_note(&cfc_shadow, k) % 12 == 7)
            break;
    press(k, 200);
    web_step(200);
    CHECK(!glows_pc(0), "a single note leads nowhere");
    for (n = 0; n < CF_NKEYS; n++)
        if (cf_key_role_cfg(&cs.chord, n, &i) == CF_ROLE_BUTTON && !cf_is_off(&cs.chord, i) &&
            cf_button_form(&cs.chord, i)->type == CF_T_MAJ && !cf_button_form(&cs.chord, i)->add)
            break;
    web_keys(1u << n);
    web_step(100);
    web_keys(1u << k | 1u << n);
    web_step(200);
    shot("91-next-held");
    web_keys(0);
    web_step(400);
    CHECK(glows_pc(0) == 2 && glows_pc(9) == 1 && glows_pc(5) == 1 && !glows_pc(2) && !glows_pc(4), "after G: home to C, or A minor, or F");
    shot("91-next");
    web_step(6500);
    CHECK(!glows_pc(0) && !glows_pc(9), "and dark again");
    web_keys(0);
    web_step(100);
    if (cf_sn.out.buttons)
        press(n, 60);
    button(EMU_B_HOME);
    CHECK(cs.chord.keys, "Keys");
    web_keys(1u << key_of(53) | 1u << key_of(57) | 1u << key_of(60));
    web_step(300);
    CHECK(glows(key_of(55)) == 2 && glows(key_of(62)) == 1 && glows(key_of(64)) == 0, "Keys, F A C held: on to G, or D minor");
    shot("91-next-keys");
    web_keys(0);
    web_step(900);
    button(EMU_B_HOME);
    web_step(900);
    CHECK(cu_onward(2, 7) == 2 && cu_onward(11, 0) == 2 && cu_onward(0, 5) == 2 && cu_onward(0, 7) == 2 && !cu_onward(4, 2 + 5), "II V, VII I, I IV, I V");
    cs.chord.scale = 2;                          /* (five notes: by the interval) */
    CHECK(cu_onward(7, 0) == 2 && cu_onward(0, 7) == 1 && !cu_onward(0, 4), "a scale of five: a fourth up best");
    cs = was;
    cf_send_config();
    web_step(200);
}
static void loop_feel(void)                      /* accents louder, HUMAN uneven, the loop itself as it is */
{
    sq_pat_t *p = &sq_st.pat[LOOP_A], was;
    uint32_t t = 0, n = 0, lo = 9999, hi = 0;
    int i, k, r;
    double top, power[2] = {0, 0};
    loops_in();
    turn(EMU_E_ALGO, 3);
    web_step(300);
    /* as pads: the black keys strike, the white ones are the steps */
    sq_fresh(p, 4);
    for (k = 0; k < SQ_NLANE; k++) {
        press(row_key(1, k), 60);
        CHECK(squ.lane == k, "eleven keys, eleven drums");
    }
    press(row_key(1, DM_S), 60);
    press(row_key(0, 4), 60);
    press(row_key(0, 12), 600);
    CHECK(p->hit[DM_S][0] == (SQ_HIT(4) | SQ_HIT(12) | SQ_ACC(12)) && p->hit[DM_S][1] == p->hit[DM_S][0], "steps in the loop, held: an accent");
    shot("92-pads");
    sq_fresh(p, 4);
    memset(p->hit, 0, sizeof p->hit);
    sq_touch();
    /* the DRUMS editor: a step tapped, a step held */
    button(EMU_B_ENV);
    CHECK(cu.scr == SCR_SEQ && cu.pop == POP_MSG, "ENV on the Drums: a word, no page");
    open_track();
    CHECK(cu.scr == SCR_SQED && squ.trk == SQ_DRUMS && !squ.pat, "SEQ held, EDIT: the drums' steps");
    press(0, 100);
    CHECK(p->hit[squ.lane][0] & SQ_HIT(0) && !(p->hit[squ.lane][0] & SQ_ACC(0)), "tapped: a hit");
    for (k = 1; cf_key_is_upper(k); k++)
        ;
    press(k, 700);
    CHECK(p->hit[squ.lane][0] & SQ_HIT(1) && p->hit[squ.lane][0] & SQ_ACC(1), "held: an accent");
    shot("92-accents");
    press(0, 100);
    CHECK(!(p->hit[squ.lane][0] & SQ_HIT(0)), "tapped again: gone");
    button(EMU_B_SAVE);
    CHECK(cu.scr == SCR_SEQ && squ.pat == LOOP_A && squ.trk == SQ_DRUMS, "SAVE: the loop");
    /* an accent in the loop is louder than what is beside it */
    sq_fresh(p, 4);
    p->bars = 1;
    for (i = 0; i < SQ_NTRK; i++)
        p->tb[i] = 1;
    p->hit[DM_K][0] = SQ_HIT(0) | SQ_ACC(0) | SQ_HIT(4) | SQ_HIT(8) | SQ_ACC(8) | SQ_HIT(12);
    sq_touch();
    button(EMU_B_PLAY);
    at_bar();
    at_bar();
    for (i = 0; i < 8; i++) {
        power[i & 1] += level(430, &top);
        web_step(70);
    }
    button(EMU_B_PLAY);
    web_step(900);
    printf("ACCENT: %.6f, beside it %.6f\n", power[0], power[1]);
    CHECK(power[0] > power[1] * 1.6, "accents louder in the loop too");
    /* HUMAN */
    p->hit[DM_K][0] = 0;
    p->hit[DM_H][0] = 0xFFFFu;
    sq_touch();
    web_step(900);
    was = *p;
    for (r = 0; r < 2; r++) {
        cx.human = r ? 100 : 0;
        cf_send_config();
        button(EMU_B_PLAY);
        web_step(300);
        lo = 9999;
        hi = 0;
        t = cf_sn.sq_lane_t[DM_H];
        for (n = i = 0; i < 6000 && n < 40; i++) {
            web_step(1);
            if (cf_sn.sq_lane_t[DM_H] != t) {
                uint32_t d = cf_sn.sq_lane_t[DM_H] - t;
                t = cf_sn.sq_lane_t[DM_H];
                lo = d < lo ? d : lo;
                hi = d > hi ? d : hi;
                n++;
            }
        }
        button(EMU_B_PLAY);
        web_step(600);
        printf("HUMAN %d: a 1/16 of %u .. %u ms, %u of them\n", cx.human, lo, hi, n);
        CHECK(n == 40 && lo > 95 && hi < 155, "sixteen a bar");
        if (r)
            CHECK(hi - lo >= 8, "not quite even");
        else
            CHECK(hi - lo <= 3, "even");
    }
    CHECK(!memcmp(p, &was, sizeof was), "the loop itself is as it was");
    hold_human(-40);
    CHECK(!cx.human, "HUMAN off");
    loops_out();
}

static int voices_on(uint32_t part)
{
    int i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[part].v[i].active && trk[part].v[i].stage != 4u;
    return n;
}
static void many_voices(void)                    /* sixteen notes of what the keys play, on either kind of sound */
{
    static const uint32_t ENG[2] = {ENGI_FM6, ENGI_VA};
    uint32_t busy, us = 0, r;
    int k, s, most;
    double top;
    button(EMU_B_HOME);
    CHECK(cs.chord.keys, "Keys");
    cs.chord.keys = 1u | 2u << 1;                /* SUSTAIN On */
    cf_send_config();
    for (s = 0; s < 2; s++) {
        cf_pool_load(CF_PART_CHORD, ENG[s], pool_pos_factory(ENG[s], 1));
        ui_snd_heard(CF_PART_CHORD);
        web_step(600);
        most = 0;
        for (k = 0; k < 20; k++) {
            vl_cost[0] = 90;                     /* (the emulator's clock stands still in a block: a cheap voice) */
            vl_mark[0] = (uint16_t)vl_mark_of(&trk[0]);
            press(k + 3, 60);
            most = voices_on(0) > most ? voices_on(0) : most;
        }
        level(400, &top);
        printf("VOICES: %s %d of %u, peak %.2f\n", cf_snd[0].name, most, (unsigned)trk_nvoice(&trk[0]), top);
        CHECK(trk[0].engine == ENG[s], "the engine");
        CHECK(most == 16 && top < 0.98, "sixteen ring at once, unclipped");
    }
    CHECK(trk_nvoice(&trk[1]) <= 8u && trk_nvoice(&trk[2]) <= 8u, "the bass and the LAYER eight, as ever");
    /* what core 1 has time for: a dear voice, a cheap one, a half already full */
    busy = vl_all;
    for (r = 0; r < 3; r++) {
        static const uint16_t COST[3] = {150, 90, 160};
        vl_all = (uint16_t)(r == 2 ? 1500 : 300);
        vl_wait = vl_aside = vl_fx = 0;
        memset(vl_us, 0, sizeof vl_us);
        vl_cost[0] = COST[r];
        vl_mark[0] = (uint16_t)vl_mark_of(&trk[0]);
        us = trk_nvoice(&trk[0]);
        printf("ROOM: a voice of %u us beside %u: %u voices\n", COST[r], vl_all, (unsigned)us);
        CHECK(us == (r == 0 ? 12u : r == 1 ? 16u : 8u), "no more than there is time for");
    }
    vl_all = (uint16_t)busy;
    cs.chord.keys = 1;
    cf_send_config();
    web_step(600);
    cf_snd_find(CF_PART_CHORD, ENGI_FM6, "ORGAN");
    ui_snd_heard(CF_PART_CHORD);
    button(EMU_B_HOME);
    web_step(600);
}

/* ---- what was set stays set; the presets */
static uint8_t was_resume;                       /* (what an older build kept there) */
static void power(void)                          /* off and on again: only what is in flash comes back */
{
    static const cf_own_t D = CF_OWN_DEFAULT;
    web_step(6000);                              /* (what has changed is written) */
    st_async_drain();
    cs_defaults(&cs);
    cx = D;
    memset(cfx_amt, 0, sizeof cfx_amt);
    memset(&pre, 0, sizeof pre);
    memset(&dru, 0, sizeof dru);
    memset(cfk_on, 0, sizeof cfk_on);
    cu.arp_on = 0;
    cu.booted = 0;
    CHECK(cf_settings_load(), "the settings are there");
    if (was_resume)
        cs.resume = was_resume;
    cf_ui_init();
    web_step(300);
}
static void remembers(void)                      /* GLIDE, SUSTAIN, ALGORITHM's four: set once */
{
    int g, i;
    turn(EMU_E_K4, 9);
    g = trk[0].p[P_GLIDE];
    CHECK(g > 0 && cx.glide == g, "GLIDE turned up on HOME");
    for (i = 0; i < 4; i++) {
        turn(EMU_E_PRESETS, 1);
        CHECK(trk[0].p[P_GLIDE] > 0, "another sound: it glides too");
        CHECK(!cu.edited[0] && !cfk_edited(0), ".. and is no edit of it");
    }
    CHECK(cx.glide == g, "their own do not change it");
    button(EMU_B_HOME);
    turn(EMU_E_K1, 1);
    turn(EMU_E_K1, 1);
    CHECK(cs.chord.keys == 5, "SUSTAIN On, in Keys");
    button(EMU_B_HOME);
    CHECK(!cs.chord.keys, "chords again");
    hand(CFX_H_BLOOM, 5);
    i = cfx_amt[CFX_H_BLOOM];
    CHECK(i == 5, "BLOOM turned");
    hand_down();
    power();
    CHECK(cx.glide == g && trk[0].p[P_GLIDE] > 0, "power off and on: it still glides");
    CHECK(cfx_amt[CFX_H_BLOOM] == i, ".. BLOOM where it was");
    turn(EMU_E_PRESETS, -1);
    CHECK(trk[0].p[P_GLIDE] > 0, ".. another sound too");
    button(EMU_B_HOME);
    CHECK(cs.chord.keys == 5, ".. and SUSTAIN is On in Keys");
    turn(EMU_E_K1, -1);
    turn(EMU_E_K1, -1);
    button(EMU_B_HOME);
    turn(EMU_E_K4, -40);
    CHECK(!trk[0].p[P_GLIDE] && !cx.glide, "GLIDE off");
    turn(EMU_E_PRESETS, 1);
    turn(EMU_E_PRESETS, -1);
    CHECK(!cx.glide, ".. stays off");
    hand(CFX_H_BLOOM, -5);
    hand_down();
    web_step(3000);
}
static int pot(int i)                            /* the key under pot i */
{
    int k;
    for (k = 0; k < CF_NKEYS; k++)
        if (pre_slot(k) == i)
            return k;
    return 0;
}
static void pre_diff(const pre_rec_t *a, const pre_rec_t *b)   /* where two of them differ */
{
    const uint8_t *x = (const uint8_t *)a, *y = (const uint8_t *)b;
    uint32_t i, n = 0;
    for (i = 0; i < __builtin_offsetof(pre_rec_t, rings); i++)
        if (x[i] != y[i] && n++ < 12)
            printf("  at %u (s %u, sound %u, p %u): %u, %u\n", (unsigned)i, (unsigned)__builtin_offsetof(pre_rec_t, s),
                   (unsigned)__builtin_offsetof(pre_rec_t, snd), (unsigned)__builtin_offsetof(cfk_rec_t, p), x[i], y[i]);
}
static void presets(void)
{
    char a[13], b[13], c[13];
    int i, tonic;
    uint32_t t, held;
    pre_rec_t was, now;
    button(EMU_B_SAVE);
    CHECK(pre_page() && pre.ix[0].on && pre.ix[5].on && !pre.ix[6].on && !cx.preset, "SAVE on HOME: the sill, six on it");
    web_step(300);
    shot("60-presets-empty");
    button(EMU_B_GLO);
    web_step(100);
    shot("60-presets-help");
    button(EMU_B_GLO);
    press(pot(6), 200);
    CHECK(!pre.ix[6].on && cu.pop == POP_MSG, "an empty one tapped says what to do");
    web_step(2500);
    /* the first: as it is */
    str_cpy(a, cf_snd[0].name, sizeof a);
    pre_build(&was);
    web_keys(1u << pot(6));
    web_step(420);
    shot("60-presets-growing");
    web_step(420);
    CHECK(pre.ix[6].on && cx.preset == 7, "held: kept");
    web_keys(0);
    web_step(150);
    shot("60-presets-kept");
    CHECK(!cf_sn.out.sounding && pre_page(), "letting go does nothing more");
    /* the second: Keys, another sound, key, effect, GLIDE, ARP, edited */
    button(EMU_B_SAVE);
    CHECK(cu.scr == SCR_HOME, "SAVE: back");
    web_step(2500);
    turn(EMU_E_K1, 3);
    tonic = cs.chord.tonic;
    turn(EMU_E_PRESETS, 5);
    turn(EMU_E_SELECT, 3);
    turn(EMU_E_K4, 6);
    button(EMU_B_ENV);
    turn(EMU_E_K1, 9);
    button(EMU_B_HOME);
    button(EMU_B_ARP);
    turn(EMU_E_K1, 1);
    button(EMU_B_HOME);
    fx_page();
    turn(EMU_E_K1, 1);
    button(EMU_B_HOME);
    hand(CFX_H_BLOOM, 4);
    hand_down();
    str_cpy(b, cf_snd[0].name, sizeof b);
    str_cpy(c, cf_snd[1].name, sizeof c);
    CHECK(cu.arp_on && cfk_edited(0) && cs.chord.tonic == tonic, "another set up");
    pre_build(&now);
    button(EMU_B_SAVE);
    web_step(400);
    CHECK(cx.preset == 7 && pre.changed, "it is not as kept any more");
    shot("60-presets-changed");
    web_keys(1u << pot(9));
    web_step(900);
    web_keys(0);
    web_step(400);
    CHECK(pre.ix[9].on && cx.preset == 10 && !pre.changed, "kept in the tenth");
    CHECK(!pre.hear && !cf_sn.out.sounding, "quiet");
    /* one, the other, back */
    t = cu.now;
    press(pot(6), 60);
    CHECK(cx.preset == 7 && !strcmp(cf_snd[0].name, a) && !cu.arp_on, "tapped: the first is back");
    pre_build(&now);
    CHECK(pre_sum(&now) == pre_sum(&was), ".. all of it");
    if (pre_sum(&now) != pre_sum(&was))
        pre_diff(&was, &now);
    for (held = 0, i = 0; i < 40; i++) {
        web_step(20);
        held += cf_sn.out.sounding;
    }
    CHECK(held > 20 && !cf_sn.out.sounding && !pre.hear, "it says what it is, a moment");
    shot("60-presets-taken");
    press(pot(9), 60);
    CHECK(cx.preset == 10 && !strcmp(cf_snd[0].name, b) && !strcmp(cf_snd[1].name, c) && cu.arp_on && cfk_edited(0), "and the other");
    web_step(120);
    shot("60-presets-petals");
    web_step(1500);
    CHECK(!cf_sn.out.sounding, "nothing hangs");
    press(pot(9), 60);
    CHECK(cx.preset == 7 && !strcmp(cf_snd[0].name, a), "the lit one tapped: as it was before");
    web_step(2500);
    /* power */
    power();
    CHECK(cx.preset == 7, "which one is remembered");
    button(EMU_B_SAVE);
    web_step(300);
    CHECK(pre.ix[6].on && pre.ix[9].on && !pre.ix[7].on && !strcmp(pre.ix[9].name, b) && !pre.changed, "they are all there");
    press(pot(9), 60);
    CHECK(!strcmp(cf_snd[0].name, b) && cu.arp_on, "and taken");
    web_step(1500);
    /* KEY stays */
    turn(EMU_E_K2, -1);
    CHECK(cx.how & PRE_KEY_STAYS, "KEY Stays");
    shot("60-presets-stays");
    cs.chord.tonic = 4;
    cf_send_config();
    press(pot(6), 60);
    CHECK(cx.preset == 7 && cs.chord.tonic == 4, "in the key it is");
    turn(EMU_E_K2, 1);
    web_step(1500);
    turn(EMU_E_PRESETS, 1);
    CHECK(cx.preset == 10, "PRESETS: the next with something in it");
    turn(EMU_E_PRESETS, 1);
    CHECK(cx.preset == 1, ".. and round, to the first it came with");
    turn(EMU_E_PRESETS, -1);
    turn(EMU_E_PRESETS, -1);
    CHECK(cx.preset == 7 && cs.chord.tonic == tonic, "and back");
    web_step(1500);
    /* SEL */
    button(EMU_B_SEL);
    CHECK(!pre.ix[6].on && !cx.preset, "SEL empties it");
    web_step(200);
    shot("60-presets-cleared");
    button(EMU_B_SEL);
    CHECK(pre.ix[6].on && cx.preset == 7, "again: it is back");
    turn(EMU_E_PRESETS, 1);
    web_step(1500);
    web_keys(1u << pot(6));                      /* (over the first) */
    web_step(900);
    web_keys(0);
    web_step(300);
    CHECK(!strcmp(pre.ix[6].name, b), "another kept over it");
    shot("60-presets-over");
    button(EMU_B_SEL);
    CHECK(!strcmp(pre.ix[6].name, a), "SEL: the old one is not lost");
    web_step(400);
    pre.read = 0;
    web_step(60);
    CHECK(!strcmp(pre.ix[6].name, a) && !strcmp(pre.ix[9].name, b), "in flash too");
    button(EMU_B_HOME);
    CHECK(cu.scr == SCR_HOME, "HOME");
    web_step(2500);
}
static void presets_live(void)                   /* SAVE held, a key; while a loop plays; the drone */
{
    char a[13], b[13];
    int k = pot(11), root = root_key(3), i, hits = 0;
    double top;
    char one[13];
    two_bars();
    button(EMU_B_HOME);
    CHECK(sq_free() && sq_live_part() == 1u, "over the loop: the next layer under the keys");
    str_cpy(one, cf_snd[0].name, sizeof one);
    str_cpy(a, cf_snd[1].name, sizeof a);
    button(EMU_B_SAVE);
    web_keys(1u << pot(10));
    web_step(900);
    web_keys(0);
    web_step(60);
    button(EMU_B_HOME);
    turn(EMU_E_PRESETS, 7);
    web_step(300);
    str_cpy(b, cf_snd[1].name, sizeof b);
    button(EMU_B_SAVE);
    web_keys(1u << k);
    web_step(900);
    web_keys(0);
    web_step(60);
    printf("PRESET OVER THE LOOP: on %d, pot %d, %s %s\n", cf_sn.sq_on, cx.preset, a, b);
    CHECK(cf_sn.sq_on && cx.preset == 12 && strcmp(a, b), "the loop plays on");
    button(EMU_B_HOME);
    web_step(1500);
    web_buttons(1u << EMU_B_SAVE);
    web_step(150);
    CHECK(pre_page(), "SAVE held: the pots");
    web_keys(1u << pot(10));
    web_step(80);
    web_keys(0);
    web_step(80);
    CHECK(cx.preset == 11 && !strcmp(cf_snd[1].name, a) && !strcmp(cf_snd[0].name, one) && !pre.hear, "a key: taken, for the hands alone, without a sound of its own");
    web_buttons(0);
    web_step(60);
    CHECK(cu.scr == SCR_HOME && cf_sn.sq_on, "SAVE up: playing again, the loop too");
    shot("60-presets-quick");
    level(4100, &top);
    CHECK(top < 0.98, "unclipped");
    web_buttons(1u << EMU_B_SAVE);               /* SAVE let go before the key */
    web_step(150);
    web_keys(1u << k);
    web_step(80);
    web_buttons(0);
    web_step(60);
    CHECK(cx.preset == 12 && cu.scr == SCR_HOME, "SAVE up first: taken all the same");
    web_keys(0);
    web_step(100);
    CHECK(!cu.keys && !pre.mine, "the key let go is no note");
    button(EMU_B_PLAY);
    web_step(1000);
    web_keys(1u << root);                        /* a chord held as the page comes up lets go as ever */
    web_step(200);
    button(EMU_B_SAVE);
    CHECK(cf_sn.out.sounding && pre_page(), "a chord held on");
    web_keys(0);
    web_step(100);
    CHECK(!cf_sn.out.sounding, "and let go");
    button(EMU_B_SAVE);
    /* the drone goes along, where it rings */
    drone_in();
    web_step(1500);
    button(EMU_B_SAVE);
    CHECK(pre_page() && dru.on, "SAVE on the drone");
    web_keys(1u << pot(12));
    web_step(900);
    web_keys(0);
    web_step(200);
    CHECK(pre.ix[12].on && pre.ix[12].rings, "kept, ringing");
    shot("60-presets-drone");
    button(EMU_B_SAVE);
    CHECK(cu.scr == SCR_DRONE, "SAVE: back to the drone");
    i = dru.note[0];
    drone_out();
    dru.note[0] = (uint8_t)(i + 2);
    web_step(3000);
    button(EMU_B_SAVE);
    press(pot(10), 60);
    CHECK(!dru.on, "one without");
    web_step(1500);
    press(pot(12), 60);
    CHECK(dru.on && dru.note[0] == i, "one with: it rings, as it did");
    web_step(500);
    hits += dru.on;
    press(pot(12), 60);
    printf("again: on %d preset %d note %d of %d\n", dru.on, cx.preset, dru.note[0], i + 2);
    CHECK(!dru.on && cx.preset == 11 && dru.note[0] == i + 2, "tapped again: silent, its own as before");
    turn(EMU_E_K2, -1);
    cs.chord.tonic = (uint8_t)((cs.chord.tonic + 2) % 12);
    cf_send_config();
    press(pot(12), 60);
    CHECK(dru.on && dru.note[0] == i + 2, "KEY Stays: it rings in that");
    turn(EMU_E_K2, 1);
    dru.on = 0;
    button(EMU_B_HOME);
    web_step(3000);
    (void)hits;
}

static void presets_ready(void)                  /* the six it comes with */
{
    int i;
    char n[32];
    double top, loud;
    button(EMU_B_SAVE);
    for (i = 0; i < (int)PRE_READY; i++) {
        press(pot(i), 60);
        CHECK(cx.preset == i + 1 && !strcmp(cf_snd[0].name, PRE_ONE[i].snd) && !strcmp(cf_snd[1].name, PRE_ONE[i].bass), "its sounds");
        CHECK(cs.chord.tonic == PRE_ONE[i].tonic && cs.chord.keys == PRE_ONE[i].keys && cu.arp_on == (PRE_ONE[i].arp != 0), "its key");
        CHECK(dru.on == (PRE_ONE[i].scene != 0) && (!dru.on || drn_count() > 1), "the drone in the one that has it");
        CHECK(!cfk_edited(0) && !cfk_edited(1), "no edits");
        web_step(700);
        CHECK(!pre.changed, "as it is kept");
        snprintf(n, sizeof n, "61-ready-%d", i + 1);
        shot(n);
        button(EMU_B_HOME);
        web_step(300);
        web_keys(1u << root_key(5));
        web_step(600);
        loud = level(1500, &top);
        web_keys(0);
        printf("READY %d %-12s power %.4f, peak %.2f\n", i + 1, cf_snd[0].name, loud, top);
        CHECK(loud > 0.001 && loud < 0.02 && top < 0.8, "heard, none much louder than the others");
        web_step(800);
        button(EMU_B_SAVE);
    }
    dru.on = 1;                                  /* (one's own drone) */
    web_step(100);
    press(pot(0), 60);
    CHECK(dru.on, "one's own drone rings on");
    button(EMU_B_SEL);
    CHECK(!pre.ix[0].on && pre.ix[1].on, "emptied");
    web_step(600);
    pre.read = 0;
    web_step(60);
    CHECK(!pre.ix[0].on && pre.ix[1].on && pre.ix[2].on, "and it stays empty; the others are there");
    button(EMU_B_SEL);
    web_step(600);
    CHECK(pre.ix[0].on, "or not");
    dru.on = 0;
    cu.arp_on = 0;
    cs.chord.keys = 0;
    cf_send_config();
    button(EMU_B_HOME);
    web_step(3000);
}

/* the backup page's own messages: 65 LIST, 66 GET, 67 PUT */
static const uint8_t *backup_ask(uint32_t cmd, const uint8_t *a, uint32_t n)   /* the reply, after its header */
{
    uint8_t f[400] = {CRB_HDR0, CRB_HDR1, CRB_HDR2, (uint8_t)cmd};
    memcpy(f + 4, a, n);
    crb_handle(f, n + 4u);
    return CRB_OUT + 5;
}
static void u35(uint8_t *a, uint32_t v)
{
    int i;
    for (i = 0; i < 5; i++)
        a[i] = (uint8_t)(v >> (7 * i) & 127u);
}
static uint32_t backup_put(uint32_t id, const uint8_t *d, uint32_t len)
{
    uint8_t a[330];
    uint32_t off, i, j, k, n, rc;
    a[0] = 0;
    a[1] = (uint8_t)id;
    u35(a + 2, len);
    u35(a + 7, st_crc32(d, len));
    rc = backup_ask(CRB_PUT, a, 12)[2];
    for (off = 0; !rc && off < len; off += k) {
        k = len - off < 256u ? len - off : 256u;
        a[0] = 1;
        u35(a + 2, off);
        n = 7;
        for (i = 0; i < k; i += 7) {
            uint32_t w = k - i < 7u ? k - i : 7u, m = 0;
            for (j = 0; j < w; j++)
                m |= (uint32_t)(d[off + i + j] >> 7) << j;
            a[n++] = (uint8_t)m;
            for (j = 0; j < w; j++)
                a[n++] = d[off + i + j] & 127u;
        }
        rc = backup_ask(CRB_PUT, a, n)[2];
    }
    a[0] = 2;
    return rc ? rc : backup_ask(CRB_PUT, a, 2)[2];
}
static void presets_backed_up(void)
{
    static uint8_t got[sizeof(pre_pair_t)];
    uint8_t a[8];
    const uint8_t *r;
    uint32_t i, n, size = 0, crc = 0, off, k;
    char nm[13];
    button(EMU_B_SAVE);
    web_keys(1u << pot(6));
    web_step(900);
    web_keys(0);
    web_step(300);
    strcpy(nm, pre.ix[6].name);
    CHECK(pre.ix[6].on && nm[0], "one kept in pot seven");
    r = backup_ask(CRB_LIST, 0, 0);
    n = r[2];
    CHECK(!r[1] && n == CRB_N && crb_n <= 640u, "the list, in its room");
    for (i = 0; i < n; i++)
        if (r[3 + i * 11] == CFB_PRE + 3u) {
            size = crb_r32(r + 4 + i * 11);
            crc = crb_r32(r + 9 + i * 11);
        }
    CHECK(size == sizeof(pre_pair_t), "pots seven and eight are on it");
    for (off = 0; off < size; off += k) {
        k = size - off < 256u ? size - off : 256u;
        a[0] = CFB_PRE + 3u;
        u35(a + 1, off);
        a[6] = k & 127u;
        a[7] = (uint8_t)(k >> 7);
        r = backup_ask(CRB_GET, a, 8);
        if (r[1] || !crb_unpack(r + 9, (uint32_t)(crb_n - 1u - 5u - 9u), got + off, k))
            break;
    }
    CHECK(off >= size && st_crc32(got, size) == crc, "read, as it is kept");
    pre.at = 6;
    pre.back = 0;
    button(EMU_B_SEL);
    web_step(400);
    CHECK(!pre.ix[6].on, "emptied");
    CHECK(backup_put(CFB_PRE + 3u, got, size) == 0, "put back");
    web_step(400);
    CHECK(pre.ix[6].on && !strcmp(pre.ix[6].name, nm), "it is there again, no restart");
    got[40] ^= 5;
    CHECK(backup_put(CFB_PRE + 3u, got, size) == 2, "a broken one is refused");
    CHECK(backup_put(CFB_PRE + 3u, got, size - 4u) == 1, "and one of another size");
    web_step(400);
    CHECK(pre.ix[6].on, "what was there stays");
    press(pot(6), 60);
    CHECK(cx.preset == 7, "taken");
    web_step(900);
    button(EMU_B_HOME);
    web_step(500);
}

/* ------------------------------------------------- the garden, custom7 --- */
static void garden_page(void)                    /* NIGHT on Look, GARDEN on More */
{
    cf_knob_t k;
    glo_to(GLO_LOOK);
    web_step(500);
    shot("70-garden-3min");
    ui_knob_info(3, &k);
    CHECK(!strcmp(k.name, "NIGHT") && !strcmp(k.val, "3 min"), "dark after three minutes, unless one says otherwise");
    for (int i = 0; i < 3; i++)
        turn(EMU_E_K4, -1);
    ui_knob_info(3, &k);
    CHECK(!strcmp(k.val, "Never") && !ngt_limit(), "never, at the bottom end");
    glo_to(GLO_MORE);
    turn(EMU_E_K2, 1);
    ui_knob_info(1, &k);
    CHECK(!strcmp(k.val, "Breathes"), "nothing about what has not been found");
    turn(EMU_E_K2, -1);
    web_step(400);
    CHECK(cx.garden & CG_STILL, "HOME's flower holds its breath");
    shot("70-garden-never");
    power();
    CHECK(!ngt_limit() && (cx.garden & CG_STILL), "both kept over a power-off");
    glo_to(GLO_MORE);
    cx.garden |= CG_FROG | CG_GOLD;
    turn(EMU_E_K2, 1);
    CHECK(!(cx.garden & (CG_STILL | CG_GOLDEN)), "it breathes again");
    turn(EMU_E_K2, 1);
    turn(EMU_E_K2, 1);
    CHECK((cx.garden & CG_GOLDEN) && !(cx.garden & CG_STILL), "found: it blooms in gold");
    turn(EMU_E_K2, -1);
    CHECK(!(cx.garden & CG_GOLDEN), "the flower has its own colour back");
    glo_to(GLO_LOOK);
    for (int i = 0; i < 6; i++)
        turn(EMU_E_K4, 1);
    CHECK(ngt_limit() == 1800000u, "thirty minutes, at the top end");
    cx.garden = 0;
    cx.night = 0;
    button(EMU_B_HOME);
}
static void dusk(uint32_t before)                /* so long before it gets dark */
{
    ngt.still = ngt_limit() - before;
    web_step(before);
}
static void night_falls(void)
{
    uint32_t i, lit;
    char nm[24];
    glo_to(GLO_LOOK);
    turn(EMU_E_K4, -1);
    CHECK(ngt_limit() == 60000u, "after a minute");
    button(EMU_B_HOME);
    web_step(58000);
    CHECK(!cf_dark && ngt.still > 50000u, "nothing for most of it");
    for (i = 0; i < 5; i++) {
        web_step(1700);
        snprintf(nm, sizeof nm, "71-night-%u-dusk", (unsigned)i + 1u);
        shot(nm);
    }
    CHECK(cf_dark > 128 && ngt_since(0), "it is getting dark");
    for (i = 5; i < 11; i++) {
        web_step(1900);
        snprintf(nm, sizeof nm, i < 9 ? "71-night-%u" : "71-night-9%u", (unsigned)i + 1u);
        shot(nm);
    }
    CHECK(cf_dark == NGT_SEEN && ngt_dark(), "it is night");
    for (i = lit = 0; i < FM1_NCOL; i++)
        lit |= fm1_led[i] | fm1_led_dim[i] | fm1_led_dim2[i] | fm1_led_faint[i];
    CHECK(!lit, "the lights are out");
    web_keys(1u << 14);
    web_step(400);
    CHECK(!cf_dark && !ngt_dark() && cf_sn.out.sounding, "a key: it is day, and the chord sounds");
    shot("71-night-99-awake");
    web_keys(0);
    web_step(700);
    dusk(800);
    web_step(9000);
    CHECK(ngt_dark(), "dark again");
    turn(EMU_E_K1, 1);
    CHECK(!ngt_dark(), "a knob wakes it");
    turn(EMU_E_K1, -1);
    web_step(700);
    /* not while anything plays */
    web_keys(1u << 14);
    ngt.still = ngt_limit() - 200u;
    web_step(3000);
    CHECK(!ngt.still && !cf_dark, "not while a chord is held");
    web_keys(0);
    web_step(2500);
    drone_in();
    ngt.still = ngt_limit() - 200u;
    web_step(3000);
    CHECK(!ngt.still && !cf_dark, "nor while the drone rings");
    drone_out();
    web_step(600);
    cx.night = 0;
    button(EMU_B_HOME);
}
static void golden(void)
{
    /* HOME's own flower in gold, by day and by night */
    cx.garden |= CG_GOLDEN | CG_FROG;
    web_step(400);
    press(14, 500);
    web_step(2600);
    shot("72-gold-home");
    cx.night = 2;
    dusk(100);
    web_step(14500);
    shot("72-gold-night");
    CHECK(ngt_dark() && flo.bloom == FL_R_GOLD + 1u, "it shines at night too");
    press(14, 300);
    CHECK(!ngt_dark(), "a key: awake");
    web_step(2600);
    cx.garden = cx.night = 0;
    CHECK(!cf_dark, "day");
}
static void sill_full(void)                      /* every pot with its flower: bells */
{
    int i;
    button(EMU_B_SAVE);
    for (i = 6; i < 16; i++) {
        CHECK(!(cx.garden & CG_GOLD) && !pre.ix[i].on, "not before the last");
        web_keys(1u << pot(i));
        web_step(1100);
        web_keys(0);
        web_step(250);
    }
    CHECK(pre.ix[15].on && (cx.garden & CG_GOLD), "sixteen flowers");
    CHECK(cfb.on, "its bells");
    shot("72-gold-sill");
    press(pot(15), 60);
    CHECK(cx.preset == 16 && pre_page(), "the last one is taken as ever");
    web_step(9000);
    CHECK(!cfb.on, "they ring out");
    web_keys(1u << pot(15));                     /* (kept again: only once) */
    web_step(1100);
    web_keys(0);
    web_step(300);
    CHECK(!cfb.on, "over another flower nothing happens");
    for (i = 6; i < 16; i++) {
        pre.at = (uint8_t)i;
        pre.back = 0;
        button(EMU_B_SEL);
        web_step(300);
    }
    CHECK(!pre.ix[15].on && !pre.ix[6].on, "emptied");
    cx.garden = 0;
    button(EMU_B_HOME);
    web_step(400);
}
static void skies(void)
{
    static const struct { uint8_t bd; const char *nm; } B[] = {{FL_BD_SNOW, "snow"}};
    uint32_t i, k;
    char nm[32];
    cs.chord.algo = CF_ALG_TOP;
    cf_send_config();
    web_step(1800);
    for (i = 0; i < NELEM(B); i++) {
        cs.backdrop = B[i].bd;
        for (k = 0; k < 3; k++) {
            web_step(k ? 700 : 1500);
            if (k == 1)
                press(14, 300);
            snprintf(nm, sizeof nm, "73-sky-%s-%u", B[i].nm, (unsigned)k + 1u);
            shot(nm);
        }
    }
    cs.backdrop = FL_BD_SCENE;
    cf_send_config();
    web_step(1500);
    /* .. and how they are found: BACKDROP turned round and round */
    glo_to(GLO_LOOK);
    for (i = 0; i < 20; i++)
        turn(EMU_E_K3, 1);
    CHECK(cs.backdrop == FL_BD_SCENE && !cx.garden, "four times round, five of them: as before");
    web_step(3000);
    for (i = 0; i < 24; i++)
        turn(EMU_E_K3, 1);
    CHECK(!cx.garden, "after a rest: not quite five times");
    turn(EMU_E_K3, -1);
    for (i = 0; i < 20; i++)
        turn(EMU_E_K3, -1);
    CHECK(!cx.garden, "the other way: from the start again");
    for (i = 0; i < 4; i++)
        turn(EMU_E_K3, -1);
    CHECK((cx.garden & CG_SNOW) && cs.backdrop == FL_BD_SNOW, "five times round without a rest: snow");
    web_step(300);
    shot("73-sky-x1-found");
    web_step(2600);
    shot("73-sky-x2-snow");
    for (i = 0; i < 40; i++)
        turn(EMU_E_K3, 1);
    CHECK(cx.garden == CG_SNOW, "and that is all of them");
    while (cs.backdrop != FL_BD_SCENE)
        turn(EMU_E_K3, 1);
    cx.garden = 0;
    while (cs.backdrop != FL_BD_SCENE)
        turn(EMU_E_K3, 1);
    cx.garden = 0;
    button(EMU_B_HOME);
    web_step(600);
}
static void frog(void)
{
    uint32_t i;
    char nm[24];
    CHECK(!ngt_frog(), "no frog yet");
    cs.click = CF_CLICK_FROG;
    cf_click_sound = cs.click;
    web_step(60);
    CHECK(ngt_frog(), "it moves in");
    shot("74-frog-1");
    web_step(2600);
    for (i = 2; i < 5; i++) {
        web_step(900);
        snprintf(nm, sizeof nm, "74-frog-%u", (unsigned)i);
        shot(nm);
    }
    two_bars();
    web_step(300);
    web_step(3000);
    CHECK(cf_sn.running && cu.now - ngt.hop < 700u, "it jumps on the beat");
    for (i = 5; i < 11; i++) {
        web_step(130);
        snprintf(nm, sizeof nm, i < 10 ? "74-frog-%u" : "74-frog-9%u", (unsigned)i);
        shot(nm);
    }
    button(EMU_B_PLAY);
    loops_out();
    cs.click = 0;
    cx.garden = 0;
}

/* every part starts and ends on HOME, so one can run alone: argument 2 is its number (1 ..), several at once on as
 * many cores */
/* the strokes of a drum in ms, the shortest and the longest time between two */
static uint32_t strokes(uint32_t lane, uint32_t ms, uint32_t *lo, uint32_t *hi)
{
    uint32_t t, was = sqp.lane_t[lane], n = 0, gap;
    *lo = 0xFFFFu;
    *hi = 0;
    for (t = 0; t < ms; t += 10u) {
        web_step(10);
        if (sqp.lane_t[lane] == was)
            continue;
        gap = sqp.lane_t[lane] - was;
        was = sqp.lane_t[lane];
        if (n++) {
            *lo = gap < *lo ? gap : *lo;
            *hi = gap > *hi ? gap : *hi;
        }
    }
    return n;
}
static int pad_key(uint32_t lane) { return row_key(1, (int)lane); }   /* the key that strikes it */
static void drums_in(void)                       /* LOOP, nothing kept, its Drums in the frame */
{
    int i;
    loops_in();
    for (i = 0; i < 5 && (lpu.click || squ.trk != SQ_DRUMS); i++)
        turn(EMU_E_ALGO, 1);
    CHECK(sq_pads(), "the keys are drums");
    cs.bpm = 120;
    cf_send_metro();
    cf_send_config();
}
static void pads_roll(void)                      /* OCT held with a pad */
{
    const uint32_t UP = 1u << EMU_B_OCTUP, DN = 1u << EMU_B_OCTDN;
    uint32_t n, lo, hi, i, acc = 0, hits = 0;
    int oct = cs.chord.octave, hat, kick;
    drums_in();
    hat = pad_key(3);
    kick = pad_key(0);
    button(EMU_B_OCTUP);
    web_step(60);
    CHECK(cs.chord.octave == oct && cu.pop == POP_MSG && strstr(cu.msg, "1/16"), "OCT+ alone: no octave, what it is for");
    button(EMU_B_OCTDN);
    web_step(60);
    CHECK(cs.chord.octave == oct && cu.pop == POP_MSG && strstr(cu.msg, "1/8"), "and OCT-");
    web_step(1500);
    web_keys(1u << hat);
    n = strokes(3, 1000, &lo, &hi);
    CHECK(n == 1u && sq_roll_says() && strstr(sq_roll_says(), "[OCT+]"), "a pad held: one stroke, and what else there is");
    shot("90-roll-hint");
    web_buttons(UP);
    n = strokes(3, 2000, &lo, &hi);
    printf("ROLL free 1/16: %u strokes, %u..%u ms\n", (unsigned)n, (unsigned)lo, (unsigned)hi);
    CHECK(n >= 15u && n <= 16u && lo >= 124u && hi <= 126u, "OCT+: sixteenths");
    CHECK(strstr(sq_roll_says(), "1/16"), "it says so");
    shot("90-roll");
    web_buttons(DN);
    web_step(40);
    n = strokes(3, 2000, &lo, &hi);
    printf("ROLL free 1/8: %u strokes, %u..%u ms\n", (unsigned)n, (unsigned)lo, (unsigned)hi);
    CHECK(n >= 7u && n <= 8u && lo >= 249u && hi <= 251u, "OCT-: eighths");
    web_keys(0);
    web_step(40);
    CHECK(!strokes(3, 800, &lo, &hi), "the pad let go: it stops");
    web_buttons(0);
    web_step(60);
    CHECK(cs.chord.octave == oct && !squ.roll && !sqo.every && cu.pop != POP_MSG, "OCT let go: no octave, no word");
    /* a take of it: on the grid */
    roll();
    web_buttons(UP);
    web_keys(1u << kick | 1u << hat);
    web_step(1960);
    web_keys(0);
    web_buttons(0);
    web_step(100);
    button(EMU_B_REC);
    web_step(200);
    for (i = 0; i < 16u; i++) {
        hits += (sq_cur()->hit[3][0] >> i) & 1u;
        acc |= (sq_cur()->hit[0][0] & SQ_ACC(i)) ? 1u << i : 0u;
    }
    printf("ROLL taken: %u hats, kick %08x\n", (unsigned)hits, (unsigned)sq_cur()->hit[0][0]);
    CHECK(hits >= 15u && !acc, "written: every sixteenth");
    /* over what plays: on its steps, SWING along */
    sq_cur()->swing = 60;
    sq_touch();
    web_step(400);
    web_buttons(UP);
    web_keys(1u << pad_key(9));
    n = strokes(9, 2000, &lo, &hi);
    printf("ROLL swung: %u strokes, %u..%u ms\n", (unsigned)n, (unsigned)lo, (unsigned)hi);
    CHECK(n >= 15u && n <= 18u && hi > 150u, "with the loop's SWING");
    web_keys(0);
    web_step(60);
    /* OCT+ and SELECT copy a loop: at the row's end there is nowhere to */
    web_buttons(UP);
    web_step(60);
    turn(EMU_E_SELECT, -1);
    web_buttons(0);
    web_step(100);
    CHECK(squ.pat == LOOP_A && !sq_has(1), "OCT+ held, SELECT turned too far: no copy");
    cs.chord.octave = (int8_t)oct;
    cf_send_config();
    button(EMU_B_PLAY);
    web_step(200);
    /* on the drone's page of drums */
    loops_out();
    drone_in();
    pads_in();
    CHECK(drn_pads(), "the drone's drums");
    n = (uint32_t)dru.oct;
    web_buttons(DN);
    web_keys(1u << pad_key(1));
    CHECK(strokes(1, 1500, &lo, &hi) >= 5u && (uint32_t)dru.oct == n && dru.on, "they roll too, the drone where it was");
    web_step(700);
    shot("90-roll-drone");
    web_keys(0);
    web_buttons(0);
    web_step(60);
    CHECK((uint32_t)dru.oct == n, "its octave as it was");
    turn(EMU_E_SELECT, 1);
    drone_out();
}
static void tap(uint32_t ms) { web_buttons(1u << EMU_B_EDIT); web_step(60); web_buttons(0); web_step(ms - 60u); }
static void tap_tempo(void)                      /* EDIT on LOOP's Click */
{
    double top;
    int i, was = cs.metro_level;
    loops_in();
    turn(EMU_E_ALGO, -1);
    CHECK(lpu.click, "the Click");
    cs.bpm = 120;
    cs.metro_level = 70;
    cf_send_metro();
    web_step(300);
    turn(EMU_E_K2, 1);
    level(200, &top);
    CHECK(top > 0.002 && !cf_sn.running, "K2: its sound, heard as it is picked");
    turn(EMU_E_K2, -1);
    web_step(400);
    tap(460);
    CHECK(cs.bpm == 120, "one tap: no tempo yet");
    level(300, &top);
    CHECK(top < 0.001, "quiet between");
    web_step(2300);
    for (i = 0; i < 6; i++)
        tap(460);
    printf("TAP 460 ms: %u BPM\n", (unsigned)cs.bpm);
    CHECK(cs.bpm >= 129 && cs.bpm <= 131, "six taps: their tempo");
    shot("91-tap");
    for (i = 0; i < 3; i++)
        tap(750);
    printf("TAP 750 ms: %u BPM\n", (unsigned)cs.bpm);
    CHECK(cs.bpm >= 79 && cs.bpm <= 81, "slower taps: a new tempo, no rest needed");
    web_step(2500);
    tap(300);
    tap(300);
    CHECK(cs.bpm >= 198 && cs.bpm <= 202, "after a rest: a new count");
    cs.bpm = 120;
    cs.metro_level = (uint8_t)was;
    cf_send_metro();
    cf_send_config();
    loops_out();
}
/* what sounds, as notes: every note at its own place, a chord in thirds, the staves gone with the name, NOTES kept */
static uint32_t staff_seen(void)                 /* HOME's picture where the staves are, as one number */
{
    static uint16_t p[62 * 60];
    uint32_t x, y;
    for (y = 0; y < 60; y++)
        for (x = 0; x < 62; x++)
            p[y * 62 + x] = emu_hal.lcd[(Y_VIEW + 48 + y) * 240 + 8 + x];
    return cfs_fnv(p, sizeof p);
}
static void notes_written(void)
{
    static const struct { uint8_t root, type, l[3]; int8_t a[3]; } C[5] = {   /* root key's pitch, its triad's letters */
        {0, 0, {0, 2, 4}, {0, 0, 0}}, {5, 1, {3, 5, 0}, {0, -1, 0}}, {9, 0, {5, 0, 2}, {0, 1, 0}}, {2, 1, {1, 3, 5}, {0, 0, 0}},
        {10, 0, {6, 1, 3}, {-1, 0, 0}}};
    cf_set_t was = cs;
    cf_spell_t sp;
    uint32_t i, k, a, b;
    int n;
    button(EMU_B_HOME);
    cs.chord.quantize = CF_Q_OFF;
    cf_send_config();
    for (i = 0; i < 5u; i++) {
        uint32_t m = 1u << 3 | (C[i].type ? 1u << 3 : 1u << 4);
        uint8_t note[3] = {(uint8_t)(48 + C[i].root), (uint8_t)(48 + C[i].root + (C[i].type ? 3 : 4)), (uint8_t)(55 + C[i].root)};
        m = 1u | (C[i].type ? 1u << 3 : 1u << 4) | 1u << 7;
        fnd_spell(C[i].root, m, &sp);
        ns_set(C[i].root, m, 1, 3, note, &sp);
        for (k = 0; k < 3u; k++)
            CHECK(nsv.sp.letter[note[k] % 12] == C[i].l[k] && nsv.sp.acc[note[k] % 12] == C[i].a[k], "spelled as in its own key");
        CHECK(ns_place(note[1], &nsv.sp) - ns_place(note[0], &nsv.sp) == 2 && ns_place(note[2], &nsv.sp) - ns_place(note[1], &nsv.sp) == 2, "in thirds");
    }
    cf_key_spell(0, CF_SC_MAJOR, &sp);
    CHECK(ns_place(60, &sp) == 28 && ns_place(59, &sp) == 27 && ns_place(48, &sp) == 21 && ns_place(77, &sp) == 38, "C4 between the staves");
    cs = was;
    cf_send_config();
    web_step(2500);
    CHECK(!cu_name_live, "quiet");
    for (n = -3; n <= 3; n++) {                  /* all the octaves: what is drawn stays in the picture (fb's edges) */
        cs.chord.octave = (int8_t)n;
        cf_send_config();
        web_keys(1u << root_key(n & 1 ? 2 : 9));
        web_step(500);
        CHECK(nsv.n && nsv.n == cf_sn.out.n && nsv.note[0] == cf_sn.out.note[0], "what sounds");
        web_keys(0);
        web_step(300);
    }
    cs = was;
    cf_send_config();
    web_step(2500);
    cx.how |= CX_NONOTES;
    web_keys(1u << root_key(2));
    web_step(1500);
    a = staff_seen();
    cx.how &= (uint8_t)~CX_NONOTES;
    web_step(60);
    b = staff_seen();
    CHECK(a != b, "NOTES On: the staves");
    shot("60-notes-home");
    web_keys(0);
    web_step(1500);
    cx.how |= CX_NONOTES;
    power();
    CHECK(!ns_on(), "Off is kept over a power-off");
    cx.how &= (uint8_t)~CX_NONOTES;
    web_step(900);
}
static void new_sounds(void)
{
    static const char *const S[] = {"FELT PIANO", "KALIMBA", "MUSIC BOX", "HARMONIUM", "SINGING BOWL", "BAMBOO"};
    double top, on, off;
    uint32_t i, was = cs.snd[0], bass = cs.snd[1];
    for (i = 0; i < sizeof S / sizeof S[0]; i++) {
        CHECK(cf_snd_find(CF_PART_CHORD, ENGI_VA, S[i]) && !strcmp(cf_snd[0].name, S[i]), "it is there");
        ui_snd_heard(CF_PART_CHORD);
        web_step(300);
        web_keys(1u << root_key(2));
        on = level(900, &top);
        web_keys(0);
        web_step(5000);
        off = level(300, &top);
        printf("SOUND %-13s %.6f, let go %.8f\n", S[i], on, off);
        CHECK(on > 1e-5 && off < on / 50.0, "heard, and gone when it is let go");
    }
    CHECK(cf_snd_find(CF_PART_BASS, ENGI_VA, "BOOM BASS") && cf_snd_index(CF_PART_BASS, cf_snd[1].engine, cf_snd[1].pos) + 1u == cf_snd_count(CF_PART_BASS),
          "the bass among the basses");
    cf_snd_load_index(CF_PART_CHORD, was);
    ui_snd_heard(CF_PART_CHORD);
    cf_snd_load_index(CF_PART_BASS, bass);
    ui_snd_heard(CF_PART_BASS);
}
/* the sounds in families: each once and in one of them, SELECT to the next family, PRESETS to the next sound, all round */
static void families(void)
{
    static const char *const FIRST[CF_NFAM] = {0, "FELT PIANO", "WARM PAD", "KALIMBA", "STRINGS", "SOFT LEAD", "DEEP SUB", 0};
    static const uint8_t N[2][CF_NFAM] = {{0, 12, 19, 12, 9, 3, 0, 2}, {0, 0, 0, 0, 0, 0, 12, 2}};
    uint32_t l, p, i, k, e, pos, f, seen, was[2] = {cs.snd[0], cs.snd[1]};
    char nm[13];
    for (l = 0; l < 3u; l++) {
        CHECK(cf_rows(l) == (l < 2u ? cf_snd_count(l) : cf_snd_count(0) + cf_snd_count(1) - 2u), "every sound has a place");
        for (p = l == 1u; p < (l ? 2u : 1u); p++)
            for (i = 0; i < cf_snd_count(p); i++) {
                for (k = seen = 0; k < cf_rows(l); k++) {
                    cf_row_at(l, k, &e, &pos);
                    seen += e == cf_lst.at[p][i].e && pos == cf_lst.at[p][i].pos;
                }
                CHECK(seen == 1u, "once in its row");
            }
    }
    for (p = 0; p < 2u; p++)
        for (f = 1; f < CF_NFAM; f++) {
            CHECK((uint32_t)(cf_lst.fam[p][f + 1u] - cf_lst.fam[p][f]) == N[p][f], CF_FAM[f]);
            if (FIRST[f] && N[p][f]) {
                cf_row_at(p, cf_lst.fam[p][f], &e, &pos);
                pool_name(e, pos, nm);
                CHECK(!strcmp(nm, FIRST[f]), FIRST[f]);
            }
        }
    CHECK(cf_snd_find(CF_PART_CHORD, ENGI_VA, "FELT PIANO"), "a piano");
    ui_snd_heard(CF_PART_CHORD);
    web_step(3000);
    turn(EMU_E_PRESETS, 1);
    CHECK(cu.pop == POP_SOUND && !strcmp(cf_snd[0].name, "PIANO"), "PRESETS: the next of its family");
    shot("60-family-keys");
    turn(EMU_E_SELECT, 1);
    CHECK(!strcmp(cf_snd[0].name, "WARM PAD") && cf_snd_pos(CF_PART_BASS) == was[1], "SELECT while the list is up: the next family; the bass stays");
    shot("60-family-pads");
    turn(EMU_E_SELECT, -1);
    CHECK(!strcmp(cf_snd[0].name, "FELT PIANO"), "and back to the first of the one before");
    turn(EMU_E_SELECT, 5);
    CHECK(cf_snd[0].kind == PK_INIT, "INIT is the last");
    shot("60-family-init");
    web_step(3000);
    CHECK(cu.pop == POP_NONE, "the list goes by itself");
    turn(EMU_E_SELECT, 1);
    CHECK(cu.pop == POP_SOUND && cf_snd_pos(CF_PART_BASS) != was[1], "SELECT with no list up: the bass's sound");
    turn(EMU_E_SELECT, 1);
    CHECK(cf_row_fam(1, cf_snd_row(CF_PART_BASS)) == CF_F_BASS, "one by one");
    shot("60-family-bass");
    for (i = 0; i < 12u; i++) {                  /* what each is for: inside the box */
        CHECK(fb_text_w(&CF_FONT_UI, CF_BASS_IS[i], 1) <= 192, CF_BASS_IS[i]);
    }
    cf_snd_load_index(CF_PART_CHORD, was[0]);
    ui_snd_heard(CF_PART_CHORD);
    cf_snd_load_index(CF_PART_BASS, was[1]);
    ui_snd_heard(CF_PART_BASS);
    web_step(3000);
}
/* EDIT is the notes, wherever it is pressed; pressed again it closes them where they were opened */
static void notes_anywhere(void)
{
    static const uint8_t B[5] = {EMU_B_HOME, EMU_B_ENV, EMU_B_LFO, EMU_B_GLO, EMU_B_ARP};
    uint32_t i;
    loops_in();
    two_bars();
    web_step(900);
    in_quiet();
    button(EMU_B_HOME);
    for (i = 0; i < sizeof B; i++) {
        web_step(900);
        if (i)
            button(B[i]);
        button(EMU_B_EDIT);
        web_step(100);
        CHECK(cu.scr == SCR_SQED && squ.pat == LOOP_A && squ.trk == SQ_CHORDS, "EDIT: the loop's notes");
        if (!i)
            shot("60-notes-anywhere");
        button(EMU_B_EDIT);
        web_step(100);
        CHECK(cu.scr == SCR_HOME, "EDIT again: HOME");
    }
    loops_out();
}
/* EDIT's page: LENGTH, MOVE, OCTAVE are the frame's, BARS the layer's. MOVE loses nothing; SELECT lets hear what it comes to */
static double heard(uint32_t ms)
{
    double e = 0;
    uint32_t i, k;
    for (i = 0; i < ms; i += 10) {
        web_step(10);
        for (k = 0; k < NVOICE; k++)
            e += trk[0].v[k].active && trk[0].v[k].gate;
    }
    return e;
}
static void track_page(void)
{
    static const uint8_t AT[4] = {0, 24, 48, 84};
    sq_pat_t *p = &sq_st.pat[LOOP_A], was;
    uint32_t i;
    int n;
    loops_in();
    two_bars();
    web_step(900);
    in_quiet();
    button(EMU_B_EDIT);
    web_step(1500);
    for (i = p->nev; i--;)
        sq_del(p, i);
    for (i = 0; i < 4; i++) {
        sq_ev_t e;
        memset(&e, 0, sizeof e);
        e.pos = AT[i];
        e.len = i == 0 ? 24 : i == 1 ? 12 : i == 2 ? 36 : 12;   /* (1 and 2 touch, 3 and 4 touch, 4 to the bar's end) */
        e.n = 3;
        e.note[0] = (uint8_t)(60 + i), e.note[1] = (uint8_t)(64 + i), e.note[2] = (uint8_t)(67 + i);
        e.root = (uint8_t)i;
        e.mask = 0x91;
        e.rootkey = 0xFF;
        e.algo_oct = 12;
        CHECK(sq_put(p, &e) >= 0, "a chord");
    }
    p->tb[0] = 1 | SQ_HAND;
    sq_touch();
    squ.bar = squ.step = 0;
    web_step(900);
    was = *p;
    CHECK(sq_steps(p, 0, 0) == 16u, "sixteen steps a bar");
    turn(EMU_E_SELECT, 8);
    CHECK(squ.step == 8 && heard(200) > 0, "SELECT to a chord: it is heard");
    web_step(600);
    CHECK(!gated() && !cf_sn.sq_on, ".. short");
    turn(EMU_E_SELECT, 1);
    CHECK(heard(200) == 0, "on along it: not again");
    turn(EMU_E_SELECT, -1);
    web_step(700);
    shot("76-track-page");
    turn(EMU_E_K2, 3);                           /* 3 to the right: 4 is in the way after five steps */
    n = sq_at(p, 0, 0, squ.step);
    CHECK(squ.step == 11 && n >= 0 && p->ev[n].pos == 66 && p->ev[n].len == 18, "MOVE: later, the end where the next begins");
    turn(EMU_E_K2, 9);
    n = sq_at(p, 0, 0, squ.step);
    CHECK(p->nev == 4 && p->ev[n].pos == 78 && p->ev[n].len == 6 && p->ev[n].note[0] == 62, "never into the next one");
    turn(EMU_E_K2, -5);
    CHECK(!memcmp(&p->ev[n], &was.ev[n], sizeof was.ev[n]), "and back: as it was");
    turn(EMU_E_K2, -30);
    n = sq_at(p, 0, 0, squ.step);
    CHECK(p->nev == 4 && p->ev[n].pos == 30 && p->ev[n].note[0] == 62, "to the left: one step after the one before");
    CHECK(p->ev[sq_at(p, 0, 0, 4)].len == 6 && p->ev[sq_at(p, 0, 0, 4)].note[0] == 61, ".. which it cuts, no more");
    held(EMU_B_REC, 1200);
    CHECK(!memcmp(p->ev, was.ev, 4 * sizeof was.ev[0]), "REC held: undone");
    turn(EMU_E_SELECT, 4 - squ.step);
    turn(EMU_E_K2, 2);                           /* 2, which 1 touches */
    CHECK(p->ev[sq_at(p, 0, 0, 0)].len == 36 && p->ev[sq_at(p, 0, 0, 6)].pos == 36, "chords that touch go on touching");
    turn(EMU_E_K2, -2);
    CHECK(p->ev[sq_at(p, 0, 0, 0)].len == 24, "both ways");
    turn(EMU_E_K3, 1);
    n = sq_at(p, 0, 0, squ.step);
    CHECK(p->ev[n].note[0] == 73 && p->ev[n].note[2] == 80 && p->ev[sq_at(p, 0, 0, 0)].note[0] == 60, "OCTAVE: this one alone");
    turn(EMU_E_K3, 9);
    CHECK(p->ev[n].note[2] <= 120, "as high as it goes");
    turn(EMU_E_K4, 1);
    CHECK(sq_tbars(p, 0) == 2u, "BARS");
    turn(EMU_E_SELECT, 16);
    CHECK(squ.bar == 1, "SELECT: on into the next bar");
    shot("77-track-bar-2");
    {
        cf_knob_t o;
        memset(&o, 0, sizeof o);
        ui_knob_info(1, &o);
        CHECK(o.dis, "nothing in the frame: nothing to move");
        was = *p;
        turn(EMU_E_K2, 2);
        CHECK(!memcmp(p->ev, was.ev, sizeof was.ev), ".. and nothing moves");
    }
    press(root_key(2), 200);
    web_step(100);
    n = sq_at(p, 0, 1, squ.step);
    CHECK(n >= 0 && p->ev[n].bar == 1, "a key: it lands there");
    button(EMU_B_PLAY);
    web_step(700);
    shot("78-track-plays");
    turn(EMU_E_SELECT, -1);
    button(EMU_B_PLAY);
    web_step(400);
    CHECK(!sqp_1.n && !gated(), "stopped: silent");
    button(EMU_B_EDIT);
    loops_out();
}
static void same_buttons(void)                   /* ENV and ARP: in a track what they are on the loop */
{
    static const uint8_t B[4] = {EMU_B_ENV, EMU_B_ARP, EMU_B_ENV, EMU_B_REC};
    sq_pat_t *p = &sq_st.pat[0], was;
    int i;
    loops_in();
    two_bars();
    web_step(900);
    in_quiet();
    CHECK(squ.trk == SQ_CHORDS && sq_count(p, SQ_CHORDS) == 2, "two chords in A");
    for (i = 0; i < (int)p->nev; i++)
        p->ev[i].pos = (uint8_t)(p->ev[i].pos + 6);
    p->ev[0].len = 30;
    sq_touch();
    web_step(900);
    was = *p;
    held(EMU_B_ENV, 700);
    CHECK(p->ev[0].pos % 12 == 0 && p->ev[1].pos % 12 == 0, "ENV held: tidied there too");
    held(EMU_B_ENV, 700);
    held(EMU_B_ENV, 700);
    CHECK(p->ev[0].pos == was.ev[0].pos && p->ev[1].pos == was.ev[1].pos, "round: as played");
    web_step(900);
    button(EMU_B_ARP);
    CHECK(!squ.pat && (p->arp & 1u << SQ_CHORDS), "ARP: the track's own");
    button(EMU_B_ARP);
    CHECK(!(p->arp & 1u << SQ_CHORDS), "off again");
    web_step(900);
    open_track();
    CHECK(cu.scr == SCR_SQED, "SEQ held, EDIT: the track opens");
    held(EMU_B_ENV, 700);
    CHECK(cu.scr == SCR_SQED && p->ev[0].pos % 12 == 0 && p->ev[1].pos % 12 == 0, "ENV held: tidied in it");
    button(EMU_B_ARP);
    CHECK(p->arp & 1u << SQ_CHORDS, "ARP in it");
    button(EMU_B_ARP);
    web_step(400);
    button(EMU_B_REC);
    web_step(100);
    was = sq_st.pat[0];
    button(EMU_B_ENV);
    CHECK(squ.pat == 0 && !memcmp(&was, &sq_st.pat[0], sizeof was) && squ_rec_on(), "a take in it: it waits");
    button(EMU_B_REC);
    web_step(300);
    button(EMU_B_SAVE);
    CHECK(cu.scr == SCR_SEQ, "SAVE: back");
    for (i = 0; i < 12 && squ.pat != SQ_SONGPG; i++)
        turn(EMU_E_SELECT, 1);
    CHECK(squ.pat == SQ_SONGPG, "the song");
    for (i = 0; i < (int)sizeof B; i++) {
        cu.pop = POP_NONE;
        button(B[i]);
        CHECK(cu.scr == SCR_SQ && cu.pop == POP_MSG, "nothing for them there: they say where they are");
    }
    shot("94-song-hint");
    button(EMU_B_HOME);
    loops_out();
}

static uint32_t bass_patch(void)                 /* the bass's sound, all of it, as one number */
{
    static uint8_t b[ENG_BLOB_MAX];
    memset(b, 0, sizeof b);
    if (cfk_deep(&trk[1]))
        cfk_deep(&trk[1])->blob_get(&trk[1], b);
    return cfs_fnv(b, sizeof b) ^ cfs_fnv(trk[1].p, sizeof trk[1].p) * 3u;
}
static void env_kept(const char *what)
{
    uint32_t h = bass_patch();
    int link = cs.env_link;
    power();
    CHECK(bass_patch() == h && cs.env_link == link, what);
}
static void envelopes(void)                      /* linked, parted: the bass's the same after a power-off */
{
    uint32_t h;
    int k;
    cf_snd_step(CF_PART_BASS, 0);
    cs.env_link = 1;
    cf_env_follow();
    button(EMU_B_ENV);
    h = bass_patch();
    turn(EMU_E_K2, 9);
    turn(EMU_E_K3, 6);
    CHECK(bass_patch() != h && cs.env_link, "the chords' SOFT and LONG: the bass follows");
    turn(EMU_E_K1, 5);
    turn(EMU_E_K4, 5);
    CHECK(cs.env_link && env_near(), "BRIGHT and WIDE: still together");
    env_kept("together: the bass as it was");
    button(EMU_B_LFO);
    turn(EMU_E_SELECT, 1);
    for (k = 0; k < 4; k++)
        turn(EMU_E_K1 + k, k & 1 ? 7 : -5);
    CHECK(!cs.env_link, "the bass's own knobs: parted");
    env_kept("the bass's own");
    button(EMU_B_ENV);
    h = bass_patch();
    turn(EMU_E_K3, 3);
    CHECK(bass_patch() == h, "the chords' no longer touch it");
    env_kept("parted, and kept");
    button(EMU_B_HOME);
    web_step(900);
    turn(EMU_E_SELECT, 1);
    CHECK(cs.env_link, "another bass: together again");
    env_kept("and kept");
    cf_snd_load_index(CF_PART_CHORD, cs.snd[0]);
    cf_snd_load_index(CF_PART_BASS, cs.snd[1]);
    button(EMU_B_HOME);
}

/* a chord button of your own: its name is a chord symbol, and every name there is stays on its key */
static void button_names(void)
{
    static const struct { uint8_t type, add; const char *is; } N[16] = {      /* (add: its place in CF_ADDS) */
        {CF_T_MAJ, 5, "9"}, {CF_T_MAJ, 10, "11"}, {CF_T_MAJ, 11, "13"}, {CF_T_MAJ, 18, "M\x11\x13"}, {CF_T_MAJ, 12, "7\x11\x11"},
        {CF_T_MAJ, 15, "7\x1B\x19"}, {CF_T_MIN, 2, "mM7"}, {CF_T_MIN, 11, "m\x11\x13"}, {CF_T_MIN, 5, "m7\x19"}, {CF_T_DIM, 1, "\xF8"},
        {CF_T_DIM, 17, "\xB0" "7"}, {CF_T_AUG, 1, "+7"}, {CF_T_SUS4, 5, "9s4"}, {CF_T_SUS4, 11, "13s"}, {CF_T_NONE, 0, "1"},
        {CF_T_POWER, 4, "5\x19"}};
    static uint16_t was[2][15][14];
    const cf_form_t keep = cs.chord.top[1];
    uint32_t i, t, a, s, x, y, over = 0, seen = 0;
    char l[8];
    for (i = 0; i < 16u; i++) {
        cf_form_t f = keep;
        f.type = N[i].type;
        f.add = CF_ADDS[N[i].add];
        cf_form_label(&f, l);
        CHECK(!strcmp(l, N[i].is), "its name");
    }
    for (t = 0; t < CF_NTYPES; t++)
        for (a = 0; a < CF_NADDS; a++) {
            cs.chord.top[1].type = (uint8_t)t;
            cs.chord.top[1].add = CF_ADDS[a];
            web_step(60);
            for (s = 0; s < 2u; s++) {           /* the keys at both sides of it */
                int kx, ky, kw, kh;
                key_box(s ? 5 : 1, &kx, &ky, &kw, &kh);
                for (y = 0; y < 15u; y++)
                    for (x = 0; x < 14u; x++) {
                        uint16_t v = emu_hal.lcd[(ky + (int)y) * 240 + kx + (int)x];
                        if (!seen)
                            was[s][y][x] = v;
                        over += was[s][y][x] != v;
                    }
            }
            seen = 1;
        }
    CHECK(!over, "the keys beside it are not written on");
    cs.chord.top[1] = keep;
    web_step(200);
}

static void memory_words(void)                   /* fills and copies: every place and length, nothing beside them touched */
{
    static uint8_t a[96], b[96], s[96];
    uint32_t d, q, n, i, wrong = 0;
    for (i = 0; i < sizeof s; i++)
        s[i] = (uint8_t)(i * 37u + 5u);
    for (d = 0; d < 8u; d++)
        for (n = 0; n < 70u; n++) {
            memset(a, 0xEE, sizeof a);
            memset(b, 0xEE, sizeof b);
            memset(b + d, 0x5A, n);
            wrong += fw_memset(a + d, 0x5A, n) != a + d || memcmp(a, b, sizeof a);
            for (q = 0; q < 8u; q++) {
                memset(a, 0xEE, sizeof a);
                memset(b, 0xEE, sizeof b);
                memcpy(b + d, s + q, n);
                wrong += fw_memcpy(a + d, s + q, n) != a + d || memcmp(a, b, sizeof a);
            }
        }
    CHECK(!wrong, "memset and memcpy, by words where they can");
    for (d = 0; d < 8u; d++)
        for (q = d + 1u; q < 20u; q++) {
            memcpy(a, s, sizeof a);
            memcpy(b, s, sizeof b);
            memmove(b + d, b + q, 70);
            fw_memcpy(a + d, a + q, 70);
            wrong += memcmp(a, b, sizeof a) != 0;
        }
    CHECK(!wrong, "a copy downwards over itself");
}
/* the live effects by themselves: a tone, or noise, through cf_live.c a block at a time */
static int32_t lvt_l[CTL], lvt_r[CTL], lvt_in[1 << 18], lvt_out[1 << 18];
static uint32_t lvt_n, lvt_ph;
static void lvt_go(uint32_t blocks, uint32_t hz, int amp)
{
    uint32_t i;
    for (; blocks; blocks--) {
        for (i = 0; i < CTL; i++, lvt_ph += (uint32_t)(((uint64_t)hz << 32) / FS))
            lvt_l[i] = lvt_r[i] = osc_sine(lvt_ph) * amp >> 15;
        for (i = 0; i < CTL; i++)
            lvt_in[(lvt_n + i) & 0x3FFFF] = lvt_l[i];
        lv_run(lvt_l, lvt_r, CTL);
        for (i = 0; i < CTL; i++)
            lvt_out[(lvt_n + i) & 0x3FFFF] = lvt_l[i];
        lvt_n += CTL;
    }
}
static int32_t lvt_step(uint32_t from)               /* the largest step from one sample to the next */
{
    int32_t top = 0, d;
    uint32_t i;
    for (i = from + 1u; i < lvt_n; i++) {
        d = lvt_out[i] - lvt_out[i - 1u];
        top = (d < 0 ? -d : d) > top ? (d < 0 ? -d : d) : top;
    }
    return top;
}
static int32_t lvt_loud(uint32_t from)               /* the mean of what comes out */
{
    int64_t sum = 0;
    uint32_t i;
    for (i = from; i < lvt_n; i++)
        sum += lvt_out[i] < 0 ? -lvt_out[i] : lvt_out[i];
    return (int32_t)(sum / (int32_t)(lvt_n - from));
}
static void live_sound(void)
{
    static const char *const T[9] = {"", "1/4", "1/8", "1/16", "1/32", "Back", "Slow", "Fast", "Stop"};
    static const char *const C[9] = {"", "Gate", "Chop", "Pump", "Dive", "Rise", "Phone", "Bits", "Cut"};
    char m[96];
    uint32_t e, i, k, from, was, bad, s;
    int32_t top, dry, wet;
    xf.d_live = 0;
    xf_bpm = 120;
    drb.grid = 0;
    lv_fade = 0;                                 /* (every effect ends at once here) */
    memset(xd_buf, 0, sizeof xd_buf);
    lvt_n = 0;
    lvt_go(200, 220, 12000);
    CHECK(!memcmp(lvt_in, lvt_out, 200u * CTL * 4u), "nothing held: the sound as it comes");
    for (e = 1; e <= 8u; e++) {
        uint32_t tempo;
        for (tempo = 0; tempo < 3u; tempo++) {
            xf_bpm = (uint16_t)(tempo == 0 ? 120 : tempo == 1 ? 63 : 240);
            lvt_n = 0;
            lvt_go(20, 220, 12000);
            lv_time = (uint8_t)e;
            lvt_go(3500, 220, 12000);
            top = lvt_step(0);
            snprintf(m, sizeof m, "%s at %d: no click (%d)", T[e], xf_bpm, (int)top);
            CHECK(top < 1100, m);
            if (e <= 4u) {
                s = FS * 60u / xf_bpm >> (e - 1u);
                while (s > XD_N - 512u)
                    s /= 2u;
                for (bad = 0, i = lvt_n - 40000u; i < lvt_n; i++)
                    bad += lvt_out[i] != lvt_out[i - s];
                snprintf(m, sizeof m, "%s at %d: the same slice again and again", T[e], xf_bpm);
                CHECK(!bad, m);
            }
            if (e == LV_STOP)
                CHECK(!lvt_loud(lvt_n - 2000u), "Stop: the tape stands still");
            was = lvt_n;
            lv_time = 0;
            lvt_go(40, 220, 12000);
            top = lvt_step(was - 32u);
            snprintf(m, sizeof m, "%s at %d: no click as it is let go (%d)", T[e], xf_bpm, (int)top);
            CHECK(top < 1100, m);
            for (bad = 0, i = was + 200u; i < lvt_n; i++)
                bad += lvt_out[i] != lvt_in[i];
            for (i = 0; i < XD_N; i++)
                bad += xd_buf[0][i] || xd_buf[1][i];
            snprintf(m, sizeof m, "%s: 5 ms later all is as it was, the delay's line clean", T[e]);
            CHECK(!bad && !lv.own && !lv.hush, m);
        }
    }
    xf_bpm = 120;
    /* the pitch: at half the speed an octave lower, at twice one higher (counted: how often it crosses the middle) */
    for (e = LV_SLOW; e <= LV_FAST; e++) {
        lvt_n = 0;
        lv_time = (uint8_t)e;
        lvt_go(3000, 440, 12000);
        for (k = 0, i = lvt_n - FS; i < lvt_n; i++)
            k += lvt_out[i] >= 0 && lvt_out[i - 1u] < 0;
        snprintf(m, sizeof m, "%s: 440 Hz sound as %u", T[e], (unsigned)k);
        CHECK(e == LV_SLOW ? k > 205 && k < 235 : k > 860 && k < 900, m);
        lv_time = 0;
        lvt_go(40, 220, 12000);
    }
    /* backwards: a rising tone falls */
    lvt_n = 0;
    lv_time = LV_BACK;
    for (i = 0; i < 1400u; i++)
        lvt_go(1, 200 + i, 12000);
    {
        uint32_t a = 0, b = 0, at = lvt_n - lv.s - (lv.s - lv.left) + 200u, half = lv.s / 2u - 200u;
        for (i = at; i < at + half; i++) {
            a += lvt_out[i] >= 0 && lvt_out[i - 1u] < 0;
            b += lvt_out[i + half] >= 0 && lvt_out[i + half - 1u] < 0;
        }
        snprintf(m, sizeof m, "Back: what rose falls (%u, then %u)", (unsigned)a, (unsigned)b);
        CHECK(a > b + 2u, m);
    }
    /* from one to the next without letting go */
    lv_time = 0;
    lvt_go(60, 220, 12000);
    lvt_n = 0;
    for (e = 0; e < 40u; e++) {
        lv_time = (uint8_t)(1u + e * 5u % 8u);
        lvt_go(20 + e * 37u % 300u, 220, 12000);
    }
    CHECK(lvt_step(1) < 1100, "from one to the next: no click");
    lvt_n = 0;
    lv_time = LV_L8;
    lvt_go(2000, 220, 12000);
    lv_time = LV_L32;
    from = lvt_n;
    lvt_go(700, 220, 12000);
    s = FS * 60u / 120u >> 3;
    for (bad = 0, i = lvt_n - 9000u; i < lvt_n; i++)
        bad += lvt_out[i] != lvt_out[i - s];
    CHECK(!bad && lvt_step(from) < 1100, "1/8, then 1/32: shorter, at once, the same sound");
    lv_time = 0;
    lvt_go(40, 220, 12000);
    /* on the beat: the slice that is repeated begins at a line of it */
    drb.grid = 1;
    lvt_n = 0;
    for (i = 0; i < 4000u; i++) {
        drb.g24 = 24u + i * CTL * 24u / (FS / 2u);
        lvt_go(1, 220, i * CTL % (FS / 4u) < CTL ? 20000 : 0);       /* (a stroke on every eighth, a block long) */
        if (i == 100u)
            lv_time = LV_L8;
    }
    for (bad = 0, k = 0, i = FS; i + CTL < lvt_n; i++)
        if (lvt_out[i] && i % (FS / 4u) >= CTL + 40u && i % (FS / 4u) < FS / 4u - 40u)
            bad++;
    CHECK(!bad && lvt_loud(FS) > 5, "on the beat: the strokes stay where they were");
    lv_time = 0;
    lvt_go(60, 220, 0);
    drb.grid = 0;
    lvt_go(2, 220, 0);

    for (e = 1; e <= 8u; e++) {
        lvt_n = 0;
        lvt_go(20, 220, 12000);
        lv_tone = (uint8_t)e;
        lvt_go(3000, 220, 12000);
        top = lvt_step(0);
        snprintf(m, sizeof m, "%s: no click (%d)", C[e], (int)top);
        CHECK(top < (e == LV_BITS ? 2600 : 1100), m);
        was = lvt_n;
        lv_tone = 0;
        lvt_go(40, 220, 12000);
        top = lvt_step(was);
        for (bad = 0, i = was + 200u; i < lvt_n; i++)
            bad += lvt_out[i] != lvt_in[i];
        snprintf(m, sizeof m, "%s: let go, all is as it was (%d)", C[e], (int)top);
        CHECK(!bad && top < 2600 && !lv.tone, m);
    }
    for (e = LV_GATE8; e <= LV_CUT; e++) {
        static const uint16_t HZ[3] = {80, 1240, 6000};
        for (k = 0; k < 3u; k++) {
            lvt_n = 0;
            lv_tone = (uint8_t)e;
            lvt_go(2200, HZ[k], 12000);
            was = lvt_n - FS / 2u;
            wet = lvt_loud(was);
            dry = 7639;
            snprintf(m, sizeof m, "%s: %u Hz at %d %%", C[e], (unsigned)HZ[k], (int)(wet * 100 / dry));
            CHECK(e == LV_CUT ? !wet : e <= LV_GATE16 ? wet > 4300 && wet < 5300 : e == LV_PUMP ? wet > 4000 && wet < 6600 :
                  e == LV_DIVE ? (k == 0 ? wet > 6000 : wet < 500) : e == LV_RISE ? (k == 2 ? wet > 6500 : k == 1 ? wet < 4500 : wet < 100) :
                  e == LV_PHONE ? (k == 1 ? wet > 6500 : wet < 1600) : wet > 6000, m);
            lv_tone = 0;
            lvt_go(40, 220, 12000);
        }
    }
    /* one of each at once */
    lv_time = LV_L16;
    lv_tone = LV_RISE;
    lvt_n = 0;
    lvt_go(3000, 220, 12000);
    CHECK(lvt_step(0) < 1100 && lvt_loud(lvt_n - 4000u) < 1000, "a loop that rises");
    lv_time = lv_tone = 0;
    lvt_go(60, 220, 0);
    CHECK(!lv.own && !lv.tone && !lvt_loud(lvt_n - 1000u), "and nothing is left of it");
}
static void stumbled_on(void)                    /* what people with a goal fell over */
{
    uint8_t own[sizeof drk.rsv];
    int i;
    char ch[8];
    memcpy(own, drk.rsv, sizeof own);
    memset(drk.rsv, 0, sizeof drk.rsv);
    /* ALGORITHM with nothing to do says GLO, and GLO goes there, over the drone too */
    drone_in();
    button(EMU_B_PLAY);
    web_step(500);
    if (!dru.on)
        button(EMU_B_PLAY);
    button(EMU_B_HOME);                          /* (there ALGORITHM is AUTO's) */
    web_step(900);
    turn(EMU_E_ALGO, 1);
    CHECK(cu.pop == POP_MSG, "it says so");
    button(EMU_B_GLO);
    CHECK(cu.scr == SCR_GLO && cu.page[SCR_GLO] == GLO_ALGO && dru.on, "GLO: its page at once");
    button(EMU_B_HOME);
    web_step(4000);
    hold_home();
    button(EMU_B_GLO);
    CHECK(cu.scr == SCR_DRONE && dru.help, "later GLO is the help again");
    button(EMU_B_GLO);
    /* PLAY on HOME stops the drone, and starts it again */
    button(EMU_B_HOME);
    web_step(900);
    CHECK(cu.scr == SCR_HOME && dru.on && !cs.chord.keys, "HOME, it rings on");
    button(EMU_B_PLAY);
    CHECK(!dru.on, "PLAY: off");
    web_step(1000);
    button(EMU_B_PLAY);
    CHECK(dru.on && !cf_sn.running, "PLAY: on again, no metronome");
    button(EMU_B_PLAY);
    web_step(12000);
    button(EMU_B_PLAY);
    CHECK(!dru.on && cf_sn.running, "long after: the metronome");
    button(EMU_B_PLAY);
    cu.page[SCR_GLO] = GLO_MIX;
    memcpy(drk.rsv, own, sizeof own);
    drone_out();
}
static void too_much(void)                       /* the sound needs the time: every other picture waits, the keys do not */
{
    int i, a, b;
    uint32_t q = felucca_dbg.cpu_q8;
    felucca_dbg.cpu_q8 = 100;
    a = (int)cu.frames;
    for (i = 0; i < 40; i++)
        felucca_dbg.cpu_q8 = 255, web_step(15);
    b = (int)cu.frames;
    CHECK(b - a >= 38, "the pictures are counted on");
    felucca_dbg.cpu_q8 = 255;
    web_keys(1u << 7);
    for (i = 0; i < 4; i++)
        felucca_dbg.cpu_q8 = 255, web_step(5);
    CHECK(cf_sn.out.sounding, "a key sounds at once");
    web_keys(0);
    felucca_dbg.cpu_q8 = q;
    web_step(500);
}
static void live_fades(void)                     /* FADE: let go, they glide home; then all is as it was */
{
    static const uint8_t F[3] = {1, 2, 8};
    char m[96];
    uint32_t e, k, i, was, bad, end;
    int32_t top;
    xf.d_live = 0;
    xf_bpm = 240;
    drb.grid = 0;
    memset(xd_buf, 0, sizeof xd_buf);
    for (k = 0; k < 3u; k++) {
        lv_fade = F[k];
        for (e = 1; e <= 16u; e++) {
            lv_time = lv_tone = 0;
            lvt_n = 0;
            lvt_go(20, 220, 12000);
            if (e <= 8u)
                lv_time = (uint8_t)e;
            else
                lv_tone = (uint8_t)(e - 8u);
            lvt_go(1500, 220, 12000);
            lv_time = lv_tone = 0;
            was = lvt_n;
            lvt_go(3200, 220, 12000);
            top = lvt_step(was - 32u);
            snprintf(m, sizeof m, "FADE %u, effect %u: no click as it goes (%d)", (unsigned)F[k], (unsigned)e, (int)top);
            CHECK(top < (e == 8u + LV_BITS ? 2600 : e == LV_STOP ? 1900 : e > 8u ? 1300 : 1100), m);   /* (the tape spins up, faster than it was) */
            for (bad = 0, end = 0, i = was; i < lvt_n; i++)
                if (lvt_out[i] != lvt_in[i])
                    end = i - was;
            for (i = 0; i < XD_N; i++)
                bad += xd_buf[0][i] || xd_buf[1][i];
            snprintf(m, sizeof m, "FADE %u, effect %u: all as it was after %u ms", (unsigned)F[k], (unsigned)e, (unsigned)(end * 1000u / FS));
            CHECK(!bad && end < lvt_n - was - 2000u && !lv.own && !lv.hush && !lv.tone, m);
            if (e == LV_STOP || e == 8u + LV_DIVE)
                printf("%s\n", m);
        }
    }
    lv_fade = 2;
    xf_bpm = 120;
}
#define LVK(slot) (1u << LVT_KEY[(slot) - 1])
static const uint8_t LVT_KEY[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static void live_hands(void)
{
    uint32_t t;
    double top;
    sq_pat_t *p = &sq_st.pat[LOOP_A];
    button(EMU_B_HOME);
    settle();
    web_buttons(1u << EMU_B_FX);
    web_step(60);
    CHECK(cu.scr == SCR_HOME && !lvu.up, "FX down: nothing yet");
    web_step(400);
    CHECK(lvu.up, "held on: the live effects' names");
    shot("95-live");
    web_keys(LVK(LV_L16));
    web_step(200);
    CHECK(lv_time == LV_L16 && !lv_tone && !cf_sn.out.n, "a lower key: its effect, and no note");
    shot("96-live-loop");
    web_keys(LVK(LV_L16) | LVK(8 + LV_RISE));
    web_step(200);
    CHECK(lv_time == LV_L16 && lv_tone == LV_RISE, "one of the other half with it");
    shot("97-live-both");
    web_keys(LVK(LV_L16) | LVK(8 + LV_RISE) | LVK(LV_L32));
    web_step(60);
    CHECK(lv_time == LV_L32, "another of its half: the last one");
    web_keys(LVK(LV_L16) | LVK(8 + LV_RISE));
    web_step(60);
    CHECK(lv_time == LV_L16, "that let go: the one still held");
    web_buttons(0);
    web_step(100);
    CHECK(cu.scr == SCR_HOME && !lvu.up && lv_time == LV_L16 && lv_tone == LV_RISE, "FX let go: back on HOME, the keys hold on");
    shot("98-live-on-home");
    web_keys(0);
    web_step(100);
    CHECK(!lv_time && !lv_tone && !lvu.mine && !cf_sn.out.n, "the keys let go: all as it was");
    web_step(300);
    press(12, 200);
    CHECK(cu.scr == SCR_HOME, "HOME");
    web_keys(1u << 12);
    web_step(100);
    CHECK(cf_sn.out.n, "the key plays again");
    web_keys(0);
    web_step(600);
    /* quick: FX and a key together, off again */
    web_buttons(1u << EMU_B_FX);
    web_keys(LVK(8 + LV_BITS));
    web_step(150);
    CHECK(lv_tone == LV_BITS && lvu.up, "both at once");
    web_keys(0);
    web_buttons(0);
    web_step(100);
    CHECK(cu.scr == SCR_HOME && !lv_tone, "and off: HOME");
    button(EMU_B_FX);
    CHECK(four.on && cu.scr == SCR_HOME, "tapped: the four");
    shot("99-fx-hint");
    button(EMU_B_FX);
    CHECK(!four.on, "again: away");
    /* over the drone */
    drone_in();
    web_step(3000);
    t = cu.scr;
    web_buttons(1u << EMU_B_FX);
    web_step(100);
    web_keys(LVK(8 + LV_CUT));
    web_step(400);
    CHECK(level(300, &top) < 0.0001, "Cut: the drone is silent");
    web_keys(0);
    web_step(100);
    CHECK(level(300, &top) > 0.0005, "let go: it sounds");
    web_buttons(0);
    web_step(100);
    CHECK(cu.scr == t, "FX let go: the drone's page");
    drone_out();
    /* LOOP: a tap is Tidy, held it is not */
    loops_in();
    two_bars();
    web_step(900);
    web_buttons(1u << EMU_B_FX);
    web_step(500);
    CHECK(cu.scr == SCR_SEQ && lvu.up, "on LOOP the same");
    t = lp_sum(p, SQ_CHORDS);
    web_buttons(0);
    web_step(100);
    CHECK(lp_sum(p, SQ_CHORDS) == t && !lvu.up, "looked at, let go: nothing is tidied");
    turn(EMU_E_ALGO, 3);
    hold_human(-1);
    CHECK(cx.flags & CX_TIDY && !cx.human, "HUMAN to the left of Off: every take is tidied");
    shot("99-human-tidy");
    hold_human(1);
    CHECK(!(cx.flags & CX_TIDY) && !cx.human, "Off");
    hold_human(1);
    CHECK(cx.human == 5, "5 %");
    hold_human(-1);
    CHECK(!cx.human && !(cx.flags & CX_TIDY), "Off again");
    loops_out();
}
static uint32_t lane_hits(uint32_t lane)
{
    uint32_t b, n = 0;
    for (b = 0; b < SQ_BARS; b++)
        n |= sq_st.pat[LOOP_A].hit[lane][b];
    return n;
}
static void drum_out(void)                       /* SEL held and a pad: that drum goes out of the loop, no other */
{
    uint32_t snare = 1, was, l, n;
    int t;
    drums_in();
    turn(EMU_E_K2, 1);                           /* (a ready rhythm) */
    web_step(1200);
    CHECK(lane_hits(0), "a rhythm");
    for (l = 1; l < SQ_NLANE; l++)
        if (lane_hits(l))
            snare = l;
    was = lane_hits(snare);
    web_buttons(1u << EMU_B_SEL);
    web_step(100);
    web_keys(1u << pad_key(0));
    web_step(100);
    web_keys(0);
    web_step(60);
    shot("99-drum-out");
    web_buttons(0);
    web_step(100);
    CHECK(!lane_hits(0) && lane_hits(snare) == was, "the kick is gone, the others stay");
    CHECK(!(sq_st.pat[LOOP_A].mute & 1u << SQ_DRUMS), "and the drums are not muted by it");
    web_step(900);
    web_buttons(1u << EMU_B_REC);
    web_step(1300);
    web_buttons(0);
    web_step(200);
    CHECK(lane_hits(0), "REC held: it is back");
    button(EMU_B_SEL);
    CHECK(sq_st.pat[LOOP_A].mute & 1u << SQ_DRUMS, "SEL alone: silent");
    button(EMU_B_SEL);
    CHECK(!(sq_st.pat[LOOP_A].mute & 1u << SQ_DRUMS), "and back");
    /* FX held: the lower keys are effects, the upper ones still the pads */
    web_buttons(1u << EMU_B_FX);
    web_step(50);
    n = sqp.lane_t[2];
    web_keys(1u << pad_key(2) | LVK(LV_L8));
    web_step(200);
    CHECK(lv_time == LV_L8 && sqp.lane_t[2] != n, "FX held: an effect below, a drum above");
    shot("99-live-drums");
    web_keys(0);
    web_buttons(0);
    web_step(200);
    CHECK(cu.scr == SCR_SEQ && !lv_time, "and LOOP again");
    /* tapped quickly a few times with a key: no Tidy by mistake */
    for (t = 0; t < 4; t++) {
        l = lp_sum(&sq_st.pat[LOOP_A], SQ_DRUMS);
        web_buttons(1u << EMU_B_FX);
        web_keys(LVK(LV_L16 + t % 2));
        web_step(40);
        web_buttons(0);
        web_step(30);
        web_keys(0);
        web_step(60);
        CHECK(lp_sum(&sq_st.pat[LOOP_A], SQ_DRUMS) == l && !lv_time, "a quick one: the effect alone");
    }
    loops_out();
}
static void help_one(const char *what)           /* GLO here: every line inside its panel, 8 px from the edge */
{
    char msg[48], name[32];
    int x, y, n = 0, bad = 0;
    cf_message("In the way");                    /* (a hint that has just come up does not lie on it) */
    button(EMU_B_GLO);
    web_step(300);
    for (y = Y_VIEW + 8; y < Y_VIEW + H_VIEW && fb[y * FB_W + 14] == FL_BG1; y++, n++)
        for (x = 223; x < 229; x++)
            bad += fb[y * FB_W + x] != FL_BG1;
    snprintf(name, sizeof name, "help-%s", what);
    shot(name);
    snprintf(msg, sizeof msg, "%s: its help, all of it (%d, %d)", what, n, bad);
    CHECK(n > 40 && !bad && cu.pop == POP_NONE, msg);
    button(EMU_B_GLO);
    web_step(100);
}
static void help_fits(void)
{
    static const char *const LAYER[] = {"loop-chords", "loop-bass", "loop-layer", "loop-drums", "loop-click"};
    static const char *const TRACK[] = {"sq-chords", "sq-bass", "sq-layer", "sq-drums"};
    int i;
    loops_in();
    for (i = 0; i < 5; i++) {
        help_one(lpu.click ? LAYER[4] : LAYER[squ.trk == SQ_DRUMS ? 3 : i]);
        turn(EMU_E_ALGO, 1);
    }
    CHECK(!lpu.click && squ.trk == SQ_CHORDS, "round again");
    for (i = 0; i < 4; i++) {
        open_track();
        CHECK(cu.scr == SCR_SQED, "a track");
        help_one(TRACK[squ.trk]);
        button(EMU_B_SAVE);
        turn(EMU_E_ALGO, 1);
    }
    for (i = 0; i < 12 && squ.pat != SQ_SONGPG; i++)
        turn(EMU_E_SELECT, 1);
    CHECK(squ.pat == SQ_SONGPG, "the song");
    help_one("song");
    loops_out();
    drone_in();
    help_one("drone");
    for (i = 0; i < 8 && !drn_pads(); i++)
        turn(EMU_E_SELECT, 1);
    help_one("drone-drums");
    drone_out();
}
/* ---------------------------------------------------- Custom Edition 10 --- */
static void one_way_home(void)                   /* the button that opened a screen closes it; SELECT goes through its pages */
{
    static const uint8_t B[9] = {EMU_B_SEL, EMU_B_ENV, EMU_B_LFO, EMU_B_LFO, EMU_B_GLO, EMU_B_ARP, EMU_B_SEQ, EMU_B_SAVE, EMU_B_SEL};
    uint32_t i, k, from, dark = 0, top;
    cf_chord_cfg_t c;
    for (i = 0; i < sizeof B; i++) {
        button(B[i]);
        CHECK(cu.scr != SCR_HOME, "it opens");
        from = cu.scr;
        turn(EMU_E_SELECT, 1);
        CHECK(cu.scr == from, "SELECT stays on it");
        button(EMU_B_FX);                        /* the four, the whole chain of effects and back */
        if (four.on) {
            from = cu.scr;
            turn(EMU_E_SELECT, 1);
            CHECK(cu.scr == SCR_FX, "FX, SELECT: the chain");
            button(EMU_B_FX);
            CHECK(cu.scr == from && !four.on, "FX: back where it was opened");
        }
        if (cu.scr == SCR_SAVE)
            button(EMU_B_HOME);
        else
            button(B[i]);
        CHECK(cu.scr == SCR_HOME, "and closes");
    }
    glo_to(GLO_MIX);
    turn(EMU_E_SELECT, 1);
    CHECK(tabs_up(), "the pages by name while SELECT turns");
    web_step(1600);
    CHECK(!tabs_up(), "a dot for each when it rests");
    button(EMU_B_GLO);
    loops_in();                                  /* SEQ opens on what plays, whatever it showed before */
    two_bars();
    for (i = 0; i < 3; i++)
        turn(EMU_E_SELECT, 1);
    k = squ.pat;
    button(EMU_B_HOME);
    cf_post(CFE_SEQ, 1, 0, 0);
    web_step(300);
    CHECK(k && cf_sn.sq_on && !cf_sn.sq_pat, "A plays, another was looked at");
    button(EMU_B_SEQ);
    CHECK(cu.scr == SCR_SEQ && !squ.pat, "SEQ: on A");
    cf_post(CFE_SEQ, 0, 0, 0);
    web_step(200);
    loops_out();
    button(EMU_B_SAVE);
    CHECK(pre_page(), "SAVE on HOME: the presets");
    web_step(900);
    c = cs.chord;
    for (k = 0; k < CF_NKEYS; k++) {
        cf_keycap_t o;
        memset(&o, 0, sizeof o);
        if (pre_slot((int)k) >= 0)
            continue;
        top = !pre_keycap((int)k, &o) || o.top[0] || o.style != KC_OFF;
        dark += top;
        press((int)k, 60);
    }
    CHECK(!dark && !memcmp(&c, &cs.chord, sizeof c) && !cf_sn.out.sounding && pre_page(), "the upper keys: empty, dark, and nothing on them");
    shot("100-presets-dark");
    button(EMU_B_HOME);
    button(EMU_B_ENV);
    button(EMU_B_SAVE);
    CHECK(cu.scr == SCR_SAVE && !pre_page() && cf_save_part() == CF_PART_CHORD, "SAVE on ENV: this sound");
    shot("100-save-sound");
    button(EMU_B_HOME);
    button(EMU_B_LFO);
    turn(EMU_E_SELECT, 1);
    shot("100-bass-sound");
    button(EMU_B_SAVE);
    CHECK(cu.scr == SCR_SAVE && cf_save_part() == CF_PART_BASS, "SAVE on LFO: the bass's");
    turn(EMU_E_SELECT, 1);
    CHECK(cu.scr == SCR_SAVE && cf_save_part() == CF_PART_BASS, "SELECT: still the bass's");
    button(EMU_B_HOME);
    web_step(300);
}
static void plain_knobs(void)                    /* BRIGHT, SOFT, LONG, WIDE: each does something to every sound, none kills it */
{
    uint32_t n = cf_snd_count(CF_PART_CHORD), i, dead = 0, was = cs.snd[0];
    int k, d;
    button(EMU_B_ENV);
    for (i = 0; i < n; i++)
        for (k = 0; k < 4; k++) {
            int at, up, down;
            cf_snd_load_index(CF_PART_CHORD, i);
            web_step(20);
            at = cfe_get(CF_PART_CHORD, (uint32_t)k);
            for (d = 0; d < 6; d++)
                cfe_turn_plain(CF_PART_CHORD, (uint32_t)k, 1);
            web_step(20);
            up = cfe_get(CF_PART_CHORD, (uint32_t)k);
            for (d = 0; d < 12; d++)
                cfe_turn_plain(CF_PART_CHORD, (uint32_t)k, -1);
            web_step(20);
            down = cfe_get(CF_PART_CHORD, (uint32_t)k);
            if (up < at || down > at || up == down) {
                printf("PLAIN %s knob %d: %d, up %d, down %d\n", cf_snd[0].name, k, at, up, down);
                dead++;
            }
        }
    CHECK(!dead, "every knob moves every sound");
    for (i = 0; i < n; i += n / 9u)              /* the far ends: still heard */
        for (k = 0; k < 8; k++) {
            double top, on;
            if (k == 5)                          /* (LONG, all the way down: a click, as it says) */
                continue;
            cf_snd_load_index(CF_PART_CHORD, i);
            web_step(60);
            for (d = 0; d < 40; d++)
                cfe_turn_plain(CF_PART_CHORD, (uint32_t)k / 2u, k & 1 ? -1 : 1);
            web_step(100);
            web_keys(1u << root_key(1));
            on = level(k / 2 == CFE_SOFT ? 1500 : 400, &top);
            web_keys(0);
            web_step(60);
            if (on < 4e-6 || top > 0.999)
                printf("PLAIN %s knob %d %s: %.7f, peak %.3f\n", cf_snd[0].name, k / 2, k & 1 ? "least" : "most", on, top);
            CHECK(on >= 4e-6 && top <= 0.999, "heard, and not over the top");
        }
    cf_snd_load_index(CF_PART_CHORD, was);
    ui_snd_heard(CF_PART_CHORD);
    button(EMU_B_HOME);
    web_step(1500);
}
static void mix_volume(void)                     /* GLO's first page, and ALGO's Volume */
{
    cf_set_t was = cs;
    uint8_t own[4], v = dru.v[DV_LEVEL];
    int k;
    memcpy(own, drk.rsv, sizeof own);
    cs.level_chord = cs.bass_level = cs.level_drums = 64;
    dru.v[DV_LEVEL] = 50;
    cf_send_config();
    glo_to(GLO_MIX);
    for (k = 0; k < 4; k++) {
        int a = mix_at(k), b = mix_at((k + 1) & 3);
        turn(EMU_E_K1 + k, 5);
        CHECK(mix_at(k) == a + 10 && mix_at((k + 1) & 3) == b, "one level, and only that");
        turn(EMU_E_K1 + k, 60);
        CHECK(mix_at(k) == 100, "to the top");
        turn(EMU_E_K1 + k, -60);
        CHECK(!mix_at(k), "and all the way down");
        turn(EMU_E_K1 + k, 25);
    }
    shot("101-mix");
    cs.level_chord = 100;
    cs.bass_level = 50;
    drk.rsv[0] = drk.rsv[1] = ALGO[AC_VOLUME].was;
    button(EMU_B_GLO);
    turn(EMU_E_ALGO, -10);
    CHECK(cs.level_chord < 90 && abs(cs.level_chord - 2 * cs.bass_level) <= 4, "Volume: the bass goes with the chords");
    shot("101-volume");
    turn(EMU_E_ALGO, -90);
    CHECK(!mix_at(0) && !mix_at(1), "all the way down");
    turn(EMU_E_ALGO, 20);
    CHECK(mix_at(0) == 40 && mix_at(1) == 40, "and up again, both");
    memcpy(drk.rsv, own, sizeof own);
    dru.v[DV_LEVEL] = v;
    cs = was;
    cf_send_config();
    web_step(1600);
}
static void heart_beats(void)                    /* the ready rhythm Heart: a stroke and a softer one, joined to what still rings */
{
    int i, l = 0, hits = 0, joined = 0;
    drum_lane_t *K = drum_kit[0];
    loops_in();
    turn(EMU_E_ALGO, 3);
    for (i = 0; i < 40; i++) {
        int k;
        turn(EMU_E_K2, 1);
        k = (int)lp_beat_at(sq_cur());
        if (k && !strcmp(DM_RHY[dm_nth(cs.beats, (uint32_t)k - 1u)].name, "Heart"))
            break;
    }
    CHECK(i < 40, "Heart");
    for (i = 0; i < (int)SQ_NLANE; i++)
        if (sq_cur()->hit[i][0] & SQ_HITS)
            hits++, l = i;
    CHECK(hits == 1 && sq_cur()->hit[l][0] == (9u | SQ_ACC(0)), "two strokes, the first the hard one");
    for (i = 0; i < 2500; i++) {
        web_step(1);
        for (l = 0; l < (int)DV_NLANE; l++)
            joined += K[l].pop != 0;
        while (web_avail() >= 64)
            web_render(64);
    }
    CHECK(joined > 0 && joined < 400, "what rang is let go of in a moment, not cut");
    loops_out();
}

static void outside(uint32_t st, uint32_t n, uint32_t source)   /* a note on (0x90) or off (0x80): 1 USB, 3 Bluetooth */
{
    uint32_t pkt = st >> 4 | st << 8 | n << 16 | (st == 0x90u ? 90u << 24 : 0u);
    if (source == 1u)
        while (!web_midi_in(pkt))                /* (no room: the computer waits, and sends it again) */
            web_step(1);
    else
        midi_enqueue(pkt, source);
}
static void midi_flood(void)                     /* more note-offs at once than there is room for: no key stays down */
{
    double top, on;
    int i, k;
    CHECK(cs.notes_in == CF_NI_KEYS, "a computer's notes press the keys");
    settle();
    for (k = 0; k < 3; k++) {
        outside(0x90, 64, k ? 1 : 3);
        outside(0x90, 71, k ? 1 : 3);
        web_step(300);
        on = level(200, &top);
        CHECK(on > 1e-7 && cu.xkeys == (1u << 11 | 1u << 18), "two keys down, from outside");
        if (k == 0) {
            for (i = 0; i < 128; i++)            /* Bluetooth: all in one go, more than the queue takes */
                outside(0x80, (uint32_t)i, 3);
        } else if (k == 1) {
            for (i = 0; i < 640; i++)            /* USB: as fast as it goes, a frame is drawn meanwhile */
                outside(0x80, (uint32_t)(127 - i % 128), 1);
        } else {                                 /* they never come: both OCT */
            web_buttons(1u << EMU_B_OCTUP | 1u << EMU_B_OCTDN);
            web_step(100);
            web_buttons(0);
        }
        web_step(200);
        CHECK(!cu.xkeys, k == 2 ? "both OCT: they are up" : "a flood of note-offs: they are up");
        settle();
        web_step(4000);
        press(11, 0);
        web_keys(1u << 11);
        web_step(200);
        CHECK(level(200, &top) > 1e-7, "and the key sounds under the finger");
        web_keys(0);
        web_step(1500);
    }
    outside(0x90, 60, 1);                        /* and after it all a note as always */
    web_step(200);
    CHECK(cu.xkeys == 1u << 7, "the next note is heard");
    outside(0x80, 60, 1);
    web_step(200);
    CHECK(!cu.xkeys, "and ends");
}
/* GLO > Reset: KNOB4 alone begins it, KNOB1 (once: five ready loops over A .. E) does nothing any more */
static void patterns_stay(void)
{
    uint32_t i, sum, bpm = cs.bpm;
    for (i = 0; i < 5u; i++) {                   /* A .. E, the player's own */
        sq_fresh(&sq_st.pat[i], 4);
        sq_st.pat[i].hit[i][0] = 0x1111u << i;
    }
    sq_touch();
    web_step(900);
    sum = cfs_fnv(&sq_st, SQ_DISK);
    glo_to(GLO_MORE);
    CHECK(cf_reset_page(), "GLO > More");
    shot("70-reset");
    turn(EMU_E_K1, -1);
    CHECK(!cfr.arm, "KNOB1: nothing");
    web_buttons(1u << EMU_B_SAVE);
    web_step(3400);
    web_buttons(0);
    web_step(100);
    CHECK(!cfr.fin && !cfr.go, "SAVE held then: it asks nothing");
    button(EMU_B_SAVE);
    web_step(400);
    turn(EMU_E_K4, 1);
    CHECK(cfr.arm == 1u, "KNOB4: the reset of everything, as ever");
    shot("70-reset-armed");
    button(EMU_B_SAVE);
    web_step(400);
    CHECK(!cfr.fin && !cfr.go, "SAVE tapped: nothing");
    turn(EMU_E_K4, -1);
    CHECK(!cfr.arm, "back at Keep");
    button(EMU_B_HOME);
    web_step(20000);
    CHECK(cs.bpm == bpm, "the tempo as it was");
    power();
    for (i = 0; i < 5u; i++)
        CHECK(sq_st.pat[i].hit[i][0] == 0x1111u << i, "A .. E are the player's, over a power-off too");
    CHECK(sum && !sq_has(5), "and F as empty as it was");
    loops_in();
    loops_out();
}
static void name_goes(void)                      /* HOME: the chord let go, its name is gone half a second later */
{
    static uint8_t a[240 * 40], b[240 * 40];     /* (the title's lines) */
    int i, x, d = 0;
    press(14, 400);
    web_step(700);
    for (i = 0; i < 2; i++) {
        uint8_t *q = i ? b : a;
        for (x = 0; x < 240 * 40; x++)
            q[x] = (uint8_t)fb[x + 240 * 12];
        if (!i)
            web_step(3000);
    }
    for (x = 0; x < 240 * 40; x++)
        d += a[x] != b[x];
    CHECK(d < 240 * 40 / 3, "nothing large left up there");
    shot("71-name-gone");
}
static void dusty_rests(void)                    /* Ember to the left: its crackle goes with what plays, all the way */
{
    double top;
    hand(CFX_H_EMBER, -12);
    press(14, 900);
    CHECK(level(300, &top) > 1e-4, "dusty: it is heard");
    web_step(9000);
    CHECK(level(1500, &top) < 2e-5 && top < 1e-4, "nothing plays: no crackle is left behind, nor the filters' rounding");
    CHECK(!cfw.was && !cfs_sounding(), "so it is silence to the store too");
    {                                            /* on a drone, all bass: thinner, but there, and never louder */
        double dry, dusty;
        hand(CFX_H_EMBER, 0);
        drone_in();
        web_step(3000);
        dry = level(4000, &top);
        hand(CFX_H_EMBER, -12);
        web_step(2500);
        dusty = level(4000, &top);
        printf("DUSTY drone %.6f, dusty %.6f\n", dry, dusty);
        CHECK(dusty < dry && dusty > dry / 5.0, "a dusty drone: not lost");
        hand(CFX_H_EMBER, 0);
        drone_out();
    }
}
/* ---- custom11: the one screen for loops and patterns */
static void rec_knob(int m)                      /* an empty loop's KNOB4: how a take begins */
{
    int i;
    for (i = 0; i < 2; i++)
        turn(EMU_E_K4, -1);
    CHECK(sq_rec_mode() == 0u, "KNOB4 left: a count-in");
    for (i = 0; i < m; i++)
        turn(EMU_E_K4, 1);
    CHECK(sq_rec_mode() == (uint32_t)m, "KNOB4: how a take begins");
}
static void take_first_note(void)                /* REC waits for the first note: no count-in, nothing late */
{
    const sq_pat_t *p = &sq_st.pat[LOOP_A];
    uint32_t t0;
    int i;
    loops_in();
    rec_knob(1);
    web_step(2500);
    button(EMU_B_REC);
    web_step(3000);
    CHECK(sqk.on && !sqk.rolled && cf_sn.sq_hold == 1u && !cf_sn.running, "REC: it waits, without a sound");
    shot("72-first-note");
    web_keys(1u << root_key(1));
    web_step(60);
    CHECK(sqk.rolled && !cf_sn.sq_hold, "the first note: it rolls");
    web_step(840);
    web_keys(0);
    web_step(1100);
    press(root_key(4), 900);
    web_step(900);
    button(EMU_B_REC);
    web_step(200);
    CHECK(!sqk.on && sq_len(p) == 2 && sq_count(p, SQ_CHORDS) == 2, "two bars");
    for (i = 0; i < p->nev; i++)
        CHECK(p->ev[i].bar == i && !p->ev[i].pos, "each on its bar line");
    CHECK(cs.bpm == 120, "the tempo is the one set");
    turn(EMU_E_ALGO, 1);
    t0 = cf_sn.sq_n;
    button(EMU_B_REC);
    web_step(100);
    CHECK(sqk.on == 2u && sqk.rolled && cf_sn.sq_n - t0 < 3u, "a layer over it: at once, as ever");
    web_step(300);
    held(EMU_B_REC, 1200);
    CHECK(!sqk.on && cf_sn.sq_on && !sq_count(p, SQ_BASS) && sq_count(p, SQ_CHORDS) == 2, "REC held: only that take goes");
    /* stopped before a note: nothing left behind */
    button(EMU_B_PLAY);
    turn(EMU_E_SELECT, 1);
    button(EMU_B_REC);
    web_step(500);
    CHECK(cf_sn.sq_hold == 1u, "it waits again");
    button(EMU_B_PLAY);
    web_step(200);
    CHECK(!sqk.on && !cf_sn.sq_on && !cf_sn.sq_hold && !sq_has(1), "PLAY: called off");
    turn(EMU_E_SELECT, 1);
    turn(EMU_E_ALGO, 2);
    CHECK(squ.trk == SQ_DRUMS && squ.pat == 2, "the drums of an empty one");
    button(EMU_B_REC);
    web_step(700);
    press(pad_key(0), 80);
    web_step(420);
    press(pad_key(1), 80);
    web_step(1000);
    button(EMU_B_REC);
    web_step(200);
    CHECK(sq_st.pat[2].hit[0][0] & 1u && sq_st.pat[2].hit[1][0] & (1u << 4), "drums: from the first stroke");
    cx.flags &= (uint8_t)~CX_REC1;
    loops_out();
}
static void take_free(void)                      /* played freely: the loop finds its tempo and its bars */
{
    static const struct { uint16_t ms; uint8_t n, bars; uint16_t lo, hi, set; } C[] = {
        {600, 8, 2, 98, 102, 100}, {600, 8, 2, 98, 102, 120}, {750, 4, 1, 78, 82, 90}, {430, 16, 4, 136, 142, 120}, {505, 8, 2, 120, 120, 120}};
    const sq_pat_t *p = &sq_st.pat[LOOP_A];
    uint32_t i, k, t0;
    for (i = 0; i < sizeof C / sizeof C[0]; i++) {
        loops_in();
        cs.bpm = C[i].set;
        cf_send_metro();
        cf_send_config();
        rec_knob(2);
        web_step(2500);
        button(EMU_B_REC);
        web_step(1500);
        CHECK(cf_sn.sq_hold == 2u && !cf_sn.running, "free: it waits");
        t0 = cf_now_ms;
        for (k = 0; k < C[i].n; k++) {
            web_keys(1u << root_key(1 + k % 5));
            web_step(C[i].ms - 200 - (cf_now_ms - t0 - k * C[i].ms));
            if (!k)
                CHECK(!cf_sn.running && sqp.free, "it runs, no click");
            web_keys(0);
            while (cf_now_ms - t0 < (k + 1u) * C[i].ms)
                web_step(5);
        }
        button(EMU_B_REC);
        web_step(100);
        printf("FREE %u x %u at %u: %u bars, %u BPM, %u chords, first at %u\n", (unsigned)C[i].n, C[i].ms, C[i].set, (unsigned)sq_len(p), cs.bpm,
               (unsigned)sq_count(p, SQ_CHORDS), p->ev[0].pos);
        CHECK(!sqk.on && cf_sn.sq_on && cf_sn.running, "REC on the 1: it goes round at once");
        CHECK(sq_len(p) == C[i].bars && cs.bpm >= C[i].lo && cs.bpm <= C[i].hi, "its bars, its tempo");
        CHECK(sq_count(p, SQ_CHORDS) == C[i].n, "every chord is there");
        for (k = 0; k < p->nev; k++)
            CHECK((p->ev[k].bar * SQ_U + p->ev[k].pos) % SQ_UB == 0u, "each on its beat");
        if (!i) {
            shot("73-free");
            web_step(3000);
            CHECK(cf_sn.sq_on && lp_plays(LOOP_A), "on and on");
        }
        cx.garden &= (uint8_t)~SQ_CG_FREE;
        cx.flags &= (uint8_t)~CX_REC1;
        loops_out();
    }
    loops_in();                                  /* forgotten: eight bars and it closes itself; PLAY: it is dropped */
    rec_knob(2);
    web_step(2500);
    button(EMU_B_REC);
    web_step(400);
    press(root_key(1), 500);
    web_step(25500);
    CHECK(!sqk.on && !cf_sn.sq_hold && cf_sn.sq_on && sq_count(p, SQ_CHORDS) == 1, "after 24 seconds it closes by itself");
    button(EMU_B_PLAY);
    turn(EMU_E_SELECT, 1);
    button(EMU_B_REC);
    web_step(400);
    press(root_key(1), 500);
    button(EMU_B_PLAY);
    web_step(200);
    CHECK(!sqk.on && !cf_sn.sq_on && !sq_has(1), "PLAY: a free take is dropped");
    power();
    CHECK(sq_rec_mode() == 2u, "the choice is kept over a power-off");
    cx.garden &= (uint8_t)~SQ_CG_FREE;
    cx.flags &= (uint8_t)~CX_REC1;
    loops_out();
}
static void steps_on_keys(void)                  /* SEQ held: the lower keys are the steps */
{
    sq_pat_t *p = &sq_st.pat[LOOP_A];
    uint32_t held_;
    int i;
    loops_in();
    press(root_key(3), 300);
    web_buttons(1u << EMU_B_SEQ);
    web_step(500);
    CHECK(squ.stp && cu.scr == SCR_SEQ, "SEQ held: the steps");
    for (i = 0; i < 4; i++)
        press(row_key(0, i * 4), 80);
    web_step(100);
    CHECK(sq_count(p, SQ_CHORDS) == 4 && sq_bar_mask(p, 0, 0, &held_) == 0x1111u, "four steps with the chord played last");
    shot("74-steps");
    press(row_key(0, 4), 80);
    web_step(60);
    CHECK(sq_bar_mask(p, 0, 0, &held_) == 0x1101u, "tapped again: it goes");
    web_keys(1u << row_key(0, 0));
    web_step(120);
    web_keys(1u << row_key(0, 0) | 1u << row_key(0, 5));
    web_step(120);
    web_keys(0);
    web_step(100);
    CHECK(sq_bar_mask(p, 0, 0, &held_) == 0x1101u && held_ == 0x3Eu, "the first held, a later one: it lasts to there");
    turn(EMU_E_K4, 1);
    CHECK(sq_tbars(p, 0) == 2u, "KNOB4: two bars");
    turn(EMU_E_SELECT, 1);
    CHECK(squ.bar == 1u && squ.pat == LOOP_A, "SELECT: the next bar, not the next loop");
    press(row_key(0, 2), 80);
    CHECK(sq_bar_mask(p, 0, 1, &held_) == 4u, "a step in it");
    turn(EMU_E_ALGO, 3);
    CHECK(squ.trk == SQ_DRUMS && squ.stp, "ALGORITHM: the drums' steps");
    press(row_key(1, 1), 60);
    press(row_key(0, 3), 60);
    CHECK(squ.lane == 1u && p->hit[1][squ.bar] & (1u << 3), "a drum above, its step below");
    web_buttons(0);
    web_step(200);
    CHECK(!squ.stp && cu.scr == SCR_SEQ, "let go: the loop");
    turn(EMU_E_ALGO, -3);
    i = sq_count(p, 0);
    press(row_key(0, 9), 80);
    CHECK(sq_count(p, 0) == i, "the keys play again, they write nothing");
    button(EMU_B_SEQ);
    web_step(200);
    CHECK(cu.scr == SCR_HOME, "SEQ tapped: HOME");
    loops_out();
}
static void rubbed_out(void)                     /* EDIT held: a key takes out what it plays */
{
    sq_pat_t *p = &sq_st.pat[LOOP_A];
    uint32_t i, was;
    loops_in();
    two_bars();
    turn(EMU_E_ALGO, 3);
    turn(EMU_E_K2, 3);
    web_step(200);
    in_quiet();
    was = sq_count(p, 0);
    for (i = 0; i < SQ_BARS && !p->hit[0][i]; i++)
        ;
    CHECK(was == 2u && i < SQ_BARS, "a loop with drums");
    web_buttons(1u << EMU_B_EDIT);
    web_step(100);
    press(pad_key(0), 80);
    for (i = 0; i < SQ_BARS; i++)
        CHECK(!p->hit[0][i], "quiet: the whole drum goes");
    CHECK(sq_drums(p), "the others stay");
    web_buttons(0);
    web_step(100);
    CHECK(cu.scr == SCR_SEQ, "let go: still the loop");
    held(EMU_B_REC, 1200);
    CHECK(p->hit[0][0] || p->hit[0][1], "REC held: it is back");
    turn(EMU_E_ALGO, -3);
    web_buttons(1u << EMU_B_EDIT);
    web_step(100);
    press((int)p->ev[0].rootkey, 80);
    web_buttons(0);
    web_step(100);
    CHECK(sq_count(p, 0) == 1 && cu.scr == SCR_SEQ, "a key: the chord it plays, no other");
    button(EMU_B_EDIT);
    web_step(200);
    CHECK(cu.scr == SCR_SQED, "EDIT tapped: the layer's notes");
    button(EMU_B_EDIT);
    web_step(200);
    CHECK(cu.scr == SCR_SEQ, "and back");
    loops_out();
}
static void volumes_held(void)                   /* GLO held: a knob a track */
{
    sq_pat_t *p = &sq_st.pat[LOOP_A];
    uint32_t lv[4], i;
    loops_in();
    two_bars();
    in_quiet();
    for (i = 0; i < 4u; i++)
        lv[i] = sq_level_in(LOOP_A, i);
    web_buttons(1u << EMU_B_GLO);
    web_step(500);
    CHECK(squ.mix, "GLO held: the volumes");
    turn(EMU_E_K1, -2);
    turn(EMU_E_K2, -3);
    turn(EMU_E_K3, -4);
    turn(EMU_E_K4, -5);
    shot("75-volumes");
    web_buttons(0);
    web_step(200);
    CHECK(!squ.mix && !squ.help && cu.scr == SCR_SEQ, "let go: the loop, no help");
    for (i = 0; i < 4u; i++)
        CHECK(sq_level_in(LOOP_A, i) < lv[i], "each knob its own track");
    CHECK(sq_level_in(LOOP_A, 3) < sq_level_in(LOOP_A, 0) && sq_count(p, 0) == 2, "and nothing else");
    lv[2] = sq_level_in(LOOP_A, 2);
    power();
    CHECK(sq_level_in(LOOP_A, 2) == lv[2], "kept over a power-off");
    loops_out();
}
static void on_to_the_next(void)                 /* ALGORITHM in a take: it goes on in the next track */
{
    sq_pat_t *p = &sq_st.pat[LOOP_A];
    uint32_t i;
    loops_in();
    roll();
    turn(EMU_E_ALGO, 1);
    CHECK(sqk.on == 1u && sqk.trk == 0u, "a loop's first, nothing played yet: it stays");
    press(root_key(2), 900);
    web_step(600);
    turn(EMU_E_ALGO, 1);
    web_step(60);
    CHECK(sqk.on == 2u && sqk.trk == SQ_BASS && squ.trk == SQ_BASS && cf_sn.sq_on && sq_count(p, 0) == 1, "ALGORITHM: the next layer is recorded, the first goes round");
    CHECK(sq_len(p) == 1, "it is one bar long");
    at_bar();
    press(root_key(4), 500);
    turn(EMU_E_ALGO, 2);
    web_step(100);
    CHECK(sqk.on == 2u && sqk.trk == SQ_DRUMS && sq_count(p, SQ_BASS) == 1 && !sq_count(p, SQ_LAYER), "two on: the drums, the bass kept");
    at_bar();
    press(pad_key(0), 80);
    web_step(100);
    button(EMU_B_REC);
    web_step(200);
    CHECK(!sqk.on && cf_sn.sq_on && sq_drums(p) && sq_count(p, 0) == 1 && sq_count(p, SQ_BASS) == 1 && cu.scr == SCR_SEQ, "REC ends the last one");
    for (i = 0; i < SQ_NTRK; i++)
        CHECK(sq_tbars(p, i) == 1u, "all of them one bar");
    loops_out();
}
static void own_bars(void)                       /* a layer's BARS, set by hand: what is recorded later keeps them */
{
    sq_pat_t *p = &sq_st.pat[LOOP_A];
    static sq_pat_t was;
    uint32_t i, n;
    loops_in();
    two_bars();
    in_quiet();
    turn(EMU_E_K4, 2);
    CHECK(sq_tbars(p, SQ_CHORDS) == 4u && (p->tb[SQ_CHORDS] & SQ_HAND), "the chords: four bars");
    turn(EMU_E_ALGO, 1);
    turn(EMU_E_K4, -9);
    CHECK(squ.trk == SQ_BASS && sq_tbars(p, SQ_BASS) == 1u, "the second layer: one, before anything is in it");
    button(EMU_B_REC);
    web_step(200);
    at_bar();
    press(root_key(1), 200);
    at_bar();
    at_bar();
    press(root_key(3), 200);
    at_bar();
    button(EMU_B_REC);
    web_step(300);
    n = sq_count(p, SQ_BASS);
    CHECK(n && sq_tbars(p, SQ_BASS) == 1u && sq_tbars(p, SQ_CHORDS) == 4u, "a take over four bars: still its one, the chords their four");
    for (i = 0; i < p->nev; i++)
        CHECK(p->ev[i].trk != SQ_BASS || p->ev[i].bar == 0, "all of it in the bar that plays");
    button(EMU_B_REC);
    web_step(200);
    at_bar();
    web_step(700);
    press(root_key(5), 200);
    at_bar();
    button(EMU_B_REC);
    web_step(300);
    CHECK(sq_tbars(p, SQ_BASS) == 1u && sq_count(p, SQ_BASS) >= n, "once more over it: the same");
    /* the drums: BARS too, HUMAN while SEQ is held */
    turn(EMU_E_ALGO, 1);
    turn(EMU_E_ALGO, 1);
    CHECK(squ.trk == SQ_DRUMS, "the drums");
    turn(EMU_E_K2, 3);
    web_step(300);
    turn(EMU_E_K4, -9);
    CHECK(sq_tbars(p, SQ_DRUMS) == 1u && !cx.human, "KNOB 4: their bars");
    turn(EMU_E_K4, 1);
    CHECK(sq_tbars(p, SQ_DRUMS) == 2u, "two");
    shot("76-loop-bars-drums");
    web_buttons(1u << EMU_B_SEQ);
    web_step(500);
    turn(EMU_E_K4, 4);
    CHECK(cx.human == 20 && sq_tbars(p, SQ_DRUMS) == 2u, "SEQ held: HUMAN");
    shot("76-loop-human");
    turn(EMU_E_K4, -4);
    web_buttons(0);
    web_step(200);
    CHECK(!cx.human && cu.scr == SCR_SEQ, "off, and still here");
    button(EMU_B_PLAY);
    for (i = 0; i < 30 && (sq_dirty || i < 4); i++)
        web_step(1000);
    was = *p;
    power();
    CHECK(!memcmp(was.tb, sq_st.pat[LOOP_A].tb, sizeof was.tb), "power on: each its own bars");
    loops_out();
}
static void home_held(void)                      /* HOME held on any screen: Keys or chords, and it stays; tapped: HOME */
{
    static const uint8_t B[7] = {EMU_B_SEL, EMU_B_ENV, EMU_B_LFO, EMU_B_EDIT, EMU_B_GLO, EMU_B_ARP, EMU_B_SEQ};
    uint32_t i;
    int scr;
    CHECK(!cs.chord.keys, "chords first");
    for (i = 0; i < sizeof B; i++) {
        button(B[i]);
        web_step(300);
        scr = cu.scr;
        web_buttons(1u << EMU_B_HOME);
        web_step(400);
        CHECK(cu.scr == scr && !cs.chord.keys, "down: nothing yet");
        web_step(500);
        CHECK(cu.scr == scr && cs.chord.keys && cu.pop == POP_ALGO, "held: Keys, the screen stays");
        if (B[i] == EMU_B_ENV)
            shot("98-home-held");
        web_step(1500);
        CHECK(cs.chord.keys, "held on: once only");
        web_buttons(0);
        web_step(200);
        CHECK(cu.scr == scr, "let go: still there");
        press(14, 150);
        held(EMU_B_HOME, 900);
        CHECK(cu.scr == scr && !cs.chord.keys && !cf_sn.out.sounding, "again: chords, nothing hangs");
        button(EMU_B_HOME);
        CHECK(cu.scr == SCR_HOME && !cs.chord.keys, "tapped: HOME, nothing switched");
        web_step(900);
    }
    held(EMU_B_HOME, 900);
    CHECK(cu.scr == SCR_DRONE, "on HOME: the drone");
    held(EMU_B_HOME, 900);
    CHECK(cu.scr == SCR_HOME && !cs.chord.keys, "there: HOME");
    web_step(900);
    /* the finder open, in both */
    button(EMU_B_SEL);
    turn(EMU_E_SELECT, 1);
    CHECK(fnd.on, "the finder");
    held(EMU_B_HOME, 900);
    CHECK(cu.scr == SCR_SEL && !fnd.on && cs.chord.keys == 1, "HOME held in it: Keys, their chord keys to edit");
    held(EMU_B_HOME, 900);
    CHECK(cu.scr == SCR_SEL && !fnd.on && !cs.chord.keys, "and back");
    button(EMU_B_HOME);
    web_step(900);
}
static void loop_moves_in(void)                  /* custom10's own loop gets a letter; its patterns stay what they were */
{
    static sq_pat_t old, a;
    static struct { uint8_t b[CFPS_MAX_SIZE]; } r;
    cf_snd_t m;
    uint32_t e, pos, i, c;
    int full;
    loops_in();
    two_bars();
    in_quiet();
    old = sq_st.pat[LOOP_A];
    old.steps[SQ_DRUMS][SQ_BARS - 1u] = SQ_KDEF;   /* (as custom10 kept it) */
    for (full = 0; full < 2; full++) {
        loops_out();
        loops_in();
        for (i = 0; i < (full ? SQ_NPAT : 5u); i++) {   /* patterns, of the sequencer's kind */
            sq_fresh(&sq_st.pat[i], 2);
            sq_st.pat[i].hit[i][0] = 0x1111u;
            CHECK(!sq_lp(i), "a pattern as ever");
        }
        a = sq_st.pat[2];
        sq_touch();
        web_step(9000);
        st_async_drain();
        cf_snd_at(0, 7, &e, &pos);
        cf_snd_meta(e, pos, &m);
        memset(&r, 0, sizeof r);                 /* custom10's record of sounds: eleven rows */
        cfps_check();
        memcpy(&r, &cfps, __builtin_offsetof(cfps_rec_t, r));
        r.b[4] = CFPS_MAX_NPAT;
        for (i = 0; i < 3u; i++)
            cfps_ref_of((cf_sref_t *)(void *)(r.b + __builtin_offsetof(cfps_rec_t, r) + (SQ_NPAT * 3u + i) * sizeof(cf_sref_t)), &m);
        c = cfs_fnv(&r, sizeof r - 4u);
        memcpy(r.b + sizeof r - 4u, &c, 4);
        CHECK(st_put(OBJ_CFPSND, &r, sizeof r, 0) == 0 && st_save(OBJ_CFFREE, &old, sizeof old) >= 0, "custom10's flash");
        cfps_saved = cfps_seen = cfps_check();
        was_resume = CF_RESUME_ON | SQ_NPAT;     /* (PLAY on HOME plays it) */
        power();
        was_resume = 0;
        if (full) {
            CHECK(sq_moved != 5u || !lp_plays(5), "no letter free");
            for (i = 0; i < SQ_NPAT; i++)
                CHECK(sq_st.pat[i].hit[i][0] == 0x1111u, "nothing written over");
            CHECK(st_load(OBJ_CFFREE, &sq_save_view, sizeof old) == (int)sizeof old && sq_save_view.chunk[0], "the loop waits where it was");
            shot("76-no-letter");
            break;
        }
        CHECK(sq_has(5) && sq_lp(5) && sq_st.pat[5].nev == old.nev && sq_len(&sq_st.pat[5]) == 2, "the old loop is in F");
        CHECK(!memcmp(&a, &sq_st.pat[2], sizeof a) && !sq_lp(2), "the patterns the same");
        CHECK(cfps.r[5][0].own == 1u && !strcmp(sq_snd_name(5, 0), m.name), "in the sound it had");
        CHECK(sqk.last == 5u, "PLAY on HOME plays it still");
        shot("76-a-letter");
        power();
        CHECK(sq_has(5) && !sq_has(6) && !strcmp(sq_snd_name(5, 0), m.name), "once, and kept");
    }
    memset(&old, 0, sizeof old);
    (void)st_save(OBJ_CFFREE, &old, sizeof old);
    loops_out();
}
/* a bass that goes from note to note: no knock where one ends and the next begins (it sounded like a drum on every chord).
 * What a pure low tone lets out over 500 Hz, the loudest in ms milliseconds; *lev: the tone itself */
static double knock(int ms, double *lev)
{
    static double h[4];
    double top = 0;
    int k, i;
    *lev = 0;
    for (k = 0; k < ms; k++) {
        web_step(1);
        while (web_avail() >= 32) {
            web_render(32);
            for (i = 0; i < 32; i++) {
                double v = (web_out_l()[i] + web_out_r()[i]) / 2, y = v;
                int q;
                for (q = 0; q < 4; q++) {
                    h[q] += (y - h[q]) * 0.069;
                    y -= h[q];
                }
                top = fabs(y) > top ? fabs(y) : top;
                *lev = fabs(v) > *lev ? fabs(v) : *lev;
            }
        }
    }
    return top;
}
static void bass_soft(void)
{
    static const uint8_t ROOT[6] = {9, 12, 7, 12, 9, 7};
    cf_set_t was = cs;
    int8_t hands[CFX_H_N];
    double lev, k, worst = 0, rest, least = 1;
    int i;
    memcpy(hands, cfx_amt, sizeof hands);
    memset(cfx_amt, 0, sizeof cfx_amt);
    button(EMU_B_HOME);
    CHECK(cf_snd_find(CF_PART_BASS, ENGI_VA, "DEEP SUB"), "DEEP SUB");
    ui_snd_heard(CF_PART_BASS);
    cs.level_chord = 0;
    cs.bass_on = 1;
    cs.bass_level = 100;
    cs.chord.keys = 0;
    cs.fx.on = 0;
    cf_fx_apply(&cs.fx);
    cf_send_config();
    web_step(1500);
    web_keys(1u << 7 | 1u << 3);
    knock(500, &lev);
    rest = knock(300, &lev);
    CHECK(lev > 0.05, "the bass by itself");
    for (i = 0; i < 6; i++) {
        web_keys(1u << ROOT[i] | 1u << 3);
        k = knock(120, &lev);
        worst = k > worst ? k : worst;
        knock(200, &lev);
        least = lev < least ? lev : least;
    }
    printf("BASS: held %.4f, from note to note %.4f, level %.2f\n", rest, worst, least);
    CHECK(least > 0.05, "every note is there");
    CHECK(worst < 0.008, "and none knocks");
    web_keys(0);
    web_step(1500);
    memcpy(cfx_amt, hands, sizeof hands);
    cs = was;
    cf_fx_apply(&cs.fx);
    cf_send_config();
    web_step(600);
}
static void (*const PART[])(void) = {
    drone_calm, drone_garden, drone_wild, drone_sings_a, drone_sings_b, drone_sings_c, drone_looks_a, drone_looks_b,
    drone_garden_looks, drone_scenes, drone_knobs, drone_dice, drone_wanders, drone_first, drone_orbits, drone_beats,
    drone_keys, drone_theory, drone_home, drone_ways, keys_mode, bloom, together, which_chord, echo_in_time, stumbles,
    algo_choices, records, lock_on_hold, controls_page, looks, drums_kept_turning, round_and_round, chord_names, arp_phrases, kept,
    breath_and_tide, drone_breathes, drone_pulses, drone_auto_calm, drone_manual, drone_auto_free, drone_auto_wild,
    home_breathes, loop_first, loop_sounds, loop_tools, loop_rhythms, loop_click, loop_over_drone, loop_feel, next_chords, many_voices,
    remembers, presets, presets_live, presets_ready, presets_backed_up,
    garden_page, night_falls, golden, skies, frog, sill_full, pads_roll, tap_tempo, new_sounds, families, notes_anywhere, track_page, drone_dials, drone_plans, notes_written, drone_sleep,
    same_buttons, envelopes, memory_words, live_sound, live_fades, stumbled_on, too_much, live_hands, drum_out, help_fits, midi_flood, button_names,
    drone_rosette, drone_sky, drone_blooms, home_blooms, patterns_stay, name_goes, loop_layers, dusty_rests,
    one_way_home, plain_knobs, mix_volume, heart_beats,
    take_first_note, take_free, steps_on_keys, rubbed_out, volumes_held, on_to_the_next, own_bars, loop_moves_in, old_numbers, home_held, bass_soft};
#define NPART ((int)(sizeof PART / sizeof PART[0]))
#ifndef CF_NO_MAIN
int main(int argc, char **argv)
{
    int i, only = argc > 2 ? atoi(argv[2]) : 0;
    out_dir = argc > 1 ? argv[1] : 0;
    if (argc > 2 && !strcmp(argv[2], "parts")) {  /* (how many there are: each can be run by itself, several at a time) */
        printf("%d\n", NPART);
        return 0;
    }
    web_boot();
    web_step(1250);
    if (only < 2)
        shot("10-splash");
    web_step(1500);
    CHECK(cu.scr == SCR_HOME, "HOME after the splash");
    for (i = 0; i < NPART; i++)
        if (!only || only == i + 1)
            PART[i]();
    printf("CUSTOM EDITION checks=%u failures=%u\n", checks, failed);
    return failed ? 1 : 0;
}
#endif
