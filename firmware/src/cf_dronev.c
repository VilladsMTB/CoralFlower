/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the DRONE's picture (cf_drone.c has the rest of it), drawn from what sounds: the notes shape
 * it, their loudness lights it, sparks, strokes and beats kick it, and the longer it rings the more flowers grow round it
 * (GARDEN). On its own because every pixel goes through it: built for speed, where the drone's main loop is built
 * for size (tools/size_fns.py). Included in cf_ui.c after cf_drone.c. */

/* Every look but Rings is a field of the canvas's 2 x 2 pixels, 120 wide and H high from the line y0, in bands of
 * colour: most of it stands still between two frames, only the bands' edges move, which the panel's slow link likes
 * (cf_fb.c). The plant grows in front of it with a dark rim. */
static const uint8_t DRN_DITHER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static struct { int y0, h, lit, cx, cy, mid, side, near; const uint8_t *band; } drf;   /* cx, cy: the flower's head, what all goes
                                                  * round; mid: the line between the rings' further and nearer half; side: drn_round;
                                                  * near: how far the garden before it all has gone to the side (flora_bd.c) */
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
    if ((y >= drf.mid) == drf.side)
        drf_dot(x, y, c);
}
static void drn_night(int n)                     /* nothing but the night, n stars in it: behind Ridges, Galaxy */
{
    int i, k, x, y;
    for (y = 0; y < drf.h; y++)
        for (x = 0; x < FLW; x++)
            drf_put(x, y, FL_BG);
    for (i = 0; i < n; i++) {
        uint32_t h;
        int lit = fl_star(&flo, i, &x, &y, &h);
        y += drf.h - FLH;
        for (k = i & 1 ? -1 : fl_rays(lit) - 1; k >= 0; k--)
            drf_dot(x + FL_RAY[k][0], y + FL_RAY[k][1], FL_C(FL_R_SAND, FL_RAY[k][2]));
        drf_dot(x, y, FL_C(FL_R_SAND, lit > 2 ? 0 : 3 - lit));
    }
}
static void drn_field(int look, int t, int kick)
{
    const uint8_t *band = drf.band;
    int H = drf.h, cx = FLW / 2, cy = drf.cy, x, y, k, f[DRN_N];
    uint32_t run = cu.now - dru.wlast;           /* (the last blow's light goes out over the lines of Ridges and Petals) */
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
        drn_night(50);
        for (j = 0; j < n; j++) {
            int base = H * (j + 3) / (n + 2), was = -1, loud = dru.lvl[j & 3] + kick, lit = (uint32_t)(j - n) + run / 50u < 2u;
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
                    drf_dot(x, y, band[lit ? 4 : 1 + ((h >> 2) + (j >> 2)) % 7]);
                was = top;
            }
        }
        break;
    }
    case DL_GALAXY: {
        int i, wide = H > 80 ? 70 : 48, r0 = 5 + (kick >> 5);
        drn_night(50);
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
                int hi = ax > ay ? ax : ay, lo = ax > ay ? ay : ax, r = hi - (hi >> 3) + (lo >> 1), a, big = H > 80 ? 13 : 8;
                uint8_t c;
                r = r > hi ? r : hi;             /* (as good as round) */
                c = ((r - (t >> 3)) & 15) < 2 ? band[(uint32_t)r + 10u - run / 9u < 14u ? 4 : 7] : FL_BG;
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
/* Rings: the plant in its own scene, and round its head a rosette drawn in light, a ring of petals for every note, one
 * outside the other. They are one figure: the same petals, as many as the lowest note gives it, those of an outer ring a
 * little later than the inner one's, so it winds itself up and out again and no line crosses another, however wild it
 * gets. A note's loudness opens its ring out of the one inside it, TONE, MOTION and the music make the petals deeper; a
 * paler line lies between two rings, a light runs on each. It lies round the flower as Saturn's rings do, seen a little
 * from above: the further half, smaller and darker, goes behind the flower, the nearer one before its stem. It nods, it
 * leans to where one looks from, and with BREATH it swells and opens as the drone breathes in. In the same plane lie the
 * rings that blows send off from its rim, rounder, darker and thinner until they are off the screen. Every chord hands the
 * colours one on, from the middle outwards */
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
static uint8_t drn_hue(int k, int shade)         /* ring k's colour, 0 light .. 3 dark: one beside the last one's */
{
    static const uint8_t WHEEL[8] = {FL_R_ROSE, FL_R_ORCHID, FL_R_SEA, FL_R_ORCHID, FL_R_ROSE, FL_R_PEACH, FL_R_FIRE, FL_R_PEACH};
    int col = dru.v[DV_COLOR] % DRN_NCOLOR, h = cu.now - dru.hat > (uint32_t)k * 250u ? dru.hue : dru.hue0;
    shade = clampi(shade, 0, 3);
    return !col ? (uint8_t)FL_C(WHEEL[(k + h) & 7], shade) : drf.band[col == DRN_RAINBOW ? (k * 2 + shade + h) & 7 : k < 2 ? 4 - shade : 4 + shade];
}
/* the figure as it is in this picture: the radii, 1/16 pixels, 0 what the first ring opens from; how deep the petals are,
 * 256ths of the radius, and how pointed between them; how many, where they are, how much later from ring to ring; the plane
 * it lies in: how flat, 256 not at all, which way it leans, and how high its further half is for the nearer one's 256 */
static struct { int r[DRN_N + 1], rim, amp, edge, lobes, ph, late, wide, sq, pc, ps, back; } drs;   /* (rim: the last ring that sounds) */
typedef struct { int r, amp, ph, part, thin; } drn_ring_t;   /* one line of it; part of 256 drawn; so much thinner a pixel back */
static drn_ring_t drn_line(int r, int ph)        /* the figure's line of that radius */
{
    drn_ring_t g = {r, drs.amp, ph, 256, 0};
    return g;
}
static void drn_plane(int sq, int a, int back)
{
    drs.sq = sq;
    drs.pc = fl_fcos(a);
    drs.ps = fl_fsin(a);
    drs.back = back;
}
static void drn_tilt(int t)                      /* the rosette's own plane; the land goes along (cf_ui.c cf_look_from) */
{
    int sq = drs.wide * 8 / 5, breath = (brt.lung - 110) * dru.v[DV_BREATH] / 500;   /* (the same oval beside the knobs) */
    drn_plane(clampi(sq + ((fl_fsin(t / 11) * 12) >> 14) + breath, sq * 13 / 16, 256), flo.pan / 9, 214);
}
static void drn_figure(int t)
{
    int heat = drn_heat(), s = 32 + (drf.h - FLH) * 11 / 50, k, r = 92 + heat / 8 + dru.kick / 6, open[DRN_N], all = 0;
    int big = (128 + dru.show / 2) * (256 + (brt.lung - 110) * dru.v[DV_BREATH] / 280) / 256, low = drn_lowest();
    int petals = low >= 0 ? 5 + (drn_note(low) + 120) % 4 : dru.petals ? dru.petals : 5;
    int step = (int)(cu.frame_dt > 100u ? 100u : cu.frame_dt);
    if (!dru.petals)
        dru.petals = (uint8_t)petals;
    if (dru.petals != petals) {                  /* (a new chord: they fold up, and out again as many as it has) */
        dru.fold = (uint8_t)(dru.fold > step / 2 ? dru.fold - step / 2 : 0);
        dru.petals = (uint8_t)(dru.fold ? dru.petals : petals);
    } else
        dru.fold = (uint8_t)clampi(dru.fold + step / 4 + 1, 0, 255);
    for (k = drs.rim = 0; k < DRN_N; k++) {
        all += open[k] = clampi(dru.lvl[k], 0, 128);
        drs.rim = dru.lvl[k] >= 8 ? k : drs.rim;
    }
    all = all < 384 ? 384 : all;                 /* (a fourth note's ring: the others make room for it) */
    for (k = 0; k <= DRN_N; k++) {
        drs.r[k] = ((r * s) >> 5) * big >> 8;
        r += k < DRN_N ? (118 + 10 * k + dru.kick / 16) * open[k] * 3 / all : 0;
    }
    drs.wide = 80 + (FLW - drf.h) * 2 / 5;       /* (it fills the picture from side to side, beside the knobs too) */
    drs.amp = (20 + dru.v[DV_TONE] / 5 + dru.v[DV_MOTION] / 6 + heat / 6 + dru.kick / 12) * 4 / dru.petals;   /* (more: shallower) */
    drs.late = (fl_fsin(t / 12) * clampi(5600 / drs.amp, 40, 150)) >> 14;
    drs.amp = drs.amp * dru.fold / 255;
    drs.edge = 90 + heat / 2;
    drs.lobes = dru.petals;
    drs.ph = t / 2;
    drn_tilt(t);
}
static int drn_ring_r(const drn_ring_t *g, int a)    /* its radius so far into a petal, 1024 one */
{
    int x = (a + g->ph) & 1023, wave = -fl_fcos(x), petal = 2 * fl_fsin(x >> 1) - 17000;
    return g->r + ((((g->r * ((wave + (((petal - wave) * drs.edge) >> 8)) >> 6)) >> 8) * g->amp) >> 8);
}
static void drn_ring_xy(int a, int r, int *x, int *y)    /* .. and where that is */
{
    int u = (fl_fcos(a) * r) >> 14, v = (((fl_fsin(a) * r) >> 14) * drs.sq) >> 8, h = (u * drs.ps + v * drs.pc) >> 14;
    *x = drf.cx + ((((u * drs.pc - v * drs.ps) >> 14) * drs.wide + 512) >> 10);
    *y = drf.mid + (((h < 0 ? (h * drs.back) >> 8 : h) + 8) >> 4);
}
static void drn_piece(int x, int y, int x1, int y1, uint8_t c, int keep)   /* a straight one, but for its last pixel; the
                                                  * half of it that is drawn now, as drf_orb; keep of 16 drawn: in
                                                  * stitches of a length, whichever way it goes */
{
    static const uint8_t STITCH[8] = {0, 2, 8, 10, 4, 6, 12, 14};
    int dx = x1 - x, dy = y1 - y, sx = 1, sy = 1, ex = 0, ey = 0, m, n;
    if (dx < 0)
        dx = -dx, sx = -1;
    if (dy < 0)
        dy = -dy, sy = -1;
    m = keep < 1 ? 0 : dx > dy ? dx : dy ? dy : 1;
    for (n = m; n; n--) {
        if ((y >= drf.mid) == drf.side && (unsigned)x < FLW && (unsigned)y < (unsigned)drf.h &&
            (keep > 15 || STITCH[(x + 2 * y) & 7] < keep)) {
            fb_pair_t *p = (fb_pair_t *)(fb + (drf.y0 + 2 * y) * FB_W) + x;
            p[0] = p[FB_W / 2] = (uint16_t)(c | c << 8);
        }
        if ((ex += dx) >= m)
            ex -= m, x += sx;
        if ((ey += dy) >= m)
            ey -= m, y += sy;
    }
}
static void drn_ring(const drn_ring_t *g, uint8_t c, int keep)   /* keep of its 16 parts drawn */
{
    enum { PER = 12 };
    int n = drs.lobes * PER, i, j, x0, y0, x1, y1;
    int16_t r[PER];                              /* (its petals are all alike: one worked out for them all) */
    keep = keep * (dru.show + 1) >> 8;           /* (coming, or going) */
    if (keep < 1)
        return;
    for (i = 0; i < PER; i++)
        r[i] = (int16_t)drn_ring_r(g, i * 1024 / PER);
    drn_ring_xy(0, r[0], &x0, &y0);
    for (i = j = 1; i <= n * g->part / 256; i++, j++, x0 = x1, y0 = y1) {
        j = j < PER ? j : 0;
        drn_ring_xy(i * 1024 / n, r[j], &x1, &y1);
        if ((y0 >= drf.mid) != (y1 >= drf.mid) || (y0 >= drf.mid) == drf.side)   /* (not all of it on the other side) */
            drn_piece(x0, y0, x1, y1, c, keep - (y0 < drf.mid ? (drf.mid - y0) * g->thin : 0));
    }
}
static int drn_wave_at(int i, drn_ring_t *g)     /* a ring on its way, the figure goes on in it: how far, 0 .. 256; < 0 none there */
{
    int rim = drs.r[DRN_N], end = (84 + (drf.h - FLH) * 56 / 50) * 16, f;
    uint32_t age = (dru.wt - dru.wv[i].t) / 78u;
    *g = drn_line(rim + (age > 4000u ? 4000 : (int)age) - 160, drs.ph + drs.late * (drs.rim + 1));
    if (g->r > end)                              /* (gone out of the picture, not out of sight) */
        dru.wv[i].on = 0;
    if (!dru.wv[i].on || g->r < rim)             /* (it leaves when the light has got there) */
        return -1;
    f = (g->r - rim) * 256 / (end - rim);
    g->amp = drs.amp * (256 - f) >> 8;
    return f;
}
static void drn_waves_out(void)
{
    int i, f, lit;
    drn_ring_t g;
    for (i = 0; i < DRN_NWAVE; i++)
        if ((f = drn_wave_at(i, &g)) >= 0) {     /* (before the flower: thinner; from a third of its way on it fades, and it is gone
                                                  * before it ends) */
            lit = (uint16_t)((cu.now >> 4) - dru.wv[i].lit) < 16u;
            drn_ring(&g, drn_hue(drs.rim, 1 + f / 85 - lit), (f < 80 ? 16 : 16 - (f - 80) * 16 / 165) * (4 - drf.side) / 4);
        }
}
static void drn_rings(void)
{
    int k, i;
    for (k = DRN_N - 1; k >= 0; k--) {
        int lv = dru.lvl[k], room = drs.r[k + 1] - drs.r[k], lit = dru.kick + 30 * k;   /* (a blow's light, out through them) */
        if (lv < 8)
            continue;
        for (i = 1; i >= 0; i--) {               /* (the paler one first) */
            drn_ring_t g = drn_line(drs.r[k + 1] - room * i / 2, drs.ph + drs.late * (2 * k + 2 - i) / 2);
            g.thin = 2 * i;                      /* (it is lost to sight on its way back, and where there is no room for it) */
            drn_ring(&g, drn_hue(k, (i ? 2 : (k || lv < 150) && (lit < 195 || lit > 255)) + !drf.side),
                     i ? clampi((room * drs.sq >> 8) - 32, 0, 16) : 16);
        }
    }
}
static void drn_moons(int t)                     /* the lights on the rings, one each */
{
    int k, j;
    for (k = 0; k < DRN_N; k++) {
        drn_ring_t g = drn_line(drs.r[k + 1], drs.ph + drs.late * (k + 1));
        int a = t / (3 + k) + k * 400, x, y, big;
        if (dru.lvl[k] < 8 || dru.show < 160)
            continue;
        for (j = 5; j >= 0; j--) {               /* (what it leaves behind, then itself) */
            int b = a - j * 14;
            drn_ring_xy(b, drn_ring_r(&g, b * drs.lobes), &x, &y);
            if (j)
                drf_orb(x, y, drn_hue(k, j / 2));
        }
        big = y >= drf.mid ? 2 : 1;              /* (nearer: bigger) */
        for (j = -big; j <= big; j++) {
            drf_orb(x + j, y, drn_hue(k, j * j > 1));
            drf_orb(x, y + j, drn_hue(k, j * j > 1));
        }
        drf_orb(x, y, FL_INK);
    }
}
/* ---- GARDEN: what grows round the drone's picture while it rings, in the plant's own colours: blades and small flowers
 * on the ground, vines up both sides, along the ground and hanging in from the top, leaves on them and flowers opening
 * one after the other, breathing with the notes; petals drift down, and when it is all there, butterflies. It stands
 * behind the rings, a shade darker than they are, until a light gets to it. It lives on the music: more of it, bigger,
 * more wind and warmer colours the more goes on; every blow sends a light up the vines, every chord new colours after
 * it. Nothing of it is kept: every part's place comes out of its number, how far it has come out of dru.grow */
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
static void gdn_flower(int cx, int cy, int R, int np, int rot, int ramp, int dim)   /* R: its radius, 1/16 pixels */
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
                drf_dot(cx + x, cy + y, R >= 40 && r < 20 ? FL_C(eye, (r >= 14) + dim) : FL_C(ramp, (w < 9000 ? 2 : q >= 512) + dim));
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
            drf_dot(flat ? px : px + j, flat ? py + j : py, FL_C(FL_R_LIME, j < 0 ? 2 : 3));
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
    *px = (v & 1 ? FLW - 1 - x : x) + drf.near;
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
        x = (i * 47 + (int)(h & 3u)) % FLW + drf.near;
        for (j = 0; j < tall; j++)
            drf_dot(x + bend * j / 6, H - 1 - j, FL_C(h >> 7 & 1u ? FL_R_LIME : FL_R_JADE, j > tall - 3 ? 2 : 3));
        if ((h & 1u) && tall > 4) {
            int r = gdn_ramp(h >> 3, 0);
            x += bend * tall / 6;
            y = H - 1 - tall;
            drf_dot(x - 1, y, FL_C(r, 2));
            drf_dot(x + 1, y, FL_C(r, 2));
            drf_dot(x, y - 1, FL_C(r, 1));
            drf_dot(x, y + 1, FL_C(r, 3));
            drf_dot(x, y, r == FL_R_FIRE ? FL_C(FL_R_COPPER, 1) : FL_C(FL_R_FIRE, 1));
        }
    }
    for (i = 0; i < g * (5 + warm / 10) / 1000; i++) {   /* petals on the air */
        uint32_t h = fl_hash32((uint32_t)i * 7907u + 29u), per = 900u + h % 700u, at = ((uint32_t)t + (h >> 12)) % per;
        uint32_t n = ((uint32_t)t + (h >> 12)) / per;
        x = (int)(fl_hash32(h + n * 71u) % 140u) - 20 + (int)(at * 24u / per) + ((fl_fsin((int)at * 3) * 4) >> 14);
        y = (int)(at * (uint32_t)(H + 6) / per) - 4;
        k = gdn_ramp(h >> 5, 0);
        drf_dot(x, y, FL_C(k, 1));
        drf_dot(x + 1, y, FL_C(k, 2));
        if (i & 1)
            drf_dot(x, y + 1, FL_C(k, 2));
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
            drf_dot(x, y, FL_C(FL_R_LIME, s > 170 ? 2 : 3));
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
            int vo = (v + k) & 3, size = (k % 3 ? 62 : 104) + (int)(q & 15u), lit;
            s = k * 42 - 6 + (int)(q >> 20 & 7u);
            if (s > end - 3)
                break;
            gdn_vine(v, s, t, &x, &y);
            lit = s < run && s > run - 60;
            size = ((size * clampi((end - s) * 7, 20, 256)) >> 8) * (190 + heat / 3) / 256 + dru.lvl[vo] / 20 +
                   (lit ? 14 + heat / 12 : 0);   /* (it opens as the light goes by, and shines) */
            gdn_flower(x + (int)(q >> 5 & 3u) - 1, y + (int)(q >> 8 & 3u) - 1, size, PETALS[q >> 11 & 3u],
                       (int)(q >> 4 & 1023u) + (fl_fsin((t >> 1) + (int)(q & 1023u)) >> 9),
                       k & 1 && dru.note[vo] ? fl_plant_ramp((unsigned)(drn_note(vo) + 120)) : gdn_ramp(q, s),
                       lit ? 0 : 1 + ((int)(q >> 14 & 127u) > heat));   /* (in the dark; one after the other comes forward) */
        }
    }
}
static void drn_flies(int t)                     /* .. and before it all */
{
    int g = (int)(dru.grow / 64u) * dru.show / 255, H = drf.h, warm = dru.warm >> 8, i, j, x, y;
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
    if (look == DL_RINGS || look == DL_GALAXY)   /* (the others have enough lines of their own) */
        drn_waves_out();
    if (look == DL_RINGS)
        drn_rings();
    drn_moons(t);
    if (held) {                                  /* HOME held on HOME: a ring closes round it, and the DRONE is there */
        drn_ring_t g = {320, 20, t * 2, held, 0};
        int show = dru.show;
        dru.show = 255;
        drn_plane(256, -256, 256);
        drn_ring(&g, C_ACC(0), 16);
        g.r = 288;
        drn_ring(&g, C_ACC(2), 16);
        dru.show = (uint8_t)show;
        drn_tilt(t);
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
    drf.mid = drf.cy + 5 + (drf.h - FLH) / 50;
    drf.near = -flo.pan * 3 / 256;
    if (e < 16) {                                /* the evening behind what is not there (yet): the sky over the land, if there is room, .. */
        flc_t sky = fl_cv;
        fl_bg.high = fl_bg.top = sky.h = (int16_t)(drf.h - FLH);
        if (sky.h > 0) {
            fl_backdrop(&flo, &sky);
            fb_blit2x(y0, fl_px, sky.h);
        }
        fl_bg.top = 0;                           /* .. and the land */
        fl_backdrop(&flo, &fl_cv);
        draw_plant(y0 + h - 2 * FLH);
        fl_bg.high = 0;
    }
    if (e) {
        drf.lit = e;
        drn_field(look, t, kick);
    }
    drf.lit = 16;
    drn_garden(t);
    drn_figure(t);
    drn_round(look, t, 0);
    flo.backdrop = FL_BD_NONE;
    flora_render(&flo, &fl_cv);
    flo.backdrop = was;
    drn_front(up);
    drn_round(look, t, 1);
    if (dru.show > 128)
        drn_stars(2 * drf.cx, y0 + 2 * drf.cy, y0 + h);
    drn_flies(t);
    ngt_guest(y0 + h);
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
