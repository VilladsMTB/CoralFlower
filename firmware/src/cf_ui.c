/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower: the UI - the keys, buttons and knobs, the screens, the key lights, the plant's food.
 * The main loop's (ui_input / ui_leds / ui_draw through cf_shim.c). Included after cf_draw.c.
 *
 * Every screen has the same grammar (docs/SPEC.md): MASTER is the volume; SELECT, PRESETS and ALGORITHM keep
 * their roles (bass sound, chord sound, chord algorithm) unless a screen needs pages; KNOB 1-4 are the screen's.
 * A screen's button opens it; pressed again (or HOME) it goes back to HOME. Pages turn only with an encoder.
 */

static void cf_message(const char *s);
static void cf_help(uint8_t *up);
#ifndef CF_KEY_T0
#ifdef CU_KEY_T0
#define CF_KEY_T0(k) CU_KEY_T0(k)                /* (the emulator's: tools/emu/emu_hal_fw.h) */
#else
#define CF_KEY_T0(k) fm1_in.note_t0[k]           /* the first scan that saw key k closed (hal/fm1_input.h) */
#endif
#endif
#ifndef CF_BTN_T0
#ifdef CU_BTN_T0
#define CF_BTN_T0(i) CU_BTN_T0(i)
#else
#define CF_BTN_T0(i) fm1_in.btn_t0[i]           /* .. button i (0.6.1: REC's moment, cf_rec_down) */
#endif
#endif
static void cf_pop(uint32_t kind, uint32_t ms);
static void ui_open(uint32_t scr);
static void ui_layout(uint32_t algo);
static int cf_editing_part(void);
static void cf_edited(uint32_t part);
static void cf_glide_migrate(void);
static void ui_snd_heard(uint32_t part);
static void cf_save_open(void);
static void cf_save_name_init(void);
static void snd_num(uint32_t idx, char *b);
static const char CF_NAME_CHARS[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.+#/";   /* (SAVE: a name's letters) */

/* -------------------------------------------------------- the engine --- */
static uint8_t ui_quantize(void) { return cs.chord.keys ? CF_Q_OFF : cs.chord.quantize; }
/* GLO > OTG & BLE > USB is kept (Custom Edition; 8.1 starts in Auto every time, which lets go of a computer now and
 * then to look for a keyboard). Two bits of cs.seq_hint, 0 Computer: what a record of 8.1's reads as */
static const uint8_t CF_USB_KEPT[4] = {CF_USB_COMPUTER, CF_USB_AUTO, CF_USB_KEYBOARD, CF_USB_COMPUTER};
static void cf_usb_keep(uint32_t mode)
{
    uint32_t v = mode == CF_USB_AUTO ? 1u : mode == CF_USB_KEYBOARD ? 2u : 0u;
    cs.seq_hint = (uint8_t)((cs.seq_hint & 0x3Fu) | v << 6);
}
static uint32_t cu_home_in;                      /* when HOME last brought HOME up */
static uint8_t sq_live_part(void);              /* (cf_sequi.c) */
static int sq_free(void);
static uint32_t sq_level(uint32_t t);
static void sq_snd_say(uint32_t pat, uint32_t part, int d);
static uint8_t sq_live_bass(void);              /* (cf_sequi.c) */
static uint8_t sq_keys_arp(void);               /* (cf_sequi.c: the keys' ARP, a track's own while it is open) */
static void cf_send_config(void)                 /* the chord settings -> the audio side */
{
    uint32_t i;
    fm1_irq_off();
    cfc_shadow = cs.chord;
    for (i = 0; cx.flags & CX_AUTO && i < CF_TOP_NBTN; i++)
        cfc_shadow.top[i].inv = cfc_shadow.side[i % CF_SIDE_NBTN].inv = CF_INV_AUTO;
    cfp_cfg.pattern_quantize = cs.chord.quantize;
    cfc_shadow.quantize = ui_quantize();
    cfp_cfg.glide_always = cs.glide_always;
    cfp_cfg.vel = cs.vel;
    cfp_cfg.bass_on = cs.bass_on && !sq_free();   /* (LOOP's layers have no bass but the one that is played) */
    cfp_cfg.bass_oct = cs.bass_oct;
    cfp_cfg.octaver = cs.octaver;
    cfp_cfg.midi_out = cs.midi_out;
    cfp_cfg.ch_chord = cs.ch_chord;
    cfp_cfg.ch_bass = cs.ch_bass;
    cfp_cfg.ch_layer = cs.ch_layer;
    cfp_cfg.ch_drums = cs.ch_drums;
    cfp_cfg.retrig = cs.retrig;
    cfp_cfg.notes_in = cs.notes_in;
    cfp_cfg.in_ch = (uint8_t)(cs.in_ch > CF_INCH_ALL ? cs.in_ch - CF_INCH_ALL : 0u);
    cfp_cfg.arp_on = sq_keys_arp();              /* (a track open: the keys play as it plays, its own ARP) */
    cfp_cfg.arp = cs.arp;
    cfp_cfg.arp_style = cx.arp_style;
    cfp_cfg.arp_change = cx.arp_change;
    cfp_cfg.arp_seed = cx.arp_seed;
    cfp_cfg.human = cx.human;
    cfp_cfg.bpm = cs.bpm;
    cfp_cfg.clock_in = cs.clock_in == 1u;
    cfp_cfg.clock_out = cs.clock_in == 2u;
    for (i = 0; i < 4u; i++)                     /* (a track's part is its number) */
        trk[i].p[P_LEVEL] = (int16_t)sq_level(i);
    cfp_cfg.cpart = sq_live_part();              /* (the keys play the LAYER's sound while it is open) */
    cfp_cfg.bass_only = sq_live_bass();          /* (.. the bass alone in the frame's BASS) */
    fm1_irq_on();
    cf_fx_apply(&cs.fx);
    cf_post(CFE_CONFIG, 0, 0, 0);
}
static uint8_t cu_beat_lv;                       /* the click's level while the beat runs alone though its LEVEL is off
                                                  * (cf_sequi.c sq_beat_alone; cf_loopui.c lp_poll ends it) */
static uint32_t cf_click_level(void) { return cs.metro_level ? cs.metro_level : cu_beat_lv; }
static void cf_send_metro(void)
{
    sq_beats = (uint8_t)(cs.beats >= 2u && cs.beats <= 7u ? cs.beats : 4u);   /* (the sequencer's bar: cf_seqd.c) */
    cf_post(CFE_TEMPO, 0, 0, cs.bpm);
    cf_post(CFE_SIG, 0, 0, cs.beats);
    cf_post(CFE_METRO, 0, cf_click_level(), 0); /* (the click only while the beat runs, PLAY) */
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int wrapi(int v, int n) { return ((v % n) + n) % n; }
/* the arpeggiator's names: a knob cell's (7 characters at most), the screen's title. MODE goes round: the nine, then
 * the garden's phrases by name (cf_garden.h) */
static const char *const CF_ARP_SHORT[CF_ARP_GARDEN] = {"Up", "Down", "Incl", "Excl", "Random", "Order", "Repeat",
                                                        "Strum\x84", "Strum\x85"};
static const char *const CF_ARP_NAME[CF_ARP_GARDEN] = {"Up", "Down", "Inclusive", "Exclusive", "Random", "Order",
                                                       "Repeat", "Strum up", "Strum down"};
static const char *ui_arp_name(int brief)
{
    uint32_t m = cs.arp.mode;
    return m >= CF_ARP_GARDEN ? garden_lines[cx.arp_style % GARDEN_N].name : brief ? CF_ARP_SHORT[m] : CF_ARP_NAME[m];
}
static void ui_arp_mode_turn(int d)
{
    int at = wrapi((cs.arp.mode >= CF_ARP_GARDEN ? CF_ARP_GARDEN + cx.arp_style : cs.arp.mode) + d, CF_ARP_GARDEN + GARDEN_N);
    cs.arp.mode = (uint8_t)(at < CF_ARP_GARDEN ? at : CF_ARP_GARDEN);
    if (at >= CF_ARP_GARDEN)
        cx.arp_style = (uint8_t)(at - CF_ARP_GARDEN);
}
static const char *const CF_ARP_RATE[CF_ARP_NRATES] = {"1/1", "1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T",
                                                       "1/32"};

/* ------------------------------------------------------------ spelling --- */
static cf_spell_t cu_spell;
static void cu_spell_update(void)
{
    if (ui_quantize() == CF_Q_OFF)
        cf_key_spell(0, CF_SC_MAJOR, &cu_spell);
    else
        cf_key_spell(cs.chord.tonic, cs.chord.scale, &cu_spell);
}

/* GLOBAL > Reset's steps (cf_reset_poll below) */
static void cf_factory_erase(void);
static struct {
    uint8_t arm, fin, go;        /* K4 at Reset; the hold done (the last question); erasing */
    uint32_t hold, fin_ms, go_ms;   /* SAVE went down; the question came; the erase was asked */
} cfr;
#define CF_RESET_HOLD_MS 3000u
#define CF_RESET_ASK_MS 6000u
enum { CFBT_KEEP, CFBT_CONNECT, CFBT_SCAN, CFBT_UNLINK, CFBT_FORGET, CFBT_NACTION };
static uint8_t cf_bt_action;
static uint32_t cf_bt_hold;
static uint8_t cf_bt_hold_peer;
static const char *const CF_BT_ACTION[CFBT_NACTION] = {"Keep", "Connect", "Scan", "Unlink", "Forget"};
/* The device runtime has no libc string comparisons. */
static int cf_bt_status_is(const char *status, const char *text)
{
    while (*text) if (*status++ != *text++) return 0;
    return !*status;
}
static int cf_bt_status_starts(const char *status, const char *prefix)
{
    while (*prefix) if (*status++ != *prefix++) return 0;
    return 1;
}
static int cf_bt_allowed(uint32_t a)
{
    return a == CFBT_KEEP || a == CFBT_FORGET ||
           (a == CFBT_UNLINK ? cf_ble_mode() != CF_BLE_OFF : cf_ble_mode() == CF_BLE_KEYBOARD);
}
static int cf_bt_can_run(void)
{
    char status[40];
    if (cf_ble_peer_connected()) return 1;
    if (cf_bt_action == CFBT_FORGET) return 1;
    if (!cf_ble_running() || !cf_bt_allowed(cf_bt_action) || cf_bt_action == CFBT_KEEP) return 0;
    if (cf_bt_action == CFBT_UNLINK) return 1;
    cf_ble_status(status, sizeof status);
    if (cf_ble_ready() || cf_bt_status_is(status, "Connecting") || cf_bt_status_is(status, "Pairing / MIDI setup") ||
        cf_bt_status_is(status, "Disconnecting")) return 0;
    return cf_bt_action != CFBT_CONNECT || cf_ble_selected() < cf_ble_device_count();
}
static uint32_t cf_bt_hold_ms(void)
{ return !cf_ble_peer_connected() && cf_bt_action == CFBT_FORGET ? 2000u : 1000u; }
static void cf_bt_poll(void)
{
    if (!cf_bt_hold) return;
    if (cu.scr != SCR_GLO || cu.page[SCR_GLO] != GLO_OTG ||
        !((fm1_in.buttons >> panel.btn[B_SAVE]) & 1u) || !cf_bt_can_run() ||
        cf_bt_hold_peer != !!cf_ble_peer_connected()) { cf_bt_hold = 0; return; }
    if (cu.now - cf_bt_hold < cf_bt_hold_ms()) return;
    cf_bt_hold = 0;
    if (cf_bt_hold_peer) { cf_ble_disconnect(); return; }
    switch (cf_bt_action) {
    case CFBT_CONNECT: cf_message(cf_ble_connect() ? "Connecting..." : "Connection not ready"); break;
    case CFBT_SCAN: cf_ble_scan(); cf_message("Looking for MIDI keyboards"); break;
    case CFBT_UNLINK: cf_ble_disconnect(); cf_message("Disconnecting..."); break;
    case CFBT_FORGET: cf_ble_forget(); cf_message("BLE pairing cleared"); break;
    default: break;
    }
}

/* --------------------------------------------------------------- knobs --- */
static const char *const Q_NAME[3] = {"Off", "Basic", "Full"};

static void kfmt(char *b, uint32_t n, const char *s) { str_cpy(b, s, n); }
static void kint(char *b, int v, const char *unit)
{
    char t[12];
    int k = 0, neg = v < 0, i;
    unsigned u = (unsigned)(neg ? -v : v);
    do {
        t[k++] = (char)('0' + u % 10u);
        u /= 10u;
    } while (u && k < 10);
    i = 0;
    if (neg)
        b[i++] = '-';
    while (k)
        b[i++] = t[--k];
    while (unit && *unit && i < 13)
        b[i++] = *unit++;
    b[i] = 0;
}
static void kpc(char *b, int pc)
{
    char n[4];
    cf_pc_name(pc, &cu_spell, n);
    fb_signs(n, b, 8);
}

#include "cf_edit.c"                             /* (the ENV and EDIT screens' engine side) */
#include "cf_fxui.c"                             /* (the FX screen's controls) */
#include "cf_sequi.c"                            /* (the SEQUENCER screens' controls) */
#include "cf_liveui.c"                           /* (Custom Edition: FX held, effects under the keys) */
#include "cf_loopui.c"                           /* (.. the looper) */
#include "cf_find.c"                             /* (Custom Edition: SEL's second page, which chord is it?) */
#include "cf_breath.c"                           /* (.. the breath they all go by) */
#include "cf_drone.c"                            /* (Custom Edition: the drone) */
#include "cf_dronev.c"                           /* (.. its picture) */
#include "cf_night.c"                            /* (.. the garden at night, and what lives in it) */
#include "cf_preset.c"                           /* (Custom Edition: everything kept, sixteen times) */
#include "cf_four.c"                             /* (.. the four on FX, ALGORITHM as the player wants it) */

/* EDIT's part keys, as printed on the unit: MONO (upper key 8) the bass, POLY (9) the chords, the next (10) the LAYER */
static uint32_t edit_key_part(int u) { return u == 8 ? CF_PART_BASS : u == 9 ? CF_PART_CHORD : CF_PART_LAYER; }
static uint32_t env_part(void)
{
    return cu.env_tgt == 2u ? CF_PART_BASS : cu.env_tgt == 3u ? CF_PART_LAYER : CF_PART_CHORD;
}
/* SAVE's pages: the chord's sound, the bass's, the LAYER's (the sequencer's third sound: the owner, 2026-10-19), then the
 * presets (cf_preset.c) */
#define CF_SAVE_NPG PRE_PAGE
static uint32_t cf_save_part(void) { return cu.page[SCR_SAVE] < CF_SAVE_NPG ? cu.page[SCR_SAVE] : 0u; }

/* the first chord button SEL can edit: the first that is not Off (Side has no Off) */
static uint8_t sel_first(void)
{
    uint8_t b = 0;
    while (b + 1u < CF_TOP_NBTN && cf_is_off(&cs.chord, b))
        b++;
    return b;
}

/* the chord button SEL edits (the callers leave Off alone: cf_is_off) */
static cf_form_t *sel_form(void)
{
    if (cs.chord.algo < CF_ALG_SIDE)
        return &cs.chord.top[cu.sel_btn < CF_TOP_NBTN ? cu.sel_btn : sel_first()];
    return &cs.chord.side[cu.sel_btn < CF_SIDE_NBTN ? cu.sel_btn : 0];
}

static void scr_knob_info(int k, cf_knob_t *o)   /* (cf_four.c ui_knob_info calls it) */
{
    o->bar = -1;
    switch (cu.scr) {
    case SCR_HOME:
        if (cs.chord.keys && k < 3) {            /* Keys: no KEY and SCALE to set; what a player reaches for instead */
            if (k == 0) {                        /* (the octave has its own buttons) */
                static const char *const SUS[3] = {"Off", "Half", "On"};
                kfmt(o->name, 12, "SUSTAIN");
                kfmt(o->val, 14, SUS[CF_KEYS_SUS(cs.chord.keys) % 3u]);
                o->dis = (uint8_t)(cu.arp_on || trk[sq_live_part()].p[P_VOICE] != V_POLY);
            } else if (k == 1) {
                kfmt(o->name, 12, "VELOCITY");
                kint(o->val, cs.vel, 0);
                o->bar = (int16_t)(cs.vel * 255 / 127);
            } else {
                kfmt(o->name, 12, "RELEASE");
                cf_env_fmt(o->val, 3, cf_env_val(CF_PART_CHORD, 3));
                o->bar = (int16_t)(cf_env_get(CF_PART_CHORD, 3) * 255 / 99);
            }
            break;
        }
        switch (k) {
        case 0: kfmt(o->name, 12, "QUANTIZE"); kfmt(o->val, 14, Q_NAME[ui_quantize()]); break;
        case 1:
            kfmt(o->name, 12, "KEY");
            kpc(o->val, cs.chord.tonic);
            o->dis = ui_quantize() == CF_Q_OFF;
            break;
        case 2:
            kfmt(o->name, 12, "SCALE");
            kfmt(o->val, 14, CF_SCALES[cs.chord.scale].shrt);
            o->dis = ui_quantize() == CF_Q_OFF;
            break;
        default:
            kfmt(o->name, 12, "GLIDE");          /* (the chord sound's own, 0.5: cf_play.c cfp_glide_g) */
            if (trk[CF_PART_CHORD].p[P_GLIDE] > 0)
                kint(o->val, (int)cfe_glide_ms(trk[CF_PART_CHORD].p[P_GLIDE]), "ms");
            else
                kfmt(o->val, 14, "Off");
            o->bar = (int16_t)(clampi(trk[CF_PART_CHORD].p[P_GLIDE], 0, 127) * 255 / 127);
            break;
        }
        break;
    case SCR_SEL: {
        cf_form_t *f = sel_form();
        if (fnd.on) {
            fnd_info(k, o);
            return;
        }
        if (cf_is_off(&cs.chord, cu.sel_btn)) {
            if (k == 0) {
                kfmt(o->name, 12, "BUTTON");
                kfmt(o->val, 14, "Hold");
            }
            return;
        }
        switch (k) {
        case 0: kfmt(o->name, 12, "TYPE"); kfmt(o->val, 14, cf_type_name(f->type)); break;
        case 1: kfmt(o->name, 12, "ADD"); kfmt(o->val, 14, cf_adds_name(cf_adds_index(f->add))); break;
        case 2:
            kfmt(o->name, 12, "INV");             /* (a knob cell holds 8 characters) */
            kfmt(o->val, 14, cx.flags & CX_AUTO ? "All auto" : f->inv == CF_INV_AUTO ? "Auto" : f->inv == 0 ? "Root" : f->inv == 1 ? "1st" : f->inv == 2 ? "2nd" : "3rd");
            break;
        default: {
            static const char *const DEG[] = {"Root", "2nd tone", "3rd tone", "4th tone", "5th tone", "6th tone"};
            kfmt(o->name, 12, "BASS");
            kfmt(o->val, 14, DEG[f->bass < 6 ? f->bass : 0]);
            break;
        }
        }
        break;
    }
    case SCR_ENV: {
        static const char *const N[4] = {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"};
        int v = cf_env_get(env_part(), k);
        kfmt(o->name, 12, N[k]);
        cf_env_fmt(o->val, k, cf_env_val(env_part(), k));
        o->bar = (int16_t)(v * 255 / 99);
        break;
    }
    case SCR_EDIT:
        if (!cfe_info(cu.edit_part, cu.edit_sec, cu.page[SCR_EDIT], (uint32_t)k, o->name, o->val, &o->bar))
            o->name[0] = 0;
        break;
    case SCR_FX:
        cfx_knob_info(k, o);
        break;
    case SCR_BASS:
        switch (k) {
        case 0: kfmt(o->name, 12, "BASS"); kfmt(o->val, 14, cs.bass_on ? "On" : "Off"); break;
        case 1:
            kfmt(o->name, 12, "LEVEL");
            kint(o->val, cs.bass_level * 100 / 127, "%");
            o->bar = (int16_t)(cs.bass_level * 255 / 127);
            break;
        case 2:
            kfmt(o->name, 12, "OCTAVE");
            kint(o->val, cs.bass_oct, 0);
            if (cs.bass_oct > 0)
                o->val[0] = '+', kint(o->val + 1, cs.bass_oct, 0);
            break;
        default: kfmt(o->name, 12, "OCTAVER"); kfmt(o->val, 14, cs.octaver ? "On" : "Off"); break;
        }
        break;
    case SCR_SAVE: {
        uint32_t part = cf_save_part();
        if (pre_page()) {
            pre_info(k, o);
            return;
        }
        if (k == 0) {
            kfmt(o->name, 12, "SAVE AS");
            kfmt(o->val, 14, cu.save_new ? "New" : "Replace");
            o->dis = cf_snd[part].kind == PK_INIT;     /* (INIT: only as new) */
        } else if (k == 1) {
            kfmt(o->name, 12, "LETTER");
            kint(o->val, cu.save_cur + 1, 0);
        } else if (k == 2) {
            char ch = cu.save_name[cu.save_cur];
            kfmt(o->name, 12, "CHAR");
            if (!ch || ch == ' ')
                kfmt(o->val, 14, "space");
            else
                o->val[0] = ch, o->val[1] = 0;
        } else {                                 /* ACTION: Save, or Delete (your sounds only) */
            kfmt(o->name, 12, "ACTION");
            kfmt(o->val, 14, cu.save_del ? "Delete" : "Save");
            o->dis = cf_snd[part].kind != PK_USER;
        }
        if (cu.save_del && k < 3)                /* (deleting: the name and the way do not matter) */
            o->dis = 1;
        break;
    }
    case SCR_ARP:
        if (cu.page[SCR_ARP] == 0) {             /* Pattern: ON/OFF MODE OCTAVE RATE */
            switch (k) {
            case 0: kfmt(o->name, 12, "ON/OFF"); kfmt(o->val, 14, cu.arp_on ? "On" : "Off"); break;
            case 1: kfmt(o->name, 12, "MODE"); kfmt(o->val, 14, ui_arp_name(1)); break;
            case 2: kfmt(o->name, 12, "OCTAVE"); kint(o->val, cs.arp.oct, 0); break;
            default:
                kfmt(o->name, 12, "RATE");
                if (CF_ARP_STRUMMING(cs.arp.mode))   /* (Strum: the time between its notes) */
                    kint(o->val, cs.arp.strum_ms, " ms");
                else
                    kfmt(o->val, 14, CF_ARP_RATE[cs.arp.rate % CF_ARP_NRATES]);
                break;
            }
        } else if (cu.page[SCR_ARP] == 2) {      /* Changes: a phrase with other endings: how often, which */
            if (k == 0) {
                kfmt(o->name, 12, "CHANGE");
                kint(o->val, cx.arp_change, "%");
                o->bar = (int16_t)(cx.arp_change * 255 / 100);
            } else if (k == 1) {
                kfmt(o->name, 12, "SEED");
                kint(o->val, cx.arp_seed, 0);
            }
        } else {                                 /* Feel: TEMPO GATE SWING LATCH (Strum: held, no swing: dim) */
            int strum = CF_ARP_STRUMMING(cs.arp.mode);
            switch (k) {
            case 0:
                kfmt(o->name, 12, "TEMPO");
                kint(o->val, cs.bpm, 0);
                o->dis = cf_sn.ext_clock;        /* (MIDI clock in: the clock's tempo) */
                break;
            case 1:
                kfmt(o->name, 12, "GATE");
                kint(o->val, cs.arp.gate, "%");
                o->bar = (int16_t)((cs.arp.gate - 20) * 255 / 80);
                o->dis = (uint8_t)strum;
                break;
            case 2:
                kfmt(o->name, 12, "SWING");
                kint(o->val, cs.arp.swing, "%");
                o->bar = (int16_t)((cs.arp.swing - 50) * 255 / 25);
                o->dis = (uint8_t)strum;
                break;
            default: kfmt(o->name, 12, "LATCH"); kfmt(o->val, 14, cs.arp.latch ? "On" : "Off"); break;
            }
        }
        break;
    case SCR_DRONE: drn_knob_info(k, o); break;
    case SCR_SEQ:
    case SCR_SQ:
    case SCR_SQED: sq_knob_info(k, o); break;
    case SCR_GLO:
        switch (cu.page[SCR_GLO]) {
        case GLO_OTG: /* independent USB port role and Bluetooth link */
            if (k == 0) {
                static const char *const USB[3] = {"Auto", "Keyboard", "Computer"};
                kfmt(o->name, 12, "USB");
                kfmt(o->val, 14, USB[cf_usb_host_mode()]);
            } else if (k == 1) {
                static const char *const BT[3] = {"Off", "Phone/PC", "Keyboard"};
                kfmt(o->name, 12, "BLE");
                kfmt(o->val, 14, BT[cf_ble_mode() % 3u]);
            } else if (k == 2) {
                kfmt(o->name, 12, "DEVICE");
                if (cf_ble_selected() < cf_ble_device_count())
                    kint(o->val, (int)cf_ble_selected() + 1, 0);
                else kfmt(o->val, 14, "--");
                o->dis = (uint8_t)(cf_ble_mode() != 2u || !cf_ble_device_count());
            } else {
                kfmt(o->name, 12, "ACTION");
                kfmt(o->val, 14, CF_BT_ACTION[cf_bt_action]);
                o->dis = (uint8_t)!cf_bt_can_run();
            }
            break;
        case GLO_MIX: {                          /* how loud each part is */
            static const char *const PART[4] = {"CHORDS", "BASS", "DRONE", "DRUMS"};
            int v = mix_at(k);
            kfmt(o->name, 12, PART[k & 3]);
            kint(o->val, v, "%");
            o->bar = (int16_t)(v * 255 / 100);
            break;
        }
        case GLO_LOOK:
            if (k == 0) { kfmt(o->name, 12, "THEME"); kfmt(o->val, 14, CF_THEME_NAME[CF_THEME_OF(cs.accent)]); }
            if (k == 1) { kfmt(o->name, 12, "COLOR"); kfmt(o->val, 14, CF_COLORS[CF_COLOR_OF(cs.accent)].name); }
            if (k == 2) {
                kfmt(o->name, 12, "BACKDROP");
                kfmt(o->val, 14, CF_BD_NAME[cs.backdrop % FL_NBD]);
            }
            if (k == 3)
                ngt_info(o);
            break;
        case GLO_MIDI: /* MIDI: out on or off, the clock in (the channels: their own page, four of them since the sequencer's
                 * LAYER and DRUMS) */
            if (k == 0) { kfmt(o->name, 12, "MIDI OUT"); kfmt(o->val, 14, cs.midi_out ? "On" : "Off"); }
            if (k == 1) {                        /* MIDI clock: In (its tempo, its start / stop) or Out (the unit's) */
                kfmt(o->name, 12, "CLOCK");
                kfmt(o->val, 14, cs.clock_in == 2u ? "Out" : !cs.clock_in ? "Off" : cf_sn.ext_clock ? "In: lock" : "In");
            }
            if (k == 2) {                        /* an outside keyboard's notes (0.5): the FM-1's keys, roots, Direct */
                static const char *const NI[CF_NI_N] = {"FM-1 keys", "Roots", "Direct"};
                kfmt(o->name, 12, "NOTES IN");
                kfmt(o->val, 14, NI[cs.notes_in % CF_NI_N]);
            }
            if (k == 3) {                        /* the channel FM-1 keys and Roots listen to (0.5.1; Direct: CHORD and
                                                  * BASS CH, on Channels) */
                kfmt(o->name, 12, "IN CH");
                if (cs.in_ch > CF_INCH_ALL)
                    kint(o->val, cs.in_ch - CF_INCH_ALL, 0);
                else
                    kfmt(o->val, 14, "All");
                o->dis = (uint8_t)(cs.notes_in == CF_NI_DIRECT);
            }
            break;
        case GLO_CHANNELS: /* Channels */
            if (k == 0) { kfmt(o->name, 12, "CHORD CH"); kint(o->val, cs.ch_chord + 1, 0); }
            if (k == 1) { kfmt(o->name, 12, "BASS CH"); kint(o->val, cs.ch_bass + 1, 0); }
            if (k == 2) { kfmt(o->name, 12, "LAYER CH"); kint(o->val, cs.ch_layer + 1, 0); }
            if (k == 3) { kfmt(o->name, 12, "DRUMS CH"); kint(o->val, cs.ch_drums + 1, 0); }
            break;
        case GLO_ALGO: algo_pick_info(k, o); break;
        case GLO_MORE: /* where the chord buttons are (HOLD held latches them); K4 the first step of a reset */
            if (k == 0) { kfmt(o->name, 12, "LAYOUT"); kfmt(o->val, 14, cs.chord.algo >= CF_ALG_SIDE ? "Side" : "Top"); }
            if (k == 1) {
                static const char *const GD[3] = {"Still", "Breathes", "Golden"};
                kfmt(o->name, 12, "GARDEN");
                kfmt(o->val, 14, GD[ngt_garden()]);
            }
            if (k == 2) { kfmt(o->name, 12, "BOOT SND"); kfmt(o->val, 14, cs.boot_sound ? "On" : "Off"); }
            if (k == 3) {
                kfmt(o->name, 12, "ACTION");
                kfmt(o->val, 14, cfr.arm ? "Reset" : "Keep");
            }
            break;
        default: /* Play */
            if (k == 0) {
                kfmt(o->name, 12, "VELOCITY");
                kint(o->val, cs.vel, 0);
                o->bar = (int16_t)(cs.vel * 255 / 127);
            }
            if (k == 1) {
                kfmt(o->name, 12, "GLIDE");
                kfmt(o->val, 14, cs.glide_always ? "Always" : "Legato");
            }
            if (k == 2) {
                static const char *const LT[CF_LIT_NEXT + 1] = {"Played", "Key note", "Next"};
                kfmt(o->name, 12, "LIGHTS");
                kfmt(o->val, 14, LT[cs.lights % (CF_LIT_NEXT + 1)]);
            }
            if (k == 3) {
                static const char *const RT[CF_NRT] = {"Wait", "Notes", "Slide", "Chord"};   /* (stored: STRIKE, MOVE) */
                kfmt(o->name, 12, "RETRIG");
                kfmt(o->val, 14, RT[cs.retrig % CF_NRT]);
            }
            break;
        }
        break;
    default:
        break;
    }
}

#define CF_MSG_QOFF "Quantize off: turn [KNOB1]"   /* (KEY or SCALE turned while they are dimmed) */
static void cf_xnotes_up_all(void);              /* (below: the outside notes held go up) */
/* GLOBAL > Mix: CHORDS (HOME's and the sequencer's), BASS, DRONE, DRUMS (the sequencer's and the drone's own), 0 .. 100. The
 * layers of LOOP keep theirs, on its own knob */
static int mix_at(int k)
{
    return k == 2 ? dru.v[DV_LEVEL] : ((k == 0 ? cs.level_chord : k == 1 ? cs.bass_level : cs.level_drums) * 100 + 63) / 127;
}
static void mix_turn(int k, int d)
{
    int v = clampi(mix_at(k) + d * 2, 0, 100), l = (v * 127 + 50) / 100;
    if (k == 0)
        cs.level_chord = (uint8_t)l;
    else if (k == 1)
        cs.bass_level = (uint8_t)l;
    else if (k == 2) {
        dru.v[DV_LEVEL] = (uint8_t)v;
        dru.used = 1;
        drn_by_hand(DV_LEVEL);
    } else {
        cs.level_drums = (uint8_t)l;
        dru.dvol = (uint8_t)v;
        sqd.used = 1;
    }
    cf_send_config();
}
static void ui_look_turn(int what, int d)        /* 0 THEME, 1 COLOR (the theme's own first), 2 BACKDROP: all go round */
{
    int t = CF_THEME_OF(cs.accent), c = CF_COLOR_OF(cs.accent);
    if (what == 0)
        do
            t = wrapi(t + d, CF_NTHEMES);
        while (!th_there(t));
    else if (what == 1)
        c = (wrapi((c + 1) % CF_NCOLORS + d, CF_NCOLORS) + CF_COL_OWN) % CF_NCOLORS;
    else
        bd_turn(d);
    cs.accent = (uint8_t)(t << 4 | c);
    cf_palette_build();
}
static void scr_knob_turn(int k, int d)
{
    CFU_ENCODER(3u + (uint32_t)k, d);
    cu.knob_ms[k] = cu.now ? cu.now : 1u;
    cu.knob_last = (uint8_t)k;
    switch (cu.scr) {
    case SCR_HOME:
        if (cs.chord.keys && k == 0) {
            cs.chord.keys = (uint8_t)((cs.chord.keys & ~6u) | (uint32_t)clampi((int)CF_KEYS_SUS(cs.chord.keys) + (d > 0 ? 1 : -1), 0, 2) << 1);
            if (trk[sq_live_part()].p[P_VOICE] != V_POLY)
                cf_message("Sustain: not for\na one-note sound");
        } else if (cs.chord.keys && k == 1)
            cs.vel = (uint8_t)clampi(cs.vel + d * 4, 1, 127);
        else if (cs.chord.keys && k == 2) {      /* (as on ENV: linked, the bass takes it too) */
            cf_env_step(CF_PART_CHORD, 3, d);
            cf_edited(0u);
            if (cs.env_link) {
                cf_env_follow();
                cf_edited(1u);
            }
        } else if (k == 0) {
            int q = clampi(ui_quantize() + d, CF_Q_OFF, CF_Q_FULL);
            if (q != ui_quantize()) {
                cs.chord.quantize = (uint8_t)q;
                if (q == CF_Q_FULL)              /* (M and D gave Dm: why, said once a turn) */
                    cf_message("Full: chords bend\nto fit the scale");
            }
            if (cs.chord.quantize != CF_Q_OFF && cu.pop == POP_MSG && !memcmp(cu.msg, CF_MSG_QOFF, sizeof CF_MSG_QOFF))
                cu.pop = POP_NONE;                /* (the hint below: done) */
        } else if (k == 1 && ui_quantize() != CF_Q_OFF)
            cs.chord.tonic = (uint8_t)wrapi(cs.chord.tonic + d, 12);
        else if (k == 2 && ui_quantize() != CF_Q_OFF)
            cs.chord.scale = (uint8_t)wrapi(cs.chord.scale + d, CF_NSCALES);
        else if (k == 1 || k == 2)                /* dimmed (QUANTIZE Off): it says what wakes it, every turn (the
                                                  * owner, 2026-10-20, after a reboot: "key и scale заблокировались") */
            cf_message(CF_MSG_QOFF);
        else if (k == 3) {
            /* GLIDE: the chord sound's (0.5, the owner: "Если переключается инструмент, глайд переключается на тот
             * что был у другого инструмента"): an edit of the sound, kept as the others are (a pattern's own sound:
             * in the pattern; SAVE) */
            /* steps of about a quarter more each: Off, 6, 13, 23, 33, 44, 57, 71, 87, 105, 131, 160, 192, 236, 285,
             * 349, 420, 510, 625, 768, 944, 1158, 1463 ms (voice.c's TIME: 1 + g^2 / 8 control blocks) */
            static const uint8_t GS[] = {0, 8, 12, 16, 19, 22, 25, 28, 31, 34, 38, 42, 46, 51, 56, 62, 68, 75, 83, 92,
                                         102, 113, 127};
            int g = trk[CF_PART_CHORD].p[P_GLIDE], i = 0;
            while (i + 1 < (int)NELEM(GS) && GS[i + 1] <= g)
                i++;
            if (d < 0 && GS[i] < g)
                i++;                             /* (a value between two steps: down goes to the lower) */
            g = GS[clampi(i + d, 0, (int)NELEM(GS) - 1)];
            fm1_irq_off();
            trk[CF_PART_CHORD].p[P_GLIDE] = (int16_t)g;
            fm1_irq_on();
            cf_edited(CF_PART_CHORD);
        }
        cu_spell_update();
        cf_send_config();
        break;
    case SCR_SEL: {
        cf_form_t *f = sel_form();
        if (fnd.on) {
            fnd_turn(k, d);
            break;
        }
        if (cf_is_off(&cs.chord, cu.sel_btn))
            break;
        if (k == 0)
            f->type = (uint8_t)wrapi(f->type + d, CF_NTYPES);
        else if (k == 1) {
            int i = cf_adds_index(f->add);
            f->add = CF_ADDS[wrapi((i < 0 ? 0 : i) + d, CF_NADDS)];
        } else if (k == 2) {                     /* one more to the left of Auto: all of them, their own kept, this one's as it
                                                  * was before the turn began */
            static uint32_t last;
            static int8_t was;
            static uint8_t btn;
            if (cu.now - last > 1500u || btn != cu.sel_btn)
                was = f->inv, btn = cu.sel_btn;
            last = cu.now;
            if (cx.flags & CX_AUTO) {
                if (d > 0) {
                    cx.flags &= (uint8_t)~CX_AUTO;
                    cf_message("Each button has its\nown inversion again");
                }
            } else if (d < 0 && f->inv == CF_INV_AUTO) {
                f->inv = was;
                cx.flags |= CX_AUTO;
                cf_message("All chords: Auto.\nTheir own are kept");
            } else
                f->inv = (int8_t)clampi(f->inv + d, CF_INV_AUTO, 3);
        } else
            f->bass = (uint8_t)clampi(f->bass + d, 0, 5);
        cf_send_config();
        break;
    }
    case SCR_ENV:
        if (cu.env_tgt == 3u) {                  /* the LAYER's own */
            cf_env_step(CF_PART_LAYER, k, d);
            cf_edited(2u);
            break;
        }
        if (cu.env_tgt) {                        /* (a turn on one's own page parts them, a turn on their common page */
            cf_env_part();                       /* joins them; to look at a page changes nothing) */
        } else if (!cs.env_link) {
            cs.env_link = 1;
            cf_env_follow();
        }
        if (cu.env_tgt != 2u)
            cf_env_step(CF_PART_CHORD, k, d);
        if (cu.env_tgt == 2u)
            cf_env_step(CF_PART_BASS, k, d);
        else if (cu.env_tgt == 0u)                   /* linked: the bass takes the chord's (all four: another sustain is
                                                      * another way down to it) */
            cf_env_follow();
        cf_edited(cu.env_tgt == 2u ? 1u : 0u);
        if (!cu.env_tgt)
            cf_edited(1u);
        break;
    case SCR_EDIT: {
        uint32_t was = cf_env_sum();
        cfe_turn(cu.edit_part, cu.edit_sec, cu.page[SCR_EDIT], (uint32_t)k, d);
        cf_edited(cu.edit_part);
        if (cu.edit_part == CF_PART_CHORD && cs.env_link)
            cf_env_follow();                     /* (linked: now, not first at the next power-on) */
        else if (cu.edit_part == CF_PART_BASS && was != cf_env_sum())
            cf_env_part();                       /* (the bass's envelope shaped by itself: its own from now on) */
        break;
    }
    case SCR_FX:
        cfx_knob_turn(k, d);
        break;
    case SCR_BASS:
        if (k == 0)
            cs.bass_on = (uint8_t)(d > 0);
        else if (k == 1)
            cs.bass_level = (uint8_t)clampi(cs.bass_level + d * 2, 0, 127);
        else if (k == 2)
            cs.bass_oct = (int8_t)clampi(cs.bass_oct + d, -2, 2);
        else
            cs.octaver = (uint8_t)(d > 0);
        cf_send_config();
        break;
    case SCR_SAVE: {
        uint32_t part = cf_save_part(), n;
        if (pre_page()) {
            pre_knob(k, d);
            return;
        }
        if (k == 0 && cf_snd[part].kind != PK_INIT) {
            cu.save_new = (uint8_t)(d > 0);
            cf_save_name_init();
        } else if (k == 1) {
            cu.save_cur = (uint8_t)clampi(cu.save_cur + d, 0, 11);
            for (n = str_len(cu.save_name); n <= cu.save_cur; n++)   /* (past the end: spaces up to it) */
                cu.save_name[n] = ' ';
            cu.save_name[n > str_len(cu.save_name) ? n : str_len(cu.save_name)] = 0;
        } else if (k == 3) {
            cu.save_del = (uint8_t)(d > 0 && cf_snd[part].kind == PK_USER);
        } else if (k == 2) {
            const char *p;
            int i, nc = (int)sizeof CF_NAME_CHARS - 1;
            char ch = cu.save_name[cu.save_cur] ? cu.save_name[cu.save_cur] : ' ';
            for (p = CF_NAME_CHARS; *p && *p != ch; p++)
                ;
            i = *p ? (int)(p - CF_NAME_CHARS) : 0;
            cu.save_name[cu.save_cur] = CF_NAME_CHARS[wrapi(i + d, nc)];
            if (cu.save_cur >= str_len(cu.save_name))
                cu.save_name[cu.save_cur + 1u] = 0;
        }
        break;
    }
    case SCR_ARP:
        if (cu.page[SCR_ARP] == 0) {
            if (k == 0)
                cu.arp_on = (uint8_t)(d > 0);
            else if (k == 1) {
#if CF_EVENT_DIAG
                int old_mode = cs.arp.mode;
#endif
                ui_arp_mode_turn(d);
#if CF_EVENT_DIAG
                if (old_mode != cs.arp.mode) {
                    cf_diag_start(old_mode, cs.arp.mode, fm1_ms);
                    CFD_EVENT(CFD_MAIN, CFD_CONTEXT, 1, cs.snd[0] | (uint32_t)cs.snd[1] << 16,
                              cs.bpm | (uint32_t)cs.clock_in << 16 | (uint32_t)cu.arp_on << 24);
                    CFD_EVENT(CFD_MAIN, CFD_CONTEXT, 2,
                              cs.arp.rate | (uint32_t)cs.arp.gate << 8 | (uint32_t)cs.arp.swing << 16 | (uint32_t)cs.arp.oct << 24,
                              cs.arp.strum_ms | (uint32_t)cs.arp.latch << 8);
                }
#endif
            } else if (k == 2)
                cs.arp.oct = (uint8_t)clampi(cs.arp.oct + d, 1, 4);
            else if (CF_ARP_STRUMMING(cs.arp.mode))
                cs.arp.strum_ms = (uint8_t)clampi(cs.arp.strum_ms + d * (cs.arp.strum_ms < 40 ? 1 : 5), 5, 250);
            else
                cs.arp.rate = (uint8_t)clampi(cs.arp.rate + d, 0, (int)CF_ARP_NRATES - 1);
        } else if (cu.page[SCR_ARP] == 2) {
            if (k == 0)
                cx.arp_change = (uint8_t)clampi(cx.arp_change + d * 5, 0, 100);
            if (k == 1)
                cx.arp_seed = (uint8_t)(wrapi(cx.arp_seed - 1 + d, 99) + 1);
        } else {
            if (k == 0 && !cf_sn.ext_clock) {
                cs.bpm = (uint16_t)clampi(cs.bpm + d, 30, 300);
                cf_send_metro();
            } else if (k == 1) {
                cs.arp.gate = (uint8_t)clampi(cs.arp.gate + d * 5, 20, 100);
            } else if (k == 2) {
                cs.arp.swing = (uint8_t)clampi(cs.arp.swing + d, 50, 75);
            } else if (k == 3) {
                cs.arp.latch = (uint8_t)(d > 0);
            }
        }
        cf_send_config();
        break;
    case SCR_DRONE: drn_knob_turn(k, d); break;
    case SCR_SEQ:
    case SCR_SQ:
    case SCR_SQED: sq_knob_turn(k, d); break;
    case SCR_GLO:
        switch (cu.page[SCR_GLO]) {
        case GLO_OTG:
            cf_bt_hold = 0;                      /* a new choice cancels an in-flight confirmation */
            if (k == 0) {
                int pos = cf_usb_host_mode() == CF_USB_COMPUTER ? 0 : (int)cf_usb_host_mode() + 1;
                pos = clampi(pos + (d > 0 ? 1 : -1), 0, 2);
                cf_usb_host_set(pos ? (uint32_t)(pos - 1) : CF_USB_COMPUTER);
                cf_usb_keep(cf_usb_host_mode());
            }
            else if (k == 1) {
                if (!cf_ble_set((uint32_t)clampi((int)cf_ble_mode() + (d > 0 ? 1 : -1), 0, 2)))
                    cf_message("BLE unavailable");
                cf_bt_action = cf_ble_mode() == CF_BLE_KEYBOARD ? CFBT_CONNECT : CFBT_KEEP;
            } else if (k == 2 && cf_ble_mode() == CF_BLE_KEYBOARD) cf_ble_select(d);
            else if (k == 3) {
                do { cf_bt_action = (uint8_t)wrapi((int)cf_bt_action + (d > 0 ? 1 : -1), CFBT_NACTION); }
                while (!cf_bt_allowed(cf_bt_action));
            }
            break;
        case GLO_MIX: mix_turn(k, d); break;
        case GLO_LOOK:
            if (k < 3)
                ui_look_turn(k, d);
            else
                ngt_knob(d);
            break;
        case GLO_MIDI:
            if (k == 0)
                cs.midi_out = (uint8_t)(d > 0);
            if (k == 1)                          /* Off, In, Out */
                cs.clock_in = (uint8_t)clampi(cs.clock_in + (d > 0 ? 1 : -1), 0, 2);
            if (k == 2 || k == 3)                /* (the outside notes held go up first: cf_xnotes_up_all) */
                cf_xnotes_up_all();
            if (k == 2)                          /* FM-1 keys, Roots, Direct */
                cs.notes_in = (uint8_t)wrapi(cs.notes_in + (d > 0 ? 1 : -1), CF_NI_N);
            if (k == 3 && cs.notes_in != CF_NI_DIRECT)   /* All, 1 .. 16 */
                cs.in_ch = (uint8_t)clampi(cs.in_ch + d, CF_INCH_ALL, CF_INCH_ALL + 16);
            cf_send_config();
            break;
        case GLO_CHANNELS:
            if (k == 0)
                cs.ch_chord = (uint8_t)clampi(cs.ch_chord + d, 0, 15);
            if (k == 1)
                cs.ch_bass = (uint8_t)clampi(cs.ch_bass + d, 0, 15);
            if (k == 2)
                cs.ch_layer = (uint8_t)clampi(cs.ch_layer + d, 0, 15);
            if (k == 3)
                cs.ch_drums = (uint8_t)clampi(cs.ch_drums + d, 0, 15);
            cf_send_config();
            break;
        case GLO_ALGO: algo_pick(k, d); break;
        case GLO_MORE:
            if (k == 0)
                ui_layout((d > 0 ? CF_ALG_SIDE : CF_ALG_TOP) | (cs.chord.algo & 1u));
            if (k == 1)
                ngt_garden_turn(d);
            if (k == 2) {
                cs.boot_sound = (uint8_t)(d > 0);
                if (cs.boot_sound)
                    cf_boot_go = 1;              /* (heard as it is set) */
            }
            if (k == 3 && !cfr.go) {             /* ACTION arms it (the steps after: SAVE) */
                cfr.arm = d > 0;
                cfr.fin = 0;
                cfr.hold = 0;
            }
            break;
        default:
            if (k == 0)
                cs.vel = (uint8_t)clampi(cs.vel + d * 4, 1, 127);
            if (k == 1)
                cs.glide_always = (uint8_t)(d > 0);
            if (k == 2)
                cs.lights = (uint8_t)clampi(cs.lights + (d > 0 ? 1 : -1), 0, CF_LIT_NEXT);
            if (k == 3)
                {                        /* Wait, Move, Strike: from holding the chord to striking it */
                    static const uint8_t ORD[CF_NRT] = {CF_RT_WAIT, CF_RT_MOVE, CF_RT_STRIKE, CF_RT_CHORD};
                    int i = 0;
                    while (i < CF_NRT - 1 && ORD[i] != cs.retrig)
                        i++;
                    cs.retrig = ORD[clampi(i + (d > 0 ? 1 : -1), 0, CF_NRT - 1)];
                }
            cf_send_config();
            break;
        }
        break;
    default:
        break;
    }
}

/* --------------------------------------------------------- the left side --- */
static void cf_pop(uint32_t kind, uint32_t ms)
{
    squ.help = dru.help = pre.help = 0;          /* (a hand is on something: the card has been read) */
    cu.pop = (uint8_t)kind;
    cu.pop_until = cu.now + ms;
}
static void cf_message(const char *s)
{
    uint32_t i;
    str_cpy(cu.msg, s, sizeof cu.msg);
    for (i = 0; cu.msg[i] && cu.msg[i] != '\n'; i++)
        ;
    cf_pop(POP_MSG, cu.msg[i] ? 2000u : 1200u);  /* (two lines: longer to read; 2 s, as the first take's hint) */
}
/* GLO on a screen with a help card: it opens and closes, and no popup is left lying on it */
static void cf_help(uint8_t *up)
{
    *up ^= 1u;
    cu.pop = POP_NONE;
}
/* what the kept files (upreset.c, fm6_store.c) say goes into the message popup */
static void ui_message(const char *s) { cf_message(s); }
static void ui_say(const char *a, const char *b)
{
    char m[24];
    str_cpy(m, a, sizeof m);
    str_cpy(m + str_len(m), b, (uint32_t)(sizeof m - str_len(m)));
    cf_message(m);
}

static uint32_t screen_pages(uint32_t scr)
{
    if (scr == SCR_GLO)
        return GLO_NPAGE;                        /* Display, Garden, MIDI, OTG & BLE, Channels, Play, Controls, Reset (cf_state.h) */
    if (scr == SCR_ENV)
        return 4u;                               /* chord + bass (linked: the bass follows), chord, bass, the LAYER */
    if (scr == SCR_FX)
        return CFX_N;                            /* the effects along the chain */
    if (scr == SCR_DRONE)
        return DRN_NPAGE;
    if (scr == SCR_ARP)
        return cs.arp.mode == CF_ARP_GARDEN && GARDEN_VARIES(cx.arp_style) ? 3u : 2u;   /* Pattern, Feel, Changes */
    if (scr == SCR_SAVE)
        return pre_page() ? 1u : CF_SAVE_NPG;    /* the presets; from EDIT the chord's sound, the bass's, the LAYER's (a
                                                  * pattern's copy: OCT+ held on the SEQUENCER, cf_sequi.c) */
    if (scr == SCR_EDIT)
        return cfe_npages(cu.edit_part, cu.edit_sec);
    return 1u;
}
static uint8_t *ui_page(void)                    /* the one that is up on this screen */
{
    return cu.scr == SCR_ENV ? &cu.env_tgt : cu.scr == SCR_FX ? &cu.fx_pos : cu.scr == SCR_DRONE ? &dru.page : &cu.page[cu.scr];
}
static int sel_two(void)                         /* SEL with chord buttons: a button's chord, and the finder */
{
    return cu.scr == SCR_SEL && !(fnd.on ? fnd.was : cs.chord.keys);
}
static int ui_pages(int *at)
{
    int n = (int)screen_pages(cu.scr);
    *at = 0;
    if (lvu.up || four.on)                       /* (the knobs are the effects') */
        return 1;
    if (cu.scr == SCR_SEQ || cu.scr == SCR_SQ) {
        *at = cu.scr == SCR_SQ;
        return 2;
    }
    if (sel_two()) {
        *at = fnd.on;
        return 2;
    }
    if (n > 1)
        *at = *ui_page();
    return n;
}
static const char *ui_page_name(int i)
{
    static const char *const SEL[2] = {"Button", "Finder"}, *const SQ[2] = {"Loop", "Song"};
    static const char *const ENV[4] = {"Both", "Chord", "Bass", "Layer"}, *const ARP[3] = {"Pattern", "Feel", "Changes"};
    switch (cu.scr) {
    case SCR_GLO: return GLO_PAGE[i % GLO_NPAGE];
    case SCR_ENV: return ENV[i & 3];
    case SCR_SAVE: return ENV[1 + i % 3];
    case SCR_ARP: return ARP[i % 3];
    case SCR_FX: return CFX_NAME[cs.fx.order[i % CFX_N] % CFX_N];
    case SCR_DRONE: return DRN_PAGE[i % DRN_NPAGE];
    case SCR_SEL: return SEL[i & 1];
    case SCR_EDIT: return cfe_page_title(cu.edit_part, cu.edit_sec, (uint32_t)i);
    default: return SQ[i & 1];
    }
}

static void ui_select(int d)                     /* SELECT: the bass sound, or a screen's page */
{
    CFU_ENCODER(0u, d);
    if (four.on) {                               /* the four are up: on to the whole chain of effects */
        four.on = 0;
        four.from = cu.scr;
        ui_open(SCR_FX);
        return;
    }
    if (cu.scr == SCR_SEQ || cu.scr == SCR_SQ) { /* LOOP: its layer. SEQUENCER: the top row, the patterns A..J and
                                                  * the song (0.7, knob swap B: the upper knob turns the top row, the
                                                  * owner's pick) */
        sq_algo(d);
        return;
    }
    if (cu.scr == SCR_SQED) {                    /* a track: its step (DRUMS: its bar) */
        sq_carry_turn(d);
        return;
    }
    if (screen_pages(cu.scr) > 1u) {             /* pages of knobs: they go round */
        uint8_t *p = ui_page();
        *p = (uint8_t)wrapi(*p + d, (int)screen_pages(cu.scr));
        cv_turned(d);
        dru.help = 0;
        if (cu.scr == SCR_ENV || cu.scr == SCR_SAVE)
            cf_send_config();                    /* (the LAYER's page: the keys play its sound) */
        if (cu.scr == SCR_SAVE) {                /* the other part: its sound, its name */
            uint32_t part = cf_save_part();
            cu.save_del = 0;
            cu.save_new = cf_snd[part].kind == PK_INIT || !(cu.edited[part] || cf_snd[part].kind == PK_USER);
            cf_save_name_init();
            cu.save_hold = 0;
        }
        return;
    }
    if (sel_two()) {                             /* SEL: the button's chord (its key picks it), which chord is it? */
        if (!fnd.on)
            fnd.keys = 0;
        fnd_open(!fnd.on);
        cv_turned(d);
        return;
    }
    if (cu.scr == SCR_SEL) {
        fnd.keys = 0;
        return;
    }
    if (sq_free()) {                             /* (over LOOP's own there is no bass: as PRESETS) */
        sq_snd_say(sq_cur_pat(), sq_live_part(), d);
        return;
    }
    cf_snd_step(CF_PART_BASS, d);
    if (cs.env_link)
        cf_env_follow();
    ui_snd_heard(CF_PART_BASS);
    cf_pop(POP_SOUND_BASS, 1200);
}
static void ui_presets(int d)                    /* PRESETS: the chord sound (a sequencer's track open: its sound) */
{
    CFU_ENCODER(2u, d);
    if (cu.scr == SCR_DRONE) {
        drn_presets(d);
        return;
    }
    if (pre_page()) {
        pre_turn(d);
        return;
    }
    if (cu.scr == SCR_SQED || cu.scr == SCR_SEQ || (cu.scr == SCR_SQ && squ.pat < SQ_NPAT)) {
        sq_presets(d);                           /* (the pattern's own sound for the frame's track: 0.5) */
        return;
    }
    if (sq_free()) {                             /* over LOOP's own the hands are on its next layer: the sound that gets */
        sq_snd_say(sq_cur_pat(), sq_live_part(), d);
        return;
    }
    cf_snd_step(CF_PART_CHORD, d);
    if (cs.env_link)                             /* linked: the bass takes the new sound's envelope */
        cf_env_follow();
    ui_snd_heard(CF_PART_CHORD);
    cf_pop(POP_SOUND_CHORD, 1200);
}
/* the chord buttons' layout: Top (the upper row) or Side (the first keys), each with Lock or without. GLO > Controls;
 * HOLD's key held turns Lock (cf_lock_poll) */
static void ui_layout(uint32_t algo)
{
    if (algo >= CF_NALGS || algo == cs.chord.algo)
        return;
    cs.chord.algo = (uint8_t)algo;
    cu.sel_btn = algo >= CF_ALG_SIDE ? 0u : sel_first();
    cf_send_config();
}
static void ui_keys(int on)                      /* the keys play chords, or are plain Keys: HOME pressed on HOME */
{
    if (cs.chord.keys)
        cx.flags = (uint8_t)((cx.flags & ~CX_SUS) | CF_KEYS_SUS(cs.chord.keys) << 4);
    cs.chord.keys = (uint8_t)(on ? 1u | (cx.flags & CX_SUS) >> 3 : 0u);
    cu_spell_update();
    cf_send_config();
    cf_pop(POP_ALGO, 2200);
}
/* Keys, on HOME: SEL held, the upper keys are chord types, as in the chord mode: every key plays that one from there on,
 * built on itself; the same again, or HOLD's key: single notes. M and m7 one after the other, both down, make 7. SEL
 * tapped opens the chord finder, as it comes up */
static struct { uint32_t mine; uint8_t down, used, last; } kch;   /* (mine: keys that picked, no note's as they come up) */
static int kch_held(void) { return cs.chord.keys && cu.scr == SCR_HOME && (fm1_in.buttons >> panel.btn[B_SCL] & 1u); }
static int kch_key(int key, int down)            /* 1: it picked */
{
    uint32_t n = (uint32_t)cf_key_place(key) + 1u, was = cs.chord.keys >> CF_KEYS_CH;
    if (!down) {
        int mine = (int)(kch.mine >> key & 1u);
        kch.mine &= ~(1u << key);
        return mine;
    }
    if (!cf_key_is_upper(key) || !kch_held())
        return 0;
    kch.used = 1;
    if (kch.mine) {
        cf_form_t two[2] = {cs.chord.top[kch.last], cs.chord.top[n - 1u]}, f = cf_merge_forms(two, 2);
        if (f.type == CF_T_MAJ && f.add == CF_A_b7)
            n = CF_KEYS_7;
    }
    kch.mine |= 1u << key;
    kch.last = (uint8_t)cf_key_place(key);
    if (n == was || (n <= CF_TOP_NBTN && cs.chord.top[n - 1u].add == CF_OFF_ADD))
        n = 0;
    cs.chord.keys = (uint8_t)((cs.chord.keys & 7u) | n << CF_KEYS_CH);
    cf_send_config();
    return 1;
}
static void kch_name(char *b)                    /* "M7", "" without */
{
    cf_form_t f;
    b[0] = 0;
    if (cf_keys_form(&cs.chord, &f))
        cf_form_label(&f, b);
    for (; *b; b++)                              /* (its small digits big, as a line of text has them) */
        if (*b >= 0x10 && *b < 0x1C)
            *b = CF_LABEL_SIGN(*b);
}
static void kch_poll(void)
{
    uint32_t k, lost = kch.mine & ~cu.pkeys;
    for (k = 0; lost >> k; k++)                  /* (one that came up unseen) */
        if (lost >> k & 1u)
            kch_key((int)k, 0);
    if (!kch.down || (fm1_in.buttons >> panel.btn[B_SCL] & 1u))
        return;
    kch.down = 0;
    if (!kch.used && cu.scr == SCR_HOME) {
        ui_open(SCR_SEL);
        fnd_open(1);
    }
}
static int kch_keycap(int key, cf_keycap_t *o)   /* SEL held: the upper row as the chord mode has it */
{
    int i = cf_key_place(key);
    if (!cf_key_is_upper(key) || !kch.down || !kch_held())
        return 0;
    o->btn = 1;
    if (cs.chord.top[i].add == CF_OFF_ADD)
        str_cpy(o->top, "OFF", 8);
    else
        cf_form_label(&cs.chord.top[i], o->top);
    o->style = cs.chord.keys >> CF_KEYS_CH == i + 1 ? KC_ON : KC_BTN;
    return 1;
}
/* HOME on HOME: tapped, Keys or chords, as it comes up; held, the DRONE. Not while an octave button is down with it:
 * OCT-, OCT+ and HOME held are the way into update mode (cf_shim.c) */
#define CF_DRONE_MS 700u
static uint32_t cu_home_ms;                      /* when it went down, 0: it is not */
static void cf_home_poll(void)
{
    uint32_t b = fm1_in.buttons;

    if (cu.scr != SCR_SEL)
        fnd_open(0);
    if (!cu_home_ms)
        return;
    if (cu.scr != SCR_HOME || ((b >> panel.btn[B_OCTDN]) & 1u) || ((b >> panel.btn[B_OCTUP]) & 1u)) {
        cu_home_ms = 0;
        return;
    }
    if ((b >> panel.btn[B_HOME]) & 1u) {
        if (cu.now - cu_home_ms >= CF_DRONE_MS) {
            cu_home_ms = 0;
            cu.pop = POP_NONE;
            ui_open(SCR_DRONE);
        }
        return;
    }
    if (cu_home_ms - cu_home_in >= 600u)         /* (HOME twice to be sure of it: the second does nothing) */
        ui_keys(!cs.chord.keys);
    cu_home_ms = 0;
}
static uint32_t algo_asked;                      /* when it was turned with nothing to do */
static void ui_algo(int d)                       /* ALGORITHM: the player's own (FX: moves the effect) */
{
    CFU_ENCODER(1u, d);
    if (cu.scr == SCR_FX) {
        cfx_move(d);
        return;
    }
    if (cu.scr == SCR_SEQ || cu.scr == SCR_SQ) { /* LOOP: its layer. SEQUENCER: the frame in the list under the tabs, the
                                                  * track (the song: the place) (0.7: it was SELECT's) */
        sq_pick(d);
        return;
    }
    /* Custom Edition: what GLO > ALGO says. (It turned through Top, Side and their Locks: they are set once, on GLO >
     * Controls, and the knob is free) */
    {
        uint32_t c = algo_at(algo_place());
        if (!c) {
            cf_message(cu.scr == SCR_GLO && cu.page[SCR_GLO] == GLO_ALGO ? "Your knob: choose below\nwhat it turns" :
                       "Your knob: press [GLO]\nto choose what it turns");
            algo_asked = cu.now | 1u;            /* (GLO now opens there, from any screen: ui_button) */
            return;
        }
        if (cu.pop == POP_MSG)                   /* (what was said before is over) */
            cu.pop = POP_NONE;
        algo_turn(c, d);
        if (cu.pop != POP_MSG)                   /* (a setting may have something to say) */
            cf_pop(POP_KNOB, 1100);
        four_still();
    }
}/* --------------------------------------------------------------- buttons --- */
/* the sound of the sequencer's track left last (the chord's, the bass's, the LAYER's; 0xFF: none yet): EDIT, ENV and
 * SAVE open on it (the owner, 2026-10-19: what was edited before HOME is what the editors take) */
static uint8_t cu_ctx = 0xFF, cu_env_prev;
static void ui_ctx_from_track(uint32_t trk)
{
    static const uint8_t PART[SQ_NTRK] = {CF_PART_CHORD, CF_PART_BASS, CF_PART_LAYER, 0xFF};
    uint8_t p = PART[trk % SQ_NTRK];
    if (p == 0xFFu)
        return;                                  /* (DRUMS: the editors stay as they were) */
    cu_ctx = p;
    cu.edit_part = p;
    cu.page[SCR_EDIT] = 0;
    if (p == CF_PART_LAYER && cu.env_tgt != 3u) {   /* (ENV: the LAYER's page; back to where it was after) */
        cu_env_prev = cu.env_tgt;
        cu.env_tgt = 3;
    } else if (p != CF_PART_LAYER && cu.env_tgt == 3u) {
        cu.env_tgt = cu_env_prev < 3u ? cu_env_prev : (cs.env_link ? 0u : 1u);
    }
    if (p != CF_PART_LAYER && sq_free())
        cu.env_tgt = (uint8_t)(p + 1u);          /* (LOOP's layers: each its own) */
}

static void ui_open(uint32_t scr)
{
    cf_bt_hold = 0;
    uint32_t was = cu.scr;
    fnd_open(0);
    if (sq_page(was) && !sq_page(scr))
        ui_ctx_from_track(squ.trk);
    else if (scr == SCR_EDIT && scr != was && sq_free())
        ui_ctx_from_track(sq_live_part());       /* (over LOOP's own: the sound the hands have) */
    cu.scr = (uint8_t)(scr != was || scr == SCR_HOME ? scr : lpu.ed ? SCR_SEQ : SCR_HOME);
    lp_open(was);
    if (cu.scr == SCR_DRONE && cf_sn.sq_on | sqk.on)
        sq_stop_all();                           /* (a loop that plays ends: here nothing is to be heard but what is here) */
    if (cu.scr == SCR_SEL && cf_is_off(&cs.chord, cu.sel_btn))
        cu.sel_btn = sel_first();
    if (cu.scr == SCR_EDIT && was != SCR_EDIT) { /* (the four plain knobs first) */
        cu.edit_sec = CFE_PLAIN;
        cu.page[SCR_EDIT] = 0;
    }
    if (sq_page(was) != sq_page(cu.scr))
        cf_send_metro();
    if (sq_page(was) || sq_page(cu.scr) || was == SCR_EDIT || cu.scr == SCR_EDIT || was == SCR_ENV ||
        cu.scr == SCR_ENV || was == SCR_SAVE || cu.scr == SCR_SAVE)   /* (the LAYER open or left: where the keys play,
                                                  * cf_send_config) */
        cf_send_config();
    squ.help = squ.help_hold = 0;

    if (cu.scr != was) {                         /* a hold begun on one screen does nothing on the next: OCT+ held in a
                                                  * track and let go on the SEQUENCER copied a pattern, SEL held cleared
                                                  * a track there at once, REC let go on HOME started a take (a review,
                                                  * 2026-10-19) */
        squ.oct_down = squ.sel_down = squ.seq_down = squ.ed_down = squ.lfo_down = 0;
        squ.stp = squ.mix = 0;
        squ.ocpy = squ.cpy = squ.oct_tap = 0;
        cu.rec_hold = 0;
        if (cu.pop != POP_MSG || was == SCR_DRONE)   /* (a panel belongs to the screen it came up on; a message may
                                                  * say what the button did) */
            cu.pop = POP_NONE;
    }
}

/* GLOBAL > Reset: everything the user made goes (cf_backup.c cf_factory_erase), after three steps, each its own
 * gesture (the owner, 2026-10-19: "полный резет, с подтверждениями несколькими"): K4 to Reset; SAVE held 3 s; SAVE
 * once more within 6 s. Leaving the page, letting SAVE go early or the 6 s passing undoes them */
static int cf_reset_page(void) { return cu.scr == SCR_GLO && cu.page[SCR_GLO] == GLO_MORE; }
static void cf_reset_poll(void)                  /* every frame */
{
    uint32_t now = cu.now;
    if (cfr.go) {                                /* (a frame or two of "Resetting" on the screen first) */
        if (now - cfr.go_ms > 250u && cfr.go == 1u) {
            cfr.go = 2;
            cf_factory_erase();                  /* (the unit restarts; the emulator says what to do) */
            cf_message("Reset done: restart");
        }
        return;
    }
    if (!cf_reset_page()) {
        cfr.arm = cfr.fin = 0;
        cfr.hold = 0;
        return;
    }
    if (cfr.hold) {
        if (!((fm1_in.buttons >> panel.btn[B_SAVE]) & 1u)) {
            cfr.hold = 0;                        /* (let go early: nothing) */
            cf_message("Hold [SAVE] 3 seconds");
        } else if (now - cfr.hold >= CF_RESET_HOLD_MS) {
            cfr.hold = 0;
            cfr.fin = 1;
            cfr.fin_ms = now;
        }
    }
    if (cfr.fin && now - cfr.fin_ms > CF_RESET_ASK_MS) {
        cfr.fin = cfr.arm = 0;
        cf_message("Reset cancelled");
    }
}
/* SAVE on the Reset page: the next step, or how to begin */
static void cf_reset_save(void)
{
    if (cfr.go)
        return;
    if (cfr.fin) {
        cfr.fin = 0;
        cfr.go = 1;
        cfr.go_ms = cu.now;
        cf_post(CFE_SEQ, 0, 0, 0);               /* (the sequencer stops) */
    } else if (cfr.arm) {
        cfr.hold = cu.now ? cu.now : 1u;
    } else {
        cf_message("Turn [KNOB4] to Reset");
    }
}

/* REC went down: the audio side marks the moment, as the scan saw it (the frame lets a button through later than the
 * keys: a chord struck just after REC can get there first), and the chord begun since is the take's (0.6.1) */
static void cf_rec_down(void)
{
    uint32_t age = (fm1_ticks() - CF_BTN_T0(panel.btn[B_REC] % 14u)) / FM1_TICKS_PER_US / 1000u;
    cf_post(CFE_SEQ, 8, age <= 250u ? age : 0u, 0);
    if (sqk.on && sqk.free && sqk.rolled) {      /* (a free take: this is its "1", not when it is let go) */
        sqk.f1 = cf_now_ms - (age <= 250u ? age : 0u);
        cu.rec_fired = 1;
        sq_home_end(0);
    }
}
static void ui_button(uint32_t b)
{
    CFU_BUTTON(b);

    if (cfr.go)                                  /* (erasing: no button any more) */
        return;
    if (cu.scr == SCR_GLO && cu.page[SCR_GLO] == GLO_OTG && b == B_SAVE) {
        if (cf_bt_can_run()) {
            cf_bt_hold_peer = (uint8_t)!!cf_ble_peer_connected();
            cf_bt_hold = cu.now ? cu.now : 1u;
        }
        else cf_message(cf_bt_action == CFBT_KEEP ? "Turn [KNOB4] to choose" : "Follow the step on screen");
        return;
    }
    if (cf_reset_page() && b == B_SAVE) {
        cf_reset_save();
        return;
    }
    if (cfr.fin && b != B_SAVE) {                /* (the last question: any other button says no) */
        cfr.fin = cfr.arm = 0;
        cf_message("Reset cancelled");
        return;
    }
    if (b == B_FX) {                             /* (a tap or a hold: cf_liveui.c lvu_poll) */
        lvu_press();
        return;
    }
    if (b == B_GLO && algo_asked && cu.now - algo_asked < 3000u && cu.scr != SCR_GLO) {
        algo_asked = 0;
        cu.page[SCR_GLO] = GLO_ALGO;
        ui_open(SCR_GLO);
        return;
    }
    if (four.on && b == B_SAVE && !pre_page()) {
        four_rest();
        four_still();
        return;
    }
    if ((b == B_OCTDN || b == B_OCTUP) &&
        !((fm1_in.buttons >> panel.btn[b == B_OCTUP ? B_OCTDN : B_OCTUP]) & 1u)) {

        if (sq_pads()) {                         /* (with a pad held it rolls, SELECT turned copies: cf_sequi.c sq_roll) */
            squ.oct_tap = b == B_OCTUP ? 2u : 1u;
            if (b == B_OCTUP && sq_page(cu.scr))
                squ.oct_down = cu.now ? cu.now : 1u;
            squ.ocpy = 0;
            sq_roll();
            return;
        }
        if (cu.scr == SCR_DRONE) {
            dru.used = 1;
            dru.oct = (int8_t)clampi(dru.oct + (b == B_OCTUP ? 1 : -1), -1, 2);
            return;
        }
    }
    if (pre_page() && (b == B_SCL || b == B_GLO || b == B_SAVE)) {
        if (b == B_SCL)
            pre_clear();
        else if (b == B_GLO)
            cf_help(&pre.help);
        else
            pre.save = 2;                        /* (back, as it comes up: pre_poll) */
        return;
    }
    if (b == B_SAVE && (cu.scr == SCR_HOME || cu.scr == SCR_DRONE)) {
        pre_open();
        return;
    }
    if (cu.scr == SCR_DRONE && (b == B_PLAY || b == B_REC || b == B_GLO)) {
        if (b == B_PLAY)
            drn_play();
        else if (b == B_REC && drn_pads())
            drn_pads_rec();
        else if (b == B_REC)
            drn_dice();
        else
            cf_help(&dru.help);
        return;
    }
    if (sq_page(cu.scr) && lp_button(b))         /* (the loop's own: cf_loopui.c) */
        return;
    if (cu.scr == SCR_SQED && squ.sel_down && !squ.cpy &&
        (b == B_PLAY || b == B_REC || b == B_EDIT || b == B_OCTUP))
        squ.sel_off = 1;                         /* (SEL held in a track: these call its clear off, and do their own) */
    if (sq_page(cu.scr)) {                       /* the sequencer's own: EDIT / SEL open, SEL clears, SAVE back, GLO */
        if (cu.scr == SCR_SQED && b == B_EDIT) { /* EDIT held in a track: SELECT moves the frame's chord */
            sq_edit_press();
            return;
        }
        if (cu.scr != SCR_SQED && b == B_SAVE) {   /* (nothing to do there; a pattern's copy is OCT+'s) */
            cf_message("Loops save themselves");
            return;
        }
        if (cu.scr != SCR_SQED && b == B_EDIT) { /* (the song; a loop: lp_button) */
            sq_edit();
            return;
        }
        if (cu.scr != SCR_SQED && b == B_SCL) {    /* SEL takes one thing out of the frame, never many: on the song its
                                                  * pattern (the pattern stays); a track: nothing at a tap, held 1 s it
                                                  * is cleared (sq_sel_poll) */
            if (squ.pat == SQ_SONGPG)
                sq_song_remove();
            else
                sq_sel_press();
            return;
        }
        if (cu.scr == SCR_SQED && b == B_SCL) {   /* (a tap clears on its release, a hold let go clears the window, held
                                                  * with SELECT turned it erases: sq_sel_poll; a take: nothing) */
            if (!squ_rec_on())
                sq_sel_press();
            return;
        }
        if (cu.scr == SCR_SQED && b == B_SAVE) {
            ui_open(SCR_SQ);                     /* (back to where it was opened) */
            return;
        }
        if (b == B_GLO) {
            squ.glo_down = cu.now ? cu.now : 1u;
            return;
        }
        if (b == B_PLAY) {                       /* the pattern shown round, or the song from the place picked */
            sq_play();
            return;
        }
        if (b == B_REC) {                        /* a tap: a take; held 1 s: undo (cf_loop_poll) */
            cu.rec_hold = cu.now ? cu.now : 1u;
            cu.rec_fired = 0;
            cf_rec_down();
            return;
        }
    }
    switch (b) {
    case B_HOME:
        if (cu.scr == SCR_HOME)
            cu_home_ms = cu.now ? cu.now : 1u;   /* (Keys, when it is let go: cf_home_poll) */
        else {
            cu_home_in = cu.now;
            ui_open(SCR_HOME);
        }
        break;
    case B_SCL:
        if (cs.chord.keys && cu.scr == SCR_HOME) {   /* (a chord for every key, or the finder: kch_poll) */
            kch.down = 1;
            kch.used = kch.mine != 0;
        } else {
            ui_open(SCR_SEL);
            if (cs.chord.keys && cu.scr == SCR_SEL)   /* (Keys has no chord buttons to edit) */
                fnd_open(1);
        }
        break;
    case B_ENV: ui_open(SCR_ENV); break;
    case B_LFO: ui_open(SCR_BASS); break;
    case B_EDIT: ui_open(SCR_EDIT); break;
    case B_GLO: ui_open(SCR_GLO); break;
    case B_ARP: ui_open(SCR_ARP); break;         /* (its ON/OFF is K1 there, as an effect's: the owner's) */
    case B_SEQ:                                  /* the loop that plays, or was up last; there a tap goes HOME, held the
                                                  * keys are the steps (sq_seq_poll) */
        squ.seq_used = (uint8_t)!sq_page(cu.scr);
        if (squ.seq_used) {
            if (cf_sn.sq_on && !lpu.ed)
                squ.pat = (uint8_t)(cf_sn.sq_song ? SQ_SONGPG : cf_sn.sq_pat);
            ui_open(SCR_SEQ);
        }
        squ.seq_down = cu.now | 1u;
        break;
    case B_SAVE:                                 /* on SAVE: held 1 s saves, a tap goes HOME (cf_save_poll) */
        if (cu.scr == SCR_SAVE) {
            cu.save_hold = cu.now ? cu.now : 1u;
        } else if (cu.scr == SCR_EDIT) {
            cf_save_open();
        } else {
            pre_open();
        }
        break;
    case B_PLAY:                                 /* the last loop plays / stops (cf_sequi.c sq_home_play) */
        sq_home_play();
        break;
    case B_REC:                                  /* a tap records, a hold undoes (cf_rec_poll) */
        cu.rec_hold = cu.now ? cu.now : 1u;
        cu.rec_fired = 0;
        cf_rec_down();
        break;
    case B_OCTDN:
    case B_OCTUP:
        if (b == B_OCTUP && (cu.scr == SCR_SQED || (sq_page(cu.scr) && squ.pat < SQ_NSEQ)) &&
            !((fm1_in.buttons >> panel.btn[B_OCTDN]) & 1u)) {   /* held with SELECT turned (a track) it copies the
                                                  * frame's bar, with ALGORITHM turned (SEQUENCER) the pattern; a tap is
                                                  * OCT+ on its release (sq_oct_poll) */
            squ.oct_down = cu.now ? cu.now : 1u;
            squ.ocpy = 0;
            break;
        }
        if ((fm1_in.buttons & ((1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]))) ==
            ((1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]))) {

            cs.chord.octave = 0;                 /* both: back to 0, and every note let go */
            dru.oct = 0;
            dru.on = 0;
            squ.oct_down = 0;                    /* (the OCT+ waiting for its release on the sequencer's screens: not
                                                  * after this; it left the octave at +1) */
            squ.ocpy = 0;
            if (sqk.on || cf_sn.sq_on || cf_sn.running)
                sq_home_play();                  /* (what runs stops too, as with PLAY: a take is kept) */
            cf_xnotes_up_all();                  /* (what a computer holds as well, if its note-offs never came) */
            lvu_off();
            cf_post(CFE_PANIC, 0, 0, 0);
            cf_send_config();
            cf_message("All stopped");
            break;
        }
        cs.chord.octave = (int8_t)clampi(cs.chord.octave + (b == B_OCTUP ? 1 : -1), -3, 3);
        cf_send_config();
        cf_pop(POP_OCTAVE, 900);
        break;
    default: break;
    }
}

/* ---------------------------------------------------------------- SAVE --- */
/* SAVE on EDIT keeps a part's sound (cf_sound.c cf_snd_save): SELECT the part (the one being edited opens),
 * K1 over itself or as new (a sound not edited: as new), K2 the letter, K3 what it is; SAVE held 1 s saves */
static void cf_save_name_init(void)
{
    uint32_t part = cf_save_part(), n;
    str_cpy(cu.save_name, cf_snd[part].name, sizeof cu.save_name);
    n = str_len(cu.save_name);
    if (cu.save_new && n + 2u <= 12u)            /* a new one: its name with a 2, to tell them apart */
        str_cpy(cu.save_name + n, " 2", 3);
    cu.save_cur = (uint8_t)(str_len(cu.save_name) ? str_len(cu.save_name) - 1u : 0u);
}
static void cf_save_open(void)
{
    uint32_t part = cu.edit_part;
    cu.page[SCR_SAVE] = (uint8_t)part;
    cu.save_new = cf_snd[part].kind == PK_INIT || !(cu.edited[part] || cf_snd[part].kind == PK_USER);
    cu.save_hold = 0;
    cu.save_del = 0;
    cf_save_name_init();
    ui_open(SCR_SAVE);
}
/* a user sound replaced (m: it now) or deleted (m 0): every pattern that keeps it as its own takes it as it is now,
 * or goes back to HOME's sound (its tweak on it with it), so no pattern keeps a sound that is gone (its letter on HOME,
 * PRESETS turning its sound) */
static void ui_snd_slot_changed(uint32_t slot, const cf_snd_t *m)
{
    uint32_t p, t;
    for (p = 0; p < SQ_NPAT; p++)
        for (t = 0; t < 3u; t++) {
            const cf_sref_t *r = &cfps.r[p][t];
            if (!r->own || r->kind != PK_USER || r->slot != slot)
                continue;
            if (m) {
                cfps_set(p, t, m);
            } else {
                cfps_set(p, t, 0);
                cfk_drop(p + 1u, t);
            }
        }
}
static void cf_save_delete(void)
{
    uint32_t part = cf_save_part();
    char b[24], nm[13];
    int res;
    cf_sref_t home[3];
    uint32_t cur = sq_cur_pat(), slot = cf_snd[part].slot;
    str_cpy(nm, cf_snd[part].name, sizeof nm);
    sq_home_keep(home);
    res = cf_snd_delete(part);
    if (res) {
        cf_message(res == -1 ? "Only your sounds delete" : res == -3 ? "Safe mode: no saving" : "Delete error");
        return;
    }
    sq_home_put(home);                           /* (the row moved: HOME's sounds follow, as what they are) */
    cfk_drop(cur < SQ_NPAT && cfps.r[cur][part].own ? cur + 1u : 0u, part);
    ui_snd_slot_changed(slot, 0);                /* (only a user sound deletes: its slot) */
    cu.edited[part] = 0;
    cu.save_del = 0;
    str_cpy(b, "Deleted ", sizeof b);
    str_cpy(b + str_len(b), nm, 13);
    cf_message(b);
    ui_open(SCR_HOME);
}
static void cf_save_do(void)
{
    uint32_t part = cf_save_part(), i, n;
    char name[13], b[24], num[4];
    int res;
    str_cpy(name, cu.save_name, sizeof name);
    for (n = str_len(name); n && name[n - 1u] == ' '; n--)   /* (no trailing spaces) */
        name[n - 1u] = 0;
    for (i = 0; name[i] == ' '; i++)
        ;
    {
        cf_sref_t home[3];
        uint32_t cur = sq_cur_pat();
        int own = cur < SQ_NPAT && cfps.r[cur][part].own;
        sq_home_keep(home);
        res = cf_snd_save(part, cu.save_new, name + i);
        if (res) {
            cf_message(res == -1 ? "No free slot (32 used)" : res == -2 ? "INIT: save it as new" :
                       res == -3 ? "Safe mode: no saving" : "Save error");
            return;
        }
        sq_home_put(home);                       /* (the row moved: HOME's sounds follow, as what they are) */
        if (!cu.save_new && cf_snd[part].kind == PK_USER)
            ui_snd_slot_changed(cf_snd[part].slot, &cf_snd[part]);   /* (replaced, maybe renamed: who keeps it) */
        if (own) {                               /* (the pattern's own sound is the saved one now, its tweak in it) */
            cfps_set(cur, part, &cf_snd[part]);
            cfk_drop(cur + 1u, part);
            cfk_take(part, cur + 1u);
        } else {
            if (part == CF_PART_LAYER)
                cs.snd_layer = (uint16_t)cf_snd_pos(part);
            else
                cs.snd[part] = (uint16_t)cf_snd_pos(part);
            cfk_drop(0, part);
            cfk_take(part, 0);
        }
    }
    cu.edited[part] = 0;
    snd_num(cf_snd_pos(part), num);
    str_cpy(b, "Saved ", sizeof b);
    str_cpy(b + str_len(b), num, 4);
    str_cpy(b + str_len(b), " ", 2);
    str_cpy(b + str_len(b), cf_snd[part].name, 13);
    cf_message(b);
    ui_open(SCR_HOME);
}
/* every frame: REC, a tap (on its release) or a hold: tapped a take begins or ends, held 1 s the last one is undone */
static void cf_rec_poll(void)
{
    if (cf_sn.ext_clock && cf_sn.ext_bpm >= 30u && cf_sn.ext_bpm <= 300u && cf_sn.ext_bpm != cs.bpm) {
        cs.bpm = cf_sn.ext_bpm;                  /* (MIDI clock in: the tempo it makes, on the knobs; the audio side
                                                  * has it already) */
        fm1_irq_off();
        cfp_cfg.bpm = cs.bpm;
        fm1_irq_on();
    }
    if (cu.rec_hold && sq_page(cu.scr)) {        /* LOOP, the sequencer: a tap records, held 1 s undoes (as on HOME) */
        int held = (fm1_in.buttons >> panel.btn[B_REC]) & 1u;
        if (held && !cu.rec_fired && cu.now - cu.rec_hold >= 1000u) {
            cu.rec_fired = 1;
            sq_home_undo();                      /* (as on HOME: a take under way dropped, else the last change; an
                                                  * undone take shows the pattern before it) */
            if (cu.scr == SCR_SQED && sq_empty(sq_cur()))
                ui_open(SCR_SQ);                 /* (the pattern back to nothing: its tracks) */
            else if (cu.scr == SCR_SQED)
                sq_clamp();
        } else if (!held) {
            if (!cu.rec_fired) {
                sq_rec_tap();
            }
            cu.rec_hold = 0;
        }
        return;
    }
    if (cu.rec_hold) {                           /* away from the sequencer: LOOP opens for the take */
        int held = (fm1_in.buttons >> panel.btn[B_REC]) & 1u;
        if (held && !cu.rec_fired && cu.now - cu.rec_hold >= 1000u) {
            cu.rec_fired = 1;
            sq_home_undo();
        } else if (!held) {
            if (!cu.rec_fired)
                sq_home_rec();
            cu.rec_hold = 0;
        }
    }
}

/* every frame: SAVE held on the SAVE screen */
static void cf_save_poll(void)
{
    int held;
    if (!cu.save_hold)
        return;
    held = (fm1_in.buttons >> panel.btn[B_SAVE]) & 1u;
    if (cu.scr != SCR_SAVE) {
        cu.save_hold = 0;
    } else if (held && cu.now - cu.save_hold >= 1000u) {
        cu.save_hold = 0;
        if (cu.save_del)
            cf_save_delete();
        else
            cf_save_do();
    } else if (!held) {                          /* a tap: back HOME, as every screen's own button */
        cu.save_hold = 0;
        ui_open(SCR_HOME);
    }
}

/* ------------------------------------------------------------- the keys --- */
/* on SEL a chord button pressed is also picked for editing (it still plays) */
static void ui_note_key_aged(int key, int down, int age_ms);
/* HOME's PRESETS / SELECT changed the sound you hear (0.5): the current pattern's own, if it has one, else HOME's */
static void ui_snd_heard(uint32_t part)
{
    uint32_t cur = sq_cur_pat();
    if (cur < SQ_NPAT && cfps.r[cur][part].own) {
        cfps_set(cur, part, &cf_snd[part]);
        cfk_drop(cur + 1u, part);                /* (another sound: its tweak goes) */
        cfk_take(part, cur + 1u);

        return;
    }
    if (part == CF_PART_CHORD)
        cs.snd[0] = (uint16_t)cf_snd_pos(CF_PART_CHORD);
    else if (part == CF_PART_BASS)
        cs.snd[1] = (uint16_t)cf_snd_pos(CF_PART_BASS);
    cfk_drop(0, part);
    cfk_take(part, 0);
}
/* HOLD's key held a second, alone: Lock on or off (Custom Edition). The press itself tapped HOLD; the change
 * starts with HOLD off and nothing held (cf_chord_config), so nothing is left hanging */
#define CF_LOCK_MS 900u
static uint8_t cu_lock_key;                      /* the key + 1, 0 none */
static uint32_t cu_lock_ms;
static void cf_lock_poll(void)
{
    if (!cu_lock_key)
        return;
    if (cu.pkeys != 1u << (cu_lock_key - 1u) || cs.chord.keys) {   /* (let go, or another key with it: played) */
        cu_lock_key = 0;
        return;
    }
    if (cu.now - cu_lock_ms < CF_LOCK_MS)
        return;
    cu_lock_key = 0;
    ui_layout(cs.chord.algo ^ 1u);
    cf_message(cs.chord.algo & 1u ? "Lock on:\nchord buttons latch" : "Lock off:\nhold the chord buttons");
}
static void ui_note_key(int key, int down) { ui_note_key_aged(key, down, -1); }
static void ui_note_key_aged(int key, int down, int age_ms)   /* age_ms: -1 the scan's (CF_KEY_T0) */
{
    int idx;
    if (age_ms < 0 && (lvu_key(key, down) || pre_key(key, down) || kch_key(key, down)))   /* (the unit's own keys; an outside keyboard plays on) */
        return;
    if (sq_key(key, down))                       /* (DRUMS: the keys pick the drum and set the steps) */
        return;
    if (drn_manual() && (!down || cu.scr == SCR_DRONE))
        drn_man_key(key, down);
    if (cu.scr == SCR_DRONE && down) {           /* (a key let go goes on: it may have been pressed on HOME) */
        if (!drn_manual())
            drn_key(key);
        return;
    }
    if (cu.scr == SCR_SEL && fnd.on && down && key >= 0 && key < CF_NKEYS)   /* (it joins the chord or leaves; and it sounds) */
        fnd.keys ^= 1u << key;
    if (cu.scr == SCR_EDIT && down && cf_key_is_upper(key)) {   /* EDIT: a VA sound's sections, the one that is up again:
                                                  * the plain knobs; MONO / POLY: bass / chords (a key let go goes on:
                                                  * held since HOME, its note hung) */
        int u = cf_key_place(key);
        if (u < CFE_NSEC) {
            if (cfe_va(cu.edit_part)) {
                cu.edit_sec = (uint8_t)(u == cu.edit_sec ? CFE_PLAIN : u);
                cu.page[SCR_EDIT] = 0;
            }
        } else if (u >= 8 && u <= 10) {          /* MONO the bass's sound, POLY the chord's (the keys' print: the
                                                  * owner, 2026-10-19), the next the LAYER's */
            cu.edit_part = (uint8_t)edit_key_part(u);
            cu.edit_sec = CFE_PLAIN;
            cu.page[SCR_EDIT] = 0;
            cf_send_config();                    /* (the keys play the sound edited: the LAYER's too) */
        }
        return;
    }
    if (down && cf_key_role_cfg(&cs.chord, key, &idx) == CF_ROLE_BUTTON) {
        if (cf_is_off(&cs.chord, idx)) {
            cu_lock_key = (uint8_t)(key + 1);    /* (HOLD: a tap holds, held on it turns Lock: cf_lock_poll) */
            cu_lock_ms = cu.now;
        } else if (cu.scr == SCR_SEL) {
            cu.sel_btn = (uint8_t)idx;
        }
    }
    {                                            /* (a key down goes with its age: how long ago the scan saw it closed,
                                                  * hal/fm1_input.h note_t0. A frame may draw for tens of ms before the
                                                  * keys are read: a take puts the chord where it was played, not where
                                                  * the frame let it through. The owner, 2026-10-20: a take from HOME
                                                  * "квантизируется не супер по таймингу") */
        uint32_t age = !down ? 0u : age_ms >= 0 ? (uint32_t)age_ms : (fm1_ticks() - CF_KEY_T0(key % 27)) / FM1_TICKS_PER_US / 1000u;
        cf_post(CFE_KEY, (uint32_t)key, age <= 250u ? age : 0u, down);   /* (longer: stale, none) */
    }
}

/* the keys, between the frame's tile rows too. Keys that changed in one scan went at once: the ones let go first,
 * then the chord buttons pressed, then the roots, so the new chord sounds with its new buttons (in key order a root
 * could come first and strike with the old ones: the owner heard the last chord slip in) */
/* an outside keyboard's notes (NOTES IN FM-1 keys or Roots; cf_out.c cf_xq): FM-1 keys folds each note by octaves
 * into F3..G5 and presses that key (the FM-1's own key down too: nothing more); Roots sends it as a root at its
 * pitch, but on the SEQUENCER's DRUMS row, where the keys are drum pads, as a key. A note goes up the way it went down */
static uint8_t cf_xsource[128] __attribute__((section(".pool"))); /* USB=1, TRS=2, BLE=4; shared pitches */
static void cf_xnote_up(uint32_t n)              /* outside note n let go: its root, or the FM-1 key it pressed */
{
    uint32_t v = cu.xnote[n & 127u], k;
    cu.xnote[n & 127u] = 0;
    cf_xsource[n & 127u] = 0;
    if (v == 0xFFu) {
        if (cu.xroots)
            cu.xroots--;
        cf_post(CFE_ROOT, n, 0, 0);
    } else if (v) {
        k = v - 1u;
        if (cu.xcnt[k] && --cu.xcnt[k] == 0u) {
            cu.xkeys &= ~(1u << k);
            if (!((cu.pkeys >> k) & 1u))
                ui_note_key((int)k, 0);
        }
    }
}
/* NOTES IN or IN CH changed: every outside note still down goes up (its note-off may no longer get through: a key
 * held while IN CH moved to another channel stayed down for good) */
static void cf_xnotes_up_all(void)
{
    uint32_t n;
    for (n = 0; n < 128u; n++)
        if (cu.xnote[n])
            cf_xnote_up(n);
}
static void cf_xq_drain(void)
{
    uint32_t w, lost, lost_w[3], n;
    fm1_irq_off();
    w = cf_xq_w;
    lost = cf_xlost;
    for (n = 0; n < 3u; n++) lost_w[n] = cf_xlost_w[n];
    cf_xlost = 0;
    fm1_irq_on();
    if (lost)
        for (n = 0; n < 128u; n++)
            if (cf_xsource[n] & lost) {
                cf_xsource[n] &= (uint8_t)~lost;
                if (!cf_xsource[n]) cf_xnote_up(n);
            }
    while (cf_xq_r != w) {
        uint32_t e = cf_xq[cf_xq_r % CF_XQ], n = e & 0x7Fu, down = (e >> 7) & 1u, k;
        uint32_t source = (e >> 8) & CF_MKEYS, at = cf_xq_r;
        uint32_t age = fm1_ms - cf_xq_ms[cf_xq_r % CF_XQ];
        cf_xq_r++;
        if ((lost & source) && (int32_t)(at - lost_w[source == 4u ? 2u : source == 2u ? 1u : 0u]) < 0)
            continue;
        cu.idle_ms = 0;
        if (down) {
            cf_xsource[n] |= (uint8_t)source;
            if (cu.xnote[n])
                continue;                        /* (already down: a repeated note-on) */
            if (cs.notes_in == CF_NI_ROOTS && !sq_frame_trk(SQ_DRUMS)) {
                cu.xnote[n] = 0xFF;

                cu.xroots++;
                cf_post(CFE_ROOT, n, age <= 250u ? age : 0u, 1);
                continue;
            }
            for (k = n; k < 53u; k += 12u)
                ;
            while (k > 79u)
                k -= 12u;
            k -= 53u;
            cu.xnote[n] = (uint8_t)(k + 1u);
            if (cu.xcnt[k]++ == 0u) {
                cu.xkeys |= 1u << k;
                if (!((cu.pkeys >> k) & 1u))
                    ui_note_key_aged((int)k, 1, age <= 250u ? (int)age : 0);
            }
        } else {
            cf_xsource[n] &= (uint8_t)~source;
            if (!cf_xsource[n]) cf_xnote_up(n);
        }
    }
}

static void cf_ui_pump(void)
{
    /* tap: a key pressed and let go since the last read (the scan keeps its press, hal/fm1_input.h notes_pressed): a
     * frame that drew longer than the press lost it. Right after power-on (the intro, the first full redraw) a quick
     * tap on a chord button went that way, and the roots played single notes (the owner, 2026-10-21: "после включения
     * если выбрать тип аккорда и начать играть, то сначала играются по одной ноте") */
    uint32_t now = fm1_in.notes, tap = fm1_input_note_edges() & ~now & ~cu.pkeys & ((1u << CF_NKEYS) - 1u);
    uint32_t ch = ((now ^ cu.pkeys) | tap) & ~cu.xkeys, k, pass;   /* (a key held from outside too: no change) */
    if (!cu.booted)
        return;
    if (ch) {
        for (pass = 0; pass < 3u; pass++)
            for (k = 0; k < CF_NKEYS; k++)
                if ((ch >> k) & 1u) {
                    int down = (int)(((now | tap) >> k) & 1u), idx;
                    int btn = cf_key_role_cfg(&cs.chord, (int)k, &idx) == CF_ROLE_BUTTON;
                    if ((uint32_t)(down ? (btn ? 1 : 2) : 0) == pass)
                        ui_note_key((int)k, down);
                }
        for (k = 0; k < CF_NKEYS; k++)           /* (a tap's release, after the roots it went with) */
            if ((tap >> k) & 1u & ~(cu.xkeys >> k))
                ui_note_key((int)k, 0);
        cu.idle_ms = 0;
    }
    cu.pkeys = now;
    cf_xq_drain();
    cu.keys = cu.pkeys | cu.xkeys;
}

/* Storage's suspended windows service musical keys and the MIDI note queue.
 * cf_ui_pump/sq_key only change RAM and post audio events: no preset load,
 * backup, save, screen navigation, or nested use of storage.c's scratch buffer.
 * sq_save_write snapshots the pattern/song that these keys can edit. */
static void cf_flash_input(void)
{
    cu.now = fm1_ms;
    cf_ui_pump();
}

static void cf_ui_input(void)
{
    uint32_t rel = 0, pr = fm1_input_edges(&rel), i;
    int32_t d;
    CFU_INPUT();
    CFU_MARK(CFU_SOUNDS);
    sq_home_poll();                              /* (a take from HOME ended: its bars, before its undo is kept) */
    sq_snd_poll();                               /* (the current pattern's sounds: 0.5) */
    cf_glide_migrate();                          /* (the old GLIDE into HOME's sound, once) */
    cf_glide_keep(0);
    sq_undo_poll();                              /* (before the input: the state an edit starts from) */
    CFU_MARK(CFU_NOTES);
    cf_ui_pump();
    CFU_MARK(CFU_SEQUENCE);
    cf_lock_poll();
    cf_home_poll();
    kch_poll();
    cf_save_poll();
    cf_reset_poll();
    cf_bt_poll();
    cf_rec_poll();
    sq_glo_poll();
    sq_write_poll();
    sq_rec_poll();
    sq_sel_poll();
    sq_seq_poll();
    sq_erase_poll();
    sq_roll();                                   /* (before the next: it looks whether OCT+ copied) */
    sq_oct_poll();
    sq_edit_poll();
    if (cu.page[SCR_EDIT] >= cfe_npages(cu.edit_part, cu.edit_sec))
        cu.page[SCR_EDIT] = 0;                   /* (another sound came in, with fewer pages here) */
    if (cu.page[SCR_ARP] >= screen_pages(SCR_ARP))
        cu.page[SCR_ARP] = 0;                    /* (.. a preset's arp, one without Changes) */
    sq_step_poll();
    sq_save_poll();
    lp_poll();
    lvu_poll();
    pre_poll();
    drk_poll(cu.now);                            /* (the drone's settings kept) */
    CFU_MARK(CFU_CONTROLS);
    for (i = 0; i < 14u; i++)
        if ((pr >> i) & 1u) {
            uint32_t b = panel_btn_of(i);
            if (b < NB)
                ui_button(b);
            cu.idle_ms = 0;
        }
    if ((d = panel_enc(EN_SELECT)) != 0)
        ui_select(d), cu.idle_ms = 0;
    if ((d = panel_enc(EN_PRESET)) != 0)
        ui_presets(d), cu.idle_ms = 0;
    if ((d = panel_enc(EN_ALGO)) != 0)
        ui_algo(d), cu.idle_ms = 0;
    for (i = 0; i < 4u; i++)
        if ((d = panel_enc(EN_K1 + i)) != 0)
            ui_knob_turn((int)i, d), cu.idle_ms = 0;
    if (four.keep)                               /* (over the drone's whole picture: it stays) */
        cu.idle_ms = DRN_FULL_MS + 1u;
    four.keep = 0;
    /* The audio ISR can start exactly the content local PLAY would choose,
     * without calling UI routines or mutating the stored pattern/song. */
    if (sq_page(cu.scr)) {
        cft_target = squ.pat < SQ_NPAT ? 1u | (uint32_t)squ.pat << 8 :
                     sq_st.song.n ? 1u | SQ_NPAT << 8 : 0u;
    } else if (sqk.song && sq_st.song.n) {
        cft_target = 1u | SQ_NPAT << 8;
    } else {
        cft_target = sqk.last < SQ_NPAT && sq_has(sqk.last) ? 1u | (uint32_t)sqk.last << 8 : 0u;
    }

    CFU_MARK(CFU_SETTINGS);
    st_async_poll();                              /* one slice after full input, also in the idle loop */
    CFU_MARK(CFU_IDLE);
}

/* LIGHTS Next: the roots of the chords that go on well from the one that sounds, or sounded a moment ago. By their places
 * in the key: V after II, I after V. Outside a scale of seven by the interval alone. 2 the ways most gone, 1 others, 0 */
static uint8_t cu_from;                          /* its root */
static uint32_t cu_from_ms;                      /* when it was last heard, 0: none */
static void name_update(void);                   /* (cf_screens.c) */
static int cu_onward(int from, int to)
{
    static const uint8_t ON[7][2] = {{0x18, 0x22}, {0x10, 0x48}, {0x20, 0x0A}, {0x10, 0x03}, {0x01, 0x28}, {0x0A, 0x14}, {0x01, 0x14}};
    int s = cs.chord.scale, t = cs.chord.tonic, f = cf_scale_index(s, (from + 12 - t) % 12), g = cf_scale_index(s, (to + 12 - t) % 12);
    if (cf_scale_size(s) == 7 && f >= 0 && g >= 0)
        return ON[f][0] >> g & 1 ? 2 : ON[f][1] >> g & 1;
    f = (to - from + 12) % 12;
    return f == 5 ? 2 : f == 7 || f == 2 || f == 9;
}
static int cu_next(int pc)
{
    return cs.lights == CF_LIT_NEXT && cu_from_ms && cu.now - cu_from_ms < 6000u ? cu_onward(cu_from, pc) : 0;
}

/* ------------------------------------------------------------ key caps --- */
static void ui_keycap(int key, cf_keycap_t *o)
{
    int man = cu.scr == SCR_DRONE && drn_manual();   /* (HOME's keys, for the drone) */
    const cf_chord_cfg_t *g = man ? &dru.man.cfg : &cs.chord, *gs = man ? g : &cfc_shadow;
    int idx, role = cf_key_role_cfg(g, key, &idx), down = (cu.keys >> key) & 1u;
    const cf_chord_out_t *out = &cf_sn.out;
    if (lvu_keycap(key, o) || pre_keycap(key, o) || kch_keycap(key, o) || sq_keycap(key, o))
        return;
    if (cu.scr == SCR_DRONE && !man) {           /* the drone: a low piano, its notes lit */
        int n = DRN_LOW + key + 12 * dru.oct;
        char nm[4];
        cf_spell_t sp;
        drn_spell(&sp);
        cf_pc_name(n % 12, &sp, nm);
        str_cpy(o->top, nm, 8);
        o->tiny = 1;
        if (n % 12 == 0)
            kint(o->bot, n / 12 - 1, 0);
        o->style = drn_has(key) ? KC_ON : cf_key_is_upper(key) ? KC_BLACK : KC_WHITE;
        return;
    }
    if (cu.scr == SCR_EDIT && cf_key_is_upper(key)) {
        int u = cf_key_place(key);
        if (u < CFE_NSEC && cfe_va(cu.edit_part)) {
            str_cpy(o->top, CFE_VA_KEY[u], 8);
            o->style = u == cu.edit_sec ? KC_ON : KC_BTN;
        } else if (u >= 8 && u <= 10) {
            str_cpy(o->top, u == 8 ? "BAS" : u == 9 ? "CHD" : "LAY", 8);
            o->style = edit_key_part(u) == cu.edit_part ? KC_SOUNDING : KC_BTN;
        } else {
            o->style = KC_OFF;
        }
        return;
    }
    if (g->keys) {                               /* Keys: a piano, each C with its octave */
        int n = cf_key_root_note(&cfc_shadow, key), on = down, i;
        char nm[4];
        if (n < 0)                               /* (the layout just changed: the shadow follows at once) */
            return;
        cf_pc_name(n % 12, &cu_spell, nm);
        str_cpy(o->top, nm, 8);
        o->tiny = 1;
        if (n % 12 == 0 && n >= 12)
            kint(o->bot, n / 12 - 1, 0);
        for (i = 0; i < cf_sn.n; i++)
            on |= cf_sn.note[i] == n;
        if (cu.scr == SCR_SEL && fnd.on)
            on = (int)((fnd.keys >> key) & 1u);
        else
            o->glow = drn_glow(n);
        o->style = on ? KC_ON : cf_key_is_upper(key) ? KC_BLACK : KC_WHITE;
        o->next = (uint8_t)(on ? 0 : cu_next(n % 12));
        return;
    }
    if (role == CF_ROLE_BUTTON) {
        const cf_form_t *f = cf_button_form(&cs.chord, idx);
        int hold = cf_is_off(&cs.chord, idx), on = man ? hold || (dru.mbtn >> idx) & 1u : hold ? out->hold : (out->buttons >> idx) & 1u;
        o->btn = 1;
        if (hold)
            str_cpy(o->top, "HOLD", 8);          /* (the Off form's key: HOLD since 0.5, lit while on) */
        else
            cf_form_label(f, o->top);
        /* held and in the chord: pressed; latched (Lock): lit; held but left out of the chord (a minor button with
         * a major one, cf_chord.c cfc_used): plain, so it plainly does not count */
        o->style = down && on ? KC_DOWN : on ? KC_ON : KC_BTN;
        if (cu.scr == SCR_SEL && idx == cu.sel_btn && !down)
            o->style = KC_SOUNDING;
        return;
    }
    {
        int n = cf_key_root_note(gs, key), pc = n % 12;
        char nm[4];
        cf_pc_name(pc, &cu_spell, nm);
        str_cpy(o->top, nm, 8);
        if ((cu.scr == SCR_HOME || man) && ui_quantize() != CF_Q_OFF)   /* (elsewhere the note alone) */
            cf_numeral(cs.chord.scale, cs.chord.tonic, pc, o->bot);
        if (o->bot[0]) {                         /* the degree as a digit, its flat or sharp kept (bVII -> b7) */
            int d = 0, j, v = 0, k = 0;
            char acc = o->bot[0] == 'b' || o->bot[0] == '#' ? o->bot[0] : 0;
            for (j = 0; o->bot[j]; j++) {
                char ch = o->bot[j];
                if (ch == 'I' || ch == 'i')
                    v++;
                else if (ch == 'V' || ch == 'v')
                    d = v ? 5 - v : 5, v = 0;
            }
            d += v;
            if (acc)
                o->bot[k++] = acc;
            o->bot[k++] = (char)('0' + (d >= 1 && d <= 7 ? d : 0));
            o->bot[k] = 0;
        }
        o->style = down ? KC_DOWN : (man ? drn_man_root(pc) : out->sounding && out->root_pc == pc) ? KC_SOUNDING :
                   (ui_quantize() != CF_Q_OFF && pc == cs.chord.tonic) ? KC_SCALE : KC_ROOT;
        o->glow = drn_glow(n);
        o->next = (uint8_t)(o->style == KC_DOWN || o->style == KC_SOUNDING ? 0 : cu_next(pc));
    }
}

/* ----------------------------------------------------------- the lights --- */
static uint8_t cu_led_pos[41];
static void cf_led_init(void)
{
    uint32_t id, p, r;
    for (id = 0; id < 41u; id++) {
        cu_led_pos[id] = 0xFF;
        for (p = 0; p < FM1_NCOL; p++)
            for (r = 1; r < 5u; r++)
                if (FM1_KEYMAP[r][p] == (int8_t)id)
                    cu_led_pos[id] = (uint8_t)((p << 3) | r);
    }
}
static void cf_led(uint8_t *m, uint32_t id, int on)
{
    uint8_t q = cu_led_pos[id % 41u];
    if (q != 0xFF && on)
        m[q >> 3] |= (uint8_t)(1u << (q & 7u));
}

/* the sequencer's lights. The buttons say what works here: EDIT blinks on the tracks (open one), SAVE (back) and SEL
 * (clear, when there is something to clear) are up in a track, REC goes dark (it does nothing here), PLAY is up when
 * there is something to play. The keys: DRUMS as a drum machine's (the lower keys the drum's steps in the bar, a
 * running light on the step that plays; the upper keys the drums, the one picked lit, those that strike in the bar
 * dim, each flashing as it sounds); CHORDS / BASS / LAYER light as on HOME (below). Returns 1 when the key is lit
 * here (the keys' rules below skip it) */
static int sq_key_led(uint32_t k, uint8_t *lit, uint8_t *mid, uint8_t *dim, uint8_t *faint)
{
    const sq_pat_t *p = sq_cur();
    uint32_t id = 14u + k;
    if (cu.scr == SCR_SQ && squ.pat == SQ_NPAT) {   /* the song: the patterns' keys (the frame's lit, the others with
                                                  * steps dim, the empty ones faint); the lower keys dark */
        int u = cf_key_place((int)k);
        if (!cf_key_is_upper((int)k))
            return 1;
        if (u < (int)SQ_NSEQ)
            cf_led((cu.keys >> k) & 1u || (sq_st.song.n && sq_st.song.pat[squ.slot] == u) ? lit :
                   sq_has((uint32_t)u) ? dim : faint, id, 1);
        return 1;
    }
    if (squ.stp && squ.trk != SQ_DRUMS) {        /* SEQ held: the lower keys are the layer's steps, the upper ones wait */
        uint32_t held, m = sq_bar_mask(p, squ.trk, squ.bar, &held), i = (uint32_t)cf_key_place((int)k);
        if (cf_key_is_upper((int)k) || i >= sq_dsteps())
            return 1;
        if (sq_steps_at(p) == (int)i)
            cf_led(lit, id, !((m >> i) & 1u));
        else
            cf_led((cu.keys >> k) & 1u || (m >> i) & 1u ? lit : (held >> i) & 1u ? mid :
                   i * cs.beats % sq_dsteps() == 0u ? dim : faint, id, 1);
        return 1;
    }
    if (!sq_pads() && (cu.scr != SCR_SQED || (cu.keys >> k) & 1u))
        return 0;
    if (sq_pads() || squ.trk == SQ_DRUMS) {
        int i = cf_key_place((int)k), st = (int)sq_dsteps();
        uint32_t any, all = sq_step_hits(p, (uint32_t)(cf_key_is_upper((int)k) ? i : squ.lane), sq_steps_bar(), &any);
        if ((cu.keys >> k) & 1u) {
            cf_led(lit, id, 1);
            return 1;
        }
        if (cf_key_is_upper((int)k)) {
            if (i >= (int)SQ_NLANE)
                return 1;
            cf_led(sq_struck((uint32_t)i) || i == squ.lane ? lit : any ? dim : faint, id, 1);
            return 1;
        }
        if (i >= st)
            return 1;
        {                                        /* the picked drum's hits full, the beats lit less under them (the
                                                  * owner, 2026-10-20: "доли слегка подсвечиваются на клавишах, а
                                                  * поставленные на дорожку барабаны светятся во всю"); the running
                                                  * light full on an empty step and dark on a hit, so it shows there
                                                  * too */
            int hit = (int)(any >> i & 1u);
            if (sq_steps_at(p) == i)             /* (the song's too) */
                cf_led(lit, id, !hit);
            else if (hit)                        /* (in some of its bars only: less) */
                cf_led(all >> i & 1u ? lit : mid, id, 1);
            else if ((i * cs.beats) % st == 0)  /* (the middle level: dim was hard to see in daylight, "ещё бы чуть
                                                  * поярче", the owner, 2026-10-20; nothing lies between dim and it) */
                cf_led(mid, id, 1);
        }
        return 1;
    }
    /* CHORDS / BASS / LAYER: the keys light as on HOME, as the screen's caps do: what they play and write (held, the
     * buttons latched in Lock, the scale). They showed the step under the frame (blinking) or the chord playing while
     * the caps showed the keys' own: a latched m9 on the screen, the step's sus2 sus4 on the keys (the owner,
     * 2026-10-19, a video; "как на HOME"). The step's chord is its name over the grid and its flower */
    return 0;
}

static void cf_leds(void)
{
    uint8_t lit[FM1_NCOL] = {0}, mid[FM1_NCOL] = {0}, dim[FM1_NCOL] = {0}, faint[FM1_NCOL] = {0};
    static const uint8_t SCR_BTN[SCR_N] = {B_HOME, B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO, B_FX, B_ARP, B_SEQ, B_SAVE,
                                           B_SEQ, B_SEQ, B_HOME};
    const cf_chord_out_t *out = &cf_sn.out;
    uint32_t k, blink = (cu.now / 250u) & 1u, lp = cu.scr == SCR_SEQ, sq = sq_page(cu.scr);
    /* buttons: the open screen lit, the others dim; PLAY with the beat. The sequencer: only what works there is up
     * (HOME, SEQ, GLO here; EDIT, SAVE, SEL, PLAY, REC below); the other screens' buttons do nothing there, dark */
    for (k = 0; k < SCR_N; k++)
        if (!sq || SCR_BTN[k] == B_HOME || SCR_BTN[k] == B_SEQ || SCR_BTN[k] == B_GLO)
            cf_led(k == cu.scr ? lit : k == SCR_HOME && dru.on && cu.scr != SCR_DRONE && blink ? mid : dim,
                   panel.btn[SCR_BTN[k]], 1);    /* (HOME blinks slowly while the drone rings: it is there) */
    if (sq) {                                    /* the sequencer: what works here (sq_key_led's note) */
        const sq_pat_t *p = sq_cur();
        int has = squ.pat == SQ_NPAT ? 1 : !sq_empty(p) && (p->nev || sq_drums(p));
        if (cu.scr == SCR_SQ && squ.pat == SQ_NPAT) {   /* the song: EDIT and SEL work on the frame's pattern */
            has = sq_st.song.n != 0;
            cf_led(has ? mid : faint, panel.btn[B_EDIT], 1);
            cf_led(has ? mid : faint, panel.btn[B_SCL], 1);
        } else if (lp) {
            has = 1;                             /* (PLAY: the loop, or the beat alone) */
        } else {
            int clear = squ.trk != SQ_DRUMS && !squ.nofr && sq_at(p, squ.trk, squ.bar, squ.step) >= 0;
            /* (DRUMS: SEL nothing) */
            cf_led(mid, panel.btn[B_SAVE], 1);
            if (squ.mv || clear)                 /* (EDIT held + SELECT moves the frame's chord: up on a chord) */
                cf_led(squ.mv ? lit : mid, panel.btn[B_EDIT], 1);
            if (squ.trk != SQ_DRUMS)
                cf_led(clear ? mid : faint, panel.btn[B_SCL], 1);
        }
        lp_leds(lit, mid, dim);
        if (cf_sn.sq_on)
            cf_led((int32_t)(cf_sn.now_ms - cf_sn.beat_ms) < 120 ? lit : mid, panel.btn[B_PLAY], 1);
        else
            cf_led(has ? mid : faint, panel.btn[B_PLAY], 1);
        if (cf_sn.sq_rec != 0xFFu)               /* REC: a take lit, its count-in blinking; on a track: ready (dim) */
            cf_led(cf_sn.sq_cin ? (blink ? lit : faint) : lit, panel.btn[B_REC], 1);
        else if (squ.pat < SQ_NPAT)
            cf_led(dim, panel.btn[B_REC], 1);
    } else {
        if (sqk.on)                              /* REC: a take from here lit, its count-in blinking (as in a track) */
            cf_led(cf_sn.sq_cin || !sqk.seen ? (blink ? lit : faint) : lit, panel.btn[B_REC], 1);
        else
            cf_led(dim, panel.btn[B_REC], 1);
        if (cu.scr == SCR_DRONE)
            cf_led(dru.on ? lit : mid, panel.btn[B_PLAY], 1);
        else if (cf_sn.running)                  /* PLAY: with the beat while it runs; a pattern to play: mid */
            cf_led((int32_t)(cf_sn.now_ms - cf_sn.beat_ms) < 120 ? lit : mid, panel.btn[B_PLAY], 1);
        else
            cf_led((sqk.song && sq_st.song.n) || (sqk.last < SQ_NPAT && sq_has(sqk.last)) ? mid : dim,
                   panel.btn[B_PLAY], 1);
        if (cf_sn.sq_on)                         /* the sequencer plays elsewhere: SEQ up, as ARP is */
            cf_led(mid, panel.btn[B_SEQ], 1);
    }
    if (cu.arp_on && !sq)                        /* the arpeggiator plays: ARP lit wherever it opens (not on the
                                                  * sequencer: it does nothing there) */
        cf_led(lit, panel.btn[B_ARP], 1);
    cf_led((lvu.now[0] | lvu.now[1]) && !lvu.up ? (blink ? lit : faint) : four.on ? lit : dim, panel.btn[B_FX], 1);   /* (blinking: an
                                                  * effect is latched) */
    if (four.on)                                 /* (.. it lets them rest) */
        cf_led(mid, panel.btn[B_SAVE], 1);
    if (sq_pads()) {                             /* (the pads: they roll) */
        cf_led((squ.roll >> 13) & 1u ? lit : sq_eaten ? mid : dim, panel.btn[B_OCTDN], 1);
        cf_led((squ.roll >> 12) & 1u ? lit : sq_eaten ? mid : dim, panel.btn[B_OCTUP], 1);
    } else {
        int oc = cu.scr == SCR_DRONE ? dru.oct : cs.chord.octave;
        cf_led(oc < 0 ? (oc < -1 ? lit : mid) : faint, panel.btn[B_OCTDN], 1);
        cf_led(oc > 0 ? (oc > 1 ? lit : mid) : faint, panel.btn[B_OCTUP], 1);
    }
    if (cs.lights == CF_LIT_NEXT)                /* (the chord that sounds, the hands' or the loop's: cu_from) */
        name_update();
    /* keys: held lit; the effective chord buttons lit, the others faint; the chord's root mid; LIGHTS' dim */
    for (k = 0; k < CF_NKEYS; k++) {
        int idx, role = cf_key_role_cfg(&cs.chord, (int)k, &idx), id = (int)(14u + k);
        if (lvu_led(k, lit, dim) || pre_led(k, lit, dim) || sq_key_led(k, lit, mid, dim, faint))
            continue;
        if (cu.scr == SCR_DRONE) {
            int man = drn_manual(), btn = man && cf_key_role_cfg(&dru.man.cfg, (int)k, &idx) == CF_ROLE_BUTTON;
            cf_led(!dru.on ? dim : brt.lung < dru.v[DV_BREATH] ? mid : lit, (uint32_t)id, btn ? (dru.mbtn >> idx) & 1u :
                   man ? drn_man_root(cf_key_root_note(&dru.man.cfg, (int)k) % 12) : drn_has((int)k));
            if (btn)
                cf_led(faint, (uint32_t)id, 1);
            continue;
        }
        if (cu.scr == SCR_SEL && fnd.on) {
            cf_led(lit, (uint32_t)id, (fnd.keys >> k) & 1u);
            continue;
        }
        if (kch.down && kch_held() && cf_key_is_upper((int)k)) {
            cf_led(cs.chord.keys >> CF_KEYS_CH == cf_key_place((int)k) + 1 ? lit : dim, (uint32_t)id, 1);
            continue;
        }
        if ((cu.keys >> k) & 1u) {
            cf_led(lit, (uint32_t)id, 1);
            continue;
        }
        if (cu.scr == SCR_EDIT && cf_key_is_upper((int)k)) {
            int u = cf_key_place((int)k);
            if (u < CFE_NSEC && !cfe_va(cu.edit_part))
                continue;
            if (u < CFE_NSEC ? u == cu.edit_sec : u < 11 && edit_key_part(u) == cu.edit_part)
                cf_led(lit, (uint32_t)id, 1);
            else if (u < 11)
                cf_led(blink ? dim : faint, (uint32_t)id, 1);
            continue;
        }
        if (role == CF_ROLE_BUTTON) {
            if (cf_is_off(&cs.chord, idx) ? out->hold : (out->buttons >> idx) & 1u)   /* (HOLD: lit while on, as on the
                                                                                       * screen) */
                cf_led(lit, (uint32_t)id, 1);
            else if (cu.scr == SCR_SEL && idx == cu.sel_btn)
                cf_led(blink ? mid : dim, (uint32_t)id, 1);
            else
                cf_led(faint, (uint32_t)id, 1);
        } else if (role == CF_ROLE_ROOT) {
            int pc = cf_key_root_note(&cfc_shadow, (int)k) % 12;
            if (drn_sounds(pc))                  /* (what the drone holds, to play with or against: they breathe) */
                cf_led(brt.lung > 90 ? mid : dim, (uint32_t)id, 1);
            else if (!cs.chord.keys && out->sounding && pc == out->root_pc)
                cf_led(mid, (uint32_t)id, 1);
            else if (cu_next(pc))
                cf_led(cu_next(pc) > 1 ? dim : faint, (uint32_t)id, 1);
            else if (cs.chord.keys)              /* (Keys: the Cs, to find the way by) */
                cf_led(dim, (uint32_t)id, cs.lights == CF_LIT_KEY && pc == 0);
            else if (cs.lights == CF_LIT_KEY && ui_quantize() != CF_Q_OFF && pc == cs.chord.tonic)
                cf_led(dim, (uint32_t)id, 1);
        }
    }
    for (k = 0; k < FM1_NCOL; k++) {
        if (cf_dark > 128u)                      /* (the night: they are out) */
            lit[k] = mid[k] = dim[k] = faint[k] = 0;
        fm1_led_faint[k] = faint[k];
        fm1_led_dim[k] = dim[k];
        fm1_led_dim2[k] = mid[k];
        fm1_led[k] = lit[k];
    }
}

/* the GLIDE of 0.4.x / 0.5-rc1, one setting for every sound: HOME's chord sound takes it, as an edit of it, the
 * first time it is the one playing (not a pattern's own: 0.5, each sound its own, cf_play.c cfp_glide_g); the setting
 * goes to 0 for good. Every frame until then (cheap) */
static void cf_glide_migrate(void)
{
    uint32_t want, g = 0;
    if (!cs.glide_ms || cfk_own[CF_PART_CHORD] != 0u || cf_stage[CF_PART_CHORD].ready)
        return;
    want = (uint32_t)cs.glide_ms * FS / (1000u * CTL);
    while (g < 127u && 1u + g * g / 8u < want)
        g++;
    if (!trk[CF_PART_CHORD].p[P_GLIDE] && g) {
        fm1_irq_off();
        trk[CF_PART_CHORD].p[P_GLIDE] = (int16_t)g;
        fm1_irq_on();
        cf_edited(CF_PART_CHORD);
    }
    cs.glide_ms = 0;
}

/* GLIDE is set once: a chord sound with none of its own takes what the hand last set (cx.glide). It is no edit of that
 * sound: nothing more to save, and SAVE does not ask. put: what is there now was put there (a preset), it was no hand */
static void cf_glide_keep(int put)               /* every frame, after the sounds have changed */
{
    static uint8_t gen, was, known;
    track_t *t = &trk[CF_PART_CHORD];
    if (cfk_own[CF_PART_CHORD] || cf_stage[CF_PART_CHORD].ready) {   /* (a pattern's own sound: its own glide) */
        known = 0;
        return;
    }
    if (!known || gen != cf_snd_gen[CF_PART_CHORD]) {
        if (!t->p[P_GLIDE])
            t->p[P_GLIDE] = cx.glide;
    } else if (!put && t->p[P_GLIDE] != was) {
        cx.glide = (uint8_t)clampi(t->p[P_GLIDE], 0, 127);
    }
    gen = cf_snd_gen[CF_PART_CHORD];
    was = (uint8_t)t->p[P_GLIDE];
    known = 1;
}

/* ------------------------------------------------------------ the plant --- */
static uint32_t cu_last_serial;
static uint8_t cu_last_onset, cu_last_arp, cu_last_src;
/* a sequencer chord's flower quality from its pitch classes over the root (the keys' come from their type) */
static uint8_t cf_fl_quality(uint32_t mask, int single)
{
    if (single)
        return FL_Q_SINGLE;
    if (mask & 1u << 4)
        return (mask & 1u << 8) && !(mask & 1u << 7) ? FL_Q_AUG : FL_Q_MAJOR;
    if (mask & 1u << 3)
        return (mask & 1u << 6) && !(mask & 1u << 7) ? FL_Q_DIM : FL_Q_MINOR;
    return mask & 1u << 5 ? FL_Q_SUS4 : mask & 1u << 2 ? FL_Q_SUS2 : FL_Q_MAJOR;
}
/* where one looks at the plant from: from the side the hands play on, or a loop's notes lie on, softly there and slowly
 * back; the DRONE rocks one to and fro, and lifts one as it breathes in. The landscape shows it: what is far off goes along
 * (flora_bd.c), and the drone's rings lean */
static void cf_look_from(uint32_t dt)
{
    static int32_t at;                           /* 1/16 */
    int32_t sum = 0, n = 0, k;
    if (!(cx.garden & CG_STILL)) {
        for (k = 0; k < CF_NKEYS; k++)
            if ((cu.keys >> k) & 1u && (cu.scr == SCR_DRONE || cf_key_role_cfg(&cs.chord, k, 0) == CF_ROLE_ROOT))
                sum += k - 13, n++;
        for (k = 0; !cu.keys && cu.scr != SCR_DRONE && k < flo.chord.n; k++)   /* (its own notes are all low) */
            sum += clampi(flo.chord.note[k] - 64, -13, 13), n++;
    }
    at = fl_approach(at, n ? sum * 270 / n : 0, dt, n ? 700 : 4000);
    flo.pan = (int16_t)(at / 16 + (fl_fsin((int32_t)(dru.vt >> 6 & 0xFFFFFu) / 7) * 170 >> 14) * dru.show / 255);
    flo.rise = (int16_t)((brt.lung - 128) * dru.v[DV_BREATH] / 60 * dru.show / 255);
}
static void cf_feed_plant(uint32_t dt)
{
    static int32_t lively;                       /* 0 .. 1000: every stroke raises it, in a few seconds it is gone */
    const cf_chord_out_t *o = &cf_sn.out;
    uint32_t i, lvl = 0, src, ser;
    int struck = 0;
    flo.backdrop = cs.backdrop;
    flo.behind = cu.scr != SCR_HOME;
    if (cx.garden & CG_GOLDEN)
        flo.bloom = FL_R_GOLD + 1u;
    else if (flo.bloom == FL_R_GOLD + 1u)
        flo.bloom = 0;
    /* what the flower shows: the keys' chord while they sound, else the sequencer's CHORDS track's while it plays,
     * as if played by hand (0.5, the owner: "то, что играется в секвенсоре я бы хотел, чтобы на главной
     * отображалось на цветочке"), else nothing */
    src = o->sounding && o->n ? 1u : cf_sn.sq_on && cf_sn.sq_dn ? 2u : cu.scr == SCR_DRONE && dru.on && drn_count() ? 3u : 0u;
    ser = src == 3u ? dru.serial : src == 2u ? cf_sn.sq_dser : o->serial;
    if (src != cu_last_src || ser != cu_last_serial) {
        fl_chord_t c;
        int strike = src == 2u && (ser != cu_last_serial || cu_last_src != 2u);
        cu_last_src = (uint8_t)src;
        cu_last_serial = ser;
        if (src == 1u) {
            static const uint8_t QT[CF_NTYPES] = {FL_Q_SINGLE, FL_Q_MAJOR, FL_Q_MINOR, FL_Q_DIM, FL_Q_AUG,
                                                   FL_Q_SUS2, FL_Q_SUS4, FL_Q_MAJOR};
            c.n = (uint8_t)(o->n > 8 ? 8 : o->n);
            for (i = 0; i < c.n; i++)
                c.note[i] = o->note[i];
            c.root = o->root_pc;
            c.quality = o->single ? FL_Q_SINGLE : QT[o->type < CF_NTYPES ? o->type : 1];
            c.bass = (int8_t)(cf_sn.nb ? cf_sn.bass[cf_sn.nb - 1] : -1);
            flora_set_chord(&flo, &c);
        } else if (src == 2u) {
            c.n = cf_sn.sq_dn;
            for (i = 0; i < c.n; i++)
                c.note[i] = cf_sn.sq_dnote[i];
            c.root = (uint8_t)(cf_sn.sq_droot % 12u);
            c.quality = cf_fl_quality(cf_sn.sq_dmask, cf_sn.sq_dsingle);
            c.bass = (int8_t)(cf_sn.sq_bn ? cf_sn.sq_bass[cf_sn.sq_bn - 1] : -1);
            flora_set_chord(&flo, &c);
            struck = strike;
            if (strike)                          /* (each chord the sequencer strikes sparkles, as the keys' onset) */
                for (i = 0; i < c.n; i++)
                    flora_note_on(&flo, c.note[i], cs.vel);
        } else if (src == 3u) {                  /* (the DRONE's screen: its own notes, low to high) */
            uint32_t mask = 0;
            int at;
            c.n = 0;
            for (i = 0; i < DRN_N; i++) {
                int m = drn_note(i);
                if (!dru.note[i])
                    continue;
                for (at = c.n++; at > 0 && c.note[at - 1] > m; at--)
                    c.note[at] = c.note[at - 1];
                c.note[at] = (uint8_t)m;
            }
            c.root = (uint8_t)(c.note[0] % 12u);
            for (i = 0; i < c.n; i++)
                mask |= 1u << (c.note[i] + 12u - c.root) % 12u;
            c.quality = cf_fl_quality(mask, c.n == 1);
            c.bass = -1;
            flora_set_chord(&flo, &c);
        } else {
            c.n = 0;
            flora_set_chord(&flo, &c);
        }
    }
    if (cf_sn.onset != cu_last_onset) {
        cu_last_onset = cf_sn.onset;
        struck = 1;
        if (!cf_sn.arp_on)                       /* (the arpeggiator: a pulse a note, below) */
            for (i = 0; i < cf_sn.n; i++)
                flora_note_on(&flo, cf_sn.note[i], cs.vel);
    }
    if (cf_sn.arp_steps != cu_last_arp) {        /* each note the arpeggiator plays sparkles out of its branch */
        cu_last_arp = cf_sn.arp_steps;
        struck |= cf_sn.arp_on;
        if (cf_sn.arp_on)
            flora_note_on(&flo, cf_sn.arp_note, cs.vel);
    }
    for (i = 0; i < NVOICE; i++) {               /* loudness: the chord part's strongest voice */
        int32_t e = trk[CF_PART_CHORD].v[i].active ? trk[CF_PART_CHORD].v[i].env_out : 0;
        if (e < 0)
            e = -e;
        if ((uint32_t)e > lvl)
            lvl = (uint32_t)e;
    }
    {                                            /* the breath: as ALGORITHM has it, as the drone does, else the flower's */
        uint32_t ms = brt_hand_ms();
        int deep = brt_deep(), own = dru.on ? 70 + dru.v[DV_BREATH] * 180 / 100 : cx.garden & CG_STILL ? 0 : 170;
        brt_tick(dt, ms ? ms : dru.on ? drn_pace() : BRT_REST_MS);
        flo.air = (uint8_t)(brt.lung * (deep > own ? deep : own) / 255);
    }
    drn_tick();                                  /* (the drone goes on under every screen, and the plant with it) */
    if (cfx_ease(dt))                            /* (ALGORITHM, or AUTO, has turned one of the four) */
        cf_fx_apply(&cs.fx);
    {
        uint32_t d = 0;
        for (i = 0; i < DRN_N; i++)
            d += dru.lvl[i] * 26u;
        lvl = d > lvl ? d : lvl;
    }
    {                                            /* (BLOOM opens the flower, or folds it, with the sound) */
        int32_t v = lvl > 32767u ? 65535 : (int32_t)lvl * 2;
        int m = cfx_at[CFX_H_BLOOM];
        v = m >= 0 ? v + m * 260 : v / 16 * (CFX_FULL + 16 + m) / (CFX_FULL + 16) * 16;
        flora_set_level(&flo, (uint16_t)(v > 65535 ? 65535 : v));
    }
    /* how big the flower gets: a chord every few seconds leaves it as it is, one a beat half opens it, a run all the way;
     * and the drone, when much goes on in it. Behind words it stays small */
    lively = struck ? lively + (1000 - lively) * cs.vel / 640 : fl_approach(lively, 0, dt, 3500);
    flo.wild = (uint8_t)(cu.scr != SCR_HOME && cu.scr != SCR_DRONE ? 0 :
                         clampi((lively - 330) * 5 / 8, dru.on ? clampi((drn_heat() - 56) * 5 / 3, 0, 255) : 0, 255));
    cf_look_from(dt);
    flora_tick(&flo, dt);
}

/* the sound editor's part (fm6_store.c: a DX7 voice received goes there), -1 when it is not open */
static int cf_editing_part(void) { return cu.scr == SCR_EDIT ? (int)cu.edit_part : -1; }
static void cf_edited(uint32_t part)
{
    if (part < 3u) {
        cu.edited[part] = 1;
        cfk_on[part] = 1;                        /* (kept over a power-off: cf_settings.c) */
        cfk_gen[part] = cf_snd_gen[part];
    }
}

/* ------------------------------------------------------------------ init --- */
static void cf_ui_init(void)
{
    if (!cfs_loaded)                             /* (cf_splash read the settings record: they stay) */
        cs_defaults(&cs);
    cu.scr = SCR_HOME;
    cu.sel_btn = sel_first();
    cf_led_init();
    cf_palette_build();
    cu_spell_update();
    cf_out_init();
    if (!cr_safe) {
        sq_load();                               /* the sequencer's patterns and song */
        cfps_load();                             /* .. their own sounds (0.5) */
        cfk_load();                              /* .. the sounds' tweaks (put on them as they load: cfk_take) */
        sq_from_loop();                          /* (a loop kept by 0.3.1 or before, or restored: a pattern now) */
        sq_from_free();                          /* (.. and the one Custom Edition had to custom10) */
        drk_load();                              /* (the drone's settings: in the old loop's object, after it) */
        sq_resume();                             /* (what PLAY on HOME played before the power-off) */
        /* A stale page would replace the resumed selection on the first frame. */
        if (sqk.song && sq_st.song.n)
            squ.pat = SQ_SONGPG;
        else if (sqk.last < SQ_NPAT)
            squ.pat = sqk.last;
    } else {
        sq_defaults();
    }
    if (cfs_loaded) {                            /* the sounds the parts had before the power-off */
        cf_snd_load_index(CF_PART_CHORD, cs.snd[0]);
        cf_snd_load_index(CF_PART_BASS, cs.snd[1]);
    } else {                                     /* a new unit: FM ORGAN for the chords (the owner's pick), a round bass */
        if (!cf_snd_find(CF_PART_CHORD, ENGI_FM6, "ORGAN"))
            cf_snd_load_index(CF_PART_CHORD, 1);
#if FELUCCA_VA
        if (!cf_snd_find(CF_PART_BASS, ENGI_VA, "DEEP SUB"))
#endif
            cf_snd_load_index(CF_PART_BASS, 0);
    }
    cs.snd[0] = (uint16_t)cf_snd_pos(CF_PART_CHORD);
    cs.snd[1] = (uint16_t)cf_snd_pos(CF_PART_BASS);
    if (cs.snd_layer != 0xFFFFu)                 /* the LAYER's sound; a new unit's: a soft lead, else the second sound */
        cf_snd_load_index(CF_PART_LAYER, cs.snd_layer);
#if FELUCCA_VA
    else if (!cf_snd_find(CF_PART_LAYER, ENGI_VA, "SOFT LEAD"))
#else
    else
#endif
        cf_snd_load_index(CF_PART_LAYER, 2);
    cs.snd_layer = (uint16_t)cf_snd_pos(CF_PART_LAYER);
    cf_drums_init();
    sq_home_poll();                              /* (the pattern PLAY plays, if none was kept) */
    sq_snd_force = 1;
    sq_snd_poll();                               /* (.. its own sounds, every sound's tweak on it: 0.5) */
    cf_glide_migrate();
    cf_glide_keep(0);
    cu.env_tgt = cs.env_link ? 0u : 1u;
    cu.arp_on = cs.arp_keep;                     /* (the arpeggiator as it was at the power-off: cf_settings.c) */
    if (cs.env_link)
        cf_env_follow();
    cf_click_sound = cs.click;
    if (!cr_safe)
        cf_usb_host_set(CF_USB_KEPT[cs.seq_hint >> 6]);
    cf_send_config();
    cf_send_metro();
    if (!flo.nseg)
        flora_init(&flo, 0xC0A1F10Eu, FLW / 2, FLH + 1);   /* (the stem comes up from the bottom edge) */
    cu.idle_ms = 0x7FFFFFFF;                     /* (the intro runs until the first touch) */
    fb_full = 1;                                 /* (main.c cleared the panel after the splash) */
    cu.last_ms = fm1_ms;
    cu.booted = 1;
}

static void cf_ui_frame(void)                    /* ui_leds: the snapshot, the plant, the lights */
{
    /* A popup/scene excursion hidden between host reads must invalidate that
     * interval too. Notes may change within a scene; hold one chord for cadence. */
    CFR_FRAME_BEGIN(cu.scr == SCR_HOME && !cu.pop && fm1_ms > 4000u ?
        1u | (uint32_t)cs.snd[0] << 1 | (uint32_t)cs.chord.algo << 17 |
        (uint32_t)cs.chord.tonic << 19 | (uint32_t)(cs.chord.octave + 3) << 23 : 0u);
    CFU_MARK(CFU_FRAME);
    uint32_t now = fm1_ms, dt = now - cu.last_ms;
    cu.last_ms = now;
    cu.frame_dt = dt;
    cu.now = now;
    cu.idle_ms += dt;
    cu.frames++;
    cf_snapshot();
    cf_feed_plant(dt);
    ngt_tick(dt);
    cf_leds();
    if (cu.pop && (int32_t)(cu.now - cu.pop_until) > 0)
        cu.pop = POP_NONE;
    CFU_MARK(CFU_IDLE);
}
