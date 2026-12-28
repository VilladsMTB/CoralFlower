/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower: the ready beats (0.6; the owner, 2026-10-28: "Da, podkhodyat"). Rhythms of 1 or 2 bars, each for one TIME
 * SIG. Included by cf_out.c after cf_seqp.c. Custom Edition: they had a machine and a player of their own; now they are
 * what RHYTHM writes into a loop's drums (cf_loopui.c), and a loop's drums are a pattern's as any other.
 *
 * A rhythm is its drums' hits, one row a drum, beside each its bars as text ('x' a hit, '.' none): the
 * drums' grid of the metronome's beats x 4 steps (x 2 in a bar of more than 4 beats, sq_dsteps), as a pattern's
 * DRUMS. Written for CoralFlower from the common grooves of each style, no other instrument's patterns. */
enum { DM_K, DM_S, DM_C, DM_H, DM_O, DM_LT, DM_MT, DM_HT, DM_R, DM_B, DM_X };   /* (the lanes: cf_seqd.c SQ_NLANE) */
typedef struct {
    const char *name;            /* 9 letters at most: "Breakcore" fits the page's title and the plaque */
    uint8_t beats, bars;         /* its TIME SIG (cs.beats), its length */
    uint8_t kit, swing;          /* its own kit (SQ_KITS) and SWING (0..100 %, as a pattern's) */
    uint8_t bpm;                 /* the tempo its style lives at (LOOP says so, never sets it: the tempo is the user's) */
    uint8_t at, n;               /* its drums: n rows of DM_ROW from there */
} dm_rhythm_t;
typedef struct {
    uint8_t lane, lev;           /* the drum, its level, 0..100 % (a pattern's dlev) */
    uint16_t m[2];               /* its hits in each bar: bit i, step i (written out beside it) */
} dm_row_t;

/* the kits by name (SQ_KITS' order) */
enum { DMK_STD, DMK_808, DMK_909, DMK_TIGHT, DMK_BOOM, DMK_LOFI, DMK_HAND, DMK_CRUSH, DMK_XCLUB, DMK_XDEEP, DMK_XLOFI,
       DMK_XLIVE, DMK_XTECH, DMK_XBREAK };

/* 4/4: the owner's list for rc4 ("моя прошивка больше ориентирована на более современные жанры"; rc3's Rock, Bossa,
 * Reggae, Swing, Motown, Dub, Afro, Ballad, Punk, Disco, Trap and Samba gone; "Все, решу на слух": every one proposed
 * is in, the owner cuts by ear before the release). Pop and HipHop on X Lo-Fi, Funk on X Club with SWING 40 %, DnB on
 * X Tech with more in it than two steps (the owner's). rc7, the owner by ear on rc6: Footwork ("убрать"), Phonk
 * ("кринж"), TrapWaltz and AfroHouse out.
 * Custom Edition: Bossa, Tribal and Heart after them, for under a slow chord or the drone */
/* 4/4: 16 steps a bar */
/* Jersey club (the owner on rc6: "джерси не похож на джерси клаб бит"): its five-kick figure, two quarters, two
 * dotted eighths and an eighth (steps 1 5 9 12 15), a kick roll into the next bar; claps on 2 and 4; the bed squeak
 * as a rim answering on the off-beats; open hats on the "and"s */
/* (the owner on rc6: "поп рок в конец, не оч он как-то": the last of the 4/4 ones) */
/* the other TIME SIGs: modern takes (the owner's pick B for rc4: "3/4 trap-waltz, 6/8 afro-house, 5/4 and 7/4
 * math-rock, 2/4 baile"; rc3's Waltz, Jazz3, March, Polka, Five, Odd5, Blues, Bembe and Seven gone). A 6/8 bar is
 * 6 beats of 8ths: its tempo counts 8ths */
/* 3/4: 12 steps (Custom Edition, as 6/8 and Samba: rc7 left the two with none) */
/* 6/8: 12 steps */
/* 2/4: 8 steps */
/* 5/4: 10 steps (8ths) */
/* 7/4: 14 steps (8ths) */
static const dm_row_t DM_ROW[] = {
    /* Pop */
    {DM_K, 100, {0x0141, 0x0000}},   /* x.....x.x....... */
    {DM_S, 80, {0x1010, 0x0000}},   /* ....x.......x... */
    {DM_C, 60, {0x1010, 0x0000}},   /* ....x.......x... */
    {DM_H, 50, {0x5555, 0x0000}},   /* x.x.x.x.x.x.x.x. */
    /* Funk */
    {DM_K, 100, {0x0449, 0x1245}},   /* x..x..x...x..... x.x...x..x..x... */
    {DM_S, 90, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    {DM_R, 35, {0x4280, 0x2084}},   /* .......x.x....x. ..x....x.....x.. */
    {DM_H, 40, {0xFFFF, 0x3FFF}},   /* xxxxxxxxxxxxxxxx xxxxxxxxxxxxxx.. */
    {DM_O, 50, {0x0000, 0x4000}},   /* ................ ..............x. */
    /* HipHop */
    {DM_K, 100, {0x0281, 0x0401}},   /* x......x.x...... x.........x..... */
    {DM_S, 90, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    {DM_H, 50, {0x5555, 0x5555}},   /* x.x.x.x.x.x.x.x. x.x.x.x.x.x.x.x. */
    /* Lo-fi */
    {DM_K, 90, {0x0501, 0x0481}},   /* x.......x.x..... x......x..x..... */
    {DM_S, 75, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    {DM_H, 35, {0x5555, 0x3555}},   /* x.x.x.x.x.x.x.x. x.x.x.x.x.x.xx.. */
    /* House */
    {DM_K, 100, {0x1111, 0x0000}},   /* x...x...x...x... */
    {DM_C, 80, {0x1010, 0x0000}},   /* ....x.......x... */
    {DM_H, 35, {0xAAAA, 0x0000}},   /* .x.x.x.x.x.x.x.x */
    {DM_O, 60, {0x4444, 0x0000}},   /* ..x...x...x...x. */
    /* Garage */
    {DM_K, 100, {0x0481, 0x0000}},   /* x......x..x..... */
    {DM_S, 85, {0x1010, 0x0000}},   /* ....x.......x... */
    {DM_H, 40, {0xDDDD, 0x0000}},   /* x.xxx.xxx.xxx.xx */
    /* Techno */
    {DM_K, 100, {0x1111, 0x0000}},   /* x...x...x...x... */
    {DM_C, 70, {0x1010, 0x0000}},   /* ....x.......x... */
    {DM_H, 40, {0x3333, 0x0000}},   /* xx..xx..xx..xx.. */
    {DM_O, 55, {0x4444, 0x0000}},   /* ..x...x...x...x. */
    {DM_R, 45, {0x4208, 0x0000}},   /* ...x.....x....x. */
    /* Break */
    {DM_K, 100, {0x0C05, 0x0405}},   /* x.x.......xx.... x.x.......x..... */
    {DM_S, 90, {0x9290, 0x4290}},   /* ....x..x.x..x..x ....x..x.x....x. */
    {DM_H, 50, {0x5555, 0x5555}},   /* x.x.x.x.x.x.x.x. x.x.x.x.x.x.x.x. */
    /* Jungle */
    {DM_K, 100, {0x0401, 0x0404}},   /* x.........x..... ..x.......x..... */
    {DM_S, 90, {0x2850, 0x5290}},   /* ....x.x....x.x.. ....x..x.x..x.x. */
    {DM_R, 35, {0x8142, 0x1021}},   /* .x....x.x......x x....x......x... */
    {DM_H, 30, {0xFFFF, 0xFFFF}},   /* xxxxxxxxxxxxxxxx xxxxxxxxxxxxxxxx */
    {DM_X, 40, {0x0001, 0x0000}},   /* x............... ................ */
    /* DnB */
    {DM_K, 100, {0x0401, 0x2405}},   /* x.........x..... x.x.......x..x.. */
    {DM_S, 95, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    {DM_R, 35, {0x4280, 0x8084}},   /* .......x.x....x. ..x....x.......x */
    {DM_H, 45, {0x5D5D, 0x55D5}},   /* x.xxx.x.x.xxx.x. x.x.x.xxx.x.x.x. */
    {DM_X, 40, {0x0001, 0x0000}},   /* x............... ................ */
    /* Breakcore */
    {DM_K, 100, {0x1445, 0x2251}},   /* x.x...x...x.x... x...x.x..x...x.. */
    {DM_S, 90, {0xA990, 0xDA54}},   /* ....x..xx..x.x.x ..x.x.x..x.xx.xx */
    {DM_H, 35, {0xFFFF, 0xFFFF}},   /* xxxxxxxxxxxxxxxx xxxxxxxxxxxxxxxx */
    {DM_X, 40, {0x0001, 0x0000}},   /* x............... ................ */
    /* Jersey */
    {DM_K, 100, {0x4911, 0xE911}},   /* x...x...x..x..x. x...x...x..x.xxx */
    {DM_C, 85, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    {DM_R, 55, {0x4040, 0x4440}},   /* ......x.......x. ......x...x...x. */
    {DM_O, 35, {0x4444, 0x0444}},   /* ..x...x...x...x. ..x...x...x..... */
    /* Hyperpop */
    {DM_K, 100, {0x0441, 0x0541}},   /* x.....x...x..... x.....x.x.x..... */
    {DM_C, 90, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    {DM_H, 40, {0xF555, 0xFF55}},   /* x.x.x.x.x.x.xxxx x.x.x.x.xxxxxxxx */
    {DM_X, 35, {0x0001, 0x0000}},   /* x............... ................ */
    /* Drill */
    {DM_K, 100, {0x0881, 0x1484}},   /* x......x...x.... ..x....x..x.x... */
    {DM_S, 90, {0x0100, 0x4100}},   /* ........x....... ........x.....x. */
    {DM_H, 45, {0x4949, 0x4D49}},   /* x..x..x.x..x..x. x..x..x.x.xx..x. */
    /* Grime */
    {DM_K, 100, {0x2441, 0x0409}},   /* x.....x...x..x.. x..x......x..... */
    {DM_S, 90, {0x0100, 0x0100}},   /* ........x....... ........x....... */
    {DM_H, 40, {0x1111, 0x5111}},   /* x...x...x...x... x...x...x...x.x. */
    /* Halftime */
    {DM_K, 100, {0x0401, 0x0281}},   /* x.........x..... x......x.x...... */
    {DM_S, 95, {0x0100, 0x0100}},   /* ........x....... ........x....... */
    {DM_H, 35, {0x5555, 0x5555}},   /* x.x.x.x.x.x.x.x. x.x.x.x.x.x.x.x. */
    /* Amapiano */
    {DM_K, 85, {0x1111, 0x1111}},   /* x...x...x...x... x...x...x...x... */
    {DM_LT, 90, {0x2448, 0x4424}},   /* ...x..x...x..x.. ..x..x....x...x. */
    {DM_R, 60, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    {DM_H, 30, {0xFFFF, 0xFFFF}},   /* xxxxxxxxxxxxxxxx xxxxxxxxxxxxxxxx */
    /* Baile */
    {DM_K, 100, {0x0441, 0x1441}},   /* x.....x...x..... x.....x...x.x... */
    {DM_MT, 75, {0x2208, 0x2208}},   /* ...x.....x...x.. ...x.....x...x.. */
    {DM_LT, 80, {0x4104, 0x4104}},   /* ..x.....x.....x. ..x.....x.....x. */
    {DM_C, 80, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    /* Dembow */
    {DM_K, 100, {0x1111, 0x0000}},   /* x...x...x...x... */
    {DM_S, 85, {0x4848, 0x0000}},   /* ...x..x....x..x. */
    {DM_H, 35, {0x5555, 0x0000}},   /* x.x.x.x.x.x.x.x. */
    /* PopRock */
    {DM_K, 100, {0x0501, 0x0141}},   /* x.......x.x..... x.....x.x....... */
    {DM_S, 90, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    {DM_H, 55, {0x5555, 0x5555}},   /* x.x.x.x.x.x.x.x. x.x.x.x.x.x.x.x. */
    {DM_X, 45, {0x0001, 0x0000}},   /* x............... ................ */
    /* Bossa */
    {DM_K, 70, {0x9999, 0x9999}},   /* x..xx..xx..xx..x x..xx..xx..xx..x */
    {DM_R, 70, {0x2449, 0x8924}},   /* x..x..x...x..x.. ..x..x..x..x...x */
    {DM_H, 35, {0x5555, 0x5555}},   /* x.x.x.x.x.x.x.x. x.x.x.x.x.x.x.x. */
    /* Tribal */
    {DM_K, 95, {0x0101, 0x0501}},   /* x.......x....... x.......x.x..... */
    {DM_LT, 80, {0x4848, 0x0848}},   /* ...x..x....x..x. ...x..x....x.... */
    {DM_MT, 70, {0x0400, 0x1020}},   /* ..........x..... .....x......x... */
    {DM_HT, 65, {0x9000, 0xC000}},   /* ............x..x ..............xx */
    {DM_R, 45, {0x1010, 0x1010}},   /* ....x.......x... ....x.......x... */
    /* Heart */
    {DM_K, 128 + 70, {0x0009, 0x0000}},   /* X..x............, the first an accent, the second softer (128) */
    /* Waltz */
    {DM_K, 90, {0x0001, 0x0101}},   /* x........... x.......x... */
    {DM_R, 65, {0x0110, 0x0010}},   /* ....x...x... ....x....... */
    {DM_H, 45, {0x0151, 0x0551}},   /* x...x.x.x... x...x.x.x.x. */
    /* LofiWaltz */
    {DM_K, 100, {0x0041, 0x0411}},   /* x.....x..... x...x.....x. */
    {DM_S, 80, {0x0100, 0x0100}},   /* ........x... ........x... */
    {DM_H, 45, {0x0555, 0x0555}},   /* x.x.x.x.x.x. x.x.x.x.x.x. */
    /* SixEight */
    {DM_K, 95, {0x0101, 0x0111}},   /* x.......x... x...x...x... */
    {DM_S, 85, {0x0040, 0x0040}},   /* ......x..... ......x..... */
    {DM_H, 50, {0x0555, 0x0D55}},   /* x.x.x.x.x.x. x.x.x.x.x.xx */
    /* Bembe */
    {DM_B, 50, {0x0AB5, 0x0000}},   /* x.x.xx.x.x.x */
    {DM_K, 90, {0x0041, 0x0000}},   /* x.....x..... */
    {DM_LT, 80, {0x0208, 0x0000}},   /* ...x.....x.. */
    {DM_MT, 70, {0x0410, 0x0000}},   /* ....x.....x. */
    /* Tamborzao */
    {DM_K, 100, {0x0049, 0x0049}},   /* x..x..x. x..x..x. */
    {DM_MT, 75, {0x0022, 0x00A2}},   /* .x...x.. .x...x.x */
    {DM_LT, 80, {0x0084, 0x0004}},   /* ..x....x ..x..... */
    {DM_C, 80, {0x0010, 0x0010}},   /* ....x... ....x... */
    /* Samba */
    {DM_K, 90, {0x0099, 0x0099}},   /* x..xx..x x..xx..x */
    {DM_R, 65, {0x00D5, 0x006A}},   /* x.x.x.xx .x.x.xx. */
    {DM_H, 30, {0x00FF, 0x00FF}},   /* xxxxxxxx xxxxxxxx */
    /* MathRock */
    {DM_K, 95, {0x0049, 0x0000}},   /* x..x..x... */
    {DM_S, 90, {0x0110, 0x0000}},   /* ....x...x. */
    {DM_H, 45, {0x0155, 0x0000}},   /* x.x.x.x.x. */
    {DM_X, 35, {0x0001, 0x0000}},   /* x......... */
    /* MathRock */
    {DM_K, 95, {0x0911, 0x0000}},   /* x...x...x..x.. */
    {DM_S, 90, {0x2444, 0x0000}},   /* ..x...x...x..x */
    {DM_H, 35, {0x3FFF, 0x0000}},   /* xxxxxxxxxxxxxx */
    {DM_X, 35, {0x0001, 0x0000}},   /* x............. */
};
static const dm_rhythm_t DM_RHY[] = {
    {"Pop", 4, 1, DMK_XLOFI, 0, 110, 0, 4},
    {"Funk", 4, 2, DMK_XCLUB, 40, 105, 4, 5},
    {"HipHop", 4, 2, DMK_XLOFI, 30, 90, 9, 3},
    {"Lo-fi", 4, 2, DMK_XLOFI, 45, 80, 12, 3},
    {"House", 4, 1, DMK_909, 0, 124, 15, 4},
    {"Garage", 4, 1, DMK_XCLUB, 55, 132, 19, 3},
    {"Techno", 4, 1, DMK_XTECH, 0, 132, 22, 5},
    {"Break", 4, 2, DMK_XBREAK, 10, 130, 27, 3},
    {"Jungle", 4, 2, DMK_XBREAK, 0, 165, 30, 5},
    {"DnB", 4, 2, DMK_XTECH, 0, 174, 35, 5},
    {"Breakcore", 4, 2, DMK_XBREAK, 0, 180, 40, 4},
    {"Jersey", 4, 2, DMK_XCLUB, 0, 140, 44, 4},
    {"Hyperpop", 4, 2, DMK_CRUSH, 0, 150, 48, 4},
    {"Drill", 4, 2, DMK_XTECH, 15, 142, 52, 3},
    {"Grime", 4, 2, DMK_TIGHT, 0, 140, 55, 3},
    {"Halftime", 4, 2, DMK_XDEEP, 0, 140, 58, 3},
    {"Amapiano", 4, 2, DMK_XTECH, 0, 112, 61, 4},
    {"Baile", 4, 2, DMK_808, 0, 130, 65, 4},
    {"Dembow", 4, 1, DMK_XCLUB, 0, 95, 69, 3},
    {"PopRock", 4, 2, DMK_XLIVE, 0, 120, 72, 4},
    {"Bossa", 4, 2, DMK_XLIVE, 0, 120, 76, 3},
    {"Tribal", 4, 2, DMK_HAND, 0, 100, 79, 5},
    {"Heart", 4, 1, DMK_XDEEP, 0, 60, 84, 1},
    {"Waltz", 3, 2, DMK_XLIVE, 0, 96, 85, 3},
    {"LofiWaltz", 3, 2, DMK_XLOFI, 40, 78, 88, 3},
    {"SixEight", 6, 2, DMK_XLIVE, 0, 150, 91, 3},
    {"Bembe", 6, 1, DMK_HAND, 0, 200, 94, 4},
    {"Tamborzao", 2, 2, DMK_808, 0, 130, 98, 4},
    {"Samba", 2, 2, DMK_XLIVE, 0, 100, 102, 3},
    {"MathRock", 5, 1, DMK_XLIVE, 0, 140, 105, 4},
    {"MathRock", 7, 1, DMK_XLIVE, 0, 130, 109, 4},
};
#define DM_N ((uint32_t)(sizeof DM_RHY / sizeof DM_RHY[0]))

/* the rhythms of a TIME SIG: how many, the k-th (DM_N: none) */
static uint32_t dm_count(uint32_t beats)
{
    uint32_t i, n = 0;
    for (i = 0; i < DM_N; i++)
        n += DM_RHY[i].beats == beats;
    return n;
}
static uint32_t dm_nth(uint32_t beats, uint32_t k)
{
    uint32_t i;
    for (i = 0; i < DM_N; i++)
        if (DM_RHY[i].beats == beats && !k--)
            return i;
    return DM_N;
}
/* a bar's drum steps in a TIME SIG of so many beats (as cf_seqd.c sq_dsteps for the one now) */
static uint32_t dm_steps(uint32_t beats) { return beats * 4u <= 16u ? beats * 4u : beats * 2u; }
/* drum l of rhythm r, 0: not in it; its hits in bar b: a pattern's DRUMS bits (bit i, step i), in the rhythm's own TIME SIG */
static const dm_row_t *dm_row(uint32_t r, uint32_t l)
{
    const dm_rhythm_t *y = &DM_RHY[r % DM_N];
    uint32_t i;
    for (i = 0; i < y->n; i++)
        if (DM_ROW[y->at + i].lane == l)
            return &DM_ROW[y->at + i];
    return 0;
}
static uint32_t dm_mask(uint32_t r, uint32_t l, uint32_t b)
{
    const dm_row_t *w = dm_row(r, l);
    return w && b < 2u ? w->m[b] | (w->lev & 128u && w->m[b] & 1u ? 0x10000u : 0u) : 0u;   /* (SQ_ACC(0)) */
}