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
    CHECK(cu.scr != SCR_SEL, "no chord button to edit in Keys");
    button(EMU_B_GLO);
    button(EMU_B_HOME);
    CHECK(cu.scr == SCR_HOME && cs.chord.keys, "HOME from another screen only goes home");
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
    int i;
    CHECK(!memcmp(&cfx_set, &cs.fx, sizeof was), "BLOOM in the middle: the player's own effects");
    web_keys(1u << 11);
    turn(EMU_E_ALGO, 6);
    turn(EMU_E_ALGO, 20);
    CHECK(cfx_bloom == CFX_BLOOM_MAX && cu.pop == POP_BLOOM, "right to the end");
    CHECK(cfx_set.v[CFX_REVERB][2] == 85 && (cfx_set.on >> CFX_CHORUS & 1u) && (cfx_set.on >> CFX_REVERB & 1u), "open: a big room");
    web_step(400);
    shot("24-bloom-open");
    turn(EMU_E_ALGO, -20);
    CHECK(cfx_bloom == 0 && !memcmp(&cfx_set, &cs.fx, sizeof was), "a fast turn back rests in the middle");
    turn(EMU_E_ALGO, -20);
    CHECK(cfx_bloom == -CFX_BLOOM_MAX && cfx_set.v[CFX_FILTER][1] < 30 && (cfx_set.on & 1u), "left: closed");
    web_step(400);
    shot("25-bloom-closed");
    web_keys(0);
    turn(EMU_E_ALGO, 20);
    CHECK(!memcmp(&was, &cs.fx, sizeof was), "the settings were never touched");
    for (i = -CFX_BLOOM_MAX; i <= CFX_BLOOM_MAX; i++) {
        cfx_bloom = (int8_t)i;
        cf_fx_apply(&cs.fx);
        CHECK(cfx_set.v[CFX_FILTER][1] <= 99 && cfx_set.v[CFX_REVERB][1] <= 100 && cfx_set.v[CFX_DELAY][1] <= 100, "values in range");
    }
    cfx_bloom = 0;
    cf_fx_apply(&cs.fx);
    web_step(1600);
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
        CHECK(ui_hand() == i && !cfx_bloom, "ALGO: the next one, from its middle");
        for (s = 1; s >= -1; s -= 2) {
            web_keys(1u << 11);
            turn(EMU_E_ALGO, 20 * s);
            CHECK(cfx_hand == i && cfx_bloom == s * CFX_BLOOM_MAX && memcmp(&cfx_set, &cs.fx, sizeof was), "it does something");
            web_step(300);
            snprintf(name, sizeof name, "2%d-%s-%s", 5 + i, UI_HAND[i], s > 0 ? "right" : "left");
            button(EMU_B_HOME);
            turn(EMU_E_ALGO, s);
            shot(name);
            button(EMU_B_GLO);
            web_keys(0);
            turn(EMU_E_ALGO, -20 * s);
        }
        CHECK(!cfx_bloom && !memcmp(&cfx_set, &was, sizeof was), "back in the middle: as it was");
    }
    turn(EMU_E_K3, 1);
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
    CHECK(CF_NTHEMES == 7 && fb_lut[C_WARN(1)] && fb_lut[C_KEYB] && fb_lut[C_TILE(CF_NTHEMES - 1, 2)], "the panel's table has every colour");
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
    algo_choices();
    records();
    lock_on_hold();
    layout_page();
    looks();
    drums_kept_turning();
    printf("CUSTOM EDITION checks=%u failures=%u\n", checks, failed);
    return failed ? 1 : 0;
}
