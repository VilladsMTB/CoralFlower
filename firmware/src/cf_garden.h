/* SPDX-License-Identifier: GPL-3.0-only
 * The garden's arpeggios: eight written phrases, from calm to busy (ARP > MODE, after Strum down). 8.1 kept sixteen for
 * the Biotron, a box that plays a plant; Custom Edition has the eight most used on the keys (until custom11: all). A
 * phrase keeps the number it is saved by; one that is gone plays as the nearest of the eight (GARDEN_AT). Tables are read
 * from XIP, with no heap or pattern generation
 * in the audio loop. The view and the three ARP players read the same score.
 * L/F/M/H select voices low -> high, C strikes the chord, P keeps its low bed.
 * No pitch is authored here: note collection and register come from the player. */
#ifndef CF_GARDEN_H
#define CF_GARDEN_H
typedef struct {
    const char *name;
    uint8_t id, length, cells;                   /* id: its number in the settings and the presets */
    const char *score, *answers;
} cf_garden_line_t;
/* One string per visible cell. Small letters are pickups, '-' ties an
 * attack into the next step, '.' is silence. Odd cells are the replies.
 * A variable piece has two alternate replies per pair, written for its
 * neighbours so changing one never moves the downbeat of the next cell. */
enum { GARDEN_SWAY=1, GARDEN_DRIFT=4, GARDEN_TIDE=14 };
static const cf_garden_line_t garden_lines[] = {
    {"Tide", GARDEN_TIDE, 12, 4,
     "P-.M.H-.M..h" "P..H-.M.H-.." "P-.H.M.hM-.H" "P..M.H-.C-..",
     "P.M..H-.M.h." "P--.M.H..mH." "P-.H..M.h.C-" "P.M.H-.M.C-."},
    {"Bloom", 8, 8, 2,
     "C-..F.H." "M-.H.C-.", 0},
    {"Drift", GARDEN_DRIFT, 8, 4,
     "L-..F.H." "M..h.F-." "F-..H.M." "H-.F.L-.",
     "M-.f..H." "H..M-.f." "F-.h.L-." "M...F.L-"},
    {"Rise", 10, 8, 8,
     "L.f.H.C." "F.hM-.C." "L.Fh..C." "H-.M.fL." "F.h.M.C." "M.H-.fC." "L.fH.M.h" "C-..L-..", 0},
    {"Sway", GARDEN_SWAY, 6, 2,
     "L.fH.f" "L.FM-.", 0},
    {"Tres", 0, 8, 4,
     "L-.H..F." "L..M.fH." "F..H..Mh" "H-.F.L-.", 0},
    {"Clave", 3, 16, 2,
     "L..H..F...M.L..f" "L..M..H-.fL.H-..", 0},
    {"Push", 13, 16, 2,
     "L..C..F.L..C..H." "M..C.F..L.HC-.f.",
     "L..C.F..H.C..L-." "M.C..H..F..C.L-."},
};
/* by its number: Tres Sway (Seven) Clave Drift (Spurt Turn Tail) Bloom (Waltz) Rise (Halo Reply) Push Tide (Twin) */
#define GARDEN_IDS 16u
static const uint8_t GARDEN_AT[GARDEN_IDS] = {5, 4, 5, 6, 2, 7, 2, 2, 1, 4, 3, 0, 2, 7, 0, 7};
static const cf_garden_line_t *garden_line(unsigned style) { return &garden_lines[GARDEN_AT[style % GARDEN_IDS]]; }
#define GARDEN_N ((int)(sizeof garden_lines / sizeof garden_lines[0]))
#define GARDEN_VARIES(style) (garden_line(style)->answers != 0)   /* .. has other endings (CHANGE, SEED) */
static inline char garden_kind(char ch)
{
    return ch >= 'a' && ch <= 'z' ? (char)(ch - 'a' + 'A') : ch;
}

/* Fold the contour onto the available notes. A triad has only one inner
 * voice: a climb F -> M can reach the top, a descent M -> F the bottom. */
static inline unsigned garden_voice(const char *line, unsigned pos, unsigned n, unsigned lo)
{
    if (n < 2) return 0;
    char kind = garden_kind(line[pos]);
    unsigned k = kind=='L' ? 0 : kind=='F' ? (n>2) : kind=='M' ? (n>2 ? n-2 : 1) : n-1;
    if (n==3 && pos && !lo && k==1) {
        char prev = garden_kind(line[pos-1]);
        if (prev=='F' && kind=='M') k=2;
        if (prev=='M' && kind=='F') k=0;
    }
    return k < lo ? lo : k;
}

/* Address pairs, never individual notes. Each pair of full phrases shares
 * a random draw: the second pass favours replies the first left untouched
 * and, if they both change, uses the other ending. Stateless for seeks,
 * the display and two independently clocked sequencer parts. */
static unsigned garden_variant(unsigned style, unsigned seed, unsigned change, uint32_t cycle)
{
    if (!GARDEN_VARIES(style) || !(cycle & 1u) || !change) return 0;
    unsigned cells = garden_line(style)->cells;
    uint32_t pair = (cycle & ~(uint32_t)cells) >> 1;
    uint32_t x = pair * 0x9e3779b9u + (seed+1u) * 0x85ebca6bu + style * 0xc2b2ae35u;
    x = (x ^ (x >> 16)) * 0x7feb352du;
    x ^= x >> 15;
    if (cycle & cells) x = ~x;
    return (x & 65535u)*100u < change*65536u ? 1u+(x>>31) : 0;
}

static const char *garden_phrase(unsigned style, unsigned seed, unsigned change, uint32_t cycle)
{
    const cf_garden_line_t *line = garden_line(style);
    unsigned cell = cycle & (line->cells-1u);
    unsigned v = garden_variant(style,seed,change,cycle);
    if (v) return line->answers+(cell-1u+(v-1u))*line->length;
    return line->score+cell*line->length;
}
#endif
