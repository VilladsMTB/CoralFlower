/* CoralFlower palette: ten four-step ramps after the "TLP" 31-colour pixel palette, on black. (The background was a
 * warm near-black, 0x110A02: in RGB565 it is (16, 8, 0), no blue at all, and the FM-1's panel showed it olive.)
 *
 * Every pixel the flora engine and the UI draw is an index into this table; the platform turns the
 * indices into RGB565 once per frame (fl_pal_rgb). A ramp runs from light (step 0) to dark (step 3).
 */
#ifndef FLORA_PAL_H
#define FLORA_PAL_H

#include <stdint.h>

enum {
    FL_BG = 0,      /* the screen background, also "transparent" for sprites */
    FL_BG1 = 1,     /* panels */
    FL_BG2 = 2,     /* raised panels, inactive outlines */
    FL_BG3 = 3,     /* dividers */
    FL_INK = 4,     /* primary text */
    FL_INK2 = 5,    /* secondary text */
    FL_INK3 = 6,    /* disabled text */
    FL_BLACK = 7,   /* pure shadow */
    FL_RAMP0 = 8    /* first ramp entry */
};

enum {
    FL_R_FIRE = 0,   /* yellow -> orange -> red -> maroon */
    FL_R_PEACH,      /* peach -> terracotta -> brown */
    FL_R_COPPER,     /* peach -> copper -> rust -> brown */
    FL_R_LIME,       /* lime -> leaf green -> forest -> deep */
    FL_R_JADE,       /* lime -> jade -> teal -> deep teal */
    FL_R_SEA,        /* aqua -> sky -> cobalt -> indigo */
    FL_R_ORCHID,     /* blush -> pink -> magenta -> plum */
    FL_R_ROSE,       /* blush -> rose -> red -> wine */
    FL_R_SAND,       /* bone -> sand -> umber -> dark umber */
    FL_R_SAGE,       /* mist -> sage -> slate -> night */
    FL_NRAMPS
};

#define FL_PAL_SIZE (FL_RAMP0 + FL_NRAMPS * 4)
/* Custom Edition: two ramps after the interface's entries (cf_state.h C_GOLD), gold from white hot to embers: they stay as
 * bright as they are when the rest goes dark */
#define FL_R_GOLD 24
#define FL_R_EMBER 25

/* palette index of ramp r, step s (0 light .. 3 dark) */
#define FL_C(r, s) ((uint8_t)(FL_RAMP0 + (r) * 4 + (s)))

/* 0xRRGGBB */
static const uint32_t fl_pal_rgb[FL_PAL_SIZE] = {
    0x000000, 0x1A120B, 0x271B12, 0x3A2B22, 0xF1ECE0, 0xA89A88, 0x807264, 0x000000,   /* (INK3 was 0x5E5048: on the
                                                   * FM-1's panel hardly to be told from a knob's tile) */
    0xF9C62A, 0xF1750D, 0xB1301B, 0x6C0E26,   /* FIRE */
    0xF6BA7A, 0xDE6E50, 0x8D3E32, 0x46201E,   /* PEACH */
    0xF6BA7A, 0xCA7535, 0x893E36, 0x46201E,   /* COPPER */
    0xD6E34C, 0x5BB42F, 0x186C44, 0x0E393C,   /* LIME */
    0xD3E34D, 0x22B572, 0x1F6C6B, 0x0D383F,   /* JADE */
    0x48E6D9, 0x0D97D5, 0x1B4D9F, 0x231F6F,   /* SEA */
    0xFAB2A5, 0xE6658B, 0x962179, 0x47115E,   /* ORCHID */
    0xF7B1AC, 0xE86879, 0xB12D24, 0x680C26,   /* ROSE */
    0xEEEEE3, 0xAEA292, 0x6D5E59, 0x3D2F2F,   /* SAND */
    0xE3F0EC, 0x82ABA2, 0x466A74, 0x2A354A,   /* SAGE */
};

/* the backdrop's tints, dark to light, and those halfway to them from the one before (FL_BG before the first): the way up
 * is FL_BG M0 L0 M1 L1 M2 L2 M3 L3 M4 L4 (flora_bd.c FL_SKY; cf_state.h cf_palette_build). L0..L2 are the panels' too. */
enum { FL_L0 = 56, FL_L1, FL_L2, FL_L3, FL_M0, FL_M1, FL_M2, FL_M3, FL_L4 = 80, FL_M4 };
#define FL_IS_AIR(c) ((c) <= FL_BG3 || ((c) >= FL_L0 && (c) <= FL_M3) || (c) == FL_L4 || (c) == FL_M4)
static const uint32_t fl_back_rgb[5] = {
    0x1A1026, 0x2C1838, 0x4E2440, 0x84402E, 0xD0804A,   /* dusk: violet -> plum -> wine -> rust -> the last light */
};

#endif
