/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower: the ready beats (0.6; the owner, 2026-10-28: "Da, podkhodyat"). Rhythms of 1 or 2 bars, each for one TIME
 * SIG. Included by cf_out.c after cf_seqp.c. Custom Edition: they had a machine and a player of their own; now they are
 * what RHYTHM writes into a loop's drums (cf_loopui.c), and a loop's drums are a pattern's as any other.
 *
 * A rhythm is its drums' hits as text, one string a drum, its bars one after another ('x' a hit, '.' none): the
 * drums' grid of the metronome's beats x 4 steps (x 2 in a bar of more than 4 beats, sq_dsteps), as a pattern's
 * DRUMS. Written for CoralFlower from the common grooves of each style, no other instrument's patterns. */
enum { DM_K, DM_S, DM_C, DM_H, DM_O, DM_LT, DM_MT, DM_HT, DM_R, DM_B, DM_X };   /* (the lanes: cf_seqd.c SQ_NLANE) */
typedef struct {
    const char *name;            /* 9 letters at most: "Breakcore" fits the page's title and the plaque */
    uint8_t beats, bars;         /* its TIME SIG (cs.beats), its length */
    uint8_t kit, swing;          /* its own kit (SQ_KITS) and SWING (0..100 %, as a pattern's) */
    uint8_t bpm;                 /* the tempo its style lives at (LOOP says so, never sets it: the tempo is the user's) */
    const char *lane[SQ_NLANE];  /* each drum's hits, bar after bar; 0: the drum is not in it */
    uint8_t lev[SQ_NLANE];       /* .. its level, 0..100 % (a pattern's dlev) */
} dm_rhythm_t;

/* the kits by name (SQ_KITS' order) */
enum { DMK_STD, DMK_808, DMK_909, DMK_TIGHT, DMK_BOOM, DMK_LOFI, DMK_HAND, DMK_CRUSH, DMK_XCLUB, DMK_XDEEP, DMK_XLOFI,
       DMK_XLIVE, DMK_XTECH, DMK_XBREAK };

/* 4/4: the owner's list for rc4 ("моя прошивка больше ориентирована на более современные жанры"; rc3's Rock, Bossa,
 * Reggae, Swing, Motown, Dub, Afro, Ballad, Punk, Disco, Trap and Samba gone; "Все, решу на слух": every one proposed
 * is in, the owner cuts by ear before the release). Pop and HipHop on X Lo-Fi, Funk on X Club with SWING 40 %, DnB on
 * X Tech with more in it than two steps (the owner's). rc7, the owner by ear on rc6: Footwork ("убрать"), Phonk
 * ("кринж"), TrapWaltz and AfroHouse out.
 * Custom Edition: Bossa, Tribal and Heart after them, for under a slow chord or the drone */
static const dm_rhythm_t DM_RHY[] = {
    /* 4/4: 16 steps a bar */
    {"Pop", 4, 1, DMK_XLOFI, 0, 110,
     {[DM_K] = "x.....x.x.......", [DM_S] = "....x.......x...", [DM_C] = "....x.......x...",
      [DM_H] = "x.x.x.x.x.x.x.x."},
     {[DM_K] = 100, [DM_S] = 80, [DM_C] = 60, [DM_H] = 50}},
    {"Funk", 4, 2, DMK_XCLUB, 40, 105,
     {[DM_K] = "x..x..x...x....." "x.x...x..x..x...", [DM_S] = "....x.......x..." "....x.......x...",
      [DM_R] = ".......x.x....x." "..x....x.....x..", [DM_H] = "xxxxxxxxxxxxxxxx" "xxxxxxxxxxxxxx..",
      [DM_O] = "................" "..............x."},
     {[DM_K] = 100, [DM_S] = 90, [DM_R] = 35, [DM_H] = 40, [DM_O] = 50}},
    {"HipHop", 4, 2, DMK_XLOFI, 30, 90,
     {[DM_K] = "x......x.x......" "x.........x.....", [DM_S] = "....x.......x..." "....x.......x...",
      [DM_H] = "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x."},
     {[DM_K] = 100, [DM_S] = 90, [DM_H] = 50}},
    {"Lo-fi", 4, 2, DMK_XLOFI, 45, 80,
     {[DM_K] = "x.......x.x....." "x......x..x.....", [DM_S] = "....x.......x..." "....x.......x...",
      [DM_H] = "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.xx.."},
     {[DM_K] = 90, [DM_S] = 75, [DM_H] = 35}},
    {"House", 4, 1, DMK_909, 0, 124,
     {[DM_K] = "x...x...x...x...", [DM_C] = "....x.......x...", [DM_H] = ".x.x.x.x.x.x.x.x",
      [DM_O] = "..x...x...x...x."},
     {[DM_K] = 100, [DM_C] = 80, [DM_H] = 35, [DM_O] = 60}},
    {"Garage", 4, 1, DMK_XCLUB, 55, 132,
     {[DM_K] = "x......x..x.....", [DM_S] = "....x.......x...", [DM_H] = "x.xxx.xxx.xxx.xx"},
     {[DM_K] = 100, [DM_S] = 85, [DM_H] = 40}},
    {"Techno", 4, 1, DMK_XTECH, 0, 132,
     {[DM_K] = "x...x...x...x...", [DM_C] = "....x.......x...", [DM_H] = "xx..xx..xx..xx..",
      [DM_O] = "..x...x...x...x.", [DM_R] = "...x.....x....x."},
     {[DM_K] = 100, [DM_C] = 70, [DM_H] = 40, [DM_O] = 55, [DM_R] = 45}},
    {"Break", 4, 2, DMK_XBREAK, 10, 130,
     {[DM_K] = "x.x.......xx...." "x.x.......x.....", [DM_S] = "....x..x.x..x..x" "....x..x.x....x.",
      [DM_H] = "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x."},
     {[DM_K] = 100, [DM_S] = 90, [DM_H] = 50}},
    {"Jungle", 4, 2, DMK_XBREAK, 0, 165,
     {[DM_K] = "x.........x....." "..x.......x.....", [DM_S] = "....x.x....x.x.." "....x..x.x..x.x.",
      [DM_R] = ".x....x.x......x" "x....x......x...", [DM_H] = "xxxxxxxxxxxxxxxx" "xxxxxxxxxxxxxxxx",
      [DM_X] = "x..............." "................"},
     {[DM_K] = 100, [DM_S] = 90, [DM_R] = 35, [DM_H] = 30, [DM_X] = 40}},
    {"DnB", 4, 2, DMK_XTECH, 0, 174,
     {[DM_K] = "x.........x....." "x.x.......x..x..", [DM_S] = "....x.......x..." "....x.......x...",
      [DM_R] = ".......x.x....x." "..x....x.......x", [DM_H] = "x.xxx.x.x.xxx.x." "x.x.x.xxx.x.x.x.",
      [DM_X] = "x..............." "................"},
     {[DM_K] = 100, [DM_S] = 95, [DM_R] = 35, [DM_H] = 45, [DM_X] = 40}},
    {"Breakcore", 4, 2, DMK_XBREAK, 0, 180,
     {[DM_K] = "x.x...x...x.x..." "x...x.x..x...x..", [DM_S] = "....x..xx..x.x.x" "..x.x.x..x.xx.xx",
      [DM_H] = "xxxxxxxxxxxxxxxx" "xxxxxxxxxxxxxxxx", [DM_X] = "x..............." "................"},
     {[DM_K] = 100, [DM_S] = 90, [DM_H] = 35, [DM_X] = 40}},
    /* Jersey club (the owner on rc6: "джерси не похож на джерси клаб бит"): its five-kick figure, two quarters, two
     * dotted eighths and an eighth (steps 1 5 9 12 15), a kick roll into the next bar; claps on 2 and 4; the bed squeak
     * as a rim answering on the off-beats; open hats on the "and"s */
    {"Jersey", 4, 2, DMK_XCLUB, 0, 140,
     {[DM_K] = "x...x...x..x..x." "x...x...x..x.xxx", [DM_C] = "....x.......x..." "....x.......x...",
      [DM_R] = "......x.......x." "......x...x...x.", [DM_O] = "..x...x...x...x." "..x...x...x....."},
     {[DM_K] = 100, [DM_C] = 85, [DM_R] = 55, [DM_O] = 35}},
    {"Hyperpop", 4, 2, DMK_CRUSH, 0, 150,
     {[DM_K] = "x.....x...x....." "x.....x.x.x.....", [DM_C] = "....x.......x..." "....x.......x...",
      [DM_H] = "x.x.x.x.x.x.xxxx" "x.x.x.x.xxxxxxxx", [DM_X] = "x..............." "................"},
     {[DM_K] = 100, [DM_C] = 90, [DM_H] = 40, [DM_X] = 35}},
    {"Drill", 4, 2, DMK_XTECH, 15, 142,             /* (X Tech: the owner on rc6) */
     {[DM_K] = "x......x...x...." "..x....x..x.x...", [DM_S] = "........x......." "........x.....x.",
      [DM_H] = "x..x..x.x..x..x." "x..x..x.x.xx..x."},
     {[DM_K] = 100, [DM_S] = 90, [DM_H] = 45}},
    {"Grime", 4, 2, DMK_TIGHT, 0, 140,
     {[DM_K] = "x.....x...x..x.." "x..x......x.....", [DM_S] = "........x......." "........x.......",
      [DM_H] = "x...x...x...x..." "x...x...x...x.x."},
     {[DM_K] = 100, [DM_S] = 90, [DM_H] = 40}},
    {"Halftime", 4, 2, DMK_XDEEP, 0, 140,
     {[DM_K] = "x.........x....." "x......x.x......", [DM_S] = "........x......." "........x.......",
      [DM_H] = "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x."},
     {[DM_K] = 100, [DM_S] = 95, [DM_H] = 35}},
    {"Amapiano", 4, 2, DMK_XTECH, 0, 112,           /* (X Tech: the owner on rc6) */
     {[DM_K] = "x...x...x...x..." "x...x...x...x...", [DM_LT] = "...x..x...x..x.." "..x..x....x...x.",
      [DM_R] = "....x.......x..." "....x.......x...", [DM_H] = "xxxxxxxxxxxxxxxx" "xxxxxxxxxxxxxxxx"},
     {[DM_K] = 85, [DM_LT] = 90, [DM_R] = 60, [DM_H] = 30}},
    {"Baile", 4, 2, DMK_808, 0, 130,
     {[DM_K] = "x.....x...x....." "x.....x...x.x...", [DM_MT] = "...x.....x...x.." "...x.....x...x..",
      [DM_LT] = "..x.....x.....x." "..x.....x.....x.", [DM_C] = "....x.......x..." "....x.......x..."},
     {[DM_K] = 100, [DM_MT] = 75, [DM_LT] = 80, [DM_C] = 80}},
    {"Dembow", 4, 1, DMK_XCLUB, 0, 95,
     {[DM_K] = "x...x...x...x...", [DM_S] = "...x..x....x..x.", [DM_H] = "x.x.x.x.x.x.x.x."},
     {[DM_K] = 100, [DM_S] = 85, [DM_H] = 35}},
    /* (the owner on rc6: "поп рок в конец, не оч он как-то": the last of the 4/4 ones) */
    {"PopRock", 4, 2, DMK_XLIVE, 0, 120,
     {[DM_K] = "x.......x.x....." "x.....x.x.......", [DM_S] = "....x.......x..." "....x.......x...",
      [DM_H] = "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x.", [DM_X] = "x..............." "................"},
     {[DM_K] = 100, [DM_S] = 90, [DM_H] = 55, [DM_X] = 45}},
    {"Bossa", 4, 2, DMK_XLIVE, 0, 120,
     {[DM_K] = "x..xx..xx..xx..x" "x..xx..xx..xx..x", [DM_R] = "x..x..x...x..x.." "..x..x..x..x...x",
      [DM_H] = "x.x.x.x.x.x.x.x." "x.x.x.x.x.x.x.x."},
     {[DM_K] = 70, [DM_R] = 70, [DM_H] = 35}},
    {"Tribal", 4, 2, DMK_HAND, 0, 100,
     {[DM_K] = "x.......x......." "x.......x.x.....", [DM_LT] = "...x..x....x..x." "...x..x....x....",
      [DM_MT] = "..........x....." ".....x......x...", [DM_HT] = "............x..x" "..............xx",
      [DM_R] = "....x.......x..." "....x.......x..."},
     {[DM_K] = 95, [DM_LT] = 80, [DM_MT] = 70, [DM_HT] = 65, [DM_R] = 45}},
    {"Heart", 4, 1, DMK_XDEEP, 0, 60,
     {[DM_K] = "x..x............"},
     {[DM_K] = 85}},
    /* the other TIME SIGs: modern takes (the owner's pick B for rc4: "3/4 trap-waltz, 6/8 afro-house, 5/4 and 7/4
     * math-rock, 2/4 baile"; rc3's Waltz, Jazz3, March, Polka, Five, Odd5, Blues, Bembe and Seven gone). A 6/8 bar is
     * 6 beats of 8ths: its tempo counts 8ths */
    /* 3/4: 12 steps (Custom Edition, as 6/8 and Samba: rc7 left the two with none) */
    {"Waltz", 3, 2, DMK_XLIVE, 0, 96,
     {[DM_K] = "x..........." "x.......x...", [DM_R] = "....x...x..." "....x.......", [DM_H] = "x...x.x.x..." "x...x.x.x.x."},
     {[DM_K] = 90, [DM_R] = 65, [DM_H] = 45}},
    {"LofiWaltz", 3, 2, DMK_XLOFI, 40, 78,
     {[DM_K] = "x.....x....." "x...x.....x.", [DM_S] = "........x..." "........x...", [DM_H] = "x.x.x.x.x.x." "x.x.x.x.x.x."},
     {[DM_K] = 100, [DM_S] = 80, [DM_H] = 45}},
    /* 6/8: 12 steps */
    {"SixEight", 6, 2, DMK_XLIVE, 0, 150,
     {[DM_K] = "x.......x..." "x...x...x...", [DM_S] = "......x....." "......x.....", [DM_H] = "x.x.x.x.x.x." "x.x.x.x.x.xx"},
     {[DM_K] = 95, [DM_S] = 85, [DM_H] = 50}},
    {"Bembe", 6, 1, DMK_HAND, 0, 200,
     {[DM_B] = "x.x.xx.x.x.x", [DM_K] = "x.....x.....", [DM_LT] = "...x.....x..", [DM_MT] = "....x.....x."},
     {[DM_B] = 50, [DM_K] = 90, [DM_LT] = 80, [DM_MT] = 70}},
    /* 2/4: 8 steps */
    {"Tamborzao", 2, 2, DMK_808, 0, 130,
     {[DM_K] = "x..x..x." "x..x..x.", [DM_MT] = ".x...x.." ".x...x.x", [DM_LT] = "..x....x" "..x.....",
      [DM_C] = "....x..." "....x..."},
     {[DM_K] = 100, [DM_MT] = 75, [DM_LT] = 80, [DM_C] = 80}},
    {"Samba", 2, 2, DMK_XLIVE, 0, 100,
     {[DM_K] = "x..xx..x" "x..xx..x", [DM_R] = "x.x.x.xx" ".x.x.xx.", [DM_H] = "xxxxxxxx" "xxxxxxxx"},
     {[DM_K] = 90, [DM_R] = 65, [DM_H] = 30}},
    /* 5/4: 10 steps (8ths) */
    {"MathRock", 5, 1, DMK_XLIVE, 0, 140,
     {[DM_K] = "x..x..x...", [DM_S] = "....x...x.", [DM_H] = "x.x.x.x.x.", [DM_X] = "x........."},
     {[DM_K] = 95, [DM_S] = 90, [DM_H] = 45, [DM_X] = 35}},
    /* 7/4: 14 steps (8ths) */
    {"MathRock", 7, 1, DMK_XLIVE, 0, 130,
     {[DM_K] = "x...x...x..x..", [DM_S] = "..x...x...x..x", [DM_H] = "xxxxxxxxxxxxxx", [DM_X] = "x............."},
     {[DM_K] = 95, [DM_S] = 90, [DM_H] = 35, [DM_X] = 35}},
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
/* drum l's hits in bar b of rhythm r: a pattern's DRUMS bits (bit i, step i), in the rhythm's own TIME SIG */
static uint32_t dm_mask(uint32_t r, uint32_t l, uint32_t b)
{
    const dm_rhythm_t *y = &DM_RHY[r % DM_N];
    const char *s = y->lane[l % SQ_NLANE];
    uint32_t sd = dm_steps(y->beats), i, m = 0;
    if (!s || b >= y->bars)
        return 0;
    s += b * sd;
    for (i = 0; i < sd && s[i]; i++)
        if (s[i] != '.')
            m |= 1u << i;
    return m;
}
