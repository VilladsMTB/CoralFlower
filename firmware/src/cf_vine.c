/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition, ARP: a phrase of the garden's (cf_garden.h) as a vine along the bar, its steps growing on
 * it with the sequencer's own blossoms. A note's stem is as high as its voice, a pickup's flower small; a chord has a
 * flower for each of its voices on one stem; a held step runs on along the vine; a rest is a bare leaf. Included by
 * cf_screens.c after cf_seqv.c. */

static int vine_y(int x) { return VIEW_Y + 51 + (int)((fl_fsin(x * 7 + (int32_t)(cu.now >> 4)) * 2) >> 14); }

static void view_phrase(int x0, int run)
{
    const int st = cx.arp_style % GARDEN_N, len = garden_lines[st].length;
    /* (nothing held: it walks by itself, softly, to show how it goes) */
    uint32_t step = run && cf_sn.arp_idx ? cf_sn.arp_idx - 1u : cu.now / 290u;
    const char *ph = garden_phrase((unsigned)st, cx.arp_seed, cx.arp_change, step / (uint32_t)len);
    const uint8_t *note = run ? cf_sn.arp_note_list : cf_sn.out.note;
    uint32_t n = run ? cf_sn.arp_n : cf_sn.out.n, low = 0;
    int at = (int)(step % (uint32_t)len), left = x0 + 8, gap = 196 / len, i, x;
    for (x = -4; x < 200; x++) {
        int y = vine_y(x);
        fb_vline(left + x, y, 2, FL_C(FL_R_LIME, 2));
        fb_pset(left + x, y, FL_C(FL_R_LIME, 1));
    }
    for (i = 0; i < len; i++) {
        char ch = garden_kind(ph[i]);
        int cx0 = left + i * gap + gap / 2, y = vine_y(cx0 - left), lit = i == at, small = ph[i] != ch, v, stems;
        sq_ink_t k = sq_root_ink(cf_sn.out.root_pc);
        if (ch == '-') {                         /* the note before goes on */
            for (x = -gap + 2; x <= gap / 2; x++)
                fb_vline(cx0 + x, vine_y(cx0 + x - left) - 2, 2, lit ? C_ACC(0) : FL_C(FL_R_LIME, 0));
            continue;
        }
        if (ch == '.') {
            fb_pset(cx0, y - 1, FL_C(FL_R_LIME, 0));
            fb_pset(cx0 + 1, y - 2, lit ? C_ACC(0) : FL_C(FL_R_LIME, 1));
            continue;
        }
        if (ch == 'C' || ch == 'P')
            low = ch == 'P' && n > 2u ? n - 2u : 0u;
        stems = ch == 'C' ? 3 : ch == 'P' ? 2 : 1;
        for (v = 0; v < stems; v++) {
            int up = stems > 1 ? 12 + v * 12 : ch == 'L' ? 12 : ch == 'F' ? 20 : ch == 'M' ? 28 : 36, top = y - up;
            if (!v)
                fb_vline(cx0, y - (stems > 1 ? stems * 12 : up), stems > 1 ? stems * 12 : up, FL_C(FL_R_LIME, 1));
            if (stems == 1 && n)                 /* (a note: the colour it has on HOME) */
                k = sq_root_ink(note[garden_voice(ph, (unsigned)i, n, low)] % 12u);
            if (lit) {                           /* (it sounds: the light behind it) */
                fb_hline(cx0 - 5, top, 11, C_ACC(1));
                fb_vline(cx0, top - 5, 11, C_ACC(1));
            }
            if (small || gap < 10)
                sq_sprite(cx0 - 2, top - 2, SQ_BLOOM5, 5, 5, k);
            else
                sq_sprite(cx0 - 3, top - 3, SQ_BLOOM7, 7, 7, k);
        }
        fb_pset(cx0 + 1, y - 4, FL_C(FL_R_LIME, 0));   /* (a leaf on the stem) */
        fb_pset(cx0 + 2, y - 5, FL_C(FL_R_LIME, 0));
    }
    sq_firefly(left + at * gap + gap / 2, VIEW_Y + 5 + (int)((fl_fsin((int32_t)(cu.now >> 1)) * 2) >> 14));
}
