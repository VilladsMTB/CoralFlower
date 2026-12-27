/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower: the screen as an indexed framebuffer.
 *
 * 240 x 240 bytes, one palette index a pixel, in the POOL room gfx.c's canvas had (the two are never used at the
 * same time: gfx.c draws only the crash, update and SAFE MODE screens, after which CoralFlower's UI does not run).
 * Every frame the screens draw the whole picture; cf_present() hashes it in 8 x 8 tiles and sends only the tiles
 * that changed, as RGB565 through two DMA buffers (one converts while the other goes out). The panel's SPI link
 * moves a full screen in ~77 ms; the plant animates its own region and the rest costs nothing while it stays still.
 * (Custom Edition: the tiles were 16 x 16. A thin moving line fills few of its tile's pixels: a quarter less to send
 * on the DRONE, half as much on HOME, for a window of ~10 us more a run.)
 * A palette change (a colour theme) resends everything.
 *
 * Drawing: rectangles, lines, pixel-font text at 1x or 2x, and the flora canvas blown up 2x. No blending: the
 * look is pixel art. Included after gfx.c (its canvas), lcd.c and flora.
 */
#include "cf_fonts.h"

#define FB_W 240
#define FB_H 240
#define FB_TS 8
#define FB_TX (FB_W / FB_TS)                      /* (30: a row's changed tiles are the bits of a word) */
#define FB_TY (FB_H / FB_TS)
#define FB_PAL 128                                /* (0..63 the picture, on from there the themes' swatches) */
#define FB_LIT 128                                /* a pixel | this: as a firefly lights it in the dark (cf_state.h) */

_Static_assert(sizeof(cv_px) >= FB_W * FB_H, "cf_fb: the framebuffer lives in gfx.c's canvas (CV_ROWS 120)");
#define fb ((uint8_t *)cv_px)
typedef uint32_t __attribute__((may_alias)) fb_quad_t;   /* four pixels of it, from a column that is a multiple of 4; */
typedef uint16_t __attribute__((may_alias)) fb_pair_t;   /* .. two, from an even one */

static uint16_t fb_lut[FB_PAL + FB_LIT] __attribute__((section(".ble_bss"), aligned(4)));   /* index -> RGB565, byte-
                                                  * swapped as the panel takes it */
static uint32_t fb_hash[FB_TX * FB_TY] __attribute__((section(".pool")));
#define FB_DMA (FB_W * FB_TS / 2)                 /* (half a row of tiles; a wider run of them goes out in two) */
static uint16_t fb_dma[2][FB_DMA] __attribute__((section(".pool"), aligned(4)));
static uint8_t fb_full = 1;                       /* resend every tile at the next present */
static uint32_t fb_tiles_sent;                    /* diagnostics: tiles sent since power-on */
static int16_t fb_cx0, fb_cy0, fb_cx1 = FB_W, fb_cy1 = FB_H;   /* the clip rectangle */

#include "cf_render_diag.h"
#ifndef CF_PUMP
#define CF_PUMP() ((void)0)                       /* the keys read between tile rows (cf_ui.c) */
#endif

static void fb_ink(uint32_t i, uint32_t c)        /* index i shows 0xRRGGBB from now on */
{
    uint32_t v = ((c >> 8) & 0xF800u) | ((c >> 5) & 0x07E0u) | ((c >> 3) & 0x001Fu);
    uint16_t s = (uint16_t)(((v >> 8) & 0xFFu) | ((v & 0xFFu) << 8));
    if (fb_lut[i] != s) {
        fb_lut[i] = s;
        fb_full = 1;
    }
}

static void fb_clip(int x0, int y0, int x1, int y1)
{
    fb_cx0 = (int16_t)(x0 < 0 ? 0 : x0);
    fb_cy0 = (int16_t)(y0 < 0 ? 0 : y0);
    fb_cx1 = (int16_t)(x1 > FB_W ? FB_W : x1);
    fb_cy1 = (int16_t)(y1 > FB_H ? FB_H : y1);
}
static void fb_unclip(void) { fb_clip(0, 0, FB_W, FB_H); }

static inline void fb_pset(int x, int y, uint8_t c)
{
    if (x >= fb_cx0 && x < fb_cx1 && y >= fb_cy0 && y < fb_cy1)
        fb[y * FB_W + x] = c;
}

static void fb_rect(int x, int y, int w, int h, uint8_t c)
{
    int x1 = x + w, y1 = y + h, i, j;
    if (x < fb_cx0)
        x = fb_cx0;
    if (y < fb_cy0)
        y = fb_cy0;
    if (x1 > fb_cx1)
        x1 = fb_cx1;
    if (y1 > fb_cy1)
        y1 = fb_cy1;
    if (x >= x1)
        return;
    for (j = y, w = x1 - x; j < y1; j++) {
        uint8_t *p = fb + j * FB_W + x;
        if (w > 15)
            memset(p, c, (unsigned)w);           /* (by words: libc.c) */
        else
            for (i = 0; i < w; i++)
                p[i] = c;
    }
}
static void fb_fill(uint8_t c) { fb_rect(0, 0, FB_W, FB_H, c); }
static void fb_hline(int x, int y, int w, uint8_t c) { fb_rect(x, y, w, 1, c); }
static void fb_vline(int x, int y, int h, uint8_t c) { fb_rect(x, y, 1, h, c); }
static void fb_frame(int x, int y, int w, int h, uint8_t c)
{
    fb_hline(x, y, w, c);
    fb_hline(x, y + h - 1, w, c);
    fb_vline(x, y, h, c);
    fb_vline(x + w - 1, y, h, c);
}
/* a pixel-art rounded box: the corner pixels left out (r 1) or a 2-step corner (r 2) */
static void fb_rbox(int x, int y, int w, int h, int r, uint8_t c)
{
    if (r <= 0 || w < 4 || h < 4) {
        fb_rect(x, y, w, h, c);
        return;
    }
    fb_rect(x + r, y, w - 2 * r, h, c);
    fb_rect(x, y + r, r, h - 2 * r, c);
    fb_rect(x + w - r, y + r, r, h - 2 * r, c);
    if (r >= 2) {
        fb_rect(x + 1, y + 1, 1, 1, c);
        fb_rect(x + w - 2, y + 1, 1, 1, c);
        fb_rect(x + 1, y + h - 2, 1, 1, c);
        fb_rect(x + w - 2, y + h - 2, 1, 1, c);
    }
}
static void fb_rframe(int x, int y, int w, int h, uint8_t c)
{
    fb_hline(x + 1, y, w - 2, c);
    fb_hline(x + 1, y + h - 1, w - 2, c);
    fb_vline(x, y + 1, h - 2, c);
    fb_vline(x + w - 1, y + 1, h - 2, c);
}
static void fb_line(int x0, int y0, int x1, int y1, uint8_t c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        int e2 = 2 * e;                          /* (taken once: both steps test the same error) */
        fb_pset(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        if (e2 >= dy) {
            e += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            e += dx;
            y0 += sy;
        }
    }
}
/* three pixels in four of h lines from y to c: a dimming of what is there */
static void fb_veil(int y, int h, uint8_t c)
{
    fb_quad_t *p;
    int i;
    for (; h > 0; h--, y++) {
        if (y & 1) {
            fb_hline(0, y, FB_W, c);
            continue;
        }
        p = (fb_quad_t *)(fb + y * FB_W);
        for (i = 0; i < FB_W / 4; i++)
            p[i] = (p[i] & 0x00FF00FFu) | (uint32_t)c << 8 | (uint32_t)c << 24;
    }
}

/* ------------------------------------------------------------------ text --- */
static int fb_glyph(const cf_font_t *f, uint8_t ch, int x, int y, uint8_t c, int s)
{
    const cf_glyph_t *g = &f->g[ch];
    const uint8_t *b;
    int r, i, adv = g->adv;
    if (!adv) {
        if (ch >= 'a' && ch <= 'z' && f->g[ch - 32].adv)   /* the micro face has few lower-case letters */
            return fb_glyph(f, (uint8_t)(ch - 32), x, y, c, s);
        return 0;
    }
    b = f->bits + g->off;
    if (s <= 2 && x >= fb_cx0 && y >= fb_cy0 && x + 8 * s <= fb_cx1 && y + f->h * s <= fb_cy1) {   /* (all of it in sight) */
        uint8_t *p = fb + y * FB_W + x, *q;
        for (r = 0; r < f->h; r++, p += s * FB_W) {
            uint32_t row = b[r];
            for (q = p; row; row = row << 1 & 0xFFu, q += s)
                if (row & 0x80u) {
                    q[0] = c;
                    if (s > 1)
                        q[1] = q[FB_W] = q[FB_W + 1] = c;
                }
        }
        return adv * s;
    }
    for (r = 0; r < f->h; r++) {
        uint8_t row = b[r];
        for (i = 0; row; i++, row = (uint8_t)(row << 1))
            if (row & 0x80u) {
                if (s == 1)
                    fb_pset(x + i, y + r, c);
                else
                    fb_rect(x + i * s, y + r * s, s, s, c);
            }
    }
    return adv * s;
}
/* text at (x, y = the top of the font's cell); '#' and 'b' after a note letter can be drawn as sharp and flat signs
 * by passing them as 0x80 / 0x81. Returns the width */
static int fb_text(const cf_font_t *f, int x, int y, const char *s, uint8_t c, int scale)
{
    int x0 = x;
    while (*s)
        x += fb_glyph(f, (uint8_t)*s++, x, y, c, scale);
    return x - x0;
}
static int fb_text_w(const cf_font_t *f, const char *s, int scale)
{
    int w = 0;
    for (; *s; s++) {
        uint8_t ch = (uint8_t)*s;
        int a = f->g[ch].adv;
        if (!a && ch >= 'a' && ch <= 'z')
            a = f->g[ch - 32].adv;
        w += a * scale;
    }
    return w;
}
static int fb_text_c(const cf_font_t *f, int cx, int y, const char *s, uint8_t c, int scale)
{
    return fb_text(f, cx - fb_text_w(f, s, scale) / 2, y, s, c, scale);
}
static int fb_text_r(const cf_font_t *f, int xr, int y, const char *s, uint8_t c, int scale)
{
    return fb_text(f, xr - fb_text_w(f, s, scale), y, s, c, scale);
}
/* text with a one-pixel halo (readable over the plant): first the halo of it all, each run of a row a pixel wider on
 * every side, then the text */
static int fb_text_halo(const cf_font_t *f, int x, int y, const char *s, uint8_t c, uint8_t halo, int scale)
{
    const char *t;
    int at = x, r, i, j;
    for (t = s; *t; t++) {
        const cf_glyph_t *g = &f->g[(uint8_t)*t];
        if (!g->adv && *t >= 'a' && *t <= 'z')
            g = &f->g[(uint8_t)*t - 32];
        for (r = 0; g->adv && r < f->h; r++) {
            uint32_t row = f->bits[g->off + r];
            for (i = 0; i < 8; i = j + 1) {
                for (j = i; row << j & 0x80u; j++)
                    ;
                if (j > i)
                    fb_rect(at + i * scale - 1, y + r * scale - 1, (j - i) * scale + 2, scale + 2, halo);
            }
        }
        at += g->adv * scale;
    }
    return fb_text(f, x, y, s, c, scale);
}

/* a note name with real sharp / flat signs ("F#" -> F + 0x80) into b (8 bytes) */
static void fb_signs(const char *in, char *b, uint32_t n)
{
    uint32_t k = 0;
    int i;
    for (i = 0; in[i] && k + 1 < n; i++) {
        char ch = in[i];
        if (i > 0 && ch == '#')
            ch = (char)0x80;
        else if (i > 0 && ch == 'b' && (in[i - 1] == 'b' || (in[i - 1] >= 'A' && in[i - 1] <= 'G')))
            ch = (char)0x81;
        b[k++] = ch;
    }
    b[k] = 0;
}

/* ------------------------------------------------------------ the plant --- */
/* the flora canvas (w x h indices, FB_W / 2 wide) at 2x into the framebuffer from line y */
static void fb_blit2x(int y, const uint8_t *src, int h)
{
    fb_quad_t *d = (fb_quad_t *)(fb + y * FB_W);
    int i, j;
    for (j = 0; j < h; j++, d += FB_W / 4)
        for (i = 0; i < FB_W / 4; i++, d++, src += 2) {
            uint32_t v = src[0] | (uint32_t)src[1] << 16;
            d[0] = d[FB_W / 4] = v | v << 8;
        }
}

/* ------------------------------------------------------------- present --- */
static uint32_t fb_tile_hash(const uint8_t *p)
{
    const fb_quad_t *q = (const fb_quad_t *)p;
    uint32_t h = 2166136261u;
    int r;
    for (r = 0; r < FB_TS; r++, q += FB_W / 4) {
        /* (the shift brings each word's high byte down: with the multiply alone a change there only ever reached the
         * hash's top byte, where two rows' changes could cancel, and a tile's right column was then not sent: a stale
         * line on the panel) */
        h = (h ^ q[0]) * 16777619u;
        h = (h ^ h >> 15 ^ q[1]) * 16777619u;
        h ^= h >> 15;
    }
    return h;
}

static void cf_present(void)
{
    int tx, ty, which = 0;
    CFR_COMPOSE_END();
    for (ty = 0; ty < FB_TY; ty++) {
        const uint8_t *row = fb + ty * FB_TS * FB_W;
        uint32_t *was = &fb_hash[ty * FB_TX], dirty = 0;
#if CF_EVENT_DIAG
        uint32_t changed = 0;
#endif
        for (tx = 0; tx < FB_TX; tx++) {
            uint32_t h = fb_tile_hash(row + tx * FB_TS);
#if CF_EVENT_DIAG
            /* Strictly inside HOME's flora: rows16..143. No keycap/popup
             * refresh counted as animation, and no second pixel-hash pass. */
            if (ty >= 16 / FB_TS && ty < 144 / FB_TS && h != was[tx])
                changed |= 1u << tx;
#endif
            if (fb_full || h != was[tx]) {
                was[tx] = h;
                dirty |= 1u << tx;
            }
        }
        for (tx = 0; dirty >> tx; tx++) {
            int t0 = tx, w, n, y, r, i;
            const uint8_t *s = row + tx * FB_TS;
            if (!(dirty >> tx & 1u))
                continue;
            while (dirty >> tx & 1u)             /* (up to the first tile that stays as it is) */
                tx++;
            w = (tx - t0) * FB_TS;
            n = w * FB_TS > FB_DMA ? FB_TS / 2 : FB_TS;
            for (y = 0; y < FB_TS; y += n, which ^= 1) {
                uint16_t *d = fb_dma[which];
                for (r = 0; r < n; r++, s += FB_W - w)
                    for (i = 0; i < w; i++)
                        *d++ = fb_lut[*s++];
                lcd_blit((uint32_t)(t0 * FB_TS), (uint32_t)(ty * FB_TS + y), (uint32_t)w, (uint32_t)n, fb_dma[which]);
            }
#if CF_EVENT_DIAG
            if (changed & (((1u << (tx - t0)) - 1u) << t0)) CFR_SUBMITTED();
#endif
            fb_tiles_sent += (uint32_t)(tx - t0);
        }
        if (dirty)
            CF_PUMP();
    }
    fb_full = 0;
    CFR_FRAME_END();
}
