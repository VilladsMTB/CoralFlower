/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the DRONE, a player that keeps itself going (HOME held on HOME opens it).
 *
 * Up to four notes ring for as long as you like: a key adds one or takes it away. By itself it breathes (MOTION),
 * changes a note now and then and lets high sparks fall out of the harmony (WANDER), beats with the tempo (PULSE) and
 * travels to other chords (JOURNEY). PRESETS turns through whole scenes, a sound and a picture that belong together;
 * SELECT turns the knobs' four pages; REC rolls the dice. It rings on under the other screens, so there is something to play over; its own
 * voices (cf_fx.c drn_mix) take none from the parts, and the effects, with BLOOM, TIDE and ECHO, are on it as on the
 * rest. The audio side only follows the pitches, levels and brightnesses set here once a frame.
 * The picture (LOOK) is drawn from what sounds: the notes shape it, their loudness lights it, sparks and beats kick it.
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
/* the knobs, page by page (SELECT), K1 .. K4 each */
enum { DV_TONE, DV_MOTION, DV_WANDER, DV_LEVEL, DV_CHORD, DV_SOUND, DV_JOURNEY, DV_PULSE,
       DV_WIDE, DV_SUB, DV_WIND, DV_SPARKS, DV_LOOK, DV_COLOR, DV_SPEED, DV_VIEW, DV_N };
static const char *const DRN_PAGE[DV_N / 4] = {"Play", "Chords", "Sound", "Picture"};
static const char *const DRN_KNOB[DV_N] = {"TONE", "MOTION", "WANDER", "LEVEL", "CHORD", "SOUND", "JOURNEY", "PULSE",
                                           "WIDE", "SUB", "WIND", "SPARKS", "LOOK", "COLOR", "SPEED", "VIEW"};
static const char *const DRN_JOURNEY[4] = {"Stay", "Slow", "Medium", "Fast"};
static const char *const DRN_PULSE[6] = {"Off", "1 bar", "1/2", "1/4", "1/8", "1/16"};
enum { DL_RINGS, DL_TUNNEL, DL_KALEIDO, DL_LAVA, DL_RIDGES, DL_GALAXY, DL_PETALS, DL_AUTO, DRN_NLOOK };
static const char *const DRN_LOOK[DRN_NLOOK] = {"Rings", "Tunnel", "Kaleido", "Lava", "Ridges", "Galaxy", "Petals", "Auto"};
#define DRN_NCOLOR 6
static const char *const DRN_COLOR[DRN_NCOLOR] = {"Theme", "Ember", "Ocean", "Aurora", "Candy", "Rainbow"};
#define DR(r, s) (uint8_t)FL_C(FL_R_##r, s)
static const uint8_t DRN_BAND[DRN_NCOLOR][8] = {   /* the bands a picture goes round through */
    {0, 51, 50, 49, 48, 49, 50, 51},
    {0, DR(FIRE, 3), DR(FIRE, 2), DR(FIRE, 1), DR(FIRE, 0), DR(FIRE, 1), DR(FIRE, 2), DR(FIRE, 3)},
    {0, DR(SEA, 3), DR(SEA, 2), DR(SEA, 1), DR(SEA, 0), DR(SEA, 1), DR(SEA, 2), DR(SEA, 3)},
    {0, DR(JADE, 3), DR(JADE, 2), DR(JADE, 1), DR(JADE, 0), DR(SEA, 1), DR(ORCHID, 2), DR(ORCHID, 3)},
    {0, DR(ORCHID, 3), DR(ORCHID, 2), DR(ORCHID, 1), DR(ORCHID, 0), DR(SEA, 0), DR(SEA, 1), DR(SEA, 3)},
    {DR(ORCHID, 2), DR(ROSE, 1), DR(FIRE, 1), DR(FIRE, 0), DR(LIME, 1), DR(JADE, 1), DR(SEA, 0), DR(SEA, 1)},
};
#undef DR
/* the scenes (PRESETS): every knob but LEVEL and VIEW, which stay as they are */
#define DRN_NSCENE 10
static const struct { const char *name; uint8_t v[DV_N]; } DRN_SCENE[DRN_NSCENE] = {
    /*               tone mot wan lvl  chord sound      jou pul  wid sub wnd spk  look        col spd view */
    {"Dawn",        {35, 45, 40, 0,   0, DT_VELVET,     0, 0,   32, 0, 0, 60,    DL_RINGS,    0, 40, 0}},
    {"Deep Sea",    {20, 70, 30, 0,   1, DT_VELVET,     1, 0,   70, 60, 45, 40,  DL_LAVA,     2, 24, 0}},
    {"Cathedral",   {60, 40, 35, 0,   2, DT_CHOIR,      1, 0,   60, 30, 8, 50,   DL_KALEIDO,  3, 30, 0}},
    {"Warp",        {72, 80, 60, 0,   3, DT_STORM,      2, 4,   50, 40, 10, 70,  DL_TUNNEL,   4, 70, 0}},
    {"Orbit",       {45, 60, 80, 0,   4, DT_GLASS,      0, 0,   70, 25, 15, 100, DL_GALAXY,   4, 45, 0}},
    {"Heartbeat",   {30, 30, 20, 0,   6, DT_VELVET,     0, 3,   24, 90, 0, 30,   DL_PETALS,   1, 40, 0}},
    {"Thunder",     {88, 90, 60, 0,   5, DT_STORM,      3, 0,   90, 70, 80, 40,  DL_RIDGES,   5, 65, 0}},
    {"Snow Globe",  {60, 50, 100, 0,  2, DT_BELL,       2, 2,   50, 10, 30, 100, DL_KALEIDO,  2, 50, 0}},
    {"Desert",      {70, 55, 50, 0,   0, DT_REED,       1, 0,   40, 50, 60, 30,  DL_RIDGES,   1, 30, 0}},
    {"Dream",       {40, 65, 70, 0,   4, DT_CHOIR,      2, 1,   80, 40, 20, 80,  DL_AUTO,     0, 40, 0}},
};
static struct {
    uint8_t ready, on, page, scene, morph;
    uint8_t own, help, used;                     /* the notes are the player's; GLO's card is up; something was set */
    uint8_t v[DV_N];                             /* the knobs */
    int8_t oct;
    uint8_t note[DRN_N];                         /* before OCT; 0 none */
    int8_t off[DRN_N];                           /* where WANDER has moved it */
    int8_t shift;                                /* where JOURNEY is */
    uint8_t lvl[DRN_N];                          /* how loud it is now, for the picture */
    uint8_t last;                                /* the voice given last: the next one in a full harmony takes over */
    uint8_t nsp, serial;                         /* sparks so far; the harmony's changes (the plant follows) */
    uint8_t kick, fade, look, beat;              /* the picture: a blow, dying away; how far it is lit; the look on */
    uint32_t next, trip, rng, ph, vt;            /* the next thing it does by itself; the next chord; its slow clocks */
    struct { uint32_t t; uint16_t ang; } sp[DRN_NSEEN];
} dru;
static void ui_say(const char *a, const char *b);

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
/* voice k as it sounds, before OCT: WANDER's step, then JOURNEY's (down into the scale, where there is one) */
static int drn_note(int k)
{
    int m = dru.note[k] + dru.off[k] + dru.shift, i;
    if (dru.shift && drn_scaled())
        for (i = 0; i < 3 && !drn_in(m); i++)
            m--;
    return m;
}
/* what WANDER may play: the harmony's own notes, and the scale's; else the second and the fifth over the lowest */
static int drn_fits(int m)
{
    int low = drn_lowest(), k;
    if (low < 0)
        return 0;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] && drn_note(k) % 12 == m % 12)
            return 1;
    if (drn_scaled())
        return drn_in(m);
    k = (m + 120 - drn_note(low)) % 12;
    return k == 2 || k == 7;
}
static void drn_spark(void)
{
    int low = drn_lowest(), m, i;
    uint32_t s = dru.nsp % DRN_NSPARK;
    if (low < 0 || !dru.v[DV_SPARKS])
        return;
    m = drn_note(low) + 24 + (int)drn_rand(25);
    for (i = 0; i < 12 && !drn_fits(m); i++)
        m++;
    drn.s[s].inc = drn_inc(m + 12 * dru.oct);
    drn.s[s].vel = (uint16_t)(dru.v[DV_LEVEL] * (30u + drn_rand(35)) * dru.v[DV_SPARKS] / 60u);
    drn.s[s].go = 1;
    dru.sp[dru.nsp % DRN_NSEEN].t = cu.now ? cu.now : 1u;
    dru.sp[dru.nsp % DRN_NSEEN].ang = (uint16_t)drn_rand(1024);
    dru.nsp++;
    dru.kick = 255;
    flora_note_on(&flo, (uint8_t)clampi(m, 0, 127), 90);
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
            for (j = 0; j < DRN_N; j++)
                free &= !dru.note[j] || drn_note(j) != m;
            if (free)
                dru.off[k] = (int8_t)(dir * d);
        }
    dru.serial++;
}
static void drn_trip(void)                       /* JOURNEY: all of them to another chord, every other time home */
{
    static const int8_t TO[6] = {-4, 5, -2, 3, -5, -7};
    static const uint8_t SEC[4] = {0, 24, 12, 6};
    uint32_t j = dru.v[DV_JOURNEY] & 3u;
    if (!j) {
        if (dru.shift)
            dru.serial++;
        dru.shift = 0;
        dru.trip = 0;
        return;
    }
    if (dru.trip && (int32_t)(cu.now - dru.trip) < 0) {
        if (dru.trip - cu.now > SEC[j] * 1000u)
            dru.trip = cu.now + SEC[j] * 1000u;
        return;
    }
    if (dru.trip) {
        dru.shift = dru.shift && drn_rand(3) ? 0 : TO[drn_rand(6)];
        dru.serial++;
        dru.kick = 255;
    }
    dru.trip = cu.now + SEC[j] * 1000u;
}
static void drn_beat(void)                       /* PULSE: in time with the tempo, and with the beat while something runs */
{
    static const uint8_t EIGHTHS[6] = {0, 0, 4, 2, 1, 0};
    uint32_t p = dru.v[DV_PULSE] % 6u, ms;
    if (!p || !cs.bpm) {
        drn.pamt = 0;
        return;
    }
    ms = p == 1u ? 60000u * cs.beats / cs.bpm : p == 5u ? 15000u / cs.bpm : 30000u * EIGHTHS[p] / cs.bpm;
    ms = ms < 40u ? 40u : ms;
    drn.pinc = 3116529830u / ms;                 /* (a block is 32 samples: 1378 of them a second) */
    drn.pamt = 230;
    if (cf_sn.running && (uint8_t)cf_sn.beats_done != dru.beat) {
        uint32_t len = p == 1u ? cs.beats : p == 2u ? 2u : 1u;
        dru.beat = (uint8_t)cf_sn.beats_done;
        if ((cf_sn.beats_done + len - 1u) % (len ? len : 1u) == 0u)
            drn.pp = 0;
    }
}

/* kept with the rhythm machine's settings (cf_dmui.c dm_rec_t: the places of rhythm ids no rhythm has): the knobs,
 * the notes, OCT and the scene, and a check of its own, since 8.1 tidies those places */
static uint8_t drn_check(void)
{
    const uint8_t *a = dmr.kit + DM_NMAX - 16u, *b = dmr.swing + DM_NMAX - 16u;
    uint32_t i, h = 77;
    for (i = 0; i < 16u; i++)
        h = h * 31u + a[i];
    for (i = 0; i < 15u; i++)
        h = h * 31u + b[i];
    return (uint8_t)((h ^ h >> 8) % 100u);
}
static void drn_keep(void)
{
    uint8_t *a = dmr.kit + DM_NMAX - 16u, *b = dmr.swing + DM_NMAX - 16u;
    int k;
    if (!dru.used)
        return;
    memcpy(a, dru.v, DV_N);
    memset(b, 0, 16);
    for (k = 0; k < DRN_N; k++)
        b[k] = dru.note[k];
    b[4] = (uint8_t)(dru.oct + 1);
    b[5] = dru.scene;
    b[6] = dru.own;
    b[15] = drn_check();
}
static void drn_recall(void)                     /* power-on: as it was left, silent */
{
    const uint8_t *a = dmr.kit + DM_NMAX - 16u, *b = dmr.swing + DM_NMAX - 16u;
    int k;
    if (b[15] != drn_check() || b[4] > 3u || b[5] >= DRN_NSCENE)
        return;
    for (k = 0; k < DV_N; k++)
        dru.v[k] = a[k] > 100u ? DRN_SCENE[0].v[k] : a[k];
    for (k = 0; k < DRN_N; k++)
        dru.note[k] = b[k] < 90u ? b[k] : 0u;
    dru.oct = (int8_t)(b[4] - 1);
    dru.scene = b[5];
    dru.own = b[6] == 1u;
    dru.used = 1;
}

static void drn_tick(void)                       /* once a frame, on every screen */
{
    static const uint8_t EVEN[DRN_N + 1] = {0, 100, 80, 68, 60};   /* (more notes: each a little softer) */
    static const uint16_t SLOW[DRN_N] = {700, 910, 1130, 1420};
    uint32_t dt = cu.frame_dt > 200u ? 200u : cu.frame_dt;
    int k, n, low, motion;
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
    drn_keep();
    drn_waves();
    n = drn_count();
    if (!n)
        dru.on = 0;
    low = drn_lowest();
    motion = dru.v[DV_MOTION];
    if (dru.on)
        drn_trip();
    drn_beat();
    dru.ph += dt * (20u + (uint32_t)motion);
    dru.vt += dt * (4u + dru.v[DV_SPEED] / 2u + (dru.v[DV_SPEED] > 60u ? dru.v[DV_SPEED] - 60u : 0u));
    dru.kick = (uint8_t)(dru.kick > dt / 3u + 1u ? dru.kick - (dt / 3u + 1u) : 0u);
    for (k = 0; k < DRN_N; k++) {
        int a = fl_fsin((int32_t)((dru.ph / SLOW[k] + (uint32_t)k * 256u) & 1023u));
        int b = fl_fsin((int32_t)((dru.ph / SLOW[3 - k] * 3u / 2u + (uint32_t)k * 170u) & 1023u));
        int deep = motion / 2, amp = 100 - deep / 2 + ((a * deep / 2) >> 14);
        int live = dru.on && dru.note[k], vol = dru.v[DV_LEVEL];
        int to = live && vol ? amp * (128 + vol * 127 / 100) / 100 : 0;
        drn.v[k].gain = live ? 290 * dru.v[DV_LEVEL] * EVEN[n] / 100 * amp / 100 : 0;
        drn.v[k].bright = clampi(dru.v[DV_TONE] * 256 / 100 + ((b * motion * 60 / 100) >> 14), 0, 256);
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
    drn.sub = dru.on ? dru.v[DV_LEVEL] * dru.v[DV_SUB] * 9 / 10 : 0;
    drn.wind = dru.on ? dru.v[DV_LEVEL] * dru.v[DV_WIND] * (70 + (fl_fsin((int32_t)(dru.ph / 1900u & 1023u)) >> 9)) / 100 : 0;
    if (!dru.on || (int32_t)(cu.now - dru.next) < 0)
        return;
    if (!dru.v[DV_WANDER]) {
        dru.next = cu.now + 500u;
        return;
    }
    if (n < 2 || drn_rand(100) < 65u)
        drn_spark();
    else
        drn_move();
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
        dru.off[k] = 0;
    }
    dru.own = 0;
    dru.used = 1;
    dru.serial++;
    dru.kick = 255;
}
static void drn_key(int key)                     /* a key: its note joins, or leaves */
{
    int m = DRN_LOW + key, k, at = -1, low;
    dru.serial++;
    dru.kick = 255;
    dru.own = dru.used = 1;
    dru.help = 0;
    for (k = 0; k < DRN_N; k++)                  /* (where WANDER and JOURNEY took them, there they stay: as lit) */
        if (dru.note[k])
            dru.off[k] = (int8_t)(drn_note(k) - dru.note[k]);
    for (k = 0; k < DRN_N; k++) {
        if (dru.note[k])
            dru.note[k] = (uint8_t)clampi(dru.note[k] + dru.off[k], 12, 89);
        dru.off[k] = 0;
    }
    dru.shift = 0;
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
static int drn_quit(void)                        /* 1: it rang, and stops */
{
    int was = dru.on;
    dru.on = 0;
    return was;
}
static void drn_select(int d)
{
    dru.help = 0;
    dru.page = (uint8_t)wrapi(dru.page + d, DV_N / 4);
}
static void drn_scened(void)                     /* a new scene: its chord, unless the player has built one */
{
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
        if (k != DV_LEVEL && k != DV_VIEW)
            dru.v[k] = DRN_SCENE[dru.scene].v[k];
    drn_scened();
    ui_say("Scene: ", DRN_SCENE[dru.scene].name);
}
static void drn_dice(void)                       /* REC: everything at once, somewhere new */
{
    dru.rng ^= cu.now << 7 | 1u;
    dru.v[DV_TONE] = (uint8_t)(20u + drn_rand(70));
    dru.v[DV_MOTION] = (uint8_t)(20u + drn_rand(80));
    dru.v[DV_WANDER] = (uint8_t)(20u + drn_rand(80));
    dru.v[DV_CHORD] = (uint8_t)drn_rand(DRN_NMOOD);
    dru.v[DV_SOUND] = (uint8_t)drn_rand(DRN_NTYPE);
    dru.v[DV_JOURNEY] = (uint8_t)drn_rand(4);
    dru.v[DV_PULSE] = (uint8_t)(drn_rand(2) ? drn_rand(6) : 0u);
    dru.v[DV_WIDE] = (uint8_t)(20u + drn_rand(80));
    dru.v[DV_SUB] = (uint8_t)drn_rand(80);
    dru.v[DV_WIND] = (uint8_t)(drn_rand(2) ? drn_rand(70) : 0u);
    dru.v[DV_SPARKS] = (uint8_t)(30u + drn_rand(70));
    dru.v[DV_LOOK] = (uint8_t)((dru.v[DV_LOOK] + 1u + drn_rand(DL_AUTO - 1u)) % DL_AUTO);
    dru.v[DV_COLOR] = (uint8_t)drn_rand(DRN_NCOLOR);
    dru.v[DV_SPEED] = (uint8_t)(20u + drn_rand(70));
    drn_scened();
    ui_say("Surprise: ", DRN_LOOK[dru.v[DV_LOOK]]);
}
/* the knobs with names have so many; the rest go 0 .. 100 */
static int drn_named(int i, const char **name)
{
    int v = dru.v[i];
    switch (i) {
    case DV_CHORD: *name = dru.own ? "Yours" : DRN_MOOD[v % DRN_NMOOD].name; return DRN_NMOOD;
    case DV_SOUND: *name = DRN_TYPE[v % DRN_NTYPE].name; return DRN_NTYPE;
    case DV_JOURNEY: *name = DRN_JOURNEY[v & 3]; return 4;
    case DV_PULSE: *name = DRN_PULSE[v % 6]; return 6;
    case DV_LOOK: *name = DRN_LOOK[v % DRN_NLOOK]; return DRN_NLOOK;
    case DV_COLOR: *name = DRN_COLOR[v % DRN_NCOLOR]; return DRN_NCOLOR;
    case DV_VIEW: *name = v ? "Keys" : "Full"; return 2;
    default: return 0;
    }
}
static void drn_knob_turn(int k, int d)
{
    int i = dru.page * 4 + k, n;
    const char *s;
    uint8_t *v = &dru.v[i];
    dru.help = 0;
    dru.used = 1;
    n = drn_named(i, &s);
    if (n) {
        *v = (uint8_t)(i == DV_JOURNEY || i == DV_PULSE ? clampi(*v + (d > 0 ? 1 : -1), 0, n - 1) : wrapi(*v + (d > 0 ? 1 : -1), n));
        if (i == DV_CHORD) {
            drn_harmony();
            drn_start();
        } else if (i == DV_SOUND)
            dru.morph = 20;
        else if (i == DV_LOOK)
            dru.fade = 0;
        return;
    }
    *v = (uint8_t)clampi(*v + d * 4, 0, 100);
    if (i == DV_WANDER && dru.next - cu.now > 4000u)   /* (WANDER turned: heard soon) */
        dru.next = cu.now + 1500u;
}
static void drn_knob_info(int k, cf_knob_t *o)
{
    int i = dru.page * 4 + k, v = dru.v[i], n;
    const char *s = 0;
    kfmt(o->name, 12, DRN_KNOB[i]);
    n = drn_named(i, &s);
    if (n) {
        kfmt(o->val, 14, s);
        return;
    }
    if (v || i == DV_TONE || i == DV_SPEED)
        kint(o->val, v, 0);
    else
        kfmt(o->val, 14, "Off");
    o->bar = (int16_t)(v * 255 / 100);
}
static int drn_has(int key)                      /* it sounds there (where WANDER and JOURNEY have taken it) */
{
    int k;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] && drn_note(k) == DRN_LOW + key)
            return 1;
    return 0;
}

/* ---------------------------------------------------------- the picture --- */
/* Every look but Rings is a field of the canvas's 2 x 2 pixels, 120 wide and H high from the line y0, in bands of
 * colour: most of it stands still between two frames, only the bands' edges move, which the panel's slow link likes
 * (cf_fb.c). The plant grows in front of it with a dark rim. */
static const uint8_t DRN_DITHER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static struct { int y0, h, lit; const uint8_t *band; } drf;
static inline void drf_put(int x, int y, uint8_t c)
{
    uint8_t *p = fb + (drf.y0 + 2 * y) * FB_W + 2 * x;
    if (drf.lit < 16 && DRN_DITHER[(y & 3) * 4 + (x & 3)] >= drf.lit)
        c = FL_BG;
    p[0] = p[1] = p[FB_W] = p[FB_W + 1] = c;
}
static inline void drf_dot(int x, int y, uint8_t c)
{
    if (x >= 0 && x < FLW && y >= 0 && y < drf.h)
        drf_put(x, y, c);
}
static void drn_field(int look, int t, int kick)
{
    const uint8_t *band = drf.band;
    int H = drf.h, cx = FLW / 2, cy = H / 2, x, y, k, f[DRN_N];
    for (k = 0; k < DRN_N; k++)                  /* the notes give the figures their numbers */
        f[k] = dru.note[k] ? drn_note(k) % 5 : k;
    switch (look) {
    case DL_TUNNEL: {
        int ox = (fl_fsin(t >> 1 & 1023) * 14) >> 14, oy = (fl_fcos((t * 3 >> 3) & 1023) * 9) >> 14;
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
        for (y = 0; y <= cy; y++)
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
static void drn_front(void)                      /* the plant before the field, with a dark rim */
{
    int x, y, up = drf.h - FLH, pass;
    for (pass = 0; pass < 2; pass++)
        for (y = 1; y < FLH - 1; y++) {
            const uint8_t *p = fl_px + y * FLW;
            for (x = 1; x < FLW - 1; x++) {
                uint8_t *q;
                if (p[x] == FL_BG ? pass || (p[x - 1] == FL_BG && p[x + 1] == FL_BG && p[x - FLW] == FL_BG && p[x + FLW] == FL_BG) : !pass)
                    continue;
                q = fb + (drf.y0 + 2 * (y + up)) * FB_W + 2 * x;
                q[0] = q[1] = q[FB_W] = q[FB_W + 1] = p[x];
            }
        }
}
/* Rings: the plant in its own scene, and every note a ring of light round it: it turns, breathes with its note's
 * loudness and has as many waves as its pitch gives it, deeper with TONE */
static void drn_rings(int cx, int cy, int y1, int big)
{
    static const uint8_t RAMP[DRN_N] = {FL_R_ROSE, FL_R_SEA, FL_R_ORCHID, FL_R_FIRE};
    int k, i, e;
    for (k = 0; k < DRN_N; k++)
        for (e = 0; e < 2; e++) {                /* (a blow throws a second ring off the first) */
            int lv = dru.lvl[k], n = 44 + 16 * k + (big ? 20 : 0), out = e ? (255 - dru.kick) / 6 : 0;
            int r0 = (16 + 10 * k + lv / 22) * (big ? 3 : 2) / 2 + dru.kick / 40 + out;
            int deep = 1 + dru.v[DV_TONE] * 7 / 100 + dru.v[DV_MOTION] / 40, col = dru.v[DV_COLOR] % DRN_NCOLOR;
            int lobes = 3 + drn_note(k) % 5, rot = (int)(dru.vt / (260u + 60u * (uint32_t)k) & 1023u);
            if (lv < 8 || (e && dru.kick < 40))
                continue;
            if (k & 1)
                rot = 1024 - rot;
            for (i = 0; i < n; i++) {
                int th = i * 1024 / n + rot;
                int r = r0 + ((fl_fsin((i * 1024 / n * lobes + (int)(dru.vt / 40u & 1023u)) & 1023) * deep) >> 14);
                int x = cx + ((fl_fcos(th & 1023) * r / 4 * 5) >> 14), y = cy + ((fl_fsin(th & 1023) * r) >> 14);
                int shade = lv > 190 ? 0 : lv > 90 ? 1 : 2;
                if (y < drf.y0 || y > y1 - 2)
                    continue;
                shade += (i & 3 ? 1 : 0) + e;
                fb_rect(x & ~1, y & ~1, 2, 2, col ? DRN_BAND[col][1 + (k * 2 + shade) % 7] : FL_C(RAMP[k], shade > 3 ? 3 : shade));
            }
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
static void drn_picture(int y0, int h)           /* h lines from y0 */
{
    int e = drn_energy(), look = dru.v[DV_LOOK] % DRN_NLOOK, t = (int)(dru.vt >> 6 & 0xFFFFFu), kick = dru.kick, cy;
    uint8_t was = flo.backdrop;
    if (look == DL_AUTO)                         /* (another every so often, sooner with SPEED) */
        look = (int)(dru.vt / 1400000u % DL_AUTO);
    if (look != dru.look) {
        dru.look = (uint8_t)look;
        dru.fade = 0;
    }
    if (drn.pamt)                                /* (PULSE beats in the picture too) */
        kick = clampi(kick + (int)((255u - (drn.pp >> 24)) * 2u / 3u), 0, 255);
    drf.y0 = y0;
    drf.h = h / 2;
    drf.band = DRN_BAND[dru.v[DV_COLOR] % DRN_NCOLOR];
    dru.fade = (uint8_t)clampi(dru.fade + (int)(cu.frame_dt > 100u ? 100u : cu.frame_dt) / 4 + 1, 0, 255);
    e = e < 200 ? e : 255;
    drf.lit = (e < dru.fade ? e : dru.fade) / 15;
    if (look == DL_RINGS || e < 15) {
        flora_render(&flo, &fl_cv);
        fb_rect(0, y0, FB_W, h, FL_BG);
        draw_plant(y0 + h - 2 * FLH);
        cy = y0 + h - 64;
        if (h > 2 * FLH)
            cy = y0 + h / 2 + 16;
        drn_rings(120, cy, y0 + h, h > 2 * FLH);
    } else {
        flo.backdrop = FL_BD_NONE;
        flora_render(&flo, &fl_cv);
        flo.backdrop = was;
        drn_field(look, t, kick);
        drn_front();
        cy = y0 + h / 2;
    }
    drn_stars(120, cy, y0 + h);
}
/* playing and left alone: the whole screen (VIEW Full); the first touch brings the keys and the knobs back */
static int drn_full(void)
{
    return cu.scr == SCR_DRONE && dru.on && !dru.v[DV_VIEW] && !dru.help && !cu.pop && !cu.upd_left && cu.idle_ms > DRN_FULL_MS;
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
static void drn_help(void)                       /* GLO, as on the SEQUENCER */
{
    static const char *const L[] = {"[PLAY] start, stop", "keys: a note in or out", "[PRESETS] scenes",
                                    "[SELECT] more knobs", "[ALGO] Bloom, Tide, Echo", "[REC] surprise me",
                                    "[HOME] play over it", "[OCT-] with [OCT+]: all stops", "[GLO] close", 0};
    int i, n = 0;
    while (L[n])
        n++;
    draw_panel(10, Y_VIEW + 3, 220, 8 + n * 14);
    for (i = 0; i < n; i++)
        draw_chip_text(18, Y_VIEW + 7 + i * 14, L[i], FL_INK);
}
static void drn_label(int x, int y, const char *t, uint8_t c)    /* on a dark tag: over the bright pictures too */
{
    fb_rbox(x - 4, y - 2, fb_text_w(&CF_FONT_UI, t, 1) + 7, 14, 2, FL_BG);
    fb_text(&CF_FONT_UI, x, y, t, c, 1);
}
static void draw_drone(void)
{
    int k, i;
    char b[20];
    cf_spell_t sp;
    drn_spell(&sp);
    drn_picture(Y_VIEW, H_VIEW);
    b[0] = 0;
    for (k = 0; k < DRN_N; k++)                  /* the notes' names, low to high */
        for (i = 0; i < DRN_N; i++) {
            int j, under = 0;
            for (j = 0; j < DRN_N; j++)
                under += dru.note[j] && (dru.note[j] < dru.note[i] || (dru.note[j] == dru.note[i] && j < i));
            if (dru.note[i] && under == k) {
                char nm[4];
                cf_pc_name(drn_note(i) % 12, &sp, nm);
                if (b[0])
                    str_cpy(b + str_len(b), " ", 2);
                str_cpy(b + str_len(b), nm, 4);
            }
        }
    if (b[0])
        drn_label(6, Y_VIEW + 4, b, FL_INK);
    {
        const char *t = DRN_PAGE[dru.page];
        drn_label(234 - fb_text_w(&CF_FONT_UI, t, 1), Y_VIEW + 4, t, FL_INK2);
    }
    if (dru.oct) {
        str_cpy(b, "OCT +0", 8);
        b[4] = dru.oct < 0 ? '-' : '+';
        b[5] = (char)('0' + (dru.oct < 0 ? -dru.oct : dru.oct));
        drn_label(234 - fb_text_w(&CF_FONT_UI, b, 1), Y_VIEW + 19, b, C_ACC(1));
    }
    if (!dru.on)
        draw_chip_text_c(Y_VIEW + H_VIEW - 18, "[PLAY] or a key starts it", FL_INK2);
    {
        static const char *const H[2] = {"SELECT", "page"};
        draw_hints(H, 1);
    }
    if (dru.help)
        drn_help();
}
