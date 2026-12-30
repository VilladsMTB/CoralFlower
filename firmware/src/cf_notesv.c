/* SPDX-License-Identifier: GPL-3.0-only
 * Custom Edition: what sounds, as notes: a treble and a bass staff, on HOME (chords and Keys) and big in Simple. In thin
 * lines, the moon's light on the theme's sky, the heads in the colour of the flower that opens for the chord; they come
 * with the chord's name and fade with it. GLO > More > NOTES. Included by cf_screens.c. */
static const uint16_t NS_G[35] = {               /* the clefs, 12 across, the left dot the lowest bit */
    0x180, 0x1C0, 0x340, 0x360, 0x360, 0x360, 0x360, 0x360, 0x160, 0x1E0, 0x0E0, 0x0F0, 0x070, 0x078, 0x05C, 0x04E, 0x046, 0x043,
    0x0E3, 0x3F3, 0x65B, 0xC5B, 0xCDB, 0xCB3, 0xCA6, 0x68E, 0x3FC, 0x0F0, 0x080, 0x180, 0x18C, 0x19E, 0x19E, 0x0CC, 0x078};
static const uint16_t NS_F[16] = {0x0F8, 0x18C, 0x306, 0xB06, 0xB0E, 0x31E, 0x30C, 0x300, 0xB00, 0x980, 0x180, 0x0C0, 0x060, 0x030,
                                  0x01C, 0x006};
static const char NS_HEAD[5][8] = {"..aaa..", ".aaaab.", "aaaabbb", ".abbbb.", "..bbb.."};
/* a staff place counts letters, C4 28: the lowest that is written there; the highest (three little lines over it, big none) */
#define NS_LOW (z > 1 ? 18 : 17)
#define NS_HIGH (z > 1 ? 39 : 44)

static void ns_clef(int x, int y, const uint16_t *a, int h, int z, uint8_t c)
{
    int i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < 12; i++)
            if (a[j] >> i & 1)
                fb_rect(x + i * z, y + j * z, z, z, c);
}
static int ns_place(int n, const cf_spell_t *sp)
{
    int pc = n % 12, l = sp->letter[pc];
    return ((n - sp->acc[pc] - NAT_PC[l]) / 12 - 1) * 7 + l;
}
/* n notes, low to high, at x, the treble's top line at yt, w dots wide, z pixels a dot (2: Simple, one plain colour);
 * pale 0 .. 3: fading */
static void ns_draw(int x, int yt, int w, const uint8_t *note, int n, const cf_spell_t *sp, int z, int ramp, int pale)
{
    const uint8_t line = z > 1 ? FL_INK3 : FL_C(FL_R_SAND, pale > 1 ? 3 : 1 + pale), clef = z > 1 ? FL_INK : FL_C(FL_R_SAND, pale);
    int i, j, p, last = -99, side = 0, up = 0, r8 = 0, sl = -99, sx = 0;
    char b[4];
    for (; n && ns_place(note[0], sp) + up < NS_LOW; r8--)
        up += 7;
    for (; n && ns_place(note[n - 1], sp) + up > NS_HIGH && ns_place(note[0], sp) + up - 7 >= NS_LOW; r8++)
        up -= 7;
    for (i = 0; i < 10; i++) {
        int y = yt + (i < 5 ? i * 6 : 6 + i * 6) * z;
        for (j = 0; j < w * z; j++) {
            int left = w * z - j;                /* (it fades away to the right) */
            if (z < 2 && (left < 6 ? j & 3 : left < 14 && j & 1))
                continue;
            fb_pset(x + j, y, line);
            if (z < 2)
                fb_pset(x + j, y + 1, FL_BG);
        }
    }
    fb_rect(x, yt, 1, 60 * z + 1, line);
    for (p = z > 1; p < 2; p++) {                /* (over a picture: their shadow first) */
        ns_clef(x + 4 * z - p * z, yt - 3 * z - p * z, NS_G, 35, z, p ? clef : FL_BG);
        ns_clef(x + 4 * z - p * z, yt + 37 * z - p * z, NS_F, 16, z, p ? clef : FL_BG);
    }
    if (r8)                                      /* written an octave (or two) from where it sounds */
        fb_text_halo(&CF_FONT_UI, z > 1 && r8 > 0 ? x + 70 : x + 3 * z, r8 < 0 ? yt + (z > 1 ? 106 : 61) : z > 1 ? yt - 12 : yt - 16,
                     r8 == 1 ? "8va" : r8 > 0 ? "15ma" : r8 == -1 ? "8vb" : "15mb", FL_INK2, FL_BG, 1);
    for (i = 0; i < n; i++) {
        int s = ns_place(note[i], sp) + up, y = yt + (38 - s) * 3 * z, nx, a = sp->acc[note[i] % 12];
        side = s - last < 2 && !side;            /* (a second, or F and F#: beside the one under it) */
        last = s;
        nx = x + (w - 22 + (side ? 7 : 0)) * z;
        for (j = 16; j >= s; j -= 2)             /* its own little lines, under, between and over the staves */
            fb_rect(nx - 2 * z, yt + (38 - j) * 3 * z, 11 * z, 1, line);
        for (j = 40; j <= s; j += 2)
            fb_rect(nx - 2 * z, yt + (38 - j) * 3 * z, 11 * z, 1, line);
        if (s == 28)
            fb_rect(nx - 2 * z, y, 11 * z, 1, line);
        for (p = z > 1; p < 2; p++)
            for (j = 0; j < 35; j++) {
                char c = NS_HEAD[j / 7][j % 7];
                int hx = nx + j % 7 * z, hy = y + (j / 7 - 2) * z, q = c - 'a' + pale;
                if (c == '.')
                    continue;
                if (!p)
                    fb_rect(hx - 1, hy - 1, 3, 3, FL_BG);
                else
                    fb_rect(hx, hy, z, z, z > 1 ? C_ACC(0) : FL_C(ramp, q > 3 ? 3 : q));
            }
        if (a) {
            fb_signs(a > 1 ? "##" : a > 0 ? "#" : a < -1 ? "bb" : "b", b, sizeof b);
            j = fb_text_w(&CF_FONT_UI, b, z);
            sx = s - sl < 3 && !sx ? j + z : 0;  /* (two signs close: the upper one further out) */
            sl = s;
            fb_text_halo(&CF_FONT_UI, x + (w - 23) * z - j - sx, y - 7 * z, b, clef, FL_BG, z);
        }
    }
}

/* what is up: as the name says it (cf_screens.c name_set) */
static struct { uint8_t n, note[CF_MAX_NOTES]; cf_spell_t sp; } nsv;
static void ns_set(uint32_t root, uint32_t mask, int named, uint32_t n, const uint8_t *note, const cf_spell_t *sp)
{
    uint32_t i, j;
    cf_spell_t own;
    nsv.sp = *sp;
    if (named) {                                 /* a chord: spelled as in its own key, so its notes stand in thirds; where that
                                                  * has another name for the root than the one shown, as the name has it */
        fnd_spell((int)(root % 12u), mask, &own);
        if (own.letter[root % 12u] == sp->letter[root % 12u])
            nsv.sp = own;
    }
    for (nsv.n = 0, i = 0; i < n && i < CF_MAX_NOTES; i++) {
        for (j = nsv.n; j && nsv.note[j - 1u] > note[i]; j--)
            nsv.note[j] = nsv.note[j - 1u];
        nsv.note[j] = note[i];
        nsv.n++;
    }
}
static int ns_on(void) { return !(cx.how & CX_NONOTES); }
/* Simple: the name as big as there is room for at the left, the notes' names under it, the staves at the right, always
 * in the same places. n 0: nothing sounds (the key, pale) */
static const char *sp_single;                    /* (a name that is the notes' own already) */
static void ns_big(const char *name, const uint8_t *note, int n, const cf_spell_t *sp)
{
    char b[20] = {0}, *c, d[4];
    int i, z, w = 0, y;
    fb_signs(name, b, sizeof b);
    for (c = b + 1; b[0] && *c && *c != '/'; c++)   /* (a bass of its own: under it) */
        ;
    d[0] = *c;
    *c = 0;
    z = clampi(116 / (fb_text_w(&CF_FONT_UI, b, 1) + 1), 1, 4);
    y = Y_VIEW + (d[0] ? 46 : 58) - 8 * z;
    fb_text(&CF_FONT_UI, 8, y, b, n ? FL_INK : FL_BG3, z);
    if (d[0]) {
        *c = d[0];
        fb_text(&CF_FONT_UI, 10, y + 16 * z - 2, c, FL_INK2, 2);
    }
    y = Y_VIEW + 94;
    for (i = 0; i < n && name != sp_single; i++) {
        cf_pc_name(note[i] % 12u, sp, d);
        if (w > 100)
            w = 0, y += 15;
        w += fb_text(&CF_FONT_UI, 10 + w, y, d, FL_INK2, 1) + 7;
    }
    ns_draw(134, Y_VIEW + 11, 49, note, n, sp, 2, 0, 0);
}
static void ns_home(int pale)
{
    if (ns_on() && nsv.n)
        ns_draw(8, Y_VIEW + 48, 62, nsv.note, nsv.n, &nsv.sp, 1, flo.key_ramp, pale);
}