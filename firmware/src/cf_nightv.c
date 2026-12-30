/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower, Custom Edition: the garden's pictures (cf_night.c): the night and its fireflies, the frog,
 * GLOBAL > Garden. Included by cf_screens.c after cf_loopv.c. */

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
    if (!cf_dark || cf_bare)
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
    uint32_t t = cu.now - ngt.hop, at = t < 280u ? ngt.hop : cu.now, h = fl_hash32(at / 2300u + 11u) >> 4 & 7u, b = at % 2300u;
    uint32_t eye = h < 3u ? 1u : h < 5u ? h - 1u : 0u;   /* (in the air it looks where it looked as it left) */
    int up = t < 280u ? (int)(t * (280u - t) / 1960u) & ~1 : 0, p, i, j;   /* (10 px) */
    if (t >= 280u && b < 250u)                   /* (a blink begins and ends half down) */
        eye = b - 60u < 130u ? 4u : 1u;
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
    if (ngt_dark()) {
        fb_fill(FL_BG);
        if (cf_bare)
            goto dark;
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
dark:
    draw_battery(216, Y_TOP + 3, 1);
    cf_present();
    CFU_MARK(CFU_IDLE);
    return 1;
}
