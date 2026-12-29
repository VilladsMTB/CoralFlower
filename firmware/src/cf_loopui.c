/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower, Custom Edition: LOOP, looper and sequencer in one (its picture: cf_loopv.c). Included by cf_ui.c after
 * cf_sequi.c. Ten loops A..J (cf_seqd.c), each three layers, with any sound and all the keys play, single notes, chords or a
 * bass a few octaves down, and the drums. The song is a row of them.
 *
 *   REC         records the layer in the frame, again ends the take; held, the last one is undone (cf_sequi.c sq_take)
 *   SELECT      the loop, A..J, after them the song; an empty letter is a new loop
 *   ALGORITHM   the layer: 1, 2, 3, Drums, the Click
 *   PRESETS     the layer's sound, the drums' kit, the click's sound
 *   knobs       VOLUME, SOUND, OCTAVE, PLAYS; Drums VOLUME, RHYTHM, SWING, HUMAN; Click LEVEL, SOUND, TEMPO, TIME SIG
 *   ENV         Tidy (HUMAN's left end: every take is tidied by itself); FX held, the live effects (cf_liveui.c)
 *   LFO         how the layer plays, as PLAYS: as is, backwards, at half speed, doubled; held a variation in a free letter
 *   SEQ held    the lower keys are the layer's steps (cf_sequi.c sq_stp_down); EDIT then opens the track's own page
 *   EDIT held   a key takes out what it plays (sq_erase_poll); GLO held the knobs are the four volumes
 *   SEL         the layer silent, held it clears; ARP its arpeggiator; EDIT its sound, again back; on the Click EDIT taps
 *               the tempo
 *   OCT         held with a pad (the Drums): it rolls (cf_sequi.c sq_roll)
 * In a track open ENV and ARP do the same with the track there, LFO a variation. */

/* what RHYTHM and Tidy work from: the loop as it was before them. Turned on or back they begin there each time, while the
 * layer is as they left it */
static sq_pat_t lp_was __attribute__((section(".ble_bss"), aligned(4)));
static uint32_t lp_sum(const sq_pat_t *p, uint32_t trk)
{
    return (trk == SQ_DRUMS ? cfs_fnv(p->hit, sizeof p->hit) : cfs_fnv(p->ev, p->nev * sizeof p->ev[0])) ^
           ((uint32_t)p->ts[trk] << 8 | p->tb[trk]) * 257u;
}
static sq_pat_t *lp_of(uint32_t pat) { return pat < SQ_NPAT ? &sq_st.pat[pat] : &sq_drn.p; }   /* (SQ_NPAT: the drone's drums) */
static int lp_same(uint32_t kind, uint32_t pat, uint32_t trk)
{
    return lpu.kind == kind && lpu.pat == pat && lpu.trk == trk && lpu.sum == lp_sum(lp_of(pat), trk);
}
static void lp_begin(uint32_t kind, uint32_t pat, uint32_t trk)
{
    if (lp_same(kind, pat, trk))
        return;
    lp_was = *lp_of(pat);
    lpu.kind = (uint8_t)kind;
    lpu.pat = (uint8_t)pat;
    lpu.trk = (uint8_t)trk;
    lpu.lv = 0;
}
static int lp_plays(uint32_t pat) { return cf_sn.sq_on && !cf_sn.sq_song && cf_sn.sq_pat == pat; }
static int lp_kind(uint32_t kind) { return lp_same(kind, squ.pat, squ.trk) ? lpu.lv : 0; }

/* ----------------------------------------------------- OCTAVE and PLAYS --- */
/* what lp_was's layer is, played another way (how: 1 backwards, 2 at half speed, 3 doubled), in p. Always from lp_was, so
 * turned back it is as it was. 0: it does not go (half speed: 8 bars at most) */
static const char *const LP_HOW[4] = {"As played", "Reverse", "Half speed", "Double"};
static int lp_put_how(sq_pat_t *p, uint32_t trk, uint32_t how)
{
    const sq_pat_t *w = &lp_was;
    uint32_t n = sq_tbars(w, trk), m = how == 2u ? 2u * n : how == 3u && !(n & 1u) ? n / 2u : n, all = n * SQ_U, o, i, k, l, s;
    uint32_t twice = how == 3u && n & 1u, st = sq_dsteps(), big = n * st;
    if (sq_ts(w, trk) + m > SQ_BARS)
        return 0;
    if (trk == SQ_DRUMS) {
        o = sq_ts(w, trk);
        for (l = 0; l < SQ_NLANE; l++) {
            memcpy(p->hit[l], w->hit[l], sizeof p->hit[l]);
            for (i = 0; how && i < m; i++)
                p->hit[l][o + i] = 0;
            for (i = 0; how && i < big; i++) {
                uint32_t h = w->hit[l][o + i / st] >> i % st & (SQ_HIT(0) | SQ_ACC(0));
                s = how == 1u ? big - 1u - i : how == 2u ? 2u * i : i / 2u;
                p->hit[l][o + s / st] |= h << s % st;
                if (twice)
                    s += big / 2u, p->hit[l][o + s / st] |= h << s % st;
            }
        }
    } else {
        for (i = 0; i < p->nev;)
            if (p->ev[i].trk == trk)
                sq_del(p, i);
            else
                i++;
        o = sq_ts(w, trk) * SQ_U;
        for (i = 0; i < w->nev; i++) {
            sq_ev_t v = w->ev[i];
            if (v.trk != trk || !sq_ev_on(&v))
                continue;
            s = sq_ev_start(w, &v) - o;          /* (what lies before its bars wraps: past the end) */
            for (k = 0; k <= twice; k++) {
                uint32_t t = s, len = w->ev[i].len;
                if (how && s < all) {
                    len = s + len > all ? all - s : len;
                    t = how == 1u ? all - s - len : how == 2u ? 2u * s : s / 2u + k * all / 2u;
                    len = how == 2u ? 2u * len : how == 3u ? (len + 1u) / 2u : len;
                } else if (k) {
                    break;
                }
                v.bar = (uint8_t)((o + t) / SQ_U);
                v.pos = (uint8_t)((o + t) % SQ_U);
                v.len = (uint16_t)len;
                (void)sq_put(p, &v);
            }
        }
    }
    p->tb[trk] = (uint8_t)m;
    return 1;
}
/* a free take is over, ms long: as many bars (1, 2, 4, 8) as bring its tempo nearest to the one set, which stays when it is
 * within 3 %. What was played goes on that grid, the drums out of the notes, where they waited. 0: nothing is left */
static int lp_fit(sq_pat_t *p, uint32_t trk, uint32_t ms)
{
    uint32_t n, bars = 1, bpm = cs.bpm, near = ~0u, all = ms * (20u * cs.beats) / 100u * SQ_UB / 600u, su = SQ_U / sq_dsteps(), i;
    char m[24];
    if (ms < 400u || !all)
        return 0;
    for (n = 1; n <= SQ_BARS; n *= 2u) {
        uint32_t b = (n * cs.beats * 60000u + ms / 2u) / ms, r = b > cs.bpm ? b * 1000u / cs.bpm : cs.bpm * 1000u / b;
        if (r < near) {
            near = r;
            bars = n;
            bpm = b;
        }
    }
    if (near > 1030u) {
        cs.bpm = (uint16_t)clampi((int)bpm, 30, 300);
        cf_send_metro();
        cf_send_config();
    }
    lp_was = *p;
    lpu.kind = LP_NONE;
    n = bars * SQ_U;
    p->nev = 0;
    for (i = 0; i < SQ_NTRK; i++) {
        p->ts[i] = 0;
        p->tb[i] = (uint8_t)bars;
    }
    p->bars = (uint8_t)bars;
    for (i = 0; i < lp_was.nev; i++) {
        sq_ev_t v = lp_was.ev[i];
        uint32_t u = v.bar * SQ_U + v.pos, at = (u * n + all * su / 2u) / (all * su), len;
        if (squ.ropen && v.bar == squ.rbar && v.pos == squ.rpos)
            v.len = (uint16_t)(all > u ? all - u : 1u);   /* (still held: to the end) */
        len = (v.len * n + all * su / 2u) / (all * su) * su;
        if (at * su >= n)                        /* (with the REC on the "1": the next time round's) */
            continue;
        v.bar = (uint8_t)(at * su / SQ_U);
        v.pos = (uint8_t)(at * su % SQ_U);
        v.len = (uint16_t)(len ? len : su);
        if (v.trk == SQ_DRUMS)
            p->hit[v.note[0] % SQ_NLANE][v.bar] |= SQ_HIT(v.pos / su) | (v.mask ? SQ_ACC(v.pos / su) : 0u);
        else
            sq_put(p, &v);
    }
    for (i = 0; i < p->nev; i++)
        if (p->ev[i].len > sq_room(p, &p->ev[i]))
            p->ev[i].len = (uint16_t)sq_room(p, &p->ev[i]);
    squ.ropen = 0;
    kint(m, (int)bars, bars == 1u ? " bar, " : " bars, ");
    kint(m + str_len(m), cs.bpm, " BPM");
    cf_message(m);
    return sq_own(p, trk);
}
static void lp_how(int d)                        /* PLAYS turned, LFO tapped */
{
    sq_pat_t t;
    uint32_t pat = squ.pat, trk = squ.trk, how;
    if (sq_busy())
        return;
    if (!sq_track_has(sq_cur(), trk)) {
        cf_message("[REC] something first");
        return;
    }
    how = (uint32_t)lp_kind(LP_PLAYS);
    sq_act();
    lp_begin(LP_PLAYS, pat, trk);
    do {
        how = (uint32_t)wrapi((int)how + d, 4);
        t = sq_st.pat[pat];
    } while (!lp_put_how(&t, trk, how));         /* (as played always goes) */
    lpu.lv = (uint8_t)how;
    lpu.sum = lp_sum(&t, trk);
    fm1_irq_off();
    sq_st.pat[pat] = t;
    fm1_irq_on();
    if (lp_plays(pat))
        cf_post(CFE_SEQ, 7, 0, 0);               /* (its bars again) */
    cf_message(LP_HOW[how]);
}
static uint32_t lp_low(void)                     /* the layer's lowest note, 0xFF: nothing in it */
{
    const sq_pat_t *p = sq_cur();
    uint32_t i, j, n = 0xFF;
    for (i = 0; i < p->nev; i++)
        for (j = 0; p->ev[i].trk == squ.trk && sq_ev_on(&p->ev[i]) && j < p->ev[i].n; j++)
            if (p->ev[i].note[j] < n)
                n = p->ev[i].note[j];
    return n;
}
static int lp_shift(sq_pat_t *p, int d, int put) /* 0: a note would leave the keys */
{
    uint32_t i, j;
    for (i = 0; i < p->nev; i++)
        for (j = 0; p->ev[i].trk == squ.trk && j < p->ev[i].n; j++) {
            int n = p->ev[i].note[j] + d;
            if (put)
                p->ev[i].note[j] = (uint8_t)n;
            else if (n < 12 || n > 120)
                return 0;
        }
    return 1;
}
static void lp_octave(int d)                     /* the layer's notes an octave up or down; before it has any the keys */
{
    sq_pat_t *p = sq_cur();
    int same = lp_same(lpu.kind, squ.pat, squ.trk);
    if (sq_busy())
        return;
    d = d < 0 ? -12 : 12;
    if (lp_low() == 0xFFu) {
        cs.chord.octave = (int8_t)clampi(cs.chord.octave + d / 12, -3, 3);
        cf_send_config();
        return;
    }
    if (!lp_shift(p, d, 0)) {
        cf_message(d < 0 ? "That is as low as it goes" : "That is as high as it goes");
        return;
    }
    sq_touch();
    fm1_irq_off();
    lp_shift(p, d, 1);
    fm1_irq_on();
    if (same) {                                  /* (PLAYS and Tidy go on from there) */
        lp_shift(&lp_was, d, 1);
        lpu.sum = lp_sum(p, squ.trk);
    }
}
static void lp_knob_info(int k, cf_knob_t *o)
{
    uint32_t n = lp_low();
    if (k == 2) {
        kfmt(o->name, 12, "OCTAVE");
        kint(o->val, n == 0xFFu ? cs.chord.octave : (int)n / 12 - 1, 0);
        if (n != 0xFFu) {                        /* (its lowest note) */
            char b[6];
            cf_pc_name(n % 12u, &cu_spell, b);
            str_cpy(b + str_len(b), o->val, 3);
            kfmt(o->val, 14, b);
        }
    } else {
        kfmt(o->name, 12, "PLAYS");
        kfmt(o->val, 14, LP_HOW[lp_kind(LP_PLAYS)]);
        o->dis = n == 0xFFu;
    }
}

/* ---------------------------------------------------------------- RHYTHM --- */
/* the ready rhythm the drums are now: its place in its TIME SIG's list + 1 (0: the player's own, or none) */
static uint32_t lp_beat_at(const sq_pat_t *p)
{
    uint32_t r, k = 0, l, b, n = sq_tbars(p, SQ_DRUMS), b0 = sq_ts(p, SQ_DRUMS);
    if (sq_empty(p) || !sq_drums(p))
        return 0;
    for (r = 0; r < DM_N; r++) {
        int same;
        if (DM_RHY[r].beats != cs.beats)
            continue;
        k++;
        same = n % DM_RHY[r].bars == 0u;
        for (b = 0; b < n && same; b++)
            for (l = 0; l < SQ_NLANE && same; l++)
                same = p->hit[l][b0 + b] == dm_mask(r, l, b % DM_RHY[r].bars);
        if (same)
            return k;
    }
    return 0;
}
/* rhythm r is its drums: bars, kit, levels and SWING */
static void lp_beat_put(sq_pat_t *p, uint32_t r)
{
    const dm_rhythm_t *y = &DM_RHY[r % DM_N];
    uint32_t l, b, kit = p == &sq_drn.p ? p->kit : y->kit;   /* (the drone's stay in the kit they are in) */
    for (l = 0; l < SQ_NLANE; l++) {
        for (b = 0; b < SQ_BARS; b++)
            p->hit[l][b] = dm_mask(r, l, b);     /* (past its bars: 0) */
        p->dkit[l] = (uint8_t)kit;
        p->dlev[l] = dm_row(r, l) ? dm_row(r, l)->lev & 127u : 100u;
    }
    p->kit = (uint8_t)kit;
    p->swing = y->swing;
    p->ts[SQ_DRUMS] = 0;
    p->tb[SQ_DRUMS] = y->bars;
}
static void lp_beat_info(cf_knob_t *o)
{
    const sq_pat_t *p = sq_cur();
    uint32_t at = lp_beat_at(p);
    kfmt(o->name, 12, "RHYTHM");
    kfmt(o->val, 14, at ? DM_RHY[dm_nth(cs.beats, at - 1u)].name : !sq_empty(p) && sq_drums(p) ? "Own" : "Off");
}
/* turned: the ready ones of this TIME SIG; the first place, at the left end, is what was there before (nothing, or the player's own).
 * Heard at once: the loop plays if nothing does, and stops again with a beat turned away that way */
static void lp_beat_turn(int d)
{
    sq_pat_t *p = sq_cur();
    uint32_t at, pat = drn_pads() ? SQ_NPAT : squ.pat;
    if (sq_busy())
        return;
    if (sq_empty(p))
        sq_fresh_kept(p);
    at = lp_beat_at(p);
    if (!lp_same(LP_BEAT, pat, SQ_DRUMS)) {
        lp_begin(LP_BEAT, pat, SQ_DRUMS);
        if (at)                                  /* (a ready one already: before it, nothing) */
            memset(lp_was.hit, 0, sizeof lp_was.hit);
    }
    at = (uint32_t)clampi((int)at + d, 0, (int)dm_count(cs.beats));
    if (at) {
        lp_beat_put(p, dm_nth(cs.beats, at - 1u));
    } else {
        memcpy(p->hit, lp_was.hit, sizeof p->hit);
        memcpy(p->dkit, lp_was.dkit, sizeof p->dkit);
        memcpy(p->dlev, lp_was.dlev, sizeof p->dlev);
        p->kit = lp_was.kit;
        p->swing = lp_was.swing;
        p->ts[SQ_DRUMS] = lp_was.ts[SQ_DRUMS];
        p->tb[SQ_DRUMS] = lp_was.tb[SQ_DRUMS];
    }
    p->mute &= (uint8_t)~(1u << SQ_DRUMS);
    lpu.sum = lp_sum(p, SQ_DRUMS);
    sq_changed(p);
    if (pat == SQ_NPAT)
        return;
    if (!cf_sn.sq_on && at) {
        cf_post(CFE_SEQ, 1, squ.pat, 0);
        lpu.ran = cu.now;
    } else if (!at && lpu.ran && !p->nev) {
        cf_post(CFE_SEQ, 0, 0, 0);
        lpu.ran = 0;
    } else if (cf_sn.sq_on) {
        cf_post(CFE_SEQ, lp_plays(squ.pat) ? 7 : 3, squ.pat, 0);
    }
}

/* ------------------------------------------------------------------ Tidy --- */
/* The layer drawn to the nearest 1/8, once more the nearest 1/4, a third time back as it was played (0). A chord struck
 * twice, or a little early or late, is one on the beat then. Always from how it was played (lp_was), so no press adds to
 * the one before. g: the step, in 1/24 of a beat (1: as it is) */
static const sq_ev_t *lp_next(uint32_t trk, uint32_t from, uint32_t end)   /* the first event of lp_was's from there on, or 0 */
{
    const sq_ev_t *e, *at = 0;
    uint32_t i, s, best = end;
    for (i = 0; i < lp_was.nev; i++) {
        e = &lp_was.ev[i];
        s = sq_ev_start(&lp_was, e);
        if (e->trk == trk && sq_ev_on(e) && s >= from && s < best) {
            best = s;
            at = e;
        }
    }
    return at;
}
/* one of them put into p from r to about e; past the layer's end (end) its first step (o), when nothing is there. 1: it
 * moved */
static int lp_tidy_put(sq_pat_t *p, sq_ev_t *v, uint32_t r, uint32_t e, uint32_t g, uint32_t o, uint32_t end)
{
    uint32_t t = o + (e - o + g / 2u) / g * g, was = sq_ev_start(p, v), len = v->len, i;
    if (r >= end) {
        for (i = 0; i < p->nev; i++)
            if (p->ev[i].trk == v->trk && sq_ev_start(p, &p->ev[i]) == o)
                return 1;
        t = t > end ? o + t - end : o;
        r = o;
    }
    v->bar = (uint8_t)(r / SQ_U);
    v->pos = (uint8_t)(r % SQ_U);
    v->len = (uint16_t)(t > r + g ? t - r : g);
    if (v->len > sq_room(p, v))
        v->len = (uint16_t)sq_room(p, v);
    sq_put(p, v);
    return r != was || v->len != len;
}
static int lp_tidy_notes(sq_pat_t *p, uint32_t trk, uint32_t g)
{
    uint32_t o = sq_ts(&lp_was, trk) * SQ_U, end = o + sq_tbars(&lp_was, trk) * SQ_U, at = o, i, s, r;
    uint32_t s0 = 0, r0 = 0, e0 = 0;             /* .. the one taken: where it was struck, goes to, ended last */
    sq_ev_t v;
    int have = 0, moved = 0;
    for (i = 0; i < p->nev;) {                   /* (what the layer keeps outside its bars stays) */
        s = sq_ev_start(p, &p->ev[i]);
        if (p->ev[i].trk == trk && sq_ev_on(&p->ev[i]) && s >= o && s < end)
            sq_del(p, i);
        else
            i++;
    }
    for (;;) {
        const sq_ev_t *e = lp_next(trk, at, end);
        s = e ? sq_ev_start(&lp_was, e) : 0u;
        r = e ? o + (s - o + g / 2u) / g * g : 0u;
        if (have && e && (r == r0 || s - s0 < g * 2u / 3u)) {   /* struck again at once: one, the longer one's notes */
            if (e->len > v.len)
                v = *e;
            moved = 1;
        } else {
            if (have)
                moved |= lp_tidy_put(p, &v, r0, e0, g, o, end);
            if (!e)
                return moved;
            v = *e;
            have = 1;
            s0 = s;
            r0 = r;
            e0 = 0;
        }
        if (s + e->len > e0)
            e0 = s + e->len;
        at = s + 1u;
    }
}
static void lp_tidy_drums(sq_pat_t *p, uint32_t g)   /* a hit between two steps: on the one before it, accent and all */
{
    uint32_t q = g * sq_dsteps() / SQ_U, l, b, i;
    for (l = 0; q > 1u && l < SQ_NLANE; l++)
        for (b = 0; b < SQ_BARS; b++) {
            uint32_t h = lp_was.hit[l][b], o = 0;
            for (i = 0; i < 16u; i++)
                o |= (h >> i & (SQ_HIT(0) | SQ_ACC(0))) << i / q * q;
            p->hit[l][b] = o;
        }
}
static int lp_tidy_to(uint32_t pat, uint32_t trk, uint32_t lv)   /* 1: it is not as it was played */
{
    sq_pat_t t;
    int moved;
    lp_begin(LP_TIDY, pat, trk);
    t = sq_st.pat[pat];
    if (trk == SQ_DRUMS) {
        memcpy(t.hit, lp_was.hit, sizeof t.hit);
        lp_tidy_drums(&t, lv * 12u);
        moved = memcmp(t.hit, lp_was.hit, sizeof t.hit) != 0;
    } else {
        moved = lp_tidy_notes(&t, trk, lv ? lv * 12u : 1u);
    }
    lpu.lv = (uint8_t)lv;
    lpu.sum = lp_sum(&t, trk);
    fm1_irq_off();                               /* (the player reads it: all of it at once) */
    sq_st.pat[pat] = t;
    fm1_irq_on();
    return moved;
}
static const char *const LP_TIDIED[3] = {"As you played it", "Tidy: to the nearest 1/8", "Tidy: to the nearest 1/4"};
static void lp_tidy(void)                        /* ENV tapped */
{
    uint32_t lv = 1;
    if (lp_click() || !sq_track_has(sq_cur(), squ.trk)) {
        cf_message("Nothing to tidy here");
        return;
    }
    if (lp_same(LP_TIDY, squ.pat, squ.trk))
        lv = (lpu.lv + 1u) % 3u;
    sq_act();
    cf_message(lp_tidy_to(squ.pat, squ.trk, lv) || !lv ? LP_TIDIED[lv] : "Tidy already");
}
static void lp_take_tidy(uint32_t pat, uint32_t trk)   /* a take ended, HUMAN at Tidy: its notes to the 1/8 */
{
    if (pat >= SQ_NPAT || trk >= SQ_DRUMS || !sq_track_has(&sq_st.pat[pat], trk))
        return;
    sq_touch();                                  /* (the take's own action: one undo) */
    if (lp_tidy_to(pat, trk, 1u))
        cf_message(LP_TIDIED[1]);
}

/* ------------------------------------------------------------- Variation --- */
/* LFO: the loop once more in a free letter, a little different: a fill at its end and an off-beat in the drums, a chord
 * struck again halfway or an eighth early, a bass note an octave up. Pressed again there: other changes */
static uint32_t lp_dice(uint32_t n)              /* 0 .. n - 1 */
{
    static uint32_t s;
    s = s * 1664525u + 1013904223u + cu.now;
    return (s >> 16) % n;
}
static void lp_vary_drums(sq_pat_t *p)
{
    static const uint8_t FILL[4][4] = {{DM_S, DM_S, DM_S, DM_S}, {DM_HT, DM_HT, DM_MT, DM_LT},
                                       {SQ_NLANE, DM_S, SQ_NLANE, DM_S}, {DM_S, SQ_NLANE, DM_LT, DM_LT}};
    const uint8_t *f = FILL[lp_dice(4)];
    uint32_t st = sq_dsteps(), b0, last, l, i, s;
    sq_span(p, SQ_DRUMS);                        /* (written out: the fill comes once) */
    b0 = sq_ts(p, SQ_DRUMS);
    if (sq_tbars(p, SQ_DRUMS) == 1u && !b0) {
        sq_copy_track_bar(p, SQ_DRUMS, 0, 1);
        p->tb[SQ_DRUMS] = 2;
    }
    last = b0 + sq_tbars(p, SQ_DRUMS) - 1u;
    if (lp_dice(2) && last > b0)                 /* (one of its other bars: a kick more, or the hat open) */
        p->hit[DM_K][b0 + lp_dice(last - b0)] |= SQ_HIT(st - 2u);
    else if (last > b0)
        for (s = b0 + lp_dice(last - b0), l = DM_H; l <= DM_O; l++)
            p->hit[l][s] = (p->hit[l][s] & ~(SQ_HIT(st - 2u) | SQ_ACC(st - 2u))) | (l == DM_O ? SQ_HIT(st - 2u) : 0u);
    for (i = 0; i < 4u; i++) {
        s = st - 4u + i;
        for (l = DM_S; l < SQ_NLANE; l++)
            p->hit[l][last] &= ~(SQ_HIT(s) | SQ_ACC(s));
        if (f[i] < SQ_NLANE)
            p->hit[f[i]][last] |= SQ_HIT(s) | (i == 3u ? SQ_ACC(s) : 0u);
    }
}
static void lp_vary_notes(sq_pat_t *p, uint32_t trk)
{
    uint32_t n = (uint32_t)sq_count(p, trk), k = n ? lp_dice(n) : 0u, i, h, s;
    for (i = 0; i < p->nev; i++) {
        sq_ev_t v = p->ev[i];
        if (v.trk != trk || k-- || !sq_ev_on(&v))
            continue;
        s = sq_ev_start(p, &v);
        h = (v.len / 2u + 6u) / 12u * 12u;
        if (trk != SQ_BASS && s >= sq_ts(p, trk) * SQ_U + 12u && lp_dice(2)) {
            sq_del(p, i);                        /* an eighth early */
            s -= 12u;
            v.len = (uint16_t)(v.len + 12u);
        } else if (h && h < v.len) {             /* again, halfway */
            s += h;
            v.len = (uint16_t)(v.len - h);
            if (trk == SQ_BASS && (v.algo_oct >> 2 & 7u) < 6u && v.note[0] < 72u) {
                v.algo_oct = (uint8_t)(v.algo_oct + 4u);
                v.note[0] = (uint8_t)(v.note[0] + 12u);
            }
        }
        v.bar = (uint8_t)(s / SQ_U);
        v.pos = (uint8_t)(s % SQ_U);
        sq_put(p, &v);
        return;
    }
}
static void lp_vary(void)
{
    char m[32];
    uint32_t from = squ.pat, to = from, k, t;
    if (!sq_has(from)) {
        cf_message("Nothing to vary yet");
        return;
    }
    if (lpu.kind == LP_VARY && lpu.pat == from && lpu.sum == cfs_fnv(sq_cur(), sizeof(sq_pat_t)) && sq_has(lpu.vfrom)) {
        from = lpu.vfrom;                        /* (it is one, as it came: another of the same loop) */
    } else {
        for (k = 1; k < SQ_NSEQ && sq_has((from + k) % SQ_NSEQ); k++)
            ;
        if (k == SQ_NSEQ) {
            cf_message("All ten are used:\nclear one first");
            return;
        }
        to = (from + k) % SQ_NSEQ;
    }
    sq_copy_pattern(from, to);
    if (sq_own(&sq_st.pat[to], SQ_DRUMS))
        lp_vary_drums(&sq_st.pat[to]);
    for (t = 0; t < SQ_DRUMS; t++)
        lp_vary_notes(&sq_st.pat[to], t);
    lpu.kind = LP_VARY;
    lpu.pat = (uint8_t)to;
    lpu.vfrom = (uint8_t)from;
    lpu.sum = cfs_fnv(&sq_st.pat[to], sizeof(sq_pat_t));
    squ.pat = (uint8_t)to;
    cv_turned(1);
    cf_send_config();
    if (cf_sn.sq_on)
        cf_post(CFE_SEQ, lp_plays(to) ? 7 : 3, to, 0);
    str_cpy(m, "Loop ", sizeof m);
    t = str_len(m);
    str_cpy(m + t, "B: A with a twist", sizeof m - t);
    m[t] = (char)('A' + to);
    m[t + 3u] = (char)('A' + from);
    cf_message(m);
}

/* ------------------------------------------------------------ the screen --- */
static int drn_sings(void);                      /* (cf_drone.c) */
/* a screen opens (cf_ui.c ui_open; was: the one before): the letters' page or the song's, as squ.pat has it. From the
 * ringing DRONE: on the Drums, to play them over it */
static void lp_open(uint32_t was)
{
    if (sqk.on && (cu.scr == SCR_SQ || cu.scr == SCR_SEQ))
        squ.pat = sqk.pat;
    if (cu.scr == SCR_SQ || cu.scr == SCR_SEQ)
        cu.scr = squ.pat == SQ_SONGPG ? SCR_SQ : SCR_SEQ;
    lpu.ed = (was == SCR_SEQ || lpu.ed) && (cu.scr == SCR_EDIT || cu.scr == SCR_ENV || cu.scr == SCR_SAVE);
    if (cu.scr != SCR_SEQ)
        return;
    if (sqk.on)
        squ.trk = sqk.trk;
    else if (was == SCR_DRONE && drn_sings())
        squ.trk = SQ_DRUMS;
    else
        return;
    lpu.click = 0;
}
/* The Click: EDIT tapped on the beat sets the TEMPO, from the second tap on, the better the longer. A rest of two seconds
 * begins a new count; a gap much longer or shorter than the ones before it is a new tempo already. The taps are timed as
 * the scan saw them, not as the frames let them through */
static void lp_tap(void)
{
    uint32_t t = fm1_ms - (fm1_ticks() - CF_BTN_T0(panel.btn[B_EDIT] % 14u)) / FM1_TICKS_PER_US / 1000u;
    uint32_t gap = t - lpu.tap, n = lpu.taps, all = lpu.tap - lpu.tap0;   /* (n - 1 gaps so far, all ms) */
    char b[8];
    if (cf_sn.ext_clock) {
        cf_message("MIDI clock sets the tempo");
        return;
    }
    if (!cf_sn.running)
        cf_post(CFE_METRO, 2, 0, 0);
    if (n > 1u && (gap * (n - 1u) * 2u > all * 3u || gap * (n - 1u) * 3u < all * 2u)) {
        lpu.tap0 = lpu.tap;
        n = 1;
    }
    if (!n || gap > 2000u) {
        lpu.tap0 = t;
        n = 0;
    }
    lpu.tap = t;
    lpu.taps = (uint8_t)(n < 200u ? n + 1u : 200u);
    if (!n) {
        cf_message("Tap [EDIT] on the beat");
        return;
    }
    all = t - lpu.tap0;
    cs.bpm = (uint16_t)clampi((int)((60000u * n + all / 2u) / (all ? all : 1u)), 30, 300);
    cf_send_metro();
    cf_send_config();
    kint(b, cs.bpm, 0);
    ui_say("Tempo: ", b);
}
/* the buttons that are the loop's, on its page and in a track (the others: cf_ui.c). 1: done here */
static int lp_button(uint32_t b)
{
    int click = lp_click(), own = b == B_ENV || b == B_LFO || b == B_ARP, lp = cu.scr == SCR_SEQ;
    if (own && squ.pat >= SQ_NPAT) {             /* (the way to what they are elsewhere) */
        char m[40];
        str_cpy(m, "[HOME] first, then [", sizeof m);
        str_cpy(m + str_len(m), b == B_ENV ? "ENV]" : b == B_ARP ? "ARP]" : "LFO]", 6);
        cf_message(m);
        return 1;
    }
    if ((own || (lp && (b == B_EDIT || b == B_SCL))) && sq_busy())
        return 1;
    if (own && b != B_ARP && squ_rec_on()) {     /* (a take in the track open) */
        cf_message("First [REC]: end the take");
        return 1;
    }
    if (lp && b == B_EDIT && !click) {
        if (squ.seq_down) {                      /* (SEQ held: the track's own page, step by step) */
            squ.seq_down = squ.stp = 0;
            sq_edit();
        } else {
            squ.ed_down = cu.now | 1u;           /* (let go: the layer's sound; a key meanwhile: sq_erase_poll) */
            squ.er = 0;
        }
        return 1;
    }
    if (b == B_ENV) {
        lp_tidy();
    } else if (b == B_EDIT && click) {
        lp_tap();
    } else if (b == B_LFO && lp) {
        if (!click)
            squ.lfo_down = cu.now | 1u;          /* (lp_poll) */
    } else if (b == B_LFO) {
        lp_vary();
    } else if (b == B_ARP) {
        if (click || (squ.trk == SQ_BASS && !sq_lp(squ.pat)) || squ.trk == SQ_DRUMS) {
            cf_message(sq_lp(squ.pat) ? "[ARP] works on the layers" : "[ARP] works on Chords\nand Layer");
        } else if (lp && !sq_track_has(sq_cur(), squ.trk)) {   /* (nothing there yet: the keys') */
            cu.arp_on ^= 1u;
            cf_send_config();
            cf_message(cu.arp_on ? "ARP on" : "ARP off");
        } else {
            if (sq_empty(sq_cur()))
                sq_fresh_kept(sq_cur());
            sq_arp_toggle();
        }
    }
    return own || (b == B_EDIT && click);
}
static void lp_poll(void)                        /* every frame */
{
    if (cu_beat_lv && (cf_sn.sq_on || (!cf_sn.running && cu.now - lpu.lift > 500u))) {
        cu_beat_lv = 0;                          /* (the beat alone is over: the click as LEVEL has it) */
        cf_send_metro();
    }
    if (lpu.ran && !cf_sn.sq_on && cu.now - lpu.ran > 300u)
        lpu.ran = 0;
    if (squ.lfo_down) {                          /* LFO: a tap the next way to play, held a variation */
        int held = (fm1_in.buttons >> panel.btn[B_LFO]) & 1u;
        if (cu.scr != SCR_SEQ) {
            squ.lfo_down = 0;
        } else if (!held) {
            squ.lfo_down = 0;
            lp_how(1);
        } else if (cu.now - squ.lfo_down >= 600u) {
            squ.lfo_down = 0;
            if (!sq_busy())
                lp_vary();
        }
    }
}
static void cf_led(uint8_t *m, uint32_t id, int on);
static void lp_leds(uint8_t *lit, uint8_t *mid, uint8_t *dim)   /* what its buttons do now (cf_ui.c cf_leds) */
{
    const sq_pat_t *p = sq_cur();
    int click = lp_click(), has = !click && sq_track_has(p, squ.trk), tidy = cx.flags & CX_TIDY;
    if (sqk.on || squ.pat >= SQ_NPAT)            /* (a take: REC alone) */
        return;
    if (cu.scr == SCR_SEQ) {
        cf_led((click && fm1_ms - lpu.tap < 120u) || squ.ed_down ? lit : mid, panel.btn[B_EDIT], 1);
        cf_led((click ? !cf_click_level() : (p->mute >> squ.trk) & 1) ? mid : dim, panel.btn[B_SCL], click || has);
    }
    cf_led(tidy ? lit : dim, panel.btn[B_ENV], 1);
    cf_led(dim, panel.btn[B_LFO], cu.scr == SCR_SEQ ? has : sq_has(squ.pat));
    cf_led(sq_keys_arp() ? lit : dim, panel.btn[B_ARP], !click && squ.trk != SQ_DRUMS && (squ.trk != SQ_BASS || sq_lp(squ.pat)));
}

/* what plays, in a word for the top line (cf_loopv.c draws it): a take and its count-in, a loop, the song, the beat alone;
 * nothing playing, pale, what PLAY would start */
enum { LPQ_NONE, LPQ_PLAY, LPQ_REC, LPQ_RECIN, LPQ_PALE };
static uint32_t lp_plaque(char *b, uint32_t n)
{
    int song = cf_sn.sq_on ? cf_sn.sq_song : sqk.song && sq_st.song.n;
    uint32_t pat = cf_sn.sq_on ? cf_sn.sq_pat : sqk.last;
    if (sqk.on || cf_sn.sq_rec != 0xFFu) {
        int in = cf_sn.sq_cin || (sqk.on && !sqk.rolled);
        if (cf_sn.sq_hold || (sqk.on && sqk.free)) {
            str_cpy(b, in ? "REC: play" : "REC free", n);
            return in ? LPQ_RECIN : LPQ_REC;
        }
        str_cpy(b, in ? "REC in " : "REC ", n);
        if (in)
            kint(b + 7, cf_sn.sq_cin ? (int)((cf_sn.sq_cin + 95u) / 96u) : cs.beats, 0);
        else if (sqk.on == 1u)
            kint(b + 4, (int)(cf_sn.sq_n % SQ_BARS) + 1, "/8");
        return in ? LPQ_RECIN : LPQ_REC;
    }
    if (cf_sn.running && !cf_sn.sq_on) {
        str_cpy(b, "BEAT", n);
        return LPQ_PLAY;
    }
    if (!cf_sn.sq_on && !song && (pat >= SQ_NPAT || !sq_has(pat)))
        return LPQ_NONE;
    str_cpy(b, song ? "SONG " : "LOOP ", n);
    if (cf_sn.sq_on || !song) {
        n = str_len(b);
        b[n] = (char)('A' + pat);
        b[n + 1u] = 0;
    }
    return cf_sn.sq_on ? LPQ_PLAY : LPQ_PALE;
}
