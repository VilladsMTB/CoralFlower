/* flora: the living plant at the centre of CoralFlower's screen.
 *
 * It grows up from the bottom edge of its picture: a leafy stem; the crown flower is the root, it has one petal per chord
 * tone; every other chord tone is a flowering side shoot. A tone's compass direction is its pitch class (seen from above,
 * the plant is the chord drawn on the pitch-class clock), low notes branch low, and the tone's role decides the organ:
 * 3rd = an open flower, 5th = a leafy shoot, 7th = a nodding bell, 9th = a spray of florets, 11th = a tendril, 6th/13th =
 * berries, altered tones = thorns. The chord's quality shapes the whole: major opens, minor closes and rises, diminished
 * stays tight, augmented spreads. Common tones of two chords keep their branches, changed tones wither and regrow.
 * Sound moves it: notes send light up their branch and sparkle out of its flowers, loudness opens them, and the pollen
 * always rises from the plant itself. (8.1 had a second one, a coral, for its Side layout.)
 * Integer maths only (Q8 positions, Q14 trigonometry), no allocation, deterministic for a given seed.
 */
#ifndef FLORA_H
#define FLORA_H

#include <stdint.h>
#include "flora_canvas.h"

enum {
    FL_Q_NONE = 0, /* nothing held: the plant keeps its shape and rests */
    FL_Q_MAJOR,
    FL_Q_MINOR,
    FL_Q_DIM,
    FL_Q_AUG,
    FL_Q_SUS2,
    FL_Q_SUS4,
    FL_Q_SINGLE    /* single notes (chord type Off / none) */
};

/* what is behind the plant (new ones only at the end: the number is what is stored):
 *   SCENE     dusk over the hills: the first stars, a crescent moon, thin clouds
 *   RIPPLES   a still lake, the plant on its island: every chord sends a ring over the water, one now and then when quiet
 *   NONE      plain dark
 * Custom Edition's (and the two above painted anew: flora_bd.c):
 *   RAIN      rain over the woods, the clouds low
 *   GLOW      fireflies in a wood
 *   DRIFT     a branch in blossom, its petals on the wind
 *   COMET     the Milky Way over the mountains, and a shooting star for every chord
 *   SNOW      snow, and what lies on the hills
 *   ROCKETS   fireworks over a village, and one for every chord */
enum { FL_BD_SCENE = 0, FL_BD_RIPPLES, FL_BD_NONE, FL_BD_RAIN, FL_BD_GLOW, FL_BD_DRIFT, FL_BD_COMET, FL_BD_SNOW,
       FL_BD_ROCKETS, FL_NBD };

typedef struct {
    uint8_t n;       /* number of chord tones, 0 = nothing held */
    uint8_t note[8]; /* MIDI notes, low to high as voiced */
    uint8_t root;    /* root pitch class 0..11 */
    uint8_t quality; /* FL_Q_* */
    int8_t bass;     /* MIDI note of the bass part, or -1 (kept for the screens; the plant has no roots) */
} fl_chord_t;

#define FL_MAX_SEG 192
#define FL_MAX_PART 48

typedef struct {
    uint16_t key;      /* stable identity: slot << 11 | kind << 7 | index */
    int16_t parent;    /* segment index, -1 = grows from the base */
    uint8_t kind;      /* FL_K_* */
    uint8_t ramp;      /* palette ramp of the organ */
    uint8_t alive;     /* 1 = part of the current body, 0 = withering */
    uint8_t depth;     /* number of ancestors */
    uint8_t slot;      /* pitch class 0..11, or FL_SLOT_* */
    uint8_t grow;      /* 0..255 */
    uint16_t delay;    /* ms before it starts growing */
    int16_t az, el;    /* direction now (1024 per turn; el 0 = level, 256 = up) */
    int16_t az_t, el_t;
    int16_t len, len_t; /* Q8 px */
    uint8_t w, w_t;    /* Q4 px */
    int8_t roll;       /* blade roll of leaves and petals */
    uint8_t pz;        /* the note pulse it last sparkled for; a petal, a leaf: how much bigger it is for now, 256ths */
    int32_t p0[3], p1[3]; /* world positions this frame, Q8 */
    int32_t dist;      /* path length from the base to p0, Q8 */
    int16_t sx, sy;    /* last drawn tip, canvas px */
} fl_seg_t;

typedef struct {
    int32_t x, y;   /* canvas Q8 */
    int16_t vx, vy; /* Q8 px per 64 ms */
    uint16_t life;  /* ms left */
    uint8_t col, kind;
} fl_part_t;

typedef struct {
    fl_seg_t seg[FL_MAX_SEG];
    uint8_t order[FL_MAX_SEG];
    uint16_t nseg;
    fl_part_t part[FL_MAX_PART];
    fl_chord_t chord;    /* what is held now (n = 0: nothing) */
    fl_chord_t shape;    /* the chord the body was grown from */
    uint8_t backdrop;    /* FL_BD_* (set it directly) */
    uint8_t behind;      /* Custom Edition: words stand before it: nothing bright low down */
    uint32_t t;          /* ms */
    uint32_t rng;
    int32_t yaw;         /* Q8 angle units */
    int32_t level;       /* smoothed loudness 0..65535 */
    int32_t level_in;
    uint32_t pulse_t[12];
    uint8_t pulse_on[12];
    uint8_t pulse_n[12];
    uint32_t ring_t[4];  /* when the last chords sent their rings out (RIPPLES), 0 = none */
    uint8_t ring_i;
    uint8_t key_ramp;    /* the blooms' colour, from the chord's root */
    uint8_t bloom;       /* 0: key_ramp follows the root; else it is FL_R_* + 1 (the intro's pink) */
    uint8_t eye_ramp;    /* the flowers' centres */
    int16_t cx, cy;      /* canvas position of the base, px */
    uint16_t part_acc;
    uint8_t air;         /* Custom Edition: how far it has breathed in, 0..255 (cf_ui.c cf_feed_plant): it stands a
                          * little taller, its leaves lift, its flowers open */
    uint8_t wild;        /* .. how much goes on, 0..255 (set it directly), .. */
    int16_t lush;        /* .. and how far the plant has come with that: it shoots up, its flowers and leaves get bigger,
                          * and the crown opens one more ring of petals; in its own time, and slowly back */
    int16_t pan, rise;   /* .. where one looks from (set them directly), 256ths: from its right, from higher (flora_bd.c) */
} flora_t;

void flora_init(flora_t *f, uint32_t seed, int cx, int cy);
void flora_set_chord(flora_t *f, const fl_chord_t *c);
void flora_note_on(flora_t *f, uint8_t note, uint8_t vel);
void flora_set_level(flora_t *f, uint16_t level); /* master loudness, 0..65535 */
void flora_tick(flora_t *f, uint32_t dt_ms);
void flora_render(flora_t *f, flc_t *c);

#endif
