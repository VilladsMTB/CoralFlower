/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the DRONE, a player that keeps itself going (HOME held on HOME opens it).
 *
 * Up to four notes ring for as long as you like: a key adds one or takes it away, SELECT sets a harmony over the lowest
 * and PRESETS the sound. By itself it breathes (MOTION), changes a note now and then and lets high sparks fall out of
 * the harmony (WANDER). It rings on under the other screens, so there is something to play over; its own voices
 * (cf_fx.c drn_mix) take none from the parts, and the effects, with BLOOM, TIDE and ECHO, are on it as on the rest.
 * The audio side only follows the pitches, levels and brightnesses set here once a frame.
 * Not kept over a power-off. Included by cf_ui.c. */

#define DRN_LOW 29                               /* the leftmost key's note, F1 */
#define DRN_NTYPE 4
#define DRN_NHARM 12
#define DRN_NSEEN 10                             /* sparks on the screen */
typedef struct { const char *name; uint8_t dark[DRN_NHARM], bright[DRN_NHARM]; } drn_type_t;
static const drn_type_t DRN_TYPE[DRN_NTYPE] = {   /* the harmonics' levels with TONE at its left and at its right */
    {"Velvet", {100, 30, 8}, {100, 60, 40, 25, 18, 12, 8, 6, 4, 3, 2, 2}},
    {"Choir", {100, 50, 12, 20}, {80, 55, 30, 60, 70, 35, 15, 8, 10, 14, 8, 4}},
    {"Glass", {100, 0, 0, 25}, {90, 0, 30, 60, 0, 0, 45, 0, 0, 25, 0, 30}},
    {"Storm", {100, 70, 50, 30}, {100, 90, 80, 70, 60, 55, 50, 45, 40, 35, 30, 25}},
};
#define DRN_NMOOD 7
static const struct { const char *name; uint8_t iv[DRN_N]; } DRN_MOOD[DRN_NMOOD] = {   /* over the lowest note; 0 ends */
    {"Fifth", {0, 7, 12, 0}}, {"Minor", {0, 7, 15, 22}}, {"Major", {0, 7, 16, 23}}, {"Open", {0, 7, 14, 17}},
    {"Dream", {0, 7, 14, 16}}, {"Octaves", {0, 12, 24, 0}}, {"Single", {0, 0, 0, 0}},
};
static struct {
    uint8_t ready, on, type, morph, tone, motion, wander, level, mood;
    int8_t oct;
    uint8_t note[DRN_N];                         /* before OCT; 0 none */
    int8_t off[DRN_N];                           /* where WANDER has moved it */
    uint8_t lvl[DRN_N];                          /* how loud it is now, for the picture */
    uint8_t last;                                /* the voice given last: the next one in a full harmony takes over */
    uint8_t nsp, serial;                         /* sparks so far; the harmony's changes (the plant follows) */
    uint32_t next, rng, ph;                      /* the next thing it does by itself; its slow clock, MOTION its speed */
    struct { uint32_t t; uint16_t ang; } sp[DRN_NSEEN];
} dru __attribute__((section(".pool")));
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
    m = clampi(m, 12, 100);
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
    const drn_type_t *t = &DRN_TYPE[dru.type % DRN_NTYPE];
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

/* what WANDER may play: the harmony's own notes, and the scale's (HOME's KEY and SCALE) when the lowest note is in it;
 * else the second and the fifth over it */
static int drn_fits(int m)
{
    int low = drn_lowest(), k, t = cs.chord.tonic;
    uint32_t mask = CF_SCALES[cs.chord.scale % CF_NSCALES].mask;
    if (low < 0)
        return 0;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] && dru.note[k] % 12 == m % 12)
            return 1;
    if (ui_quantize() != CF_Q_OFF && (mask >> ((dru.note[low] + 12 - t) % 12) & 1u))
        return (int)(mask >> ((m + 12 - t) % 12) & 1u);
    k = (m + 120 - dru.note[low]) % 12;
    return k == 2 || k == 7;
}
static void drn_spark(void)
{
    int low = drn_lowest(), m, i;
    uint32_t s = dru.nsp % DRN_NSPARK;
    if (low < 0)
        return;
    m = dru.note[low] + 24 + (int)drn_rand(25);
    for (i = 0; i < 12 && !drn_fits(m); i++)
        m++;
    drn.s[s].inc = drn_inc(m + 12 * dru.oct);
    drn.s[s].vel = (uint16_t)(dru.level * (30u + drn_rand(35)));
    drn.s[s].go = 1;
    dru.sp[dru.nsp % DRN_NSEEN].t = cu.now ? cu.now : 1u;
    dru.sp[dru.nsp % DRN_NSEEN].ang = (uint16_t)drn_rand(1024);
    dru.nsp++;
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
            int m = dru.note[k] + dir * d, free = drn_fits(m);
            for (j = 0; j < DRN_N; j++)
                free &= !dru.note[j] || dru.note[j] + dru.off[j] != m;
            if (free)
                dru.off[k] = (int8_t)(dir * d);
        }
    dru.serial++;
}

static void drn_tick(void)                       /* once a frame, on every screen */
{
    static const uint8_t EVEN[DRN_N + 1] = {0, 100, 80, 68, 60};   /* (more notes: each a little softer) */
    static const uint16_t SLOW[DRN_N] = {700, 910, 1130, 1420};
    int k, n;
    if (!dru.ready) {
        dru.ready = 1;
        dru.tone = 35, dru.motion = 45, dru.wander = 40, dru.level = 70;
        dru.rng = 2463534242u;
        dru.morph = 1;
    }
    drn_waves();
    n = drn_count();
    if (!n)
        dru.on = 0;
    dru.ph += (cu.frame_dt > 200u ? 200u : cu.frame_dt) * (20u + dru.motion);
    for (k = 0; k < DRN_N; k++) {
        int a = fl_fsin((int32_t)((dru.ph / SLOW[k] + (uint32_t)k * 256u) & 1023u));
        int b = fl_fsin((int32_t)((dru.ph / SLOW[3 - k] * 3u / 2u + (uint32_t)k * 170u) & 1023u));
        int deep = dru.motion / 2, amp = 100 - deep / 2 + ((a * deep / 2) >> 14);
        int live = dru.on && dru.note[k], to = live ? amp * 255 / 100 : 0;
        drn.v[k].gain = live ? 180 * dru.level * EVEN[n] / 100 * amp / 100 : 0;
        drn.v[k].bright = clampi(dru.tone * 256 / 100 + ((b * dru.motion * 60 / 100) >> 14), 0, 256);
        if (dru.note[k]) {
            uint32_t inc = drn_inc(dru.note[k] + dru.off[k] + 12 * dru.oct);
            uint32_t d = inc / 1731u * (2u + dru.motion / 8u) / 2u;   /* (a cent is a 1731st: up to 7 either way) */
            drn.v[k].inc[0] = (int32_t)(inc - d);
            drn.v[k].inc[1] = (int32_t)(inc + d);
        }
        dru.lvl[k] = (uint8_t)(to > dru.lvl[k] ? dru.lvl[k] + (to - dru.lvl[k] + 7) / 8 : dru.lvl[k] - (dru.lvl[k] - to + 7) / 8);
    }
    if (!dru.on || (int32_t)(cu.now - dru.next) < 0)
        return;
    if (!dru.wander) {
        dru.next = cu.now + 500u;
        return;
    }
    if (n < 2 || drn_rand(100) < 65u)
        drn_spark();
    else
        drn_move();
    dru.next = cu.now + (dru.wander > 50 && !drn_rand(3) ? 220u :   /* (now and then two or three in a row) */
                         (24000u - dru.wander * 210u) * (60u + drn_rand(80)) / 100u);
}

/* ------------------------------------------------------- the controls --- */
static void drn_start(void)
{
    if (!dru.on)
        dru.next = cu.now + 2000u;
    dru.on = 1;
}
static void drn_harmony(void)                    /* the harmony picked, over the lowest note, else over HOME's KEY */
{
    int low = drn_lowest(), k, root = low >= 0 ? dru.note[low] : DRN_LOW + (cs.chord.tonic + 7) % 12;
    for (k = 0; k < DRN_N; k++) {
        int iv = DRN_MOOD[dru.mood % DRN_NMOOD].iv[k];
        dru.note[k] = (uint8_t)(!k || iv ? root + iv : 0);
        dru.off[k] = 0;
    }
    dru.serial++;
}
static void drn_key(int key)                     /* a key: its note joins, or leaves */
{
    int m = DRN_LOW + key, k, at = -1;
    dru.serial++;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] == m) {
            if (dru.on)
                dru.note[k] = 0, dru.off[k] = 0;
            else
                drn_start();
            return;
        }
    for (k = DRN_N - 1; k >= 0; k--)
        if (!dru.note[k])
            at = k;
    if (at < 0)
        at = (dru.last + 1) % DRN_N;
    dru.last = (uint8_t)at;
    dru.note[at] = (uint8_t)m;
    dru.off[at] = 0;
    drn_start();
}
static void drn_play(void)
{
    if (dru.on) {
        dru.on = 0;
        return;
    }
    if (!drn_count())
        drn_harmony();
    drn_start();
}
static void drn_select(int d)
{
    dru.mood = (uint8_t)wrapi(dru.mood + d, DRN_NMOOD);
    drn_harmony();
    drn_start();
    ui_say("Harmony: ", DRN_MOOD[dru.mood].name);
}
static void drn_presets(int d)
{
    dru.type = (uint8_t)wrapi(dru.type + d, DRN_NTYPE);
    dru.morph = 20;
    ui_say("Drone: ", DRN_TYPE[dru.type].name);
}
static uint8_t *drn_knob(int k) { return k == 0 ? &dru.tone : k == 1 ? &dru.motion : k == 2 ? &dru.wander : &dru.level; }
static void drn_knob_turn(int k, int d)
{
    uint8_t *v = drn_knob(k);
    *v = (uint8_t)clampi(*v + d * 4, 0, 100);
    if (k == 2 && dru.next - cu.now > 4000u)     /* (WANDER turned: heard soon) */
        dru.next = cu.now + 1500u;
}
static void drn_knob_info(int k, cf_knob_t *o)
{
    static const char *const NAME[4] = {"TONE", "MOTION", "WANDER", "LEVEL"};
    int v = *drn_knob(k);
    kfmt(o->name, 12, NAME[k]);
    if (v || k == 0)
        kint(o->val, v, 0);
    else
        kfmt(o->val, 14, "Off");
    o->bar = (int16_t)(v * 255 / 100);
}
static int drn_has(int key)
{
    int k;
    for (k = 0; k < DRN_N; k++)
        if (dru.note[k] == DRN_LOW + key)
            return 1;
    return 0;
}

/* ---------------------------------------------------------- the picture --- */
/* the plant grows from the drone's notes, and every note is a ring of light round it: it turns, breathes with its
 * note's loudness and has as many waves as its pitch gives it, deeper with TONE; a spark flies out through them all */
static void draw_drone(void)
{
    static const uint8_t RAMP[DRN_N] = {FL_R_ROSE, FL_R_SEA, FL_R_ORCHID, FL_R_FIRE};
    int k, i, cx = 120, cy = Y_VIEW + 76;
    char b[20];
    flora_render(&flo, &fl_cv);
    draw_plant(Y_VIEW);
    for (k = 0; k < DRN_N; k++) {
        int lv = dru.lvl[k], n = 44 + 16 * k, r0 = 16 + 10 * k + lv / 22, deep = 1 + dru.tone * 5 / 100 + dru.motion / 50;
        int lobes = 3 + (dru.note[k] + dru.off[k]) % 5, rot = (int)(dru.ph / (900u + 180u * (uint32_t)k) & 1023u);
        if (lv < 8)
            continue;
        if (k & 1)
            rot = 1024 - rot;
        for (i = 0; i < n; i++) {
            int th = i * 1024 / n + rot;
            int r = r0 + ((fl_fsin((i * 1024 / n * lobes + (int)(dru.ph / 90u & 1023u)) & 1023) * deep) >> 14);
            int x = cx + ((fl_fcos(th & 1023) * r / 4 * 5) >> 14), y = cy + ((fl_fsin(th & 1023) * r) >> 14);
            int shade = lv > 190 ? 0 : lv > 90 ? 1 : 2;
            if (y < Y_VIEW || y > Y_VIEW + H_VIEW - 2)
                continue;
            fb_rect(x & ~1, y & ~1, 2, 2, FL_C(RAMP[k], shade + (i & 3 ? 1 : 0)));
        }
    }
    for (i = 0; i < DRN_NSEEN; i++) {
        uint32_t age = cu.now - dru.sp[i].t;
        int ang = dru.sp[i].ang & 1023, j;
        if (!dru.sp[i].t || age > 2600u)
            continue;
        for (j = 3; j >= 0; j--) {               /* (its tail first) */
            int r = 10 + (int)age / 26 - j * 5, x, y;
            if (r <= 8)
                continue;
            x = (cx + ((fl_fcos(ang) * r / 4 * 5) >> 14)) & ~1;
            y = (cy + ((fl_fsin(ang) * r) >> 14)) & ~1;
            if (x < 2 || x > 236 || y < Y_VIEW + 2 || y > Y_VIEW + H_VIEW - 6)
                continue;
            if (!j && age < 1700u) {             /* (a star, its middle white) */
                fb_rect(x - 2, y, 6, 2, FL_C(FL_R_FIRE, 0));
                fb_rect(x, y - 2, 2, 6, FL_C(FL_R_FIRE, 0));
                fb_rect(x, y, 2, 2, FL_INK);
            } else
                fb_rect(x, y, 2, 2, FL_C(FL_R_FIRE, clampi(j + (age > 1800u), 0, 3)));
        }
    }
    b[0] = 0;
    for (k = 0; k < DRN_N; k++)                  /* the notes' names, low to high */
        for (i = 0; i < DRN_N; i++) {
            int j, under = 0;
            for (j = 0; j < DRN_N; j++)
                under += dru.note[j] && (dru.note[j] < dru.note[i] || (dru.note[j] == dru.note[i] && j < i));
            if (dru.note[i] && under == k) {
                char nm[4];
                cf_pc_name((dru.note[i] + dru.off[i]) % 12, &cu_spell, nm);
                if (b[0])
                    str_cpy(b + str_len(b), " ", 2);
                str_cpy(b + str_len(b), nm, 4);
            }
        }
    if (b[0])
        draw_chord_name(6, Y_VIEW + 7, b, 0, 1);
    {
        const char *t = DRN_TYPE[dru.type % DRN_NTYPE].name;
        fb_text_halo(&CF_FONT_UI, 234 - fb_text_w(&CF_FONT_UI, t, 1), Y_VIEW + 4, t, FL_INK2, FL_BG, 1);
    }
    if (dru.oct) {
        str_cpy(b, "OCT +0", 8);
        b[4] = dru.oct < 0 ? '-' : '+';
        b[5] = (char)('0' + (dru.oct < 0 ? -dru.oct : dru.oct));
        fb_text_halo(&CF_FONT_UI, 234 - fb_text_w(&CF_FONT_UI, b, 1), Y_VIEW + 18, b, C_ACC(1), FL_BG, 1);
    }
    if (!dru.on)
        draw_chip_text_c(Y_VIEW + H_VIEW - 18, "[PLAY] or a key starts it", FL_INK2);
    {
        static const char *const H[2] = {"SELECT", "harmony"};
        draw_hints(H, 1);
    }
}
