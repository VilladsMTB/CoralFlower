/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the DRONE, a player that keeps itself going (HOME held on HOME opens it).
 *
 * Up to four notes ring for as long as you like: a key adds one or takes it away. They breathe as someone does (BREATH
 * how deep, PACE how fast, AIR how much of it is heard: cf_breath.c), stir by themselves (MOTION), change a note now and
 * then and sing over the harmony (WANDER, MELODY: single sparks, short phrases, a run through the chord), beat with the
 * tempo (PULSE), have a soft kit of drums tuned to them (drum_kits.c Drone) and travel to other chords (JOURNEY), or go along with the ones
 * played on HOME (Follow). AUTO turns the knobs by itself, and gives them back. PRESETS turns through whole scenes, a
 * sound and a picture that belong together; SELECT turns the knobs' pages; REC rolls the dice. It rings on under the
 * other screens, so there is something to play over; its own voices (cf_fx.c drn_mix) take none from the parts, and the
 * effects, with ALGORITHM's four, are on it as on the rest. The audio side only follows the pitches, levels and
 * brightnesses set here once a frame.
 * Its picture (LOOK, GARDEN) is cf_dronev.c's. Left alone it takes the whole screen (VIEW). Kept over a power-off, silent
 * (drn_keep). Included by cf_ui.c. */
#define DRN_LOW 29                               /* the leftmost key's note, F1 */
#define DRN_NHARM 12
#define DRN_NSEEN 8                              /* sparks on the screen */
#define DRN_FULL_MS 7000u                        /* untouched so long: the whole screen */
enum { DT_VELVET, DT_CHOIR, DT_GLASS, DT_STORM, DT_REED, DT_BELL, DRN_NTYPE };
typedef struct { const char *name; uint8_t dark[DRN_NHARM], bright[DRN_NHARM]; } drn_type_t;
static const drn_type_t DRN_TYPE[DRN_NTYPE] = {   /* the harmonics' levels with TONE at its left and at its right */
    {"Velvet", {100, 30, 8}, {100, 60, 40, 25, 18, 12, 8, 6, 4, 3, 2, 2}},
    {"Choir", {100, 50, 12, 20}, {80, 55, 30, 60, 70, 35, 15, 8, 10, 14, 8, 4}},
    {"Glass", {100, 0, 0, 25}, {90, 0, 30, 60, 0, 0, 45, 0, 0, 25, 0, 30}},
    {"Storm", {100, 70, 50, 30}, {100, 90, 80, 70, 60, 55, 50, 45, 40, 35, 30, 25}},
    {"Reed", {100, 0, 35, 0}, {100, 5, 75, 5, 55, 5, 40, 4, 28, 4, 20, 3}},
    {"Bell", {100, 0, 20, 12}, {100, 12, 0, 45, 8, 60, 0, 10, 50, 0, 8, 35}},
};
#define DRN_NMOOD 8
static const struct { const char *name; uint8_t iv[DRN_N]; } DRN_MOOD[DRN_NMOOD] = {   /* over the lowest note; 0 ends */
    {"Fifth", {0, 7, 12, 0}}, {"Minor", {0, 7, 15, 22}}, {"Major", {0, 7, 16, 23}}, {"Open", {0, 7, 14, 17}},
    {"Dream", {0, 7, 14, 16}}, {"Dark", {0, 7, 13, 15}}, {"Octaves", {0, 12, 24, 0}}, {"Single", {0, 0, 0, 0}},
};
/* what there is to set, in the order it is kept (drn_keep) */
enum { DV_TONE, DV_MOTION, DV_WANDER, DV_LEVEL, DV_CHORD, DV_SOUND, DV_JOURNEY, DV_PULSE,
       DV_WIDE, DV_SUB, DV_WIND, DV_SPARKS, DV_LOOK, DV_COLOR, DV_BLEND, DV_VIEW, DV_TEMPO, DV_SPACE, DV_MELODY, DV_GARDEN,
       DV_BREATH, DV_PACE, DV_AIR, DV_AUTO, DV_N };
/* (TEMPO and SPACE, the reverb, are everybody's: their places in dru.v are 0) */
#define DRN_KIT_KEPT 16                          /* so many are kept in drk.a, the rest in drk.b (drn_keep) */
/* WANDER, AIR and VIEW are places only, 0. BLEND, how far SOUND is on its way to the next one in twentieths, has the place
 * SPEED had until custom9: 0 there since then */
/* the dials: three pages of four (SELECT), and the page whose keys are drums. One dial may set two or three things that
 * belong together; AUTO turns the very same ones, so what moves is what is seen */
#define DRN_PADS 3
#define DRN_NPAGE 4
static const char *const DRN_PAGE[DRN_NPAGE] = {"Sound", "Color", "Life", "Drums"};
enum { DK_FILTER, DK_BLEND, DK_SPACE, DK_MOTION, DK_ECHO, DK_WARMTH, DK_SUB, DK_LEVEL, DK_JOURNEY, DK_MELODY, DK_PULSE, DK_LOOK, DK_N };
static const char *const DK_NAME[DK_N] = {"FILTER", "BLEND", "SPACE", "MOTION", "ECHO", "WARMTH", "SUB", "LEVEL",
                                          "JOURNEY", "MELODY", "PULSE", "LOOK"};
static const uint8_t DK_DV[DK_N][3] = {          /* what each of them sets (ECHO and WARMTH: the four's, SPACE the reverb too) */
    {DV_TONE, DV_N, DV_N}, {DV_SOUND, DV_BLEND, DV_N}, {DV_WIDE, DV_N, DV_N}, {DV_MOTION, DV_BREATH, DV_PACE},
    {DV_N, DV_N, DV_N}, {DV_N, DV_N, DV_N}, {DV_SUB, DV_N, DV_N}, {DV_LEVEL, DV_N, DV_N},
    {DV_JOURNEY, DV_N, DV_N}, {DV_MELODY, DV_SPARKS, DV_N}, {DV_PULSE, DV_N, DV_N}, {DV_LOOK, DV_N, DV_N}};
#define DRN_BLEND 20                             /* from one sound to the next */
enum { DJ_STAY, DJ_SLOW, DJ_MEDIUM, DJ_FAST, DJ_FOLLOW, DRN_NJOURNEY };
static const char *const DRN_JOURNEY[DRN_NJOURNEY] = {"Stay", "Slow", "Medium", "Fast", "Follow"};
static void drn_tempo(int d, cf_knob_t *o);
enum { DM_SPARKS, DM_PHRASES, DM_ARP, DRN_NMELODY };
static const char *const DRN_MELODY[DRN_NMELODY] = {"Notes", "Phrases", "Runs"};
#define DRN_NPULSE 7
static const char *const DRN_PULSE[DRN_NPULSE] = {"Off", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32"};
enum { DA_OFF, DA_CALM, DA_FREE, DA_WILD, DA_SLEEP, DA_MANUAL, DRN_NAUTO };   /* (as kept; ALGORITHM has Manual first) */
static const char *const DRN_AUTO[DRN_NAUTO] = {"Off", "Calm", "Free", "Wild", "Sleep", "Manual"};
#define DRN_SLEEP_MS 1200000u                    /* Sleep: silent after so long; .. */
#define DRN_HUSH_MS 780000u                      /* .. and so much of it getting softer */
enum { DL_RINGS, DL_TUNNEL, DL_KALEIDO, DL_RIDGES, DL_AUTO, DRN_NLOOK };
static const char *const DRN_LOOK[DRN_NLOOK] = {"Rings", "Tunnel", "Kaleido", "Ridges", "Auto"};
static const uint8_t DRN_LOOK_WAS[8] = {DL_RINGS, DL_TUNNEL, DL_KALEIDO, DL_RIDGES, DL_RIDGES, DL_RINGS, DL_TUNNEL, DL_AUTO};   /* to custom11: Lava 3, Galaxy 5, Petals 6 */
#define DRN_NCOLOR 7
#define DRN_RAINBOW 5
#define DRN_MOODY 6                              /* (from cool to hot with the music: drn_band) */
static const char *const DRN_COLOR[DRN_NCOLOR] = {"Theme", "Ember", "Ocean", "Aurora", "Candy", "Rainbow", "Mood"};
#define DR(r, s) (uint8_t)FL_C(FL_R_##r, s)
static const uint8_t DRN_BAND[DRN_MOODY][8] = {   /* the bands a picture goes round through */
    {0, 51, 50, 49, 48, 49, 50, 51},
    {0, DR(FIRE, 3), DR(FIRE, 2), DR(FIRE, 1), DR(FIRE, 0), DR(FIRE, 1), DR(FIRE, 2), DR(FIRE, 3)},
    {0, DR(SEA, 3), DR(SEA, 2), DR(SEA, 1), DR(SEA, 0), DR(SEA, 1), DR(SEA, 2), DR(SEA, 3)},
    {0, DR(JADE, 3), DR(JADE, 2), DR(JADE, 1), DR(JADE, 0), DR(SEA, 1), DR(ORCHID, 2), DR(ORCHID, 3)},
    {0, DR(ORCHID, 3), DR(ORCHID, 2), DR(ORCHID, 1), DR(ORCHID, 0), DR(SEA, 0), DR(SEA, 1), DR(SEA, 3)},
    {DR(ORCHID, 2), DR(ROSE, 1), DR(FIRE, 1), DR(FIRE, 0), DR(LIME, 1), DR(JADE, 1), DR(SEA, 0), DR(SEA, 1)},
};
#undef DR
/* the moods (PRESETS): all but LEVEL and AUTO, which stay as they are (drn_stays) */
#define DRN_NSCENE 11
static const struct { const char *name; uint8_t v[DV_N]; } DRN_SCENE[DRN_NSCENE] = {
    /*             tone mot  - lvl chord sound     jou pul  wid sub wnd spk  look       col  - view  -  -  mel gard  brt pace - */
    {"Dawn",       {35, 45, 0, 0,  0, DT_VELVET,   0, 0,  32, 0, 14, 50,  DL_RINGS,   0, 0, 0,  0, 0, 1, 70,   45, 50, 0}},
    {"Deep Sea",   {20, 70, 0, 0,  1, DT_VELVET,   1, 0,  70, 60, 50, 35, DL_RIDGES,  2, 0, 0,  0, 0, 0, 60,   60, 24, 0}},
    {"Cathedral",  {60, 40, 0, 0,  2, DT_CHOIR,    1, 0,  60, 30, 12, 42, DL_KALEIDO, 3, 0, 0,  0, 0, 1, 80,   35, 36, 0}},
    {"Warp",       {72, 80, 0, 0,  3, DT_STORM,    2, 4,  50, 40, 10, 65, DL_TUNNEL,  6, 0, 0,  0, 0, 2, 60,   12, 80, 0}},
    {"Orbit",      {45, 60, 0, 0,  4, DT_GLASS,    0, 0,  70, 25, 16, 90, DL_RINGS,   4, 0, 0,  0, 0, 2, 60,   28, 48, 0}},
    {"Heartbeat",  {30, 30, 0, 0,  6, DT_VELVET,   0, 2,  24, 60, 24, 32, DL_TUNNEL,  1, 0, 0,  0, 0, 1, 90,   50, 60, 0}},
    {"Thunder",    {88, 90, 0, 0,  5, DT_STORM,    3, 0,  90, 50, 70, 50, DL_RIDGES,  6, 0, 0,  0, 0, 0, 60,   40, 32, 0}},
    {"Snow Globe", {60, 50, 0, 0,  2, DT_BELL,     2, 2,  50, 10, 28, 100, DL_KALEIDO, 2, 0, 0, 0, 0, 1, 70,   20, 56, 0}},
    {"Desert",     {70, 55, 0, 0,  0, DT_REED,     1, 0,  40, 50, 55, 45, DL_RIDGES,  1, 0, 0,  0, 0, 1, 60,   48, 40, 0}},
    {"Dream",      {40, 65, 0, 0,  4, DT_CHOIR,    2, 1,  80, 40, 30, 75, DL_AUTO,    6, 0, 0,  0, 0, 1, 100,  60, 40, 0}},
    {"Breath",     {30, 20, 0, 0,  3, DT_CHOIR,    0, 0,  60, 45, 60, 30, DL_RINGS,   0, 0, 0,  0, 0, 1, 80,   92, 36, 0}},
};
static int drn_stays(int i) { return i == DV_LEVEL || i == DV_AUTO; }
#define DRN_NPLAN 3                              /* JOURNEY knows so many chords ahead */
#define DRN_NWAVE 10                             /* rings on their way out */
#define DRN_MOTIF 6
#define DRN_NGO 4                                /* AUTO: so many knobs at a time */
static struct {
    uint8_t ready, on, page, scene, morph;
    uint8_t own, help, used;                     /* the notes are the player's; GLO's card is up; something was set */
    uint8_t v[DV_N];                             /* the knobs */
    int8_t oct;
    uint8_t note[DRN_N];                         /* before OCT; 0 none */
    int8_t off[DRN_N];                           /* where WANDER has moved it */
    int8_t jo[DRN_N];                            /* .. and where JOURNEY has led it */
    uint8_t at, away, fser;                      /* JOURNEY's chord: its root over home, chords since; the last followed */
    struct { uint8_t at, away; int8_t jo[DRN_N]; } plan[DRN_NPLAN];   /* .. and the next ones, as they will sound */
    uint8_t nplan;
    uint16_t yours;                              /* AUTO: the dials turned by hand meanwhile, which it leaves alone */
    uint32_t pkey, soft;                         /* what the plan was made for; AUTO: the mood's next small step */
    uint8_t lvl[DRN_N];                          /* how loud it is now, for the picture */
    uint8_t last;                                /* the voice given last: the next one in a full harmony takes over */
    uint8_t nsp, serial;                         /* sparks so far; the harmony's changes (the plant follows) */
    uint8_t kick, fade, look, beat;              /* the picture: a blow, dying away; how far it is lit; the look on */
    uint8_t petals, fold;                        /* .. the rings': how many petals; 0 folded up .. 255 out */
    uint32_t next, trip, rng, ph, vt;            /* the next thing it does by itself; the next chord; its slow clocks */
    struct { uint32_t t; uint16_t ang; uint8_t m, r; } sp[DRN_NSEEN];   /* (m: its note, until it is heard) */
    struct { uint32_t t; uint8_t on; uint16_t lit; } wv[DRN_NWAVE];   /* (lit: when a blow lit it up again, 1/16 s) */
    uint32_t wt, wlast, mat, grow;               /* the rings' clock, the last one's birth; the next note of a phrase (in
                                                  * the audio side's ticks); how overgrown it is, 0 .. 64000 */
    int8_t mot[DRN_MOTIF];                       /* a phrase: its steps through what fits, which of them are long */
    uint8_t mlong, mn, mi, mleft, mnote, ppw;
    int8_t mdir;
    uint16_t act, hot, warm;                     /* how much goes on: what has just happened, 0 .. 1000; with the loudness, soon
                                                  * and slowly followed, 0 .. 65280 */
    uint8_t hue, hue0, ons, seqs;                /* the garden's colours, one on with every chord, and those before */
    uint32_t hat;                                /* .. since when */
    int8_t hx, hy;                               /* where the flower's head is on the plant's canvas */
    uint8_t show, veil, there;                   /* the way in and out: how far the picture has come, the keys have gone; was
                                                  * the DRONE's screen up */
    uint16_t open;                               /* the picture growing over the keys, 0 .. 256 */
    uint16_t room;                               /* .. making room for the four's panel under it, 0 .. 256 */
    uint8_t live, turns;                         /* AUTO: 1 at work, 2 on the way back; the breaths seen */
    uint8_t mine[DV_N];                          /* .. the player's own knobs, .. */
    int8_t mhand[CFX_H_N];                       /* .. and where ALGORITHM's four were */
    struct { uint32_t t; uint8_t i; int8_t to; } go[DRN_NGO];   /* .. a knob on its way (i 0: none), its next step */
    uint32_t turn;                               /* .. when it picks another sound, look, beat; Sleep: when it is silent */
    uint16_t hush;                               /* .. how much of it Sleep has taken away already, 0 .. 256 */
    uint32_t struck;                             /* the drums' last stroke seen */
    uint8_t dvol;                                /* .. how loud (GLOBAL > Mix) */
    uint8_t mode, goal;                          /* AUTO as the last frame had it; the scene it is on its way to */
    uint16_t mbtn;                               /* Manual: the chord buttons of the chord that rings, .. */
    uint32_t mdown;                              /* .. the keys that went down there, .. */
    cf_chord_t man;                              /* .. and HOME's chords, for this alone */
} dru __attribute__((section(".ble_bss"), aligned(4)));   /* (zeroed at power-on: app.ld) */
static uint32_t cu_home_ms;                      /* (cf_ui.c: HOME held since) */
static void ui_say(const char *a, const char *b);

static int drn_loud(void) { return dru.v[DV_LEVEL] * (256 - dru.hush) >> 8; }   /* LEVEL, as far as it is awake */
static uint32_t drn_rand(uint32_t n)
{
    dru.rng ^= dru.rng << 13;
    dru.rng ^= dru.rng >> 17;
    dru.rng ^= dru.rng << 5;
    return (dru.rng >> 8) % n;
}
static int drn_count(void)
{
    int k, n = 0;
    for (k = 0; k < DRN_N; k++)
        n += dru.note[k] != 0;
    return n;
}
static int drn_lowest(void)                      /* its voice, -1 when there are none */
{
    int k, at = -1;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] && (at < 0 || dru.note[k] < dru.note[at]))
            at = k;
    return at;
}
/* a blow for the picture: a light goes out through the rings, and one leaves their rim, outwards until it is off the
 * screen. On the heels of the last, or with no room for another, it lights that last one up once more: no blow is lost */
static void drn_wave(void)
{
    int i, at = -1, last = -1;
    for (i = 0; i < DRN_NWAVE; i++)
        if (!dru.wv[i].on || dru.wt - dru.wv[i].t > 150000u)   /* (free, or long gone in a look without them) */
            at = i;
        else if (last < 0 || dru.wt - dru.wv[i].t < dru.wt - dru.wv[last].t)
            last = i;
    if (at < 0 || (last >= 0 && dru.wt - dru.wv[last].t < 8750u)) {
        dru.wv[last].lit = (uint16_t)(cu.now >> 4);
        return;
    }
    dru.wv[at].on = 1;
    dru.wv[at].t = dru.wt;
    dru.wv[at].lit = (uint16_t)((cu.now >> 4) - 99u);
    dru.wlast = cu.now;
}
static void drn_kick(void)
{
    dru.kick = 255;
    drn_wave();
}
static void drn_act(uint32_t n) { dru.act = (uint16_t)(dru.act + n > 1000u ? 1000u : dru.act + n); }
static int drn_heat(void) { return dru.hot >> 8; }
static uint32_t drn_inc(int m)
{
    while (m > 100)                              /* (too high for it: an octave down, still in tune) */
        m -= 12;
    while (m < 12)
        m += 12;
    return CF_BOOT_INC[m % 12] << (m / 12);
}

/* the two waves TONE goes between. A new sound comes in over some frames, a part of the way each */
static int32_t drn_raw(const uint8_t *a, uint32_t p)
{
    int32_t v = 0;
    uint32_t h;
    for (h = 1; h <= DRN_NHARM; h++)
        if (a[h - 1u])
            v += (osc_sine(p * h + (h * h * 397u << 20)) * a[h - 1u]) >> 8;
    return v;
}
static void drn_waves(void)
{
    const uint32_t s = dru.v[DV_SOUND] % DRN_NTYPE, f = dru.v[DV_BLEND];
    const drn_type_t *t = &DRN_TYPE[s], *next = &DRN_TYPE[s + 1u < DRN_NTYPE ? s + 1u : s];
    uint8_t a[DRN_NHARM];
    uint32_t w, i;
    if (!dru.morph)
        return;
    for (w = 0; w < 2u; w++) {
        for (i = 0; i < DRN_NHARM; i++)
            a[i] = (uint8_t)(((w ? t->bright : t->dark)[i] * (DRN_BLEND - f) + (w ? next->bright : next->dark)[i] * f) / DRN_BLEND);
        int16_t *to = w ? drn.bright : drn.dark;
        uint32_t n = w ? 128u : 64u, sh = w ? 25u : 26u;
        int32_t top = 1;
        for (i = 0; i < n; i++) {
            int32_t v = drn_raw(a, i << sh);
            v = v < 0 ? -v : v;
            top = v > top ? v : top;
        }
        top = top / 64 + 1;
        for (i = 0; i < n; i++) {
            int32_t v = drn_raw(a, i << sh) * 187 / top;   /* (its peak just under 12000) */
            to[i] = (int16_t)(to[i] + (v - to[i]) / (int32_t)dru.morph);
        }
        to[n] = to[0];
    }
    dru.morph--;
}

/* HOME's KEY and SCALE hold for the drone when all its notes are in them. Is m in the scale? */
static int drn_in(int m) { return (int)((CF_SCALES[cs.chord.scale % CF_NSCALES].mask >> ((m + 12 - cs.chord.tonic) % 12)) & 1u); }
static int drn_scaled(void)
{
    int k;
    if (cs.chord.quantize == CF_Q_OFF)
        return 0;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] && !drn_in(dru.note[k]))
            return 0;
    return 1;
}
/* voice k as it sounds, before OCT: WANDER's step and JOURNEY's */
static int drn_note(int k) { return dru.note[k] + dru.off[k] + dru.jo[k]; }
/* ---- a little music theory: what the random parts keep to */
/* the scale, from the lowest note up (bit 0). While all notes are in HOME's KEY and SCALE it is that one, begun on the
 * drone's own lowest note (its mode); else the one its notes suggest: a flat second Phrygian, a major third Ionian or,
 * with a flat seventh, Mixolydian, a minor third Aeolian, none the open five notes that go with either */
static uint32_t drn_scale(void)
{
    uint32_t m = 0, has = 0, n = 0;
    int low = drn_lowest(), k;
    if (low < 0)
        return 0;
    if (drn_scaled()) {
        for (k = 0; k < 12; k++)
            if (drn_in(dru.note[low] + k))
                m |= 1u << k, n++;
        if (n >= 5u && n <= 8u)
            return m;
    }
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k])
            has |= 1u << (dru.note[k] - dru.note[low]) % 12;
    m = has & 2u ? 0x5ABu : has & 16u ? (has & 0x400u ? 0x6B5u : 0xAB5u) : has & 8u ? 0x5ADu : 0x4A5u;
    return m | has;
}
/* what WANDER and MELODY may play: the harmony's own notes, and the scale's but for one a semitone over any of them,
 * the clash a singer steps around */
static int drn_fits(int m)
{
    int low = drn_lowest(), k;
    if (low < 0)
        return 0;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] && drn_note(k) % 12 == m % 12)
            return 1;
    if (!((drn_scale() >> ((m + 120 - dru.note[low]) % 12)) & 1u))
        return 0;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] && (m + 120 - drn_note(k)) % 12 == 1)
            return 0;
    return 1;
}
static int drn_chordal(int m)                    /* one of the harmony's notes, in any octave */
{
    int k;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] && (m + 120 - drn_note(k)) % 12 == 0)
            return 1;
    return 0;
}
static int drn_steps(int m, int d, int (*ok)(int))   /* d steps from m through what ok lets by */
{
    int i, s = d < 0 ? -1 : 1;
    for (d = d < 0 ? -d : d; d > 0; d--)
        for (m += s, i = 0; i < 12 && !ok(m); i++)
            m += s;
    return m;
}
/* a note over the harmony, at the audio side's tick at (now, or a little ahead so it falls on the beat) */
static void drn_spark(int m, uint32_t at)
{
    uint32_t s = dru.nsp % DRN_NSPARK, i = dru.nsp % DRN_NSEEN;
    int32_t wait = (int32_t)(at - drb.tick);
    if (!dru.v[DV_SPARKS])
        return;
    drb.q[s].inc = drn_inc(m + 12 * dru.oct);
    drb.q[s].vel = (uint16_t)((uint32_t)drn_loud() * (30u + drn_rand(35)) * (30u + dru.v[DV_SPARKS] * 6u / 10u) / 60u);
    drb.q[s].at = at;
    drb.q[s].go = 1;
    wait = wait > 0 ? clampi(wait * 2500 / (cs.bpm ? cs.bpm : 120), 0, 1500) : 0;
    dru.sp[i].t = (cu.now ? cu.now : 1u) + (uint32_t)wait;
    dru.sp[i].ang = (uint16_t)drn_rand(1024);
    dru.sp[i].m = (uint8_t)clampi(m, 1, 127);
    dru.nsp++;
}
/* a phrase: three to six notes, mostly by step, a leap turned back, the last a note of the harmony; every other time the
 * one before again from somewhere else, so it is a tune and not chance. Arp: up or down through the harmony */
static void drn_phrase(void)
{
    int low = drn_lowest(), k, arp = dru.v[DV_MELODY] == DM_ARP, m;
    if (low < 0)
        return;
    dru.mdir = drn_rand(2) ? 1 : -1;
    if (!dru.mn || drn_rand(2)) {
        int dir = dru.mdir, leap = 0;
        dru.mn = (uint8_t)(3u + drn_rand(DRN_MOTIF - 2u));
        dru.mlong = (uint8_t)(drn_rand(64) & drn_rand(64));
        for (k = 0; k < DRN_MOTIF; k++) {
            uint32_t r = drn_rand(10);
            if (leap || r > 7u)
                dir = -dir;
            leap = !leap && r == 0u;
            dru.mot[k] = (int8_t)(dir * (leap ? 3 : r == 1u ? 2 : 1));
        }
    }
    dru.mleft = (uint8_t)(arp ? 4u + drn_rand(5) : dru.mn);
    dru.mi = 0;
    m = drn_note(low) + (arp ? (dru.mdir > 0 ? 19 : 36) : 24 + (int)drn_rand(14));
    dru.mnote = (uint8_t)clampi(drn_steps(m, 1, drn_chordal), 12, 115);
    dru.mat = (drb.tick + 14u + 11u) / 12u * 12u;   /* (the next eighth but one) */
}
static void drn_sing(void)
{
    int low = drn_lowest(), n, m;
    for (n = 0; n < 3 && low >= 0 && dru.mleft && (int32_t)(dru.mat - drb.tick) < 16; n++) {
        if ((int32_t)(dru.mat - drb.tick) < 0)   /* (a frame that took long: from here) */
            dru.mat = drb.tick;
        m = dru.mnote;
        if (dru.v[DV_MELODY] == DM_ARP) {
            if (dru.mi)
                m = drn_steps(m, dru.mdir, drn_chordal);
        } else if (dru.mi) {
            m = drn_steps(m, dru.mot[(dru.mi - 1) % DRN_MOTIF], drn_fits);
            if (dru.mleft == 1u && !drn_chordal(m))   /* (it comes to rest) */
                m = drn_steps(m, dru.mot[0] > 0 ? 1 : -1, drn_chordal);
        } else if (!drn_fits(m))                 /* (the harmony went on meanwhile) */
            m = drn_steps(m, 1, drn_chordal);
        while (m > drn_note(low) + 48)
            m -= 12;
        while (m < drn_note(low) + 12)
            m += 12;
        drn_spark(m, dru.mat);
        dru.mnote = (uint8_t)clampi(m, 1, 127);
        dru.mat += dru.v[DV_MELODY] != DM_ARP && ((dru.mlong >> (dru.mi % DRN_MOTIF)) & 1u) ? 24u : 12u;
        dru.mi++;
        dru.mleft--;
    }
}
static void drn_move(void)                       /* a note over the lowest steps to its neighbour, or back */
{
    int low = drn_lowest(), k = (int)drn_rand(DRN_N), i, d, j, dir = drn_rand(2) ? 1 : -1;
    for (i = 0; i < DRN_N && (!dru.note[k] || k == low); i++)
        k = (k + 1) % DRN_N;
    if (i == DRN_N)
        return;
    if (dru.off[k])
        dru.off[k] = 0;
    else
        for (d = 1; d < 5 && !dru.off[k]; d++) {
            int m = drn_note(k) + dir * d, free = drn_fits(m);
            for (j = 0; j < DRN_N; j++)          /* (not on another, nor rubbing against it) */
                free &= !dru.note[j] || j == k || (drn_note(j) - m > 1 || m - drn_note(j) > 1);
            if (free)
                dru.off[k] = (int8_t)(dir * d);
        }
    dru.serial++;
}
static int drn_apart(int a, int b)               /* what two voices so far from each other cost */
{
    int d = a > b ? a - b : b - a;
    return d < 2 ? 300 : d == 13 ? 24 : d % 12 == 0 ? 6 : 0;
}
/* the harmony to the chord on at semitones over home (third: 3 or 4, 0 the scale's), each voice the shortest way: a
 * note both chords have stays, the others go a step or two, none doubled or rubbing, no thirds down in the mud. The
 * bass takes the root, or stays at home under a chord that has it: a pedal point, what a drone was from the start. The
 * chord has what the harmony has: fifths stay open, a third gets one, a colour a ninth and a seventh */
static void drn_voices(int at, int third, const int8_t *from, int8_t *jo)   /* from, jo: how far each is from its own note */
{
    uint32_t sc = drn_scale(), had = 0, set = 1u << at, col = 0;
    int low = drn_lowest(), home, bass, k, x, n = 0, best = 1 << 20, a, b, c;
    int8_t cand[DRN_N - 1][20], num[DRN_N - 1] = {0}, vo[DRN_N - 1] = {0}, pick[DRN_N - 1] = {0};
    int16_t cost[DRN_N - 1][20];
    int8_t was[DRN_N];
    memcpy(was, from, sizeof was);
    memset(jo, 0, DRN_N);
    if (low < 0 || !at)
        return;
    home = dru.note[low];
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k])
            had |= 1u << (dru.note[k] - home) % 12;
    if (had & ~1u)
        set |= 1u << (at + 7) % 12;
    if ((had & 0x18u) || third) {
        third = third ? third : (sc >> (at + 4) % 12) & 1u ? 4 : (sc >> (at + 3) % 12) & 1u ? 3 : 0;
        if (third)
            col = 1u << (at + third) % 12;
        set |= col;
    }
    if (had & 0xF66u) {
        set |= sc & 1u << (at + 2) % 12;
        set |= (sc >> (at + 10) % 12) & 1u ? 1u << (at + 10) % 12 : sc & 1u << (at + 11) % 12;
    }
    bass = home + ((set & 1u) && drn_rand(100) < 40u ? 0 : at > 5 && home + at - 12 >= 24 ? at - 12 : at);
    for (k = 0; k < DRN_N; k++) {                /* where each voice could go, and what that costs it by itself */
        int now = dru.note[k] + was[k], x0 = dru.note[k] - 12;
        if (!dru.note[k] || k == low)
            continue;
        for (x = x0 > bass + 3 ? x0 : bass + 3; x <= dru.note[k] + 19 && x < 116 && num[n] < 20; x++) {
            int d = x > now ? x - now : now - x, far = x - dru.note[k], on = (x + 120 - home - at) % 12;
            if (!((set >> ((x + 120 - home) % 12)) & 1u))
                continue;
            cost[n][num[n]] = (int16_t)(d * 2 + (d > 7 ? (d - 7) * 8 : 0) + (far < 0 ? -far : far) / 2 +
                                        (x < 45 && on && on != 7 ? 10 : 0) + (drn_apart(x, bass) < 300 ? drn_apart(x, bass) : 0));
            cand[n][num[n]++] = (int8_t)x;
        }
        vo[n++] = (int8_t)k;
    }
    for (a = 0; a < (num[0] ? num[0] : 1); a++)  /* all of them together: the cheapest way */
        for (b = 0; b < (num[1] ? num[1] : 1); b++)
            for (c = 0; c < (num[2] ? num[2] : 1); c++) {
                int s = (num[0] ? cost[0][a] : 0) + (num[1] ? cost[1][b] : 0) + (num[2] ? cost[2][c] : 0);
                uint32_t has = (num[0] ? 1u << (cand[0][a] + 120 - home) % 12 : 0u) | (num[1] ? 1u << (cand[1][b] + 120 - home) % 12 : 0u) |
                               (num[2] ? 1u << (cand[2][c] + 120 - home) % 12 : 0u);
                s += col && !(has & col) ? 8 : 0;
                s += num[0] && num[1] ? drn_apart(cand[0][a], cand[1][b]) : 0;
                s += num[0] && num[2] ? drn_apart(cand[0][a], cand[2][c]) : 0;
                s += num[1] && num[2] ? drn_apart(cand[1][b], cand[2][c]) : 0;
                if (s < best)
                    best = s, pick[0] = (int8_t)a, pick[1] = (int8_t)b, pick[2] = (int8_t)c;
            }
    jo[low] = (int8_t)(bass - home);
    for (k = 0; k < n; k++)
        if (num[k])
            jo[vo[k]] = (int8_t)(cand[k][pick[k]] - dru.note[vo[k]]);
}
static void drn_go(int at, const int8_t *jo)     /* .. and there they are */
{
    memcpy(dru.jo, jo, DRN_N);
    memset(dru.off, 0, DRN_N);
    dru.at = (uint8_t)at;
    dru.serial++;
    drn_act(140);
    dru.hue0 = dru.hue++;                        /* (the garden's colours go one on, from the ground up) */
    dru.hat = cu.now;
}
static void drn_lead(int at, int third)          /* from where they are */
{
    int8_t from[DRN_N], jo[DRN_N];
    int k;
    for (k = 0; k < DRN_N; k++)
        from[k] = (int8_t)(dru.off[k] + dru.jo[k]);
    drn_voices(at, third, from, jo);
    if (drn_lowest() >= 0)
        drn_go(at, jo);
}
/* where JOURNEY goes next, in semitones over home: only to roots with their own perfect fifth in the scale, the fourth,
 * the relative third and sixth, the fifth and the flat seventh before the rest; rather a third away from where it is
 * (two notes in common) or a fourth; from the fifth mostly home, and after three chords home in any case */
static int drn_where(int at, int away)           /* (from the chord there, so many since home) */
{
    static const uint8_t LIKE[12] = {0, 2, 2, 4, 3, 6, 0, 3, 5, 4, 4, 0};
    uint32_t sc = drn_scale(), sum = 0, w[12], r;
    int t;
    if (at && (away >= 3 || drn_rand(100) < (at == 7 ? 65u : (uint32_t)away * 25u)))
        return 0;
    for (t = 0; t < 12; t++) {
        int d = (t - at + 12) % 12;
        w[t] = t && t != at && (sc >> t) & (sc >> (t + 7) % 12) & 1u ? LIKE[t] * 2u : 0u;
        if (at && (d == 3 || d == 4 || d == 8 || d == 9))
            w[t] *= 2u;
        else if (at && (d == 5 || d == 7))
            w[t] += w[t] / 2u;
        sum += w[t];
    }
    if (!sum)
        return 0;
    r = drn_rand(sum);
    for (t = 0; t < 11 && r >= w[t]; t++)
        r -= w[t];
    return t;
}
static const uint8_t DRN_SEC[DRN_NJOURNEY] = {0, 24, 12, 6, 0};   /* JOURNEY: so long a chord */
static uint32_t drn_pkey(void)                   /* what the plan hangs on: the notes, the scale, where it is */
{
    uint32_t h = drn_scale() * 31u + dru.at, k;
    for (k = 0; k < DRN_N; k++)
        h = h * 131u + dru.note[k];
    return h;
}
/* the next chords, one worked out a frame: LIFE shows them, and to them it goes */
static void drn_plan(void)
{
    uint32_t j = dru.v[DV_JOURNEY] % DRN_NJOURNEY, n, key;
    int8_t from[DRN_N];
    int at = dru.at, away = dru.away, to, k;
    if (!dru.on || !DRN_SEC[j]) {
        dru.nplan = 0;
        return;
    }
    key = drn_pkey();
    if (key != dru.pkey)
        dru.nplan = 0;
    dru.pkey = key;
    n = dru.nplan;
    if (n >= DRN_NPLAN)
        return;
    for (k = 0; k < DRN_N; k++)
        from[k] = n ? dru.plan[n - 1u].jo[k] : (int8_t)(dru.off[k] + dru.jo[k]);
    if (n)
        at = dru.plan[n - 1u].at, away = dru.plan[n - 1u].away;
    to = drn_where(at, away);
    dru.plan[n].at = (uint8_t)to;
    dru.plan[n].away = (uint8_t)(to ? away + 1 : 0);
    drn_voices(to, 0, from, dru.plan[n].jo);
    dru.nplan++;
}
static void drn_trip(void)                       /* JOURNEY: all of them to another chord */
{
    uint32_t j = dru.v[DV_JOURNEY] % DRN_NJOURNEY, n;
    if (j == DJ_FOLLOW) {                        /* .. to the one the hands play, wherever */
        const cf_chord_out_t *o = &cf_sn.out;
        int low = drn_lowest();
        dru.trip = 0;
        if (o->sounding && !o->single && o->n > 1u && (uint8_t)o->serial != dru.fser && low >= 0) {
            int at = (o->root_pc + 120 - dru.note[low]) % 12;
            dru.fser = (uint8_t)o->serial;
            if (at != dru.at) {
                drn_lead(at, (o->mask >> 4) & 1u ? 4 : (o->mask >> 3) & 1u ? 3 : 0);
                drn_kick();
            }
        }
        return;
    }
    if (!j) {
        if (dru.at)
            drn_lead(0, 0);
        dru.trip = 0;
        dru.away = 0;
        return;
    }
    if (dru.trip && (int32_t)(cu.now - dru.trip) < 0) {
        if (dru.trip - cu.now > DRN_SEC[j] * 1000u)
            dru.trip = cu.now + DRN_SEC[j] * 1000u;
        return;
    }
    if (dru.trip) {
        if (drb.grid && cu.now - dru.trip < 6000u && drb.pos % (24u * (cs.beats ? cs.beats : 4u)) > 12u)
            return;                              /* (over a loop: as the bar begins) */
        if (!dru.nplan || drn_pkey() != dru.pkey)   /* (worked out this very frame) */
            return;
        if (dru.plan[0].at != dru.at) {
            drn_go(dru.plan[0].at, dru.plan[0].jo);
            drn_kick();
        }
        dru.away = dru.plan[0].away;
        for (n = 1; n < DRN_NPLAN; n++)
            dru.plan[n - 1u] = dru.plan[n];
        dru.nplan--;
        dru.pkey = drn_pkey();
    }
    dru.trip = cu.now + DRN_SEC[j] * 1000u;
}
/* PULSE: how fast (cf_fx.c drn_level glides to it), in time with the tempo, and with the beat while something runs. A bar
 * is so many beats of 24 ticks; a block of the audio 32 samples, 1378 of them a second */
static void drn_beat(void)
{
    static const uint8_t TICKS[DRN_NPULSE] = {0, 0, 48, 24, 12, 6, 3};
    uint32_t p = dru.v[DV_PULSE] % DRN_NPULSE, t = p == 1u ? 24u * cs.beats : TICKS[p];
    drn.pamt = t ? 230 : 0;
    if (!t)
        return;
    drx.every = t;
    drn.pinc = (uint32_t)drb.bpm * 1246612u / t;
}
static uint32_t drn_pace(void)                   /* PACE: a breath's length, ms */
{
    static const uint16_t MS[5] = {20000, 14000, 9000, 5500, 3000};
    uint32_t v = dru.v[DV_PACE] > 99u ? 99u : dru.v[DV_PACE], k = v / 25u;
    return MS[k] - (uint32_t)(MS[k] - MS[k + 1u]) * (v % 25u) / 25u;
}

/* ------------------------------------------------------------- flash --- */
/* Its settings live in the object 8.1 keeps its rhythm machine's in (once the old looper's: storage.c OBJ_CFLOOP, a log as
 * the settings': a change written as what changed, no erase while anything sounds), at the places of rhythm ids no rhythm
 * has. 8.1 still finds its own there, as it left them */
#define DRK_MAGIC 0x32444643u                    /* "CFD2" */
typedef struct {
    uint32_t magic;
    uint8_t kit[48], a[16], swing[48], b[16];    /* a, b: the drone's (drn_keep); the others 8.1's rhythms' */
    uint8_t pos[8], last, rsv[3];
    uint32_t check;                              /* FNV-1a over what comes before */
} drk_rec_t;
_Static_assert(sizeof(drk_rec_t) == 148u, "8.1's record of its rhythm machine");
static drk_rec_t drk;
static uint32_t drk_saved, drk_seen, drk_changed_ms, drk_retry_ms;
static uint8_t drk_store, drk_tidy, drk_tidying;
static uint8_t drk_lock;                         /* a backup restored the record (cf_backup.c): nothing kept till the restart */

static uint32_t drk_sum(const drk_rec_t *r) { return cfs_fnv(r, (uint32_t)__builtin_offsetof(drk_rec_t, check)); }
static int drk_ok(const void *raw, uint32_t len)
{
    const drk_rec_t *r = (const drk_rec_t *)raw;
    return len == sizeof *r && r->magic == DRK_MAGIC && r->check == drk_sum(r);
}
/* power-on, after sq_from_loop (cf_ui.c cf_ui_init): a loop of 0.3.1 still there (no free pattern for it yet) keeps the
 * object; then the drone's settings stay in RAM till the next power-on */
static void drk_load(void)
{
    static drk_rec_t r;
    st_hdr_t h;
    uint32_t m = 0;
    memset(&drk, 0xFF, sizeof drk);
    drk.last = 0;
    memset(drk.rsv, 0, sizeof drk.rsv);
    drk.magic = DRK_MAGIC;
    drk_saved = drk_seen = drk_sum(&drk);
    if (cr_safe)
        return;
    if (st_current(OBJ_CFLOOP, &h) >= 0 && h.len > 16u)
        memcpy(&m, st_buf, 4);
    if (m == CFL_MAGIC)
        return;
    st_loop_log = 1;
    drk_store = 1;
    st_check_blank(OBJ_CFLOOP);
    if (st_load(OBJ_CFLOOP, &r, sizeof r) == (int)sizeof r && drk_ok(&r, sizeof r))
        drk = r;
    drk_saved = drk_seen = drk_sum(&drk);
}
static void drk_done(int rc)
{
    if (rc < 0) {
        drk_retry_ms = fm1_ms + 1000u;
        return;
    }
    if (!drk_tidying)
        drk_saved = ((const drk_rec_t *)st_async.data)->check;
    drk_tidy = drk_tidying && rc == 1;           /* (a roll's end may still leave the old copy to erase) */
}
/* every frame: one immutable job, tried again if another saver has the writer */
static void drk_poll(uint32_t now)
{
    uint32_t h;
    int rc, quiet;
    if (!drk_store || cfs_restore_lock || drk_lock || !cu.booted || st_async_busy())
        return;
    if (drk_retry_ms && (int32_t)(now - drk_retry_ms) < 0)
        return;
    drk_retry_ms = 0;
    h = drk_sum(&drk);
    if (h != drk_seen) {
        drk_seen = h;
        drk_changed_ms = now;
    }
    quiet = now - cfs_sound_ms >= CF_SET_SILENT_MS && now - drk_changed_ms >= CF_SET_QUIET_MS;
    if (h == drk_saved) {
        if (!drk_tidy && quiet) {
            rc = st_async_tidy(OBJ_CFLOOP, drk_done);
            drk_tidy = rc == 1;
            if (!rc)
                drk_tidying = 1;
            if (rc < 0)
                drk_retry_ms = now + 1000u;
        }
        return;
    }
    if (now - drk_changed_ms < CF_SET_QUICK_MS)
        return;
    if (!quiet && felucca_dbg.last_us * 20u > HALF_FRAMES * 1000000u / FS * 17u)
        return;
    drk.check = h;
    rc = st_async_put(OBJ_CFLOOP, &drk, sizeof drk, quiet ? 0u : CFS_PLAY_HOW, drk_done);
    if (!rc)
        drk_tidying = 0;
    else
        drk_retry_ms = now + 1000u;
}
static void drk_flush(void)                      /* a backup's LIST: what is not written yet, now */
{
    st_async_drain();
    drk.check = drk_sum(&drk);
    if (drk_store && !drk_lock && drk.check != drk_saved && st_put(OBJ_CFLOOP, &drk, sizeof drk, 0u) == 0) {
        drk_saved = drk.check;
        drk_tidy = 0;
    }
}

/* the knobs, the notes, OCT and the scene, and a check of its own, since 8.1 tidies those places */
static uint8_t drn_check(const uint8_t *a, const uint8_t *b)
{
    uint32_t i, h = 77;
    for (i = 0; i < DRN_KIT_KEPT; i++)
        h = h * 31u + a[i];
    for (i = 0; i < 15u; i++)
        h = h * 31u + b[i];
    return (uint8_t)((h ^ h >> 8) % 100u);
}
static void drn_keep(void)                       /* (the player's own knobs, not where AUTO has them) */
{
    uint8_t *a = drk.a, *b = drk.b;
    const uint8_t *v = dru.live ? dru.mine : dru.v;
    if (!dru.used)
        return;
    memcpy(a, v, DRN_KIT_KEPT);
    if (!dru.live || dru.own)                    /* (nor another chord of its) */
        memcpy(b, dru.note, DRN_N);
    b[4] = (uint8_t)(dru.oct + 1);
    b[5] = dru.scene;
    b[6] = (uint8_t)(dru.own | dru.v[DV_AUTO] << 1);
    memcpy(b + 7, v + DRN_KIT_KEPT, DV_AUTO - DRN_KIT_KEPT);
    b[14] = 8;                                   /* (custom12: fewer LOOKs; 7, custom10: WANDER in SPARKS, AIR in WIND; 6: custom7 to 9; 5: custom5 and 6) */
    b[15] = drn_check(a, b);
}
static void drn_recall(void)                     /* power-on: as it was left, silent */
{
    const uint8_t *a = drk.a, *b = drk.b;
    int k, now = b[14] - 6u < 3u;
    if (b[15] != drn_check(a, b) || b[4] > 3u || b[5] >= DRN_NSCENE)
        return;
    for (k = 0; k < DV_AUTO; k++)
        dru.v[k] = k < DRN_KIT_KEPT ? a[k] : (k < DV_BREATH && b[14] == 5u) || now ?
                   b[7 + k - DRN_KIT_KEPT] : DRN_SCENE[b[5]].v[k];
    dru.v[DV_AUTO] = (uint8_t)(now ? (b[6] >> 1) % DRN_NAUTO : 0);
    for (k = 0; k < DV_N; k++)
        dru.v[k] = dru.v[k] > 100u ? DRN_SCENE[0].v[k] : dru.v[k];
    if (b[14] != 8u)
        dru.v[DV_LOOK] = DRN_LOOK_WAS[dru.v[DV_LOOK] & 7u];
    if (b[14] < 7u) {                            /* (two knobs each, till then) */
        dru.v[DV_SPARKS] = (uint8_t)(dru.v[DV_WANDER] ? (dru.v[DV_SPARKS] + dru.v[DV_WANDER]) / 2 : 0);
        dru.v[DV_WIND] = dru.v[DV_AIR] > dru.v[DV_WIND] ? dru.v[DV_AIR] : dru.v[DV_WIND];
    }
    dru.v[DV_WANDER] = dru.v[DV_AIR] = dru.v[DV_VIEW] = 0;
    if (b[14] < 7u || dru.v[DV_BLEND] >= DRN_BLEND || dru.v[DV_SOUND] >= DRN_NTYPE - 1)
        dru.v[DV_BLEND] = 0;
    for (k = 0; k < DRN_N; k++)
        dru.note[k] = b[k] < 90u ? b[k] : 0u;
    dru.oct = (int8_t)(b[4] - 1);
    dru.scene = b[5];
    dru.own = b[6] & 1u;
    dru.used = 1;
}

static uint32_t drn_speed(void) { return 12u + dru.v[DV_MOTION] * 55u / 100u; }   /* the picture's */
/* what the picture lives on: the sparks as they are heard, the drum's strokes, PULSE, and time */
static void drn_alive(uint32_t dt)
{
    uint32_t i, to, up, down, hot = 0;
    uint8_t pp = (uint8_t)(drn.pp >> 24), top = 0;
    /* how much is going on: the notes' loudness and TONE, and what has been struck, sung and played of late */
    dru.act -= (uint16_t)(dru.act * dt / 2600u + (dru.act != 0u));
    if ((uint8_t)cf_sn.onset != dru.ons || (uint8_t)cf_sn.sq_dser != dru.seqs) {
        dru.ons = (uint8_t)cf_sn.onset;
        dru.seqs = (uint8_t)cf_sn.sq_dser;
        drn_act(90);
    }
    for (i = to = 0; i < SQ_NLANE; i++)          /* (drums over it, by hand or a loop's: a blow each, the light ones a nudge) */
        to = cf_sn.sq_lane_t[i] > cf_sn.sq_lane_t[to] ? i : to;
    if (cf_sn.sq_lane_t[to] != dru.struck) {
        dru.struck = cf_sn.sq_lane_t[to];
        if (dru.on && (to == DM_H || to == DM_O || to == DM_R || to == DM_B))
            dru.kick = dru.kick > 110u ? dru.kick : 110u;
        else if (dru.on)
            drn_kick();
        drn_act(50);
    }
    for (i = 0; i < DRN_N; i++)
        top = dru.lvl[i] > top ? dru.lvl[i] : top;
    if (dru.on)
        hot = top * 24u / 100u + dru.v[DV_TONE] / 4u + dru.v[DV_WIND] / 8u + (drn.pamt ? 14u : 0u) + dru.act * 170u / 1000u;
    hot = (hot > 255u ? 255u : hot) << 8;
    dru.hot = (uint16_t)(hot > dru.hot ? dru.hot + (hot - dru.hot) * dt / 700u : dru.hot - (dru.hot - hot) * dt / 1800u);
    dru.warm = (uint16_t)(hot > dru.warm ? dru.warm + (hot - dru.warm) * dt / 4000u : dru.warm - (dru.warm - hot) * dt / 4000u);
    /* the garden comes with it: about half of what GARDEN allows for a quiet drone, all of it and fast when much goes on */
    i = 116u + (dru.warm >> 8) * 9u / 10u;
    to = dru.on ? dru.v[DV_GARDEN] * 640u / 256u * (i > 256u ? 256u : i) : 0u;
    up = dt * (50u + dru.v[DV_GARDEN]) / 100u * (90u + (uint32_t)drn_heat()) / 160u + 1u;
    down = dt * (dru.on ? 2u : 6u);
    for (i = 0; i < DRN_NSEEN; i++)
        if (dru.sp[i].m && (int32_t)(cu.now - dru.sp[i].t) >= 0) {
            flora_note_on(&flo, dru.sp[i].m, 90);
            dru.sp[i].m = 0;
            drn_kick();
            drn_act(75);
            dru.grow += dru.grow + 300u < to ? 300u : 0u;
        }
    if (drn.pamt && dru.on && pp < dru.ppw && cu.now - dru.wlast > 400u)
        drn_wave();
    dru.ppw = pp;
    if (dru.on && cu.now - dru.wlast > 2600u - (uint32_t)drn_heat() * 7u)   /* (left to itself it sends one out now and then) */
        drn_wave();
    if (dru.on && brt.turns != dru.turns && dru.v[DV_BREATH] > 10u)   /* (and every breath that goes out takes one along) */
        drn_wave();
    dru.turns = brt.turns;
    dru.wt += dt * (20u + drn_speed() / 2u);
    dru.grow = dru.grow < to ? (dru.grow + up > to ? to : dru.grow + up) :
               dru.grow > to + down ? dru.grow - down : to;   /* (half a minute or so to grow, ten seconds to go) */
    if (dru.on && !dru.v[DV_SPARKS])
        dru.mleft = 0;
    if (dru.on)
        drn_sing();
}
/* the ways between the screens: while HOME is held on HOME the keys fade and the rings gather; the DRONE's keys come out
 * of the same dark, and back; left alone, the picture grows over the keys, and shrinks again at a touch */
#define DRN_HOLD_IN 220u                         /* HOME held so long begins it, 480 ms on the DRONE is there */
static uint32_t drn_held(void)                   /* .. 0 .. 256 */
{
    uint32_t ms = cu.now - cu_home_ms;
    return cu.scr != SCR_HOME || !cu_home_ms || ms < DRN_HOLD_IN ? 0u : ms > DRN_HOLD_IN + 480u ? 256u : (ms - DRN_HOLD_IN) * 256u / 480u;
}
static int drn_full(void);
static uint8_t drn_to(int v, int to, uint32_t dt, int ms)   /* v on its way to a goal, all of it in so many ms */
{
    int d = (int)dt * 255 / ms + 1;
    return (uint8_t)(v < to ? (v + d > to ? to : v + d) : v - d < to ? to : v - d);
}
static void drn_ways(uint32_t dt)
{
    uint8_t there = cu.scr == SCR_DRONE;
    int held = (int)drn_held(), o;
    if (there != dru.there && (there || cu.scr == SCR_HOME))
        dru.veil = 200;
    dru.there = there;
    if (held)
        cu.pop = POP_NONE;
    dru.veil = held ? (uint8_t)(held * 200 / 256) : drn_to(dru.veil, 0, dt, 450);
    if (cu.scr != SCR_HOME && !there)
        dru.show = 0;
    else
        dru.show = drn_to(dru.show, there ? 255 : held * 90 / 256, dt, there ? 1100 : held ? 300 : 650);
    o = drn_full() ? dru.open + (int)dt * 256 / 900 + 1 : dru.open - (int)dt * 256 / 260 - 1;
    dru.open = (uint16_t)(!there || dru.help || cu.upd_left ? 0 : clampi(o, 0, 256));
    dru.room = (uint16_t)(dru.open < 256u ? four.on * 256 : clampi(dru.room + (four.on ? 1 : -1) * (int)(dt * 256u / 320u + 1u), 0, 256));
}
static void drn_auto(void);
static int drn_manual(void);
static void drn_man_sync(void);
static void drd_keep(void);
static void drd_recall(void);
static void drn_tick(void)                       /* once a frame, on every screen */
{
    static const uint8_t EVEN[DRN_N + 1] = {0, 100, 80, 68, 60};   /* (more notes: each a little softer) */
    static const uint16_t SLOW[DRN_N] = {700, 910, 1130, 1420};
    uint32_t dt = cu.frame_dt > 200u ? 200u : cu.frame_dt;
    int k, n, low, motion, lungs, vol, empty = 255 - brt.lung;
    if (!dru.ready) {
        dru.ready = 1;
        for (k = 0; k < DV_N; k++)
            dru.v[k] = DRN_SCENE[0].v[k];
        dru.v[DV_LEVEL] = 70;
        dru.rng = 2463534242u;
        dru.morph = 1;
        drn_recall();
        drd_recall();
    }
    if (cu.scr != SCR_DRONE)
        dru.help = 0;
    if (drn_manual())
        drn_man_sync();
    drn_auto();
    drn_keep();
    drd_keep();
    drn_waves();
    n = drn_count();
    if (!n)
        dru.on = 0;
    sqd.on = dru.on;
    sqd.vol = (uint8_t)(dru.dvol * (256u - dru.hush) >> 8);   /* (as far as it is awake) */
    low = drn_lowest();
    motion = dru.v[DV_MOTION];
    lungs = dru.v[DV_BREATH];
    if (dru.on)
        drn_trip();
    drn_plan();
    drb.bpm = (uint16_t)(cs.bpm ? cs.bpm : 120);
    drn_beat();
    ds_tune = (int8_t)(((dru.on && low >= 0 ? drn_note(low) : cs.chord.tonic) + 129) % 12 - 6);   /* (its kit of drums is on the
                                                  * bass's note, or in HOME's KEY) */
    drn_alive(dt);
    drn_ways(dt);
    dru.ph += dt * (20u + (uint32_t)motion);
    dru.vt += dt * (4u + drn_speed() / 2u) * (170u + (uint32_t)drn_heat()) / 256u;
    dru.kick = (uint8_t)(dru.kick > dt / 3u + 1u ? dru.kick - (dt / 3u + 1u) : 0u);
    vol = drn_loud() * (100 + lungs * 3 / 10 + (drn.pamt ? 40 : 0)) / 100;   /* (as loud, all in all, with what BREATH and
                                                  * PULSE take away) */
    for (k = 0; k < DRN_N; k++) {
        int a = fl_fsin((int32_t)((dru.ph / SLOW[k] + (uint32_t)k * 256u) & 1023u));
        int b = fl_fsin((int32_t)((dru.ph / SLOW[3 - k] * 3u / 2u + (uint32_t)k * 170u) & 1023u));
        int deep = motion / 2, amp = 100 - deep / 2 + ((a * deep / 2) >> 14);
        int live = dru.on && dru.note[k];
        int to = live && vol ? amp * (128 + vol * 127 / 100) / 100 * (256 - empty * lungs / 256) / 256 : 0;
        drn.v[k].gain = live ? 290 * vol * EVEN[n] / 100 * amp / 100 : 0;
        drn.v[k].bright = clampi(dru.v[DV_TONE] * 256 / 100 + ((b * motion * 60 / 100) >> 14) - (empty - 128) * lungs / 180, 0, 256);
        if (dru.note[k]) {
            uint32_t inc = drn_inc(drn_note(k) + 12 * dru.oct);
            uint32_t d = inc / 1731u * (2u + dru.v[DV_WIDE] / 5u) / 2u;   /* (a cent is a 1731st: up to 11 either way) */
            drn.v[k].inc[0] = (int32_t)(inc - d);
            drn.v[k].inc[1] = (int32_t)(inc + d);
        }
        dru.lvl[k] = (uint8_t)(to > dru.lvl[k] ? dru.lvl[k] + (to - dru.lvl[k] + 7) / 8 : dru.lvl[k] - (dru.lvl[k] - to + 7) / 8);
    }
    if (low >= 0)
        drn.low = (uint8_t)low;
    drn.sub = dru.on ? vol * dru.v[DV_SUB] * 9 / 10 : 0;
    /* BREATH, on all of it; and WIND: the weather, and the more of BREATH the more the breath itself, in through a narrow
     * mouth, higher and higher, out through an open one, falling (the bands' places: 4.67 a Hz) */
    k = dru.on ? drn_loud() * dru.v[DV_WIND] : 0;
    drn.wind = k * (100 - lungs * 3 / 4) / 100 * (70 + (fl_fsin((int32_t)(dru.ph / 1900u & 1023u)) >> 9)) / 100;
    drx.less = empty * lungs * 240 / 100;
    drx.air = k * lungs / 100 * brt.flow / 320;
    drx.af[0] = brt.out ? 4200 - brt.at * 8 : 3300 + brt.at * 7;
    drx.af[1] = brt.out ? 8900 - brt.at * 15 : 9300 + brt.at * 18;
    if (dru.on && dru.v[DV_SPARKS] && (int32_t)(dru.next - cu.now) > (int32_t)((24000u - dru.v[DV_SPARKS] * 210u) * 14u / 10u))
        dru.next = cu.now + 1000u;               /* (SPARKS went up, by hand, a scene or the dice: not the old wait) */
    if (!dru.on || (int32_t)(cu.now - dru.next) < 0)
        return;
    if (!dru.v[DV_SPARKS]) {
        dru.next = cu.now + 500u;
        return;
    }
    if (dru.mleft)                               /* (a phrase is on its way) */
        return;
    if (n >= 2 && drn_rand(100) >= 65u)
        drn_move();
    else if (dru.v[DV_MELODY] % DRN_NMELODY != DM_SPARKS)
        drn_phrase();
    else
        drn_spark(drn_steps(drn_note(low) + 23 + (int)drn_rand(25), 1, drn_fits), drb.tick);
    dru.next = cu.now + (dru.v[DV_SPARKS] > 50 && !drn_rand(3) ? 220u :   /* (now and then two or three in a row) */
                         (24000u - dru.v[DV_SPARKS] * 210u) * (60u + drn_rand(80)) / 100u);
}
/* ------------------------------------------------------- the controls --- */
static void drn_start(void)
{
    if (!dru.on) {
        dru.next = cu.now + 2000u;
        dru.trip = 0;
    }
    dru.on = 1;
}
static void drn_harmony(void)                    /* the harmony picked, over the lowest note, else over HOME's KEY */
{
    int low = drn_lowest(), k, root = low >= 0 ? dru.note[low] : DRN_LOW + (cs.chord.tonic + 7) % 12;
    for (k = 0; k < DRN_N; k++) {
        int iv = DRN_MOOD[dru.v[DV_CHORD] % DRN_NMOOD].iv[k];
        dru.note[k] = (uint8_t)(!k || iv ? root + iv : 0);
        dru.off[k] = dru.jo[k] = 0;
    }
    dru.at = dru.away = dru.mleft = 0;
    dru.own = 0;
    dru.used = 1;
    dru.serial++;
    drn_kick();
}
static void drn_key(int key)                     /* a key: its note joins, or leaves */
{
    int m = DRN_LOW + key, k, at = -1, low;
    dru.serial++;
    drn_kick();
    dru.own = dru.used = 1;
    dru.help = 0;
    for (k = 0; k < DRN_N; k++)                  /* (where WANDER and JOURNEY took them, there they stay: as lit) */
        if (dru.note[k])
            dru.off[k] = (int8_t)(drn_note(k) - dru.note[k]);
    for (k = 0; k < DRN_N; k++) {
        if (dru.note[k])
            dru.note[k] = (uint8_t)clampi(dru.note[k] + dru.off[k], 12, 89);
        dru.off[k] = dru.jo[k] = 0;
    }
    dru.at = dru.away = 0;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] == m) {
            if (dru.on)
                dru.note[k] = 0;
            else
                drn_start();
            return;
        }
    for (k = DRN_N - 1; k >= 0; k--)
        if (!dru.note[k])
            at = k;
    low = drn_lowest();
    if (at < 0) {                                /* (full: another goes, never the lowest) */
        at = (dru.last + 1) % DRN_N;
        if (at == low)
            at = (at + 1) % DRN_N;
    }
    dru.last = (uint8_t)at;
    dru.note[at] = (uint8_t)m;
    dru.off[at] = 0;
    drn_start();
}
/* ---- AUTO Manual: nothing goes its own way, and the keys are HOME's: a lower one brings its chord (the scale's, with no
 * button held), an upper one makes the chord that rings minor, a seventh .. ; it stays till the next, HOLD or not */
static int drn_manual(void) { return dru.v[DV_AUTO] == DA_MANUAL; }
static void drn_man_take(void)                   /* four voices for it, bass and fifth below, the colours on top, lowest to lowest */
{
    static const uint8_t PICK[][2] = {{3, 15}, {4, 16}, {6, 6}, {8, 8}, {10, 22}, {11, 23}, {9, 21}, {2, 26}, {1, 13}, {5, 17},
                                      {7, 7}, {0, 12}};   /* (what tells the most first) */
    const cf_chord_out_t *o = &dru.man.out;
    uint32_t m = (o->mask | o->mask >> 12) & 0xFFFu, done = 0;
    int root = o->root_note - 12 * dru.man.cfg.octave - 24, iv[DRN_N] = {0}, n = 1, i, j, k, at;
    while (root > 52)
        root -= 12;
    while (root < 24)
        root += 12;
    if (o->single) {
        int sc = cs.chord.quantize != CF_Q_OFF;
        m = (sc && !drn_in(root + 4) ? 8u : 16u) | (sc && !drn_in(root + 7) && drn_in(root + 6) ? 64u : 128u);
    }
    for (i = 0; i < 12 && n < DRN_N; i++)
        if (((m | 1u) >> PICK[i][0]) & 1u) {
            k = PICK[i][1] == 26 && !(m & 24u) ? 14 : PICK[i][1];
            for (j = n++; j > 1 && iv[j - 1] > k; j--)
                iv[j] = iv[j - 1];
            iv[j] = k;
        }
    for (i = 0; i < DRN_N; i++) {                /* (the shortest way: the lowest voice takes the lowest note) */
        for (k = 0, at = -1; k < DRN_N; k++)
            if (!((done >> k) & 1u) && (at < 0 || (dru.note[k] ? drn_note(k) : 200) < (dru.note[at] ? drn_note(at) : 200)))
                at = k;
        done |= 1u << at;
        iv[i] = i < n ? root + iv[i] : 0;
        dru.sp[i].r = (uint8_t)at;
    }
    for (i = 0; i < DRN_N; i++) {
        k = dru.sp[i].r;
        dru.note[k] = (uint8_t)iv[i];
        dru.off[k] = dru.jo[k] = 0;
    }
    dru.mbtn = o->buttons;
    dru.at = dru.away = dru.mleft = 0;
    dru.own = dru.used = 1;
    dru.serial++;
    drn_kick();
    drn_start();
}
static int drn_man_root(int pc) { return dru.on && drn_lowest() >= 0 && drn_note(drn_lowest()) % 12 == pc; }
static void drn_man_sync(void)                   /* HOME's KEY, SCALE, layout and buttons; never its Keys */
{
    cf_chord_cfg_t g = cs.chord;
    g.keys = 0;
    if (memcmp(&g, &dru.man.cfg, sizeof g))
        cf_chord_config(&dru.man, &g);
}
static void drn_man_key(int key, int down)
{
    int idx, low = drn_lowest(), btn;
    uint32_t bit = key >= 0 && key < CF_NKEYS ? 1u << key : 0u;
    if (!down && !(dru.mdown & bit))             /* (pressed on another screen) */
        return;
    dru.mdown = down ? dru.mdown | bit : dru.mdown & ~bit;
    drn_man_sync();
    btn = cf_key_role_cfg(&dru.man.cfg, key, &idx) == CF_ROLE_BUTTON;
    if (btn && cf_is_off(&dru.man.cfg, idx))     /* (HOLD: it holds in any case) */
        return;
    dru.help = 0;
    cf_chord_key(&dru.man, key, down);
    if (!down && !(btn && dru.mbtn && (dru.man.cfg.algo & 1u) && !(dru.man.held | dru.man.locked)))   /* (Lock: let go of) */
        return;
    if (dru.man.nroots)
        drn_man_take();
    else {
        key = CF_KEY_EXT + (low < 0 ? 53 : drn_note(low) + 24);
        cf_chord_key(&dru.man, key, 1);
        drn_man_take();
        cf_chord_key(&dru.man, key, 0);
    }
}
static void drn_play(void)
{
    dru.help = 0;
    if (dru.on) {
        dru.on = 0;
        return;
    }
    if (!drn_count())
        drn_harmony();
    drn_start();
}
static int drn_sings(void) { return dru.on; }
static const int8_t *drn_hands(void) { return dru.live ? dru.mhand : cfx_amt; }   /* ALGORITHM's four, not as AUTO has them */
/* a preset's drone (cf_preset.c): its 32 bytes as drn_keep wrote them, `by` semitones up; on: it rings */
static void drn_take(const uint8_t *r, int on, int by)
{
    int k;
    memcpy(drk.a, r, sizeof drk.a);
    memcpy(drk.b, r + sizeof drk.a, sizeof drk.b);
    dru.live = dru.on = 0;
    drn_recall();
    for (k = 0; k < DRN_N; k++) {
        if (dru.note[k])
            dru.note[k] = (uint8_t)clampi(dru.note[k] + by, 12, 89);
        dru.off[k] = dru.jo[k] = 0;
    }
    dru.at = dru.away = dru.mleft = 0;
    dru.morph = 20;
    dru.fade = 0;
    if (!on)
        return;
    if (!drn_count())                            /* (a ready-made one: its chord over HOME's KEY) */
        drn_harmony();
    drn_start();
}
/* .. and one from scratch: scene s, no notes yet */
static void drn_give(uint8_t *a, uint32_t s)
{
    uint8_t *b = a + sizeof drk.a;
    memset(a, 0, sizeof drk.a + sizeof drk.b);
    memcpy(a, DRN_SCENE[s].v, DRN_KIT_KEPT);
    a[DV_LEVEL] = dru.used ? dru.v[DV_LEVEL] : 55;
    b[4] = 1;
    b[5] = (uint8_t)s;
    memcpy(b + 7, DRN_SCENE[s].v + DRN_KIT_KEPT, DV_AUTO - DRN_KIT_KEPT);
    b[14] = 8;
    b[15] = drn_check(a, b);
}
static int drn_quit(void)                        /* 1: it rang, and stops */
{
    int was = dru.on;
    dru.on = 0;
    return was;
}
/* the knobs with names have so many; the rest go 0 .. 100 */
static int drn_named(int i, const char **name)
{
    int v = dru.v[i];
    switch (i) {
    case DV_CHORD: *name = dru.own ? "Yours" : DRN_MOOD[v % DRN_NMOOD].name; return DRN_NMOOD;
    case DV_SOUND: *name = DRN_TYPE[v % DRN_NTYPE].name; return DRN_NTYPE;
    case DV_JOURNEY: *name = DRN_JOURNEY[v % DRN_NJOURNEY]; return DRN_NJOURNEY;
    case DV_MELODY: *name = DRN_MELODY[v % DRN_NMELODY]; return DRN_NMELODY;
    case DV_PULSE: *name = DRN_PULSE[v % DRN_NPULSE]; return DRN_NPULSE;
    case DV_LOOK: *name = DRN_LOOK[v % DRN_NLOOK]; return DRN_NLOOK;
    case DV_COLOR: *name = DRN_COLOR[v % DRN_NCOLOR]; return DRN_NCOLOR;

    case DV_AUTO: *name = DRN_AUTO[v % DRN_NAUTO]; return DRN_NAUTO;
    default: return 0;
    }
}
static void drn_set(int i, int v)                /* a knob, and what goes with it */
{
    if (dru.v[i] == v)
        return;
    dru.v[i] = (uint8_t)v;
    if (i == DV_CHORD)
        drn_harmony();
    else if (i == DV_SOUND)
        dru.morph = dru.live ? 90 : 20;          /* (AUTO: over seconds) */
    else if (i == DV_MELODY)
        dru.mleft = 0;
    else if (i == DV_LOOK)
        dru.fade = 0;
}
static int drn_any(int i)                        /* a value for it, by chance, with some taste */
{
    const char *s;
    int n = drn_named(i, &s);
    switch (i) {
    case DV_JOURNEY: return (int)drn_rand(DJ_FOLLOW);
    case DV_PULSE: return drn_rand(2) ? (int)drn_rand(DRN_NPULSE) : 0;
    case DV_LOOK: return (dru.v[i] + 1 + (int)drn_rand(DL_AUTO - 1u)) % DL_AUTO;
    case DV_WIND: return drn_rand(2) ? (int)drn_rand(70) : 0;
    case DV_BLEND: return drn_rand(2) ? (int)drn_rand(DRN_BLEND) : 0;
    case DV_WANDER:
    case DV_VIEW:
    case DV_AIR:
    case DV_TEMPO:
    case DV_SPACE: return 0;
    default: return n ? (int)drn_rand((uint32_t)n) : 20 + (int)drn_rand(76);
    }
}
/* ---- the dials: where each is, 0 .. 100, for the settings v and the four as h has them */
static const uint8_t DK_TUNE[DRN_NMELODY][3] = {{8, 70, 33}, {30, 85, 33}, {45, 100, 31}};   /* MELODY: each kind's SPARKS from, to; its places */
static int dk_places(int i) { return i == DK_JOURNEY ? DRN_NJOURNEY : i == DK_PULSE ? DRN_NPULSE : i == DK_LOOK ? DRN_NLOOK : 0; }
static int dk_fx(int i) { return i == DK_ECHO ? CFX_H_ECHO : i == DK_WARMTH ? CFX_H_EMBER : -1; }   /* (the right half of the four's) */
static int dk_of(const uint8_t *v, const int8_t *h, int i)
{
    int n = dk_places(i), x = DK_DV[i][0] < DV_N ? v[DK_DV[i][0]] : 0;
    const uint8_t *t;
    if (n)
        return x * 100 / (n - 1);
    switch (i) {
    case DK_BLEND: return clampi(x * DRN_BLEND + v[DV_BLEND], 0, (DRN_NTYPE - 1) * DRN_BLEND);
    case DK_SPACE: return (cs.fx.on >> CFX_REVERB) & 1u ? cs.fx.v[CFX_REVERB][2] : 0;
    case DK_ECHO:
    case DK_WARMTH: x = h[dk_fx(i)]; return x > 0 ? x * 100 / CFX_BLOOM_MAX : 0;
    case DK_MELODY:                              /* nothing, single notes, phrases, runs: the more, the closer */
        if (!v[DV_SPARKS])
            return 0;
        t = DK_TUNE[x % DRN_NMELODY];
        return 1 + 34 * (x % DRN_NMELODY) + clampi(((v[DV_SPARKS] - t[0]) * t[2] + (t[1] - t[0]) / 2) / (t[1] - t[0]), 0, t[2]);
    default: return x;
    }
}
static int dk_at(int i) { return dk_of(dru.v, cfx_amt, i); }
/* what goes with a dial goes as far of its own way as the dial of its: at 0 it is at 0, at 100 at top. From where both
 * were before the dial was touched, so turned there and back all of it is as it was */
static int dk_share(int v, int was, int to, int top)
{
    top = v > top ? v : top;
    if (!to || !was)                             /* (nothing is nothing, whatever it was) */
        return to * top / 100;
    return to > was ? v + ((top - v) * (to - was) + (100 - was) / 2) / (100 - was) : to < was ? (v * to + was / 2) / was : v;
}
static void dk_set(int i, int to)                /* a dial that slides */
{
    static uint8_t from[3], left[3], wide[2], leftw[2];
    uint8_t *v = dru.v;
    int was = dk_at(i), k;
    to = clampi(to, 0, 100);
    switch (i) {
    case DK_BLEND:
        v[DV_SOUND] = (uint8_t)(to / DRN_BLEND);
        v[DV_BLEND] = (uint8_t)(to % DRN_BLEND);
        dru.morph = to == was || dru.morph > 8 ? dru.morph : 8;
        break;
    case DK_MOTION: {                            /* (the voices, the breath's depth and its pace) */
        uint8_t now[3] = {v[DV_MOTION], v[DV_BREATH], v[DV_PACE]};
        if (memcmp(now, left, 3))
            memcpy(from, now, 3);
        v[DV_MOTION] = (uint8_t)to;
        v[DV_BREATH] = (uint8_t)dk_share(from[1], from[0], to, 80);
        v[DV_PACE] = (uint8_t)dk_share(from[2], from[0], to, 70);
        for (k = 0; k < 3; k++)
            left[k] = v[DK_DV[i][k]];
        break;
    }
    case DK_SPACE: {                             /* (the reverb, everybody's, and how wide the drone lies in it) */
        uint8_t now[2] = {(uint8_t)was, v[DV_WIDE]};
        if (memcmp(now, leftw, 2))
            memcpy(wide, now, 2);
        cs.fx.v[CFX_REVERB][2] = (uint8_t)to;
        cs.fx.on = (uint8_t)((cs.fx.on & ~(1u << CFX_REVERB)) | (uint32_t)(to > 0) << CFX_REVERB);
        cf_fx_apply(&cs.fx);
        v[DV_WIDE] = (uint8_t)dk_share(wide[1], wide[0], to, 95);
        leftw[0] = (uint8_t)to;
        leftw[1] = v[DV_WIDE];
        break;
    }
    case DK_MELODY: {
        uint32_t z = to ? (uint32_t)(to - 1) / 34u : v[DV_MELODY] % DRN_NMELODY;
        const uint8_t *t = DK_TUNE[z];
        if (z != v[DV_MELODY])
            dru.mleft = 0;
        if (z != v[DV_MELODY] || !was)           /* (heard at once) */
            dru.next = cu.now + 400u;
        v[DV_MELODY] = (uint8_t)z;
        v[DV_SPARKS] = (uint8_t)(to ? t[0] + ((to - 1) % 34 * (t[1] - t[0]) + t[2] / 2) / t[2] : 0);
        break;
    }
    default: v[DK_DV[i][0]] = (uint8_t)to; break;
    }
}
/* ---- AUTO turns the dials by itself, a few at a time and slowly: the same that are on the pages, so it is seen what it
 * does and where it is going. Calm: FILTER, BLEND, MOTION and MELODY, near where the player has them. Free and Wild are
 * on their way to one mood after the other, so what comes together belongs together: Free not further than so far from the
 * player's own, now and then another picture; Wild all the way, soon, its beats and chords too. None goes where it sounds
 * bad (GOOD). SPACE and LEVEL are never touched, nor any dial that is turned by hand meanwhile (dru.yours). The player's
 * own are kept (dru.mine): when it is switched off, or the drone stops, all of it glides back. Manual (above) only puts
 * away what moves the notes, till it is left.
 * Sleep is for falling asleep to: a knob at a time slower, darker and calmer, the breath deep, then softer and softer, and
 * after twenty minutes silent and off. The night (cf_night.c) comes over it meanwhile */
static void dk_mine(int i)                       /* a dial the player has turned: it is the player's */
{
    int k;
    if (!dru.live)
        return;
    dru.yours |= (uint16_t)(1u << i);
    for (k = 0; k < 3; k++)
        if (DK_DV[i][k] < DV_N)
            dru.mine[DK_DV[i][k]] = dru.v[DK_DV[i][k]];
    if (dk_fx(i) >= 0)
        dru.mhand[dk_fx(i)] = cfx_amt[dk_fx(i)];
    for (k = 0; k < DRN_NGO; k++)
        if (dru.go[k].i == i + 1) {
            dru.go[k].i = 0;
            dru.go[k].t = cu.now + 1500u;
        }
}
static void drn_by_hand(int i)                   /* set elsewhere: a setting; -1: a whole mood; -2 - h: one of the four */
{
    int k;
    if (dru.live && i >= 0)
        dru.mine[i] = dru.v[i];
    else if (dru.live && i == -1) {
        memcpy(dru.mine, dru.v, DV_N);
        dru.mode = DA_OFF;                       /* (Manual: once more) */
        dru.yours = 0;
    } else if (dru.live) {
        dru.mhand[-2 - i] = cfx_amt[-2 - i];
        if (i == -2 - CFX_H_ECHO || i == -2 - CFX_H_EMBER)
            dk_mine(i == -2 - CFX_H_ECHO ? DK_ECHO : DK_WARMTH);
    }
    if (i == DV_CHORD || i == -1)
        memcpy(drk.b, dru.note, DRN_N);
    for (k = 0; k < DRN_NGO && i == -1; k++) {
        dru.go[k].i = 0;
        dru.go[k].t = cu.now + 5000u + (uint32_t)k * 1700u;
    }
}
static int drn_home(void)                        /* a step of the way back; 0: there */
{
    int i, left = 0, b = dk_of(dru.mine, cfx_amt, DK_BLEND) - dk_at(DK_BLEND);
    const char *s;
    if (b) {
        dk_set(DK_BLEND, dk_at(DK_BLEND) + b / 12 + (b > 0 ? 1 : -1));
        left = 1;
    }
    for (i = 0; i < DV_AUTO; i++) {
        int d = dru.mine[i] - dru.v[i];
        if (!d || i == DV_SOUND || i == DV_BLEND)
            continue;
        if (i == DV_CHORD && dru.own)            /* (the player has built another since) */
            dru.v[i] = dru.mine[i];
        else if (drn_named(i, &s))
            drn_set(i, dru.mine[i]);
        else
            dru.v[i] = (uint8_t)(dru.v[i] + d / 12 + (d > 0 ? 1 : -1));
        left = 1;
    }
    for (i = 0; i < CFX_H_N; i++) {
        int d = dru.mhand[i] - cfx_amt[i];
        cfx_amt[i] = (int8_t)(cfx_amt[i] + (d > 0) - (d < 0));
        left |= d != 0;
    }
    return left;
}
static uint32_t drn_awake(void) { return (int32_t)(dru.turn - cu.now) > 0 ? dru.turn - cu.now : 0u; }   /* Sleep: ms left */
static int drn_sleeps(void) { return dru.on && dru.live == 1 && dru.v[DV_AUTO] == DA_SLEEP; }
static const uint8_t DRN_DREAM[][2] = {{DV_TONE, 14}, {DV_MOTION, 30}, {DV_WIDE, 60}, {DV_SPARKS, 0}, {DV_GARDEN, 80}, {DV_PACE, 24},
                                       {DV_BREATH, 85}, {DV_SUB, 40}, {DV_WIND, 25}};   /* where Sleep leads */
static int dk_auto(int i)                        /* AUTO has this dial */
{
    return dru.on && dru.live == 1 && dru.v[DV_AUTO] != DA_MANUAL && i != DK_SPACE && i != DK_LEVEL && !((dru.yours >> i) & 1u);
}
static int dk_goal(int i)                        /* .. and turns it to there, -1: nowhere just now */
{
    uint32_t k;
    if (!dk_auto(i))
        return -1;
    for (k = 0; k < sizeof DRN_DREAM / 2u && drn_sleeps(); k++)
        if (DRN_DREAM[k][0] == DK_DV[i][0] || (i == DK_MELODY && DRN_DREAM[k][0] == DV_SPARKS))
            return DRN_DREAM[k][1];
    for (k = 0; k < DRN_NGO && !drn_sleeps(); k++)
        if (dru.go[k].i == i + 1)
            return dru.go[k].to;
    return -1;
}
static void drn_auto(void)
{
    static const uint8_t SLIDE[] = {DK_FILTER, DK_BLEND, DK_MOTION, DK_MELODY, DK_SUB, DK_ECHO, DK_WARMTH};
    static const uint8_t GOOD[sizeof SLIDE][2] = {{12, 84}, {0, 100}, {10, 85}, {0, 90}, {0, 60}, {0, 67}, {0, 34}};
    static const uint8_t SOFT[] = {DV_WIDE, DV_WIND, DV_GARDEN};   /* (what has no dial goes with the mood) */
    static const uint8_t PICK[] = {DV_COLOR, DV_LOOK, DV_JOURNEY, DV_PULSE, DV_CHORD};
    static const struct { uint16_t rest, turn; uint8_t far, step, picks, some; } A[4] = {
        {0, 0, 0, 0, 0, 0}, {5000, 45000, 18, 240, 1, 4}, {2500, 24000, 45, 130, 3, sizeof SLIDE}, {700, 10000, 100, 45, 5, sizeof SLIDE}};
    const uint32_t a = dru.on ? dru.v[DV_AUTO] % DRN_NAUTO : 0u;
    int k, j;
    if (a != dru.mode && dru.mode == DA_MANUAL && dru.live == 1)
        drn_set(DV_JOURNEY, dru.mine[DV_JOURNEY]);
    k = a == DA_MANUAL && dru.mode != a;         /* (just begun) */
    dru.mode = (uint8_t)a;
    if (!a) {
        dru.live = (uint8_t)(dru.live && drn_home() ? 2 : 0);
        dru.hush = 0;
        return;
    }
    if (dru.live != 1) {
        if (!dru.live) {
            memcpy(dru.mine, dru.v, DV_N);
            memcpy(dru.mhand, cfx_amt, CFX_H_N);
        }
        dru.live = 1;
        dru.yours = 0;
        dru.turn = cu.now + (a == DA_SLEEP ? DRN_SLEEP_MS : a == DA_MANUAL ? 0u : A[a].turn / 2u);
        dru.goal = dru.scene;
        for (j = 0; j < DRN_NGO; j++) {
            dru.go[j].i = 0;
            dru.go[j].t = cu.now + (uint32_t)j * 900u;
        }
    }
    dru.hush = 0;
    if (a == DA_MANUAL) {
        if (k)
            dru.v[DV_JOURNEY] = dru.v[DV_SPARKS] = 0;
        return;
    }
    if (a == DA_SLEEP) {
        uint32_t left = drn_awake();
        dru.hush = (uint16_t)(left < DRN_HUSH_MS ? 256u - left / (DRN_HUSH_MS / 256u + 1u) : 0u);
        if ((int32_t)(cu.now - dru.go[0].t) >= 0) {   /* (a step every eight seconds: eleven minutes for the longest way) */
            dru.go[0].t = cu.now + 8000u;
            for (k = 0; k < (int)(sizeof DRN_DREAM / 2u); k++) {
                uint8_t *v = &dru.v[DRN_DREAM[k][0]], to = DRN_DREAM[k][1];
                *v = (uint8_t)(*v + (*v < to) - (*v > to));
            }
            for (k = 0; k < CFX_H_N; k++)
                cfx_amt[k] = (int8_t)(cfx_amt[k] - (cfx_amt[k] > 0) + (cfx_amt[k] < 0));
            if (left < DRN_HUSH_MS) {
                drn_set(DV_PULSE, 0);
                drn_set(DV_JOURNEY, DJ_STAY);
            }
        }
        if (!left)                               /* (good night: off, and the knobs the player's again) */
            dru.on = dru.v[DV_AUTO] = DA_OFF;
        return;
    }
    for (k = 0; k < DRN_NGO; k++) {
        int i = dru.go[k].i - 1, s, own, far = A[a].far, lo, hi;
        if ((int32_t)(cu.now - dru.go[k].t) < 0)
            continue;
        if (i < 0) {                             /* (another one, not one that is on its way already) */
            s = (int)drn_rand(A[a].some);
            i = SLIDE[s];
            for (j = 0; j < DRN_NGO; j++)
                if (dru.go[j].i == i + 1)
                    return;
            if (!dk_auto(i) || (dk_fx(i) >= 0 && cfx_amt[dk_fx(i)] < 0)) {   /* (the player's; or turned to its other side) */
                dru.go[k].t = cu.now + A[a].rest;
                continue;
            }
            own = dk_of(dru.mine, dru.mhand, i), lo = GOOD[s][0], hi = GOOD[s][1];
            if (dk_fx(i) >= 0)
                j = (int)drn_rand((uint32_t)hi + 1u);
            else if (a == DA_CALM)               /* (no tune where there was none) */
                j = !own && i == DK_MELODY ? 0 : own - far + (int)drn_rand(2u * (uint32_t)far + 1u);
            else
                j = dk_of(DRN_SCENE[dru.goal].v, dru.mhand, i) - 8 + (int)drn_rand(17);
            j = clampi(clampi(j, own - far, own + far), lo < own ? lo : own, hi > own ? hi : own);
            dru.go[k].i = (uint8_t)(i + 1);
            dru.go[k].to = (int8_t)j;
        }
        s = dru.go[k].to > dk_at(i) ? 1 : dru.go[k].to < dk_at(i) ? -1 : 0;
        if (dk_fx(i) >= 0)
            cfx_amt[dk_fx(i)] = (int8_t)(cfx_amt[dk_fx(i)] + s);
        else if (s)
            dk_set(i, dk_at(i) + s);
        dru.go[k].t = cu.now + (uint32_t)A[a].step * (dk_fx(i) >= 0 ? 8u : 1u);
        if (!s || (s > 0 ? dk_at(i) >= dru.go[k].to : dk_at(i) <= dru.go[k].to)) {
            dru.go[k].i = 0;
            dru.go[k].t = cu.now + A[a].rest + drn_rand(A[a].rest);
        }
    }
    if (a != DA_CALM && (int32_t)(cu.now - dru.soft) >= 0) {
        dru.soft = cu.now + A[a].step * 6u;
        for (k = 0; k < (int)sizeof SOFT; k++) {
            int own = dru.mine[SOFT[k]], to = clampi(DRN_SCENE[dru.goal].v[SOFT[k]], own - A[a].far, own + A[a].far), at = dru.v[SOFT[k]];
            to = SOFT[k] == DV_WIND && to > 40 && to > own ? own > 40 ? own : 40 : to;   /* (no storm by itself) */
            if (SOFT[k] != DV_WIDE || !((dru.yours >> DK_SPACE) & 1u))
                dru.v[SOFT[k]] = (uint8_t)(at + (to > at) - (to < at));
        }
    }
    if ((int32_t)(cu.now - dru.turn) >= 0) {     /* (one of the named, now and then the player's own again) */
        k = PICK[drn_rand(A[a].picks)];
        dru.goal = (uint8_t)drn_rand(DRN_NSCENE);
        for (j = DK_JOURNEY; j < DK_N && DK_DV[j][0] != k; j++) {}
        if ((k != DV_CHORD || !dru.own) && !(j < DK_N && !dk_auto(j)))
            drn_set(k, drn_rand(3) ? DRN_SCENE[dru.goal].v[k] : dru.mine[k]);
        dru.turn = cu.now + A[a].turn / 2u + drn_rand(A[a].turn);
    }
}
static void drn_scened(void)                     /* a new scene: its chord, unless the player has built one */
{
    dru.morph = 20;
    dru.fade = 0;
    dru.help = 0;
    dru.used = 1;
    if (!dru.own || drn_count() < 2)
        drn_harmony();
    drn_by_hand(-1);
    drn_start();
}
static void drn_presets(int d)                   /* a whole scene; it starts to play */
{
    int k;
    dru.scene = (uint8_t)wrapi(dru.scene + d, DRN_NSCENE);
    for (k = 0; k < DV_N; k++)
        if (!drn_stays(k))
            dru.v[k] = DRN_SCENE[dru.scene].v[k];
    drn_scened();
    ui_say("Mood: ", DRN_SCENE[dru.scene].name);
}
static void drn_dice(void)                       /* REC: everything at once, somewhere new */
{
    int k;
    dru.rng ^= cu.now << 7 | 1u;
    for (k = 0; k < DV_N; k++)
        if (!drn_stays(k))
            dru.v[k] = (uint8_t)drn_any(k);
    drn_scened();
    ui_say("Surprise: ", DRN_LOOK[dru.v[DV_LOOK]]);
}
/* the page of drums: its own (cf_seqp.c sq_drn), one pattern there is always, changed as it goes; they start and stop with
 * the drone, no loop knows of them */
static int drn_pads(void) { return cu.scr == SCR_DRONE && dru.page == DRN_PADS; }
static void drn_pads_turn(int k, int d)
{
    if (k == 0)
        lp_beat_turn(d);
    else if (k == 1)
        sq_kit_turn(sq_cur(), d);
    else if (k == 2)
        sqd.amt = (int8_t)clampi(sqd.amt + d, -SQD_MAX, SQD_MAX);
    else
        drn_tempo(d, 0);
    sqd.used = 1;
}
static void drn_pads_info(int k, cf_knob_t *o)
{
    if (k == 0) {
        lp_beat_info(o);
    } else if (k == 1) {
        kfmt(o->name, 12, "KIT");
        kfmt(o->val, 14, sq_kit_name(sq_cur()));
    } else if (k == 3) {
        drn_tempo(0, o);
        kfmt(o->name, 12, "TEMPO");
    } else {
        kfmt(o->name, 12, "HITS");
        kfmt(o->val, 14, sqd.amt ? sqd.amt < 0 ? "Fewer" : "More" : "As set");
        o->bar = (int16_t)((sqd.amt + SQD_MAX) * 255 / (2 * SQD_MAX));
    }
}
static void drn_pads_rec(void)                   /* REC: away with them, and once more: back */
{
    sq_pat_t *p = &sq_drn.p;
    if (!sq_drums(p)) {
        lp_beat_turn(0);                         /* (RHYTHM's first place: what was there before) */
        cf_message(sq_drums(p) ? "Your drums are back" : "No drums yet:\n[KNOB1] a rhythm");
        return;
    }
    lp_was = *p;
    memset(p->hit, 0, sizeof p->hit);
    lpu.kind = LP_BEAT;
    lpu.pat = SQ_NPAT;
    lpu.trk = SQ_DRUMS;
    lpu.sum = lp_sum(p, SQ_DRUMS);
    sq_changed(p);
    cf_message("Drums cleared:\n[REC] brings them back");
}
/* kept in the drone's record, in the places 8.1 has its rhythm machine's kits, swings and positions: the steps of both
 * bars, the drums' levels, SWING, VOLUME, HITS, and the kit (with a mark that these are the drone's) */
static uint8_t *drd_at(uint32_t i) { return i < 48u ? &drk.kit[i] : i < 96u ? &drk.swing[i - 48u] : &drk.pos[i - 96u]; }
static uint8_t *drd_more(uint32_t n) { return drd_at(n < 4u ? 44u + n : 88u + n); }
static void drd_steps(int out)
{
    uint32_t i, l;
    for (i = 0; i < 2u * 4u * SQ_NLANE; i++) {
        uint32_t b = i / (4u * SQ_NLANE), k = i % (4u * SQ_NLANE);
        uint8_t *h = (uint8_t *)&sq_drn.p.hit[k / 4u][b] + k % 4u, *r = drd_at(b * 48u + k);
        *(out ? r : h) = *(out ? h : r);
    }
    for (l = 0; l < SQ_NLANE; l++)
        *(out ? drd_more(l) : &sq_drn.p.dlev[l]) = *(out ? &sq_drn.p.dlev[l] : drd_more(l));
}
static void drd_keep(void)                       /* every frame */
{
    sq_pat_t *p = &sq_drn.p;
    if (!sqd.used)
        return;
    drd_steps(1);
    *drd_more(11) = p->swing;
    *drd_more(12) = dru.dvol;
    *drd_more(13) = (uint8_t)(sqd.amt + SQD_MAX);
    *drd_more(14) = (uint8_t)(0xA0u | (sq_tbars(p, SQ_DRUMS) > 1u) << 4 | p->kit);
}
static void drd_recall(void)                     /* power-on */
{
    sq_pat_t *p = &sq_drn.p;
    uint32_t tag = *drd_more(14), kit = tag & 15u, l;
    int ours = tag >> 5 == 5u && kit < SQ_NKIT && *drd_more(11) <= 100u && *drd_more(12) <= 100u && *drd_more(13) <= 2u * SQD_MAX;
    sq_fresh(p, cs.beats);
    if (ours)
        drd_steps(0);
    p->swing = ours ? *drd_more(11) : 0u;
    dru.dvol = ours ? *drd_more(12) : 100u;
    sqd.amt = (int8_t)(ours ? *drd_more(13) - SQD_MAX : 0);
    p->tb[SQ_DRUMS] = (uint8_t)(!ours || tag & 16u ? 2 : 1);
    p->kit = (uint8_t)(ours ? kit : SQ_KIT_DRONE);
    for (l = 0; l < SQ_NLANE; l++)
        p->dkit[l] = p->kit;
    sqd.used = (uint8_t)ours;
}
static struct { uint32_t ms; uint8_t i; } dkt;   /* the dial turned last, and when: what it does is shown over the picture */
static void drn_knob_turn(int k, int d)
{
    int i, n;
    dru.help = 0;
    if (dru.page == DRN_PADS) {
        drn_pads_turn(k, d);
        return;
    }
    i = dru.page * 4 + k;
    n = dk_places(i);
    dru.used = 1;
    dkt.i = (uint8_t)i;
    dkt.ms = cu.now | 1u;
    if (dk_fx(i) >= 0) {                                            /* (its left half, reverse or dusty, is FX's: from there only back) */
        int h = cfx_amt[dk_fx(i)];
        cfx_turn(dk_fx(i), d > 0 || h + d >= 0 ? d : h > 0 ? -h : 0);
    } else if (n)                                  /* (a place a click, an end at both sides) */
        drn_set(DK_DV[i][0], clampi(dru.v[DK_DV[i][0]] + (d > 0 ? 1 : -1), 0, n - 1));
    else
        dk_set(i, dk_at(i) + d * 4);
    dk_mine(i);
}
static void dk_word(int i, char *to)             /* where it is, in a word or a number */
{
    const char *s;
    int v = dk_at(i), h = dk_fx(i);
    if (h >= 0 && cfx_amt[h] < 0)
        s = i == DK_ECHO ? "reverse" : "dusty";
    else if (h == CFX_H_ECHO && cfx_amt[h])
        s = cfx_echo_name();
    else if (i == DK_LOOK && cf_bare)
        s = "no picture";
    else if (dk_places(i))
        (void)drn_named(DK_DV[i][0], &s);
    else if (i == DK_BLEND)
        s = DRN_TYPE[(v + DRN_BLEND / 2) / DRN_BLEND].name;
    else if (i == DK_MELODY && v)
        s = DRN_MELODY[dru.v[DV_MELODY] % DRN_NMELODY];
    else if (!v && i != DK_FILTER)
        s = i == DK_MOTION ? "Still" : "Off";
    else {
        kint(to, v, 0);
        return;
    }
    kfmt(to, 14, s);
}
static void drn_knob_info(int k, cf_knob_t *o)
{
    int i = dru.page * 4 + k;
    if (dru.page == DRN_PADS) {
        drn_pads_info(k, o);
        return;
    }
    kfmt(o->name, 12, DK_NAME[i]);
    dk_word(i, o->val);
    o->bar = (int16_t)(dk_at(i) * 255 / 100);
    o->dis = i == DK_LOOK && cf_bare;
}
static void drn_auto_turn(int d)                 /* ALGORITHM here: Manual, Off, Calm .. Sleep */
{
    static const char *const SAY[DRN_NAUTO] = {
        "AUTO off: all of it\nback to your own", "AUTO Calm: slowly,\nnear where you have it", "AUTO Free: from one mood\nto the next",
        "AUTO Wild: fast and far,\nbeats and chords too", "AUTO Sleep: softer, slower,\nsilent in 20 minutes",
        "Manual: the chords are yours\nlower keys pick, upper change"};
    int was = dru.v[DV_AUTO], v = (clampi((was + 1) % DRN_NAUTO + (d > 0 ? 1 : -1), 0, DRN_NAUTO - 1) + DRN_NAUTO - 1) % DRN_NAUTO;
    dru.used = 1;
    dru.help = 0;
    if (v != was)
        dru.turn = cu.now + (v == DA_SLEEP ? DRN_SLEEP_MS : 5000u);
    dru.v[DV_AUTO] = (uint8_t)v;
    cf_message(!v && was == DA_MANUAL ? "Manual off: it moves\nby itself again" : SAY[v]);
}
static int drn_has(int key)                      /* it sounds there (where WANDER and JOURNEY have taken it) */
{
    int k;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] && drn_note(k) == DRN_LOW + key)
            return 1;
    return 0;
}

/* on the other screens: is a note on the keys one the drone holds, in any octave? And the colour it is shown in: the
 * drone's own flower's, or the next that stands out from the interface's */
static int drn_sounds(int n) { return dru.on && cu.scr != SCR_DRONE && n >= 0 && drn_chordal(n); }
static int drn_tint(void)
{
    static const uint8_t ELSE[4] = {FL_R_SEA, FL_R_FIRE, FL_R_ROSE, FL_R_LIME};
    int low = drn_lowest(), r = low < 0 ? FL_R_ROSE : fl_plant_ramp(dru.note[low]), i, k;
    for (i = 0; i < 4; i++) {
        uint32_t a = cf_pal[FL_C(r, 1)], b = cf_pal[C_ACC(1)];
        int far = 0;
        for (k = 0; k < 24; k += 8) {
            int d = (int)(a >> k & 255u) - (int)(b >> k & 255u);
            far += d < 0 ? -d : d;
        }
        if (far > 150 && r != FL_R_SAND)
            break;
        r = ELSE[i];
    }
    return r;
}

static uint8_t drn_glow(int n)                   /* .. a key's, for its cap (cf_draw.c): 0 none; 0x80 on the breath in */
{
    return drn_sounds(n) ? (uint8_t)((drn_tint() + 1) | (brt.lung > 110 ? 0x80 : 0)) : 0;
}

/* ---------------------------------------------------------- its page --- */
static void drn_picture(int y0, int h);           /* (cf_dronev.c: h lines of it, from y0) */
static int ngt_frog(void);                        /* (cf_night.c) */
static void ngt_guest(int foot);                  /* (cf_nightv.c) */
/* playing and left alone: the whole screen; the first touch brings the keys and the knobs back */
static int drn_full(void)
{
    return cu.scr == SCR_DRONE && dru.on && !drn_pads() && !dru.help && (!cu.pop || cu.pop == POP_KNOB || four.on) && !cu.upd_left &&
           cu.idle_ms > DRN_FULL_MS;
}
static int drn_foot(void)                       /* where the whole picture ends: at the four's panel, while that is up */
{
    int r = dru.room;
    return (FB_H - (FB_H - 1 - Y_KNOBS + 5) * (r * r / 256 * (768 - 2 * r) / 256) / 256) & ~1;
}
static int drn_opened(int *y0, int *h)           /* the picture on its way there and back: slow, faster, slow */
{
    int o = dru.open;
    o = o * o / 256 * (768 - 2 * o) / 256;
    *y0 = (Y_VIEW * (256 - o) / 256) & ~1;
    *h = (H_VIEW + (drn_foot() - H_VIEW) * o / 256) & ~1;
    return cu.scr == SCR_DRONE && dru.open;
}
static void drn_spell(cf_spell_t *sp)            /* in HOME's key its way; else as its own lowest note's, major or minor */
{
    int low = drn_lowest(), k, minor = 0;
    *sp = cu_spell;
    if (low < 0 || drn_scaled())
        return;
    for (k = 0; k < DRN_N; k++)
        minor |= dru.note[k] && (dru.note[k] - dru.note[low]) % 12 == 3;
    cf_key_spell(dru.note[low] % 12, minor ? CF_SC_MINOR : CF_SC_MAJOR, sp);
}
static void draw_help(const char *const *l);     /* (cf_seqv.c) */
static void drn_help(void)                       /* GLO, as on the SEQUENCER */
{
    static const char *const L[] = {"[PLAY] start, stop", "keys: a note in or out", "[PRESETS] another mood",
                                    "[SELECT] more dials, drums", "[ALGO] AUTO turns the dials", "[FX] effects  [REC] surprise",
                                    "[HOME] play over it", "[OCT-] with [OCT+]: all stops", "[GLO] close", 0};
    static const char *const LM[] = {"lower keys: a chord", "upper keys: its kind", "it rings till the next one", "[PRESETS] another mood",
                                     "[SELECT] more dials, drums", "[ALGO] right: Manual off",
                                     "[HOME] play over it", "[OCT-] with [OCT+]: all stops", "[GLO] close", 0};
    static const char *const LP[] = {"upper: a drum  lower: steps", "hold a step: accent", "[KNOB1] a ready rhythm",
                                     "[KNOB3] fewer hits, or more", "[REC] clears, again: back",
                                     "a drum with [OCT-] [OCT+] rolls", "[PLAY] drone and drums",
                                     "[SELECT] back to its dials", "[GLO] close", 0};
    draw_help(drn_pads() ? LP : drn_manual() ? LM : L);
}
static void drn_label(int x, int y, const char *t, uint8_t c, const char *more)    /* on a dark tag of 14 rows from y,
                                                  * over the bright pictures too; more: what follows it, paler */
{
    fb_rbox(x - 4, y, fb_text_w(&CF_FONT_UI, t, 1) + (more ? 6 + fb_text_w(&CF_FONT_UI, more, 1) : 0) + 7, 14, 2, FL_BG);
    x += fb_text(&CF_FONT_UI, x, y, t, c, 1);
    if (more)
        fb_text(&CF_FONT_UI, x + 6, y, more, FL_INK2, 1);
}
static int drn_notes(const int8_t *jo, uint8_t *nt)   /* the notes, low to high, with JOURNEY's steps jo; 0: as they are now */
{
    int i, j, n = 0;
    for (i = 0; i < DRN_N; i++)
        if (dru.note[i]) {
            int m = jo ? dru.note[i] + jo[i] : drn_note(i);
            for (j = n++; j && nt[j - 1] > m; j--)
                nt[j] = nt[j - 1];
            nt[j] = (uint8_t)m;
        }
    return n;
}
static int drn_called(const uint8_t *nt, int n, char *name, char *notes)   /* 20 each: their names, and the chord they make; 0: none */
{
    cf_spell_t sp;
    fnd_t c;
    uint32_t pcs = 0;
    int k;
    drn_spell(&sp);
    notes[0] = 0;
    for (k = 0; k < n; k++) {
        char at[4];
        cf_pc_name(nt[k] % 12, &sp, at);
        if (k)
            str_cpy(notes + str_len(notes), " ", 2);
        str_cpy(notes + str_len(notes), at, 4);
        pcs |= 1u << nt[k] % 12;
    }
    if (!n)
        return 0;
    fnd_read(pcs, nt[0] % 12, &c);
    if (!fnd_chord(&c))
        return 0;
    {
        char b[16];
        cf_chord_name(c.root, c.mask, c.bass != c.root ? c.bass : -1, &sp, b);
        fb_signs(b, name, 20);
    }
    return 1;
}
static int drn_names(char *name, char *notes)
{
    uint8_t nt[DRN_N];
    int n = drn_notes(0, nt);
    return drn_called(nt, n, name, notes);
}
static const char *drn_chip(char *nm, char *b)   /* HOME's top line while it rings: its chord (a long one without its bass);
                                                  * notes that are none: its name. 20 each */
{
    uint32_t i;
    if (!drn_names(nm, b))
        return "DRONE";
    for (i = str_len(nm); i && fb_text_w(&CF_FONT_UI, nm, 1) > 56; i--)
        if (nm[i] == '/')
            nm[i] = 0;
    return i ? nm : "DRONE";
}
static int ns_on(void);                          /* (cf_notesv.c: the notes are shown) */
static void ns_big(const char *name, const uint8_t *note, int n, const cf_spell_t *sp);
static int drn_panel(void);                      /* (cf_dialv.c: what the dial that turns does; 0: none does) */
static void drn_corner(int row, const char *t, uint8_t c)   /* a tag at the right, one under the other */
{
    drn_label((cf_bare && ns_on() ? 126 : 234) - fb_text_w(&CF_FONT_UI, t, 1), Y_VIEW + 2 + row * 15, t, c, 0);
}
static void drn_caption(const char *t)           /* at the bottom, on a dark tag too */
{
    int w = chip_text(0, 0, t, 0, 0);
    fb_rbox(FB_W / 2 - w / 2 - 6, Y_VIEW + H_VIEW - 19, w + 12, 16, 3, FL_BG);
    draw_chip_text_c(Y_VIEW + H_VIEW - 18, t, FL_INK2);
}
static void draw_drone(void)
{
    char b[20], nm[20];
    int row = 0, named;
    drn_picture(Y_VIEW, H_VIEW);
    if (dru.veil >= 120)                         /* (just come in: the names after the picture) */
        return;
    named = drn_names(nm, b);
    if (b[0] && cf_bare && ns_on()) {
        uint8_t nt[DRN_N];
        cf_spell_t sp;
        int n = drn_notes(0, nt);
        drn_spell(&sp);
        ns_big(named ? nm : "", nt, n, &sp);
    } else if (b[0] && cf_bare)
        draw_big(named ? nm : b, FL_INK);
    else if (b[0])                               /* (the chord; notes that are none by their names) */
        drn_label(6, Y_VIEW + 2, named ? nm : b, FL_INK, 0);
    if (dru.oct) {
        str_cpy(b, "OCT +0", 8);
        b[4] = dru.oct < 0 ? '-' : '+';
        b[5] = (char)('0' + (dru.oct < 0 ? -dru.oct : dru.oct));
        drn_corner(row++, b, C_ACC(1));
    }
    if (drn_sleeps()) {                          /* (the minutes left) */
        str_cpy(b, "SLEEP ", 8);
        kint(b + 6, (int)(drn_awake() / 60000u) + 1, 0);
    }
    else {
        str_cpy(b, "AUTO ", 8);
        str_cpy(b + 5, DRN_AUTO[dru.v[DV_AUTO] % DRN_NAUTO], 8);
    }
    if (dru.v[DV_AUTO])
        drn_corner(row, drn_manual() ? "MANUAL" : b, C_ACC(dru.on && brt.lung > 120 ? 0 : 1));
    if (!dru.help && drn_panel())
        return;
    if (!dru.on)
        drn_caption(drn_pads() ? "[PLAY] the drone and its drums" : "[PLAY] or a key starts it");
    else if (drn_pads() && sq_roll_says())
        drn_caption(sq_roll_says());
    if (dru.help)
        drn_help();
}
