/* SPDX-License-Identifier: GPL-3.0-only
 * Custom Edition: PRESETS goes through the sounds by families; the tests name them by their place in the list (cf_lst).
 * How far to turn from the chord sound there is now to the one at that place. */
#pragma once
static int snd_turns(uint32_t at)
{
    uint32_t e, pos;
    cf_snd_at(CF_PART_CHORD, at, &e, &pos);
    return (int)cf_row_of(CF_PART_CHORD, e, pos) - (int)cf_snd_row(CF_PART_CHORD);
}