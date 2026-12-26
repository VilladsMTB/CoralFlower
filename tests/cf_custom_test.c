/* SPDX-License-Identifier: GPL-3.0-only */
/* CoralFlower Custom Edition: Keys on HOME, BLOOM on ALGORITHM, Lock on HOLD's key and GLO > Layout, the kept USB choice, the themes
 * and the backdrops, through the real UI on the simulated panel.
 * cc -std=gnu11 -O1 -g -w -fsanitize=address,undefined -DEMU_WEB -Itools/emu/web/compat -Ibuild/gen -Ifirmware/src
 *    tests/cf_custom_test.c -o build/host/cf_custom_test -lm
 * cf_custom_test DIR: the screens go to DIR as .ppm (tests/cf_custom_sheet.py puts them on one page) */
#include "../tools/emu/web/emu_web.c"
#include <stdio.h>

static unsigned checks, failed;
#define CHECK(c, m) do { checks++; if (!(c)) { failed++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, m); } } while (0)
static const char *out_dir;

static void shot(const char *name)
{
    char path[512];
    FILE *f;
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
    CHECK(cfp_ped.n == CFP_PED && gated() <= (int)CFP_PED, "a run over all the keys: the last eight");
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

static void keys_mode(void)
{
    int k, last = -1;
    CHECK(!cs.chord.keys && cs.chord.algo == CF_ALG_TOP_LOCK, "a new unit plays chords, Top with Lock");
    button(EMU_B_HOME);
    CHECK(cs.chord.keys && cu.pop == POP_ALGO, "HOME on HOME: Keys, said on the screen");
    shot("20-keys-popup");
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
    button(EMU_B_SEL);
    CHECK(cu.scr == SCR_SEL && fnd.on && cs.chord.keys == 1, "SEL in Keys: which chord is it?, no button to edit");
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

static void bloom(void)
{
    cf_fx_t was = cs.fx;
    int i, e, bad = 0;
    CHECK(!memcmp(&cfx_set, &cs.fx, sizeof was), "BLOOM in the middle: the player's own effects");
    web_keys(1u << 11);
    turn(EMU_E_ALGO, 6);
    turn(EMU_E_ALGO, 20);
    CHECK(cfx_amt[0] == CFX_BLOOM_MAX && !cfx_amt[1] && !cfx_amt[2] && cu.pop == POP_BLOOM, "right to the end");
    CHECK(cfx_set.v[CFX_REVERB][2] == 85 && (cfx_set.on >> CFX_CHORUS & 1u) && (cfx_set.on >> CFX_REVERB & 1u), "open: a big room");
    web_step(400);
    shot("24-bloom-open");
    turn(EMU_E_ALGO, -20);
    CHECK(cfx_amt[0] == 0 && !memcmp(&cfx_set, &cs.fx, sizeof was), "a fast turn back rests in the middle");
    turn(EMU_E_ALGO, -20);
    CHECK(cfx_amt[0] == -CFX_BLOOM_MAX && cfx_set.v[CFX_FILTER][1] < 30 && (cfx_set.on & 1u), "left: closed");
    web_step(400);
    shot("25-bloom-closed");
    web_keys(0);
    turn(EMU_E_ALGO, 20);
    CHECK(!memcmp(&was, &cs.fx, sizeof was), "the settings were never touched");
    for (i = 0; i < 25 * 25 * 25; i++) {         /* every place of the three together */
        cfx_amt[0] = (int8_t)(i % 25 - 12);
        cfx_amt[1] = (int8_t)(i / 25 % 25 - 12);
        cfx_amt[2] = (int8_t)(i / 625 - 12);
        cf_fx_apply(&cs.fx);
        for (e = 0; e < CFX_N; e++)
            bad += cfx_set.v[e][0] > 100 || cfx_set.v[e][1] > 100 || cfx_set.v[e][2] > 100;
        bad += cfx_set.v[CFX_FILTER][1] > 99;
    }
    CHECK(!bad, "values in range");
    memset(cfx_amt, 0, sizeof cfx_amt);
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
static void together(void)                       /* the panel: ALGORITHM turns, OCT- and OCT+ pick which, All is all three */
{
    cf_fx_t was = cs.fx;
    cf_chord_cfg_t c = cs.chord;
    double top, dry, wet;
    int i;
    web_keys(1u << 11);
    level(400, &top);
    dry = level(1500, &top);
    turn(EMU_E_ALGO, 4);
    button(EMU_B_OCTUP);
    turn(EMU_E_ALGO, 7);
    button(EMU_B_OCTUP);
    turn(EMU_E_ALGO, -5);
    CHECK(ui_hand() == CFX_H_ECHO && cfx_amt[0] == 4 && cfx_amt[1] == 7 && cfx_amt[2] == -5, "one after another, all kept");
    CHECK((cfx_set.on >> CFX_REVERB & 1u) && (cfx_set.on >> CFX_PHASER & 1u) && cfx_div == 2, "all three are heard");
    web_step(300);
    shot("28-fx-together");
    button(EMU_B_OCTUP);
    turn(EMU_E_ALGO, 3);
    CHECK(ui_hand() == UH_ALL && cfx_amt[0] == 7 && cfx_amt[1] == 10 && cfx_amt[2] == -2, "All moves all three");
    turn(EMU_E_ALGO, 20);
    CHECK(cfx_amt[0] == 12 && cfx_amt[1] == 12 && !cfx_amt[2], "each stops at its end or in its middle");
    turn(EMU_E_ALGO, 20);
    web_step(300);
    shot("29-fx-all");
    CHECK(!memcmp(&c, &cs.chord, sizeof c), "no octave and no key was moved");
    level(1500, &top);
    wet = level(2500, &top);
    printf("ALL right: peak %.3f, power %.2f of the dry sound (%.5f)\n", top, dry > 0 ? wet / dry : 0, dry);
    CHECK(dry > 0 && wet > dry / 16 && wet < dry * 9 && top < 1.0, "loud enough, never clipped");
    CHECK(cu.pop == POP_NONE && cfx_amt[1] == 12, "the panel closes, the sound stays");
    turn(EMU_E_K2, 1);
    CHECK(cs.chord.tonic != c.tonic && cfx_amt[1] == 12, "the knobs are HOME's");
    turn(EMU_E_K2, -1);
    button(EMU_B_OCTUP);
    CHECK(cs.chord.octave == 1 && ui_hand() == UH_ALL, "no panel: the octave");
    button(EMU_B_OCTDN);
    web_step(1000);
    turn(EMU_E_ALGO, -30);
    turn(EMU_E_ALGO, -30);
    CHECK(cfx_amt[0] == -12 && cfx_amt[1] == -12 && cfx_amt[2] == -12, "all left");
    web_step(300);
    shot("29-fx-all-left");
    turn(EMU_E_ALGO, 30);
    for (i = 0; i < CFX_H_N; i++)
        CHECK(!cfx_amt[i], "and all back to the middle");
    CHECK(!memcmp(&cfx_set, &was, sizeof was) && !memcmp(&cs.fx, &was, sizeof was), "as it was set");
    button(EMU_B_OCTUP);
    CHECK(ui_hand() == CFX_H_BLOOM && !cs.chord.octave, "round to Bloom");
    web_keys(0);
    web_step(2800);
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
static uint32_t lcd_sum(int y0, int y1)
{
    uint32_t h = 2166136261u;
    int i;
    for (i = y0 * 240; i < y1 * 240; i++)
        h = (h ^ emu_hal.lcd[i]) * 16777619u;
    return h;
}
static void drone(void)                          /* HOME held: the drone */
{
    int keys = cs.chord.keys, i, k, bad = 0, moved = 0, sparks, snd = cs.snd[0], took;
    double top, most = 0, loud, chord;
    uint32_t h;
    char name[48];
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
    /* the scenes */
    for (i = 1; i <= DRN_NSCENE; i++) {
        turn(EMU_E_PRESETS, 1);
        web_step(2500);
        CHECK(dru.scene == i % DRN_NSCENE && !dru.morph && dru.v[DV_LEVEL] == 70, "PRESETS: another scene, the LEVEL stays");
        level(3000, &top);
        most = top > most ? top : most;
        CHECK(top > 0.005 && top < 0.95, "heard, never clipped");
        snprintf(name, sizeof name, "87-scene-%d-%s", dru.scene, DRN_SCENE[dru.scene].name);
        shot(name);
    }
    printf("DRONE: the loudest scene peaks at %.3f\n", most);
    CHECK(cs.snd[0] == snd, "the chord's sound stays");
    /* every knob, both ends, nothing out of range */
    for (i = 0; i < DV_N; i++) {
        const char *s;
        page(i / 4);
        for (k = -1; k <= 1; k += 2) {
            int n;
            turn(EMU_E_K1 + i % 4, 40 * k);
            web_step(300);
            n = drn_named(i, &s);
            CHECK(dru.v[i] < (n ? n : 101), "a knob stays in its range");
        }
        level(700, &top);
        CHECK(top < 0.95, "not even then");
        if (i % 4 == 3) {
            snprintf(name, sizeof name, "88-page-%s", DRN_PAGE[i / 4]);
            shot(name);
        }
    }
    /* the looks, the keys' picture and the whole screen's */
    for (i = 0; i < DRN_NLOOK - 1; i++) {
        dru.v[DV_LOOK] = (uint8_t)i;
        dru.v[DV_COLOR] = (uint8_t)(i % DRN_NCOLOR);
        dru.v[DV_VIEW] = 0;
        dru.v[DV_SPEED] = 45;
        dru.v[DV_PULSE] = 0;
        dru.v[DV_LEVEL] = 70;
        web_step(2200);
        turn(EMU_E_SELECT, 1);
        web_step(300);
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
        if (i != DL_RINGS && i != DL_GALAXY)
            CHECK(h != lcd_sum(200, 240), "down to its foot");
    }
    turn(EMU_E_SELECT, 1);
    web_step(200);
    CHECK(!drn_full(), "one touch: the keys are back");
    page(3);
    turn(EMU_E_K4, 1);
    web_step(9000);
    CHECK(dru.v[DV_VIEW] == 1 && !drn_full(), "VIEW Keys: they stay");
    turn(EMU_E_K4, -1);
    /* REC: the dice */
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
    /* WANDER and JOURNEY */
    turn(EMU_E_PRESETS, 1);
    page(1);
    turn(EMU_E_K1, 1);
    CHECK(!dru.own, "CHORD: a harmony picked");
    while (dru.v[DV_JOURNEY] < DJ_FAST)
        turn(EMU_E_K3, 1);
    dru.v[DV_WANDER] = 100;
    dru.v[DV_SPARKS] = 100;
    sparks = dru.nsp;
    took = 0;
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
        turn(EMU_E_K3, -1);
    web_step(200);
    CHECK(!dru.at && !dru.jo[0] && !dru.jo[1] && !dru.jo[2] && !dru.jo[3], "Stay: home again");
    dru.v[DV_WANDER] = 0;
    /* the keys */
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
    turn(EMU_E_ALGO, 12);
    button(EMU_B_OCTUP);
    turn(EMU_E_ALGO, 12);
    level(4000, &top);
    CHECK(top < 1.0, "BLOOM and TIDE on it");
    /* kept over a power-off */
    {
        uint8_t v[DV_N], n[DRN_N];
        web_step(100);
        memcpy(v, dru.v, DV_N);
        memcpy(n, dru.note, DRN_N);
        memset(&dru, 0, sizeof dru);
        web_step(100);
        CHECK(!memcmp(v, dru.v, DV_N) && !memcmp(n, dru.note, DRN_N) && !dru.on, "power-on: as it was left, silent");
        dmr.kit[DM_NMAX - 3u] ^= 1u;
        dru.used = 0;
        memset(&dru, 0, sizeof dru);
        web_step(100);
        CHECK(!drn_count() && dru.v[DV_LEVEL] == 70, "a record that is not whole: a new one");
        button(EMU_B_PLAY);
    }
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
    turn(EMU_E_ALGO, -20);
    button(EMU_B_OCTDN);
    turn(EMU_E_ALGO, -20);
    CHECK(!cfx_amt[0] && !cfx_amt[1] && ui_hand() == CFX_H_BLOOM, "the effects back");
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
    button(EMU_B_HOME);
    web_step(4000);
    CHECK(cu.scr == SCR_HOME && cs.chord.keys == keys && !cs.chord.octave, "HOME as it was");
}
static void theory(void)                         /* where JOURNEY leads: in the scale, by the shortest way, and home */
{
    int c, i, k, j, bad = 0, rub = 0, far = 0, off = 0, homes = 0, kinds, moves = 0, steps = 0;
    for (c = 0; c < DRN_NMOOD; c++) {
        uint32_t seen = 0;
        uint8_t was[DRN_N];
        for (k = 0; k < DRN_N; k++)
            dru.note[k] = 0;
        dru.v[DV_CHORD] = (uint8_t)c;
        drn_harmony();
        for (i = 0; i < 300; i++) {
            int now[DRN_N], low = drn_lowest(), to;
            uint32_t sc = drn_scale();
            for (k = 0; k < DRN_N; k++)
                now[k] = drn_note(k);
            to = drn_where();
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
                far += k != low && d > 9;
                if (k != low && d > 9)
                    printf("JOURNEY far: chord %d, to %d, voice %d by %d\n", c, to, k, d);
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
static double flower_free(void)                  /* how much of the flower's head nothing is drawn over, 0 .. 1 */
{
    int x, y, n = 0, all = 0, up = drf.cy - dru.hy;
    for (y = dru.hy - 9; y <= dru.hy + 9; y++)
        for (x = dru.hx - 11; x <= dru.hx + 11; x++) {
            if (y < 1 || y >= FLH - 3 || fl_px[y * FLW + x] == FL_BG)
                continue;
            all++;
            n += fb[(drf.y0 + 2 * (y + up)) * FB_W + 2 * x] == fl_px[y * FLW + x];
        }
    return all ? (double)n / all : 0.0;
}
static void drone_orbits(void)                   /* the flower in the middle; the garden goes with the music */
{
    uint32_t calm, wild;
    int heat, i;
    double least = 1.0;
    char name[48];
    dru.v[DV_GARDEN] = 0;
    dru.v[DV_WANDER] = 0;
    dru.v[DV_BEAT] = 0;
    dru.v[DV_TONE] = 20;
    dru.v[DV_LOOK] = DL_RINGS;
    web_step(34000);
    CHECK(!dru.grow && drn_full() && dru.open == 256, "left alone: the whole screen");
    printf("HEAD: %d %d on the whole screen's 120 x 120\n", drf.cx, drf.cy);
    CHECK(drf.cx > 44 && drf.cx < 76 && drf.cy > 48 && drf.cy < 72, "the flower is in the middle");
    for (i = 0; i < 40; i++) {
        double part;
        web_step(230);
        part = flower_free();
        least = part < least ? part : least;
        if (i % 13 == 0) {
            snprintf(name, sizeof name, "91-orbits-%d", i / 13);
            shot(name);
        }
    }
    printf("ORBITS: at least %.0f %% of the flower's head free\n", least * 100.0);
    CHECK(least > 0.7, "the rings go round the flower, not over it");
    dru.v[DV_GARDEN] = 100;
    web_step(60000);
    calm = dru.grow;
    heat = drn_heat();
    shot("91-garden-calm");
    dru.v[DV_WANDER] = 100;
    dru.v[DV_SPARKS] = 100;
    dru.v[DV_MELODY] = 2;
    dru.v[DV_BEAT] = 2;
    dru.v[DV_BUSY] = 100;
    dru.v[DV_TONE] = 80;
    for (i = 0; i < 4; i++) {
        web_step(8000);
        snprintf(name, sizeof name, "91-garden-wild-%d", i);
        shot(name);
    }
    wild = dru.grow;
    printf("GARDEN: calm %u of 1000, heat %d; wild %u, heat %d\n", (unsigned)(calm / 64u), heat, (unsigned)(wild / 64u), drn_heat());
    CHECK(calm > 20000u && calm < 50000u, "a quiet drone: half a garden");
    CHECK(wild > calm + 8000u && drn_heat() > heat + 40, "more goes on: more garden");
    dru.v[DV_COLOR] = DRN_MOODY;
    web_step(1500);
    shot("91-mood-wild");
    dru.v[DV_WANDER] = 0;
    dru.v[DV_BEAT] = 0;
    dru.v[DV_BUSY] = 0;
    dru.v[DV_TONE] = 20;
    dru.mleft = 0;
    web_step(40000);
    CHECK(dru.grow < wild - 5000u && dru.grow > 20000u, "and calmer again");
    shot("91-mood-calm");
    dru.v[DV_COLOR] = 0;
}
static void drone_ways(void)                     /* from HOME to the drone and back, a little at a time */
{
    int i, keys = cs.chord.keys;
    double most = 0, part;
    char name[48];
    CHECK(cu.scr == SCR_HOME && dru.on, "on HOME, the drone rings");
    web_step(1500);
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
}
static void drone_life(void)                     /* the drone's fifth page, the rings, HOME over it */
{
    static const int AT[4] = {4, 22, 45, 100};
    int i, k, n, bad = 0, odd = 0, late = 0, keys = cs.chord.keys, bpm = cs.bpm;
    double top, most = 0;
    uint32_t t;
    char name[48];
    hold_home();
    CHECK(cu.scr == SCR_DRONE, "the drone");
    theory();
    /* the rings and the garden, as it rings on */
    for (k = 0; k < DV_N; k++)
        dru.v[k] = DRN_SCENE[0].v[k];
    dru.v[DV_LEVEL] = 70;
    dru.v[DV_CHORD] = 4;
    dru.v[DV_GARDEN] = 100;
    dru.v[DV_VIEW] = 0;
    drn_harmony();
    dru.on = 0;
    web_step(15000);
    CHECK(!dru.grow, "silent: no garden");
    drn_start();
    drone_orbits();
    dru.on = 0;
    web_step(15000);
    CHECK(!dru.grow, "silent: no garden");
    for (k = 0; k < DV_N; k++)
        dru.v[k] = DRN_SCENE[0].v[k];
    dru.v[DV_LEVEL] = 70;
    dru.v[DV_CHORD] = 4;
    dru.v[DV_GARDEN] = 100;
    dru.v[DV_VIEW] = 0;
    drn_harmony();
    drn_start();
    for (i = 0, t = 0; i < 4; i++) {
        web_step((uint32_t)AT[i] * 1000u - t);
        t = (uint32_t)AT[i] * 1000u;
        snprintf(name, sizeof name, "92-garden-%03ds", AT[i]);
        shot(name);
        printf("GARDEN: %d s, %u of 1000\n", AT[i], (unsigned)(dru.grow / 64u));
    }
    CHECK(dru.grow > 34000u, "overgrown");
    drn_kick(1);
    for (i = 0; i < 4; i++) {
        web_step(700);
        snprintf(name, sizeof name, "93-ring-out-%d", i);
        shot(name);
    }
    turn(EMU_E_SELECT, 1);
    web_step(300);
    shot("94-garden-keys");
    for (i = 1; i < DRN_NLOOK - 1; i++) {        /* over the bright pictures too */
        dru.v[DV_LOOK] = (uint8_t)i;
        dru.v[DV_COLOR] = (uint8_t)(i % DRN_NCOLOR);
        web_step(1500);
        drn_kick(i);
        web_step(8000);
        snprintf(name, sizeof name, "95-garden-%s", DRN_LOOK[i]);
        shot(name);
    }
    /* phrases: in the scale, on the beat */
    dru.v[DV_LOOK] = DL_RINGS;
    dru.v[DV_WANDER] = 100;
    dru.v[DV_SPARKS] = 100;
    for (k = 0; k < DRN_NMELODY; k++) {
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
    /* the drum, alone and with the transport */
    for (i = 1; i <= DRB_NKIT; i++) {
        uint8_t was = drb.hits;
        dru.v[DV_BEAT] = (uint8_t)i;
        dru.v[DV_BUSY] = 100;
        level(5000, &top);
        most = top > most ? top : most;
        CHECK((uint8_t)(drb.hits - was) >= 1, "BEAT: it beats");
    }
    dru.v[DV_LEVEL] = 100;
    dru.v[DV_SUB] = 100;
    level(6000, &top);
    most = top > most ? top : most;
    printf("BEAT: the loudest peak %.3f\n", most);
    CHECK(most < 0.97, "never clipped");
    dru.v[DV_LEVEL] = 70;
    dru.v[DV_SUB] = 0;
    dru.v[DV_BEAT] = 1;
    dru.v[DV_BUSY] = 0;
    button(EMU_B_HOME);
    web_step(900);
    cs.metro_level = 0;
    {
        uint8_t was = drb.hits;
        for (i = 0; i < 3000; i++) {
            web_step(1);
            if (drb.hits != was) {
                was = drb.hits;
                late += drb.pos % 12u > 1u;
            }
        }
        CHECK(!late, "a stroke is on its eighth");
    }
    /* HOME over it: its notes in its colour */
    if (cs.chord.keys)
        button(EMU_B_HOME);
    web_step(900);
    CHECK(!cs.chord.keys && dru.on, "chords over the drone");
    for (k = 0, n = 0, bad = 0; k < CF_NKEYS; k++) {
        cf_keycap_t c;
        int idx;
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
    web_keys(1u << 7 | 1u << 10 | 1u << 14);
    web_step(500);
    CHECK(!strcmp(cu_name, "Cm"), "Keys names a chord");
    shot("97-keys-over-drone");
    web_keys(0);
    web_step(300);
    button(EMU_B_HOME);
    web_step(900);
    /* JOURNEY Follow */
    dru.v[DV_JOURNEY] = DJ_FOLLOW;
    {
        int low = drn_lowest(), root = -1, btn = -1, idx;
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
    }
    drone_ways();
    button(EMU_B_PLAY);
    CHECK(!dru.on, "it stops");
    web_step(16000);
    CHECK(!dru.grow, "and the garden goes");
    CHECK(level(500, &top) < 1e-6, "silent");
    if (!cs.chord.keys != !keys)
        button(EMU_B_HOME);
    web_step(900);
    cs.bpm = (uint16_t)bpm;
    for (k = 0; k < DV_N; k++)
        dru.v[k] = DRN_SCENE[0].v[k];
    dru.v[DV_LEVEL] = 70;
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
    button(EMU_B_SEL);
    CHECK(cu.scr == SCR_SEL && fnd.on && cs.chord.keys, "SEL again: which chord is it?");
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
    CHECK(!fnd.keys, "SELECT clears");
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
    CHECK(cu.scr == SCR_HOME && !fnd.on && !cs.chord.keys && cs.chord.algo == algo && cu.sel_btn == was, "SEL a third time: HOME, chords as before");
    button(EMU_B_SEL);
    button(EMU_B_SEL);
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
    int i, bpm = cs.bpm, h = ui_hand();
    uint32_t l, r, seen = 0;
    ui_hand_set(CFX_H_ECHO);
    CHECK(!cfx_div, "the middle: the delay as it is set");
    for (i = 1; i <= CFX_BLOOM_MAX; i++) {
        turn(EMU_E_ALGO, 1);
        web_step(40);
        seen |= 1u << cfx_div;
        if (i % 4 == 1) {
            char name[48];
            snprintf(name, sizeof name, "39-echo-%d", i / 4);
            shot(name);
        }
    }
    CHECK(seen == (1u << 7 | 1u << 9 | 1u << 10), "right: an eighth, a dotted one, a quarter");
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
    turn(EMU_E_ALGO, -20);
    CHECK(!cfx_div && !memcmp(&cfx_set, &was, sizeof was), "the middle again");
    turn(EMU_E_ALGO, -20);
    CHECK(cfx_div == 1, "left to the end: 1/32");
    web_step(100);
    shot("39-echo-short");
    turn(EMU_E_ALGO, 20);
    ui_hand_set(h);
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
    button(EMU_B_EDIT);
    web_keys(1u << i);
    web_step(100);
    web_keys(0);
    web_step(200);
    CHECK(cu.scr == SCR_EDIT && !gated() && !cf_sn.out.sounding, "a key held into EDIT lets go there");
    /* HOME twice to be sure of it */
    button(EMU_B_HOME);
    button(EMU_B_HOME);
    CHECK(cu.scr == SCR_HOME && cs.chord.keys, "HOME twice from another page: HOME, nothing switched");
    web_step(900);
    button(EMU_B_HOME);
    CHECK(!cs.chord.keys, "later: Keys and chords, as ever");
    /* a panel stays where it came up */
    turn(EMU_E_ALGO, 1);
    CHECK(cu.pop == POP_BLOOM, "ALGORITHM's panel");
    button(EMU_B_FX);
    CHECK(cu.pop == POP_NONE, "it does not follow to the next page");
    button(EMU_B_HOME);
    turn(EMU_E_ALGO, -1);
    /* both OCT buttons under the panel: all stops, ALGORITHM turns what it did */
    web_buttons(1u << EMU_B_OCTDN);
    web_step(40);
    web_buttons(1u << EMU_B_OCTDN | 1u << EMU_B_OCTUP);
    web_step(40);
    web_buttons(0);
    web_step(40);
    CHECK(ui_hand() == CFX_H_BLOOM && !cs.chord.octave, "both OCT: the choice stays");
    /* an effect picked long ago is not taken back by them */
    web_step(1500);
    turn(EMU_E_ALGO, 1);
    turn(EMU_E_ALGO, -1);
    button(EMU_B_OCTUP);
    CHECK(ui_hand() == CFX_H_TIDE, "OCT+ under the panel: Tide");
    web_step(3000);
    web_buttons(1u << EMU_B_OCTDN | 1u << EMU_B_OCTUP);
    web_step(40);
    web_buttons(0);
    web_step(40);
    CHECK(ui_hand() == CFX_H_TIDE && !cs.chord.octave, "both OCT later: Tide stays");
    ui_hand_set(CFX_H_BLOOM);
    button(EMU_B_PLAY);
    web_step(500);
    CHECK(cf_sn.running, "the beat runs");
    web_buttons(1u << EMU_B_OCTDN | 1u << EMU_B_OCTUP);
    web_step(40);
    web_buttons(0);
    web_step(200);
    CHECK(!cf_sn.running && !cf_sn.sq_on && !cf_sn.dm_on, "both OCT: that stops too");
    web_step(2500);
    web_step(3000);
    /* a high pass turned right up let nothing through */
    button(EMU_B_FX);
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
    /* ENV: to look at a page changes nothing */
    button(EMU_B_ENV);
    turn(EMU_E_SELECT, 2);
    turn(EMU_E_K1, 25);
    e = cf_env_val(CF_PART_BASS, 0);
    turn(EMU_E_SELECT, -2);
    turn(EMU_E_SELECT, 2);
    CHECK(cf_env_val(CF_PART_BASS, 0) == e && !cs.env_link, "the bass's own envelope survives a look around");
    turn(EMU_E_SELECT, -2);
    turn(EMU_E_K1, 1);
    CHECK(cs.env_link && cf_env_val(CF_PART_BASS, 0) == cf_env_val(CF_PART_CHORD, 0), "a turn on their page joins them");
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
    /* a new FM-1's PLAY says why it is silent; a rhythm starts over that beat at once */
    CHECK(!cs.metro_level, "the metronome is off");
    button(EMU_B_PLAY);
    CHECK(cf_sn.running && cu.pop == POP_MSG, "PLAY: the beat, and a word");
    button(EMU_B_SEQ);
    turn(EMU_E_SELECT, 1);
    button(EMU_B_SEQ);
    CHECK(cu.scr == SCR_DRUM, "the rhythm machine");
    button(EMU_B_PLAY);
    web_step(500);
    CHECK(cf_sn.dm_on, "PLAY there: the rhythm, not silence");
    button(EMU_B_PLAY);
    web_step(100);
    CHECK(!cf_sn.dm_on && !cf_sn.running, "and off");
    dmr.last = 0;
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
    CHECK(cf_sn.sq_on && squ.pat == n0 && cu.scr == SCR_SQED && squ.trk == SQ_CHORDS, "REC: into it, it plays on");
    b = level(200, &top);
    (void)b;
    button(EMU_B_REC);
    web_step(200);
    button(EMU_B_PLAY);
    button(EMU_B_SAVE);
    button(EMU_B_SAVE);
    CHECK(cu.scr == SCR_SQ && cu.pop == POP_MSG, "SAVE on the SEQUENCER says why it does nothing");
    turn(EMU_E_K4, 1);
    CHECK(sq_st.pat[n0].mute, "MUTE to the right: on");
    turn(EMU_E_K4, 1);
    CHECK(sq_st.pat[n0].mute, "and again: still on");
    turn(EMU_E_K4, -1);
    CHECK(!sq_st.pat[n0].mute, "to the left: off");
    memset(&sq_st.pat[n0], 0, sizeof sq_st.pat[n0]);
    sqk.last = 0xFF;
    button(EMU_B_HOME);
    web_step(3000);
    CHECK(cu.scr == SCR_HOME && !cf_sn.running, "HOME, quiet");
}
static void algo_choices(void)                   /* GLO > Layout > ALGO: what ALGORITHM does */
{
    cf_fx_t was = cs.fx;
    int s, i, a = cs.accent, b = cs.backdrop, t = cs.bpm, h = cs.seq_hint;
    char name[32];
    CHECK(ui_hand() == CFX_H_BLOOM, "ALGORITHM starts as Bloom");
    button(EMU_B_GLO);
    turn(EMU_E_SELECT, GLO_LAYOUT - GLO_DISPLAY);
    for (i = CFX_H_TIDE; i <= CFX_H_ECHO; i++) {
        turn(EMU_E_K3, 1);
        CHECK(ui_hand() == i && !cfx_amt[i], "ALGO: the next one, from its middle");
        for (s = 1; s >= -1; s -= 2) {
            web_keys(1u << 11);
            turn(EMU_E_ALGO, 20 * s);
            CHECK(cfx_amt[i] == s * CFX_BLOOM_MAX && memcmp(&cfx_set, &cs.fx, sizeof was), "it does something");
            web_step(300);
            snprintf(name, sizeof name, "2%d-%s-%s", 5 + i, UI_HAND[i], s > 0 ? "right" : "left");
            button(EMU_B_HOME);
            turn(EMU_E_ALGO, s);
            shot(name);
            button(EMU_B_GLO);
            web_keys(0);
            turn(EMU_E_ALGO, -20 * s);
        }
        CHECK(!cfx_amt[i] && !memcmp(&cfx_set, &was, sizeof was), "back in the middle: as it was");
    }
    turn(EMU_E_K3, 1);
    turn(EMU_E_ALGO, 3);
    CHECK(ui_hand() == UH_ALL && cfx_amt[0] == 3 && cfx_amt[2] == 3, "ALGO: All");
    turn(EMU_E_K3, 1);
    CHECK(!cfx_amt[CFX_H_ECHO] && !memcmp(&cfx_set, &was, sizeof was), "no panel for Theme: the sound as it is set");
    turn(EMU_E_ALGO, 1);
    CHECK(ui_hand() == UH_THEME && CF_THEME_OF(cs.accent) == 1 && CF_COLOR_OF(cs.accent) == CF_COLOR_OF(a), "Theme: the theme alone");
    turn(EMU_E_ALGO, -1);
    turn(EMU_E_K3, 1);
    turn(EMU_E_ALGO, 1);
    CHECK(ui_hand() == UH_COLOR && CF_THEME_OF(cs.accent) == 0 && CF_COLOR_OF(cs.accent) == 0, "Color: the colour alone");
    turn(EMU_E_ALGO, -1);
    CHECK(cs.accent == a, "and back");
    turn(EMU_E_K3, 1);
    turn(EMU_E_ALGO, 1);
    CHECK(ui_hand() == UH_BACKDROP && cs.backdrop != b, "Backdrop");
    turn(EMU_E_ALGO, -1);
    turn(EMU_E_K3, 1);
    turn(EMU_E_ALGO, 5);
    CHECK(ui_hand() == UH_TEMPO && cs.bpm == t + 5, "Tempo");
    turn(EMU_E_ALGO, -5);
    turn(EMU_E_K3, 1);
    CHECK(ui_hand() == UH_TEMPO, "and it stops there");
    web_step(300);
    shot("32-layout-algo");
    for (i = 0; i < 8; i++)
        turn(EMU_E_K3, -1);
    CHECK(ui_hand() == CFX_H_BLOOM && cs.seq_hint == h && cs.backdrop == b && cs.bpm == t, "Bloom again, nothing else moved");
    turn(EMU_E_SELECT, GLO_DISPLAY - GLO_LAYOUT);
    button(EMU_B_GLO);
    web_step(1600);
}

static void records(void)                        /* what an older record says */
{
    cf_set_t s = cs;
    s.accent = 3;
    s.chord.keys = 0;
    cfs_sanitize(&s);
    CHECK(s.accent == CF_COL_OWN, "8.1's Lime: the theme's own colour");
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

static void layout_page(void)
{
    button(EMU_B_GLO);
    turn(EMU_E_SELECT, GLO_LAYOUT - GLO_DISPLAY);
    CHECK(cu.scr == SCR_GLO && cu.page[SCR_GLO] == GLO_LAYOUT, "GLO > Layout");
    web_step(300);
    shot("30-layout-land");
    turn(EMU_E_K1, 1);
    CHECK(cs.chord.algo == CF_ALG_SIDE_LOCK, "WORLD right: the water, Lock kept");
    turn(EMU_E_K1, 1);
    CHECK(cs.chord.algo == CF_ALG_SIDE_LOCK, "and it stops there");
    turn(EMU_E_K2, -1);
    CHECK(cs.chord.algo == CF_ALG_SIDE, "LOCK left: off");
    web_step(300);
    shot("31-layout-water");
    turn(EMU_E_K2, 1);
    turn(EMU_E_K1, -1);
    CHECK(cs.chord.algo == CF_ALG_TOP_LOCK, "back on land with Lock");
    turn(EMU_E_SELECT, GLO_OTG - GLO_LAYOUT);
    CHECK(cf_usb_host_mode() == CF_USB_COMPUTER, "USB starts in Computer");
    turn(EMU_E_K1, 1);
    CHECK(cf_usb_host_mode() == CF_USB_AUTO && CF_USB_KEPT[cs.seq_hint >> 6] == CF_USB_AUTO, "Auto is kept");
    turn(EMU_E_K1, 1);
    CHECK(CF_USB_KEPT[cs.seq_hint >> 6] == CF_USB_KEYBOARD, "Keyboard is kept");
    turn(EMU_E_K1, -1);
    turn(EMU_E_K1, -1);
    CHECK(cs.seq_hint >> 6 == 0, "Computer is kept");
    turn(EMU_E_SELECT, GLO_DISPLAY - GLO_OTG);
    button(EMU_B_GLO);
}

static void looks(void)
{
    static const char *const WORLD[2] = {"land", "water"};
    char name[64];
    int s, i, n, seen = 0;
    button(EMU_B_GLO);
    CHECK(cu.page[SCR_GLO] == GLO_DISPLAY, "Display first");
    for (i = 0; i < FL_NBD; i++) {               /* the knob goes through every backdrop and comes round */
        seen |= 1 << cs.backdrop;
        turn(EMU_E_K3, 1);
    }
    CHECK(seen == (1 << FL_NBD) - 1 && cs.backdrop == FL_BD_SCENE, "BACKDROP reaches all of them");
    for (i = seen = 0; i < CF_NTHEMES * CF_NCOLORS; i++) {   /* every colour in every theme */
        turn(EMU_E_K2, 1);
        if (i % CF_NCOLORS == CF_NCOLORS - 1) {
            CHECK(CF_COLOR_OF(cs.accent) == CF_COL_OWN && CF_THEME_OF(cs.accent) == i / CF_NCOLORS, "COLOR comes round, THEME stays");
            turn(EMU_E_K1, 1);
        }
    }
    CHECK(cs.accent == CF_COL_OWN, "THEME comes round");
    button(EMU_B_GLO);
    for (s = 0; s < 2; s++) {
        cs.chord.algo = s ? CF_ALG_SIDE_LOCK : CF_ALG_TOP_LOCK;
        cs.accent = CF_COL_OWN;
        cf_palette_build();
        cf_send_config();
        for (i = 0; i < FL_NBD; i++) {
            cs.backdrop = (uint8_t)i;
            web_keys(1u << (s ? 14 : 11));
            web_step(2600);
            snprintf(name, sizeof name, "4%d-%s-%s", i, CF_BD_NAME[i], WORLD[s]);
            shot(name);
            web_keys(0);
            web_step(3000);
        }
        for (n = 1; n < CF_NTHEMES; n++) {
            cs.accent = (uint8_t)(n << 4 | CF_COL_OWN);
            cs.backdrop = (uint8_t)(n % 2 ? FL_BD_SCENE : FL_BD_GLOW);
            cf_palette_build();
            web_keys(1u << (s ? 14 : 11));
            web_step(2600);
            snprintf(name, sizeof name, "5%d-%s-%s", n, CF_THEME_NAME[n], WORLD[s]);
            shot(name);
            web_keys(0);
            web_step(400);
            button(EMU_B_HOME);                  /* Keys: the piano in this theme, then with another colour */
            web_step(1600);
            web_keys(1u << 11);
            web_step(200);
            snprintf(name, sizeof name, "6%d-keys-%s-%s", n, CF_THEME_NAME[n], WORLD[s]);
            shot(name);
            web_keys(0);
            button(EMU_B_HOME);
            web_step(1600);
            if (!s) {
                cs.accent = (uint8_t)(n << 4 | (n * 3) % CF_COL_OWN);
                cf_palette_build();
                button(EMU_B_GLO);
                web_step(300);
                snprintf(name, sizeof name, "7%d-display-%s", n, CF_COLORS[(n * 3) % CF_COL_OWN].name);
                shot(name);
                button(EMU_B_GLO);
            }
        }
    }
    CHECK(CF_NTHEMES == 7 && fb_lut[C_WARN(1)] && fb_lut[C_KEYB(1)] && fb_lut[C_TILE(CF_NTHEMES - 1, 2)], "the panel's table has every colour");
}

/* a report on 8.1 (its issue 19): the SEQUENCER stops answering while the drums' sound is changed again and again */
static void drums_kept_turning(void)
{
    uint32_t i, was;
    cs.chord.algo = CF_ALG_TOP_LOCK;
    cs.backdrop = FL_BD_SCENE;
    cf_send_config();
    button(EMU_B_SEQ);
    button(EMU_B_SEQ);
    CHECK(cu.scr == SCR_SQ, "SEQUENCER");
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

int main(int argc, char **argv)
{
    out_dir = argc > 1 ? argv[1] : 0;
    web_boot();
    web_step(1250);
    shot("10-splash");
    web_step(1500);
    CHECK(cu.scr == SCR_HOME, "HOME after the splash");
    keys_mode();
    bloom();
    together();
    drone();
    drone_life();
    which_chord();
    echo_in_time();
    stumbles();
    algo_choices();
    records();
    lock_on_hold();
    layout_page();
    looks();
    drums_kept_turning();
    printf("CUSTOM EDITION checks=%u failures=%u\n", checks, failed);
    return failed ? 1 : 0;
}
