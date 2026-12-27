/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the live effects' sound (cf_liveui.c has the hands, cf_livev.c the picture): sixteen things
 * to do to all that sounds for as long as a key is held, eight with its time and eight with its tone, one of each at once.
 *
 * TIME. The delay's line is lent for it (cr_fx.c xd_buf, 0.74 s): the echoes give way within 6 ms, then what is played goes
 * into the line and is heard from there: a slice of it over and over, backwards, at half or at twice its speed, or slower
 * and slower as a tape that stops. A slice is a note value; while a beat runs it lies on the beat. Every joint is a
 * crossfade of 3 ms. Let go, the line is cleared, a piece a block, and the delay begins again from silence.
 * TONE. A gate in eighths or sixteenths and a pump that go with the beat, a low pass that falls, a high pass that rises, a
 * telephone, few bits, silence.
 * LET GO, those that follow a line go back on it, as long as FADE says: the tape spins up again and half speed runs faster
 * till they are just where the music is, DIVE and RISE glide home, telephone and bits fade. The others end at once.
 * Without a beat the clock starts with the key. Included after cf_fx.c, runs in its chain (cf_fx_chain), last. */

enum { LV_L4 = 1, LV_L8, LV_L16, LV_L32, LV_BACK, LV_SLOW, LV_FAST, LV_STOP };
enum { LV_GATE8 = 1, LV_GATE16, LV_PUMP, LV_DIVE, LV_RISE, LV_PHONE, LV_BITS, LV_CUT };
#define LV_X 128u                                 /* a joint, in samples */
#define LV_HUSH 8u                                /* blocks the echoes take to give way */
#define LV_NOW 32767                              /* a reader's step: none, it is the sound as it comes */
#define LV_STOPS 32768u                           /* the tape stands still after so many samples */
static volatile uint8_t lv_time, lv_tone;         /* what is held (cf_liveui.c), 0 nothing */
static volatile uint8_t lv_fade = 2;              /* let go: how long some take to end, in half beats: 0, 1, 2, 4, 8 */
typedef struct { uint32_t p; int32_t d, g; } lv_rd_t;   /* who reads the line: where, its step, how loud (all Q12) */
static struct {
    uint32_t ph, g24, beat;                       /* the beat: 1 << 24 is one; the transport's place; a beat in samples */
    uint32_t w, cnt, start, end, left, s, at;     /* the line: where it is written; samples since; where the loop begins and
                                                   * the writing ends; to the slice's end, a slice; the loop's place */
    lv_rd_t a, b;                                 /* the one heard, and the one before it on its way out */
    uint32_t x, clr;                              /* .. how far; how much of the line is cleared */
    uint32_t go, bt;                              /* DIVE, RISE: how far, Q20; BITS: the sample held */
    int32_t cut, m, held[2], s2[2][2][2];         /* what is taken from the level (Q15), the filters' share (of 128) */
    uint32_t spin, len;                           /* the tape on its way back: so long, of so long (0: it is not), .. */
    int32_t v0, va;                               /* .. from this speed, its rise (Q12) */
    uint8_t own, hush, what, tone, bits;          /* the line: 0 the delay's, 1 it gives way, 2 ours, 3 being cleared; .. a
                                                   * slice as lv_line has it */
} lv __attribute__((section(".pool")));

static int lv_lent(void) { return lv.own > 1u; }
static void lv_hush(uint32_t n)                   /* the delay's own echoes, on their way out and back */
{
    int32_t k = 256 - lv.hush * 32, d = lv.own ? lv.hush < LV_HUSH : -(lv.hush > 0);
    uint32_t i;
    if (!(lv.own | lv.hush))
        return;
    lv.hush = (uint8_t)(lv.hush + d);
    for (i = 0; i < n; i++) {
        k -= d;
        cfx.wl[i] = CFX_MUL(cfx.wl[i], k, 8);
        cfx.wr[i] = CFX_MUL(cfx.wr[i], k, 8);
    }
}
static uint32_t lv_line(uint32_t bits)            /* samples to the beat's next line: 24 a beat, 23 an eighth, 22 .. */
{
    uint32_t cell = 1u << bits;
    return ((cell - (lv.ph & (cell - 1u))) >> 12) * lv.beat >> 12;
}
static void lv_to(uint32_t p, int32_t d)          /* from here on this is heard */
{
    lv.b = lv.a;
    lv.a.p = p << 12;
    lv.a.d = d;
    lv.a.g = 4096;
    lv.x = 0;
}
static void lv_edge(void)                         /* a slice is over: where the next is read, and how long */
{
    uint32_t n = lv.s;
    if (lv.what <= LV_L32) {
        lv_to(lv.at, 4096);
    } else if (lv.what == LV_SLOW) {
        lv_to(lv.w - 1u, 2048);
        if (drb.grid && lv.cnt < 2u) {            /* (the first goes to the next beat, if that is not too near) */
            uint32_t t = lv_line(24);
            n = t < n / 4u ? t + n : t;
        }
    } else if (lv.what == LV_STOP) {
        lv_to(lv.w - 1u, 4096);
        n = 0;
    } else {                                      /* what was just played: half a slice while there is no more, or off its
                                                   * line */
        int back = lv.what == LV_BACK;
        if ((drb.grid && (lv.ph + (1u << (lv.bits - 2u))) >> (lv.bits - 1u) & 1u) || lv.cnt < (back ? n : 2u * n) + LV_X)
            n /= 2u;
        lv_to(lv.w - (back ? 1u : 2u * n), back ? -4096 : 8192);
        lv.a.p += back ? 0u : 2048u;              /* (between two samples: the top octave goes, it would fold) */
    }
    lv.left = n;
}
static void lv_begin(uint32_t what)               /* another one: what is played goes into the line from here */
{
    static const uint8_t PART[8] = {0, 1, 2, 3, 1, 0, 2, 0};   /* a slice is a beat >> this */
    uint32_t k = PART[(what - 1u) & 7u], s, t;
    const int loop = what <= LV_L32;
    while (s = lv.beat >> k, (loop ? s : what == LV_SLOW ? s / 2u : 2u * s) > XD_N - 4u * LV_X)
        k++;                                      /* (a slow tempo: what the line holds) */
    lv.s = s;
    lv.bits = (uint8_t)(24u - k);
    if (loop && lv.what && lv.what <= LV_L32 && (lv.cnt < lv.end || lv.start + s + LV_X <= lv.end)) {
        /* from loop to loop: the same place, longer or shorter, in step */
        t = lv.cnt < lv.start ? lv.start - lv.cnt + s : s - (lv.cnt - lv.start) % s;
        lv.left = t <= LV_X ? t + s : t;
        if (lv.cnt < lv.end)
            lv.end = lv.start + s + LV_X > lv.cnt ? lv.start + s + LV_X : lv.cnt;
        lv.what = (uint8_t)what;
        return;
    }
    lv.what = (uint8_t)what;
    lv.cnt = lv.start = 0;
    lv.end = ~0u;
    t = drb.grid ? lv_line(what == LV_L32 ? 21 : 22) : 0;
    if (loop) {                                   /* (it begins a little before the line: a stroke there is whole) */
        lv.start = t > LV_X + 64u ? t - LV_X - 64u : 0;
        lv.at = lv.w + lv.start;
        lv.left = lv.start + s;
        lv.end = lv.left + LV_X;
    } else if (what == LV_SLOW || what == LV_STOP) {
        lv.left = 1;
        return;
    } else {
        uint32_t need = what == LV_BACK ? s / 2u : s;
        for (lv.left = t ? t : need; lv.left < need + LV_X + 8u;)
            lv.left += s / 2u;
    }
    if (lv.a.d != LV_NOW)
        lv_to(0, LV_NOW);
}
static void lv_read(lv_rd_t *v, int32_t *x)       /* x: the sound as it comes, or what v reads; and v a step on */
{
    uint32_t i = v->p >> 12 & XD_M, j = (i + 1u) & XD_M, c;
    int32_t f = (int32_t)(v->p & 4095u);
    if (v->d == LV_NOW)
        return;
    for (c = 0; c < 2u; c++) {
        int32_t y = xd_buf[c][i];
        x[c] = ((y * 4096 + (xd_buf[c][j] - y) * f) >> 11) * v->g >> 12;
    }
    v->p += (uint32_t)v->d;
}
/* half speed or a stopped tape let go: from its speed v0 to 1 and, on the way, faster than that, so that it has caught up
 * with the music as it gets there: v0 + a u + b u u, u from 0 to 1, whose mean is 1 + lag / len */
static int lv_back(void)                          /* 0: at once */
{
    uint32_t t = lv.beat * lv_fade / 2u, lag;
    if (!t || (lv.what != LV_SLOW && lv.what != LV_STOP))
        return 0;
    if (lv.what == LV_STOP && lv.cnt >= LV_STOPS) {   /* (it stood still: from here on) */
        lv.a.p = (lv.w - 96u) << 12;
        lv.a.d = lv.a.g = 0;
    }
    lag = (lv.w - (lv.a.p >> 12)) & XD_M;
    if (lag > 26000u)
        return 0;
    if (t > (30000u - lag) * 6u)
        t = (30000u - lag) * 6u;
    if (t < 3u * lag)
        t = 3u * lag;
    lv.len = t;
    lv.spin = 0;
    lv.v0 = lv.a.d;
    lv.va = 4 * (4096 - lv.v0) + (int32_t)((6u * lag << 12) / t);
    lv.what = 0;
    lv.left = 0;
    return 1;
}
static void lv_spin(uint32_t n)
{
    int32_t u = (int32_t)(((lv.spin + n / 2u) << 12) / lv.len), lag = (int32_t)((lv.w - (lv.a.p >> 12) + 64u) & XD_M) - 64;
    if (u >= 4096 || (u > 2700 && lag < 48)) {
        lv.len = 0;
        lv_to(0, LV_NOW);
        return;
    }
    lv.spin += n;
    lv.a.d = lv.v0 + (lv.va * u >> 12) + ((4096 - lv.v0 - lv.va) * u >> 12) * u / 4096;
    lv.a.g = lv.a.d < 512 ? lv.a.d * 8 : 4096;
}
static void lv_play(int32_t *l, int32_t *r, uint32_t n)   /* a block through the line */
{
    uint32_t i, want = lv_time;
    if (lv.x == LV_X) {
        if (want) {
            if (want != lv.what || lv.len) {
                lv.len = 0;
                lv_begin(want);
            }
        } else if (lv.len) {
            lv_spin(n);
        } else if (lv.a.d != LV_NOW) {
            if (!lv_back()) {
                lv_to(0, LV_NOW);
                lv.left = 0;
            }
        } else {
            lv.own = 3;
            lv.clr = 0;
            return;
        }
    }
    if (lv.what == LV_STOP && lv.a.d != LV_NOW) {
        lv.a.d = lv.cnt < LV_STOPS ? (int32_t)((LV_STOPS - lv.cnt) >> 3) : 0;
        lv.a.g = lv.a.d < 512 ? lv.a.d * 8 : 4096;
    }
    for (i = 0; i < n; i++) {
        int32_t a[2], b[2], k;
        a[0] = b[0] = l[i];
        a[1] = b[1] = r[i];
        if (lv.cnt < lv.end) {
            for (k = 0; k < 2; k++) {
                int32_t y = a[k] >> 1;
                xd_buf[k][lv.w & XD_M] = (int16_t)(y < -32768 ? -32768 : y > 32767 ? 32767 : y);
            }
            lv.w++;
        }
        lv.cnt++;
        if (lv.left && !--lv.left)
            lv_edge();
        lv_read(&lv.a, a);
        if (lv.x < LV_X) {
            k = (int32_t)++lv.x;
            lv_read(&lv.b, b);
            a[0] = b[0] + CFX_MUL(a[0] - b[0], k, 7);
            a[1] = b[1] + CFX_MUL(a[1] - b[1], k, 7);
        }
        l[i] = a[0];
        r[i] = a[1];
    }
}
static void lv_colour(int32_t *l, int32_t *r, uint32_t n)
{
    uint32_t want = lv_tone, on, c, i, f;
    int32_t g = 0, d;
    if (want != lv.tone && !lv.m && !lv.cut) {    /* (the last one is quite gone: now the next) */
        lv.tone = (uint8_t)want;
        lv.go = 0;
        memset(lv.s2, 0, sizeof lv.s2);
    }
    on = want && want == lv.tone;
    /* those of the level */
    if (on && lv.tone <= LV_GATE16) {
        f = 1u << (24u - lv.tone);
        g = (lv.ph & (f - 1u)) < f / 8u * 5u ? 0 : 32768;
    } else if (on && lv.tone == LV_PUMP) {
        d = 32768 - (int32_t)((lv.ph & 0xFFFFFFu) >> 10) * 3;
        g = d > 0 ? (d * d >> 15) * 15 / 16 : 0;
    } else if (on && lv.tone == LV_CUT) {
        g = 32768;
    }
    d = g - lv.cut;
    d = (d > 8192 ? 8192 : d < -8192 ? -8192 : d) / (int32_t)n;   /* (from all to nothing in 3 ms) */
    if (d | lv.cut) {
        for (i = 0; i < n; i++) {
            lv.cut += d;
            l[i] -= CFX_MUL(l[i], lv.cut, 15);
            r[i] -= CFX_MUL(r[i], lv.cut, 15);
        }
    }
    if (!d)
        lv.cut = g;                               /* (what the division left) */
    /* those that need a filter, or fewer bits */
    if (lv.tone >= LV_DIVE && lv.tone <= LV_BITS) {
        const int glide = lv.tone == LV_DIVE || lv.tone == LV_RISE;
        int32_t a[3], at = 47 << 8, k = 12600, m = 0, to = 128;
        if (on) {
            f = glide ? (n << 20) / (2u * lv.beat) : 1u << 20;   /* (two beats long) */
            lv.go = lv.go + f > 1u << 20 ? 1u << 20 : lv.go + f;
        } else {                                  /* let go: back as it came, or fading; another one is waiting: at once */
            to = 0;                               /* (at once: the filter stays where it is while the sound takes its place) */
            if (!want && lv_fade) {
                f = (2u * n << 20) / (lv.beat * lv_fade);
                lv.go = lv.go > f ? lv.go - f : 0;
                to = !lv.go ? 0 : glide ? 128 : (int32_t)(lv.go >> 13);
            }
        }
        if (lv.tone == LV_DIVE)
            at = (90 << 8) - (int32_t)(lv.go * 77u >> 12);
        else if (lv.tone == LV_RISE)
            at = (int32_t)(lv.go * 58u >> 12);
        f = (uint32_t)at >> 8;
        cfx_tpt(CFX_G[f] + CFX_MUL(CFX_G[f + 1u] - CFX_G[f], at & 255, 8), k, a);
        for (c = 0; c < 2u; c++) {
            int32_t *b = c ? r : l, *w = c ? cfx.wr : cfx.wl;
            uint32_t t = lv.bt;
            for (i = 0; i < n; i++) {
                w[i] = b[i];
                if (lv.tone == LV_BITS) {
                    if (++t >= 5u) {
                        t = 0;
                        lv.held[c] = (b[i] + 512) & ~1023;
                    }
                    w[i] = lv.held[c];
                }
            }
            if (c)
                lv.bt = t;
            for (i = 0; i < 2u && lv.tone != LV_BITS; i++)
                cfx_svf(w, n, a, k, lv.tone == LV_DIVE ? 0 : lv.tone == LV_PHONE ? 1 : 2, lv.s2[c][i]);
            m = lv.m;
            for (i = 0; i < n; i++) {
                m += (m < to) - (m > to);
                b[i] += CFX_MUL((lv.tone == LV_PHONE ? w[i] + (w[i] >> 1) : w[i]) - b[i], m, 7);
            }
        }
        lv.m = m;
    }
}
/* ECHO backwards: a slice is a beat, a half or a quarter of one, what the delay's line has room for */
static void lv_slices(uint32_t bpm)
{
    uint32_t t = FS * 60u / bpm, bits = 24;
    for (; t > XD_RMAX; t >>= 1)
        bits--;
    xf.d_rt = t;
    xf.d_rg = drb.grid ? (((1u << bits) - (lv.ph & ((1u << bits) - 1u))) >> 12) * (FS * 60u / bpm) >> 12 : 0u;
}
static void lv_run(int32_t *l, int32_t *r, uint32_t n)
{
    uint32_t bpm = xf_bpm < 20u ? 20u : xf_bpm > 300u ? 300u : xf_bpm, any = lv_time | lv_tone | lv.own | lv.tone;
    if (drb.grid) {                               /* (the transport's: 24 a beat, and between them on its own) */
        if (lv.g24 != drb.g24)
            lv.ph = (lv.g24 = drb.g24) * 699051u;
    }
    if (cfx_back)
        lv_slices(bpm);
    if (!drb.grid && !any) {
        lv.ph = 0;
        return;
    }
    if (any) {
        lv.beat = FS * 60u / bpm;
        if (lv_time && lv.own != 2u) {            /* the line is wanted: at once if no echo sounds in it */
            if (lv.own == 3u || lv.hush == LV_HUSH || !xf.d_live) {
                lv.own = 2;
                lv.hush = LV_HUSH;
                lv.what = 0;
                lv.left = lv.len = 0;
                lv.end = 0;
                lv.a.d = LV_NOW;
                lv.x = LV_X;
            } else {
                lv.own = 1;
            }
        } else if (!lv_time && lv.own == 1u) {
            lv.own = 0;
        }
        if (lv.own == 2u)
            lv_play(l, r, n);
        if (lv.own == 3u) {
            for (uint32_t c = 0; c < 2u; c++)
                memset(&xd_buf[c][lv.clr], 0, 2048u * sizeof(int16_t));
            lv.clr += 2048u;
            if (lv.clr >= XD_N) {
                lv.own = lv.hush = 0;
                xf.d_live = 0;
                xf.d_lp[0] = xf.d_lp[1] = xf.d_hp[0] = xf.d_hp[1] = 0;
            }
        }
        lv_colour(l, r, n);
    }
    lv.ph += bpm * n * 6493u >> 10;
}
