/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower, Custom Edition: the garden's pictures (cf_night.c): the night and its fireflies, the frog, the golden
 * flower, GLOBAL > Garden. Included by cf_screens.c after cf_loopv.c. */

#define NGT_Y 50                                 /* the plant's picture at night */
#define NGT_FLIES 14u                            /* .. the last six far off, sparks */

/* a firefly, b of 256 bright. In the dark it lights what is within its reach (in cells of 2 x 2, as the plant's) */
static void draw_fly(int x, int y, int b, int reach)
{
    int i, j, r = reach * (160 + b * 3 / 8) >> 8, cx0 = x >> 1, cy0 = y >> 1, n = r * r + 1, s = (256 - b) >> 6;
    if (b <= 0)
        return;
    for (j = -r; j <= r; j++)
        for (i = -r; i <= r; i++) {
            int q = n - i * i - j * j, px = 2 * (cx0 + i), py = 2 * (cy0 + j);
            uint8_t *p = fb + py * FB_W + px;
            if (q <= 0 || px < 0 || px >= FB_W || py < 0 || py >= FB_H || fl_bayer[((cy0 + j) & 3) * 4 + ((cx0 + i) & 3)] * n >= (q * q / n * b >> 8) * 20)
                continue;
            p[0] |= FB_LIT;
            p[1] |= FB_LIT;
            p[FB_W] |= FB_LIT;
            p[FB_W + 1] |= FB_LIT;
        }
    r = reach ? 9 : 5;
    n = r * r + 2;
    for (j = -r; j <= r; j++)                    /* its own glow on the air, .. */
        for (i = -r; i <= r; i++) {
            int q = n - i * i - j * j;
            if (q > 0 && fl_bayer[((y + j) & 3) * 4 + ((x + i) & 3)] * n < (q * b >> 8) * 17)
                fb_pset(x + i, y + j, C_GOLD((3 * q > 2 * n ? 4 : 3 * q > n ? 5 : 6) + (s > 1)));
        }
    fb_rect(x - 1, y - 2, 3, 5, C_GOLD(2 + s));  /* .. and the light itself */
    fb_rect(x - 2, y - 1, 5, 3, C_GOLD(2 + s));
    fb_rect(x - 1, y - 1, 3, 3, C_GOLD(1 + s));
    fb_pset(x, y, C_GOLD(s));
}
/* how bright one is: it lights up, glows for a while, dies away slowly, and rests. t: into the round, ms */
static int ngt_glow(uint32_t t)
{
    int b = t < 900u ? (int)(t * 256u / 900u) : t < 2300u ? 256 - (fl_fsin((int32_t)t) + 16384 >> 10) : t < 5400u ? (int)(5400u - t) * 256 / 3100 : 0;
    return b * b >> 8;
}
/* over the screen while it gets dark, one after the other; at night they are the only light. They drift, hang in the air,
 * and now and then one comes to rest on the flower. A touch: off they go */
static void ngt_flies(void)
{
    uint32_t i, s = ngt_since(0), n = !s ? NGT_FLIES : s < NGT_DUSK ? 1u + s * (NGT_FLIES - 1u) / NGT_DUSK : NGT_FLIES;
    int away = s ? 256 : 256 + (int)(256u - cf_dark) * 3;
    if (!cf_dark || ngt.gold)
        return;
    for (i = n; i-- > 0;) {                      /* (the far ones first) */
        uint32_t h = fl_hash32(i * 7919u + 3u);
        int32_t a = (int32_t)(cu.now / (31u + h % 17u) + (h >> 5 & 1023u)), rest = fl_fsin(a * 2 / 5 + (int32_t)i * 340);
        int x = (fl_fsin(a) * 74 + fl_fsin(a * 3 / 5 + (int32_t)(h >> 17 & 1023u)) * 34) >> 14, b = ngt_glow((cu.now + (h >> 7)) % (6100u + (h & 1023u)));
        int y = (fl_fcos(a * 4 / 5 + (int32_t)(h >> 7 & 1023u)) * 50 + fl_fsin(a * 7 / 5) * 22 + fl_fsin((int32_t)(cu.now / 3u + h)) * 2) >> 14;
        x = 120 + (x * away >> 8);
        y = 112 + (y * away >> 8);
        if (i >= 8u) {
            if (b > 24)
                fb_rect(x, y - 14, b > 150 ? 2 : 1, b > 150 ? 2 : 1, C_GOLD(b > 190 ? 3 : b > 100 ? 4 : 5));
            continue;
        }
        if (i < 3u && ngt_dark() && rest > 9000) {   /* (on its way to a petal, there, and off again) */
            int w = clampi((rest - 9000) / 14, 0, 256), hx = 2 * dru.hx - 14 + (int)i * 14, hy = NGT_Y + 2 * dru.hy + 2 - (int)(i == 1u) * 10;
            w = w * w / 256 * (768 - 2 * w) >> 9;
            x += (hx - x) * w >> 8;
            y += (hy - y) * w >> 8;
        }
        draw_fly(x, y, b, 19 + (int)(h >> 27 & 3u) * 2);
    }
}
/* ------------------------------------------------------------ the frog --- */
/* a small round one, 13 x 11 cells round x + 11, its feet on y + 18; it jumps on the beat, looks about, lets its lids sink, blinks. A dark
 * edge all round: it stands out from any land */
static void draw_frog(int x, int y)
{
    static const char FROG[16][14] = {
        "..EE.....EE..", ".EWKE...EWKE.", ".EKKEGGGEKKE.", ".GGGGGGGGGGG.", "GPPGGGGGGGPPG", "GGGDGGGGGDGGG", ".GLLDDDDDLLG.",
        ".GLLLLLLLLLG.", "GGGLLLLLLLGGG", "GDGGLLLLLGGDG", ".EE.EE.EE.EE.",
        "EE.........EE",                         /* its legs in the air */
        ".EKWE...EKWE.",                         /* it looks to the left, .. */
        ".EGGE...EGGE.",                         /* .. its lids half down, .. */
        ".EEEE...EEEE.", ".EDDEGGGEDDE.",        /* .. shut */
    };
    static const uint8_t EYE[5][2] = {{1, 2}, {13, 2}, {12, 12}, {1, 1}, {14, 15}};   /* open, half down, left, right, shut */
    uint32_t t = cu.now - ngt.hop, h = fl_hash32(cu.now / 2300u + 11u) >> 4 & 7u, b = cu.now % 2300u;
    uint32_t eye = t < 280u ? 0u : b - 60u < 130u ? 4u : b < 250u || h < 3u ? 1u : h < 5u ? h - 1u : 0u;   /* (a blink begins and ends half down) */
    int up = t < 280u ? (int)(t * (280u - t) / 1960u) & ~1 : 0, p, i, j;   /* (10 px) */
    x -= 2;
    y -= 4 + up;
    for (p = 0; p < 2; p++)
        for (j = 0; j < 11; j++) {
            const char *row = FROG[j - 1u < 2u ? EYE[eye][j - 1] : j == 10 && up > 2 ? 11 : j];
            for (i = 0; i < 13; i++) {
                char c = row[i];
                if (c != '.' && !p)
                    fb_rect(x + 2 * i - 1, y + 2 * j - 1, 4, 4, FL_BG);
                else if (c != '.')
                    fb_rect(x + 2 * i, y + 2 * j, 2, 2, c == 'E' ? FL_C(FL_R_LIME, 0) : c == 'G' ? FL_C(FL_R_LIME, 1) :
                            c == 'D' ? FL_C(FL_R_LIME, 3) : c == 'P' ? C_SWATCH(2) : c == 'K' ? FL_BG : FL_INK);
            }
        }
}
static void frog_on(int x, int foot, int down)   /* on its leaf, at the foot of a picture; down: so far under it. At night it
                                                  * sits on the island */
{
    int i, j;
    fb_clip(0, 0, FB_W, foot);
    for (j = 0; j < 5 && !ngt_dark(); j++)
        for (i = -8 + (j == 0) * 2 + (j == 4); i < 8 - (j == 0) * 2 - (j == 4); i++)
            fb_rect(x + 11 + 2 * i, foot - 10 + 2 * j + down, 2, 2, FL_C(FL_R_JADE, j == 0 ? 1 : j < 3 && i != 4 - 2 * j ? 2 : 3));
    draw_frog(x, foot - 23 + down);
    fb_unclip();
}
/* at the left of HOME's picture and the DRONE's, whatever land that is; where something has to be read it ducks */
static void ngt_guest(int foot)
{
    int hide = cu.scr == SCR_DRONE && !dru.on && drn_pads(), step = (int)(cu.frame_dt > 100u ? 100u : cu.frame_dt) * 28 / 180 + 1;
    if (!ngt_frog())
        return;
    ngt.duck = (uint8_t)clampi(ngt.duck + (hide ? step : -step), 0, 28);
    if (ngt.duck < 28u)
        frog_on(13, foot, ngt.duck & ~1);
}

/* --------------------------------------------------- the golden flower --- */
/* Drawn in cells of 2 x 2 from its middle, a quarter at a time (its three mirrors are as far away, their angles follow).
 * What a cell shows is how dark it is: 0 white hot, every 256 one shade of gold further, 2048 black, dithered between.
 * A petal's outline and its shading go by the angle alone, so each frame makes them once, 256 round, in the plant's
 * canvas (nothing else is drawn meanwhile) */
#define GLD_X 60                                 /* the middle */
#define GLD_Y 49
static const uint8_t GLD_ST[9] = {C_GOLD(0), C_GOLD(1), C_GOLD(2), C_GOLD(3), C_GOLD(4), C_GOLD(5), C_GOLD(6), C_GOLD(7), FL_BG};
static const uint8_t GLD_N[3] = {12, 12, 8}, GLD_R[3] = {67, 49, 31};   /* a row's petals, how long (half cells) */
static struct { int32_t in, glow, ring, ringlit, halo, end; uint8_t *edge[3], *tone[3], *ray; } gld;

static int32_t gld_ease(uint32_t t, uint32_t at, uint32_t ms)   /* 0 .. 256, fast and then slower */
{
    uint32_t p = t <= at ? 256u : t - at >= ms ? 0u : 256u - (t - at) * 256u / ms;
    return (int32_t)(256u - (p * p * p >> 16));
}
static void gld_tables(uint32_t t)
{
    uint32_t k, a;
    int32_t breath = fl_fsin((int32_t)(t / 6u)) * gld_ease(t, 12600, 3000) >> 18;   /* (+- 16) */
    for (k = 0; k < 7u; k++) {
        uint8_t *m = fl_px + k * 256u;
        if (k < 3u) gld.edge[k] = m; else if (k < 6u) gld.tone[k - 3u] = m; else gld.ray = m;
    }
    for (k = 0; k < 3u; k++) {
        int32_t o = gld_ease(t, 6600u + k * 1050u, 3300), r = (7 + (GLD_R[k] - 7) * o / 256) * (256 + breath) >> 8;
        int32_t turn = (int32_t)(k & 1u) * 128 + (256 - o) * (k & 1u ? -3 : 3) + (fl_fsin((int32_t)(t / 11u) + (int32_t)k * 300) >> 10);
        for (a = 0; a < 256u; a++) {
            int32_t u = ((int32_t)(a * GLD_N[k]) + turn) & 255, e = u < 128 ? 128 - u : u - 128, b;
            b = (97 * e >> 7) + (e * (128 - e) * 72 >> 14);        /* (a pointed tip, full sides) */
            b = b * (768 - 2 * o) >> 8;                            /* (narrow while it is shut) */
            b = o ? r * (256 - (b > 236 ? 236 : b)) >> 8 : 0;
            gld.edge[k][a] = (uint8_t)b;
            b = (r - b) * 20 + (u - 128) * 2 + (e < 12 ? -120 : 0) + (2 - (int32_t)k) * 90;   /* (its sides in shadow, one more
                                                                    * than the other; a bright line down the middle) */
            gld.tone[k][a] = (uint8_t)clampi(b / 6 + 60, 0, 255);
        }
    }
    for (a = 0; a < 256u; a++) {                 /* the rays: three wheels of them, turning against each other */
        int32_t s = fl_fsin((int32_t)(a * 28u + t / 15u)) + fl_fsin((int32_t)(a * 44u) - (int32_t)(t / 10u)) + fl_fsin((int32_t)(a * 12u + t / 24u));
        s = s + 6000 > 0 ? (s + 6000) >> 7 : 0;
        gld.ray[a] = (uint8_t)(s > 255 ? 255 : s);
    }
}
static int32_t gld_cell(int32_t r, uint32_t a)   /* how dark it is r half cells out, at a */
{
    int32_t k, d, b;
    for (k = 2; k >= 0; k--)
        if (r <= (b = gld.edge[k][a])) {
            if (r < gld.in)                      /* the heart: seeds */
                return r * 46 + ((((uint32_t)r * 3u + a * (r < 9 ? 1u : 2u)) >> 3) & 1u ? 0 : 330);
            d = 980 - r * 900 / (b + 1) + (gld.tone[k][a] - 60) * 6 - gld.ray[a] * gld.halo / 256;
            if (b - r < 2)                       /* (its rim catches the light; what lies over it casts a shadow) */
                d -= 260;
            b = (k < 2 ? gld.edge[k + 1][a] : gld.in) + 8 - r;
            return clampi(d + (b > 0 ? b * 95 : 0), 0, 1900);
        }
    d = r < 118 ? 2048 - (gld.glow * (118 - r) * (118 - r) >> 11) : 2048;   /* the air: a glow round it, .. */
    d -= (gld.ray[a] * gld.halo >> 8) * (250 - r) / 56;   /* .. the rays, .. */
    b = r - gld.ring;                            /* .. the ring that goes out as it is open, .. */
    if (b < 0 && b > -14)
        d -= gld.ringlit * (14 + b) / 14;
    if (r >= 82 && r < 85)                       /* .. and the one that stays */
        d -= gld.halo * 5;
    return d < 0 ? 0 : d;
}
static void gld_put(int x, int y, int32_t d)     /* cells */
{
    if (d + gld.end < 2048)
        fb_rect(2 * x, 2 * y, 2, 2, fl_grad(GLD_ST, 9, d + gld.end, x, y));
}
static void gld_green(int x, int y, int s)       /* cells, a shade of the leaves' */
{
    fb_rect(2 * x, 2 * y, 2, 2, (uint8_t)(FL_C(FL_R_LIME, s) | (fl_bayer[(y & 3) * 4 + (x & 3)] * 128 >= gld.end ? FB_LIT : 0)));
}
static void gld_leaf(int j0, int len, int32_t grown)   /* a pair of them, from the stem's row j0 */
{
    int i, j;
    len = len * grown >> 8;
    for (i = 1; i < len; i++) {
        int mid = j0 - (i * 11 - i * i * 9 / (2 * len)) / 16, w = i * (len - i) * 14 / (len * len);
        for (j = -w; j <= w; j++) {
            gld_green(GLD_X + i, mid + j, j == 0 ? 0 : j < 0 ? 1 : 2);
            gld_green(GLD_X - 1 - i, mid + j, j == 0 ? 0 : j < 0 ? 1 : 2);
        }
    }
}
static void gld_draw(uint32_t t)
{
    int32_t stem = gld_ease(t, 3900, 2700), i, j, r, k, top = FB_H / 2 - GLD_Y - (stem * (FB_H / 2 - GLD_Y) >> 8);
    fb_fill(FL_BG);
    gld_tables(t);
    gld.in = 5 + (8 * gld_ease(t, 8700, 2600) >> 8);
    gld.glow = gld_ease(t, 5600, 7000) / 4 + gld_ease(t, 12600, 900) / 5;
    gld.halo = gld_ease(t, 10900, 3200) * gld_ease(t, 10900, 1500) >> 8;
    gld.ring = t > 12600u ? (int32_t)(t - 12600u) / 11 : 0;
    gld.ringlit = 1300 - gld.ring * 6;
    gld.ringlit = gld.ring && gld.ringlit > 0 ? gld.ringlit : 0;
    gld.end = t > GLD_OUT + GLD_MS - 2600u ? (int32_t)(t - (GLD_OUT + GLD_MS - 2600u)) * 4 / 5 : 0;
    for (j = 0; t > 5400u && j < FB_H / 2 - GLD_Y; j++)
        for (i = 0, r = 0; i < GLD_X; i++) {
            uint32_t q = (uint32_t)((2 * i + 1) * (2 * i + 1) + (2 * j + 1) * (2 * j + 1)), a = lpv_turn((uint32_t)(2 * i + 1), (uint32_t)(2 * j + 1));
            while ((uint32_t)((r + 1) * (r + 1)) <= q)
                r++;
            if (j < GLD_Y) {
                gld_put(GLD_X + i, GLD_Y - 1 - j, gld_cell(r, a));
                gld_put(GLD_X - 1 - i, GLD_Y - 1 - j, gld_cell(r, 255u - a));
            }
            gld_put(GLD_X + i, GLD_Y + j, gld_cell(r, 127u - a));
            gld_put(GLD_X - 1 - i, GLD_Y + j, gld_cell(r, 128u + a));
        }
    for (k = 0; k < 16 && gld.halo > 16 * k; k++) {   /* a wheel of stars round the ring */
        int32_t w = k * 192 + (int32_t)(t / 48u), d = (k & 1 ? 560 : 200) + 1500 - gld.halo * 1500 / 256;   /* (they come one by one) */
        i = GLD_X + ((fl_fcos(w) * 47 + 8192) >> 14);
        j = GLD_Y + ((fl_fsin(w) * 47 + 8192) >> 14);
        gld_put(i, j, d);
        for (r = 0; r < 4 && !(k & 1); r++)
            gld_put(i + (r == 0) - (r == 1), j + (r == 2) - (r == 3), d + 420);
    }
    /* what it stands on */
    for (j = FB_H / 2 - GLD_Y - 1, r = gld.edge[0][128] / 2; j >= top && j > r; j--)
        for (i = 0; i < 2; i++)
            gld_green(GLD_X - i, GLD_Y + j, (j & 7) == 3 ? 0 : 1 + i);
    if (t > 3900u) {
        gld_leaf(GLD_Y + 66, 25, gld_ease(t, 4600, 2600));
        gld_leaf(GLD_Y + 52, 19, gld_ease(t, 5300, 2600));
        if (t < 6900u)                           /* (the bud at its tip) */
            for (j = -4; j < 3; j++)
                for (i = 0; i < (j < -2 ? 1 : j == 2 ? 2 : 3); i++) {
                    gld_put(GLD_X + i, GLD_Y + top + j, i * 260 + 120);
                    gld_put(GLD_X - 1 - i, GLD_Y + top + j, i * 260 + 120);
                }
        for (k = 0; t < 5600u && k < 90; k++) {  /* (where the spark came down: a ring over the ground) */
            r = (int32_t)(t - 3900u) / 9;
            fb_rect(119 + (fl_fcos(k * 6) * r >> 14), 238 - (fl_fsin(k * 6) * r >> 16), 2, 1, C_GOLD(clampi((int)(t - 3900u) / 240, 0, 7)));
        }
    } else {                                     /* a spark comes down, dust behind it */
        int32_t p = (int32_t)(t - GLD_OUT) * 256 / (int32_t)(3900u - GLD_OUT);
        for (k = 9; k >= 0; k--) {
            int32_t z = p - k * 7;
            i = 120 + (fl_fsin(z * 9) * (256 - z) >> 17);
            j = (z * z >> 8) * 110 / 256 + z * 128 / 256;
            if (k && z > 0)
                fb_rect(i + (int)(fl_hash32((uint32_t)k + t / 90u) & 7u) - 3, j - k, k < 4 ? 2 : 1, k < 4 ? 2 : 1, C_GOLD(clampi(1 + k / 2, 0, 7)));
            else if (!k)
                draw_fly(i, j, 256, 20);
        }
    }
    for (k = 0; t > 9000u && k < 46; k++) {      /* gold dust: it sinks, it glitters */
        uint32_t h = fl_hash32((uint32_t)k * 40503u + 17u), per = 6500u + h % 5200u, at = (t + (h >> 5) % 60000u) % per, tw;
        if (t < 9000u + (uint32_t)k * 130u)
            continue;
        i = (int32_t)((h >> 9) % 240u) + (fl_fsin((int32_t)(at / 6u) + (int32_t)(h >> 20)) * 9 >> 14);
        j = (int32_t)(at * 252u / per) - 6;
        tw = (at / 45u + (h >> 11)) % 41u;
        if (tw < 3u && gld.end < 600) {          /* (a star, for a moment) */
            fb_hline(i - 1 - (int)tw, j, 3 + 2 * (int)tw, C_GOLD(1));
            fb_vline(i, j - 1 - (int)tw, 3 + 2 * (int)tw, C_GOLD(1));
            fb_pset(i, j, C_GOLD(0));
        } else
            fb_rect(i, j, h & 1u ? 2 : 1, h & 1u ? 2 : 1, GLD_ST[clampi((tw < 12u ? 2 : 4) + (int)(h >> 30) + gld.end / 200, 0, 8)]);
    }
}

/* ------------------------------------------------------------ the night --- */
/* the plant's picture ends in the middle of the dark: what it stands on there is a little island, not green as its stem,
 * that fades away under it */
static void ngt_island(int y0)
{
    int i, j;
    for (i = -31; i <= 31; i++) {
        int top = 7 + i * i / 80 - (int)(fl_hash32((uint32_t)(i + 99)) % 7u < 3u) * (1 + (i & 1)), deep = 10 - i * i / 100;
        for (j = 0; j < deep; j++)
            if (17 - j * 16 / deep - (i < 0 ? -i : i) / 3 > fl_bayer[(j & 3) * 4 + (i & 3)])
                fb_rect(120 + 2 * i, y0 + 2 * (FLH - 10 + top + j), 2, 2, FL_C(FL_R_ROSE, j < 2 ? 1 : j < 5 ? 2 : 3));
    }
}
static int ngt_draw(void)                        /* 1: this is all there is on the screen */
{
    if (ngt.gold > GLD_OUT)
        gld_draw(ngt.gold);
    else if (ngt_dark()) {
        fb_fill(FL_BG);
        flo.backdrop = FL_BD_NONE;               /* (all dark round it: a scene ended where the plant's picture does) */
        flora_render(&flo, &fl_cv);
        drn_head();                              /* (where they come to rest) */
        draw_plant(NGT_Y);
        ngt_island(NGT_Y);
        if (ngt_frog())
            frog_on(77, NGT_Y + 2 * FLH + 6, 0);
        ngt_flies();
    } else
        return 0;
    draw_battery(216, Y_TOP + 3, 1);
    cf_present();
    CFU_MARK(CFU_IDLE);
    return 1;
}
