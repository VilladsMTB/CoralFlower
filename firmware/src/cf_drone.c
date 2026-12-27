/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the DRONE, a player that keeps itself going (HOME held on HOME opens it).
 *
 * Up to four notes ring for as long as you like: a key adds one or takes it away. They breathe as someone does (BREATH
 * how deep, PACE how fast, AIR how much of it is heard: cf_breath.c), stir by themselves (MOTION), change a note now and
 * then and sing over the harmony (WANDER, MELODY: single sparks, short phrases, a run through the chord), beat with the
 * tempo (PULSE), have a soft drum tuned to them (BEAT) and travel to other chords (JOURNEY), or go along with the ones
 * played on HOME (Follow). AUTO turns the knobs by itself, and gives them back. PRESETS turns through whole scenes, a
 * sound and a picture that belong together; SELECT turns the knobs' six pages; REC rolls the dice. It rings on under the
 * other screens, so there is something to play over; its own voices (cf_fx.c drn_mix) take none from the parts, and the
 * effects, with ALGORITHM's four, are on it as on the rest. The audio side only follows the pitches, levels and
 * brightnesses set here once a frame.
 * The picture (LOOK) is drawn from what sounds: the notes shape it, their loudness lights it, sparks, strokes and beats
 * kick it, and the longer it rings the more it is overgrown with flowers (GARDEN).
 * Left alone it takes the whole screen (VIEW). Kept over a power-off, silent (drn_keep). Included by cf_ui.c. */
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
/* the knobs, in the order they are kept (drn_keep), and where they are: page by page (SELECT), K1 .. K4 each */
enum { DV_TONE, DV_MOTION, DV_WANDER, DV_LEVEL, DV_CHORD, DV_SOUND, DV_JOURNEY, DV_PULSE,
       DV_WIDE, DV_SUB, DV_WIND, DV_SPARKS, DV_LOOK, DV_COLOR, DV_SPEED, DV_VIEW, DV_BEAT, DV_BUSY, DV_MELODY, DV_GARDEN,
       DV_BREATH, DV_PACE, DV_AIR, DV_AUTO, DV_N };
#define DRN_KIT_KEPT 16                          /* so many are kept in drk.a, the rest in drk.b (drn_keep) */
#define DRN_PADS (DV_N / 4)                      /* the page after them: the keys are drums, to play over it */
#define DRN_NPAGE (DRN_PADS + 1)
static const char *const DRN_PAGE[DRN_NPAGE] = {"Play", "Chords", "Motion", "Life", "Sound", "Picture", "Drums"};
static const uint8_t DRN_AT[DV_N] = {DV_TONE, DV_BREATH, DV_PACE, DV_LEVEL, DV_CHORD, DV_SOUND, DV_JOURNEY, DV_AUTO,
                                     DV_MOTION, DV_PULSE, DV_BEAT, DV_BUSY, DV_WANDER, DV_MELODY, DV_SPARKS, DV_GARDEN,
                                     DV_WIDE, DV_SUB, DV_WIND, DV_AIR, DV_LOOK, DV_COLOR, DV_SPEED, DV_VIEW};
static const char *const DRN_KNOB[DV_N] = {"TONE", "MOTION", "WANDER", "LEVEL", "CHORD", "SOUND", "JOURNEY", "PULSE",
                                           "WIDE", "SUB", "WIND", "SPARKS", "LOOK", "COLOR", "SPEED", "VIEW",
                                           "BEAT", "BUSY", "MELODY", "GARDEN", "BREATH", "PACE", "AIR", "AUTO"};
enum { DJ_STAY, DJ_SLOW, DJ_MEDIUM, DJ_FAST, DJ_FOLLOW, DRN_NJOURNEY };
static const char *const DRN_JOURNEY[DRN_NJOURNEY] = {"Stay", "Slow", "Medium", "Fast", "Follow"};
static const char *const DRN_BEAT[DRB_NKIT + 1] = {"Off", "Heart", "Taiko", "Frame", "Dust", "Ritual"};
enum { DM_SPARKS, DM_PHRASES, DM_ARP, DRN_NMELODY };
static const char *const DRN_MELODY[DRN_NMELODY] = {"Sparks", "Phrases", "Arp"};
#define DRN_NPULSE 7
static const char *const DRN_PULSE[DRN_NPULSE] = {"Off", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32"};
enum { DA_OFF, DA_CALM, DA_FREE, DA_WILD, DA_SLEEP, DRN_NAUTO };
static const char *const DRN_AUTO[DRN_NAUTO] = {"Off", "Calm", "Free", "Wild", "Sleep"};
#define DRN_SLEEP_MS 1200000u                    /* Sleep: silent after so long; .. */
#define DRN_HUSH_MS 780000u                      /* .. and so much of it getting softer */
enum { DL_RINGS, DL_TUNNEL, DL_KALEIDO, DL_LAVA, DL_RIDGES, DL_GALAXY, DL_PETALS, DL_AUTO, DRN_NLOOK };
static const char *const DRN_LOOK[DRN_NLOOK] = {"Rings", "Tunnel", "Kaleido", "Lava", "Ridges", "Galaxy", "Petals", "Auto"};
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
/* the scenes (PRESETS): every knob but LEVEL, VIEW and AUTO, which stay as they are (drn_stays) */
#define DRN_NSCENE 11
static const struct { const char *name; uint8_t v[DV_N]; } DRN_SCENE[DRN_NSCENE] = {
    /*             tone mot wan lvl chord sound    jou pul  wid sub wnd spk  look       col spd view beat busy mel gard  brt pace air */
    {"Dawn",       {35, 45, 40, 0,  0, DT_VELVET,  0, 0,  32, 0, 0, 60,   DL_RINGS,   0, 40, 0,  0, 0, 1, 70,   45, 50, 16}},
    {"Deep Sea",   {20, 70, 30, 0,  1, DT_VELVET,  1, 0,  70, 60, 45, 40, DL_LAVA,    2, 24, 0,  0, 0, 0, 60,   60, 24, 30}},
    {"Cathedral",  {60, 40, 35, 0,  2, DT_CHOIR,   1, 0,  60, 30, 8, 50,  DL_KALEIDO, 3, 30, 0,  0, 0, 1, 80,   35, 36, 8}},
    {"Warp",       {72, 80, 60, 0,  3, DT_STORM,   2, 4,  50, 40, 10, 70, DL_TUNNEL,  6, 70, 0,  4, 40, 2, 60,  12, 80, 0}},
    {"Orbit",      {45, 60, 80, 0,  4, DT_GLASS,   0, 0,  70, 25, 15, 100, DL_GALAXY, 4, 45, 0,  0, 0, 2, 60,   28, 48, 10}},
    {"Heartbeat",  {30, 30, 25, 0,  6, DT_VELVET,  0, 2,  24, 60, 0, 40,  DL_PETALS,  1, 40, 0,  1, 10, 1, 90,  50, 60, 36}},
    {"Thunder",    {88, 90, 60, 0,  5, DT_STORM,   3, 0,  90, 50, 80, 40, DL_RIDGES,  6, 65, 0,  2, 30, 0, 60,  40, 32, 20}},
    {"Snow Globe", {60, 50, 100, 0, 2, DT_BELL,    2, 2,  50, 10, 30, 100, DL_KALEIDO, 2, 50, 0, 4, 30, 1, 70,  20, 56, 12}},
    {"Desert",     {70, 55, 50, 0,  0, DT_REED,    1, 0,  40, 50, 60, 40, DL_RIDGES,  1, 30, 0,  3, 35, 1, 60,  48, 40, 32}},
    {"Dream",      {40, 65, 70, 0,  4, DT_CHOIR,   2, 1,  80, 40, 20, 80, DL_AUTO,    6, 40, 0,  5, 20, 1, 100, 60, 40, 28}},
    {"Breath",     {30, 20, 20, 0,  3, DT_CHOIR,   0, 0,  60, 45, 0, 40,  DL_RINGS,   0, 24, 0,  0, 0, 1, 80,   92, 36, 64}},
};
static int drn_stays(int i) { return i == DV_LEVEL || i == DV_VIEW || i == DV_AUTO; }
#define DRN_NWAVE 8                              /* rings on their way out */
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
    uint8_t lvl[DRN_N];                          /* how loud it is now, for the picture */
    uint8_t last;                                /* the voice given last: the next one in a full harmony takes over */
    uint8_t nsp, serial;                         /* sparks so far; the harmony's changes (the plant follows) */
    uint8_t kick, fade, look, beat;              /* the picture: a blow, dying away; how far it is lit; the look on */
    uint32_t next, trip, rng, ph, vt;            /* the next thing it does by itself; the next chord; its slow clocks */
    struct { uint32_t t; uint16_t ang; uint8_t m, r; } sp[DRN_NSEEN];   /* (m: its note, until it is heard) */
    struct { uint32_t t; uint8_t k, lobes, on, r; } wv[DRN_NWAVE];
    uint32_t wt, wlast, mat, grow;               /* the rings' clock, the last one's birth; the next note of a phrase (in
                                                  * the audio side's ticks); how overgrown it is, 0 .. 64000 */
    int8_t mot[DRN_MOTIF];                       /* a phrase: its steps through what fits, which of them are long */
    uint8_t mlong, mn, mi, mleft, mnote, hits, ppw;
    int8_t mdir;
    uint16_t act, hot, warm;                     /* how much goes on: what has just happened, 0 .. 1000; with the loudness, soon
                                                  * and slowly followed, 0 .. 65280 */
    uint8_t hue, hue0, ons, seqs;                /* the garden's colours, one on with every chord, and those before */
    uint32_t hat;                                /* .. since when */
    int8_t hx, hy;                               /* where the flower's head is on the plant's canvas */
    uint8_t show, veil, there;                   /* the way in and out: how far the picture has come, the keys have gone; was
                                                  * the DRONE's screen up */
    uint16_t open;                               /* the picture growing over the keys, 0 .. 256 */
    uint8_t live, turns;                         /* AUTO: 1 at work, 2 on the way back; the breaths seen */
    uint8_t mine[DV_N];                          /* .. the player's own knobs, .. */
    int8_t mhand[CFX_H_N];                       /* .. and where ALGORITHM's four were */
    struct { uint32_t t; uint8_t i; int8_t to; } go[DRN_NGO];   /* .. a knob on its way (i 0: none), its next step */
    uint32_t turn;                               /* .. when it picks another sound, look, beat; Sleep: when it is silent */
    uint16_t hush;                               /* .. how much of it Sleep has taken away already, 0 .. 256 */
    uint32_t pads, struck;                       /* the page of drums: up since (0: not); the last stroke seen */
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
/* a blow for the picture: everything jumps, and a ring leaves voice k, outwards until it is off the screen */
static void drn_wave(int k)
{
    int i;
    if (cu.now - dru.wlast < 130u)
        return;
    for (i = 0; i < DRN_NWAVE; i++)
        if (!dru.wv[i].on) {
            dru.wv[i].on = 1;
            dru.wv[i].t = dru.wt;
            dru.wv[i].k = (uint8_t)(k & 3);
            dru.wv[i].lobes = (uint8_t)(3 + dru.serial % 2 * 2 + drn_rand(5));
            dru.wv[i].r = (uint8_t)drn_rand(256);
            dru.wlast = cu.now;
            return;
        }
}
static void drn_kick(int k)
{
    dru.kick = 255;
    drn_wave(k);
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
    const drn_type_t *t = &DRN_TYPE[dru.v[DV_SOUND] % DRN_NTYPE];
    uint32_t w, i;
    if (!dru.morph)
        return;
    for (w = 0; w < 2u; w++) {
        const uint8_t *a = w ? t->bright : t->dark;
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
    drb.q[s].vel = (uint16_t)((uint32_t)drn_loud() * (30u + drn_rand(35)) * dru.v[DV_SPARKS] / 60u);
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
static void drn_lead(int at, int third)
{
    uint32_t sc = drn_scale(), had = 0, set = 1u << at, col = 0;
    int low = drn_lowest(), home, bass, k, x, n = 0, best = 1 << 20, a, b, c;
    int8_t cand[DRN_N - 1][20], num[DRN_N - 1] = {0}, vo[DRN_N - 1] = {0}, pick[DRN_N - 1] = {0};
    int16_t cost[DRN_N - 1][20];
    if (low < 0)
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
    for (k = 0; at && k < DRN_N; k++) {          /* where each voice could go, and what that costs it by itself */
        int now = drn_note(k), from = dru.note[k] - 12;
        if (!dru.note[k] || k == low)
            continue;
        for (x = from > bass + 3 ? from : bass + 3; x <= dru.note[k] + 19 && x < 116 && num[n] < 20; x++) {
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
    for (k = 0; k < DRN_N; k++)
        dru.off[k] = dru.jo[k] = 0;
    dru.at = (uint8_t)at;
    dru.serial++;
    drn_act(140);
    dru.hue0 = dru.hue++;                        /* (the garden's colours go one on, from the ground up) */
    dru.hat = cu.now;
    if (!at)
        return;
    dru.jo[low] = (int8_t)(bass - home);
    for (k = 0; k < n; k++)
        if (num[k])
            dru.jo[vo[k]] = (int8_t)(cand[k][pick[k]] - dru.note[vo[k]]);
}
/* where JOURNEY goes next, in semitones over home: only to roots with their own perfect fifth in the scale, the fourth,
 * the relative third and sixth, the fifth and the flat seventh before the rest; rather a third away from where it is
 * (two notes in common) or a fourth; from the fifth mostly home, and after three chords home in any case */
static int drn_where(void)
{
    static const uint8_t LIKE[12] = {0, 2, 2, 4, 3, 6, 0, 3, 5, 4, 4, 0};
    uint32_t sc = drn_scale(), sum = 0, w[12], r;
    int t;
    if (dru.at && (dru.away >= 3u || drn_rand(100) < (dru.at == 7u ? 65u : dru.away * 25u)))
        return 0;
    for (t = 0; t < 12; t++) {
        int d = (t - dru.at + 12) % 12;
        w[t] = t && t != dru.at && (sc >> t) & (sc >> (t + 7) % 12) & 1u ? LIKE[t] * 2u : 0u;
        if (dru.at && (d == 3 || d == 4 || d == 8 || d == 9))
            w[t] *= 2u;
        else if (dru.at && (d == 5 || d == 7))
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
static void drn_trip(void)                       /* JOURNEY: all of them to another chord */
{
    static const uint8_t SEC[DRN_NJOURNEY] = {0, 24, 12, 6, 0};
    uint32_t j = dru.v[DV_JOURNEY] % DRN_NJOURNEY;
    if (j == DJ_FOLLOW) {                        /* .. to the one the hands play, wherever */
        const cf_chord_out_t *o = &cf_sn.out;
        int low = drn_lowest();
        dru.trip = 0;
        if (o->sounding && !o->single && o->n > 1u && (uint8_t)o->serial != dru.fser && low >= 0) {
            int at = (o->root_pc + 120 - dru.note[low]) % 12;
            dru.fser = (uint8_t)o->serial;
            if (at != dru.at) {
                drn_lead(at, (o->mask >> 4) & 1u ? 4 : (o->mask >> 3) & 1u ? 3 : 0);
                drn_kick(0);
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
        if (dru.trip - cu.now > SEC[j] * 1000u)
            dru.trip = cu.now + SEC[j] * 1000u;
        return;
    }
    if (dru.trip) {
        int to;
        if (dru.v[DV_BEAT] && cu.now - dru.trip < 6000u && drb.pos % (24u * (cs.beats ? cs.beats : 4u)) > 12u)
            return;                              /* (with a BEAT: as the bar begins) */
        to = drn_where();
        dru.away = (uint8_t)(to ? dru.away + 1 : 0);
        if (to != dru.at) {
            drn_lead(to, 0);
            drn_kick(0);
        }
    }
    dru.trip = cu.now + SEC[j] * 1000u;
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
    memset(&drk.last, 0, 4);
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
    memcpy(b, dru.note, DRN_N);
    b[4] = (uint8_t)(dru.oct + 1);
    b[5] = dru.scene;
    b[6] = (uint8_t)(dru.own | dru.v[DV_AUTO] << 1);
    memcpy(b + 7, v + DRN_KIT_KEPT, DV_AUTO - DRN_KIT_KEPT);
    b[14] = 6;                                   /* (since 8.1-custom7 with the breath and AUTO; 5: custom5 and 6) */
    b[15] = drn_check(a, b);
}
static void drn_recall(void)                     /* power-on: as it was left, silent */
{
    const uint8_t *a = drk.a, *b = drk.b;
    int k;
    if (b[15] != drn_check(a, b) || b[4] > 3u || b[5] >= DRN_NSCENE)
        return;
    for (k = 0; k < DV_AUTO; k++)
        dru.v[k] = k < DRN_KIT_KEPT ? a[k] : (k < DV_BREATH && b[14] == 5u) || b[14] == 6u ? b[7 + k - DRN_KIT_KEPT] :
                   DRN_SCENE[b[5]].v[k];
    dru.v[DV_AUTO] = (uint8_t)(b[14] == 6u ? (b[6] >> 1) % DRN_NAUTO : 0);
    for (k = 0; k < DV_N; k++)
        dru.v[k] = dru.v[k] > 100u ? DRN_SCENE[0].v[k] : dru.v[k];
    for (k = 0; k < DRN_N; k++)
        dru.note[k] = b[k] < 90u ? b[k] : 0u;
    dru.oct = (int8_t)(b[4] - 1);
    dru.scene = b[5];
    dru.own = b[6] & 1u;
    dru.used = 1;
}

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
            drn_kick((int)to);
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
            drn_kick((int)i);
            drn_act(75);
            dru.grow += dru.grow + 300u < to ? 300u : 0u;
        }
    if (drb.hits != dru.hits) {
        dru.hits = drb.hits;
        drn_kick(dru.hits);
        drn_act(55);
    }
    if (drn.pamt && dru.on && pp < dru.ppw && cu.now - dru.wlast > 400u)
        drn_wave((int)drn_rand(4));
    dru.ppw = pp;
    if (dru.on && cu.now - dru.wlast > 2600u - (uint32_t)drn_heat() * 7u)   /* (left to itself it sends one out now and then) */
        drn_wave((int)drn_rand(4));
    if (dru.on && brt.turns != dru.turns && dru.v[DV_BREATH] > 10u)   /* (and every breath that goes out takes one along) */
        drn_wave(brt.turns);
    dru.turns = brt.turns;
    dru.wt += dt * (20u + dru.v[DV_SPEED] / 2u);
    dru.grow = dru.grow < to ? (dru.grow + up > to ? to : dru.grow + up) :
               dru.grow > to + down ? dru.grow - down : to;   /* (half a minute or so to grow, ten seconds to go) */
    if (dru.on && !dru.v[DV_WANDER])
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
}
static void drn_auto(void);
static void drn_pads_poll(void);
static void drn_tick(void)                       /* once a frame, on every screen */
{
    static const uint8_t EVEN[DRN_N + 1] = {0, 100, 80, 68, 60};   /* (more notes: each a little softer) */
    static const uint16_t SLOW[DRN_N] = {700, 910, 1130, 1420};
    uint32_t dt = cu.frame_dt > 200u ? 200u : cu.frame_dt;
    int k, n, low, motion, lungs, empty = 255 - brt.lung;
    if (!dru.ready) {
        dru.ready = 1;
        for (k = 0; k < DV_N; k++)
            dru.v[k] = DRN_SCENE[0].v[k];
        dru.v[DV_LEVEL] = 70;
        dru.rng = 2463534242u;
        dru.morph = 1;
        drn_recall();
    }
    if (cu.scr != SCR_DRONE)
        dru.help = 0;
    drn_pads_poll();
    drn_auto();
    drn_keep();
    drn_waves();
    n = drn_count();
    if (!n)
        dru.on = 0;
    low = drn_lowest();
    motion = dru.v[DV_MOTION];
    lungs = dru.v[DV_BREATH];
    if (dru.on)
        drn_trip();
    drb.bpm = (uint16_t)(cs.bpm ? cs.bpm : 120);
    drb.beats = cs.beats;
    drn_beat();
    drb.busy = dru.v[DV_BUSY];
    drb.lvl = (uint16_t)(drn_loud() * 92);
    drb.inc = low >= 0 ? drn_inc(33 + (drn_note(low) + 120 - 33) % 12) : 0u;   /* (the drum on the bass's note) */
    drb.beat = (uint8_t)(dru.on ? dru.v[DV_BEAT] % (DRB_NKIT + 1) : 0);
    drn_alive(dt);
    drn_ways(dt);
    dru.ph += dt * (20u + (uint32_t)motion);
    dru.vt += dt * (4u + dru.v[DV_SPEED] / 2u + (dru.v[DV_SPEED] > 60u ? dru.v[DV_SPEED] - 60u : 0u)) * (170u + (uint32_t)drn_heat()) / 256u;
    dru.kick = (uint8_t)(dru.kick > dt / 3u + 1u ? dru.kick - (dt / 3u + 1u) : 0u);
    for (k = 0; k < DRN_N; k++) {
        int a = fl_fsin((int32_t)((dru.ph / SLOW[k] + (uint32_t)k * 256u) & 1023u));
        int b = fl_fsin((int32_t)((dru.ph / SLOW[3 - k] * 3u / 2u + (uint32_t)k * 170u) & 1023u));
        int deep = motion / 2, amp = 100 - deep / 2 + ((a * deep / 2) >> 14);
        int live = dru.on && dru.note[k], vol = drn_loud();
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
    drn.sub = dru.on ? drn_loud() * dru.v[DV_SUB] * 9 / 10 : 0;
    drn.wind = dru.on ? drn_loud() * dru.v[DV_WIND] * (70 + (fl_fsin((int32_t)(dru.ph / 1900u & 1023u)) >> 9)) / 100 : 0;
    /* BREATH, on all of it; and AIR, the breath itself: in through a narrow mouth, higher and higher, out through an
     * open one, falling (the bands' places: 4.67 a Hz) */
    drx.less = empty * lungs * 240 / 100;
    drx.air = dru.on ? drn_loud() * dru.v[DV_AIR] * brt.flow / 210 : 0;
    drx.af[0] = brt.out ? 4200 - brt.at * 8 : 3300 + brt.at * 7;
    drx.af[1] = brt.out ? 8900 - brt.at * 15 : 9300 + brt.at * 18;
    if (dru.on && dru.v[DV_WANDER] && (int32_t)(dru.next - cu.now) > (int32_t)((24000u - dru.v[DV_WANDER] * 210u) * 14u / 10u))
        dru.next = cu.now + 1000u;               /* (WANDER went up, by hand, a scene or the dice: not the old wait) */
    if (!dru.on || (int32_t)(cu.now - dru.next) < 0)
        return;
    if (!dru.v[DV_WANDER]) {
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
    dru.next = cu.now + (dru.v[DV_WANDER] > 50 && !drn_rand(3) ? 220u :   /* (now and then two or three in a row) */
                         (24000u - dru.v[DV_WANDER] * 210u) * (60u + drn_rand(80)) / 100u);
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
    drn_kick(0);
}
static void drn_key(int key)                     /* a key: its note joins, or leaves */
{
    int m = DRN_LOW + key, k, at = -1, low;
    dru.serial++;
    drn_kick(key);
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
    b[14] = 6;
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
    case DV_BEAT: *name = DRN_BEAT[v % (DRB_NKIT + 1)]; return DRB_NKIT + 1;
    case DV_MELODY: *name = DRN_MELODY[v % DRN_NMELODY]; return DRN_NMELODY;
    case DV_PULSE: *name = DRN_PULSE[v % DRN_NPULSE]; return DRN_NPULSE;
    case DV_LOOK: *name = DRN_LOOK[v % DRN_NLOOK]; return DRN_NLOOK;
    case DV_COLOR: *name = DRN_COLOR[v % DRN_NCOLOR]; return DRN_NCOLOR;
    case DV_VIEW: *name = v ? "Keys" : "Full"; return 2;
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
    case DV_BEAT: return drn_rand(5) < 3u ? 0 : 1 + (int)drn_rand(DRB_NKIT);   /* (mostly without) */
    case DV_LOOK: return (dru.v[i] + 1 + (int)drn_rand(DL_AUTO - 1u)) % DL_AUTO;
    case DV_WIND:
    case DV_AIR: return drn_rand(2) ? (int)drn_rand(70) : 0;
    case DV_BUSY: return (int)drn_rand(50);
    default: return n ? (int)drn_rand((uint32_t)n) : 20 + (int)drn_rand(76);
    }
}
/* ---- AUTO turns the knobs by itself, all but LEVEL and VIEW, and ALGORITHM's four with them, a few at a time and slowly:
 * from where the player has them to somewhere near and on (Calm), further off and to other sounds, looks and beats
 * (Free), or anywhere, soon (Wild). The player's own are kept (dru.mine), what is turned by hand with them, and then it
 * keeps its hands off for a while. When it is switched off, or the drone stops, all of it glides back.
 * Sleep is for falling asleep to: a knob at a time slower, darker and calmer, the breath deep, then softer and softer, and
 * after twenty minutes silent and off. The night (cf_night.c) comes over it meanwhile */
static void drn_by_hand(int i)                   /* a knob the player has turned; -1: a whole scene; -2 - h: ALGORITHM's h */
{
    int k;
    if (dru.live && i >= 0)
        dru.mine[i] = dru.v[i];
    else if (dru.live && i == -1)
        memcpy(dru.mine, dru.v, DV_N);
    else if (dru.live)
        dru.mhand[-2 - i] = cfx_amt[-2 - i];
    for (k = 0; k < DRN_NGO; k++) {
        dru.go[k].i = 0;
        dru.go[k].t = cu.now + 5000u + (uint32_t)k * 1700u;
    }
}
static int drn_home(void)                        /* a step of the way back; 0: there */
{
    int i, left = 0;
    const char *s;
    for (i = 0; i < DV_AUTO; i++) {
        int d = dru.mine[i] - dru.v[i];
        if (!d)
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
static void drn_auto(void)
{
    static const uint8_t SLIDE[] = {DV_TONE, DV_MOTION, DV_WANDER, DV_WIDE, DV_SUB, DV_WIND, DV_SPARKS, DV_SPEED, DV_BUSY,
                                    DV_GARDEN, DV_BREATH, DV_PACE, DV_AIR};
    static const uint8_t PICK[] = {DV_COLOR, DV_MELODY, DV_LOOK, DV_SOUND, DV_JOURNEY, DV_PULSE, DV_BEAT, DV_CHORD};
    static const struct { uint16_t rest, turn; uint8_t far, hand, step, picks; } A[DRN_NAUTO] = {
        {0, 0, 0, 0, 0, 0}, {5000, 45000, 22, 4, 240, 3}, {2500, 24000, 45, 7, 130, 7}, {700, 10000, 100, 11, 45, 8},
        {0, 0, 0, 0, 0, 0}};
    static const uint8_t DREAM[sizeof SLIDE] = {14, 30, 0, 60, 40, 12, 0, 10, 0, 80, 85, 24, 30};   /* where Sleep leads */
    const uint32_t a = dru.on ? dru.v[DV_AUTO] % DRN_NAUTO : 0u;
    int k, j;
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
        dru.turn = cu.now + (a == DA_SLEEP ? DRN_SLEEP_MS : A[a].turn / 2u);
        for (k = 0; k < DRN_NGO; k++) {
            dru.go[k].i = 0;
            dru.go[k].t = cu.now + (uint32_t)k * 900u;
        }
    }
    dru.hush = 0;
    if (a == DA_SLEEP) {
        uint32_t left = drn_awake();
        dru.hush = (uint16_t)(left < DRN_HUSH_MS ? 256u - left / (DRN_HUSH_MS / 256u + 1u) : 0u);
        if ((int32_t)(cu.now - dru.go[0].t) >= 0) {   /* (a step every eight seconds: eleven minutes for the longest way) */
            dru.go[0].t = cu.now + 8000u;
            for (k = 0; k < (int)sizeof SLIDE; k++)
                dru.v[SLIDE[k]] = (uint8_t)(dru.v[SLIDE[k]] + (dru.v[SLIDE[k]] < DREAM[k]) - (dru.v[SLIDE[k]] > DREAM[k]));
            for (k = 0; k < CFX_H_N; k++)
                cfx_amt[k] = (int8_t)(cfx_amt[k] - (cfx_amt[k] > 0) + (cfx_amt[k] < 0));
            if (left < DRN_HUSH_MS) {
                drn_set(DV_BEAT, 0);
                drn_set(DV_PULSE, 0);
                drn_set(DV_JOURNEY, DJ_STAY);
            }
        }
        if (!left)                               /* (good night: off, and the knobs the player's again) */
            dru.on = dru.v[DV_AUTO] = DA_OFF;
        return;
    }
    for (k = 0; k < DRN_NGO; k++) {
        int i = dru.go[k].i - 1, h = i - (int)sizeof SLIDE, at;
        if ((int32_t)(cu.now - dru.go[k].t) < 0)
            continue;
        if (i < 0) {                             /* (another one, not one that is on its way already) */
            i = (int)drn_rand(sizeof SLIDE + CFX_H_N);
            h = i - (int)sizeof SLIDE;
            for (j = 0; j < DRN_NGO; j++)
                if (dru.go[j].i == i + 1)
                    return;
            dru.go[k].i = (uint8_t)(i + 1);
            dru.go[k].to = (int8_t)(h < 0 ? clampi(dru.mine[SLIDE[i]] - A[a].far + (int)drn_rand(2u * A[a].far + 1u), 0, 100) :
                                    clampi(dru.mhand[h] - A[a].hand + (int)drn_rand(2u * A[a].hand + 1u), -CFX_BLOOM_MAX, CFX_BLOOM_MAX));
        }
        at = h < 0 ? dru.v[SLIDE[i]] : cfx_amt[h];
        at += (dru.go[k].to > at) - (dru.go[k].to < at);
        if (h < 0)
            dru.v[SLIDE[i]] = (uint8_t)at;
        else
            cfx_amt[h] = (int8_t)at;
        dru.go[k].t = cu.now + (uint32_t)A[a].step * (h < 0 ? 1u : 10u);
        if (at == dru.go[k].to) {
            dru.go[k].i = 0;
            dru.go[k].t = cu.now + A[a].rest + drn_rand(A[a].rest);
        }
    }
    if ((int32_t)(cu.now - dru.turn) >= 0) {     /* (one of the named, now and then the player's own again) */
        k = PICK[drn_rand(A[a].picks)];
        if (k != DV_CHORD || !dru.own)
            drn_set(k, drn_rand(3) ? drn_any(k) : dru.mine[k]);
        dru.turn = cu.now + A[a].turn / 2u + drn_rand(A[a].turn);
    }
}
static void drn_scened(void)                     /* a new scene: its chord, unless the player has built one */
{
    drn_by_hand(-1);
    dru.morph = 20;
    dru.fade = 0;
    dru.help = 0;
    dru.used = 1;
    if (!dru.own || drn_count() < 2)
        drn_harmony();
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
    ui_say("Scene: ", DRN_SCENE[dru.scene].name);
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
/* the page of drums. The kit and the rhythm are a loop's (LOOP's own: cf_loopui.c), the one that plays or did last; its
 * LOOP turns to any of them, to go round under the drone */
static int drn_pads(void) { return cu.scr == SCR_DRONE && dru.page == DRN_PADS; }
static void drn_pads_poll(void)                  /* every frame */
{
    if (!drn_pads())
        dru.pads = 0;
    if (!drn_pads() || dru.pads)
        return;
    dru.pads = cu.now | 1u;
    squ.pat = (uint8_t)(cf_sn.sq_on ? cf_sn.sq_pat % SQ_NPAT : sqk.last < SQ_NPAT ? sqk.last : 0u);
    squ.trk = SQ_DRUMS;
    lpu.click = 0;
}
static void drn_pads_turn(int k, int d)
{
    uint32_t i, n = 0;
    int at = 0;
    uint8_t l[SQ_NPAT];
    if (k == 0) {
        sq_level_set(SQ_DRUMS, (int)sq_level(SQ_DRUMS) + d * 2);
    } else if (k == 1) {
        if (sq_empty(sq_cur()))
            sq_fresh_kept(sq_cur());
        sq_kit_turn(sq_cur(), d);
    } else if (k == 2) {
        lp_beat_turn(d);
    } else {
        for (i = 0; i < SQ_NPAT; i++)
            if (sq_has(i)) {
                l[n++] = (uint8_t)i;
                at = cf_sn.sq_on && squ.pat == i ? (int)n : at;
            }
        if (!n) {
            cf_message("No loop yet:\n[REC] records one");
            return;
        }
        at = wrapi(at + d, (int)n + 1);
        if (at) {
            squ.pat = sqk.last = l[at - 1];
            sqk.song = 0;
        }
        cf_post(CFE_SEQ, !at ? 0 : cf_sn.sq_on ? 3 : 1, squ.pat, 0);
    }
}
static void drn_pads_info(int k, cf_knob_t *o)
{
    if (k == 0) {
        kfmt(o->name, 12, "VOLUME");
        kint(o->val, (int)(sq_level(SQ_DRUMS) * 100u / 127u), "%");
        o->bar = (int16_t)(sq_level(SQ_DRUMS) * 255u / 127u);
    } else if (k == 1) {
        kfmt(o->name, 12, "KIT");
        kfmt(o->val, 14, sq_kit_name(sq_cur()));
    } else if (k == 2) {
        lp_beat_info(o);
    } else {
        kfmt(o->name, 12, "LOOP");
        kfmt(o->val, 14, cf_sn.sq_on ? "A" : "Off");
        if (cf_sn.sq_on)
            o->val[0] = (char)('A' + squ.pat % SQ_NPAT);
        if (cf_sn.sq_on && cf_sn.sq_pat != squ.pat)
            str_cpy(o->val + 1, " next", 8);
    }
}
static void drn_knob_turn(int k, int d)
{
    int i, n, was, s = d > 0 ? 1 : -1;
    const char *name;
    dru.help = 0;
    if (dru.page == DRN_PADS) {
        drn_pads_turn(k, d);
        return;
    }
    i = DRN_AT[dru.page * 4 + k];
    was = dru.v[i];
    dru.used = 1;
    n = drn_named(i, &name);
    if (!n)
        dru.v[i] = (uint8_t)clampi(was + d * 4, 0, 100);
    else                                         /* (what goes up and down has its ends, the rest goes round) */
        drn_set(i, i == DV_JOURNEY || i == DV_PULSE || i == DV_BEAT || i == DV_AUTO || i == DV_VIEW ? clampi(was + s, 0, n - 1) :
                wrapi(was + s, n));
    if (i != DV_AUTO)
        drn_by_hand(i);
    else if (dru.v[i] != was)
        dru.turn = cu.now + (dru.v[i] == DA_SLEEP ? DRN_SLEEP_MS : 5000u);
    if (i == DV_CHORD)
        drn_start();
    else if (i == DV_MELODY)                     /* (heard at once) */
        dru.next = cu.now + 400u;
    else if ((i == DV_WANDER || i == DV_SPARKS) && dru.next - cu.now > 4000u)   /* (.. soon) */
        dru.next = cu.now + 1500u;
    else if (i == DV_AUTO && dru.v[i] == DA_SLEEP)
        cf_message("Sleep: softer and slower,\nsilent in 20 minutes");
    else if (i == DV_AUTO && !was != !dru.v[i])
        cf_message(was ? "Auto off: all of it\nback to your own" : "Auto: it turns the\nknobs by itself");
}
static void drn_knob_info(int k, cf_knob_t *o)
{
    int i, v;
    const char *s = 0;
    if (dru.page == DRN_PADS) {
        drn_pads_info(k, o);
        return;
    }
    i = DRN_AT[dru.page * 4 + k];
    v = dru.v[i];
    kfmt(o->name, 12, DRN_KNOB[i]);
    if (drn_named(i, &s)) {
        kfmt(o->val, 14, s);
        return;
    }
    o->bar = (int16_t)(v * 255 / 100);
    if (i == DV_PACE) {                          /* (a breath's length: "9.0 s") */
        uint32_t ms = drn_pace() + 50u;
        kint(o->val, (int)(ms / 1000u), ".");
        kint(o->val + str_len(o->val), (int)(ms / 100u % 10u), " s");
    } else if (v || i == DV_TONE || i == DV_SPEED)
        kint(o->val, v, 0);
    else
        kfmt(o->val, 14, "Off");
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

/* ---------------------------------------------------------- the picture --- */
/* Every look but Rings is a field of the canvas's 2 x 2 pixels, 120 wide and H high from the line y0, in bands of
 * colour: most of it stands still between two frames, only the bands' edges move, which the panel's slow link likes
 * (cf_fb.c). The plant grows in front of it with a dark rim. */
static const uint8_t DRN_DITHER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static struct { int y0, h, lit, cx, cy, side; const uint8_t *band; } drf;   /* cx, cy: the flower's head, what all goes round;
                                                  * side: drn_round */
static inline void drf_put(int x, int y, uint8_t c)
{
    uint8_t *p = fb + (drf.y0 + 2 * y) * FB_W + 2 * x;
    if (drf.lit < 16 && DRN_DITHER[(y & 3) * 4 + (x & 3)] >= drf.lit)
        return;                                  /* (what is behind it shows) */
    p[0] = p[1] = p[FB_W] = p[FB_W + 1] = c;
}
static inline void drf_dot(int x, int y, uint8_t c)
{
    if (x >= 0 && x < FLW && y >= 0 && y < drf.h)
        drf_put(x, y, c);
}
static void drf_orb(int x, int y, uint8_t c)     /* of what goes round the flower: only the half that is drawn now */
{
    if ((y >= drf.cy) == drf.side)
        drf_dot(x, y, c);
}
static void drn_field(int look, int t, int kick)
{
    const uint8_t *band = drf.band;
    int H = drf.h, cx = FLW / 2, cy = drf.cy, x, y, k, f[DRN_N];
    for (k = 0; k < DRN_N; k++)                  /* the notes give the figures their numbers */
        f[k] = dru.note[k] ? drn_note(k) % 5 : k;
    switch (look) {
    case DL_TUNNEL: {
        int ox = (fl_fsin(t >> 1 & 1023) * 5) >> 14, oy = (fl_fcos((t * 3 >> 3) & 1023) * 4) >> 14;
        int tw = fl_fsin(t >> 2 & 1023) >> 6, arms = f[1] & 1 ? 8 : 4;
        for (y = 0; y < H; y++)
            for (x = 0; x < FLW; x++) {
                int ax = x - cx - ox, ay = y - cy - oy, hi, lo, r, a, d, v;
                ax = ax < 0 ? -ax : ax;
                ay = ay < 0 ? -ay : ay;
                hi = ax > ay ? ax : ay;
                lo = ax > ay ? ay : ax;
                r = hi + (lo * 3 >> 3) + 1;
                a = (lo << 7) / (hi + 1);
                d = (2600 + kick * 4) / r;
                v = d * 3 + (t >> 1) + (fl_fsin((a * arms + (d * tw >> 5) + t) & 1023) >> 10);
                drf_put(x, y, r < 5 ? FL_BG : band[(v >> 4) & 7]);
            }
        break;
    }
    case DL_KALEIDO: {                           /* (a quarter, four times) */
        int z = 11 + ((fl_fsin(t >> 2 & 1023) * 3) >> 14), f0 = (3 + (f[0] & 3)) * z, f1 = (3 + f[1]) * z, f2 = (2 + (f[2] & 3)) * z;
        for (y = 0; y <= (cy > H - cy ? cy : H - cy); y++)
            for (x = 0; x <= cx; x++) {
                int a = x > y ? x : y, b = x > y ? y : x, v;
                uint8_t c;
                v = fl_fsin((a * f0 / 4 + t) & 1023) + fl_fsin((b * f1 / 3 - 2 * t) & 1023) +
                    fl_fsin(((a + b) * f2 / 4 + (t >> 1)) & 1023) + fl_fsin((((a * a + b * b) >> 3) * 2 - t) & 1023);
                c = band[((v >> 12) + (t >> 5) + 16 + (kick >> 6)) & 7];
                drf_dot(cx + x, cy + y, c);
                drf_dot(cx - x, cy + y, c);
                drf_dot(cx + x, cy - y, c);
                drf_dot(cx - x, cy - y, c);
            }
        break;
    }
    case DL_LAVA:
        for (y = 0; y < H; y++) {
            int sy = fl_fsin((y * (f[1] + 5) + t) & 1023) >> 7;
            for (x = 0; x < FLW; x++) {
                int v = fl_fsin((x * ((f[0] & 3) + 6) + t + sy) & 1023) +
                        fl_fsin((y * ((f[2] & 3) + 7) - (t >> 1) + (fl_fsin((x * 6 + t) & 1023) >> 7)) & 1023) +
                        fl_fsin(((x + y) * (4 + f[3]) + (t >> 1)) & 1023);
                int q = (v >> 9) + 104 + (kick >> 3);
                q = (q + DRN_DITHER[(y & 3) * 4 + (x & 3)] * 2) >> 5;
                drf_put(x, y, band[q < 0 ? 0 : q > 7 ? 7 : q]);
            }
        }
        break;
    case DL_RIDGES: {                            /* a range of hills, each hiding what is behind it */
        int n = H > 80 ? 17 : 12, j;
        for (y = 0; y < H; y++)
            for (x = 0; x < FLW; x++)
                drf_put(x, y, FL_BG);
        for (j = 0; j < n; j++) {
            int base = H * (j + 3) / (n + 2), was = -1, loud = dru.lvl[j & 3] + kick;
            loud = loud < 60 ? 60 : loud;
            for (x = 0; x < FLW; x++) {
                int e = fl_fcos(((x - cx) * 400 / FLW) & 1023), s, h, top, a, b;
                e = e < 0 ? 0 : ((e >> 7) * (e >> 7)) >> 7;
                s = fl_fsin((x * ((f[0] & 3) + 3 + j % 3) * 3 + t + j * 97) & 1023) +
                    fl_fsin((x * (f[1] + 3 + (j & 1)) * 5 - 2 * t + j * 211) & 1023) +
                    fl_fsin((x * (f[3] + 4) * 8 + 3 * t + j * 331) & 1023) + 20000;
                h = s > 0 ? ((s >> 7) * e * loud) >> 20 : 0;
                top = base - h;
                for (y = top + 1; y <= base + 1; y++)
                    drf_dot(x, y, FL_BG);
                a = was < 0 || was > top ? top : was;
                b = was > top ? was : top;
                for (y = a; y <= b; y++)
                    drf_dot(x, y, band[1 + ((h >> 2) + (j >> 2)) % 7]);
                was = top;
            }
        }
        break;
    }
    case DL_GALAXY: {
        int i, wide = H > 80 ? 70 : 48, r0 = 5 + (kick >> 5);
        for (y = 0; y < H; y++)
            for (x = 0; x < FLW; x++)
                drf_put(x, y, FL_BG);
        for (k = 0; k < 3; k++)
            for (i = 0; i < 150; i++) {
                int m = (i * i * 7 + k * 31) % 23, n = (i * 13 + k * 7) % 17, r = 3 + i * wide / 150 + (n >> 2);
                int th = k * 341 + r * (H > 80 ? 9 : 12) - (t >> 2) + (m - 11) * (3 + 40 / (r >> 2 | 1));
                uint8_t c = band[1 + ((r >> 3) + (kick >> 6)) % 7];
                x = cx + ((fl_fcos(th & 1023) * (r * 5 / 4)) >> 14);
                y = cy + ((fl_fsin(th & 1023) * (r * 3 / 4)) >> 14);
                drf_dot(x, y, i % 11 ? c : FL_INK);
                if (n < 9 || i % 11 == 0) {
                    drf_dot(x + 1, y, c);
                    drf_dot(x, y + 1, c);
                    drf_dot(i % 11 ? x + 1 : x - 1, i % 11 ? y + 1 : y, c);
                }
                if (i % 11 == 0)
                    drf_dot(x, y - 1, c);
            }
        for (y = -r0; y <= r0; y++)
            for (x = -r0 - 2; x <= r0 + 2; x++) {
                int d = x * x * 3 / 4 + y * y;
                if (d < r0 * r0)
                    drf_dot(cx + x, cy + y, d < r0 * r0 / 3 ? FL_INK : band[4]);
            }
        break;
    }
    default:                                     /* Petals: a flower a note, one in the other, and the rings they send out */
        for (y = 0; y < H; y++)
            for (x = 0; x < FLW; x++) {
                int dx = x - cx, dy = y - cy, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
                int hi = ax > ay ? ax : ay, lo = ax > ay ? ay : ax, r = hi + (lo * 3 >> 3), a, big = H > 80 ? 13 : 8;
                uint8_t c = ((r - (t >> 3)) & 15) < 2 ? band[7] : FL_BG;
                if (r < 4 * big + 24) {
                    a = (lo << 7) / (hi + 1);
                    a = ay > ax ? 256 - a : a;
                    a = dx < 0 ? 512 - a : a;
                    a = dy < 0 ? 1024 - a : a;
                    for (k = 0; k < DRN_N; k++) {
                        int R = 9 + k * big + (kick >> 5) + dru.lvl[k] / 50 +
                                ((fl_fsin((a * (3 + (f[k] & 3)) + (k & 1 ? t : -t) + k * 200) & 1023) * (5 + k * 2)) >> 14);
                        if (dru.lvl[k] > 8 && r < R) {
                            c = band[(1 + k * 2 + (R - r < 3 ? 0 : 1)) & 7];
                            break;
                        }
                    }
                }
                drf_put(x, y, c);
            }
        break;
    }
}
static void drn_front(int up)                    /* the plant before it all, with a dark rim, its canvas from line up on */
{
    int x, y, pass, foot = up < drf.h - FLH ? FLH - 2 : FLH - 1;   /* (raised, its stem goes on to the ground) */
    for (pass = 0; pass < 2; pass++)
        for (y = 1; y < foot; y++) {
            const uint8_t *p = fl_px + y * FLW;
            for (x = 1; x < FLW - 1; x++) {
                if (p[x] == FL_BG ? pass || (p[x - 1] == FL_BG && p[x + 1] == FL_BG && p[x - FLW] == FL_BG && p[x + FLW] == FL_BG) : !pass)
                    continue;
                drf_dot(x, y + up, p[x]);
            }
        }
    for (y = foot + up; y < drf.h; y++)
        for (x = -3; x <= 2; x++)
            drf_dot(flo.cx + x, y, x < -2 || x > 1 ? FL_BG : FL_C(FL_R_JADE, x == -1 ? 1 : x > 0 ? 3 : 2));
}
/* where the flower sits: the crown's tip as flora.c places it. Followed a pixel a frame and only when it is more than two
 * off, so what is drawn round it stands still while the plant sways */
static void drn_head(void)
{
    cam_t k;
    int i, x, y, at = -1;
    int32_t sx, sy;
    for (i = 0; i < flo.nseg; i++) {
        const fl_seg_t *s = &flo.seg[i];
        if (s->slot == FL_SLOT_CROWN && s->kind != FL_K_PETAL && s->alive && s->grow > 60 && (at < 0 || s->p1[1] > flo.seg[at].p1[1]))
            at = i;
    }
    if (!dru.hy)
        dru.hx = FLW / 2, dru.hy = 26;
    if (at < 0)
        return;
    k.cy = fl_fcos(flo.yaw >> 8);
    k.sy = fl_fsin(flo.yaw >> 8);
    k.cp = fl_fcos(PITCH);
    k.sp = fl_fsin(PITCH);
    k.ox = (int32_t)flo.cx << 8;
    k.oy = (int32_t)flo.cy << 8;
    fl_proj(&k, flo.seg[at].p1, &sx, &sy, 0);
    x = clampi((int)(sx >> 8), 30, FLW - 30);
    y = clampi((int)(sy >> 8), 12, FLH - 12);
    dru.hx = (int8_t)(dru.hx + (x > dru.hx + 2) - (x < dru.hx - 2));
    dru.hy = (int8_t)(dru.hy + (y > dru.hy + 2) - (y < dru.hy - 2));
}
/* Rings: the plant in its own scene, and every note a flower drawn in light round its head: it turns, breathes with its
 * note's loudness and with BREATH, has as many petals as its pitch gives it, deeper with TONE and MOTION, two paler ones
 * trailing it and a bead running on each petal. The further half of each is behind the flower, the nearer one before it,
 * and so are the lights that run on them and the rings that blows throw off, which grow until they are off the screen,
 * darker and thinner the further out. Every chord hands the colours one on */
static const uint8_t *drn_band(void)             /* COLOR's bands; Mood: cool, candy, embers, one band after the other */
{
    static uint8_t mix[8];
    int col = dru.v[DV_COLOR] % DRN_NCOLOR, i;
    if (col != DRN_MOODY)
        return DRN_BAND[col];
    for (i = 0; i < 8; i++) {
        int w = (dru.warm >> 8) + (i * 29 & 63) - 32;
        mix[i] = DRN_BAND[w < 85 ? 2 : w < 135 ? 4 : 1][i];
    }
    return mix;
}
static uint8_t drn_hue(int k, int shade)         /* voice k's colour, 0 light .. 3 dark */
{
    static const uint8_t RAMP[DRN_N] = {FL_R_ROSE, FL_R_SEA, FL_R_ORCHID, FL_R_FIRE};
    int col = dru.v[DV_COLOR] % DRN_NCOLOR;
    shade = clampi(shade, 0, 3);
    return !col ? (uint8_t)FL_C(RAMP[(k + dru.hue) & 3], shade) :
           drf.band[col == DRN_RAINBOW ? (k * 2 + shade + dru.hue) & 7 : k & 1 ? 4 + shade : 4 - shade];
}
typedef struct { int r, deep, lobes, rot, ph, sq, pc, ps, part; } drn_ring_t;   /* sq: how far it leans, 256 not; pc, ps: which
                                                  * way; part of 256 drawn */
static void drn_plane(drn_ring_t *g, int sq, int a)
{
    g->sq = sq;
    g->pc = fl_fcos(a);
    g->ps = fl_fsin(a);
    g->part = 256;
}
static void drn_ring_at(const drn_ring_t *g, int a, int *x, int *y)
{
    int r = g->r + ((fl_fsin(a * g->lobes + g->ph) * g->deep) >> 14) + ((fl_fsin(a * g->lobes * 2 - g->ph) * g->deep) >> 16);
    int u = (fl_fcos(a + g->rot) * r) >> 10, v = (((fl_fsin(a + g->rot) * r) >> 10) * g->sq) >> 8;
    *x = drf.cx + ((((u * g->pc - v * g->ps) >> 14) * 5) >> 6);
    *y = drf.cy + ((u * g->ps + v * g->pc) >> 18);
}
static void drn_ring(const drn_ring_t *g, uint8_t c, int keep)   /* keep of its 16 parts drawn */
{
    int n = clampi(g->lobes * 12, 48, 96), i, j, x0, y0, x1, y1;
    keep = keep * (dru.show + 1) >> 8;           /* (coming, or going) */
    if (keep < 1)
        return;
    drn_ring_at(g, 0, &x0, &y0);
    for (i = 1; i <= n * g->part / 256; i++, x0 = x1, y0 = y1) {
        int dx, dy, m;
        drn_ring_at(g, i * 1024 / n, &x1, &y1);
        dx = x1 - x0;
        dy = y1 - y0;
        m = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
        m = m ? m : 1;
        for (j = 0; j < m; j++) {
            int x = x0 + dx * j / m, y = y0 + dy * j / m;
            if (keep > 15 || DRN_DITHER[(y & 3) * 4 + (x & 3)] < keep)
                drf_orb(x, y, c);
        }
    }
}
static void drn_waves_out(void)                  /* the rings on their way */
{
    int i, end = 84 + (drf.h - FLH) * 28 / 50, heat = drn_heat();
    for (i = 0; i < DRN_NWAVE; i++) {
        uint32_t age = (dru.wt - dru.wv[i].t) / 1250u;
        int f, keep, k = dru.wv[i].k, r = age > 200u ? 200 : 4 + (int)age;
        drn_ring_t g = {r, 1 + r * (24 + heat / 8) / 256, dru.wv[i].lobes, dru.wv[i].r * 4 + (k & 1 ? -(int)age : (int)age) * 2,
                        (int)age * 12, 0, 0, 0, 0};
        if (!dru.wv[i].on)
            continue;
        if (r > end) {                           /* (gone out of the picture, not out of sight) */
            dru.wv[i].on = 0;
            continue;
        }
        drn_plane(&g, 256 - heat / 4, dru.wv[i].r * 4);
        f = r * 256 / end;
        keep = (f < 140 ? 16 : 16 - (f - 140) * 15 / 116) * (4 - drf.side) / 4;   /* (before the flower: thinner) */
        if (f < 220) {
            g.r = r - 2;
            drn_ring(&g, drn_hue(k, 2 + f / 128), keep - 4);
            g.r = r;
        }
        drn_ring(&g, drn_hue(k, f * 3 / 256), keep);
    }
}
static void drn_orbit(int k, int t, drn_ring_t *g)   /* voice k's: further out than the flower is wide */
{
    int s = 32 + (drf.h - FLH) * 9 / 50, way = k & 1 ? -1 : 1, heat = drn_heat();   /* (1/32 pixels) */
    g->r = ((11 + 8 * k + dru.lvl[k] / 50 + heat / 64) * s / 32 + dru.kick / 50) * (128 + dru.show / 2) / 256;
    g->r = g->r * (256 + (brt.lung - 110) * dru.v[DV_BREATH] / 280) / 256;
    g->deep = (2 + dru.v[DV_TONE] / 28 + dru.v[DV_MOTION] / 40 + k + heat / 90 + dru.kick / 100) * s / 32;
    g->lobes = 3 + (drn_note(k) + 120) % 5;
    g->rot = way * (t / (4 + k));
    g->ph = t * 2;
    drn_plane(g, 256 - (((30 + heat * 3 / 8) * (16384 + fl_fsin(t / 5 + k * 300))) >> 15), k * 256 + 128 + way * (t / (9 + k)));
}
static void drn_rings(int t)
{
    int k, i, j;
    for (k = DRN_N - 1; k >= 0; k--) {
        int lv = dru.lvl[k], way = k & 1 ? -1 : 1;
        drn_ring_t g;
        if (lv < 8)
            continue;
        drn_orbit(k, t, &g);
        for (i = drn_heat() > 110 ? 1 : 2; i >= 0; i--) {   /* (the trail first; shorter when much goes on) */
            drn_ring_t b = g;
            b.r -= i ? i * 2 - 1 : 0;
            b.rot -= way * i * 20;
            b.ph -= i * 50;
            drn_ring(&b, drn_hue(k, i ? i + 1 : lv > 150 ? 0 : 1), 16);
        }
        for (i = 0; i < g.lobes && dru.show > 200; i++) {
            int x, y;
            drn_ring_at(&g, i * 1024 / g.lobes + (g.ph >> 1), &x, &y);
            for (j = -1; j < 2; j++) {
                drf_orb(x + j, y, drn_hue(k, 0));
                drf_orb(x, y + j, drn_hue(k, 0));
            }
            drf_orb(x, y, FL_INK);
        }
    }
}
static void drn_moons(int t)                     /* the lights on the orbits */
{
    int k, i, j, n = 1 + drn_heat() / 90;
    for (k = 0; k < DRN_N; k++) {
        int way = k & 1 ? -1 : 1;
        drn_ring_t g;
        if (dru.lvl[k] < 8 || dru.show < 160)
            continue;
        drn_orbit(k, t, &g);
        g.deep /= 2;
        for (i = 0; i < n; i++) {
            int a = way * (t * 3 / (2 + k)) + i * 1024 / n + k * 170, x, y, big;
            for (j = 5; j > 0; j--) {            /* (what it leaves behind) */
                drn_ring_at(&g, a - way * j * 13, &x, &y);
                drf_orb(x, y, drn_hue(k, j / 2));
                if (j < 3)
                    drf_orb(x + 1, y, drn_hue(k, 1));
            }
            drn_ring_at(&g, a, &x, &y);
            big = y >= drf.cy ? 2 : 1;           /* (nearer: bigger) */
            for (j = -big; j <= big; j++) {
                drf_orb(x + j, y, drn_hue(k, j * j > 1));
                drf_orb(x, y + j, drn_hue(k, j * j > 1));
            }
            drf_orb(x, y, FL_INK);
        }
    }
}
/* ---- GARDEN: what grows over the drone's picture while it rings, in the plant's own colours: blades and small flowers
 * on the ground, vines up both sides, along the ground and hanging in from the top, leaves on them and flowers opening
 * one after the other, breathing with the notes; petals drift down, and when it is all there, butterflies. It lives on
 * the music: more of it, bigger, more wind and warmer colours the more goes on; every blow sends a light up the vines,
 * every chord new colours after it. Nothing of it is kept: every part's place comes out of its number, how far it has
 * come out of dru.grow */
static int gdn_ramp(uint32_t q, int s)           /* the flower of that number, so far from the ground: its colour */
{
    static const uint8_t RAMP[3][6] = {
        {FL_R_SEA, FL_R_ORCHID, FL_R_SEA, FL_R_ROSE, FL_R_ORCHID, FL_R_PEACH},
        {FL_R_FIRE, FL_R_PEACH, FL_R_ROSE, FL_R_ORCHID, FL_R_SEA, FL_R_PEACH},
        {FL_R_FIRE, FL_R_ROSE, FL_R_PEACH, FL_R_FIRE, FL_R_COPPER, FL_R_ROSE}};
    int w = (dru.warm >> 8) + (int)(q >> 9 & 63u) - 32;
    uint32_t hue = cu.now - dru.hat > (uint32_t)s * 5u ? dru.hue : dru.hue0;
    return RAMP[w < 70 ? 0 : w < 150 ? 1 : 2][(q + hue) % 6u];
}
static void gdn_flower(int cx, int cy, int R, int np, int rot, int ramp)   /* R: its radius, 1/16 pixels */
{
    int x, y, r1 = (R >> 4) + 2, eye = ramp == FL_R_FIRE ? FL_R_COPPER : FL_R_FIRE;
    if (cx < -r1 || cx > FLW + r1 || cy < -r1 || cy > drf.h + r1)
        return;
    for (y = -r1; y <= r1; y++)
        for (x = -r1; x <= r1; x++) {            /* (seen a little from above) */
            int yy = y * 5 / 4, ax = x < 0 ? -x : x, ay = yy < 0 ? -yy : yy, hi = ax > ay ? ax : ay, lo = ax > ay ? ay : ax;
            int r = hi * 16 + lo * 6, a, q, w, e;
            if (r >= R + 17)
                continue;
            a = (lo << 7) / (hi + 1);
            a = ay > ax ? 256 - a : a;
            a = x < 0 ? 512 - a : a;
            a = yy < 0 ? 1024 - a : a;
            q = ((a + rot) * np) & 1023;
            w = fl_fcos(q) + 16384;              /* (32768 in a petal's middle, 0 between two) */
            e = ((R * (9 + ((w * 9) >> 15))) >> 4) * 16 / 18;
            if (r < e)
                drf_dot(cx + x, cy + y, R >= 40 && r < 20 ? FL_C(eye, r >= 14) : FL_C(ramp, w < 9000 ? 2 : q >= 512));
            else if (r < e + 17)
                drf_dot(cx + x, cy + y, FL_BG);
        }
}
static void gdn_leaf(int x, int y, int dx, int dy, int n)
{
    int i, j, flat = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy);
    for (i = 0; i <= n; i++) {
        int w = i && i < n ? (n > 4 ? 2 : 1) : 0, px = x + ((dx * i) >> 8), py = y + ((dy * i) >> 8);
        for (j = -w; j <= w; j++)
            drf_dot(flat ? px : px + j, flat ? py + j : py, FL_C(FL_R_LIME, j < 0 ? 1 : 2));
    }
}
#define GDN_VINES 8
static void gdn_vine(int v, int s, int t, int *px, int *py)   /* where vine v is at s, 0 its root .. 255 */
{
    int h = (int)(fl_hash32((uint32_t)v * 977u + 5u) & 1023u), H = drf.h;
    int sway = (((fl_fsin(s * 3 + (t >> 1) + v * 300) * s) >> 13) * (40 + drn_heat())) >> 15, x, y;
    if (v < 2) {                                 /* up the edges, in over the top */
        x = 4 + ((fl_fsin(s * 5 + h) * 4) >> 14) + (s > 170 ? (s - 170) * (s - 170) / 260 : 0) + sway;
        y = H - 1 - ((s * (H - 4)) >> 8);
    } else if (v < 4) {                          /* along the ground to the plant */
        x = (s * 52) >> 8;
        y = H - 3 - ((fl_fsin(s * 2) * (9 + (h & 3))) >> 14);
    } else if (v < 6) {                          /* a second one inside the first */
        x = 17 + ((fl_fsin(s * 4 + h) * 5) >> 14) + s * s / 5200 + sway;
        y = H - 1 - ((s * (H * 5 / 8)) >> 8);
    } else {                                     /* down from the top */
        x = 26 + ((fl_fsin(s * 4 + h) * 3) >> 14) + 2 * sway;
        y = ((s * (H * 3 / 16)) >> 8) - 1;
    }
    *px = v & 1 ? FLW - 1 - x : x;
    *py = y;
}
static void drn_garden(int t)
{
    static const uint8_t PETALS[4] = {5, 6, 5, 8};
    int g = (int)(dru.grow / 64u) * dru.show / 255, H = drf.h, i, j, v, s, k, x, y, heat = drn_heat(), warm = dru.warm >> 8;
    int run = (int)((cu.now - dru.wlast) / 3u > 400u ? 400u : (cu.now - dru.wlast) / 3u);   /* (the last blow's light) */
    if (g < 8)
        return;
    for (i = 0; i < g * 34 / 1000; i++) {        /* the ground */
        uint32_t h = fl_hash32((uint32_t)i * 131u + 9u);
        int tall = clampi((g - i * 18) / 30, 1, 4 + (int)(h >> 4 & 7u)), bend = (fl_fsin((t >> 1) + (int)(h & 1023u)) * (2 + heat / 50)) >> 14;
        x = (i * 47 + (int)(h & 3u)) % FLW;
        for (j = 0; j < tall; j++)
            drf_dot(x + bend * j / 6, H - 1 - j, FL_C(h >> 7 & 1u ? FL_R_LIME : FL_R_JADE, j > tall - 3 ? 1 : 2));
        if ((h & 1u) && tall > 4) {
            int r = gdn_ramp(h >> 3, 0);
            x += bend * tall / 6;
            y = H - 1 - tall;
            drf_dot(x - 1, y, FL_C(r, 1));
            drf_dot(x + 1, y, FL_C(r, 1));
            drf_dot(x, y - 1, FL_C(r, 0));
            drf_dot(x, y + 1, FL_C(r, 2));
            drf_dot(x, y, r == FL_R_FIRE ? FL_C(FL_R_COPPER, 0) : FL_C(FL_R_FIRE, 0));
        }
    }
    for (i = 0; i < g * (5 + warm / 10) / 1000; i++) {   /* petals on the air */
        uint32_t h = fl_hash32((uint32_t)i * 7907u + 29u), per = 900u + h % 700u, at = ((uint32_t)t + (h >> 12)) % per;
        uint32_t n = ((uint32_t)t + (h >> 12)) / per;
        x = (int)(fl_hash32(h + n * 71u) % 140u) - 20 + (int)(at * 24u / per) + ((fl_fsin((int)at * 3) * 4) >> 14);
        y = (int)(at * (uint32_t)(H + 6) / per) - 4;
        k = gdn_ramp(h >> 5, 0);
        drf_dot(x, y, FL_C(k, 0));
        drf_dot(x + 1, y, FL_C(k, 1));
        if (i & 1)
            drf_dot(x, y + 1, FL_C(k, 1));
    }
    for (v = 0; v < GDN_VINES; v++) {            /* the vines and their leaves */
        uint32_t h = fl_hash32((uint32_t)v * 977u + 5u);
        int end = clampi((g - v * 60) * 256 / 520, 0, 255);
        if (end < 4)
            continue;
        for (s = 0; s <= end; s += 2) {          /* (a dark rim, for the bright pictures) */
            gdn_vine(v, s, t, &x, &y);
            for (j = -1; j <= 1; j++) {
                drf_dot(x + j, y, FL_BG);
                drf_dot(x, y + j, FL_BG);
            }
        }
        for (s = 0; s <= end; s += 2) {
            gdn_vine(v, s, t, &x, &y);
            if (s < run && s > run - 26) {       /* (the light on its way up) */
                drf_dot(x, y, s > run - 8 ? FL_INK : FL_C(warm > 110 ? FL_R_FIRE : FL_R_LIME, 0));
                drf_dot(x + 1, y, FL_C(warm > 110 ? FL_R_FIRE : FL_R_LIME, 0));
                continue;
            }
            drf_dot(x, y, FL_C(FL_R_LIME, s > 170 ? 1 : 2));
            if (s < 90)
                drf_dot(x + 1, y, FL_C(FL_R_LIME, 3));
        }
        for (k = 1; k < 12; k++) {
            s = k * 21 + (int)(h >> k & 7u);
            if (s > end - 6)
                break;
            gdn_vine(v, s, t, &x, &y);
            gdn_leaf(x, y, (k ^ v) & 1 ? 200 : -200, (int)(h >> k & 63u) - 140, clampi((end - s) >> 3, 1, 6));
        }
    }
    for (v = 0; v < GDN_VINES; v++) {            /* the flowers over it all, the big ones every third */
        uint32_t h = fl_hash32((uint32_t)v * 977u + 5u);
        int end = clampi((g - v * 60) * 256 / 520, 0, 255);
        for (k = 1; k <= 6; k++) {
            uint32_t q = fl_hash32(h * 3u + (uint32_t)k);
            int vo = (v + k) & 3, size = (k % 3 ? 62 : 104) + (int)(q & 15u);
            s = k * 42 - 6 + (int)(q >> 20 & 7u);
            if (s > end - 3)
                break;
            gdn_vine(v, s, t, &x, &y);
            size = ((size * clampi((end - s) * 7, 20, 256)) >> 8) * (190 + heat / 3) / 256 + dru.lvl[vo] / 20 +
                   (s < run && s > run - 60 ? 14 + heat / 12 : 0);   /* (it opens as the light goes by) */
            gdn_flower(x + (int)(q >> 5 & 3u) - 1, y + (int)(q >> 8 & 3u) - 1, size, PETALS[q >> 11 & 3u],
                       (int)(q >> 4 & 1023u) + (fl_fsin((t >> 1) + (int)(q & 1023u)) >> 9),
                       k & 1 && dru.note[vo] ? fl_plant_ramp((unsigned)(drn_note(vo) + 120)) : gdn_ramp(q, s));
        }
    }
    for (i = 0; i < 4 && g > 500; i++) {         /* butterflies, one more the warmer it gets; they come in from above */
        int r = gdn_ramp((uint32_t)i * 5u + 1u, 0), open = (int)(cu.now / 140u + (uint32_t)i) & 1, far = clampi((i * 45 + 40 - warm) * 3, 0, 90);
        x = FLW / 2 + ((fl_fsin((t >> 3) + i * 300) * (i & 1 ? 36 : 48)) >> 14) + ((fl_fsin((t >> 1) + i * 200) * 3) >> 14);
        y = H * 2 / 5 + ((fl_fsin((t * 3 >> 4) + i * 300) * (H / 4)) >> 14) + open - far;
        for (j = -1; j <= 1; j += 2) {
            drf_dot(x + j, y - 1, FL_C(r, 0));
            drf_dot(x + j, y, FL_C(r, 1));
            if (open) {
                drf_dot(x + 2 * j, y - 2, FL_C(r, 0));
                drf_dot(x + 2 * j, y - 1, FL_C(r, 1));
                drf_dot(x + 2 * j, y + 1, FL_C(r, 2));
            }
        }
        drf_dot(x, y - 1, FL_INK);
        drf_dot(x, y, FL_BG);
    }
}
static void drn_stars(int cx, int cy, int y1)    /* the sparks: out through it all */
{
    int i, j;
    for (i = 0; i < DRN_NSEEN; i++) {
        uint32_t age = cu.now - dru.sp[i].t;
        int ang = dru.sp[i].ang & 1023;
        if (!dru.sp[i].t || age > 2600u)
            continue;
        for (j = 5; j >= 0; j--) {               /* (its tail first) */
            int r = 10 + (int)age / 20 - j * 5, x, y;
            if (r <= 8)
                continue;
            x = (cx + ((fl_fcos(ang) * r / 4 * 5) >> 14)) & ~1;
            y = (cy + ((fl_fsin(ang) * r) >> 14)) & ~1;
            if (x < 6 || x > 232 || y < drf.y0 + 6 || y > y1 - 10)
                continue;
            if (!j) {                            /* (a star, its middle white, smaller as it goes) */
                int s = age < 900u ? 6 : age < 1900u ? 4 : 2;
                fb_rect(x - s, y, 2 * s + 2, 2, FL_C(FL_R_FIRE, 0));
                fb_rect(x, y - s, 2, 2 * s + 2, FL_C(FL_R_FIRE, 0));
                fb_rect(x - 2, y - 2, 6, 6, FL_C(FL_R_FIRE, 0));
                fb_rect(x, y, 2, 2, FL_INK);
            } else
                fb_rect(x, y, 2, 2, FL_C(FL_R_FIRE, clampi(j / 2 + (age > 1800u), 0, 3)));
        }
    }
}
static int drn_energy(void)
{
    int k, e = 0;
    for (k = 0; k < DRN_N; k++)
        e = dru.lvl[k] > e ? dru.lvl[k] : e;
    return e;
}
/* all that goes round the flower's head: side 0 what is behind it, 1 what is before it */
static void drn_round(int look, int t, int side)
{
    int held = (int)drn_held();
    drf.side = side;
    if (look == DL_RINGS || look == DL_GALAXY || look == DL_RIDGES || look == DL_PETALS)   /* (the dark ones have room for them) */
        drn_waves_out();
    if (look == DL_RINGS)
        drn_rings(t);
    drn_moons(t);
    if (held) {                                  /* HOME held on HOME: a ring closes round it, and the DRONE is there */
        drn_ring_t g = {20, 2, 5, -256, t, 256, 16384, 0, held};
        uint8_t show = dru.show;
        dru.show = 255;
        drn_ring(&g, C_ACC(0), 16);
        g.r = 18;
        drn_ring(&g, C_ACC(2), 16);
        dru.show = show;
    }
}
static void drn_picture(int y0, int h)           /* h lines from y0 */
{
    int e = drn_energy(), look = dru.v[DV_LOOK] % DRN_NLOOK, t = (int)(dru.vt >> 6 & 0xFFFFFu), kick = dru.kick, up;
    uint8_t was = flo.backdrop;
    if (look == DL_AUTO)                         /* (another every so often, sooner with SPEED) */
        look = (int)(dru.vt / 1400000u % DL_AUTO);
    if (look != dru.look) {
        dru.look = (uint8_t)look;
        dru.fade = 0;
    }
    if (drn.pamt && dru.v[DV_PULSE] < 6u)        /* (PULSE beats in the picture too; a fast one less: no flicker) */
        kick = clampi(kick + (int)((255u - (drn.pp >> 24)) * (dru.v[DV_PULSE] < 5u ? 170u : 60u) >> 8), 0, 255);
    drf.y0 = y0;
    drf.h = h / 2;
    drf.band = drn_band();
    dru.fade = (uint8_t)clampi(dru.fade + (int)(cu.frame_dt > 100u ? 100u : cu.frame_dt) / 4 + 1, 0, 255);
    e = e < 200 ? e : 255;
    e = e < dru.fade ? e : dru.fade;
    e = e < dru.show ? e : dru.show;
    e = look == DL_RINGS ? 0 : e / 15;
    /* the flower's head is the middle of it all: on the whole screen the plant stands higher, up to the middle */
    drn_head();
    up = drf.h - FLH;
    up -= clampi(up + dru.hy - drf.h / 2, 0, up * 2 / 5);
    drf.cx = dru.hx;
    drf.cy = up + dru.hy;
    if (e < 16) {                                /* the evening, or the water, behind what is not there (yet) */
        fl_backdrop(&flo, &fl_cv);
        fb_rect(0, y0, FB_W, h, FL_BG);
        draw_plant(y0 + h - 2 * FLH);
    }
    if (e) {
        drf.lit = e;
        drn_field(look, t, kick);
    }
    drf.lit = 16;
    drn_round(look, t, 0);
    flo.backdrop = FL_BD_NONE;
    flora_render(&flo, &fl_cv);
    flo.backdrop = was;
    drn_front(up);
    drn_round(look, t, 1);
    if (dru.show > 128)
        drn_stars(2 * drf.cx, y0 + 2 * drf.cy, y0 + h);
    drn_garden(t);
}
static void drn_veil(void)                       /* the keys, the knobs and the top line, on their way out or in */
{
    int x, y, c = dru.veil / 15;
    for (y = 0; y < FB_H && c; y += 2) {
        const uint8_t *d = DRN_DITHER + (y >> 1 & 3) * 4;
        uint8_t *p = fb + y * FB_W;
        if (y >= Y_VIEW && y < Y_VIEW + H_VIEW)
            continue;
        for (x = 0; x < FB_W; x += 2)
            if (d[x >> 1 & 3] < c)
                p[x] = p[x + 1] = p[x + FB_W] = p[x + FB_W + 1] = FL_BG;
    }
}
/* playing and left alone: the whole screen (VIEW Full); the first touch brings the keys and the knobs back */
static int drn_full(void)
{
    return cu.scr == SCR_DRONE && dru.on && !dru.v[DV_VIEW] && !drn_pads() && !dru.help && !cu.pop && !cu.upd_left &&
           cu.idle_ms > DRN_FULL_MS;
}
static int drn_opened(int *y0, int *h)           /* the picture on its way there and back: slow, faster, slow */
{
    int o = dru.open;
    o = o * o / 256 * (768 - 2 * o) / 256;
    *y0 = (Y_VIEW * (256 - o) / 256) & ~1;
    *h = (H_VIEW + (FB_H - H_VIEW) * o / 256) & ~1;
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
    static const char *const L[] = {"[PLAY] start, stop", "keys: a note in or out", "[PRESETS] scenes",
                                    "[SELECT] more knobs, a beat", "[ALGO] Bloom, Breath, Tide", "[REC] surprise me",
                                    "[HOME] play  [SEQ] drum over it", "[OCT-] with [OCT+]: all stops", "[GLO] close", 0};
    static const char *const LP[] = {"keys: your drums, over it", "[KNOB3] a ready rhythm", "[KNOB4] one of your loops",
                                     "a pad with [OCT-] or [OCT+] rolls", "[REC] record a loop of drums",
                                     "[SELECT] back to its knobs", "[GLO] close", 0};
    draw_help(drn_pads() ? LP : L);
}
static void drn_label(int x, int y, const char *t, uint8_t c, const char *more)    /* on a dark tag of 14 rows from y,
                                                  * over the bright pictures too; more: what follows it, paler */
{
    fb_rbox(x - 4, y, fb_text_w(&CF_FONT_UI, t, 1) + (more ? 6 + fb_text_w(&CF_FONT_UI, more, 1) : 0) + 7, 14, 2, FL_BG);
    x += fb_text(&CF_FONT_UI, x, y, t, c, 1);
    if (more)
        fb_text(&CF_FONT_UI, x + 6, y, more, FL_INK2, 1);
}
static int drn_names(char *name, char *notes)    /* 20 each: its notes, low to high, and the chord they make; 0: none */
{
    cf_spell_t sp;
    fnd_t c;
    uint32_t pcs = 0;
    int k, i, j, low = drn_lowest();
    drn_spell(&sp);
    notes[0] = 0;
    for (k = 0; k < DRN_N; k++)
        for (i = 0; i < DRN_N; i++) {
            int under = 0;
            for (j = 0; j < DRN_N; j++)
                under += dru.note[j] && (dru.note[j] < dru.note[i] || (dru.note[j] == dru.note[i] && j < i));
            if (dru.note[i] && under == k) {
                char at[4];
                cf_pc_name(drn_note(i) % 12, &sp, at);
                if (notes[0])
                    str_cpy(notes + str_len(notes), " ", 2);
                str_cpy(notes + str_len(notes), at, 4);
                pcs |= 1u << drn_note(i) % 12;
            }
        }
    if (low < 0)
        return 0;
    fnd_read(pcs, drn_note(low) % 12, &c);
    if (!fnd_chord(&c))
        return 0;
    {
        char b[16];
        cf_chord_name(c.root, c.mask, c.bass != c.root ? c.bass : -1, &sp, b);
        fb_signs(b, name, 20);
    }
    return 1;
}
static void drn_on_home(void)                    /* HOME while it rings: what it plays, a light that breathes before it */
{
    char nm[20], b[20];
    int named = drn_names(nm, b), y = Y_VIEW + H_VIEW - 16, r = 2 + brt.lung / 86;
    uint8_t c = FL_C(drn_tint(), 0);
    drn_label(20, y, named ? nm : b, c, named ? b : 0);
    fb_rbox(5, y, 15, 14, 2, FL_BG);
    fb_rbox(12 - r, y + 7 - r, 2 * r, 2 * r, 1, c);
}
static void drn_corner(int row, const char *t, uint8_t c)   /* a tag at the right, one under the other */
{
    drn_label(234 - fb_text_w(&CF_FONT_UI, t, 1), Y_VIEW + 2 + row * 15, t, c, 0);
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
    if (b[0])
        drn_label(6, Y_VIEW + 2, named ? nm : b, FL_INK, named ? b : 0);
    drn_corner(row++, DRN_PAGE[dru.page], FL_INK2);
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
    if (dru.v[DV_AUTO])
        drn_corner(row, drn_sleeps() ? b : "AUTO", C_ACC(dru.on && brt.lung > 120 ? 0 : 1));
    if (!dru.on)
        drn_caption(drn_pads() ? "[PLAY] starts the drone" : "[PLAY] or a key starts it");
    else if (drn_pads() && sq_roll_says())
        drn_caption(sq_roll_says());
    else if (drn_pads() && cu.now - dru.pads < 5000u)
        drn_caption("[REC] a loop of your drums");
    {
        static const char *const H[2] = {"SELECT", "page"};
        draw_hints(H, 1);
    }
    if (dru.help)
        drn_help();
}
