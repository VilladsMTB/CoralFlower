/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower, Custom Edition: the landscapes behind the plant. Included by flora.c.
 *
 * All of them are painted with one gradient, the theme's own evening: eleven tones from the dark overhead to the last light
 * at the horizon (FL_SKY), dithered between. First the sky, then three ridges one before the other: a far range, the hills
 * with their pines, the ground. Each is darkest at its crest and gets lighter further down: the mist that lies there.
 * Everything is a function of f->t and a part's number, so there is no state to keep. Small things move, slowly, the rest
 * stays put (only the panel's tiles that changed are sent).
 *
 * A landscape is FL_BH rows high, its ground at the bottom. FL_UP more rows of sky belong to it, for a picture that is
 * higher (the DRONE's, on the whole screen): the same functions paint them, on a canvas of their own that begins fl_bg.top
 * rows over the landscape, and what falls, falls through both.
 *
 * It has depth: one looks at the plant from a little to one side (f->pan), or from higher up (f->rise), and what is far
 * off goes along, the stars the most, the hills the least, the ground the plant stands on not at all. */

static const uint8_t fl_bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static const uint8_t FL_SKY[11] = {FL_BG, FL_M0, FL_L0, FL_M1, FL_L1, FL_M2, FL_L2, FL_M3, FL_L3, FL_M4, FL_L4};
static const uint8_t FL_LIE[4] = {FL_C(FL_R_SAGE, 3), FL_C(FL_R_SAGE, 2), FL_C(FL_R_SAGE, 1), FL_C(FL_R_SAGE, 0)};   /* (snow, in
                                                  * the shade to lit) */

#define FL_BW 120                /* (the largest picture they are painted in) */
#define FL_BH 70
#define FL_UP 50                 /* (the sky over it) */
#define FL_FALL(n) ((n) * (FL_BH + FL_UP) / FL_BH)   /* (so many that fall, or so long a fall, through all of it) */
static struct {
    uint8_t ridge[3][FL_BW];     /* the row each one begins at; ridge[0] | 128: this side of the mountain is lit */
    int16_t sky[FL_BH];          /* the tone of the canvas's rows */
    int16_t high, top;           /* rows of sky over the landscape: in the whole picture; on this canvas */
    int16_t pan, rise;           /* f's */
} fl_bg __attribute__((section(".pool")));
static int fl_aside(int far) { return (fl_bg.pan * far + 128) >> 8; }   /* how far what is so far off has gone to the side, */
static int fl_aloft(int far) { return (fl_bg.rise * far + 128) >> 8; }  /* .. or up, in pixels */

/* how each is lit: the tone overhead and at the horizon (row hz); the range's and the hills' at row 40, and how much
 * lighter they are a row further down. Where they stand: the rows the range and the hills start from, how much the hills
 * go up and down (0: a shore), which part of the range is seen, pines on the hills */
typedef struct { int16_t top, low, far, hill; uint8_t hz, far_mist, hill_mist, foot, line, wave, at, pines; } fl_air_t;
static const fl_air_t FL_AIR[FL_NBD] = {
    [FL_BD_SCENE] = {230, 2560, 980, -400, 52, 43, 64, 53, 57, 4, 0, 16},
    [FL_BD_RIPPLES] = {260, 2560, 1000, 200, 47, 40, 0, 48, 47, 0, 70, 22},
    [FL_BD_RAIN] = {300, 1650, 700, -200, 56, 34, 50, 53, 57, 4, 30, 18},

    [FL_BD_COMET] = {110, 1500, 420, -480, 58, 34, 46, 50, 58, 3, 40, 14},
    [FL_BD_SNOW] = {300, 1750, 380, 0, 56, 40, 0, 52, 57, 4, 90, 16},

};

/* a gradient through the stops, ordered-dithered: t in Q8 steps (0 = st[0] .. (n - 1) * 256 = st[n - 1]) */
static uint8_t fl_grad(const uint8_t *st, int n, int32_t t, int x, int y)
{
    int32_t i;
    if (t <= 0)
        return st[0];
    if (t >= (int32_t)(n - 1) << 8)
        return st[n - 1];
    i = t >> 8;
    return (int32_t)((t & 255) >> 4) > fl_bayer[(y & 3) * 4 + (x & 3)] ? st[i + 1] : st[i];
}
static uint8_t fl_tone(int32_t t, int x, int y) { return fl_grad(FL_SKY, 11, t, x, y); }

static void fl_put(flc_t *c, int x, int y, uint8_t col)
{
    y += fl_bg.top;
    if ((unsigned)x < (unsigned)c->w && (unsigned)y < (unsigned)c->h)
        c->px[y * c->w + x] = col;
}
static void fl_air(flc_t *c, int x, int y, int32_t more)   /* the sky there, that much lighter */
{
    if ((unsigned)(y + fl_bg.top) < (unsigned)c->h)
        fl_put(c, x, y, fl_tone(fl_bg.sky[y + fl_bg.top] + more, x, y));
}
/* .. with a thin cloud before it: the moon and the stars shine through, a shade darker */
static void fl_veil(flc_t *c, int x, int y, int32_t more)
{
    int at = (y + fl_bg.top) * c->w + x;
    if ((unsigned)x < (unsigned)c->w && (unsigned)(y + fl_bg.top) < (unsigned)c->h && c->px[at] >= FL_C(FL_R_SAND, 0) &&
        c->px[at] < FL_C(FL_R_SAND, 3))
        c->px[at]++;
    else
        fl_air(c, x, y, more);
}

static void fl_sky(flc_t *c, const fl_air_t *a)  /* dark overhead, the light low down, full at the horizon */
{
    int x, j;
    for (j = 0; j < c->h; j++) {
        int y = j - fl_bg.top, k = y < a->hz ? y : a->hz;
        int t = y < 0 ? a->top * (y + FL_UP + 4) / (FL_UP + 4) : a->top + (a->low - a->top) * k * k / (a->hz * a->hz);
        uint8_t *p = &c->px[j * c->w], q[4];
        fl_bg.sky[j] = (int16_t)t;
        for (x = 0; x < 4; x++)                  /* (the dither comes again every four pixels) */
            q[x] = fl_tone(t, x, y);
        for (x = c->w; x > 0; x -= 4, p += 4)
            p[0] = q[0], p[1] = q[1], p[2] = q[2], p[3] = q[3];
    }
}
/* star number i: where it is, and how much light it gives now: 0 at rest, 2 it glints, 3 and more with all it has. Each
 * has its own time to twinkle, more do the louder it is, and a chord's light goes out through them all, from the flower */
static int fl_star(const flora_t *f, int i, int *x, int *y, uint32_t *id)
{
    uint32_t h = *id = fl_hash32((uint32_t)i * 6151u + 71u), last = f->ring_t[f->ring_i & 3];
    int out = last ? (int)((f->t - last) / 12u) : 0, dx, dy;
    int32_t s = fl_fsin((int32_t)(f->t * (3u + (h >> 17 & 3u)) >> 4) + (int32_t)(h >> 20)) +
                fl_fsin((int32_t)(f->t * (5u + (h >> 15 & 3u)) >> 4) + (int32_t)(h >> 11)) / 2 + (f->level >> 4);
    *x = (int)(h % (FL_BW + 20u)) - 10;           /* (some wait beside the picture) */
    *y = (int)((h >> 8) % (42u + FL_UP)) - FL_UP;
    dx = *x < f->cx ? f->cx - *x : *x - f->cx;
    dy = *y < 34 ? 34 - *y : *y - 34;
    dx = dx > dy ? dx + dy / 2 : dy + dx / 2;
    *x += fl_aside(6);
    *y -= fl_aloft(3);
    return (s > 4000) + (s > 13500) + (s > 20000) + (dx < out && dx > out - 12) * 2;
}
/* what a star that glints has round it: ray by ray, x, y, its shade, the outer ones only of the brightest */
static const int8_t FL_RAY[8][3] = {{-1, 0, 2}, {1, 0, 2}, {0, -1, 2}, {0, 1, 2}, {-2, 0, 3}, {2, 0, 3}, {0, -2, 3}, {0, 2, 3}};
static int fl_rays(int lit) { return lit < 2 ? 0 : lit < 3 ? 4 : 8; }
/* n of them over the landscape, as thick above it: one hardly lighter than the sky, one bright, some of these with a colour
 * of their own */
static void fl_stars(flora_t *f, flc_t *c, int n)
{
    static const uint8_t RAMP[8] = {FL_R_SAND, FL_R_SEA, FL_R_SAND, FL_R_SAND, FL_R_PEACH, FL_R_SAND, FL_R_SAGE, FL_R_SAND};
    int i, k, x, y;
    for (i = 0; i < n * (42 + FL_UP) / 42; i++) {
        uint32_t h;
        int lit = fl_star(f, i, &x, &y, &h), r = RAMP[h >> 21 & 7u];
        if (!fl_bg.high && ((x < 38 && y < 20) || (x > 84 && y < 10)))   /* (the chord's name, the key's) */
            continue;
        if (i & 1) {
            fl_air(c, x, y, 640 + (int)(h >> 20 & 255u) + lit * 400);
            continue;
        }
        for (k = fl_rays(lit) - 1; k >= 0; k--)
            fl_put(c, x + FL_RAY[k][0], y + FL_RAY[k][1], FL_C(r, FL_RAY[k][2] - (lit > 2)));
        fl_put(c, x, y, lit > 2 ? FL_INK : FL_C(r, lit > 1 ? 0 : 2 + (int)(h >> 20 & 1u) - lit));
    }
}
/* a crescent, its dark side just seen, the light round it; in a higher picture it stands higher */
static void fl_moon(flc_t *c, int mx, int my)
{
    int dx, dy;
    mx += fl_aside(5);
    my -= fl_bg.high + fl_aloft(3);
    for (dy = -15; dy <= 15; dy++)
        for (dx = -15; dx <= 15; dx++) {
            int d = dx * dx + dy * dy, e = (dx - 3) * (dx - 3) + (dy + 2) * (dy + 2);
            if (d <= 42 && e > 31)
                fl_put(c, mx + dx, my + dy, FL_C(FL_R_SAND, d > 33 || e < 40));
            else if (d < 226)
                fl_air(c, mx + dx, my + dy, d <= 42 ? 300 : (226 - d) * 3);
        }
}
/* thin clouds, each at its own pace: lighter than the sky, most at their lower edge, gone at both ends */
static void fl_clouds(flora_t *f, flc_t *c, int n, int y0, int rows, int thick, int lit)
{
    int i, dx, dy;
    for (i = 0; i < n; i++) {
        uint32_t h = fl_hash32((uint32_t)i * 977u + 401u);
        int L = 11 + thick * 2 + (int)(h & 15u), way = c->w + 2 * L, y = y0 + i * rows / n + (int)(h >> 5 & 3u);
        int x0 = (int)((f->t / (1300u + (uint32_t)i * 500u) + (h >> 8)) % (uint32_t)way) - L + fl_aside(4);
        for (dx = -L; dx <= L; dx++) {
            int v = 256 - dx * dx * 256 / (L * L), up = (v * thick + (fl_fsin(dx * 70 + (int32_t)(h >> 9 & 1023u)) >> 6)) >> 8;
            for (dy = -up; dy <= 1; dy++)
                fl_veil(c, x0 + dx, y + dy, v * (dy > 0 ? lit * 2 / 3 : lit + dy * lit / (thick + 2)) >> 8);
        }
    }
}

/* ---- the ridges ---- */
static int fl_tri(int a) { a &= 255; return a < 128 ? a : 255 - a; }
static int fl_hill_near(int x, int h) { return h - 8 + ((fl_fsin(x * 15 + 500) * 2) >> 14); }
static int fl_hills(const fl_air_t *a, int x)
{
    x -= fl_aside(2);
    return a->line - fl_aloft(1) + ((fl_fsin(x * 9 + 100 + a->at * 4) * a->wave + fl_fsin(x * 23 + 40) * (a->wave / 2)) >> 14);
}
static void fl_pine(uint8_t *r, int W, int x, int foot, int h)   /* it stands on a ridge: a part of its line */
{
    int d, w = 2 + h / 7;
    for (d = -w; d <= w; d++) {
        int a = d < 0 ? -d : d, y = foot - h + a * h / (w + 1) + (a & 1);
        if ((unsigned)(x + d) < (unsigned)W && y < r[x + d])
            r[x + d] = (uint8_t)y;
    }
}
static void fl_ridges(const fl_air_t *a, int W, int H, int near)   /* near: tall pines at both sides */
{
    static const uint8_t TALL[5][2] = {{3, 21}, {12, 13}, {105, 12}, {113, 24}, {119, 15}};
    uint8_t (*r)[FL_BW] = fl_bg.ridge;
    int x, i, foot = a->foot - fl_aloft(2);
    for (x = 0; x < W; x++) {                    /* (the range is low in the middle: the flower stands before the light) */
        int u = x - fl_aside(4), e = u < W / 2 ? W / 2 - u : u - W / 2;
        r[0][x] = (uint8_t)(foot - (((fl_tri(u * 5 + a->at) * 14 + fl_tri(u * 13 + a->at * 3) * 5 + fl_tri(u * 37) * 2) >> 7) * (70 + e * 3) >> 8));
        r[0][x] |= ((u * 5 + a->at) & 128) == (u < 92 ? 128 : 0) ? 128 : 0;   /* (the light comes from where the moon is) */
        r[1][x] = (uint8_t)fl_hills(a, x);
        r[2][x] = (uint8_t)fl_hill_near(x, H);
    }
    for (i = 0; i < a->pines; i++) {
        uint32_t h = fl_hash32((uint32_t)i * 7331u + a->at);
        x = (int)(h % (uint32_t)W);
        if (x < W / 2 - 14 || x > W / 2 + 14)
            x += fl_aside(2), fl_pine(r[1], W, x, fl_hills(a, x), 4 + (int)(h >> 9 & 3u) + (int)(h >> 12 & 1u));
    }
    for (i = 0; near && i < 5; i++)
        fl_pine(r[2], W, TALL[i][0], fl_hill_near(TALL[i][0], H), TALL[i][1]);
    for (i = 0; i < 18; i++) {                   /* grass */
        uint32_t h = fl_hash32((uint32_t)i * 104729u + 5u);
        x = (int)(h % (uint32_t)W);
        if (r[2][x] > H - 12)
            r[2][x] = (uint8_t)(r[2][x] - 1 - (int)((h >> 9) % 3u));
    }
}
/* cap: snow lies on the range, down to about that row */
static void fl_land(flc_t *c, const fl_air_t *a, int near, int cap)
{
    int x, y, k, W = c->w, H = c->h;
    if (fl_bg.top)                               /* (none of it reaches the sky's own canvas) */
        return;
    cap = cap ? cap - fl_aloft(2) : 0;
    fl_ridges(a, W, H, near);
    for (y = H / 2 - 5; y < H; y++) {
        uint8_t q[3][4], *p = &c->px[y * W];
        int32_t lit = y < 50 ? (50 - y) * 22 : 0, t = a->far + (y - 40) * a->far_mist;
        for (k = 0; k < 4; k++) {
            q[0][k] = fl_tone(t - lit / 3, k, y);
            q[1][k] = fl_tone(t + lit, k, y);
            q[2][k] = fl_tone(a->hill + (y - 40) * a->hill_mist, k, y);
        }
        for (x = 0; x < W; x++) {
            int r = fl_bg.ridge[0][x];
            if (y >= fl_bg.ridge[2][x])
                p[x] = FL_BG;
            else if (y >= fl_bg.ridge[1][x])
                p[x] = q[2][x & 3];
            else if (y >= (r & 127))
                p[x] = y < cap + (fl_tri((x - fl_aside(4)) * 50) * 5 >> 7) ? FL_LIE[r >> 7] : q[r >> 7][x & 3];
        }
    }
}

/* ---- the pictures ---- */
static void fl_bd_scene(flora_t *f, flc_t *c, const fl_air_t *a)
{
    int i;
    fl_sky(c, a);
    fl_stars(f, c, 44);
    fl_moon(c, 96, 24);
    fl_clouds(f, c, 3, 26, 20, 4, 420);
    for (i = 0; i < 5; i++) {                    /* now and then some birds go by */
        int at = (int)(f->t % 61000u / 110u) - 8 - i * 5, y = 37 + (i * 5 & 7) - at / 12, up = (f->t / 210u + (uint32_t)i) % 3u != 0;
        fl_put(c, at, y, FL_BG);
        fl_put(c, at - 1, y - up, FL_BG);
        fl_put(c, at + 1, y - up, FL_BG);
    }
    fl_land(c, a, 1, 0);
}

/* a still lake in the evening, the flower on a small island in it. Every chord sends a ring over the water; when it is
 * quiet one comes now and then */
static void fl_bd_lake(flora_t *f, flc_t *c, const fl_air_t *a)
{
    int W = c->w, H = c->h, S = a->hz, x, y, i, slow = (int)(f->t >> 7);
    fl_sky(c, a);
    fl_stars(f, c, 44);
    fl_moon(c, 90, 20);
    fl_clouds(f, c, 2, 24, 20, 4, 420);
    if (fl_bg.top)
        return;
    fl_land(c, a, 0, 0);
    for (y = S + 1; y < H; y++) {                /* what stands over it, upside down and a little unsteady */
        int d = y - S, up = S - d, wob = (fl_fsin(y * 190 + slow * 9) * (1 + d / 7)) >> 14;
        uint8_t q[3][4], *p = &c->px[y * W];
        for (i = 0; i < 4; i++) {
            q[0][i] = fl_tone(fl_bg.sky[S - d * 3 / 2] - 120 - d * 6, i, y);
            q[1][i] = fl_tone(a->far + (up - 40) * a->far_mist - 260, i, y);
            q[2][i] = fl_tone(150, i, y);
        }
        for (x = 0; x < W; x++) {
            int xm = fl_clampi(x + wob, 0, W - 1);
            p[x] = q[up >= fl_bg.ridge[1][xm] ? 2 : up >= (fl_bg.ridge[0][xm] & 127)][x & 3];
        }
    }
    for (y = S + 3; y < H - 1; y += 1 + (y & 1)) {   /* the moon's way over it */
        uint32_t h = fl_hash32((uint32_t)y * 31u + (uint32_t)(slow >> 2));
        int w = 1 + (int)(h % (uint32_t)(2 + (y - S) / 5)), xm = 90 + fl_aside(5) + (int)(h >> 8 & 3u) - 2;
        for (x = xm - w; x <= xm + w && (h >> 12 & 3u); x++)
            fl_put(c, x, y, FL_C(FL_R_SAND, x == xm && y < S + 14 ? 1 : 2));
    }
    for (i = 0; i < 5; i++) {
        uint32_t age = i < 4 ? f->t - f->ring_t[i] : f->t % 5200u;
        int32_t r, n, steps, fade;
        if ((i < 4 && !f->ring_t[i]) || age > 3600u || (i == 4 && f->level > 8000))
            continue;
        for (n = 0; n < 2; n++) {                /* (one, and a fainter one after it) */
            r = 13 + (int32_t)age * 17 / 1000 - n * 6;
            fade = 20 - (int32_t)age * 20 / 3600 - n * 4 - (i == 4 ? 5 : 0);
            steps = r * 7;
            for (x = 0; x < steps; x++) {
                int32_t an = x * 1024 / steps;
                int px = f->cx + ((fl_fcos(an) * r) >> 14), py = H - 1 + ((fl_fsin(an) * r) >> 16);   /* (round the stem's foot) */
                if (py > S + 1 && fl_bayer[(py & 3) * 4 + (px & 3)] < fade)
                    fl_put(c, px, py, FL_SKY[fade > 9 ? 9 : fade > 5 ? 8 : 7]);
            }
        }
    }
    for (x = -15; x <= 15; x++)                  /* the island */
        for (y = H - 5 + x * x / 48 - (int)(fl_hash32((uint32_t)(x + 40)) % 3u); y < H; y++)
            fl_put(c, f->cx + x, y, FL_BG);
}

static void fl_bd_rain(flora_t *f, flc_t *c, const fl_air_t *a)
{
    int W = c->w, H = c->h, i, j, x;
    fl_sky(c, a);
    fl_clouds(f, c, 7, 3, 20, 7, 400);           /* (they hang low) */
    if (fl_bg.high)
        fl_clouds(f, c, 9, 2 - FL_UP, FL_UP, 6, 330);
    fl_land(c, a, 1, 0);
    H = FL_BH;
    for (i = 0; i < FL_FALL(40); i++) {          /* in three depths */
        uint32_t h = fl_hash32((uint32_t)i * 7919u + 3u), near = i % 3u, one = 1040u - near * 210u + (h >> 8) % 260u;
        uint32_t fall = FL_FALL(one * 4u / 5u), per = fall + one / 5u, t = f->t + (h >> 12) % 4096u, at = t % per;
        int gy = H - 3 - (int)((h >> 24) % 7u) - (near ? 0 : 9), y = (int)(at * (uint32_t)(gy + 4 + FL_UP) / fall) - 4 - FL_UP;
        x = (int)(fl_hash32(h + t / per * 977u) % (uint32_t)(W + 22));
        if (at < fall) {                         /* a slanted streak, the near ones longer */
            for (j = 0; j < 2 + (int)near; j++)
                if (y + j < gy)
                    fl_put(c, x - (y + j + FL_UP + 4) / 6, y + j, FL_C(FL_R_SAGE, near == 2u && j > 1 ? 1 : near ? 2 : 3));
        } else if (near == 2u) {                 /* where it lands: a splash opening, wider when it is loud */
            int d = 1 + (int)((at - fall) * (f->level > 9000 ? 5u : 3u) / (per - fall + 1u)), sx = x - (gy + FL_UP + 4) / 6;
            fl_put(c, sx - d, gy - (d == 2), FL_C(FL_R_SAGE, d < 3 ? 1 : 2));
            fl_put(c, sx + d, gy - (d == 2), FL_C(FL_R_SAGE, d < 3 ? 1 : 2));
        }
    }
}

/* a shooting star, age ms old, its way from its seed: bright at the head, the tail thinning */
static void fl_star_fall(flc_t *c, uint32_t seed, uint32_t age)
{
    uint32_t h = fl_hash32(seed * 31u + 9u);
    int left = (int)(h & 1u), x0 = left ? c->w - 8 - (int)((h >> 3) % 44u) : 8 + (int)((h >> 3) % 44u);
    int y0 = 2 + (int)((h >> 9) % 16u) - (int)(h >> 14 & 3u) * fl_bg.high / 4, d = (int)(age / 13u), j;
    if (age >= 850u)
        return;
    for (j = 0; j < 15; j++) {
        int p = d - j;
        if (p < 0 || p > 58 || (j > 8 && (j & 1)))
            continue;
        fl_put(c, x0 + (left ? -p : p), y0 + p * 2 / 5,
               j < 2 ? FL_C(FL_R_SAND, 0) : j < 5 ? FL_C(FL_R_SAND, 1) : j < 9 ? FL_C(FL_R_SAND, 2) : FL_C(FL_R_SAGE, 3));
    }
}
/* a clear night high up: the Milky Way over snow-capped mountains, a shooting star for every chord */
static void fl_bd_comets(flora_t *f, flc_t *c, const fl_air_t *a)
{
    int i, x, y, o = fl_aside(6);
    fl_sky(c, a);
    for (y = -fl_bg.top; y < (fl_bg.top ? 0 : 50); y++)   /* (a band of light from the lower left, its middle broken by dark) */
        for (x = 64 - y * 9 / 5; x < 126 - y * 9 / 5 && x + o < c->w; x++) {
            int d = x * 5 + y * 9 - 470 + (fl_fsin(x * 17) >> 9), m = 150 - (d < 0 ? -d : d);
            if (m > 0) {
                uint32_t h = fl_hash32((uint32_t)(y * 131 + x) * 2654435761u);
                fl_air(c, x + o, y, m * 6 - (m > 120 ? (m - 120) * 16 : 0) + (int)(h & 127u) + ((h >> 8) % 70u == 0u ? 800 : 0));
            }
        }
    fl_stars(f, c, 50);
    for (i = 0; i < 4; i++)                      /* one for every chord .. */
        if (f->ring_t[i])
            fl_star_fall(c, f->ring_t[i], f->t - f->ring_t[i]);
    fl_star_fall(c, f->t / 5200u + 77u, f->t % 5200u);   /* .. and one now and then */
    fl_land(c, a, 1, 41);
}

/* alps, range behind range: great and clear at both sides in front, smaller and paler the further off they are, each
 * going out in the mist that lies before it; the middle is low, the flower stands there */
static void fl_alps(flc_t *c)
{
    static const uint8_t SNOW[3][2] = {{0, 1}, {0, 2}, {1, 3}};   /* in the shade, in the light */
    static const int16_t ROCK[3][2] = {{700, 860}, {380, 620}, {150, 420}};
    static const uint8_t P[2][4][3] = {          /* where, its top, how steep */
        {{37, 27, 16}, {58, 37, 14}, {80, 25, 17}, {99, 33, 15}},
        {{9, 17, 17}, {31, 40, 14}, {110, 15, 18}, {87, 42, 13}}};
    static const uint8_t CAP[3] = {3, 7, 15}, BASE[3] = {40, 50, 60};
    int x, y, j, k;
    for (j = 0; j < 3; j++) {
        int base = BASE[j] - fl_aloft(2);
        for (x = 0; x < c->w; x++) {
            int u = x - fl_aside(5 - j), top = 99, px = 0, pt = 0, foot = fl_bg.ridge[1][x], z = (fl_tri(u * 19 + j * 60) * 8 + fl_tri(u * 53 + 20) * 6 + fl_tri(u * 87) * 3) >> 7;
            for (k = 0; k < (j ? 4 : 13); k++) {
                uint32_t h = fl_hash32((uint32_t)(k * 977 + 77));
                int p = j ? P[j - 1][k][0] : k * 10 + (int)(h % 6u) - 3, v0 = j ? P[j - 1][k][1] : 28 + (int)((h >> 8) % 6u);
                int e = u < p ? p - u : u - p, v = v0 + (e * (j ? P[j - 1][k][2] : 15) >> 4) + (j && e > 2 && (e * 7 + k) % 11 < 3);
                if (v < top)
                    top = v, px = p, pt = v0;
            }
            top -= fl_aloft(2);
            pt -= fl_aloft(2);
            for (y = top < 0 ? 0 : top; y < foot; y++) {
                int down = y - pt, low = y - base + 5 + j * 2;
                int lit = u > px + ((fl_fsin(down * 62 + px * 40) * (1 + down / 9)) >> 14) - down / 6;
                int lie = down <= CAP[j] + (z * (1 + j) - (lit ? 0 : 5 * j)) / 2;
                if (low > 0 && fl_bayer[(y & 3) * 4 + (x & 3)] < low * 2 - 1)
                    fl_put(c, x, y, fl_tone(1000 + (y - 34) * 34, x, y));
                else if (lie)                    /* (the near ones: a fold down their snow) */
                    fl_put(c, x, y, FL_LIE[j == 2 && down > 5 && ((u - px) * (lit ? 3 : -3) - down * 2 + 300) % 17 < 2 ? (lit ? 2 : 0) : SNOW[j][lit]]);
                else if (j == 2 && ((u - px) * (lit ? 2 : -2) - down * 3 + 600) % 19 < 2 && fl_hash32((uint32_t)(u / 2 + y / 3 * 97)) % 5u < 3u)
                    fl_put(c, x, y, FL_LIE[lit]);   /* (snow in the gullies) */
                else
                    fl_put(c, x, y, fl_tone(ROCK[j][lit] + (y - top) * (j == 2 ? 14 : 26), x, y));
            }
        }
    }
}
/* snow in three layers, the near ones bigger and faster, swaying */
static void fl_bd_snow(flora_t *f, flc_t *c, const fl_air_t *a)
{
    int W = c->w, H = FL_BH, i, x, y;
    fl_sky(c, a);
    fl_stars(f, c, 22);
    if (!fl_bg.top) {
        fl_ridges(a, W, H, 0);
        fl_alps(c);
    }
    for (x = 0; x < W && !fl_bg.top; x++)        /* it lies on everything: the pines, the hills, the ground */
        for (y = 40; y < H; y++) {
            int far = y - fl_bg.ridge[1][x], hill = y - fl_hills(a, x), near = y - fl_bg.ridge[2][x];
            if (far >= 0 && near < 0 && hill > 5)      /* (the ground: a little uneven) */
                fl_put(c, x, y, FL_LIE[hill < 9 && (x + y) & 1 ? 0 : 1]);
            else if (far >= 0 || near >= 0)
                fl_put(c, x, y, FL_LIE[near >= 0 ? (f->behind ? 0 : near < 1 ? 3 : near < 5 ? 2 : 1) :
                                       hill < 0 ? (far < 1) * 2 : hill < 1 ? 2 : hill < 4]);
        }
    for (i = 0; i < FL_FALL(45); i++) {
        uint32_t h = fl_hash32((uint32_t)i * 6007u + 41u), near = (uint32_t)i % 3u;
        uint32_t per = FL_FALL(13000u - near * 3100u + (h >> 7) % 2500u), t = f->t + (h >> 3) % 32768u;
        uint32_t at = t % per;
        int sway = 2 + (int)near * 2;
        y = (int)(at * (uint32_t)(H + 4 + FL_UP) / per) - 2 - FL_UP;
        x = (int)(fl_hash32(h + t / per * 53u) % (uint32_t)(W + 10)) - 5 +
                ((fl_fsin((int32_t)(at / 5u) + (int32_t)(h & 1023u)) * sway) >> 14);
        fl_put(c, x, y, FL_C(FL_R_SAGE, 2 - near));
        if (near == 2u && i % 2) {
            fl_put(c, x + 1, y, FL_C(FL_R_SAGE, 0));
            fl_put(c, x, y + 1, FL_C(FL_R_SAGE, 1));
            fl_put(c, x + 1, y + 1, FL_C(FL_R_SAGE, 1));
        }
    }
}

static void fl_backdrop(flora_t *f, flc_t *c)
{
    static void (*const BD[FL_NBD])(flora_t *, flc_t *, const fl_air_t *) = {
        [FL_BD_SCENE] = fl_bd_scene, [FL_BD_RIPPLES] = fl_bd_lake, [FL_BD_RAIN] = fl_bd_rain, [FL_BD_COMET] = fl_bd_comets,
        [FL_BD_SNOW] = fl_bd_snow,
    };
    fl_bg.pan = f->pan;
    fl_bg.rise = f->rise;
    if (f->backdrop < FL_NBD && BD[f->backdrop] && c->w <= FL_BW && c->h <= FL_BH)
        BD[f->backdrop](f, c, &FL_AIR[f->backdrop]);
    else
        flc_clear(c, FL_BG);
}
