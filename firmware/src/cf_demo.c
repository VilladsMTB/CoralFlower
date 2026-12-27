/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: five loops to play with, each a style of its own, written on A .. E when the player asks for
 * them (GLOBAL > Reset, KNOB1 at New, SAVE held, SAVE again: cf_ui.c), never by themselves. Written for CoralFlower.
 *
 * All of them are written in C major / A minor and moved into HOME's KEY as they are put down (its C on the key in a
 * scale with a major third, else its A), so the keys fit them at once; after that they are loops like any other, notes as
 * written. They live at one tempo, 100: the unit has one for all. Time here is in 16ths from the loop's start, 16 a
 * bar, 4 bars. Included by cf_ui.c after cf_loopui.c. */
#define DMO_N 5u
#define DMO_BPM 100u
typedef struct {
    const char *snd[3];                          /* chords, bass, layer: factory sounds, by name */
    uint8_t rhy;                                 /* its drums: a ready rhythm (DM_RHY) .. */
    uint8_t nc, nb, nl, nx;                      /* .. with nx strokes changed; how many chords, bass notes, layer notes */
} dmo_t;
typedef struct { uint8_t at, len, lo, iv[2], root; } dmo_ch_t;   /* the lowest note, then the way up to each next (4 bits) */
typedef struct { uint8_t at, len, note; } dmo_nt_t;
#define DMC(at, len, lo, a, b, c, d, root) {at, len, lo, {(a) | (b) << 4, (c) | (d) << 4}, root}

enum { DMR_FUNK = 1, DMR_LOFI = 3, DMR_HOUSE = 4, DMR_DEMBOW = 18, DMR_HEART = 22 };
static const dmo_t DMO[DMO_N] = {
    {{"VINYL KEYS", "WOOD BASS", "MUSIC BOX"}, DMR_LOFI, 7, 11, 12, 5},        /* A, lo-fi */
    {{"TAPE STRINGS", "PUNCH BASS", "SOFT LEAD"}, DMR_HOUSE, 5, 32, 11, 6},    /* B, a drive at night */
    {{"DX TINE", "RUBBER BASS", "BELLS"}, DMR_FUNK, 10, 18, 10, 5},            /* C, neo-soul */
    {{"GLOW PLUCK", "BOOM BASS", "KALIMBA"}, DMR_DEMBOW, 12, 14, 16, 5},          /* D, in the sun */
    {{"SLOW STRINGS", "DEEP SUB", "FELT PIANO"}, DMR_HEART, 4, 5, 32, 2},      /* E, a film */
};
static const dmo_ch_t DMO_CH[] = {
    /* A: Fmaj9, Em7 A7(b9), Dm9 G13, Cmaj9 C6/9 */
    DMC(0, 9, 57, 3, 4, 3, 0, 5), DMC(10, 5, 57, 3, 4, 3, 0, 5), DMC(16, 7, 55, 4, 3, 5, 0, 4), DMC(24, 7, 55, 3, 3, 3, 0, 9),
    DMC(32, 9, 53, 4, 3, 4, 0, 2), DMC(42, 5, 53, 4, 2, 5, 0, 7), DMC(48, 13, 52, 3, 4, 3, 0, 0),
    /* B: Am, F, C/E, Gsus4 G */
    DMC(0, 16, 57, 7, 5, 3, 0, 9), DMC(16, 16, 57, 8, 4, 3, 0, 5), DMC(32, 16, 55, 9, 3, 5, 0, 0), DMC(48, 8, 55, 5, 2, 5, 0, 7),
    DMC(56, 8, 55, 4, 3, 5, 0, 7),
    /* C: Am9, D13, Fmaj9, E7(#9) */
    DMC(0, 5, 55, 4, 1, 4, 0, 9), DMC(7, 2, 55, 4, 1, 4, 0, 9), DMC(10, 4, 55, 4, 1, 4, 0, 9), DMC(15, 8, 54, 5, 1, 4, 0, 2),
    DMC(26, 4, 54, 5, 1, 4, 0, 2), DMC(32, 6, 52, 5, 3, 7, 0, 5), DMC(39, 2, 52, 5, 3, 7, 0, 5), DMC(42, 4, 52, 5, 3, 7, 0, 5),
    DMC(47, 8, 52, 4, 6, 5, 0, 4), DMC(58, 5, 52, 4, 6, 5, 0, 4),
    /* D: F, G, Am, C, each three times: 3 + 3 + 4 */
    DMC(0, 2, 60, 5, 4, 3, 0, 5), DMC(3, 2, 60, 5, 4, 3, 0, 5), DMC(6, 3, 60, 5, 4, 3, 0, 5),
    DMC(16, 2, 59, 3, 5, 4, 0, 7), DMC(19, 2, 59, 3, 5, 4, 0, 7), DMC(22, 3, 59, 3, 5, 4, 0, 7),
    DMC(32, 2, 60, 4, 5, 3, 0, 9), DMC(35, 2, 60, 4, 5, 3, 0, 9), DMC(38, 3, 60, 4, 5, 3, 0, 9),
    DMC(48, 2, 60, 4, 3, 5, 0, 0), DMC(51, 2, 60, 4, 3, 5, 0, 0), DMC(54, 3, 60, 4, 3, 5, 0, 0),
    /* E: Am(add9), Fmaj7, C(add9), G */
    DMC(0, 16, 57, 2, 5, 8, 0, 9), DMC(16, 16, 57, 3, 4, 5, 0, 5), DMC(32, 16, 55, 5, 2, 2, 0, 0), DMC(48, 16, 55, 4, 3, 5, 0, 7),
};
static const dmo_nt_t DMO_NT[] = {
    /* A: the bass; the music box */
    {0, 6, 41}, {7, 2, 45}, {10, 5, 48}, {16, 7, 40}, {24, 5, 45}, {30, 2, 40}, {32, 7, 38}, {40, 2, 45}, {42, 5, 43}, {48, 7, 36},
    {58, 5, 43},
    {4, 2, 72}, {6, 5, 76}, {12, 3, 79}, {20, 4, 74}, {26, 2, 73}, {28, 4, 76}, {36, 2, 77}, {38, 4, 76}, {44, 3, 74}, {50, 3, 71},
    {54, 3, 67}, {58, 5, 74},
    /* B: eighths in octaves; the lead */
    {0, 2, 45}, {2, 2, 45}, {4, 2, 45}, {6, 2, 57}, {8, 2, 45}, {10, 2, 45}, {12, 2, 57}, {14, 2, 45},
    {16, 2, 41}, {18, 2, 41}, {20, 2, 41}, {22, 2, 53}, {24, 2, 41}, {26, 2, 41}, {28, 2, 53}, {30, 2, 41},
    {32, 2, 48}, {34, 2, 48}, {36, 2, 48}, {38, 2, 60}, {40, 2, 48}, {42, 2, 48}, {44, 2, 60}, {46, 2, 48},
    {48, 2, 43}, {50, 2, 43}, {52, 2, 43}, {54, 2, 55}, {56, 2, 43}, {58, 2, 43}, {60, 2, 47}, {62, 2, 43},
    {0, 6, 76}, {6, 6, 79}, {12, 4, 76}, {16, 6, 74}, {22, 9, 72}, {32, 6, 76}, {38, 6, 79}, {44, 4, 84}, {48, 6, 83}, {54, 4, 79},
    {58, 6, 74},
    /* C: the bass; the bells */
    {0, 3, 45}, {3, 1, 57}, {6, 2, 45}, {10, 2, 48}, {13, 1, 40}, {15, 5, 38}, {21, 1, 50}, {24, 2, 45}, {28, 2, 42}, {32, 4, 41},
    {37, 1, 53}, {40, 2, 48}, {43, 2, 45}, {47, 5, 40}, {54, 1, 52}, {56, 2, 40}, {59, 2, 44}, {62, 2, 47},
    {2, 2, 72}, {4, 6, 76}, {18, 4, 78}, {22, 7, 76}, {34, 4, 79}, {38, 4, 76}, {44, 3, 72}, {50, 4, 74}, {54, 2, 71}, {56, 7, 68},
    /* D: the bass; the kalimba, a call and its answer */
    {0, 3, 41}, {6, 3, 41}, {11, 2, 48}, {14, 2, 41}, {16, 3, 43}, {22, 3, 43}, {27, 2, 50}, {32, 3, 45}, {38, 3, 45}, {43, 2, 52},
    {46, 2, 45}, {48, 3, 48}, {54, 3, 48}, {59, 3, 43},
    {2, 2, 72}, {4, 2, 77}, {8, 2, 76}, {10, 2, 72}, {12, 4, 69}, {18, 2, 74}, {20, 2, 79}, {24, 2, 77}, {26, 2, 74}, {28, 4, 71},
    {34, 2, 72}, {36, 2, 76}, {40, 2, 81}, {44, 4, 79}, {52, 2, 76}, {56, 5, 72},
    /* E: the sub; the piano */
    {0, 16, 45}, {16, 16, 41}, {32, 16, 48}, {48, 12, 43}, {60, 4, 47},
    {0, 2, 57}, {2, 2, 64}, {4, 2, 71}, {6, 2, 72}, {8, 2, 76}, {10, 2, 72}, {12, 2, 71}, {14, 2, 64},
    {16, 2, 53}, {18, 2, 60}, {20, 2, 69}, {22, 2, 72}, {24, 2, 76}, {26, 2, 72}, {28, 2, 69}, {30, 2, 60},
    {32, 2, 52}, {34, 2, 60}, {36, 2, 67}, {38, 2, 74}, {40, 2, 76}, {42, 2, 74}, {44, 2, 67}, {46, 2, 60},
    {48, 2, 55}, {50, 2, 62}, {52, 2, 67}, {54, 2, 71}, {56, 2, 74}, {58, 2, 71}, {60, 2, 67}, {62, 2, 62},
};
/* the strokes that make four bars of a rhythm's one or two: there it is gone, or new */
static const uint8_t DMO_HIT[][2] = {            /* {when, the drum} */
    {0, DM_X}, {47, DM_K}, {59, DM_S}, {61, DM_R}, {62, DM_S},
    {0, DM_X}, {56, DM_MT}, {58, DM_MT}, {60, DM_LT}, {61, DM_LT}, {62, DM_LT},
    {31, DM_S}, {46, DM_O}, {59, DM_S}, {61, DM_S}, {63, DM_S},
    {30, DM_HT}, {31, DM_MT}, {58, DM_HT}, {60, DM_MT}, {62, DM_LT},
    {0, DM_X}, {60, DM_LT},
};

/* a factory sound by its name, as loop pat's own on track t */
static void dmo_sound(uint32_t pat, uint32_t t, const char *name)
{
    static const uint8_t E[2] = {ENGI_VA, ENGI_FM6};
    cf_snd_t m;
    uint32_t i, k;
    memset(&m, 0, sizeof m);
    cfk_drop(pat + 1u, t);
    for (i = 0; i < 2u; i++)
        for (k = 0; k < ENGINES[E[i]]->npresets; k++)
            if (cb_streq(ENGINES[E[i]]->presets[k].name, name)) {
                m.engine = E[i];
                m.kind = PK_FACTORY;
                m.fk = (uint8_t)k;
                m.pos = (uint16_t)pool_pos_factory(E[i], k);
                str_cpy(m.name, name, sizeof m.name);
                cfps_set(pat, t, &m);
                return;
            }
    cfps_set(pat, t, 0);
}
static void dmo_put(void)
{
    const dmo_ch_t *c = DMO_CH;
    const dmo_nt_t *q = DMO_NT;
    const uint8_t (*x)[2] = DMO_HIT;
    uint32_t major = (CF_SCALES[cs.chord.scale % CF_NSCALES].mask >> 4) & 1u, i, k, l, t;
    int up = ((int)cs.chord.tonic + (major ? 0 : 3)) % 12;
    if (up > 6)
        up -= 12;
    sq_stop_all();
    cs.beats = 4;
    cs.bpm = DMO_BPM;
    cf_send_metro();
    cf_send_config();
    for (i = 0; i < DMO_N; i++) {
        const dmo_t *d = &DMO[i];
        sq_pat_t *p = &sq_st.pat[i];
        uint32_t odd[3] = {0, 0, 0};
        sq_touch_pat(i);
        sq_fresh(p, 4);
        p->follow = 0;
        p->tonic = cs.chord.tonic;
        p->scale = cs.chord.scale;
        lp_beat_put(p, d->rhy);
        for (l = 0; l < SQ_NLANE; l++)
            for (k = DM_RHY[d->rhy].bars; k < 4u; k++)
                p->hit[l][k] = p->hit[l][k - DM_RHY[d->rhy].bars];
        p->tb[SQ_DRUMS] = 4;
        for (k = 0; k < d->nx; k++, x++)
            p->hit[(*x)[1]][(*x)[0] / 16u] ^= SQ_HIT((*x)[0] % 16u);
        for (k = 0; k < (uint32_t)d->nc + d->nb + d->nl; k++) {
            sq_ev_t e;
            uint32_t at, len;
            memset(&e, 0, sizeof e);
            e.rootkey = 0xFF;                    /* (as written: no keys of HOME's made them) */
            e.algo_oct = 3u << 2;
            if (k < d->nc) {
                uint32_t iv = c->iv[0] | (uint32_t)c->iv[1] << 8;
                int n = c->lo + up;
                e.trk = SQ_CHORDS;
                e.mask = 1;                      /* (the root is the bass's, where the chord has not got it) */
                e.root = (uint8_t)((c->root + up + 12) % 12);
                e.nb = 1;
                e.bass[0] = (uint8_t)(36 + e.root);
                for (;; iv >>= 4) {
                    e.note[e.n++] = (uint8_t)n;
                    e.mask |= (uint16_t)(1u << ((uint32_t)(n + 12 - e.root) % 12u));
                    if (!(iv & 15u))
                        break;
                    n += (int)(iv & 15u);
                }
                at = c->at;
                len = c++->len;
            } else {
                e.trk = k < (uint32_t)d->nc + d->nb ? SQ_BASS : SQ_LAYER;
                e.n = 1;
                e.mask = 1;
                e.note[0] = (uint8_t)(q->note + up);
                e.root = e.note[0] % 12u;
                at = q->at;
                len = q++->len;
            }
            odd[e.trk] |= at | len;
            e.bar = (uint8_t)(at / 16u);
            e.pos = (uint8_t)(at % 16u * 6u);
            e.len = (uint16_t)(len * 6u);
            sq_put(p, &e);
        }
        for (t = 0; t < 3u; t++) {
            for (k = 0; k < SQ_BARS; k++)
                p->steps[t][k] = odd[t] & 1u ? 4u : 2u;
            dmo_sound(i, t, d->snd[t]);
        }
    }
    sqh.busy = sqh.has = 0;                      /* (no undo: it would be one loop's of the five) */
    squ.pat = 0;
    cv_turned(1);
    cf_message("New loops on A to E\nTempo 100");
}
