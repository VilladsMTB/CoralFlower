/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower: the UI's state and settings (the main loop's; the audio side is told through cf_out.c's queue).
 * Included after cf_out.c, cf_sound.c and flora; before cf_draw.c and cf_ui.c. */

/* ------------------------------------------------------------- screens --- */
enum {
    SCR_HOME = 0,  /* HOME: play mode */
    SCR_SEL,       /* SEL: the chord editor */
    SCR_ENV,       /* ENV: the envelope */
    SCR_BASS,      /* LFO: the bass editor */
    SCR_EDIT,      /* EDIT: the sound editor */
    SCR_GLO,       /* GLO: global settings */
    SCR_FX,        /* FX: effects */
    SCR_ARP,       /* ARP: the arpeggiator */
    SCR_SEQ,       /* SEQ: LOOP, the looper with the metronome in it (Custom Edition, cf_loopui.c) */
    SCR_SAVE,      /* SAVE */
    SCR_SQ,        /* SEQ again: the sequencer, a pattern's tracks or the song (cf_sequi.c) */
    SCR_SQED,      /* .. a track open: its steps */
    SCR_DRONE,     /* HOME held on HOME: the drone (Custom Edition, cf_drone.c) */
    SCR_N
};
/* GLOBAL's pages in their order: what is used most first */
enum { GLO_MIX, GLO_LOOK, GLO_PLAY, GLO_ALGO, GLO_MIDI, GLO_CHANNELS, GLO_OTG, GLO_MORE, GLO_NPAGE };
static const char *const GLO_PAGE[GLO_NPAGE] = {"Mix", "Look", "Play", "Algo", "MIDI", "Channels", "USB", "More"};
static const char *const SCR_NAME[SCR_N] = {"HOME", "CHORD", "ENVELOPE", "BASS", "SOUND", "GLOBAL", "EFFECTS",
                                             "ARPEGGIO", "LOOP", "SAVE", "SONG",
                                             "PATTERN", "DRONE"};

/* COLOR (GLO > Display): the one interface colour, a palette ramp, after the M-VAVE synths' panel colours and a few
 * more. Custom Edition: apart from THEME, which recolours the scene (CF_LOOKS); any colour goes with any theme */
typedef struct { const char *name; uint8_t ramp; uint32_t light; } cf_theme_t;   /* light: another lightest step
                                                                                     * (0xRRGGBB), 0 = the ramp's */
static const cf_theme_t CF_COLORS[] = {
    {"Coral", FL_R_ROSE, 0}, {"Amber", FL_R_FIRE, 0}, {"Peach", FL_R_PEACH, 0},
    {"Lime", FL_R_LIME, 0xB0E34Cu},            /* (the lime ramp's top turned greener: the UI's own) */
    {"Jade", FL_R_JADE, 0x5BB42Fu},            /* (the jade ramp starts yellow-green: the leaf green instead) */
    {"Sky", FL_R_SEA, 0}, {"Orchid", FL_R_ORCHID, 0}, {"Bone", FL_R_SAND, 0}, {"Mist", FL_R_SAGE, 0},
    {"Theme", FL_R_LIME, 0xB0E34Cu},           /* the theme's own colour (Original's: Lime) */
};
#define CF_NCOLORS ((int)(sizeof CF_COLORS / sizeof CF_COLORS[0]))
#define CF_COL_LIME 3
#define CF_COL_OWN 9
enum { CF_LIT_PLAYED, CF_LIT_KEY, CF_LIT_NEXT };     /* cs.lights */
/* the themes by name: the first is 8.1's, the rest CF_LOOKS in its order (new ones only at the end: the place is what
 * is stored) */
static const char *const CF_THEME_NAME[] = {"Original", "Midnight", "Vapor", "Aurora", "Sunset", "Sakura", "Gold",
                                             "Simple"};
#define CF_NTHEMES ((int)(sizeof CF_THEME_NAME / sizeof CF_THEME_NAME[0]))
#define CF_TH_GOLD 6
#define CF_TH_CONTRAST 7                         /* Simple (Contrast to custom11): black, no flower, no sky, no boxes; the chord in
                                                  * big letters, and so the knob that turns (cf_screens.c draw_popup) */
/* cs.accent holds both: the colour in the low half, the theme in the high one (8.1's records: a colour, no theme) */
#define CF_COLOR_OF(a) ((int)((a) & 15u) % CF_NCOLORS)
#define CF_THEME_OF(a) ((int)((a) >> 4) % CF_NTHEMES)
/* a look recolours the scene with the interface: the flowers (two ramps, so one's centre stands out from its petals),
 * the leaves, the sky and the hills. Ramps light to dark; the sky dark to light, as fl_back_rgb */
typedef struct { uint32_t accent[4], flower[4], bloom[4], leaf[4], dusk[5]; } cf_look_t;
static const cf_look_t CF_LOOKS[] = {
    {{0x8C9CFFu, 0x636FCEu, 0x31358Eu, 0x151356u}, {0xE7EEFFu, 0xC9D8FFu, 0x6D7A9Du, 0x2F3A59u},     /* Midnight */
     {0xC2C6FDu, 0x7F7CF5u, 0x4537AAu, 0x20006Au}, {0x9ED6D3u, 0x2F9D9Au, 0x005553u, 0x002A29u},
     {0x060737u, 0x0F1A4Au, 0x233676u, 0x3F5BB0u, 0x86A6ECu}},
    {{0x2EE6E0u, 0x0CABA7u, 0x09615Eu, 0x003230u}, {0xFDC6E3u, 0xFF6EC7u, 0xA70F79u, 0x55003Bu},     /* Vapor */
     {0xFFDEB9u, 0xFFB14Au, 0x986106u, 0x4C2C00u}, {0xBEBEFFu, 0x7A6CF0u, 0x4223A5u, 0x200062u},
     {0x25004Cu, 0x3A1268u, 0x792C7Bu, 0xD0408Fu, 0xFF93A0u}},
    {{0x4DF0A8u, 0x1AB478u, 0x006741u, 0x00351Fu}, {0xDBCDFEu, 0xB48CFFu, 0x6B40ACu, 0x38016Cu},     /* Aurora */
     {0xFFEBC1u, 0xFFD166u, 0x9A7400u, 0x4C3800u}, {0xA1EAC5u, 0x2FC48Au, 0x026B48u, 0x003621u},
     {0x060938u, 0x101C4Cu, 0x154F62u, 0x1F8F78u, 0x74DDA6u}},
    {{0xFF9A3Du, 0xC36E16u, 0x703B01u, 0x3E1A00u}, {0xFFE8B7u, 0xFFC845u, 0x95700Cu, 0x4A3500u},     /* Sunset */
     {0xFFB8C2u, 0xF0567Au, 0x9C003Cu, 0x4F0019u}, {0xC7D39Du, 0x8A9A3Au, 0x485303u, 0x222800u},
     {0x32002Au, 0x4A1440u, 0x863341u, 0xD9562Bu, 0xFFA84Cu}},
    {{0xFF8FB8u, 0xC95F88u, 0x831D4Cu, 0x4B0026u}, {0xFFE4ECu, 0xFFC2D6u, 0x9D677Au, 0x58283Bu},     /* Sakura */
     {0xFEC1CBu, 0xF2708Fu, 0x9E214Au, 0x54001Fu}, {0xB7DDBEu, 0x6FAE7Cu, 0x236235u, 0x003310u},
     {0x200828u, 0x331A3Cu, 0x622F56u, 0xA04A78u, 0xE795AFu}},
    {{0xF0C04Au, 0xB78C09u, 0x694E00u, 0x372600u}, {0xFFEFC7u, 0xFFD977u, 0x9A790Fu, 0x4D3A00u},     /* Gold */
     {0xF3BF98u, 0xC9772Fu, 0x783D00u, 0x3C1800u}, {0xCCC29Du, 0x8C7A3Cu, 0x4F3F00u, 0x271C00u},
     {0x0F0803u, 0x1C140Cu, 0x3E2A12u, 0x6B4716u, 0xB38338u}},
    {{0xEEEEE3u, 0xAEA292u, 0x6D5E59u, 0x3D2F2Fu}, {0xFFFFFFu, 0xF4F4F4u, 0x9A9A9Au, 0x484848u},     /* Simple: Bone */
     {0xFFF04Au, 0xFFD400u, 0x8A7000u, 0x443800u}, {0xC4FFC8u, 0x58F06Au, 0x1C842Au, 0x0A3C12u},
     {0x000000u, 0x06060Cu, 0x101018u, 0x24242Eu, 0x3A3A46u}},
};
_Static_assert(1 + sizeof CF_LOOKS / sizeof CF_LOOKS[0] == sizeof CF_THEME_NAME / sizeof CF_THEME_NAME[0],
               "a look for every theme after the first");

/* the backdrops (flora.h FL_BD_*) by name, and the order the knob takes them in: None last */
static const char *const CF_BD_NAME[FL_NBD] = {"Scene", "Ripples", "None", "Rain", 0, 0, "Comet", "Snow", 0};
#define CF_NBD 6
static const uint8_t CF_BD_ORDER[CF_NBD] = {FL_BD_SCENE, FL_BD_RIPPLES, FL_BD_RAIN, FL_BD_COMET, FL_BD_SNOW, FL_BD_NONE};
static uint8_t cf_bd(uint32_t b) { return (uint8_t)(b < FL_NBD && CF_BD_NAME[b] ? b : FL_BD_SCENE); }   /* (one that is gone: the scene) */

/* ------------------------------------------------------------ settings --- */
/* everything the user sets and the unit keeps (cf_settings.c stores it) */
typedef struct {
    cf_chord_cfg_t chord;        /* algorithm, Quantize, Key, Scale, octave, the chord buttons' forms */
    uint16_t glide_ms;           /* HOME K4 */
    uint8_t glide_always;        /* GLO > Play: Always (from the last chord too) or Legato (held chords only) */
    uint8_t vel;                 /* the fixed velocity */
    uint8_t bass_on, octaver;
    int8_t bass_oct;
    uint8_t bass_level;          /* the bass part's P_LEVEL */
    uint8_t metro_level, beats;  /* SEQ: level 0..100, time signature (beats a bar) */
    uint16_t bpm;
    uint8_t accent;              /* the interface colour and the theme: CF_COLOR_OF, CF_THEME_OF */
    uint8_t env_link;            /* ENV edits the chord and the bass part together */
    uint8_t midi_out, ch_chord, ch_bass;
    uint8_t lights;              /* key lights: 0 played only, 1 + the key's own note, 2 + the chords that fit next */
    uint8_t click;               /* the metronome's sound (cf_out.c CF_CLICKS) */
    uint8_t backdrop;            /* what is behind the plant (FL_BD_*, GLO > Display) */
    cf_fx_t fx;                  /* the effects chain: its order, what is on, the values (FX; cf_fx.c) */
    uint16_t snd[2];             /* the parts' sounds: indices in the one row (cf_sound.c) */
    /* (new fields go here, at the end: cf_settings.c reads an older, shorter record and keeps the defaults past it) */
    uint8_t retrig;              /* a chord changed under held keys (GLO > Play > RETRIG): CF_RT_WAIT a chord button
                                  * there waits for the next root key, another root moves the sounding voices with no
                                  * new attack; CF_RT_MOVE a button moves them too, only the tones a chord adds start
                                  * (the behaviour before WAIT); CF_RT_STRIKE the new notes strike; CF_RT_CHORD
                                  * the whole new chord strikes, the shared tones too, gliding from the last chord */
    cf_arp_t arp;                /* the arpeggiator's settings (ARP; on / off is not kept: off at power-on) */
    /* four bytes that held 0.3.1's looper settings (unused since 0.4, kept as they were: BARS 0..4, MODE 0..1, QUANT
     * 0..2, COUNT-IN 0..1). 0.5 marks its record in the third (CF_SET_MARK05): a record without it is an older build's,
     * whose first two bytes are a looper's, not NOTES IN and the ARP (cf_settings.c cfs_sanitize). 0.4.x reads the
     * mark as a QUANT out of range and resets the four in its memory only; if it saves, 0.5 later finds no mark and
     * takes NOTES IN and the ARP at their defaults. The fourth holds IN CH since 0.5.1 */
    uint8_t notes_in;            /* GLO > MIDI > NOTES IN (0.5): CF_NI_KEYS, CF_NI_ROOTS, CF_NI_DIRECT */
    uint8_t arp_keep;            /* the arpeggiator was on: on again after a power-on (0.5, the owner: "Арпеджиатор бы
                                  * ещё было прикольно сохранять") */
    uint8_t mark;                /* CF_SET_MARK05 */
    uint8_t in_ch;               /* GLO > MIDI > IN CH (0.5.1): the channel NOTES IN's FM-1 keys and Roots listen to,
                                  * CF_INCH_ALL every channel (as 0.5, whose byte here was always 1: the looper's
                                  * COUNT-IN kept at 1), else CF_INCH_ALL + 1 + the channel 0..15 (the owner, 2026-10-26:
                                  * "Новая настройка IN CH"; a Digitakt's other tracks played chords, GitHub #2) */
    uint8_t clock_in;            /* GLO > MIDI > CLOCK: 0 Off; 1 In, MIDI clock's pulses run the beat; 2 Out, the unit sends its beat as MIDI clock */
    uint8_t boot_sound;          /* GLO > Display > BOOT SOUND: the chime with the intro */
    uint8_t level_chord, level_layer, level_drums;   /* the parts' P_LEVEL (the sequencer's tracks, K1; the bass's:
                                                      * bass_level) */
    uint16_t snd_layer;          /* the LAYER's sound (part 2): its index in the chord sounds' row; 0xFFFF: the default */
    uint8_t ch_layer, ch_drums;  /* GLO > Channels: the sequencer's LAYER and DRUMS out on MIDI, 0..15 */
    uint8_t seq_hint;            /* the SEQUENCER's hints shown once (0.4, cf_sequi.c SQH_*): bit 0 after the first
                                  * take from HOME, bit 1 HOME after it, bit 2 the first track opened by EDIT; Custom
                                  * Edition: bits 3-5 how the live effects end (cf_live.c lv_fade), bits
                                  * 6-7 GLO > OTG & BLE > USB (cf_ui.c CF_USB_KEPT) */
    uint8_t resume;              /* what PLAY on HOME plays after a power-on (0.4.2, the owner: "Как оставил";
                                  * cf_sequi.c sq_home_poll): CF_RESUME_ON | pattern 0..7, or CF_RESUME_ON |
                                  * CF_RESUME_SONG | the block the song's frame is on; 0 none. In what was the record's
                                  * padding byte: its size stays, 0.4.1 reads it */
} cf_set_t;
#define CF_HINT_FADE 0x38u      /* .. those bits of seq_hint */
#define CF_RESUME_ON 0x80u
#define CF_RESUME_SONG 0x40u
#define CF_SET_MARK05 0xC5u    /* cs.mark: the record is 0.5's or later (out of 0.4.x's QUANT range, 0..2) */
#define CF_INCH_ALL 1u         /* cs.in_ch: every channel; 2..17 channels 1..16 */

static cf_set_t cs;

/* Custom Edition's own settings: fifteen bytes in the record's spare ones (cf_settings.c cfs_own_put), so 8.1 and the
 * Custom builds before this one read the record as ever */
typedef struct {
    uint8_t arp_style;           /* ARP > MODE: which of the garden's phrases (cf_garden.h), when it is one */
    uint8_t arp_change, arp_seed; /* .. how often it takes another ending, 0..100 %; which ones, 1..99 */
    uint8_t human;               /* playback a little uneven in time and strength, 0..100 % */
    uint8_t flags;               /* CX_* */
    uint8_t garden, night;       /* GLOBAL > Garden (cf_night.c): CG_*; how soon it gets dark */
    int8_t breath;               /* the breath, as amt */
    uint8_t glide;               /* GLIDE as the hand last set it: a chord sound with none of its own takes it (cf_ui.c
                                  * cf_glide_keep) */
    int8_t amt[4];               /* BLOOM, TIDE, ECHO, EMBER as they were turned (cf_fx.c cfx_amt) */
    uint8_t preset, how;         /* the preset last taken or kept, 1 .. 16; what comes along with one (cf_preset.c PRE_*) */
} cf_own_t;
#define CX_TIDY 1u               /* every take tidied as it ends (LOOP: FX held, cf_loopui.c); bits 1-3 the hints shown once
                                  * (cf_sequi.c SQH_*) */
#define CX_SUS 0x30u             /* SUSTAIN while the keys play chords (in Keys: cs.chord.keys); .. CF_KEYS_BARE, in cx.how */
#define CX_AUTO 0x40u            /* every chord button's inversion Auto, over its own (SEL > INV) */
#define CX_REC1 0x80u            /* a take from a stop begins with the first note (cf_sequi.c sq_rec_mode; garden's top bit: a
                                  * loop's first is free, its tempo found after it) */
#define CF_OWN_DEFAULT {0, 35, 1, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0}
static cf_own_t cx = CF_OWN_DEFAULT;
static void cx_hands_put(cf_own_t *o, const int8_t *h)   /* cfx_amt's five */
{
    memcpy(o->amt, h, sizeof o->amt);
    o->breath = h[CFX_H_BREATH];
}
static void cx_hands_get(const cf_own_t *o, int8_t *h)
{
    memcpy(h, o->amt, sizeof o->amt);
    h[CFX_H_BREATH] = o->breath;
}

static void cs_defaults(cf_set_t *s)
{
    cf_chord_defaults(&s->chord);
    s->glide_ms = 0;
    s->glide_always = 0;              /* Legato: a glide between held chords only */
    s->vel = 100;
    s->bass_on = 1;
    s->octaver = 0;
    s->bass_oct = 0;
    s->bass_level = 96;
    s->metro_level = 0;
    s->beats = 4;
    s->bpm = 100;
    s->accent = CF_COL_OWN;          /* the Original theme in its own colour, Lime */
    s->env_link = 1;
    s->midi_out = 1;
    s->ch_chord = 0;
    s->ch_bass = 1;
    s->lights = 0;                    /* (Custom Edition, the owner: the keys that are the scale's stay dark until asked) */
    s->click = 0;
    s->backdrop = FL_BD_SCENE;
    s->fx = CFX_DEFAULT;
    s->snd[0] = s->snd[1] = 0;
    s->retrig = CF_RT_WAIT;
    {
        static const cf_arp_t A = CF_ARP_DEFAULT;
        s->arp = A;
    }
    s->notes_in = CF_NI_KEYS;
    s->arp_keep = 0;
    s->mark = CF_SET_MARK05;
    s->in_ch = CF_INCH_ALL;                      /* (nothing goes quiet after an update: every channel, as 0.5) */
    s->boot_sound = 1;
    s->level_chord = s->level_layer = 104;       /* (params.c P_LEVEL's own) */
    s->level_drums = 104;
    s->snd_layer = 0xFFFFu;
    s->ch_layer = 2;                             /* (channel 3) */
    s->ch_drums = 9;                             /* (channel 10: General MIDI's drums) */
    s->seq_hint = 0;
    s->resume = 0;
}

/* --------------------------------------------------------- the UI's own --- */
typedef struct {
    uint8_t scr;                 /* the screen */
    uint8_t page[SCR_N];         /* each screen's page (SELECT / PRESETS) */
    uint8_t sel_btn;             /* SEL: the chord button being edited */
    uint8_t edit_sec;            /* EDIT: the section (OP1..OP6, PIT, GLO) */
    uint8_t edit_part;           /* EDIT: the sound edited, 0 chord 1 bass */
    uint8_t env_tgt;             /* ENV: 0 chord + bass, 1 chord, 2 bass, 3 the sequencer's LAYER */
    uint8_t fx_pos;              /* FX: the selected place in the chain */
    uint8_t arp_on;              /* the arpeggiator plays (K1 on the ARP page; since 0.5 as it was at the power-off:
                                  * cs.arp_keep) */
    uint8_t save_new;            /* SAVE: as a new sound (else over itself) */
    char save_name[13];          /* .. its name, being edited */
    uint8_t save_cur;            /* .. the letter K3 changes */
    uint32_t save_hold;          /* .. when SAVE went down on the SAVE screen (0: not held) */
    uint32_t rec_hold;           /* when REC went down (0: up): a tap or a hold (cf_rec_poll) */
    uint8_t rec_fired;           /* .. the hold acted: its release does nothing */
    uint8_t save_del;            /* .. ACTION Delete (a user sound only) */
    uint32_t now, last_ms;       /* ms */
    uint32_t frame_dt;           /* ms since the frame before */
    uint32_t keys;               /* the note keys down: the FM-1's own (pkeys) and an outside keyboard's (xkeys) */
    uint32_t pkeys, xkeys;       /* .. as last read; .. held from outside (NOTES IN FM-1 keys: cf_ui.c cf_xq_drain) */
    uint8_t xcnt[27];            /* .. outside notes down on each key (two octaves of one key fold onto it) */
    uint8_t xnote[128];          /* each outside note down: 0 up, key + 1, or 0xFF a root (NOTES IN Roots) */
    uint8_t xroots;              /* .. roots down from outside */
    uint32_t knob_ms[4];         /* when each knob last moved (its cell lights) */
    uint8_t knob_last;
    /* popups over the plant */
    uint8_t pop;                 /* POP_* */
    uint32_t pop_until;
    char msg[64];                /* (two lines at most, a '\n' between them) */
    uint8_t booted;
    uint32_t frames;
    uint32_t idle_ms;            /* since the last touch */
    uint8_t upd_left, upd_stub;  /* the update gesture's countdown (cf_shim.c cr_update_poll) */
    uint8_t edited[3];           /* a part's sound changed since it was loaded (SAVE keeps it): chord, bass, layer */
} cf_ui_t;
enum { POP_NONE, POP_SOUND_CHORD, POP_SOUND_BASS, POP_ALGO, POP_OCTAVE, POP_MSG, POP_SOUND_LAYER, POP_KNOB };
static cf_ui_t cu;

/* the plant */
#define FLW 120
#define FLH 70
static uint8_t fl_px[FLW * FLH] __attribute__((section(".pool")));
static flora_t flo __attribute__((section(".pool")));
static flc_t fl_cv = {fl_px, FLW, FLH};

/* ---------------------------------------------------------- colours --- */
/* palette entries 48..55: the interface colour's ramp, twice (C_ACC and C_SEC: the drawing still tells the two roles
 * apart, they share the one colour) */
#define C_ACC(s) ((uint8_t)(48 + (s)))
#define C_SEC(s) C_ACC(s)
#define C_BED(r) ((uint8_t)(52 + (r)))           /* .. the loop's four beds, picked */
#define C_WARN(s) ((uint8_t)(64 + (s)))          /* .. warnings and REC: red in every theme (a look recolours FIRE) */
#define C_SWATCH(i) ((uint8_t)(68 + (i)))        /* .. each colour's own, for GLO > Display's row */
#define C_LOW ((uint8_t)103)                     /* the battery's last bar, as good as empty: purple */
#define C_TILE(t, j) ((uint8_t)(82 + (t) * 3 + (j)))   /* GLO > Display: theme t's sky, flower and leaf (Contrast's are
                                                  * colours there are: cf_views.c view_display) */
#define C_GOLD(s) ((uint8_t)(104 + (s)))         /* .. eight steps of gold (flora_pal.h FL_R_GOLD, FL_R_EMBER) */
#define C_FOUR(i, s) ((uint8_t)(112 + (i) * 4 + (s)))  /* .. the loop's four tracks, by the theme */
/* .. BLOOM's, EMBER's, TIDE's and ECHO's own, the same in every theme: in the tiles' places, and while GLO > Look shows
 * those, in the tracks' (nothing there has a track's colour). Simple, which has no pictures, gives their bars the tracks' */
#define C_OWN(i, s) ((uint8_t)(cf_own + (i) * 4 + (s)))
static uint8_t cf_own, cf_look_up;               /* where they are; GLO > Look is on the screen (cf_screens.c) */
static uint32_t cf_pal[128];
_Static_assert(C_TILE(CF_TH_CONTRAST, 0) <= C_LOW && FL_C(FL_R_GOLD, 0) == C_GOLD(0),
               "the tiles end where the gold begins");
_Static_assert(sizeof CF_COLORS / sizeof CF_COLORS[0] == 10, "C_SWATCH ends before C_TILE");
_Static_assert(sizeof cf_pal / sizeof cf_pal[0] <= FB_PAL, "the palette fits the panel's table");

#ifndef CF_EMU
/* The FM-1's panel lifts the dark tones and washes out soft colours: the palette, made on a monitor, came out pale and
 * grey there (the owner's photos, 2026-10-15). On the device every colour is recalculated once, here: its saturation
 * raised away from its own luma, then a gamma of 1.2 (darks a little deeper, white and black kept). The interface's
 * neutrals (entries 0..7: background, panels, text) get x1.6. The colours (the plant's ramps, the accent, the sky) get
 * more the softer they are: x2.5 for a pastel down to x1.5 for a full colour, by the square of the colour's own
 * saturation, so the pale pinks rise to where the aqua already was. The emulator shows the palette as designed.
 * CF_PANEL_PLAIN builds the device without it. (rc6 flat x1.4: "much better"; rc8 flat x1.6: "super", but the blue
 * flower far stronger than the rest; the owner: raise the others.) */
static const uint8_t CF_PANEL_GAMMA[256] = {
      0,   0,   1,   1,   2,   2,   3,   3,   4,   5,   5,   6,   7,   7,   8,   9,
      9,  10,  11,  11,  12,  13,  13,  14,  15,  16,  16,  17,  18,  19,  20,  20,
     21,  22,  23,  24,  24,  25,  26,  27,  28,  28,  29,  30,  31,  32,  33,  34,
     34,  35,  36,  37,  38,  39,  40,  40,  41,  42,  43,  44,  45,  46,  47,  48,
     49,  49,  50,  51,  52,  53,  54,  55,  56,  57,  58,  59,  60,  61,  62,  62,
     63,  64,  65,  66,  67,  68,  69,  70,  71,  72,  73,  74,  75,  76,  77,  78,
     79,  80,  81,  82,  83,  84,  85,  86,  87,  88,  89,  90,  91,  92,  93,  94,
     95,  96,  97,  98,  99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110,
    112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
    128, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 144, 145,
    146, 147, 148, 149, 150, 151, 152, 153, 155, 156, 157, 158, 159, 160, 161, 162,
    163, 165, 166, 167, 168, 169, 170, 171, 172, 173, 175, 176, 177, 178, 179, 180,
    181, 183, 184, 185, 186, 187, 188, 189, 191, 192, 193, 194, 195, 196, 197, 199,
    200, 201, 202, 203, 204, 205, 207, 208, 209, 210, 211, 212, 214, 215, 216, 217,
    218, 219, 221, 222, 223, 224, 225, 226, 228, 229, 230, 231, 232, 234, 235, 236,
    237, 238, 239, 241, 242, 243, 244, 245, 247, 248, 249, 250, 251, 253, 254, 255,
};
static uint32_t cf_panel_fix(uint32_t c, int colour)
{
    int32_t ch[3] = {(int32_t)((c >> 16) & 255u), (int32_t)((c >> 8) & 255u), (int32_t)(c & 255u)};
    int32_t y = (ch[0] * 77 + ch[1] * 150 + ch[2] * 29) >> 8, i, v, mx, mn, sat, k;
    uint32_t out = 0;
    mx = ch[0] > ch[1] ? ch[0] : ch[1];
    mx = mx > ch[2] ? mx : ch[2];
    mn = ch[0] < ch[1] ? ch[0] : ch[1];
    mn = mn < ch[2] ? mn : ch[2];
    sat = mx ? (mx - mn) * 256 / mx : 0;          /* the colour's own saturation, 0..256 */
    k = colour ? 637 - ((258 * ((sat * sat) >> 8)) >> 8) : 410;   /* in 1/256: x2.49 .. x1.48; the neutrals x1.6 */
    for (i = 0; i < 3; i++) {
        v = y + (((ch[i] - y) * k) >> 8);
        v = v < 0 ? 0 : v > 255 ? 255 : v;
        out = (out << 8) | CF_PANEL_GAMMA[v];
    }
    return out;
}
#endif

static uint32_t cf_mix(uint32_t a, uint32_t b, uint32_t k)   /* k / 256 of b in a */
{
    uint32_t rb = ((a & 0xFF00FFu) * (256u - k) + (b & 0xFF00FFu) * k) >> 8;
    uint32_t g = ((a & 0xFF00u) * (256u - k) + (b & 0xFF00u) * k) >> 8;
    return (rb & 0xFF00FFu) | (g & 0xFF00u);
}
static uint32_t cf_lit(uint32_t c, uint32_t top)   /* c's own hue, as bright as top */
{
    uint32_t r = c >> 16 & 255u, g = c >> 8 & 255u, b = c & 255u, m = r > g ? r : g;
    m = m > b ? m : b;
    return m ? r * top / m << 16 | g * top / m << 8 | b * top / m : 0u;
}
/* The palette as it is seen now. In the dark (cf_night.c) everything fades but the gold; a pixel | FB_LIT is what a firefly
 * is close to: its own colour, in a warm light */
#define TR0 (FL_R_EMBER + 1)                      /* FL_C(TR0 + i, s) is C_FOUR(i, s) */
_Static_assert(FL_C(TR0, 0) == C_FOUR(0, 0), "the tracks' ramps");
static uint8_t cf_bare;                          /* no picture, no boxes (cf_palette_build) */
static uint16_t cf_dark;                         /* 0 day .. 256 black */
static void cf_palette_show(void)
{
    uint32_t i;
    for (i = 0; i < NELEM(cf_pal); i++) {
        uint32_t c = cf_pal[i], gold = i >= C_GOLD(0) && i < C_FOUR(0, 0), air = FL_IS_AIR(i);
        fb_ink(i, gold ? c : cf_mix(c, 0u, cf_dark));
        fb_ink(FB_LIT | i, gold || !cf_dark ? c : cf_mix(air ? cf_mix(c, 0u, cf_dark / 2u) : c, 0xFF9A30u, air ? 26u : 56u));
    }
}
static void cf_palette_build(void)
{
    static const uint32_t GOLD[8] = {0xFFF6D2u, 0xFFE08Au, 0xFFC443u, 0xE39B1Eu, 0xB06E12u, 0x784608u, 0x472704u, 0x221202u};
    static const uint8_t SHADE[4] = {90, 0, 104, 196};   /* (light, itself, two darker) */
    static const uint32_t FOUR[CF_TH_CONTRAST][4] = {
        {0xFFD21Eu, 0x19D3C5u, 0xFF6FA8u, 0x8E7BFFu},
        {0x06C281u, 0x829EFFu, 0x0BB8D6u, 0xD97BDEu},   /* Midnight */
        {0x08BCBCu, 0xBE85F9u, 0x52A9FEu, 0xF771A0u},   /* Vapor */
        {0xABAC07u, 0x09B7DCu, 0x0BC18Du, 0x8B9BFFu},   /* Aurora */
        {0xC89F07u, 0xE875C6u, 0xFC7756u, 0x9C95FEu},   /* Sunset */
        {0xF072B3u, 0xBBA60Au, 0xF97C3Du, 0x22C373u},   /* Sakura */
        {0xFD7562u, 0x64BD50u, 0xCE9C09u, 0x08BCBCu}   /* Gold */
    };
    static const uint32_t OWN[16] = {0xFFE3E6u, 0xFF7F96u, 0xCC3558u, 0x481022u, 0xFFEBA0u, 0xFFA238u, 0xC9560Cu, 0x451A08u,
                                     0xC8F0FFu, 0x4FB4F2u, 0x1B62B4u, 0x0A2450u, 0xDCFBD6u, 0x66DA8Cu, 0x1F8C5Au, 0x08342Au};
    static const uint32_t PLAIN[7] = {0, 0x101010u, 0x1E1E1Eu, 0x3A3A3Au, 0xFFFFFFu, 0xF0F0F0u, 0xC8C8C8u};   /* (FL_BG ..
                                                  * FL_INK3 in Contrast) */
    static const uint8_t FLOWER[3] = {FL_R_PEACH, FL_R_ROSE, FL_R_SAND}, BLOOM[3] = {FL_R_FIRE, FL_R_ORCHID, FL_R_SEA};
    uint32_t i, k, t = (uint32_t)CF_THEME_OF(cs.accent), c = (uint32_t)CF_COLOR_OF(cs.accent);
    const cf_theme_t *th = &CF_COLORS[c];
    const cf_look_t *lk = t ? &CF_LOOKS[t - 1u] : 0;
    for (i = 0; i < FL_PAL_SIZE; i++)
        cf_pal[i] = fl_pal_rgb[i];
    for (i = 0; i < 5u; i++) {
        uint32_t at = i < 4u ? FL_L0 + i : FL_L4, mid = i < 4u ? FL_M0 + i : FL_M4;
        cf_pal[at] = lk ? lk->dusk[i] : fl_back_rgb[i];
        cf_pal[mid] = cf_mix(cf_pal[i ? FL_L0 + i - 1u : FL_BG], cf_pal[at], 128u);   /* (halfway from the one before: a sky
                                                  * without steps) */
    }
    for (i = 0; i < 4u; i++) {
        cf_pal[48 + i] = lk && c == CF_COL_OWN ? lk->accent[i] : !i && th->light ? th->light : fl_pal_rgb[FL_C(th->ramp, i)];
        cf_pal[C_WARN(i)] = fl_pal_rgb[FL_C(FL_R_FIRE, i)];
        if (t == CF_TH_CONTRAST)
            cf_pal[FL_C(FL_R_COPPER, i)] = PLAIN[i < 2u ? 6u : 5u - i];
        if (!lk || t == CF_TH_CONTRAST)
            continue;
        for (k = 0; k < 3u; k++) {
            cf_pal[FL_C(FLOWER[k], i)] = lk->flower[i];
            cf_pal[FL_C(BLOOM[k], i)] = lk->bloom[i];
        }
        cf_pal[FL_C(FL_R_LIME, i)] = cf_pal[FL_C(FL_R_JADE, i)] = lk->leaf[i];
    }
    for (i = 0; i < (uint32_t)CF_NCOLORS; i++)
        cf_pal[C_SWATCH(i)] = lk && i == CF_COL_OWN ? lk->accent[0] : fl_pal_rgb[FL_C(CF_COLORS[i].ramp, 1)];
    for (i = 0; i < 8u; i++)
        cf_pal[C_GOLD(i)] = GOLD[i];
    cf_pal[C_LOW] = 0xB45CFFu;
    for (i = 0; i < 16u; i++)
        cf_pal[C_FOUR(0, i)] = cf_mix(FOUR[t % CF_TH_CONTRAST][i >> 2], i & 3u ? 0u : 0xFFFFFFu, SHADE[i & 3u]);
    for (i = 0; i < 4u; i++)
        cf_pal[C_BED(i)] = cf_mix(cf_pal[C_FOUR(i, 3)], 0u, 116u);
    cf_bare = t == CF_TH_CONTRAST;
    if (cf_bare) {
        for (i = 0; i < 7u; i++)
            cf_pal[i] = PLAIN[i];
        cf_pal[FL_L0] = cf_pal[FL_L0 + 1] = 0;
        cf_pal[FL_L0 + 2] = PLAIN[2];
        cf_pal[FL_L0 + 3] = PLAIN[3];
    }
    cf_own = cf_bare || cf_look_up ? C_FOUR(0, 0) : C_TILE(0, 0);
    for (i = 0; i < CF_TH_CONTRAST; i++) {
        const cf_look_t *o = i ? &CF_LOOKS[i - 1u] : 0;
        cf_pal[C_TILE(i, 0)] = o ? o->dusk[2] : fl_back_rgb[2];
        cf_pal[C_TILE(i, 1)] = o ? o->flower[1] : fl_pal_rgb[FL_C(FL_R_ROSE, 1)];
        cf_pal[C_TILE(i, 2)] = o ? o->leaf[1] : fl_pal_rgb[FL_C(FL_R_LIME, 1)];
    }
    for (i = 0; i < 16u && !cf_bare; i++)        /* (over the one or the other) */
        cf_pal[C_OWN(0, i)] = OWN[i];
#if !defined CF_EMU && !defined CF_PANEL_PLAIN
    for (i = 0; i < NELEM(cf_pal); i++)
        cf_pal[i] = cf_panel_fix(cf_pal[i], i >= FL_RAMP0);
#endif
    cf_palette_show();
}
