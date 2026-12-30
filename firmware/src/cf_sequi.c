/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower: the SEQUENCER screens' controls (the data: cf_seqd.c; the pictures: cf_seqv.c). Included by cf_ui.c.
 *
 *   SEQ         LOOP (cf_loopui.c), again the SEQUENCER, again HOME
 *   SEQUENCER   a pattern's four tracks, or the song. SELECT turns the pattern (A..J, then the song), ALGORITHM
 *               picks the track (0.7, knob swap B: the upper knob the top row, the lower the list under it; the
 *               owner's pick), EDIT opens it; the knobs are the picked track's (the owner, 2026-10-18: the
 *               tracks' controls at hand): K1 VOLUME, K2 SOUND (DRUMS: RHYTHM, a ready one; PRESETS the kit),
 *               K3 KEY (the pattern follows HOME's key or stays; DRUMS: SWING), K4 MUTE.
 *   the song    a row of patterns, typed: the upper keys are the patterns A..J, a key puts its pattern after the
 *               frame (the owner, 2026-10-18: three knobs to put B after A "непонятно, неинтуитивно"). ALGORITHM
 *               moves the frame (0.7), K1 changes the pattern in it, K2 moves it along, SEL takes it out (the pattern stays),
 *               EDIT goes to that pattern, PLAY plays from it.
 *   a track     CHORDS / BASS: SELECT walks the steps, what the keys play is written on the step under the frame
 *               (while a key is down it is the same step, so a root then a button is one chord; the frame stays
 *               there: SELECT moves it), SEL clears it; K1 LENGTH, K2 STEPS (the frame's bar's grid; what is
 *               written stays where it is in time), K3 BARS, K4 POSITION. DRUMS: the upper keys pick the drum,
 *               the lower keys are the bar's 16 steps: tapped on and off, held an accent; SELECT the bar, K1 the
 *               drum's kit (PRESETS the whole kit), K2 its LEVEL.
 *               SAVE goes back to the tracks. Everywhere here GLO held shows what each control does. */

static void ui_open(uint32_t scr);
static void cf_pop(uint32_t kind, uint32_t ms);
_Static_assert(SQ_NPAT <= CF_NUPPER, "song patterns fit the upper keys");
#define SQ_SONGPG SQ_NPAT                        /* squ.pat: the song */
static const char *const SQ_TRK_NAME[2u * SQ_NTRK] = {"Chords", "Bass", "Layer", "Drums", "Layer 1", "Layer 2", "Layer 3", "Drums"};

static struct {
    uint8_t pat;                 /* the pattern shown, SQ_SONGPG: the song */
    uint8_t trk;                 /* the track picked */
    uint8_t bar, step;           /* the cursor in the open track */
    uint8_t otrk, tbar[SQ_NTRK], tstep[SQ_NTRK];   /* .. whose it is; every track keeps its own */
    uint8_t len;                 /* the length a step gets when written */
    uint8_t lane;                /* DRUMS: the drum picked */
    uint8_t slot;                /* the song: the place picked */
    uint8_t writing;             /* a gesture writes the cursor's step, until every key is up */
    uint32_t serial;             /* the chord model's serial last seen */
    uint32_t glo_down;           /* when GLO went down on these screens (0: up) */
    uint8_t help;                /* GLO tapped: what every control does, over the screen, till GLO again */
    uint8_t help_hold;           /* .. GLO held: while it is down */
    uint32_t rr;                 /* the take's queue: read so far (cf_seqp.c sqp_rw) */
    uint8_t rtrk, rpat;          /* .. the track the take writes (0xFF: a take dropped, nothing), its pattern */
    uint8_t ropen, rbar, rpos;   /* .. where its sounding chord was written (its bar, its place in it) */
    uint32_t edit_down;          /* EDIT down in a CHORDS / BASS / LAYER track (0: up): held, SELECT turned moves the
                                  * frame's chord (the owner, 2026-10-20: "если наводишь на цветочек, зажимаешь EDIT и
                                  * крутишь SELECT, то можно перемещать выбранный аккорд") */
    uint8_t mv, mvi;             /* .. a chord carried: its index in the pattern (it rides with the frame) */
    uint8_t nofr;                /* the frame hidden (CHORDS / BASS / LAYER): a take began, the keys only sound; a
                                  * SELECT turn, PLAY's stop or EDIT opening a track bring it back (the owner,
                                  * 2026-10-20: "Всё же во время проигрывания нужно, чтобы можно было прописывать",
                                  * after a take "после PLAY-паузы можно снова дописывать", "SELECT тоже
                                  * возвращает") */
    uint32_t sel_down;           /* SEL down in a track (0: up): a tap clears the step, held with SELECT turned erases
                                  * all the frame passes over (the owner, 2026-10-19) */
    uint8_t cpy;                 /* .. SELECT turned while it is down: erasing */
    uint8_t sel_off, sel_cue;    /* .. in a track: called off (PLAY, REC, EDIT or OCT+ meanwhile); its cue shown (0.7) */
    uint32_t oct_down;           /* OCT+ down in a track (0: up): a tap is OCT+, held with SELECT turned it copies the
                                  * frame's bar to where the frame goes (the owner's pick, 2026-10-19) */
    uint8_t ocpy, ofrom;         /* .. SELECT turned while it is down; the bar copied */
    uint8_t oct_tap;             /* OCT- (1) or OCT+ (2) went down on the pads, and no pad has rolled with it yet */
    uint32_t roll;               /* the roll the audio side was told: the drums, << 12 how (cf_out.c CFE_SEQ 9) */
    uint32_t pad_ms;             /* when a pad went down last */
    /* Custom Edition, on a loop's page: */
    uint32_t seq_down;           /* SEQ down (0: up): a tap goes HOME, held the lower keys are the steps */
    uint8_t seq_used, stp;       /* .. it was more than a tap; the steps are up */
    uint8_t skey, sstep, swas;   /* .. the step's key down (+ 1), its step, it stood there before (let go, it goes) */
    uint8_t mix;                 /* GLO held: the four knobs are the tracks' volumes */
    uint32_t ed_down;            /* EDIT down (0: up): a tap opens the layer's sound, held a key rubs out what it plays */
    uint32_t er;                 /* .. the keys that do; bit 31: it was more than a tap */

} squ = {.len = 2};
static sq_ev_t sq_brush;                         /* the chord or note played last: what a step gets (n 0: none yet) */

/* a take from HOME (cf_sequi.c sq_home_rec, below) */
static struct {
    uint8_t on;                  /* a take under way (its pattern: pat): 1 a loop's first, which makes its length, 2 a
                                  * layer over it */
    uint8_t pat, last;           /* .. its pattern; the pattern last recorded or opened (0xFF none) */
    uint8_t song;                /* .. the song's page was opened after it (its song not empty): PLAY on HOME plays
                                  * the song (the owner, 2026-10-20: "Когда включён режим песни, выхожу на главный,
                                  * ставлю стоп, начинаю плей — то он не идёт по песне почему-то") */
    uint8_t seen, rolled;        /* the audio side has the take; .. its count-in is over */
    uint8_t live;                /* .. the loop played already when REC came */
    uint8_t got;                 /* .. something of it is written (a take on a SEQUENCER page too) */
    uint8_t free;                /* .. a free one: it is written as played, till its end has found the tempo */
    uint32_t f1;                 /* .. the REC that closes it (cf_now_ms) */
    uint32_t nbar, t, bt;        /* where it was last seen: bars since its first, ticks into the bar, of the bar */
    uint8_t trk;                 /* .. the track it goes into */
    uint8_t from;                /* .. the screen REC was pressed on: a take that leaves nothing goes back there */
} sqk = {.last = 0xFF};
static void sq_home_end(int drop);
/* LOOP's own (cf_loopui.c) */
enum { LP_NONE, LP_BEAT, LP_TIDY };
static struct {
    uint8_t click;               /* the Click is in its frame, no track */
    uint8_t ed;                  /* ENV opened from there: a layer's sound is up; the screen it goes back to */
    uint8_t home;                /* EDIT opened the notes from another screen: EDIT again goes HOME */
    uint32_t env;                /* ENV down (0: up): a tap opens the layer's sound, held it tidies the layer */
    uint8_t level;               /* the click's LEVEL before SEL silenced it */
    uint8_t kind, pat, trk, lv;  /* what BEAT or Tidy last worked on (LP_*), as lp_was has it; how far it was turned */

    uint32_t sum;                /* .. that track as they left it */
    uint32_t lift;               /* when the beat alone was started (cu_beat_lv) */
    uint32_t ran;                /* when RHYTHM started the loop to be heard (0: it did not) */
    uint32_t tap0, tap;          /* the Click: EDIT tapped, the count's first, the last; */
    uint8_t taps;                /* .. how many */
} lpu;
static int lp_click(void) { return cu.scr == SCR_SEQ && lpu.click; }
static const char *sq_trk_name(uint32_t t) { return SQ_TRK_NAME[(t & 3u) + (sq_lp(squ.pat) ? 4u : 0u)]; }
static int sq_free(void) { return sq_lp(sq_cur_pat()); }   /* what the keys and the parts are now is a loop's own */
static int sq_track_has(const sq_pat_t *p, uint32_t t);
static uint32_t lp_next_free(uint32_t pat)       /* its first layer with nothing in it (an older pattern's Bass is none), 3: full */
{
    const sq_pat_t *p = &sq_st.pat[pat % SQ_NPAT];
    uint32_t t;
    for (t = 0; t < SQ_DRUMS && (sq_track_has(p, t) || (t == SQ_BASS && !sq_loopy(p))); t++)
        ;
    return t;
}
static void lp_beat_info(cf_knob_t *o);          /* BEAT: a ready rhythm in the drums (cf_loopui.c) */
static void lp_beat_turn(int d);
static void lp_octave_info(cf_knob_t *o);
static void lp_octave(int d);
static void lp_oct_say(cf_knob_t *o, uint32_t n);
static uint32_t lp_low_ev(const sq_ev_t *e);
static void lp_ev_octave(sq_ev_t *e, int d, int keyed);
static void lp_ev_move(sq_pat_t *p, uint32_t at, int d);
static void lp_take_tidy(uint32_t pat, uint32_t trk);
/* what the first take teaches: one line at a time, each when it is needed, once on a unit (cx.flags, kept with the
 * settings). The owner, 2026-10-20: a four-page tour was "тонна обозначений за раз", and of four hints "3 лишнее, это
 * из интерфейса понятно" (the SEQUENCER page's [EDIT] chip says it): after the first take where it is, back on HOME
 * how to come back, in the first track opened the way out. The rest is in GLO's help */
enum { SQH_TAKE = 2, SQH_HOME = 4, SQH_TRACK = 8 };   /* (cx.flags, beside CX_TIDY) */
static uint8_t sqh_scr = 0xFF;                   /* the screen a hint is up on (0xFF: none): it goes with the screen */

#define SQ_ST(p) sq_steps((p), squ.trk, squ.bar)    /* the frame's bar's steps in the open track */
#define SQ_SU(p) (SQ_U / SQ_ST(p))               /* .. a step's time there (1/24 of a beat) */
/* ------------------------------------------------------------- flash --- */
/* Patterns and song: seven A/B objects, one immutable chunk per background job.
 * Only changed chunks are written; explicit backup and boot migration may wait. */
#define SQ_CHUNK 3840u
#define SQ_NCHUNK 7u
static uint32_t sq_chunk_obj(uint32_t k) { return k < 6u ? OBJ_CFSEQ0 + k : OBJ_CFSEQ6; }
static uint8_t sq_dirty;
static uint32_t sq_changed_ms, sq_retry_ms;
static uint32_t sq_saved[SQ_NCHUNK];             /* each object's FNV as it was last written or read */
typedef char sq_fits_flash[SQ_DISK <= SQ_CHUNK * SQ_NCHUNK ? 1 : -1];

/* undo (REC held, as the looper's): the pattern and the song as they were before the last action, swapped back in;
 * held again, swapped out again (redo). An action: the edits that follow one another within 0.7 s (a knob turned on,
 * a chord written and its length set), or a whole take (REC). pre is the state at the start of each frame's input
 * while no action is under way; the first edit of an action keeps it as the undo */
static struct {
    uint8_t busy, has, pat, prepat, redo, pend;  /* pend: an action under way, its undo kept only if it changed
                                                  * something (a SEL on an empty step, a knob at its end took the
                                                  * last undo away: a review, 2026-10-19) */
    uint32_t last;
    sq_pat_t pre, undo;
    sq_song_t spre, sundo;
} sqh;
static uint8_t squ_rec_on(void) { return cf_sn.sq_rec != 0xFFu || squ.ropen; }   /* (a take under way) */
static void sq_commit(void)                      /* an action ended: the state before it is the undo, if it changed */
{
    if (!sqh.pend)
        return;
    sqh.pend = 0;
    if (!memcmp(&sq_st.pat[sqh.prepat], &sqh.pre, sizeof sqh.pre) && !memcmp(&sq_st.song, &sqh.spre, sizeof sqh.spre))
        return;
    sqh.undo = sqh.pre;
    sqh.sundo = sqh.spre;
    sqh.pat = sqh.prepat;
    sqh.has = 1;
    sqh.redo = 0;
}
static void sq_undo_poll(void)                   /* every frame, before the input */
{
    if (sqh.busy && !squ_rec_on() && !squ.sel_down && !squ.edit_down && !squ.ed_down && cu.now - sqh.last > 700u)
        sqh.busy = 0;
    if (!sqh.busy) {
        sq_commit();
        sqh.prepat = (uint8_t)(squ.pat < SQ_NPAT ? squ.pat : 0u);
        sqh.pre = sq_st.pat[sqh.prepat];
        sqh.spre = sq_st.song;
    }
}
static void sq_touch(void)
{
    if (!sqh.busy) {                             /* a new action: what was before it becomes the undo when it ends,
                                                  * if it changed something (sq_commit) */
        sqh.pend = 1;
        sqh.busy = 1;
    }
    sqh.last = cu.now;
    sq_dirty = 1;
    sq_changed_ms = cu.now;
}
/* .. an action of its own, whatever came just before it: one undo */
static void sq_act(void)
{
    sqh.busy = 0;
    sq_undo_poll();
    sq_touch();
}
/* its first bars: a loop (cf_seqd.c SQ_LOOPY), its layers as loud as HOME plays */
static void sq_new(sq_pat_t *p)
{
    sq_fresh(p, cs.beats);
    p->follow = 0;
    p->steps[SQ_DRUMS][SQ_BARS - 1u] = SQ_LOOPY;
    p->steps[SQ_DRUMS][0] = p->steps[SQ_DRUMS][1] = p->steps[SQ_DRUMS][2] = cs.level_chord;
    p->steps[SQ_DRUMS][3] = cs.level_drums;
}
/* a pattern given its first bars (opened for the first time): not an action to undo; it is where the next one
 * starts from */
static void sq_fresh_kept(sq_pat_t *p)
{
    sq_commit();
    sq_new(p);
    sqh.busy = 0;
    sqh.prepat = (uint8_t)(p - sq_st.pat);
    sqh.pre = *p;
    sqh.spre = sq_st.song;
    sq_dirty = 1;
    sq_changed_ms = cu.now;
}
/* an action on another pattern than the one shown (SAVE > Pattern: a copy, a clearing): its state before */
static void sq_touch_pat(uint32_t pat)
{
    sq_commit();
    sqh.pend = 0;
    sqh.undo = sq_st.pat[pat % SQ_NPAT];
    sqh.sundo = sq_st.song;
    sqh.pat = (uint8_t)(pat % SQ_NPAT);
    sqh.has = 1;
    sqh.redo = 0;
    sqh.busy = 1;
    sqh.last = cu.now;
    sq_dirty = 1;
    sq_changed_ms = cu.now;
}
static void sq_undo(void)                        /* REC held */
{
    sq_pat_t t;
    sq_song_t g;
    sq_commit();                                 /* (the action under way first: it is what goes back) */
    if (!sqh.has) {
        cf_message("Nothing to undo");
        return;
    }
    t = sq_st.pat[sqh.pat];
    sq_st.pat[sqh.pat] = sqh.undo;
    sqh.undo = t;
    g = sq_st.song;
    sq_st.song = sqh.sundo;
    sqh.sundo = g;
    sqh.redo ^= 1u;
    sqh.busy = 0;
    sq_dirty = 1;
    sq_changed_ms = cu.now;
    if (squ.slot >= sq_st.song.n)
        squ.slot = (uint8_t)(sq_st.song.n ? sq_st.song.n - 1u : 0u);
    cf_message(sqh.redo ? "Undone: hold [REC] to redo" : "Redone");
}
static uint32_t sq_chunk_len(uint32_t k)
{
    uint32_t sz = SQ_DISK, o = k * SQ_CHUNK;
    return o >= sz ? 0u : sz - o < SQ_CHUNK ? sz - o : SQ_CHUNK;
}
static void sq_defaults(void)
{
    uint32_t i;
    uint8_t *b = (uint8_t *)&sq_st;
    for (i = 0; i < sizeof sq_st; i++)
        b[i] = 0;
    sq_st.song.n = 0;                            /* (an empty song: the page says how to add to it) */
    sq_st.song.mute = SQ_MUTE_OWN;               /* (each pattern its own mutes, none yet) */
}
/* Only a torn store is repaired. Unused event bytes and empty grids are kept:
 * the recorder does not initialise unused notes, and a cleared pattern is zero. */
static void sq_sanitize(void)
{
    uint32_t i, t, b, j;
    if (sq_st.song.n > SQ_SONG) sq_st.song.n = SQ_SONG;
    sq_st.song.mute &= SQ_MUTE_OWN | ((1u << SQ_NTRK) - 1u);
    for (i = 0; i < SQ_SONG; i++)
        if (sq_st.song.pat[i] >= SQ_NSEQ) sq_st.song.pat[i] = 0;
    for (i = 0; i < SQ_NSEQ; i++) {
        sq_pat_t *p = &sq_st.pat[i];
        int lp = p->bars && sq_loopy(p);
        if (!p->bars && p->nev) {              /* no playable grid for these events */
            memset(p, 0, sizeof *p);
            continue;
        }
        if (p->bars > SQ_BARS) p->bars = SQ_BARS;
        for (t = 0; t < SQ_NTRK; t++) {
            if (p->ts[t] >= SQ_BARS) p->ts[t] = SQ_BARS - 1u;
            p->tb[t] &= SQ_HAND | 15u;
            if (!(p->tb[t] & 15u) && p->bars) p->tb[t] = 1;
            if ((p->tb[t] & 15u) > SQ_BARS - p->ts[t]) p->tb[t] = (uint8_t)((p->tb[t] & SQ_HAND) | (SQ_BARS - p->ts[t]));
            for (b = 0; b < SQ_BARS; b++) {
                if (lp && t == SQ_DRUMS) {       /* (a loop's sign, and its volumes) */
                    if (b < SQ_NTRK && p->steps[t][b] > 127u) p->steps[t][b] = 127;
                    continue;
                }
                if (!p->bars && !p->steps[t][b]) continue;
                for (j = 0; j < (uint32_t)SQ_NKS && p->steps[t][b] != SQ_KS[j]; j++)
                    ;
                if (j == (uint32_t)SQ_NKS) p->steps[t][b] = SQ_KDEF;
            }
        }
        if (p->nev > SQ_NEV) p->nev = SQ_NEV;
        if (p->kit >= SQ_NKIT) p->kit = SQ_KIT_ORDER[0];
        p->follow = p->follow != 0;
        if (p->tonic >= 12u) p->tonic = 0;
        if (p->scale >= CF_NSCALES) p->scale = 0;
        if (p->swing > 100u) p->swing = 100;
        p->arp &= SQ_ARP_TRACKS & ~(lp ? 0x10u << SQ_BASS : 0x11u << SQ_BASS);
        p->mute &= (1u << SQ_NTRK) - 1u;
        for (j = 0; j < SQ_NLANE; j++) {
            if (p->dkit[j] >= SQ_NKIT) p->dkit[j] = p->kit;
            if (p->dlev[j] > 100u) p->dlev[j] = 100;
        }
        for (j = 0; j < p->nev; j++) {
            sq_ev_t *e = &p->ev[j];
            if (e->trk >= SQ_DRUMS) e->trk = SQ_CHORDS;
            if (e->bar >= SQ_BARS) e->bar = SQ_BARS - 1u;
            if (e->pos >= 7u * SQ_UB) e->pos = 7u * SQ_UB - 1u;
            if (!e->len) e->len = 1;
            if (e->n > 6u) e->n = 6;
            if (e->nb > 2u) e->nb = 2;
            for (b = 0; b < e->n || b == 0; b++)
                if (e->note[b] > 127u) e->note[b] = 127;
            for (b = 0; b < e->nb; b++)
                if (e->bass[b] > 127u) e->bass[b] = 127;
            if (e->root >= 12u) e->root = 0;
            e->mask &= 0xFFFu;
            e->btns &= SQ_BUTTONS;
            e->algo_oct &= 31u;
            if ((e->algo_oct >> 2) > 6u) e->algo_oct = (uint8_t)((e->algo_oct & 3u) | (6u << 2));
            /* rootkey >= CF_NKEYS is ignored, including recorded MIDI roots. */
        }
    }
}
/* a CFQ5 store read in (0.3-rc5 .. rc8: no drum levels, each pattern 12 bytes shorter): the patterns moved to their
 * places, the last first, every drum at 100 %, written again at the next save. 1: it was one */
static int sq_from_v5(uint32_t len)
{
    uint8_t *b = (uint8_t *)sq_st.pat;
    uint32_t i, l, j, osz = __builtin_offsetof(sq_store_t, pat) + SQ_OLD_NPAT * SQ_PAT5;
    if (len != osz || sq_st.magic != SQ_MAGIC5 || sq_st.size != osz ||
        sq_st.check != cfs_fnv(&sq_st.song, osz - __builtin_offsetof(sq_store_t, song)) || sq_st.song.n > SQ_SONG)
        return 0;
    for (i = SQ_OLD_NPAT; i-- > 0;) {
        for (j = SQ_PAT5; j-- > 0;)              /* (the bytes moved up, from the top: no memmove on the device) */
            b[i * sizeof(sq_pat_t) + j] = b[i * SQ_PAT5 + j];
        for (j = SQ_PAT5; j < sizeof(sq_pat_t); j++)
            b[i * sizeof(sq_pat_t) + j] = 0;
        for (l = 0; l < SQ_NLANE; l++)
            sq_st.pat[i].dlev[l] = 100;
    }
    memset(&sq_st.pat[SQ_OLD_NPAT], 0, (SQ_NPAT - SQ_OLD_NPAT) * sizeof(sq_pat_t));
    sq_st.magic = SQ_MAGIC;
    sq_st.size = SQ_DISK;
    sq_dirty = 1;
    return 1;
}
static uint32_t sq_sum(void) { return cfs_fnv(&sq_st.song, SQ_DISK - __builtin_offsetof(sq_store_t, song)); }
static void sq_load(void)                        /* power-on */
{
    uint32_t k, got = 0, full = 0, len = 0;
    int ok = 1, migrated = 0, repaired = 0;
    sq_defaults();
    for (k = 0; k < SQ_NCHUNK && sq_chunk_len(k); k++) {
        int n = st_load(sq_chunk_obj(k), (uint8_t *)&sq_st + k * SQ_CHUNK, sq_chunk_len(k));
        ok &= n == (int)sq_chunk_len(k);
        full |= (uint32_t)(n == (int)sq_chunk_len(k)) << k;
        got |= (uint32_t)(n == (int)sq_chunk_len(k) && len == k * SQ_CHUNK) << k;
        sq_saved[k] = n > 0 ? cfs_fnv((uint8_t *)&sq_st + k * SQ_CHUNK, (uint32_t)n) : 0u;
        if (n > 0 && len == k * SQ_CHUNK)        /* (read in a row from the start: an older, shorter store too) */
            len += (uint32_t)n;
    }
    /* The old last chunk is shorter; an unrelated stale seventh chunk is
     * ignored. Validate the old checksum before clearing the added patterns. */
    uint32_t oldsz = __builtin_offsetof(sq_store_t, pat) + SQ_OLD_NPAT * sizeof(sq_pat_t);
    if (len == oldsz && sq_st.magic == SQ_MAGIC && sq_st.size == oldsz &&
        sq_st.check == cfs_fnv(&sq_st.song, oldsz - __builtin_offsetof(sq_store_t, song)) &&
        sq_st.song.n <= SQ_SONG) {
        memset(&sq_st.pat[SQ_OLD_NPAT], 0, (SQ_NPAT - SQ_OLD_NPAT) * sizeof(sq_pat_t));
        sq_st.size = SQ_DISK;
        migrated = 1;
        ok = 1;                                 /* RAM-only migration; the first edit saves changed/missing chunks */
    } else if (!ok && sq_from_v5(len))                  /* (the patterns kept; every object written again) */
        got = 0;
    else if (!ok || sq_st.magic != SQ_MAGIC || sq_st.size != SQ_DISK || sq_st.check != sq_sum() || sq_st.song.n > SQ_SONG) {
        if ((full & 1u) && sq_st.magic == SQ_MAGIC && sq_st.size == SQ_DISK && (!ok || sq_st.check != sq_sum())) {
            /* A/B records are intact independently. A cut between chunks must
             * not discard them just because the whole-store check is older. */
            for (k = 1; k < SQ_NCHUNK; k++) {
                uint32_t i, a = k * SQ_CHUNK, z = a + sq_chunk_len(k);
                if ((full >> k) & 1u) continue;
                if (a < __builtin_offsetof(sq_store_t, song) + sizeof sq_st.song &&
                    z > __builtin_offsetof(sq_store_t, song)) {
                    sq_st.song.n = 0;
                    sq_st.song.mute = SQ_MUTE_OWN;
                }
                for (i = 0; i < SQ_NPAT; i++) {
                    uint32_t p = __builtin_offsetof(sq_store_t, pat) + i * sizeof(sq_pat_t);
                    if (a < p + sizeof(sq_pat_t) && z > p) memset(&sq_st.pat[i], 0, sizeof(sq_pat_t));
                }
            }
            sq_sanitize();
            /* Current-format repairs keep each pattern's own mutes. */
            sq_st.song.mute |= SQ_MUTE_OWN;
            repaired = sq_dirty = 1;
            ok = 1;
            got = full;
        } else
            sq_defaults();
    }
    if (!(sq_st.song.mute & SQ_MUTE_OWN)) {      /* (the mutes of before, every pattern's: each pattern takes them, and
                                                  * the objects that changed are written at the next save) */
        for (k = 0; k < (migrated ? SQ_OLD_NPAT : SQ_NPAT); k++)
            sq_st.pat[k].mute = (uint8_t)(sq_st.song.mute & ((1u << SQ_NTRK) - 1u));
        sq_st.song.mute = SQ_MUTE_OWN;
        if (!migrated)
            sq_dirty = 1;
    }
    if (migrated || repaired)
        sq_st.check = sq_sum();
    for (k = 0; k < SQ_NCHUNK; k++) {            /* (an object not in flash yet: written at the first save, whatever) */
        uint32_t h = sq_chunk_len(k) ? cfs_fnv((uint8_t *)&sq_st + k * SQ_CHUNK, sq_chunk_len(k)) : 0u;
        sq_saved[k] = ok && ((got >> k) & 1u) && !(repaired && !k) && sq_saved[k] == h ? h : ~h;
    }
}
#if defined(CF_FLASH_COOP) || defined(ST_ASYNC)
/* Note pumping can edit the current drum pattern or append to the song. It
 * cannot navigate to another pattern (buttons/encoders are not pumped). Keep
 * those two mutable pieces stable for this save, without copying all patterns.
 * chunk is separate from storage.c's readback/scratch buffer. */
static struct {
    sq_pat_t pat;
    sq_song_t song;
    union {
        uint8_t chunk[SQ_CHUNK];
        cfl_data_t loop;                       /* boot import ends before the first chunk is built */
    };
    uint32_t hash, index;
} sq_save_view __attribute__((section(".pool"), aligned(4)));
_Static_assert(sizeof(cfl_data_t) <= SQ_CHUNK, "legacy loop shares the save chunk without growing the pool");
static void sq_save_overlay(uint32_t off, uint32_t len, uint32_t at, const void *src, uint32_t n)
{
    uint32_t a = off > at ? off : at, b = off + len < at + n ? off + len : at + n;
    if (b > a) memcpy(sq_save_view.chunk + a - off, (const uint8_t *)src + a - at, b - a);
}
#endif
static void sq_save_write(void)                  /* the objects that changed, now (cf_backup.c's LIST too) */
{
    uint32_t k, now = cu.now;
    int err = 0;
    st_async_drain();                          /* release the borrowed chunk before reusing it */
    sq_st.magic = SQ_MAGIC;
    sq_st.size = SQ_DISK;
    sq_st.check = sq_sum();
#ifdef CF_FLASH_COOP
    uint32_t pat = squ.pat < SQ_NPAT ? squ.pat : 0u;
    sq_save_view.pat = sq_st.pat[pat];
    sq_save_view.song = sq_st.song;
#endif
    for (k = 0; k < SQ_NCHUNK; k++) {
        const uint8_t *src = (const uint8_t *)&sq_st + k * SQ_CHUNK;
#ifdef CF_FLASH_COOP
        memcpy(sq_save_view.chunk, src, sq_chunk_len(k));
        sq_save_overlay(k * SQ_CHUNK, sq_chunk_len(k), __builtin_offsetof(sq_store_t, song),
                        &sq_save_view.song, sizeof sq_save_view.song);
        sq_save_overlay(k * SQ_CHUNK, sq_chunk_len(k), __builtin_offsetof(sq_store_t, pat) + pat * sizeof(sq_pat_t),
                        &sq_save_view.pat, sizeof sq_save_view.pat);
        src = sq_save_view.chunk;
#endif
        uint32_t h = cfs_fnv(src, sq_chunk_len(k));
        if (h == sq_saved[k])
            continue;
        if (st_save(sq_chunk_obj(k), src, sq_chunk_len(k)))
            err = 1;
        else
            sq_saved[k] = h;
    }
    sq_dirty = (uint8_t)err;
#ifdef CF_FLASH_COOP
    /* An edit received while writing remains dirty for the following save. */
    for (k = 0; k < SQ_NCHUNK; k++)
        if (sq_saved[k] != cfs_fnv((uint8_t *)&sq_st + k * SQ_CHUNK, sq_chunk_len(k))) sq_dirty = 1;
#endif
    sq_retry_ms = err ? now + 1000u : 0u;        /* (a flash error: once more a second later) */
}
static void sq_save_done(int rc)
{
    if (rc < 0) sq_retry_ms = fm1_ms + 1000u;
    else sq_saved[sq_save_view.index] = sq_save_view.hash;
    /* Other chunks, or edits made after the snapshot, still need a pass. */
    sq_dirty = 1;
}
static void sq_save_poll(void)                   /* every frame, never waits for flash */
{
    uint32_t now = cu.now, k;
    if (!sq_dirty || cr_safe || cfs_restore_lock || !cu.booted || st_async_busy() ||
        now - sq_changed_ms < CF_SET_QUIET_MS ||
        (sq_retry_ms && (int32_t)(now - sq_retry_ms) < 0))
        return;
    sq_st.magic = SQ_MAGIC;
    sq_st.size = SQ_DISK;
    sq_st.check = sq_sum();
    for (k = 0; k < SQ_NCHUNK; k++) {
        uint32_t n = sq_chunk_len(k);
        const uint8_t *src = (const uint8_t *)&sq_st + k * SQ_CHUNK;
        uint32_t h = cfs_fnv(src, n);
        if (h == sq_saved[k]) continue;
        memcpy(sq_save_view.chunk, src, n);
        sq_save_view.hash = h; sq_save_view.index = k;
        if (st_async_put_ref(sq_chunk_obj(k), sq_save_view.chunk, n,
                            ST_ROLL | (now - cfs_sound_ms >= CF_SET_SILENT_MS ? 0u : CFS_PLAY_HOW),
                            sq_save_done) < 0)
            sq_retry_ms = now + 1000u;
        else sq_retry_ms = 0;
        return;
    }
    sq_dirty = 0;
    sq_retry_ms = 0;
}

/* where the keys' chords sound: the LAYER's part while the LAYER is open, else the chord part */
static uint32_t cf_save_part(void);
static int sq_screen(uint32_t s) { return s == SCR_SQ || s == SCR_SQED; }
static int sq_page(uint32_t s) { return s == SCR_SEQ || sq_screen(s); }   /* .. or a loop's beds: a pattern's, all of them */
/* the keys play the sound of the track in the frame: LOOP's or the SEQUENCER's row (a pattern's page) or the track open (the
 * owner, 2026-10-20: "Когда наводишь на Layer, хочется уже его звук слышать, когда играешь, а то невозможно выбрать
 * звук"): CHORDS the chords and HOME's bass, LAYER its sound, BASS the bass alone, DRUMS the drums on the upper keys
 * (sq_key) */
static int sq_frame_trk(uint32_t t) { return sq_page(cu.scr) && squ.pat < SQ_NPAT && !lp_click() && squ.trk == t; }
static int drn_pads(void);                       /* (the DRONE's page of them: cf_drone.c) */
static int sq_pads(void) { return (cu.scr != SCR_SQED && sq_frame_trk(SQ_DRUMS)) || drn_pads(); }   /* the keys are pads */
static uint8_t sq_live_bass(void) { return (uint8_t)(!sq_free() && (sq_frame_trk(SQ_BASS) || cf_sn.sq_rec == SQ_BASS)); }
static uint8_t sq_live_part(void)                /* (and while the LAYER's sound is edited: ENV, SAVE) */
{
    if (sq_free()) {                             /* a loop: the layer in its frame, the one edited; anywhere else over the
                                                  * loop the next one, which REC would take into */
        uint32_t t = sqk.on ? sqk.trk : squ.pat < SQ_NPAT && sq_page(cu.scr) ? squ.trk :
                     cu.scr == SCR_ENV ? cu.edit_part : cu.scr == SCR_SAVE && cu.page[SCR_SAVE] < 3u ? cu.page[SCR_SAVE] :
                     lp_next_free(sq_cur_pat());
        return (uint8_t)(t < 3u ? t : cu.scr == SCR_SEQ || sqk.on ? 0u : 2u);
    }
    return (uint8_t)(sq_frame_trk(SQ_LAYER) || cf_sn.sq_rec == SQ_LAYER ||
                     (cu.scr == SCR_ENV && cu.edit_part == CF_PART_LAYER) ||
                     (cu.scr == SCR_SAVE && cu.page[SCR_SAVE] == CF_PART_LAYER) ? CF_PART_LAYER : CF_PART_CHORD);
}
/* ARP in a track's editor (CHORDS, LAYER): its own arpeggiator on / off, the ARP page's settings (the owner,
 * 2026-10-19: ARP and the strum did nothing in the sequencer); the steps stay chords. The keys there play as the track
 * does: ARP its own, none on BASS and DRUMS */
static uint8_t sq_keys_arp(void)
{
    if (!sq_page(cu.scr) || squ.pat >= SQ_NPAT || lp_click())
        return cu.arp_on;
    if (cu.scr == SCR_SEQ && !sq_count(&sq_st.pat[squ.pat], squ.trk) && (squ.trk != SQ_BASS || sq_lp(squ.pat)))
        return cu.arp_on;                        /* (a layer with nothing yet: as they play, so they will be recorded) */
    return (sq_st.pat[squ.pat].arp >> squ.trk) & 1u;   /* (BASS and DRUMS: never set) */
}
static void sq_arp_toggle(void)
{
    sq_pat_t *p = &sq_st.pat[squ.pat % SQ_NPAT];
    char m[24];
    sq_act();
    p->arp ^= (uint8_t)(1u << squ.trk);
    str_cpy(m, (p->arp >> squ.trk) & 1u ? "ARP on: " : "ARP off: ", sizeof m);
    str_cpy(m + str_len(m), sq_trk_name(squ.trk), 8);
    cf_message(m);
    cf_send_config();
}
static sq_pat_t *sq_cur(void) { return drn_pads() ? &sq_drn.p : &sq_st.pat[squ.pat < SQ_NPAT ? squ.pat : 0]; }
static int sq_goes(const sq_pat_t *p) { return p == &sq_drn.p ? sqd.on && sq_drums(p) : cf_sn.sq_on; }   /* (it is heard) */
static void sq_changed(const sq_pat_t *p)        /* (the drone's drums: kept with it, cf_drone.c, no undo) */
{
    if (p == &sq_drn.p)
        sqd.used = 1;
    else
        sq_touch();
}

/* the drums' names as the kit plays them (eng_drum.c drum_lane_name's), short for a knob */
static const char *sq_lane_name(uint32_t l)
{
    static const char *const N[SQ_NLANE] = {"Kick", "Snare", "Clap", "Hat", "Open hat", "Low tom", "Mid tom",
                                            "High tom", "Rim", "Bell", "Crash"};
    static const char *const H[4] = {"Low conga", "Mid conga", "High conga", "Clave"};   /* (KIT 1: hand drums) */
    static const char *const D[SQ_NLANE] = {"Heart", "Taiko", "Frame", "Dust", "Rain", "Low skin", "Mid skin", "High skin",
                                            "Wood", "Bowl", "Wind"};
    l %= SQ_NLANE;
    if (sq_cur()->dkit[l] == SQ_KIT_DRONE)
        return D[l];
    return (SQ_KITS[sq_cur()->dkit[l] % SQ_NKIT].e[0] & 1u) && l >= 5u && l <= 8u ? H[l - 5u] : N[l];
}
/* .. in capitals, 8 letters at most (the knob that turns its kit names it) */
static const char *sq_lane_label(uint32_t l)
{
    static const char *const N[SQ_NLANE] = {"KICK", "SNARE", "CLAP", "HAT", "OPEN HAT", "LOW TOM", "MID TOM",
                                            "HIGH TOM", "RIM", "BELL", "CRASH"};
    static const char *const H[4] = {"CONGA L", "CONGA M", "CONGA H", "CLAVE"};
    static const char *const D[SQ_NLANE] = {"HEART", "TAIKO", "FRAME", "DUST", "RAIN", "LOW SKIN", "MID SKIN", "HI SKIN",
                                            "WOOD", "BOWL", "WIND"};
    l %= SQ_NLANE;
    if (sq_cur()->dkit[l] == SQ_KIT_DRONE)
        return D[l];
    return (SQ_KITS[sq_cur()->dkit[l] % SQ_NKIT].e[0] & 1u) && l >= 5u && l <= 8u ? H[l - 5u] : N[l];
}
/* a drum's picture in kit `kit` (draw_drum_icon): its lane's, the hand kit's congas and clave on lanes 5..8 (rc6: "the
 * lane uses the picture of its kit's drum", the designer) */
static uint32_t sq_lane_pic(uint32_t l, uint32_t kit)
{
    l %= SQ_NLANE;
    return (SQ_KITS[kit % SQ_NKIT].e[0] & 1u) && l >= 5u && l <= 8u ? SQ_PIC_HAND + (l - 5u) : l;
}
/* the kit's name, "Mixed" when a drum plays another kit */
static const char *sq_kit_name(const sq_pat_t *p)
{
    uint32_t l;
    for (l = 0; l < SQ_NLANE; l++)
        if (p->dkit[l] != p->kit)
            return "Mixed";
    return SQ_KITS[p->kit % SQ_NKIT].name;
}
/* drum l struck now in its kit, at its level (a pattern never opened: the first kit, full, as it starts); hard: an accent.
 * In a take on DRUMS it is written too (cf_seqp.c sqp_audition) */
static void sq_strike(const sq_pat_t *p, uint32_t l, int hard)
{
    uint32_t kit = SQ_KIT_ORDER[0] | 100u << 8;
    l %= SQ_NLANE;
    if (!sq_empty(p))
        kit = p->dkit[l] | (uint32_t)(p->dlev[l] > 100u ? 100u : p->dlev[l]) * (p == &sq_drn.p ? sqd.vol : 100u) / 100u << 8;
    cf_post(CFE_SEQ, 2, hard ? l | 128u : l, (int)kit);
}
static void sq_hear(const sq_pat_t *p, uint32_t l) { sq_strike(p, l, 0); }
/* the kit turned whole (PRESETS on DRUMS): every drum in the next kit, the drum picked heard in it while nothing plays */
static void sq_kit_turn(sq_pat_t *p, int d)
{
    uint32_t l;
    p->kit = (uint8_t)sq_kit_step(p->kit, d);   /* (X Lo-Fi first: cf_seqd.c SQ_KIT_ORDER) */
    for (l = 0; l < SQ_NLANE; l++)
        p->dkit[l] = p->kit;
    sq_changed(p);
    if (!sq_goes(p))
        sq_hear(p, squ.lane);
}
/* the drum picked in another kit (K1 in DRUMS: kits mixed, a kick of 808 under a snare of 909), heard */
static void sq_drum_kit_turn(sq_pat_t *p, int d)
{
    uint32_t l = squ.lane % SQ_NLANE;
    p->dkit[l] = (uint8_t)sq_kit_step(p->dkit[l], d);
    sq_touch();
    if (!cf_sn.sq_on)
        sq_hear(p, l);
}
/* the drum picked louder or softer (K2 in DRUMS, 5 % a detent: the owner, 2026-10-19), heard */
static void sq_drum_level_turn(sq_pat_t *p, int d)
{
    uint32_t l = squ.lane % SQ_NLANE;
    p->dlev[l] = (uint8_t)clampi((p->dlev[l] > 100u ? 100 : p->dlev[l]) + d * 5, 0, 100);
    sq_touch();
    if (!cf_sn.sq_on)
        sq_hear(p, l);
}

/* the bar d bars from b in the open track's own bars, round (the frame walks only the bars the track plays: below
 * them it went into rows that do not play and can hardly be seen, and seemed to jump up and down at random; the
 * owner, 2026-10-19: "то вверх перемещает то влево вправо — кринж") */
static uint32_t sq_own_bar(const sq_pat_t *p, int b, int d)
{
    int lo = (int)sq_ts(p, squ.trk), n = (int)sq_tbars(p, squ.trk);
    return (uint32_t)(lo + wrapi(b - lo + d, n));
}
static void sq_clamp(void)
{
    sq_pat_t *p = sq_cur();
    if (!sq_trk_plays(p, squ.trk, squ.bar))      /* (the frame stays in the track's own bars) */
        squ.bar = (uint8_t)(squ.bar < sq_ts(p, squ.trk) ? sq_ts(p, squ.trk) : sq_ts(p, squ.trk) + sq_tbars(p, squ.trk) - 1u);
    if (squ.step >= SQ_ST(p))
        squ.step = (uint8_t)(SQ_ST(p) - 1u);
}

/* EDIT on SEQUENCER: the track opens (a pattern never written gets its first bars); on the song: its pattern */
static void sq_take_grid(sq_pat_t *p, uint32_t trk);
static int sq_open(void)                         /* returns 1: the track's screen opens */
{
    sq_pat_t *p;
    int fresh = 0;
    if (squ.pat == SQ_SONGPG) {
        if (sq_st.song.n)
            squ.pat = sq_st.song.pat[squ.slot % sq_st.song.n] % SQ_NPAT;
        return 0;
    }
    p = sq_cur();
    if (sq_empty(p)) {
        sq_fresh_kept(p);
        fresh = 1;
    }
    squ.tbar[squ.otrk] = squ.bar;                /* (the cursor: the track left keeps its own) */
    squ.tstep[squ.otrk] = squ.step;
    squ.bar = squ.tbar[squ.trk];
    squ.step = squ.tstep[squ.trk];
    if (fresh)                                   /* (nothing in it yet: from its first step, not the last pattern's) */
        squ.bar = squ.step = 0;
    squ.otrk = squ.trk;
    if (squ.trk != SQ_DRUMS)                     /* (16ths: as fine as a take, and as SEQ held) */
        sq_take_grid(p, squ.trk);
    sq_clamp();
    squ.writing = 0;
    squ.serial = cf_sn.out.serial;
    return 1;
}

/* EDIT on the SEQUENCER: the track in the frame opens */
static void sq_hint_once(uint32_t bit);
static void sq_edit(void)
{
    if (!sq_open()) {
        if (squ.pat < SQ_NPAT)
            ui_open(SCR_SEQ);                    /* (the song's block: its loop) */
        return;
    }
    ui_open(SCR_SQED);
    squ.nofr = 0;                                /* (opened: the frame where it was) */
    sq_hint_once(SQH_TRACK);                     /* (the first track opened: the way back) */
}

static void sq_erase_here(void);
/* SELECT in a track: CHORDS / BASS walk the steps (over the bars, round), DRUMS the bars */
static void sq_select(int d)
{
    sq_pat_t *p = sq_cur();
    if (squ.nofr && squ.trk != SQ_DRUMS) {       /* (the frame hidden: the first turn shows it where it was) */
        squ.nofr = 0;
        return;
    }
    if (squ.oct_down) {                          /* OCT+ held: a copy of the frame's bar, its target bars along */
        if (!squ.ocpy) {
            squ.ocpy = 1;
            squ.ofrom = squ.bar;
        }
        squ.bar = (uint8_t)sq_own_bar(p, squ.bar, d);
        sq_clamp();
        return;
    }
    if (squ.sel_down) {                          /* SEL held: an eraser, what the frame is on and all it passes
                                                  * over goes (CHORDS / BASS / LAYER: the steps; DRUMS: the picked
                                                  * drum in the bars) */
        int k, n = d < 0 ? -d : d;
        if (!squ.cpy) {
            squ.cpy = 1;
            sq_erase_here();
        }
        for (k = 0; k < n; k++) {
            if (squ.trk == SQ_DRUMS) {
                squ.bar = (uint8_t)sq_own_bar(p, squ.bar, d > 0 ? 1 : -1);
            } else {
                int s = squ.step + (d > 0 ? 1 : -1);
                if (s >= (int)SQ_ST(p)) {   /* (int: -1 compared unsigned read as past the end: down a bar) */
                    squ.bar = (uint8_t)sq_own_bar(p, squ.bar, 1);
                    s = 0;
                } else if (s < 0) {
                    squ.bar = (uint8_t)sq_own_bar(p, squ.bar, -1);
                    s = SQ_ST(p) - 1;
                }
                squ.step = (uint8_t)s;
            }
            sq_erase_here();
        }
        sq_clamp();
        return;
    }
    if (squ.trk == SQ_DRUMS) {
        squ.bar = (uint8_t)sq_own_bar(p, squ.bar, d);
        sq_clamp();
        return;
    }
    while (d) {
        int s = squ.step + (d > 0 ? 1 : -1);
        if (s >= (int)SQ_ST(p)) {   /* (int: -1 compared unsigned read as past the end: down a bar) */
            squ.bar = (uint8_t)sq_own_bar(p, squ.bar, 1);
            s = 0;
        } else if (s < 0) {
            squ.bar = (uint8_t)sq_own_bar(p, squ.bar, -1);
            s = SQ_ST(p) - 1;
        }
        squ.step = (uint8_t)s;
        d += d > 0 ? -1 : 1;
    }
    squ.writing = 0;
}

/* every frame in CHORDS / BASS / LAYER, the frame shown: what the keys play goes on the cursor's step, the pattern
 * playing or stopped (0.4.1). A take writes by time and hides the frame: after it the keys only sound until a SELECT
 * turn or PLAY's stop brings the frame back (0.4: the keys wrote only while stopped, as a chord played along after a
 * take went over its first step) */
static void sq_brush_mono(sq_ev_t *e)            /* an older pattern's Bass: the one note */
{
    e->note[0] = e->nb ? e->bass[0] : e->note[0];
    e->root = (uint8_t)(e->note[0] % 12u);
    e->n = e->mask = 1;
    e->nb = 0;
}
static void sq_brush_take(void)                  /* what sounds under the hands, as a step has it */
{
    const cf_chord_out_t *o = &cf_sn.out;
    sq_ev_t *e = &sq_brush;
    uint32_t i, k = o->n > 6u ? o->n - 6u : 0u;  /* (more than six: the top six) */
    e->n = (uint8_t)(o->n - k);
    for (i = 0; i < e->n; i++)
        e->note[i] = o->note[k + i];
    e->root = o->root_pc;
    e->mask = (uint16_t)(o->single ? 1u : o->mask & 0xFFFu);
    e->nb = (uint8_t)(cf_sn.nb < 2u ? cf_sn.nb : 2u);
    e->bass[0] = cf_sn.bass[0];
    e->bass[1] = cf_sn.bass[1];
    fm1_irq_off();                               /* (the keys that made it: the root key the chord model built it on,
                                                  * the last one down; several single notes at once: none, they play
                                                  * as written. The lowest held made a legato change the chord before) */
    e->rootkey = (uint8_t)(cs.chord.keys || (o->single && o->n > 1u) ? 0xFFu : cfc.nroots ? cfc.root_key[cfc.nroots - 1u] : 0xFFu);
    if (e->rootkey >= CF_NKEYS)
        e->rootkey = 0xFF;                       /* (a root from outside: as written, no key's light; 0.4.x reads it) */
    fm1_irq_on();
    e->btns = cs.chord.keys ? 0u : o->buttons & SQ_BUTTONS;
    e->algo_oct = (uint8_t)((cs.chord.algo & 3u) | (uint32_t)(cs.chord.octave + 3) << 2);
}
static int sq_brush_put(sq_pat_t *p, sq_ev_t *e, uint32_t len)   /* .. on e's bar and place, len long or up to the next one */
{
    uint32_t room;
    e->trk = squ.trk;
    e->len = 1;
    if (squ.trk == SQ_BASS && !sq_loopy(p))
        sq_brush_mono(e);
    if (squ.trk == SQ_LAYER)                     /* (the LAYER: no bass) */
        e->nb = 0;
    room = sq_room(p, e);                        /* (a long step does not eat the next; it may run on over the bar line) */
    e->len = (uint16_t)(len < room ? len : room);
    if (sq_put(p, e) < 0) {
        cf_message("Pattern full");
        return 0;
    }
    p->tonic = cs.chord.tonic;                   /* (the key it is written in: a fixed pattern names it) */
    p->scale = cs.chord.scale;
    sq_touch();
    return 1;
}
static void sq_write_poll(void)
{
    static uint32_t heard;
    const cf_chord_out_t *o = &cf_sn.out;
    sq_pat_t *p = sq_cur();
    if (o->serial != heard) {
        heard = o->serial;
        if (o->sounding && o->n)
            sq_brush_take();
    }
    if (cu.scr != SCR_SQED || squ.trk == SQ_DRUMS)
        return;
    static uint8_t was_on;
    if (was_on && !cf_sn.sq_on)                  /* (PLAY's stop: the frame back) */
        squ.nofr = 0;
    was_on = cf_sn.sq_on;
    if (squ_rec_on() || squ.nofr || squ.mv) {
        squ.serial = o->serial;
        squ.writing = 0;
        return;
    }
    if (o->serial != squ.serial) {
        squ.serial = o->serial;
        if (o->sounding && o->n) {
            sq_ev_t e = sq_brush;
            e.bar = squ.bar;
            e.pos = (uint8_t)(squ.step * SQ_SU(p));
            sq_brush_put(p, &e, squ.len * SQ_SU(p));
            squ.writing = 1;
        }
    }
    if (squ.writing && !cu.keys && !cu.xroots)  /* every key up: the gesture is over. The frame stays on the step
                                                  * (the owner, 2026-10-18: it jumped on after every chord; SELECT
                                                  * moves it, only) */
        squ.writing = 0;
}

/* K3 KEY on SEQUENCER: the pattern follows HOME's KEY and SCALE, or keeps its own. Fixed, it keeps what it plays now:
 * every step resolved under the key of the moment becomes its notes (what you hear stays) */
static cf_chord_t squ_cm;                        /* (the UI's chord model for sq_resolve: the ISR has its own) */
static void sq_follow_toggle(void)
{
    sq_pat_t *p = sq_cur();
    uint32_t i;
    if (squ.pat >= SQ_NPAT || sq_empty(p))
        return;
    if (p->follow) {
        for (i = 0; i < p->nev; i++) {
            sq_ev_t now;
            if (p->ev[i].trk != SQ_DRUMS && sq_resolve(&squ_cm, &p->ev[i], &cs.chord, &now))
                p->ev[i] = now;
        }
        p->tonic = cs.chord.tonic;
        p->scale = cs.chord.scale;
    }
    p->follow ^= 1u;
    sq_touch();
    if (p->follow) {
        cf_message("Follows HOME's key");
    } else {
        char m[24], a[4];
        cf_pc_name(p->tonic % 12u, &cu_spell, a);
        str_cpy(m, "Stays in ", sizeof m);
        str_cpy(m + str_len(m), a, 4);
        str_cpy(m + str_len(m), " ", 2);
        str_cpy(m + str_len(m), CF_SCALES[p->scale % CF_NSCALES].shrt, 8);
        cf_message(m);
    }
}

/* the eraser under the frame (SEL held, SELECT turned): the step there (what sounds on it), or on DRUMS the picked
 * drum's hits in the bar */
static void sq_erase_here(void)
{
    sq_pat_t *p = sq_cur();
    if (squ.trk == SQ_DRUMS) {
        if (p->hit[squ.lane][squ.bar]) {
            p->hit[squ.lane][squ.bar] = 0;
            sq_touch();
        }
        return;
    }
    {
        int i = sq_at(p, squ.trk, squ.bar, squ.step);
        if (i >= 0) {
            sq_del(p, (uint32_t)i);
            sq_touch();
        }
    }
}
/* a track's bar copied onto another (OCT+ held, SELECT turned, OCT+ let go): what the track had there goes, its steps
 * and its count of steps come; DRUMS: every drum's hits */
static void sq_copy_track_bar(sq_pat_t *p, uint32_t trk, uint32_t from, uint32_t to)
{
    uint32_t i, l, n;
    if (from == to)
        return;
    if (trk == SQ_DRUMS) {
        for (l = 0; l < SQ_NLANE; l++)
            p->hit[l][to] = p->hit[l][from];
        return;
    }
    p->steps[trk][to] = p->steps[trk][from];
    for (i = 0; i < p->nev;)                     /* (what was there goes) */
        if (p->ev[i].trk == trk && p->ev[i].bar == to)
            sq_del(p, i);
        else
            i++;
    n = p->nev;
    for (i = 0; i < n; i++)
        if (p->ev[i].trk == trk && p->ev[i].bar == from) {
            sq_ev_t e = p->ev[i];
            e.bar = (uint8_t)to;
            if (e.len > sq_room(p, &e))
                e.len = (uint16_t)sq_room(p, &e);
            sq_put(p, &e);
        }
}
/* a pattern copied onto another letter (OCT+ held, ALGORITHM turned on the SEQUENCER, OCT+ let go): what the letter
 * had goes (REC held: back); the copy is shown */
static void sq_copy_pattern(uint32_t from, uint32_t to)
{
    char m[24];
    from %= SQ_NPAT;
    to %= SQ_NPAT;
    if (from == to)
        return;
    str_cpy(m, "Pattern   ", sizeof m);
    m[8] = (char)('A' + from);
    if (sq_empty(&sq_st.pat[from])) {
        str_cpy(m + 9, " is empty", 10);
        cf_message(m);
        return;
    }
    sq_touch_pat(to);
    sq_st.pat[to] = sq_st.pat[from];
    {                                            /* (its own sounds with it, tweaked or not: 0.5) */
        uint32_t t;
        for (t = 0; t < 3u; t++) {
            int st = cfk_find(from + 1u, t);
            cfps.r[to][t] = cfps.r[from][t];
            cfk_drop(to + 1u, t);
            if (st >= 0 && st_load(cfk_obj((uint32_t)st), &cfk_rec, sizeof cfk_rec) == (int)sizeof cfk_rec &&
                cfk_valid(&cfk_rec, t) && cfk_rec.edited) {
                uint8_t keep = cfk_own[t];
                int to_st;
                cfk_own[t] = (uint8_t)(to + 1u);   /* (a free store for the copy's owner) */
                to_st = cfk_store_for(t);
                cfk_own[t] = keep;
                cfk_rec.pat1 = (uint8_t)(to + 1u);
                cfk_rec.check = cfs_fnv(&cfk_rec, (uint32_t)__builtin_offsetof(cfk_rec_t, check));
                if (to_st < 3 || cfk_write((uint32_t)to_st, &cfk_rec, 0u) != 0)
                    cf_message("8 pattern sounds tweaked:\ncopied without its tweak");
            }
        }
    }
    str_cpy(m + 9, " copied to  ", 13);
    m[str_len(m) - 1u] = (char)('A' + to);
    cf_message(m);
}
/* hold EDIT, turn SELECT: the frame's chord moves with the frame; let go of EDIT and it lands there as a chord written
 * there would (what starts within it goes, what sounds into it is cut where it begins). One action, one undo; EDIT
 * let go without a turn changes nothing. CHORDS / BASS / LAYER. The frame hidden after a take: EDIT shows it where it
 * was; on an empty step the turn walks it to the next chord, the next turn carries that (the owner on 0.5-rc1:
 * "сочетание edit и селект не работает во время воспроизведения": after a take the hidden frame took the press, and
 * on an empty step the frame stood still) */
static void sq_edit_press(void)
{
    squ.edit_down = cu.now ? cu.now : 1u;
    squ.mv = 0;
}
/* nothing plays: what the frame has just come to is heard, short (cf_seqp.c sqp_hear) */
static void sq_hear_frame(int moved)
{
    const sq_pat_t *p = sq_cur();
    int i = squ.trk == SQ_DRUMS || squ.nofr || cu.keys || cu.xroots ? -1 : sq_at(p, squ.trk, squ.bar, squ.step);
    if (i < 0 || (moved && (p->ev[i].bar != squ.bar || p->ev[i].pos / SQ_SU(p) != squ.step)))
        return;                                  /* (SELECT walks along under a long one: once, where it begins) */
    cf_post(CFE_SEQ, 11, squ.pat, i);
}
static void sq_carry_turn(int d)                  /* SELECT in a track: the frame, and with EDIT held the chord */
{
    sq_pat_t *p = sq_cur();
    if (squ.edit_down && !squ.mv && squ.trk != SQ_DRUMS && !squ_rec_on()) {
        int i = sq_at(p, squ.trk, squ.bar, squ.step), k;
        if (i < 0 && (squ.sel_down || squ.oct_down))
            return;                              /* (SEL's eraser or OCT+'s copy held as well: none of it) */
        if (i < 0) {                             /* (no chord in the frame: a click takes it to the next chord that
                                                  * way, round the pattern; none in the track: it stays) */
            uint8_t b0 = squ.bar, s0 = squ.step;
            for (k = 0; k < 2048; k++) {
                sq_select(d < 0 ? -1 : 1);
                if (sq_at(p, squ.trk, squ.bar, squ.step) >= 0 || (squ.bar == b0 && squ.step == s0))
                    break;
            }
            return;
        }
        sqh.busy = 0;                            /* (an action of its own: the undo puts it back) */
        sq_undo_poll();
        squ.mv = 1;
        squ.mvi = (uint8_t)i;
        squ.bar = p->ev[i].bar;                  /* (the frame on the chord's line, not its start: the frame goes to
                                                  * its start first, so a click moves it one step, not to the frame.
                                                  * rc4 snapped the chord's start to the frame, "не получилось", the
                                                  * owner after a take, the frame on a held chord's line) */
        squ.step = (uint8_t)(p->ev[i].pos / SQ_SU(p));
        sq_touch();
    }
    sq_select(d);
    if (squ.mv && squ.mvi < p->nev) {            /* (it rides with the frame; what it passes over stays till it lands) */
        p->ev[squ.mvi].bar = squ.bar;
        p->ev[squ.mvi].pos = (uint8_t)(squ.step * SQ_SU(p));
        sq_touch();
    } else if (!squ.cpy && !squ.ocpy) {
        sq_hear_frame(1);
    }
}
static void sq_edit_poll(void)                   /* every frame: EDIT let go in a track */
{
    sq_pat_t *p;
    if (!squ.edit_down)
        return;
    if ((fm1_in.buttons >> panel.btn[B_EDIT]) & 1u && cu.scr == SCR_SQED)
        return;
    squ.edit_down = 0;
    p = sq_cur();
    if (!squ.mv && cu.scr == SCR_SQED) {         /* (a tap: the button that opened the notes closes them) */
        ui_open(lpu.home ? SCR_HOME : SCR_SEQ);
        return;
    }
    if (squ.mv && squ.mvi < p->nev) {            /* (it lands: as written there) */
        sq_ev_t v = p->ev[squ.mvi];
        uint32_t i, vs, vr = 0xFFFFFFFFu;
        int at;
        sq_unlink(p, squ.mvi);                  /* moving the last tagged step keeps its ARP switch */
        vs = sq_ev_start(p, &v);
        for (i = 0; i < p->nev; i++)             /* (its line ends where the next chord begins: a chord under its line
                                                  * stays; only one where it lands is replaced. rc4 put it whole, and
                                                  * the next chord of a take, held to it, went) */
            if (p->ev[i].trk == v.trk && sq_ev_on(&p->ev[i]) && sq_ev_start(p, &p->ev[i]) > vs &&
                sq_ev_start(p, &p->ev[i]) - vs < vr)
                vr = sq_ev_start(p, &p->ev[i]) - vs;
        if (v.len > vr)
            v.len = (uint16_t)vr;
        at = sq_put(p, &v);
        if (at >= 0 && p->ev[at].len > sq_room(p, &p->ev[at]))
            p->ev[at].len = (uint16_t)sq_room(p, &p->ev[at]);
        sq_touch();
    }
    squ.mv = 0;
}
static void sq_oct_poll(void)                    /* every frame: OCT+ let go in a track, on LOOP or the SEQUENCER */
{
    char m[24];
    if (!squ.oct_down)
        return;
    if ((fm1_in.buttons >> panel.btn[B_OCTUP]) & 1u && sq_page(cu.scr))
        return;
    squ.oct_down = 0;
    if (!squ.ocpy && sq_pads())                  /* (drums have no octave: sq_roll) */
        return;
    if (!squ.ocpy) {                             /* a tap: OCT+, as anywhere */
        cs.chord.octave = (int8_t)clampi(cs.chord.octave + 1, -3, 3);
        cf_send_config();
        cf_pop(POP_OCTAVE, 900);
        return;
    }
    squ.ocpy = 0;
    if (cu.scr == SCR_SEQ) {
        sq_copy_pattern(squ.ofrom, squ.pat);
        return;
    }
    if (cu.scr != SCR_SQED || squ.ofrom == squ.bar || !sq_trk_plays(sq_cur(), squ.trk, squ.ofrom) ||
        !sq_trk_plays(sq_cur(), squ.trk, squ.bar))   /* (both of the track's own bars: K3 or K4 turned meanwhile) */
        return;
    sq_act();
    sq_copy_track_bar(sq_cur(), squ.trk, squ.ofrom, squ.bar);
    sq_clamp();                                  /* (the bar's steps came with it: the frame on one of them) */
    str_cpy(m, "Bar ", sizeof m);
    kint(m + str_len(m), squ.ofrom + 1, 0);
    str_cpy(m + str_len(m), " copied to ", 12);
    kint(m + str_len(m), squ.bar + 1, 0);
    cf_message(m);
}
static void sq_clear(void);
static void sq_erase_track(uint32_t t);
#define SQ_CLEAR_MS 3000u                        /* SEL held on the SEQUENCER: the track in the frame clears (3 s
                                                  * and counted down on the screen: the owner, 2026-10-19) */
/* the track in the frame has something to clear */
static int sq_track_has(const sq_pat_t *p, uint32_t t)
{
    return !sq_empty(p) && (t == SQ_DRUMS ? sq_drums(p) : sq_count(p, t) > 0);
}
/* SEL in a track (0.7, the owner: "единичное нажатие удаляет то, что выбрано крутилкой селекта, а зажатие, полностью
 * всё со всего что активно параметром bars", "И только выбранный барабан в редакторе!", the clear on the release:
 * his pick A). A tap (let go within SQ_SEL_HOLD_MS, no SELECT turned) clears what the frame is on; held past it a cue
 * says what letting go does, and letting go clears the track in its window (POSITION's first bar, BARS long; DRUMS:
 * the picked drum only). A SELECT turn meanwhile is the eraser, as before; nothing clears on a timer */
#define SQ_SEL_HOLD_MS 500u
#define SQ_CLICK_LEVEL 70u                       /* the click's LEVEL when it comes on from 0 */
static void sq_sel_window(char *m, uint32_t n, int cue)   /* "clear Rim, bars 1-2" and the like */
{
    const sq_pat_t *p = sq_cur();
    uint32_t b0 = sq_ts(p, squ.trk), b1 = b0 + sq_tbars(p, squ.trk);
    str_cpy(m, cue ? "let go: clear " : "", n);
    if (squ.trk == SQ_DRUMS) {
        str_cpy(m + str_len(m), sq_lane_name(squ.lane), n - str_len(m));
        str_cpy(m + str_len(m), ", ", n - str_len(m));
    }
    str_cpy(m + str_len(m), b1 - b0 > 1u ? "bars " : "bar ", n - str_len(m));
    kint(m + str_len(m), (int)b0 + 1, 0);
    if (b1 - b0 > 1u) {
        str_cpy(m + str_len(m), "-", n - str_len(m));
        kint(m + str_len(m), (int)b1, 0);
    }
    if (cue)
        str_cpy(m + str_len(m), "\nturn [SELECT]: erase", n - str_len(m));
}
static int sq_clear_window(void)                 /* the track in its window (DRUMS: the picked drum): 1 if any went */
{
    sq_pat_t *p = sq_cur();
    uint32_t b0 = sq_ts(p, squ.trk), b1 = b0 + sq_tbars(p, squ.trk), i, b;
    int n = 0;
    if (sq_empty(p))
        return 0;
    if (squ.trk == SQ_DRUMS) {
        for (b = b0; b < b1 && b < SQ_BARS; b++) {
            n |= p->hit[squ.lane % SQ_NLANE][b] != 0u;
            p->hit[squ.lane % SQ_NLANE][b] = 0;
        }
    } else {
        for (i = 0; i < p->nev;)
            if (p->ev[i].trk == squ.trk && p->ev[i].bar >= b0 && p->ev[i].bar < b1) {
                sq_del(p, i);
                n = 1;
            } else {
                i++;
            }
    }
    if (n)
        sq_touch();
    return n;
}
static void sq_sel_press(void)                   /* SEL down on these pages: a tap, a hold or a sweep (sq_sel_poll) */
{
    squ.sel_down = cu.now ? cu.now : 1u;
    squ.cpy = squ.sel_off = squ.sel_cue = 0;
    sqh.busy = 0;                                /* (an action of its own: undo takes back the erase alone, not what was
                                                  * written just before) */
    sq_undo_poll();
}
/* SEL tapped on LOOP or a pattern's row: its track silent, or heard again (the click: its LEVEL off and back) */
static void sq_mute(void)
{
    sq_pat_t *p = sq_cur();
    if (lp_click()) {
        if (cf_click_level()) {
            lpu.level = (uint8_t)cf_click_level();
            cs.metro_level = cu_beat_lv = 0;
        } else {
            cs.metro_level = lpu.level ? lpu.level : SQ_CLICK_LEVEL;
        }
        cf_send_metro();
    } else if (!sq_empty(p)) {
        sq_act();
        p->mute ^= (uint8_t)(1u << squ.trk);
    } else {
        cf_message("[SEL] mutes: nothing here yet");
    }
}
static void sq_sel_poll(void)                    /* every frame: SEL let go in a track, on LOOP or a pattern's row */
{
    char m[64];
    if (!squ.sel_down)
        return;
    if ((fm1_in.buttons >> panel.btn[B_SCL]) & 1u && sq_page(cu.scr) && cu.scr != SCR_SQED) {   /* held on: the track goes */
        if (!squ.cpy && !lp_click() && squ.pat < SQ_NPAT && cu.now - squ.sel_down >= SQ_CLEAR_MS && sq_track_has(sq_cur(), squ.trk)) {
            squ.cpy = 1;
            sq_erase_track(squ.trk);
            cf_message("Cleared: hold [REC] to undo");
        }
        return;
    }
    if ((fm1_in.buttons >> panel.btn[B_SCL]) & 1u && cu.scr == SCR_SQED) {
        if (squ.cpy || squ.sel_off) {            /* (erasing, or called off: the cue goes) */
            if (squ.sel_cue && cu.pop == POP_MSG)
                cu.pop = POP_NONE;
            squ.sel_cue = 0;
        } else if (cu.now - squ.sel_down >= SQ_SEL_HOLD_MS) {   /* held: what letting go does, while it is held */
            sq_sel_window(m, sizeof m, 1);
            if (!squ.sel_cue || !str_eq(cu.msg, m)) {
                cf_message(m);
                squ.sel_cue = 1;
            }
            if (cu.pop == POP_MSG)
                cu.pop_until = cu.now + 400u;
        }
        return;
    }
    {
        int held = cu.now - squ.sel_down >= SQ_SEL_HOLD_MS, off = squ.sel_off, cpy = squ.cpy;
        squ.sel_down = 0;
        squ.cpy = squ.sel_off = squ.sel_cue = 0;
        if (cpy || off || !sq_page(cu.scr))      /* (an erase: done as it went; called off: nothing) */
            return;
        if (cu.scr != SCR_SQED) {                /* (let go after its cue: kept as it is) */
            if (!held)
                sq_mute();
            return;
        }
        if (held) {                              /* held, let go: the track in its window */
            if (sq_clear_window())
                cf_message("Cleared: hold [REC] to undo");
            else if (cu.pop == POP_MSG)
                cu.pop = POP_NONE;
            return;
        }
        if (!squ.nofr || squ.trk == SQ_DRUMS)    /* a tap: the step cleared (no frame: nothing to clear) */
            sq_clear();
    }
}

/* SEL tapped in CHORDS / BASS / LAYER: the step under the cursor cleared. DRUMS: the picked drum in the frame's bar,
 * said so (0.7, the owner: "по нажатию sel чистить бар выбранного барабана"; he had turned the silent one down on
 * 2026-10-18, "not that, not on SEL") */
static void sq_clear(void)
{
    sq_pat_t *p = sq_cur();
    if (squ.trk == SQ_DRUMS) {
        char m[32];
        uint32_t l = squ.lane % SQ_NLANE, b = squ.bar % SQ_BARS;
        if (sq_empty(p) || !p->hit[l][b])
            return;
        p->hit[l][b] = 0;
        sq_touch();
        str_cpy(m, sq_lane_name(l), sizeof m);
        str_cpy(m + str_len(m), " cleared in bar ", sizeof m - str_len(m));
        kint(m + str_len(m), (int)b + 1, 0);
        cf_message(m);
        return;
    }
    sq_touch();
    {
        int i = sq_at(p, squ.trk, squ.bar, squ.step);
        if (i >= 0)
            sq_del(p, (uint32_t)i);
    }
}

/* the song: an upper key A..J puts its pattern at the end, where the "+" waits, and the frame goes to it (an empty
 * pattern is said so, not put). It went in after the frame once, and the "+" moved with the frame: the owner read it
 * as out of place, 2026-10-19 ("плюс съехал"); a block goes elsewhere with MOVE (K2) */
static void sq_song_add(uint32_t pat)
{
    sq_song_t *g = &sq_st.song;
    uint32_t at = g->n, i;
    char m[24];
    sqh.busy = 0;                                /* (each key its own undo step: three quick ones were undone at once) */
    sq_undo_poll();
    if (sq_empty(&sq_st.pat[pat])) {
        str_cpy(m, "Pattern ", sizeof m);
        m[8] = (char)('A' + pat);
        str_cpy(m + 9, " is empty", 10);
        cf_message(m);
        return;
    }
    if (g->n >= SQ_SONG) {
        cf_message("The song is full");
        return;
    }
    for (i = g->n; i > at; i--)
        g->pat[i] = g->pat[i - 1u];
    g->pat[at] = (uint8_t)pat;
    g->n++;
    squ.slot = (uint8_t)at;
    sq_touch();
}
/* SEL on the song: the pattern in the frame leaves the song (the pattern itself stays) */
static void sq_song_remove(void)
{
    sq_song_t *g = &sq_st.song;
    uint32_t i;
    if (!g->n)
        return;
    sqh.busy = 0;                                /* (each tap its own undo step, as a key A..J) */
    sq_undo_poll();
    for (i = squ.slot; i + 1u < g->n; i++)
        g->pat[i] = g->pat[i + 1u];
    g->n--;
    if (squ.slot && squ.slot >= g->n)
        squ.slot--;
    sq_touch();
}

/* the keys of the drums. The upper keys are the eleven drums, the lower ones the steps of the one struck last: a tap sets
 * one or clears it, held it becomes an accent, held again a plain hit. In the DRUMS editor the steps are the open bar's;
 * as pads (LOOP and the SEQUENCER with the Drums in the frame, the drone's Drums) every bar's of the drums at once: a loop
 * is what goes round. On the song the upper ones are the patterns, the lower ones nothing */
static uint32_t sq_eaten;                         /* the keys whose press the sequencer took (their release too); a key
                                                  * held as the frame came to the Drums let go in the chord model */
static uint32_t sq_row(int key) { return (uint32_t)cf_key_place(key); }
/* the bars a step's key works on: the open one, or (bar SQ_ALL) all the drums have; the steps set in every one of them */
#define SQ_ALL 255u
static void sq_step_bars(const sq_pat_t *p, uint32_t bar, uint32_t *b, uint32_t *e)
{
    *b = bar == SQ_ALL ? sq_ts(p, SQ_DRUMS) : bar;
    *e = bar == SQ_ALL ? *b + sq_tbars(p, SQ_DRUMS) : bar + 1u;
    *e = *e > SQ_BARS ? SQ_BARS : *e;
}
static uint32_t sq_step_hits(const sq_pat_t *p, uint32_t l, uint32_t bar, uint32_t *any)
{
    uint32_t b, e, all = ~0u;
    *any = 0;
    if (sq_empty(p))
        return 0;
    for (sq_step_bars(p, bar, &b, &e); b < e; b++) {
        all &= p->hit[l % SQ_NLANE][b];
        *any |= p->hit[l % SQ_NLANE][b];
    }
    return all;
}
static uint32_t sq_steps_bar(void) { return sq_pads() && !squ.stp ? SQ_ALL : squ.bar % SQ_BARS; }
/* SEQ held on a loop's page: the lower keys are a bar's steps, in every track. A tap plants what was played last there, or
 * takes away what stands there; held, a later step tapped, it lasts to that one. SELECT turns the bar. The Drums' are as
 * without SEQ (the steps of the drum struck last), a bar at a time */
static uint32_t sq_su(void) { return SQ_U / sq_dsteps(); }   /* a step's time */
static uint32_t sq_bar_mask(const sq_pat_t *p, uint32_t trk, uint32_t bar, uint32_t *held)   /* a layer's steps in a bar: what
                                                  * begins there, and (held) what goes on over it */
{
    uint32_t i, k, n = sq_dsteps(), su = sq_su(), b0 = bar * SQ_U, m = 0;
    *held = 0;
    for (i = 0; i < p->nev; i++) {
        const sq_ev_t *e = &p->ev[i];
        uint32_t s, z;
        if (e->trk != trk || !sq_ev_on(e))
            continue;
        s = sq_ev_start(p, e);
        z = sq_ev_end(p, e);
        if (s >= b0 && s < b0 + SQ_U)
            m |= 1u << (s - b0) / su;
        for (k = 0; z > b0 && k < n; k++)
            if (b0 + k * su > s && b0 + k * su < z)
                *held |= 1u << k;
    }
    return m;
}
static int sq_stp_can(void) { return cu.scr == SCR_SEQ && squ.pat < SQ_NPAT && !lpu.click && !sqk.on; }
static void sq_stp_open(void)
{
    const sq_pat_t *p = sq_cur();
    squ.stp = squ.seq_used = 1;
    squ.skey = 0;
    if (sq_empty(p) || !sq_trk_plays(p, squ.trk, squ.bar))
        squ.bar = (uint8_t)(sq_empty(p) ? 0u : sq_ts(p, squ.trk));
    cf_help(&squ.help);                          /* (nothing over it) */
    squ.help = 0;
}
static int sq_stp_find(const sq_pat_t *p, uint32_t i)    /* what begins on step i of the bar, -1 */
{
    uint32_t k, u = squ.bar * SQ_U + i * sq_su();
    for (k = 0; k < p->nev; k++)
        if (p->ev[k].trk == squ.trk && sq_ev_on(&p->ev[k]) && sq_ev_start(p, &p->ev[k]) - u < sq_su())
            return (int)k;
    return -1;
}
static void sq_stp_down(int key, uint32_t i)
{
    sq_pat_t *p = sq_cur();
    sq_ev_t e;
    int at;
    uint32_t k;
    if (squ.skey && i > squ.sstep && (at = sq_stp_find(p, squ.sstep)) >= 0) {   /* (the first one held: it lasts to this one) */
        e = p->ev[at];
        e.len = (uint16_t)((i + 1u - squ.sstep) * sq_su());
        sq_put(p, &e);
        squ.swas = 0;
        sq_touch();
        return;
    }
    squ.skey = (uint8_t)(key + 1);
    squ.sstep = (uint8_t)i;
    squ.swas = sq_stp_find(p, i) >= 0;
    if (squ.swas)
        return;
    e = sq_brush;
    for (k = 0; !e.n && k < p->nev; k++)         /* (nothing played yet: as the track has it already) */
        if (p->ev[k].trk == squ.trk)
            e = p->ev[k];
    if (!e.n) {
        squ.skey = 0;
        cf_message("Play a chord or a note,\nthen plant it: [SEQ] + keys");
        return;
    }
    if (sq_empty(p))
        sq_fresh_kept(p);
    if (!sq_count(p, squ.trk)) {                 /* (its first: a bar that goes round) */
        p->ts[squ.trk] = 0;
        if (!(p->tb[squ.trk] & SQ_HAND))
            p->tb[squ.trk] = 1;
        squ.bar = 0;
    }
    if (squ.trk != SQ_DRUMS)
        sq_take_grid(p, squ.trk);                /* (its marks in the track's own page: as a take's) */
    e.bar = squ.bar;
    e.pos = (uint8_t)(i * sq_su());
    sq_brush_put(p, &e, sq_su());
}
static void sq_stp_up(void)
{
    int at = squ.swas ? sq_stp_find(sq_cur(), squ.sstep) : -1;
    squ.skey = 0;
    if (at >= 0) {
        sq_del(sq_cur(), (uint32_t)at);
        sq_touch();
    }
}
static void sq_seq_poll(void)                    /* every frame: SEQ let go, or held on */
{
    if (!squ.seq_down)
        return;
    if ((fm1_in.buttons >> panel.btn[B_SEQ]) & 1u && sq_page(cu.scr)) {
        if (!squ.stp && cu.now - squ.seq_down >= 300u && sq_stp_can())
            sq_stp_open();
        return;
    }
    squ.seq_down = 0;
    squ.stp = squ.skey = 0;
    if (!squ.seq_used && sq_page(cu.scr))
        ui_open(SCR_HOME);
}
/* EDIT held on a loop's page: a key takes out what it plays, as the time comes to it; while nothing plays, all of it. A pad
 * its drum. One hold, one undo */
static void lp_notes(void);                      /* (cf_loopui.c) */
static void sq_erase_poll(void)                  /* every frame; EDIT let go untouched: the track's notes */
{
    sq_pat_t *p = sq_cur();
    uint32_t k, i, j, at = 0, on = cf_sn.sq_on && cf_sn.sq_pat == squ.pat && cf_sn.sq_bt, bar, n = 0;
    if (!squ.ed_down)
        return;
    if (!((fm1_in.buttons >> panel.btn[B_EDIT]) & 1u) || cu.scr != SCR_SEQ) {
        k = squ.er;
        squ.ed_down = squ.er = 0;
        if (!k && cu.scr == SCR_SEQ)
            lp_notes();
        return;
    }
    if (sq_empty(p))
        return;
    bar = sq_trk_bar(p, squ.trk, cf_sn.sq_n);
    if (on)
        at = cf_sn.sq_t * SQ_U / cf_sn.sq_bt;
    for (k = 0; k < CF_NKEYS; k++) {
        if (!((squ.er >> k) & 1u))
            continue;
        if (squ.trk == SQ_DRUMS) {
            uint32_t l = sq_row((int)k), m = SQ_HIT(at / sq_su()) * 3u, b;   /* (the step it is on, and the one to come) */
            if (!cf_key_is_upper((int)k) || l >= SQ_NLANE)
                continue;
            m = on ? (m & SQ_HITS) | (m & SQ_HITS) << 16 : ~0u;
            for (b = 0; b < SQ_BARS; b++)
                if (!on || b == bar) {
                    n |= p->hit[l][b] & m;
                    p->hit[l][b] &= ~m;
                }
            continue;
        }
        for (i = 0; i < p->nev;) {
            const sq_ev_t *e = &p->ev[i];
            uint32_t s = sq_ev_start(p, e), u = bar * SQ_U + at, pc, hit;
            int rn = cf_key_root_note(&cs.chord, (int)k);
            pc = rn < 0 ? 99u : (uint32_t)rn % 12u;   /* (a chord button: no note) */
            hit = e->rootkey == k || e->root == pc;
            for (j = 0; cs.chord.keys && j < e->n; j++)
                hit |= e->note[j] % 12u == pc;
            if (e->trk == squ.trk && hit && (!on || (s <= u + sq_su() && sq_ev_end(p, e) > u))) {
                sq_del(p, i);
                n = 1;
            } else {
                i++;
            }
        }
    }
    if (n)
        sq_touch();
}
static int sq_steps_at(const sq_pat_t *p)        /* the step that sounds now, -1: none of those shown */
{
    if (drn_pads())
        return sqd.now ? (int)((sqd.now - 1u) % sq_dsteps()) : -1;
    return cf_sn.sq_on && cf_sn.sq_pat == squ.pat && cf_sn.sq_bt && (sq_pads() || sq_trk_bar(p, SQ_DRUMS, cf_sn.sq_n) == squ.bar) ?
           (int)(cf_sn.sq_t * sq_dsteps() / cf_sn.sq_bt) : -1;
}/* the step's key down now (DRUMS): what it does to a step already set is known when it is let go, or held on */
#define SQ_ACCENT_MS 350u
static struct { uint32_t t; uint8_t key, was, step, lane, bar; } sqs;   /* (key: + 1, 0 none) */
static int sq_struck(uint32_t l)                 /* drum l was struck a moment ago, by hand or by the loop */
{
    return cf_sn.sq_lane_t[l] && (int32_t)(cf_sn.now_ms - cf_sn.sq_lane_t[l]) < 110;
}
static void sq_step_put(uint32_t clear, uint32_t set)    /* on the step down */
{
    uint32_t b, e;
    for (sq_step_bars(sq_cur(), sqs.bar, &b, &e); b < e; b++)
        sq_cur()->hit[sqs.lane][b] = (sq_cur()->hit[sqs.lane][b] & ~clear) | set;
    sq_changed(sq_cur());
}
static void sq_step_up(void)                     /* let go, or another pressed: tapped, a step set before is cleared */
{
    if (sqs.key && sqs.was)
        sq_step_put(SQ_HIT(sqs.step) | SQ_ACC(sqs.step), 0);
    sqs.key = 0;
}
static void sq_step_down(int key, uint32_t i)
{
    uint32_t any;
    sq_step_up();
    if (sq_empty(sq_cur()))
        sq_fresh_kept(sq_cur());
    sqs.key = (uint8_t)(key + 1);
    sqs.t = cu.now;
    sqs.step = (uint8_t)i;
    sqs.lane = (uint8_t)(squ.lane % SQ_NLANE);
    sqs.bar = (uint8_t)sq_steps_bar();
    sqs.was = (sq_step_hits(sq_cur(), squ.lane, sqs.bar, &any) & SQ_HIT(i)) != 0u;
    if (sqs.was)
        return;
    sq_step_put(0, SQ_HIT(i));
    if (!sq_goes(sq_cur()))
        sq_hear(sq_cur(), squ.lane);             /* (a step set: heard, while nothing plays) */
}
static void sq_step_poll(void)                   /* every frame: held on, its accent on or off */
{
    uint32_t any, acc = SQ_ACC(sqs.step);
    if (!sqs.key || cu.now - sqs.t < SQ_ACCENT_MS)
        return;
    sqs.key = 0;
    if ((!sq_pads() && (cu.scr != SCR_SQED || squ.trk != SQ_DRUMS)) || squ.lane != sqs.lane || sq_steps_bar() != sqs.bar)
        return;
    acc = sq_step_hits(sq_cur(), sqs.lane, sqs.bar, &any) & acc ? 0u : acc;
    sq_step_put(SQ_ACC(sqs.step), SQ_HIT(sqs.step) | acc);
    if (!sq_goes(sq_cur()))
        sq_strike(sq_cur(), squ.lane, acc != 0u);
}/* A pad held while OCT+ or OCT- is down rolls, in sixteenths or in eighths (cf_seqp.c sqp_roll_tick keeps the time).
 * An OCT tapped alone says so. Every frame, and as a key goes down or up */
static void sq_roll(void)
{
    uint32_t b = fm1_in.buttons, up = (b >> panel.btn[B_OCTUP]) & 1u, dn = (b >> panel.btn[B_OCTDN]) & 1u, now = 0, k;
    if (up != dn && sq_pads())
        for (k = 0; k < CF_NKEYS; k++)
            if ((sq_eaten >> k) & 1u && cf_key_is_upper((int)k))
                now |= 1u << sq_row((int)k) | (up ? 1u : 2u) << 12;
    if (squ.oct_tap && !now && !up && !dn && !squ.ocpy)
        cf_message(squ.oct_tap == 2u ? "Hold [OCT+] and a pad:\na roll in 1/16" : "Hold [OCT-] and a pad:\na roll in 1/8");
    if (now || (!up && !dn))
        squ.oct_tap = 0;
    if (now == squ.roll)
        return;
    squ.roll = now;
    cf_post(CFE_SEQ, 9, now >> 12, (int)(now & 0xFFFu));
}
static const char *sq_roll_says(void)            /* for the line under the pads: a pad held, what OCT does with it; whose
                                                  * steps the white keys are */
{
    static char m[28];
    if (squ.roll)
        return (squ.roll >> 12) & 1u ? "a roll in 1/16" : "a roll in 1/8";
    if (!sq_pads() || (!sq_eaten && cu.now - squ.pad_ms > 2500u))
        return 0;
    if (!sqs.key && sq_eaten && cu.now - squ.pad_ms > 600u)
        return "with [OCT-] or [OCT+] it rolls";
    str_cpy(m, sq_lane_name(squ.lane), sizeof m);
    str_cpy(m + str_len(m), ": the steps below", 18);
    return m;
}
static int sq_key(int key, int down)             /* returns 1: the key is the sequencer's */
{
    uint32_t bit = 1u << (key % CF_NKEYS), i = sq_row(key);
    int upper = cf_key_is_upper(key);
    if (!down) {
        if (!(sq_eaten & bit))
            return 0;
        sq_eaten &= ~bit;
        squ.er &= ~bit;
        if (sqs.key == key + 1)
            sq_step_up();
        if (squ.skey == key + 1)
            sq_stp_up();
        sq_roll();
        return 1;
    }
    if (squ.seq_down && !squ.stp && sq_stp_can())
        sq_stp_open();                           /* (SEQ and a key at once: no waiting) */
    if (squ.ed_down && cu.scr == SCR_SEQ) {
        if (!squ.er)
            sq_act();
        squ.er |= bit | 1u << 31;
    } else if (squ.stp && squ.trk != SQ_DRUMS) {
        if (!upper && i < sq_dsteps())
            sq_stp_down(key, i);
    } else if (sq_pads() && !upper) {
        if (i < sq_dsteps() && !(squ.sel_down && cu.scr == SCR_SEQ))
            sq_step_down(key, i);
    } else if (sq_pads()) {
        squ.lane = (uint8_t)i;
        if (squ.sel_down && cu.scr == SCR_SEQ) { /* (SEL held: that drum goes out of the loop) */
            char m[48];
            squ.cpy = 1;
            str_cpy(m, sq_lane_name(squ.lane), sizeof m);
            str_cpy(m + str_len(m), sq_clear_window() ? " cleared:\nhold [REC] to undo" : ":\nnothing to clear", 32);
            cf_message(m);
        } else {
            sq_strike(sq_cur(), squ.lane, 0);
        }
    } else if (cu.scr == SCR_SQ && squ.pat == SQ_SONGPG) {
        if (upper && i < SQ_NSEQ)
            sq_song_add(i);
    } else if (cu.scr == SCR_SQED && squ.trk == SQ_DRUMS) {
        if (upper) {
            squ.lane = (uint8_t)(i % SQ_NLANE);
            sq_hear(sq_cur(), squ.lane);         /* (the drum heard as it is picked) */
        } else if (i < (uint32_t)SQ_ST(sq_cur())) {
            sq_step_down(key, i);
        }
    } else {
        return 0;
    }
    sq_eaten |= bit;
    squ.pad_ms = cu.now;
    sq_roll();
    return 1;
}

/* REC tapped on these screens: a take into the track in the frame (from SEQUENCER: its track opens, so the notes are
 * seen as they come), or the take ends. On the song: nothing (a take is a track's) */
static void sq_take(uint32_t pat, uint32_t trk);
/* a take's grid: 16 a bar in 4/4, twice the default STEPS, in every bar of the track left at the default; a bar whose
 * STEPS the player set keeps them, and the take lands on its marks (the owner, 2026-10-20: "Давай всё же при записи с
 * HOME (да и везде) ставить 16, ака 2х по умолчанию, а там уже если пользователь в секвенсоре переключил у такта, то
 * делаем как пользователь переключил"; a bar no longer goes to 32 or 24 by itself). What is written keeps its time:
 * the default's marks are every other one of the new */
static void sq_take_grid(sq_pat_t *p, uint32_t trk)
{
    uint32_t b;
    for (b = 0; b < SQ_BARS; b++)
        if (p->steps[trk % SQ_NTRK][b] == SQ_KDEF)
            p->steps[trk % SQ_NTRK][b] = 2u * SQ_KDEF;
}
static void sq_rec_tap(void)
{
    sq_pat_t *p;
    if (sqk.on) {                                /* (a take from HOME: it ends here too) */
        sq_home_end(0);
        return;
    }
    if (cf_sn.sq_rec != 0xFFu) {
        cf_post(CFE_SEQ, 5, 0, 0);
        return;
    }
    if (squ.pat >= SQ_NPAT) {
        cf_message("[SELECT] a pattern first,\nthen [REC]");
        return;
    }
    if (cu.scr == SCR_SEQ) {
        lpu.click = 0;
        sq_take(squ.pat, squ.trk);
        return;
    }
    p = sq_cur();
    if (sq_empty(p))
        sq_fresh_kept(p);
    sq_act();                                    /* (a take is an action of its own, all of it one undo: its grid too) */
    if (squ.trk != SQ_DRUMS) {
        sq_take_grid(p, squ.trk);
        squ.nofr = 1;                            /* (playing along after it writes nothing: the frame hides) */
    }
    squ.rtrk = squ.trk;
    squ.rpat = squ.pat;
    squ.ropen = sqk.got = 0;
    squ.rr = sqp_rw;                             /* (what the queue held before is not this take's) */
    cf_post(CFE_SEQ, 4, squ.pat, squ.trk);
    cf_send_config();                            /* (a LAYER take: the keys play its sound) */
}

/* every frame: the take's queue into the pattern. A chord goes on the track's step nearest to where it began (late in
 * a bar: the next bar's first); it lasts to the step nearest to where it ended. DRUMS: a hit on the nearest step. The
 * writer of the patterns stays the UI (the ISR only says what and when) */
static void sq_rec_poll(void)
{
    uint32_t bt = (uint32_t)cs.beats * 96u;
    while (squ.rr != sqp_rw) {
        sqr_ev_t e = sqp_rq[squ.rr % SQR_N];
        sq_pat_t *p = &sq_st.pat[e.pat % SQ_NPAT];
        uint32_t trk = squ.rtrk, st, step, bar = e.bar;
        squ.rr++;
        if (trk >= SQ_NTRK || sq_empty(p) || bar >= SQ_BARS || !bt)
            continue;
        st = sqk.free ? SQ_U : sq_steps(p, trk, bar);   /* (bar: the track's own) */
        step = (e.t * st + (sqk.free ? 0u : bt / 2u)) / bt;
        if (e.kind == 2) {                       /* a chord ended: its length */
            int i;
            if (!squ.ropen)
                continue;
            squ.ropen = 0;
            for (i = 0; i < (int)p->nev; i++)
                if (p->ev[i].trk == trk && p->ev[i].bar == squ.rbar && p->ev[i].pos == squ.rpos)
                    break;
            if (i < (int)p->nev) {               /* (as long as it sounded, in whole steps of its bar, one at least:
                                                  * the time it was held, the ISR's count; worked out from where it
                                                  * ended, a chord let go before the step it was rounded up to came
                                                  * out a whole track long) */
                uint32_t su = sqk.free ? 1u : SQ_U / sq_steps(p, trk, squ.rbar), d = e.dur * SQ_U / bt, len;
                len = (d + su / 2u) / su * su;
                if (len > sq_room(p, &p->ev[i]))
                    len = sq_room(p, &p->ev[i]);
                p->ev[i].len = (uint16_t)(len ? len : su);
                sq_touch();
            }
            continue;
        }
        if (e.kind == 3 && sqk.free) {           /* (a free take's drums wait among the notes: lp_fit) */
            sq_ev_t v = {.trk = SQ_DRUMS, .bar = (uint8_t)bar, .pos = (uint8_t)step, .n = 1, .len = 1, .mask = e.single, .note = {e.n}};
            if (trk == SQ_DRUMS && p->nev < SQ_NEV) {
                p->ev[p->nev++] = v;
                sqk.got = 1;
                sq_touch();
            }
            continue;
        }
        if (e.kind == 3)
            step = e.h;                          /* (the drums: the step the ISR found, SWING's late ones late) */
        if (step >= st) {                        /* (late in the bar: the next bar's first step) */
            step = 0;
            bar = bar + 1u < sq_ts(p, trk) + sq_tbars(p, trk) ? bar + 1u : sq_ts(p, trk);
            st = sqk.free ? SQ_U : sq_steps(p, trk, bar);
        }
        if (e.kind == 3) {
#ifdef CF_TRACE
            fprintf(stderr, "take: drum %u bar %u step %u of %u (t %u)\n", (unsigned)e.n, (unsigned)bar + 1u,
                    (unsigned)step, (unsigned)st, (unsigned)e.t);
#endif
            if (trk == SQ_DRUMS && step < st) {
                p->hit[e.n % SQ_NLANE][bar] |= SQ_HIT(step) | (e.single ? SQ_ACC(step) : 0u);
                sqk.got = 1;
                sq_touch();
            }
            continue;
        }
        if (trk == SQ_DRUMS)
            continue;
        {
            sq_ev_t v;
            uint32_t i, k;
            v.trk = (uint8_t)trk;
            v.bar = (uint8_t)bar;
            v.pos = (uint8_t)(step * (SQ_U / st));
            v.len = (uint16_t)(SQ_U / st);
            if (trk == SQ_BASS && !sq_loopy(p)) {
                v.n = 1;
                v.note[0] = e.nb ? e.bass[0] : e.note[0];
                v.root = (uint8_t)(v.note[0] % 12u);
                v.mask = 1;
                v.nb = 0;
            } else {
                v.n = e.n;
                for (i = 0; i < e.n; i++)
                    v.note[i] = e.note[i];
                v.root = e.root;
                v.mask = (uint16_t)(e.single ? 1u : e.mask);
                v.nb = (uint8_t)(trk == SQ_LAYER ? 0u : e.nb);
                v.bass[0] = e.bass[0];
                v.bass[1] = e.bass[1];
            }
            v.btns = cs.chord.keys ? 0u : e.btns;
            v.rootkey = cs.chord.keys ? 0xFFu : e.rkey;   /* (Keys: as written; else the key the chord was built on, the ISR's: the lowest held when
                                                  * the UI got there wrote a legato change as the chord before) */
            (void)k;
            v.algo_oct = (uint8_t)((cs.chord.algo & 3u) | (uint32_t)(cs.chord.octave + 3) << 2);

#ifdef CF_TRACE
            fprintf(stderr, "take: %c bar %u step %u of %u (t %u)\n", 'A' + e.pat % SQ_NPAT, (unsigned)bar + 1u,
                    (unsigned)step, (unsigned)st, (unsigned)e.t);
#endif
            if (sq_put(p, &v) >= 0) {
                squ.ropen = 1;
                squ.rbar = (uint8_t)bar;
                squ.rpos = v.pos;
                sqk.got = 1;
                sq_touch();
            }
        }
    }
}

/* ------------------------------------------------------------------- PLAY --- */
static int drn_quit(void);                       /* (cf_drone.c) */
static void drn_play(void);
/* whatever runs stops, whatever is shown (a take is kept): a loop, the song, the beat alone. 0: nothing ran */
static int sq_stop_all(void)
{
    if (cf_sn.sq_on || sqk.on) {
        if (sqk.on && sqk.free)
            cf_message("Take dropped");
        sq_home_end(sqk.free);                   /* (a free one: only REC says where its "1" is) */
        cf_post(CFE_SEQ, 0, 0, 0);
    } else if (cf_sn.running) {
        cf_post(CFE_TRANSPORT, 0, 0, 0);
    } else {
        return 0;
    }
    return 1;
}
/* the beat alone, a metronome: heard, also with the click's LEVEL off (cf_ui.c cf_click_level) */
static void sq_beat_alone(void)
{
    cu_beat_lv = SQ_CLICK_LEVEL;
    lpu.lift = cu.now;
    cf_send_metro();
    cf_post(CFE_TRANSPORT, 0, 0, 1);
}
static int sq_has(uint32_t pat);
static void sq_play(void)                        /* on these pages: what is shown (a track open: its pattern) */
{
    int song = cu.scr == SCR_SQ && squ.pat == SQ_SONGPG;
    if (sq_stop_all())
        return;
    if (song ? !sq_st.song.n : cu.scr == SCR_SEQ && (lpu.click || !sq_has(squ.pat)))
        sq_beat_alone();                         /* (the Click, or a loop not begun yet) */
    else
        cf_post(CFE_SEQ, 1, song ? SQ_NPAT : squ.pat, squ.slot);
}

/* ------------------------------------------------------------------ takes --- */
/* REC tapped on LOOP takes into the layer in its frame. Away from it LOOP opens and takes into the first layer with
 * nothing in it, in the sound under the hands: a sound, REC, another sound, REC. The loop's first take makes its
 * length: whole bars, till REC again, 8 at most; it comes after a bar counted in, or over the loop's own beat playing at
 * the next bar line. Any other goes round with the loop till REC. Then the loop plays on. One undo is one take */
static int sq_has(uint32_t pat)                  /* the pattern holds steps (opened and left empty: not) */
{
    const sq_pat_t *p = &sq_st.pat[pat % SQ_NPAT];
    return !sq_empty(p) && (p->nev || sq_drums(p));
}
static int sq_home_free(void)                    /* the first pattern with nothing written, -1 */
{
    uint32_t i;
    for (i = 0; i < SQ_NSEQ; i++)
        if (!sq_has(i))
            return (int)i;
    return -1;
}
/* a layer goes round in the loop's bars: an empty one gets them all, a shorter one that fits them is written out, so each
 * time round keeps what is played in it (no room for that: it stays as it is). Bars the player has set are the bars it has:
 * what is played goes round in them */
static void sq_span(sq_pat_t *p, uint32_t trk)
{
    uint32_t n = sq_len(p), own = sq_tbars(p, trk), b;
    if (p->tb[trk] & SQ_HAND)
        return;
    if (!sq_own(p, trk))
        p->ts[trk] = 0;
    else if (sq_ts(p, trk) || own >= n || n % own ||
             (trk != SQ_DRUMS && p->nev + (uint32_t)sq_count(p, trk) * (n / own - 1u) > SQ_NEV - 16u))
        return;
    else
        for (b = own; b < n; b++)
            sq_copy_track_bar(p, trk, b % own, b);
    p->tb[trk] = (uint8_t)n;
}
/* how a take from a stop begins (KNOB4 on a loop with nothing in it): 0 after a bar counted in, 1 with the first note, 2 so
 * too, and a loop's first take is free: no click, REC on the "1" closes it, and the loop finds its tempo and its bars */
#define SQ_CG_FREE 128u
static uint32_t sq_rec_mode(void) { return cx.garden & SQ_CG_FREE ? 2u : cx.flags & CX_REC1 ? 1u : 0u; }
static int sq_rec_knob(int k) { return k == 3 && cu.scr == SCR_SEQ && squ.pat < SQ_NPAT && !squ.mix && !squ.stp && !sqk.on && !lpu.click && !sq_has(squ.pat); }
static int sq_busy(void);
static int sq_bars_knob(int k)                   /* KNOB4 in a loop: the track's BARS; on the Drums HUMAN while SEQ is held */
{
    return k == 3 && cu.scr == SCR_SEQ && !squ.mix && !lpu.click && !(squ.trk == SQ_DRUMS && squ.stp);
}
static void sq_rec_mode_turn(int d)
{
    static const char *const M[3] = {"[REC]: a bar is counted in", "[REC]: the loop begins\nwith your first note",
                                     "Play freely, [REC] on the 1:\nthe loop finds its tempo"};
    int m = clampi((int)sq_rec_mode() + (d > 0 ? 1 : -1), 0, 2);
    cx.garden = (uint8_t)((cx.garden & ~SQ_CG_FREE) | (m == 2 ? SQ_CG_FREE : 0u));
    cx.flags = (uint8_t)((cx.flags & ~CX_REC1) | (m ? CX_REC1 : 0u));
    cf_message(M[m]);
}
static void sq_take(uint32_t pat, uint32_t trk)
{
    sq_pat_t *p = &sq_st.pat[pat];
    int first, i;
    uint32_t hold = cf_sn.running || cf_sn.sq_on ? 0u : sq_rec_mode();
    for (i = 0; i < SQ_NTRK && !p->nev && !sq_drums(p); i++)
        p->tb[i] &= (uint8_t)~SQ_HAND;           /* (nothing left of the loop these were set in) */
    first = !p->nev && (trk != SQ_DRUMS || !sq_drums(p)) && !(p->tb[trk] & SQ_HAND);
    if (hold == 2u && (!first || sq_drums(p) || cf_sn.ext_clock))
        hold = 1;
    sqk.free = hold == 2u;
    sqk.f1 = 0;
    squ.pat = squ.rpat = (uint8_t)pat;
    squ.trk = squ.rtrk = (uint8_t)trk;
    sqh.busy = 0;                                /* (the undo: the loop as it is now) */
    sq_undo_poll();
    if (sq_empty(p)) {
        sq_new(p);
        p->tonic = cs.chord.tonic;
        p->scale = cs.chord.scale;
    }
    if (trk != SQ_DRUMS && !sq_count(p, trk))    /* (as the keys play it now) */
        p->arp = (uint8_t)((p->arp & ~(1u << trk)) | (uint32_t)(cu.arp_on != 0) << trk);
    p->mute &= (uint8_t)~(1u << trk);
    if (first) {
        p->ts[trk] = 0;
        p->tb[trk] = SQ_BARS;                    /* (its end cuts them to the take's) */
    } else {
        sq_span(p, trk);
    }
    if (trk != SQ_DRUMS)
        sq_take_grid(p, trk);
    sq_touch();
    squ.ropen = squ.bar = squ.step = 0;
    squ.rr = sqp_rw;                             /* (what the queue held before is not this take's) */
    squ.nofr = 1;                                /* (after it the keys only sound: sq_select brings the frame) */
    sqk.live = cf_sn.sq_on && !cf_sn.sq_song && cf_sn.sq_pat == pat;
    sqk.on = first ? 1u : 2u;
    sqk.pat = (uint8_t)pat;
    sqk.trk = (uint8_t)trk;
    sqk.from = cu.scr;
    sqk.seen = sqk.rolled = sqk.got = 0;
    sqk.nbar = sqk.t = sqk.bt = 0;
    if (sqk.live)
        cf_post(CFE_SEQ, 7, 0, 0);               /* (its bars, written out or not, read again) */
    cf_post(CFE_SEQ, first ? 6 : 4, (uint8_t)pat, (int)(trk | hold << 4));
    cf_send_config();                            /* (the keys play that layer's sound) */
}
/* a first take over: its whole bars, the last one unless REC came in its first eighth (late for the bar line), and as
 * many as go round with the loop's drums. What came after them goes. 0: nothing is left */
static int sq_take_len(sq_pat_t *p, uint32_t trk)
{
    uint32_t n = sqk.nbar + (sqk.t * 8u > sqk.bt ? 1u : 0u), r = trk != SQ_DRUMS && sq_own(p, SQ_DRUMS) ? sq_tbars(p, SQ_DRUMS) : 1u;
    uint32_t i, b;
    n = n < 1u ? 1u : n > SQ_BARS ? SQ_BARS : n;
    while (n < SQ_BARS && n % r && r % n)
        n++;
    for (i = 0; i < p->nev;)
        if (p->ev[i].trk == trk && p->ev[i].bar >= n)
            sq_del(p, i);
        else
            i++;
    for (i = 0; trk == SQ_DRUMS && i < SQ_NLANE; i++)
        for (b = n; b < SQ_BARS; b++)
            p->hit[i][b] = 0;
    for (i = 0; i < SQ_NTRK; i++)
        if (i == trk || (!sq_own(p, i) && !(p->tb[i] & SQ_HAND))) {
            p->ts[i] = 0;
            p->tb[i] = (uint8_t)n;
        }
    p->bars = (uint8_t)n;
    return sq_own(p, trk);
}
static void sq_snd_keep(uint32_t pat, uint32_t trk);
static int lp_fit(sq_pat_t *p, uint32_t trk, uint32_t ms);   /* (cf_loopui.c) */

static void sq_snd_ready(uint32_t pat);
static void sq_home_end(int drop)                /* the take ends (drop: it goes, the loop as it was) */
{
    sq_pat_t *p = &sq_st.pat[sqk.pat % SQ_NPAT];
    int first = sqk.on == 1u, free = sqk.free;
    uint32_t end = sqp.f1 ? sqp.f1 : sqk.f1 ? sqk.f1 : cf_now_ms;
    if (!sqk.on)
        return;
    sqk.on = 0;
    if (cf_sn.sq_rec != 0xFFu || !sqk.seen)
        cf_post(CFE_SEQ, 5, 0, 0);               /* (still taking: it ends now) */
    sq_rec_poll();                               /* (what the queue holds: written now) */
    sqk.free = 0;
    if (drop || !sqk.rolled || !sqk.got || (first && !(free ? lp_fit(p, sqk.trk, end - sqp.f0) : sq_take_len(p, sqk.trk)))) {
        *p = sqh.pre;                            /* (ended in its count-in, or nothing played: the loop as it was) */
        sqh.pend = sqh.busy = 0;
        squ.rtrk = 0xFF;                         /* (nor what the queue still gets) */
        squ.ropen = sqk.got = 0;
        cf_post(CFE_SEQ, sq_has(sqk.pat) && (sqk.rolled || sqk.live) ? 7 : 0, 0, 0);   /* (it plays on, if it did) */
        if (cu.scr == SCR_SEQ && !sq_page(sqk.from))
            ui_open(sqk.from);                   /* (back where REC was pressed) */
        if (!drop)
            cf_message(sqk.rolled ? "Nothing recorded" : "Recording called off");
        return;
    }
    sq_touch();
    sq_snd_keep(sqk.pat, sqk.trk);
    cf_post(CFE_SEQ, free ? 10 : 7, 0, 0);
    sqk.last = sqk.pat;                          /* (what PLAY on HOME plays) */
    sqk.song = 0;
    if (first)
        sq_hint_once(SQH_TAKE);
}
/* a hint shown once, when it is needed: on HOME, after the first take, how to come back */
static void sq_hint_once(uint32_t bit)
{
    if (cx.flags & bit)
        return;
    cx.flags |= (uint8_t)bit;
    cf_message(bit == SQH_TAKE ? "Your loop goes round:\n[ALGO] next layer, [REC]" : bit == SQH_HOME ? "[SEQ] your loop" : "[EDIT] back");
    if (bit != SQH_TAKE)
        cu.pop_until = cu.now + 1500u;
    sqh_scr = cu.scr;
}
/* a take from another screen: LOOP opens for it */
static void sq_take_from(uint32_t pat, uint32_t trk)
{
    uint8_t was = cu.scr;
    squ.pat = (uint8_t)pat;
    if (was != SCR_SEQ)
        ui_open(SCR_SEQ);                        /* (the same screen again would go HOME) */
    lpu.click = 0;
    sq_take(pat, trk);
    sqk.from = was;
}
static void sq_home_rec(void)                    /* REC tapped there: the loop that plays, or was up last, goes on */
{
    int free = sq_home_free();
    uint32_t pat = cf_sn.sq_on && !cf_sn.sq_song ? cf_sn.sq_pat : squ.pat < SQ_NPAT ? squ.pat : sqk.last < SQ_NPAT ? sqk.last :
                   free > 0 ? (uint32_t)free : 0u, t = lp_next_free(pat);
    if (sqk.on) {
        sq_home_end(0);
        return;
    }
    if (cf_sn.sq_rec != 0xFFu) {                 /* (a take begun on a SEQUENCER screen: REC ends it, as there) */
        cf_post(CFE_SEQ, 5, 0, 0);
        return;
    }
    if (t == SQ_DRUMS) {
        squ.pat = (uint8_t)pat;
        ui_open(SCR_SEQ);
        cf_message("This loop is full:\n[SELECT] an empty letter");
        return;
    }
    if (!cf_sn.sq_on || cf_sn.sq_pat != pat)
        cfps_set(pat, t, 0);                     /* (what is heard here is HOME's: that sound, lp_lend) */
    sq_take_from(pat, t);
}
static void sq_home_play(void)                   /* PLAY tapped there: the last loop, or the song from its frame's block */
{
    static uint32_t off;                         /* when it stopped the drone */
    if (sq_stop_all())
        return;
    if (sqk.song && sq_st.song.n) {
        sq_snd_ready(sq_st.song.pat[squ.slot < sq_st.song.n ? squ.slot : 0u]);
        cf_post(CFE_SEQ, 1, SQ_NPAT, squ.slot < sq_st.song.n ? squ.slot : 0u);
    } else if (sqk.last < SQ_NPAT && sq_has(sqk.last)) {
        sq_snd_ready(sqk.last);
        cf_post(CFE_SEQ, 1, sqk.last, 0);
    } else if (drn_quit()) {                     /* (nothing but the drone to stop or start: it stops) */
        cf_message("Drone off");
        off = cu.now | 1u;
    } else if (off && cu.now - off < 10000u) {   /* (stopped a moment ago: PLAY again is meant for it) */
        drn_play();
        off = 0;
        cf_message("Drone on");
    } else {
        sq_beat_alone();
        cf_message("Metronome on");
    }
}
static void sq_home_undo(void)                   /* REC held: the take under way goes, else the last change */
{
    if (sqk.on) {
        sq_home_end(1);
        cf_message("Take dropped");
        return;
    }
    sq_undo();
    if (cf_sn.sq_on && cf_sn.sq_pat == sqh.pat) {   /* (the loop playing: on as it is now, or gone) */
        cf_post(CFE_SEQ, sq_has(sqh.pat) ? 7 : 0, 0, 0);
    }
}
/* a loop kept by the looper (0.3.1 and before), or one an older backup put back (cf_backup.c id 31): a pattern's
 * CHORDS track at power-on (the owner, 2026-10-19: "Перенести в паттерн"). Its keys are pressed again through a chord
 * model of its own, in the algorithm it was played in, as the looper played them (RETRIG Wait's gather window too),
 * and each chord is written where it began, as long as it sounded, its bass with it; 8 bars at most (a longer loop's
 * rest is left out). The pattern follows the key, as the loop did. Written to flash at once, then the loop leaves it.
 * No free pattern: the loop stays for the next power-on, and a message says so */
static int sq_bass_of(const cf_chord_out_t *o, uint8_t out[2])   /* (cf_play.c cfp_bass_notes_of, on the settings) */
{
    int n = 0, b;
    if (!cs.bass_on || !o->sounding || o->single || o->bass_pc < 0)
        return 0;
    b = (int)o->root_note - 12 + 12 * cs.bass_oct;
    b += ((o->bass_pc - (b % 12 + 12) % 12 + 18) % 12) - 6;
    while (b < 12)
        b += 12;
    while (b > 96)
        b -= 12;
    out[n++] = (uint8_t)b;
    if (cs.octaver && b + 12 <= 120)
        out[n++] = (uint8_t)(b + 12);
    return n;
}
static void sq_loop_put(sq_pat_t *p, const sq_ev_t *v, uint32_t t0, uint32_t t1)   /* a chord from t0 to t1 (1/24
                                                  * of a beat from the loop's start) */
{
    uint32_t bar = (uint32_t)cs.beats * SQ_UB;
    sq_ev_t e = *v;
    if (!bar || t0 >= SQ_BARS * bar)
        return;
    if (t1 > SQ_BARS * bar)
        t1 = SQ_BARS * bar;
    e.bar = (uint8_t)(t0 / bar);
    e.pos = (uint8_t)(t0 % bar);
    e.len = (uint16_t)(t1 > t0 ? t1 - t0 : 1u);
    (void)sq_put(p, &e);
}
static void sq_from_loop(void)
{
    /* Only cf_ui_init calls this in production, before autosave starts.
     * Also release a borrowed chunk if import is invoked with a job pending.
     * Storage's input pump cannot start a save or write this scratch buffer. */
    st_async_drain();
    cfl_data_t *d = &sq_save_view.loop;
    static cf_chord_t c;                         /* (static: not on the stack) */
    cf_chord_cfg_t g = cs.chord;
    sq_pat_t *p;
    sq_ev_t v;
    int n = st_load(OBJ_CFLOOP, d, sizeof *d), f, open = 0, idx;
    uint32_t i, t0 = 0, root_t = 0, gather = 50u * CFL_PPQN * cs.bpm / 60000u, bar = (uint32_t)cs.beats * SQ_UB, len, bars;
    char m[56];
    if (n < (int)__builtin_offsetof(cfl_data_t, ev) || d->magic != CFL_MAGIC || !d->len || d->nev > CFL_MAX_EV ||
        n < (int)(__builtin_offsetof(cfl_data_t, ev) + d->nev * sizeof(cfl_ev_t)) || !bar)
        return;
    f = sq_home_free();
    if (f < 0) {
        cf_message("Your loop needs a free pattern:\nclear one in the SEQUENCER");
        return;
    }
    p = &sq_st.pat[f];
    sq_fresh(p, cs.beats);
    p->tonic = cs.chord.tonic;
    p->scale = cs.chord.scale;
    if (d->algo < CF_NALGS)
        g.algo = d->algo;
    g.keys = 0;
    /* A legacy loop predates Side HOLD. Its seven buttons were on the
     * left and the remaining piano, including the last black key, was playable. */
    if (!cfc_is_top(&g)) g.top[CF_NUPPER-1].add = CF_OFF_ADD;
    cf_chord_init(&c, &g);
    for (i = 0; i < d->nev; i++) {
        const cfl_ev_t *e = &d->ev[i];
        int down = (e->f & CFL_DOWN) != 0u, role = cf_key_role(g.algo, e->key, &idx);
        int key = e->key;
        if (!cfc_is_top(&g) && role == CF_ROLE_BUTTON && idx == CF_SIDE_HOLD) {
            key += CF_KEY_EXT + 53;
            role = CF_ROLE_ROOT;
        }
        uint32_t t = e->t / 4u;                  /* (96 ticks a beat -> 24) */
        c.keep = cs.retrig == CF_RT_WAIT && (role != CF_ROLE_BUTTON || e->t - root_t >= gather);
        if (role == CF_ROLE_ROOT && down)
            root_t = e->t;
        if (!cf_chord_key(&c, key, down))
            continue;
        if (open)                                /* (the chord before ends here) */
            sq_loop_put(p, &v, t0, t);
        open = c.out.sounding && c.out.n;
        if (open) {
            const cf_chord_out_t *o = &c.out;
            uint32_t k, nn = o->n > 6u ? 6u : o->n;
            for (k = 0; k < sizeof v; k++)
                ((uint8_t *)&v)[k] = 0;
            v.trk = SQ_CHORDS;
            v.n = (uint8_t)nn;
            for (k = 0; k < nn; k++)
                v.note[k] = o->note[o->n - nn + k];
            v.root = o->root_pc;
            v.mask = (uint16_t)(o->single ? 1u : o->mask & 0xFFFu);
            v.nb = (uint8_t)sq_bass_of(o, v.bass);
            v.btns = o->buttons;
            v.rootkey = (uint8_t)(o->single && o->n > 1u ? 0xFFu : c.nroots ? c.root_key[c.nroots - 1u] : 0xFFu);
            v.algo_oct = (uint8_t)((g.algo & 3u) | (uint32_t)(cs.chord.octave + 3) << 2);
            t0 = t;
        }
    }
    len = d->len / 4u;
    if (open)
        sq_loop_put(p, &v, t0, len);
    bars = (len + bar - 1u) / bar;
    bars = bars < 1u ? 1u : bars > SQ_BARS ? SQ_BARS : bars;
    p->tb[SQ_CHORDS] = (uint8_t)bars;
    p->bars = (uint8_t)bars;
    if (!p->nev)                                 /* (no chord in it: no pattern) */
        p->bars = 0;
    sq_dirty = 1;
    /* Last use of d is above: sq_save_write now owns the union as chunk.
     * Persist the pattern before clearing the old loop, including on retry. */
    sq_save_write();
    if (sq_dirty)                                /* (a flash error: the loop stays for the next power-on) */
        return;
    memset(sq_save_view.chunk, 0, 16u);
    (void)st_save(OBJ_CFLOOP, sq_save_view.chunk, 16u); /* (as SAVE > Loop > Delete did) */
    if (p->bars) {
        sqk.last = (uint8_t)f;
        str_cpy(m, "Your saved loop is now\nPattern X in the SEQUENCER", sizeof m);
        m[31] = (char)('A' + f);
        cf_message(m);
    }
}
/* LOOP's own loop, as Custom Edition had it to custom10 (OBJ_CFFREE, or a backup of theirs): at power-on it moves into the
 * first empty letter, its sounds and their tweaks with it. None empty: it waits there, and a message says so */
static uint8_t sq_moved = 0xFF;                  /* the letter it got */
static void sq_from_free(void)
{
    sq_pat_t *p = (sq_pat_t *)(void *)sq_save_view.chunk;
    int f = sq_home_free();
    uint32_t t, st;
    char m[40];
    st_async_drain();
    if (st_load(OBJ_CFFREE, p, sizeof *p) != (int)sizeof *p || !p->bars || p->bars > SQ_BARS || p->nev > SQ_NEV ||
        (!p->nev && !sq_drums(p)))
        return;
    if (f < 0) {
        cf_message("Your loop needs a free letter:\nclear one, then off and on");
        return;
    }
    p->steps[SQ_DRUMS][SQ_BARS - 1u] = SQ_LOOPY;
    sq_st.pat[f] = *p;
    for (t = 0; t < 3u; t++) {
        cfps.r[f][t] = cfps_free[t];
        cfk_drop((uint32_t)f + 1u, t);
    }
    for (st = 3u; st < CFK_NST; st++)
        if (cfk_st[st].edited && cfk_st[st].pat1 > SQ_NPAT &&
            st_load(cfk_obj(st), &cfk_rec, sizeof cfk_rec) == (int)sizeof cfk_rec && cfk_valid(&cfk_rec, cfk_st[st].part)) {
            cfk_rec.pat1 = (uint8_t)(f + 1);
            cfk_rec.check = cfs_fnv(&cfk_rec, (uint32_t)__builtin_offsetof(cfk_rec_t, check));
            (void)cfk_write(st, &cfk_rec, 0u);
        }
    sq_dirty = 1;
    sq_save_write();                             /* (kept there before it leaves its old place) */
    if (sq_dirty)
        return;
    cfps_flush();
    memset(sq_save_view.chunk, 0, sizeof *p);
    (void)st_save(OBJ_CFFREE, sq_save_view.chunk, sizeof *p);
    sq_moved = (uint8_t)f;
    str_cpy(m, "Your loop has a letter now: A", sizeof m);
    m[28] = (char)('A' + f);
    cf_message(m);
}
/* ------------------------------------------------------- the patterns' own sounds --- */
/* 0.5: what you hear is the current pattern's sound (the owner's map, 2026-10-21): the pattern playing (the song's
 * block's), else the one on a pattern's page. Its track's own sound (cf_settings.c cfps), else
 * HOME's. Stopped, a change loads at once; playing, the next pattern's sounds are made ready (cf_sound.c cf_snd_build)
 * and the audio side puts them in at the bar line where it comes in (cf_stage_in) */
static uint8_t sq_snd_force;                     /* (power-on: every part's sound taken again, its tweak with it) */
static struct { uint32_t t; uint8_t pat, go; } sqn;   /* the pattern whose sounds are on, till then; it is about to play */
static uint32_t sq_cur_pat(void)                 /* 0xFF: none (HOME's sounds) */
{
    if (sqp.on) {                                /* (the player's own: cf_sn's copy is a frame behind a swap) */
        sqn.pat = (uint8_t)(sqp.pat % SQ_NPAT);
        sqn.go = 0;
        sqn.t = cu.now + 500u;                   /* (stopped, its last notes die away in it, but a key is HOME's) */
        return sqn.pat;
    }
    if (sq_page(cu.scr) && squ.pat < SQ_NPAT)
        return squ.pat;
    if (lpu.ed && squ.pat < SQ_NPAT)             /* (EDIT, from its bed: the layer's own) */
        return squ.pat;
    /* Custom Edition: stopped, the hands have HOME's sounds: every loop keeps the ones it was recorded with, and
     * PRESETS on HOME changes none of them */
    return (!cu.keys || sqn.go) && (int32_t)(sqn.t - cu.now) > 0 ? sqn.pat : 0xFFu;
}
/* a take is over: the sounds it was played in are the loop's (Custom Edition), HOME's tweak on them too */
static void sq_snd_keep(uint32_t pat, uint32_t trk)
{
    uint32_t part;
    for (part = 0; part < 3u; part++) {
        cf_sref_t *r = &cfps.r[pat % SQ_NPAT][part];
        if (r->own && part == trk)
            r->own = 1;                          /* (LOOP's, lent by HOME till now: lp_lend) */
        if (r->own || (part != trk && !(part == CF_PART_BASS && trk == SQ_CHORDS && cs.bass_on && !sq_lp(pat))))
            continue;
        cfk_build(part, &cfk_rec);
        if (!cfk_own[part] && cfk_rec.edited && cfk_rec.check != cfk_st[part].saved)
            (void)cfk_background_write(part, &cfk_rec, CFS_PLAY_HOW);   /* (HOME keeps it as well) */
        cfps_set(pat, part, &cf_snd[part]);
        cfk_own[part] = (uint8_t)(pat % SQ_NPAT + 1u);
    }
}
static void sq_home_at(uint32_t part, uint32_t *e, uint32_t *pos)   /* HOME's own sound on a part, whatever is on it now */
{
    uint8_t keep = cfk_own[1];
    cfk_own[1] = 0;
    cf_snd_at(part, part == CF_PART_LAYER ? cs.snd_layer : cs.snd[part], e, pos);
    cfk_own[1] = keep;
}
/* every frame a loop (pat) is up: a layer with nothing in it, that nobody gave a sound (own 2), has the chord sound
 * HOME plays, tweaked as it is there. A tweak a frame (one write at a time). The loops left have none of that */
static void lp_lend(uint32_t pat)
{
    static uint32_t since;
    static uint8_t up = 0xFF;
    uint32_t t, e, pos;
    cf_sref_t h;
    cf_snd_t m;
    int st;
    if (pat != up) {
        up = (uint8_t)pat;
        since = cu.now;
        for (t = 0; t < 3u * SQ_NPAT; t++)
            if (t / 3u != pat && cfps.r[t / 3u][t % 3u].own == 2u && !sq_track_has(&sq_st.pat[t / 3u], t % 3u)) {
                memset(&cfps.r[t / 3u][t % 3u], 0, sizeof h);
                cfk_drop(t / 3u + 1u, t % 3u);
            }
    }
    if (st_async_busy() || (cu.now - since < 250u && !sqk.on))   /* (SELECT passing by it: nothing is written) */
        return;
    if (!cfk_own[0] && cfk_edited(0)) {          /* (HOME's tweak in its own store first: the others are made from that, and
                                                  * a knob turned just now is not lost when the layer's sound comes in) */
        cfk_build(0, &cfk_rec);
        if (cfk_rec.check != cfk_st[0].saved) {
            (void)cfk_background_write(0, &cfk_rec, CFS_PLAY_HOW);
            return;
        }
    }
    sq_home_at(CF_PART_CHORD, &e, &pos);
    cf_snd_meta(e, pos, &m);
    cfps_ref_of(&h, &m);
    h.own = 2;
    for (t = 0; t < 3u; t++) {
        cf_sref_t *r = &cfps.r[pat][t];
        uint8_t keep = cfk_own[t];
        if (r->own == 1u || sq_track_has(&sq_st.pat[pat], t) || !memcmp(r, &h, sizeof h))
            continue;
        *r = h;
        cfk_drop(pat + 1u, t);
        if (!cfk_read(0, 0, &m))
            continue;
        cfk_own[t] = (uint8_t)(pat + 1u);
        st = cfk_store_for(t);
        cfk_own[t] = keep == pat + 1u ? 0u : keep;   /* (its sound is taken again, with the tweak) */
        cfk_rec.part = (uint8_t)t;
        cfk_rec.pat1 = (uint8_t)(pat + 1u);
        cfk_rec.check = cfs_fnv(&cfk_rec, (uint32_t)__builtin_offsetof(cfk_rec_t, check));
        if (st >= 3)
            (void)cfk_background_write((uint32_t)st, &cfk_rec, CFS_PLAY_HOW);
        return;
    }
}
static void sq_snd_want(uint32_t pat, uint32_t part, uint32_t *e, uint32_t *pos)   /* part's sound under pat */
{
    if (pat >= SQ_NPAT || !cfps_where(pat, part, e, pos))
        sq_home_at(sq_lp(pat) ? CF_PART_CHORD : part, e, pos);
}
static uint32_t sq_next_pat(void)                /* playing: the pattern that comes in next (0xFF: the same, round) */
{
    uint32_t nx = sqp.next, i, slot;
    if (nx != 0xFFu)
        return nx < SQ_NPAT ? nx : sq_st.song.n ? sq_st.song.pat[(nx - SQ_NPAT) % sq_st.song.n] % SQ_NPAT : 0xFFu;
    if (!sqp.song || !sq_st.song.n)
        return 0xFFu;
    slot = sqp.slot;
    for (i = 0; i < sq_st.song.n; i++) {          /* (as the player goes on: an empty one passed over) */
        slot = (slot + 1u) % sq_st.song.n;
        if (!sq_empty(&sq_st.pat[sq_st.song.pat[slot] % SQ_NPAT]))
            return sq_st.song.pat[slot] % SQ_NPAT;
    }
    return 0xFFu;
}
/* every frame: the parts' sounds as the current pattern wants them; playing, the next one's made ready */
static int sq_snd_tweaked(uint32_t o1, uint32_t part)   /* owner o1 (0 HOME, pattern + 1) keeps a tweak for part */
{
    int st = cfk_find(o1, part);
    return st >= 0 && cfk_st[st].edited;
}
static void sq_snd_poll(void)
{
    static uint8_t was;                          /* (a loop: its volumes, its layer under the keys) */
    uint32_t cur = sq_cur_pat(), nx = sqp.on ? sq_next_pat() : 0xFFu, part, e, pos, ne, np, follow = 0;
    int lp = sq_lp(cur);
    uint8_t now = (uint8_t)(lp ? (cur + 1u) * 4u + sq_live_part() : 0u);
    if (lp || (cu.scr == SCR_SEQ && sq_lp(squ.pat)))
        lp_lend(lp ? cur : squ.pat);
    if (now != was)
        cf_send_config();
    was = now;
    for (part = 0; part < 3u; part++) {
        cf_stage_t *s = &cf_stage[part];
        uint32_t o = cur < SQ_NPAT && cfps.r[cur][part].own ? cur + 1u : 0u;
        int diff;
        if (s->taken) {                          /* (the audio side put one in at the bar line) */
            s->taken = 0;
            cf_snd[part] = s->meta;
            cf_snd_gen[part]++;
            cfk_own[part] = s->own1;             /* (its tweak came with it) */
            cfk_on[part] = s->tw;
            cfk_gen[part] = cf_snd_gen[part];
            cfk_full[part] = 0;
            if (s->tw)
                cu.edited[part] = 1;
            follow |= part < 2u;
        }
        sq_snd_want(cur, part, &e, &pos);
        diff = cf_snd[part].engine != e || cf_snd[part].pos != pos;
        /* another sound, or the same one of another owner (HOME's and a pattern's own, two patterns': their tweaks
         * are theirs) */
        if (sq_snd_force || ((diff || cfk_own[part] != o) && !(s->ready && s->pat == cur))) {
            if (diff || (cfk_edited(part) && (part || cfk_own[0] || !lp || cfps.r[cur][0].own != 2u || cfk_find(o, 0) < 0)))
                cf_pool_load(part, e, pos);      /* (stopped, or it came in without one ready: now; the same sound
                                                  * again without the last owner's tweak. Not LOOP's first layer with HOME's
                                                  * sound and tweak lent: what rings, rings on) */
            cfk_take(part, o);                   /* (its owner's tweak on it; edits from now on go to it) */
#ifdef CF_TRACE
            fprintf(stderr, "%6u sound loaded now: part %u %s%s\n", (unsigned)cf_now_ms, (unsigned)part, cf_snd[part].name,
                    cf_sn.sq_on ? " (playing: none was ready)" : "");
#endif
            follow |= part < 2u;
        }
        if (nx < SQ_NPAT && nx != cur) {
            uint32_t o1 = cfps.r[nx][part].own ? nx + 1u : 0u;
            sq_snd_want(nx, part, &ne, &np);
            if (ne == cf_snd[part].engine && np == cf_snd[part].pos && !cfk_edited(part) && !sq_snd_tweaked(o1, part)) {
                s->ready = 0;                    /* (the same sound, no tweak on either: nothing to change; its owner
                                                  * is taken at the bar line, above) */
            } else if (!(s->ready && s->pat == nx && s->meta.engine == ne && s->meta.pos == np && s->own1 == o1)) {
                uint32_t i;
                int st = cfk_find(o1, part);
                s->ready = 0;
                cf_snd_build(part, ne, np, s);
                s->own1 = (uint8_t)o1;
                s->tw = 0;
                if (st >= 0 && cfk_read((uint32_t)st, part, &s->meta) && cfk_rec.blen == s->blen) {
                    for (i = 0; i < P_COUNT; i++)   /* (its owner's tweak on it, as cfk_take would put it) */
                        if (!param_kept(i))
                            s->p[i] = cfk_rec.p[i];
                    memcpy(s->blob, cfk_rec.blob, s->blen);
                    s->tw = 1;
                }
                s->pat = (uint8_t)nx;
                RING_PUBLISH();
                s->ready = 1;
            }
        } else {
            s->ready = 0;
        }
    }
    sq_snd_force = 0;
    if (follow && cs.env_link)
        cf_env_follow();                         /* (linked: the bass takes the chord sound's envelope) */
}
static void sq_snd_ready(uint32_t pat)           /* PLAY on HOME: its sounds are on before its first note */
{
    uint32_t part, e, pos;
    if (sqp.on)
        return;
    for (part = 0; part < 3u; part++)
        if (cfps_where(pat % SQ_NPAT, part, &e, &pos) && cfk_own[part] != pat % SQ_NPAT + 1u) {
            cf_pool_load(part, e, pos);
            cfk_take(part, pat % SQ_NPAT + 1u);
        }
    sqn.pat = (uint8_t)(pat % SQ_NPAT);
    sqn.go = 1;
    sqn.t = cu.now + 500u;
}
/* HOME's sounds as what they are, and back as places in the row once a SAVE or a delete moved it (the parts may play
 * a pattern's own: HOME's are not theirs) */
static void sq_home_keep(cf_sref_t k[3])
{
    uint32_t part, e, pos;
    cf_snd_t m;
    for (part = 0; part < 3u; part++) {
        sq_home_at(part, &e, &pos);
        cf_snd_meta(e, pos, &m);
        cfps_ref_of(&k[part], &m);
    }
}
static void sq_home_put(const cf_sref_t k[3])
{
    uint32_t part, e, pos, i;
    uint8_t keep = cfk_own[1];
    cfk_own[1] = 0;
    for (part = 0; part < 3u; part++) {
        i = cfps_ref_where(&k[part], &e, &pos) ? cf_snd_index(part, e, pos) : cf_snd_pos(part);   /* (gone: the live one) */
        if (part == CF_PART_LAYER)
            cs.snd_layer = (uint16_t)i;
        else
            cs.snd[part] = (uint16_t)i;
    }
    cfk_own[1] = keep;
}
/* a track's sound turned on a pattern's page (K2 on its row, PRESETS there or in its track): that pattern's own.
 * The choices go round: HOME, then HOME's own sound and the row on from it, so one turn right keeps what HOME plays
 * now for this pattern, and one left from it is HOME again */
static void sq_snd_turn(uint32_t pat, uint32_t part, int d, int fam)
{
    uint32_t lp = (uint32_t)sq_lp(pat), l = lp ? 2u : part == CF_PART_BASS;   /* (a loop's layers: all the sounds) */
    uint32_t n = cf_rows(l), home, row, e, pos, own, at = 1;   /* at: 0 HOME, k the row's (home + k - 1) */
    cf_snd_t mt;
    sq_home_at(lp ? CF_PART_CHORD : part, &e, &pos);
    row = home = cf_row_of(l, e, pos);
    own = cfps_where(pat, part, &e, &pos) && cfps.r[pat % SQ_NPAT][part].own == 1u;
    if (own)
        row = cf_row_of(l, e, pos);
    if (fam) {
        row = cf_row_jump(l, row, d);
    } else if (lp) {                             /* (they have no HOME among their sounds) */
        row = (uint32_t)wrapi((int)row + d, (int)n);
    } else {
        at = (uint32_t)wrapi((int)(own ? (row + n - home) % n + 1u : 0u) + d, (int)n + 1);
        row = (home + at + n - 1u) % n;
    }
    cfk_drop(pat + 1u, part);                    /* (another sound: its tweak goes) */
    cf_row_at(l, row, &e, &pos);
    cf_snd_meta(e, pos, &mt);
    cfps_set(pat, part, at ? &mt : 0);
    if (at)
        ui_snd_list(part, l, row, pat + 1u);
}
static const char *sq_snd_name(uint32_t pat, uint32_t part)   /* its K2 cell: HOME or the sound's name */
{
    static cf_snd_t mt;
    uint32_t e, pos;
    if (!cfps_where(pat, part, &e, &pos))
        return "HOME";
    cf_snd_meta(e, pos, &mt);
    return mt.name;
}

/* power-on, the patterns read in (cf_ui.c cf_ui_init): PLAY on HOME plays what it played before the power-off, the
 * pattern or the song from the block its frame was on (the owner, 2026-10-21: "Как оставил"; stopped, on HOME) */
_Static_assert(SQ_SONG <= 64u && SQ_NPAT <= 64u, "settings: cs.resume holds a block or a pattern");
static void sq_resume(void)
{
    uint32_t r = cs.resume;
    if (!(r & CF_RESUME_ON))
        return;
    if (r & CF_RESUME_SONG) {
        if (!sq_st.song.n)
            return;
        sqk.song = 1;
        squ.slot = (uint8_t)((r & 0x3Fu) < sq_st.song.n ? (r & 0x3Fu) : 0u);
    } else {
        r = (r & 0x3Fu) == SQ_NPAT ? sq_moved : r & 0x3Fu;   /* (it was LOOP's own: where that is now) */
        if (r < SQ_NPAT && sq_has(r))
            sqk.last = (uint8_t)r;
    }
}
static void sq_home_poll(void)                   /* every frame */
{
    uint32_t i;
    if (sqk.last < SQ_NPAT && !sq_has(sqk.last))  /* (cleared or undone since: another) */
        sqk.last = 0xFF;
    for (i = 0; sqk.last == 0xFFu && i < SQ_NPAT; i++)   /* (after a power-on, before any is opened: the first one
                                                  * written, so PLAY on HOME plays a pattern, not the beat alone) */
        if (sq_has(i))
            sqk.last = (uint8_t)i;
    if (sq_page(cu.scr) && squ.pat < SQ_NPAT && sq_has(squ.pat) && !cf_sn.sq_song) {
        sqk.last = squ.pat;                      /* (opened: what PLAY on HOME plays; not as LOOP goes along with the song) */
        sqk.song = 0;
    } else if (cu.scr == SCR_SQ && squ.pat == SQ_SONGPG && sq_st.song.n) {
        sqk.song = 1;                            /* (the song's page: PLAY on HOME plays the song) */
    }
    if (sqk.song && !sq_st.song.n)               /* (its blocks all removed since) */
        sqk.song = 0;
    {                                            /* .. kept with the settings for the next power-on (sq_resume) */
        uint8_t r = sqk.song ? (uint8_t)(CF_RESUME_ON | CF_RESUME_SONG | (squ.slot < sq_st.song.n ? squ.slot : 0u))
                  : sqk.last < SQ_NPAT ? (uint8_t)(CF_RESUME_ON | sqk.last) : 0u;
        if (cs.resume != r)
            cs.resume = r;
    }
    if (sqh_scr != 0xFFu && (cu.pop != POP_MSG || cu.scr != sqh_scr)) {   /* (a hint is said where it is needed: "[SAVE]
                                                  * back" went on over HOME) */
        if (cu.pop == POP_MSG)
            cu.pop = POP_NONE;
        sqh_scr = 0xFF;
    }
    if (cu.scr == SCR_HOME && (cx.flags & SQH_TAKE) && cu.pop == POP_NONE)
        sq_hint_once(SQH_HOME);                  /* (HOME after the first take: how to come back) */
    if (!sqk.on) {
        if (sqk.got && !squ_rec_on()) {          /* (a take over, its last chord's end written: tidied, if so asked) */
            sqk.got = 0;
            if (cx.flags & CX_TIDY)
                lp_take_tidy(squ.rpat, squ.rtrk);
        }
        return;
    }
    if (cf_sn.sq_rec != 0xFFu) {
        sqk.seen = 1;
        if (!cf_sn.sq_cin) {                     /* (its bars: the count-in over) */
            sqk.rolled = 1;
            sqk.nbar = cf_sn.sq_n;
            sqk.t = cf_sn.sq_t;
            sqk.bt = cf_sn.sq_bt;
        }
    } else if (sqk.seen) {                       /* (it ended by itself, its 8 bars up; or REC, PLAY, a panic) */
        if (sqk.rolled && sqk.nbar + 1u >= SQ_BARS)
            sqk.t = sqk.bt;                      /* (the whole 8th bar) */
        sq_home_end(0);
    }
}

/* a track's volume: its part's P_LEVEL, kept in the settings (the bass's is the BASS screen's LEVEL too) */
static uint32_t sq_level_in(uint32_t pat, uint32_t t)
{
    int lp = sq_lp(pat);
    if (lp && !sq_empty(&sq_st.pat[pat]))        /* (a loop's tracks have their own, kept with it) */
        return sq_st.pat[pat].steps[SQ_DRUMS][t & 3u];
    if (lp && t < SQ_DRUMS)
        return cs.level_chord;
    return t == SQ_BASS ? cs.bass_level : t == SQ_LAYER ? cs.level_layer : t == SQ_DRUMS ? cs.level_drums :
           cs.level_chord;
}
static uint32_t sq_level(uint32_t t) { return sq_level_in(sq_cur_pat(), t); }
static void sq_level_set(uint32_t t, int v)
{
    uint8_t x = (uint8_t)clampi(v, 0, 127);
    if (sq_lp(squ.pat)) {
        if (sq_empty(sq_cur()))
            sq_fresh_kept(sq_cur());
        sq_touch();
        sq_cur()->steps[SQ_DRUMS][t & 3u] = x;
    } else if (t == SQ_BASS)
        cs.bass_level = x;
    else if (t == SQ_LAYER)
        cs.level_layer = x;
    else if (t == SQ_DRUMS)
        cs.level_drums = x;
    else
        cs.level_chord = x;
    cf_send_config();
}

static void metro_knob_turn(int k, int d);
static void sq_snd_say(uint32_t pat, uint32_t part, int d, int fam)   /* turned, and shown (a track's part is its number) */
{
    sq_snd_turn(pat, part, d, fam);
    if (cfps_where(pat, part, &(uint32_t){0}, &(uint32_t){0}))
        return;
    cf_message("The sound HOME has");
}
/* PRESETS with a track open: that track's sound (BASS the bass's, LAYER its own, DRUMS the kit), as PRESETS turns
 * the chord sound on HOME (the owner, 2026-10-19: how to change the LAYER's sound was nowhere to be seen there) */
static void sq_presets(int d)
{
    sq_pat_t *p = sq_cur();
    if (lp_click()) {
        metro_knob_turn(1, d);
        return;
    }
    if (squ.trk == SQ_DRUMS) {
        char m[24];
        if (sq_empty(p))
            sq_fresh_kept(p);                    /* (a loop not begun yet: it starts with this kit) */
        sq_kit_turn(p, d);
        str_cpy(m, "Kit: ", sizeof m);
        str_cpy(m + 5, sq_kit_name(p), sizeof m - 5u);   /* (0.6's names are longer: "X Lo-Fi") */
        cf_message(m);
        return;
    }
    sq_snd_say(squ.pat, squ.trk, d, 0);          /* the pattern's own sound (0.5): as K2 on its row */
}

/* the metronome's knobs (LOOP's Click; its TEMPO and TIME SIG on the song's page too) */
static void metro_knob_info(int k, cf_knob_t *o)
{
    switch (k) {
    case 0:
        kfmt(o->name, 12, "LEVEL");
        kint(o->val, (int)cf_click_level(), "%");
        o->bar = (int16_t)(cf_click_level() * 255u / 100u);
        break;
    case 1: kfmt(o->name, 12, "SOUND"); kfmt(o->val, 14, CF_CLICKS[cs.click % CF_NCLICKS].name); break;
    case 2:
        kfmt(o->name, 12, "TEMPO");
        kint(o->val, cs.bpm, " BPM");
        o->dis = cf_sn.ext_clock;                /* (MIDI clock in: the clock's tempo) */
        break;
    default: {
        char b[8];
        kfmt(o->name, 12, "TIME SIG");
        kint(b, cs.beats, 0);
        str_cpy(o->val, b, 14);
        str_cpy(o->val + str_len(o->val), cs.beats == 6 ? "/8" : "/4", 4);
        break;
    }
    }
}
static void metro_knob_turn(int k, int d)
{
    if (k == 0) {
        cs.metro_level = (uint8_t)clampi((int)cf_click_level() + d * 5, 0, 100);
        cu_beat_lv = 0;
    } else if (k == 1) {
        cs.click = (uint8_t)wrapi(cs.click + d, (int)CF_NCLICKS);
        cf_click_sound = cs.click;
        if (!cf_sn.running)                      /* (heard as it is picked) */
            cf_post(CFE_METRO, 2, 0, 0);
    } else if (k == 2) {
        if (!cf_sn.ext_clock)
            cs.bpm = (uint16_t)clampi(cs.bpm + d, 30, 300);
    } else {
        static const uint8_t SIG[] = {2, 3, 4, 5, 6, 7};
        int i;
        for (i = 0; i < 6 && SIG[i] != cs.beats; i++)
            ;
        cs.beats = SIG[clampi((i < 6 ? i : 2) + d, 0, 5)];
    }
    cf_send_metro();
    cf_send_config();                            /* (the tempo: the arpeggiator's too) */
}

static void sq_swing_info(const sq_pat_t *p, cf_knob_t *o)
{
    kfmt(o->name, 12, "SWING");
    if (sq_empty(p))
        kfmt(o->val, 14, "-"), o->dis = 1;
    else if (p->swing)
        kint(o->val, p->swing, "%");
    else
        kfmt(o->val, 14, "Off");
    o->bar = (int16_t)(sq_empty(p) ? -1 : p->swing * 255 / 100);
}
static void sq_knob_info(int k, cf_knob_t *o)
{
    sq_pat_t *p = sq_cur();
    if (cu.scr == SCR_SQ && squ.pat == SQ_SONGPG) {
        switch (k) {
        case 0:
            kfmt(o->name, 12, "PATTERN");
            if (squ.slot < sq_st.song.n) {
                o->val[0] = (char)('A' + sq_st.song.pat[squ.slot]);
                o->val[1] = 0;
            } else {
                kfmt(o->val, 14, "-");
            }
            break;
        case 1:
            kfmt(o->name, 12, "MOVE");
            if (sq_st.song.n) {
                char b[6];
                kint(o->val, squ.slot + 1, 0);
                kint(b, sq_st.song.n, 0);
                str_cpy(o->val + str_len(o->val), "/", 5);   /* ("2/2": every counter N/M, rc6) */
                str_cpy(o->val + str_len(o->val), b, 4);
            } else {
                kfmt(o->val, 14, "-");
            }
            o->dis = sq_st.song.n < 2u;
            break;
        default: metro_knob_info(k, o); break;
        }
        return;
    }
    if (lp_click()) {
        metro_knob_info(k, o);
        return;
    }
    if (sq_rec_knob(k)) {                        /* (nothing in it yet: how its first take begins) */
        static const char *const M[3] = {"Count in", "1st note", "Free"};
        kfmt(o->name, 12, "REC");
        kfmt(o->val, 14, M[sq_rec_mode()]);
        return;
    }
    if (sq_bars_knob(k)) {                       /* (how many bars it has, .. */
        kfmt(o->name, 12, "BARS");
        kint(o->val, sq_empty(p) ? 1 : (int)sq_tbars(p, squ.trk), 0);
        o->dis = sq_empty(p);
        return;
    }
    if (cu.scr == SCR_SEQ && !squ.mix && squ.trk != SQ_DRUMS && k == 2 && sq_lp(squ.pat)) {
        lp_octave_info(o);                       /* .. how high a layer is) */
        return;
    }
    if (cu.scr != SCR_SQED) {                    /* the picked track's: VOLUME, SOUND (RHYTHM), OCTAVE or an older pattern's
                                                  * KEY (SWING), BARS (SEQ held on the Drums: HUMAN); GLO held: all four VOLUMEs */
        uint32_t t = squ.mix ? (uint32_t)k : squ.trk;
        switch (squ.mix ? 0 : k) {
        case 0: {
            uint32_t v = sq_level_in(squ.pat, t);
            kfmt(o->name, 12, squ.mix ? sq_trk_name(t) : "VOLUME");
            kint(o->val, (int)(v * 100u / 127u), "%");
            o->bar = (int16_t)(v * 255u / 127u);
            break;
        }
        case 1:
            if (t == SQ_DRUMS) {                 /* (the kit: PRESETS) */
                lp_beat_info(o);
            } else {
                kfmt(o->name, 12, "SOUND");
                kfmt(o->val, 14, sq_snd_name(squ.pat, t == SQ_LAYER ? CF_PART_LAYER : t == SQ_BASS ? CF_PART_BASS :
                                             CF_PART_CHORD));
            }
            break;
        case 2:
            if (t == SQ_DRUMS) {                 /* (DRUMS have no key: their SWING here, K2 in their editor is
                                                  * the drum's level) */
                sq_swing_info(p, o);
                break;
            }
            kfmt(o->name, 12, "KEY");
            if (sq_empty(p)) {
                kfmt(o->val, 14, "-");
                o->dis = 1;
            } else if (p->follow) {
                kfmt(o->val, 14, "Follows");
            } else {
                char a[4];
                cf_pc_name(p->tonic % 12u, &cu_spell, a);
                kfmt(o->val, 14, a);
                str_cpy(o->val + str_len(o->val), " ", 2);
                str_cpy(o->val + str_len(o->val), CF_SCALES[p->scale % CF_NSCALES].shrt, 8);
            }
            break;
        default:
            kfmt(o->name, 12, "HUMAN");
            kint(o->val, cx.human, "%");
            if (!cx.human)
                kfmt(o->val, 14, cx.flags & CX_TIDY ? "Tidy" : "Off");
            o->bar = (int16_t)(cx.human * 255 / 100);
            break;
        }
        return;
    }
    switch (k) {
    case 0:
        if (squ.trk == SQ_DRUMS) {               /* the drum picked: its kit (PRESETS: the whole kit) */
            kfmt(o->name, 12, sq_lane_label(squ.lane));
            kfmt(o->val, 14, SQ_KITS[p->dkit[squ.lane % SQ_NLANE] % SQ_NKIT].name);
        } else {
            int i = sq_at(p, squ.trk, squ.bar, squ.step);
            uint32_t n = i >= 0 ? sq_len_steps(p, &p->ev[i]) : squ.len;
            kfmt(o->name, 12, "LENGTH");
            kint(o->val, (int)n, n > 9u ? " st." : n > 1u ? " steps" : " step");   /* (on one line) */
        }
        break;
    case 1:
        if (squ.trk == SQ_DRUMS) {               /* (the drum picked: its level, by its kit on K1; SWING is on the
                                                  * SEQUENCER's DRUMS row) */
            uint32_t v = p->dlev[squ.lane % SQ_NLANE];
            kfmt(o->name, 12, "LEVEL");
            if (v > 100u)
                v = 100u;
            if (v)
                kint(o->val, (int)v, "%");
            else
                kfmt(o->val, 14, "Off");
            o->bar = (int16_t)(v * 255u / 100u);
        } else {
            o->dis = squ.nofr || sq_at(p, squ.trk, squ.bar, squ.step) < 0;
            kfmt(o->name, 12, "MOVE");
            kfmt(o->val, 14, o->dis ? "-" : "< >");
        }
        break;
    case 2:                                      /* (as on LOOP: the Drums' SWING, a layer's OCTAVE, here the frame's alone) */
        if (squ.trk == SQ_DRUMS) {
            sq_swing_info(p, o);
        } else {
            int i = squ.nofr ? -1 : sq_at(p, squ.trk, squ.bar, squ.step);
            lp_oct_say(o, i >= 0 ? lp_low_ev(&p->ev[i]) : 0xFFu);
        }
        break;
    default: kfmt(o->name, 12, "BARS"); kint(o->val, (int)sq_tbars(p, squ.trk), 0); break;   /* (the track's own) */
    }
}

static void sq_knob_turn(int k, int d)
{
    sq_pat_t *p = sq_cur();
    if (cu.scr == SCR_SQED || (squ.pat == SQ_SONGPG && k < 2))
        sq_touch();
    if (cu.scr == SCR_SQ && squ.pat == SQ_SONGPG) {
        if (k == 0 && squ.slot < sq_st.song.n) {   /* K1: the pattern in the frame */
            sq_st.song.pat[squ.slot] = (uint8_t)wrapi(sq_st.song.pat[squ.slot] + d, SQ_NSEQ);
        } else if (k == 1 && sq_st.song.n > 1u) {   /* K2: the frame's pattern moves along, the frame with it */
            int to = clampi(squ.slot + d, 0, sq_st.song.n - 1);
            uint8_t v = sq_st.song.pat[squ.slot];
            while (squ.slot != to) {
                int nx = squ.slot + (to > squ.slot ? 1 : -1);
                sq_st.song.pat[squ.slot] = sq_st.song.pat[nx];
                squ.slot = (uint8_t)nx;
            }
            sq_st.song.pat[squ.slot] = v;
        } else if (k >= 2) {
            metro_knob_turn(k, d);
        }
        return;
    }
    if (squ.glo_down && cu.scr == SCR_SEQ) {
        squ.mix = 1;
        sq_level_set((uint32_t)k, (int)sq_level_in(squ.pat, (uint32_t)k) + d * 2);
        return;
    }
    if (lp_click()) {
        metro_knob_turn(k, d);
        return;
    }
    if (sq_rec_knob(k)) {
        sq_rec_mode_turn(d);
        return;
    }
    if (sq_bars_knob(k)) {
        if (!sq_empty(p) && !sq_busy()) {
            sq_touch();
            sq_set_bars(p, squ.trk, (uint32_t)clampi((int)sq_tbars(p, squ.trk) + d, 1, SQ_BARS));
            sq_clamp();
        }
        return;
    }
    if (cu.scr == SCR_SEQ && squ.trk != SQ_DRUMS && k == 2 && sq_lp(squ.pat)) {
        lp_octave(d);
        return;
    }
    if (cu.scr != SCR_SQED) {
        uint32_t t = squ.trk;
        if (k == 0) {
            sq_level_set(t, (int)sq_level_in(squ.pat, t) + d * 2);
        } else if (k == 1) {
            if (t == SQ_DRUMS) {
                lp_beat_turn(d);
            } else {                             /* the pattern's own sound (0.5), HOME first */
                sq_snd_turn(squ.pat, t == SQ_LAYER ? CF_PART_LAYER : t == SQ_BASS ? CF_PART_BASS : CF_PART_CHORD, d, 0);
            }
        } else if (k == 2 && t == SQ_DRUMS) {    /* DRUMS: SWING, 5 % a detent */
            if (!sq_empty(p)) {
                sq_touch();
                p->swing = (uint8_t)clampi(p->swing + d * 5, 0, 100);
            }
        } else if (k == 3) {                     /* playback a little uneven, every loop's (cf_seqp.c sqp_late); its
                                                  * opposite at the left end: every take is tidied as it ends */
            if (cx.flags & CX_TIDY || (!cx.human && d < 0))
                cx.flags = (uint8_t)(d < 0 ? cx.flags | CX_TIDY : cx.flags & ~CX_TIDY);
            else
                cx.human = (uint8_t)clampi(cx.human + d * 5, 0, 100);
            cf_send_config();
        } else if ((d > 0) != (p->follow != 0)) {   /* KEY: to the right it follows HOME's, to the left it stays */
            sq_follow_toggle();
        }
        return;
    }
    if (k == 0) {
        if (squ.trk == SQ_DRUMS) {
            sq_drum_kit_turn(p, d);
        } else {
            int i = sq_at(p, squ.trk, squ.bar, squ.step);
            if (i >= 0) {                        /* the step under the cursor, and the next ones written (in whole
                                                  * steps of the grid; up to the next step) */
                sq_ev_t *e = &p->ev[i];
                int n = clampi((int)sq_len_steps(p, e) + d, 1, 255), r = (int)sq_room(p, e);
                int su = (int)(SQ_U / sq_steps(p, e->trk, e->bar));   /* (its bar's steps) */
                e->len = (uint16_t)(n * su < r ? n * su : r);
                squ.len = (uint8_t)sq_len_steps(p, e);
            } else {
                squ.len = (uint8_t)clampi(squ.len + d, 1, SQ_ST(p));
            }
        }
    } else if (k == 1 && squ.trk == SQ_DRUMS) {  /* the drum's level */
        sq_drum_level_turn(p, d);
    } else if (k == 2 && squ.trk == SQ_DRUMS) {
        p->swing = (uint8_t)clampi(p->swing + d * 5, 0, 100);
    } else if (k < 3) {                          /* MOVE, OCTAVE: what is in the frame (an empty one: the keys' octave) */
        int i = squ.nofr ? -1 : sq_at(p, squ.trk, squ.bar, squ.step);
        if (i >= 0 && k == 1) {
            lp_ev_move(p, (uint32_t)i, d);
        } else if (i >= 0) {
            lp_ev_octave(&p->ev[i], d < 0 ? -1 : 1, p->follow && p->ev[i].rootkey < CF_NKEYS);
            sq_hear_frame(0);
        } else if (k == 2) {
            cs.chord.octave = (int8_t)clampi(cs.chord.octave + d, -3, 3);
            cf_send_config();
        }
    } else {
        if (d > 0 && sq_ts(p, squ.trk) + sq_tbars(p, squ.trk) >= SQ_BARS)   /* (an older pattern's bars began further down) */
            sq_set_start(p, squ.trk, (int)sq_ts(p, squ.trk) - 1);
        sq_set_bars(p, squ.trk, (uint32_t)clampi((int)sq_tbars(p, squ.trk) + d, 1, SQ_BARS));
    }
    sq_clamp();
}

/* a take from LOOP under way: its loop and its layer stay till it ends */
static int sq_busy(void)
{
    if (sqk.on)
        cf_message("First [REC]: end the take");
    return sqk.on;
}
/* SELECT: one row, the loops A..J and the song, with an end on both sides (SEQ held: the bar of the steps) */
static void sq_algo(int d)
{
    int copy = squ.oct_down && squ.pat < SQ_NPAT;
    if (sq_busy())
        return;
    if (squ.stp) {
        if (!sq_empty(sq_cur()))
            squ.bar = (uint8_t)sq_own_bar(sq_cur(), squ.bar, d);
        return;
    }
    if (copy && !squ.ocpy) {                     /* OCT+ held, SELECT turned (0.7): where the pattern goes (sq_oct_poll
                                                  * copies it) */
        squ.ocpy = 1;
        squ.ofrom = squ.pat;
    }
    if (squ.sel_down && !squ.cpy)                /* (another pattern while SEL is held: no track cleared, as SELECT) */
        squ.sel_down = 0;
    {
        int to = clampi(squ.pat + d, 0, (int)SQ_NSEQ - copy);
        if (to == squ.pat)
            return;
        squ.pat = (uint8_t)to;
    }
    if ((cu.scr == SCR_SQ) != (squ.pat == SQ_SONGPG))
        ui_open(squ.pat == SQ_SONGPG ? SCR_SQ : SCR_SEQ);
    cv_turned(d);
    if (copy)
        return;
    cf_send_config();                            /* (the keys: the row's sound, the song's page the chords') */
    if (!cf_sn.sq_on || cf_sn.sq_rec != 0xFFu)
        return;
    /* playing: the page shown takes over at the next bar line, the song from its start (the owner, 2026-10-20: the song's
     * page left the pattern playing), an empty pattern too. An empty song: nothing */
    if (squ.pat != SQ_SONGPG)
        cf_post(CFE_SEQ, 3, squ.pat, 0);
    else if (sq_st.song.n)
        cf_post(CFE_SEQ, 3, SQ_NPAT, 0);
}
/* a track of the pattern shown cleared whole (SEL held 1 s on the SEQUENCER: sq_sel_poll; a sweep of SEL held and
 * SELECT turned, as in a track, made no sense over four rows: the first detent took two tracks, the owner,
 * 2026-10-19) */
static void sq_erase_track(uint32_t t)
{
    sq_pat_t *p = sq_cur();
    uint32_t i, l, b;
    if (sq_empty(p))
        return;
    if (t == SQ_DRUMS) {
        for (l = 0; l < SQ_NLANE; l++)
            for (b = 0; b < SQ_BARS; b++)
                p->hit[l][b] = 0;
    } else {
        for (i = 0; i < p->nev;)
            if (p->ev[i].trk == t)
                sq_del(p, i);
            else
                i++;
    }
    sq_touch();
    if (!p->nev && !sq_drums(p) && !sq_loopy(p))   /* (an older pattern, its last track gone: a loop from here on) */
        sq_new(p);
}
/* ALGORITHM there: the track, round, the Click after them (the song: the place) */
static void sq_pick(int d)
{
    int at;
    if (squ.pat == SQ_SONGPG) {
        squ.slot = (uint8_t)(sq_st.song.n ? wrapi(squ.slot + d, sq_st.song.n) : 0);
        return;
    }
    if (sqk.on && !sqk.free && (sqk.rolled || sqk.live)) {   /* (a take: it goes on in the next track, what it has got stays) */
        sq_rec_poll();
        if (sqk.on == 2u || sqk.got) {
            sqk.from = SCR_SEQ;
            sq_home_end(!sqk.got);
            cu.pop = POP_NONE;
            sq_take(sqk.pat, (uint32_t)wrapi(sqk.trk + d, SQ_NTRK));
            return;
        }
    }
    if (sq_busy())
        return;
    if (squ.sel_down && !squ.cpy)                /* (the frame moved while SEL is held: no track cleared) */
        squ.sel_down = 0;
    at = wrapi((lpu.click ? (int)SQ_NTRK : squ.trk) + d, (int)SQ_NTRK + 1 - squ.stp);
    lpu.click = at == (int)SQ_NTRK;
    if (!lpu.click)
        squ.trk = (uint8_t)at;
    if (squ.stp)
        sq_stp_open();                           /* (its own bars) */
    cf_send_config();                            /* (the keys: the row's sound) */
}

/* the key caps: as pads the drums' pictures, on both rows; in the DRUMS editor the upper row the drums, the lower the bar's
 * steps; the song's the patterns A..J (the one in the frame lit, an empty one dark), the lower row nothing */
static int sq_keycap(int key, cf_keycap_t *o)    /* returns 1: the cap is the sequencer's */
{
    sq_pat_t *p = sq_cur();
    int upper = cf_key_is_upper(key), down = (cu.keys >> key) & 1u, song = cu.scr == SCR_SQ && squ.pat == SQ_SONGPG;
    uint32_t i = sq_row(key), h;
    if (upper && (sq_pads() || (cu.scr == SCR_SQED && squ.trk == SQ_DRUMS))) {
        o->btn = 1;
        o->icon = (uint8_t)(1u + sq_lane_pic(i, p->dkit[i]));
        o->style = down ? KC_DOWN : i == squ.lane ? KC_ON : sq_struck(i) ? KC_SOUNDING : KC_BTN;
        return 1;
    }
    if (!song && !sq_pads() && !squ.stp && (cu.scr != SCR_SQED || squ.trk != SQ_DRUMS))
        return 0;
    o->style = KC_OFF;
    if (upper && !song)                          /* (SEQ held: they wait) */
        return 1;
    if (song) {
        if (upper && i < SQ_NSEQ) {
            o->top[0] = (char)('A' + i);
            o->top[1] = 0;
            o->btn = 1;
            o->style = down ? KC_DOWN : sq_st.song.n && sq_st.song.pat[squ.slot] == i ? KC_ON : sq_has(i) ? KC_BTN : KC_OFF;
        }
    } else if (i < sq_dsteps()) {
        uint32_t st = sq_dsteps(), any;
        int beat = (i * cs.beats) % st == 0;   /* a beat's step: the beat's number; the others a dot (as a
                                                       * drum machine's 1 . . . 2 . . .; 16 numbers ran together); an accent
                                                       * its sign */
        h = squ.trk == SQ_DRUMS || drn_pads() ? sq_step_hits(p, squ.lane, sq_steps_bar(), &any) : sq_bar_mask(p, squ.trk, squ.bar, &any);
        if (h & SQ_ACC(i))
            kfmt(o->top, 8, ">");
        else if (beat)
            kint(o->top, (int)(i * cs.beats / st) + 1, 0);
        else
            kfmt(o->top, 8, ".");
        o->style = down ? KC_DOWN : h & SQ_HIT(i) ? KC_ON : any & SQ_HIT(i) || sq_steps_at(p) == (int)i ? KC_SOUNDING : beat ? KC_ROOT : KC_OFF;   /* (in some of its bars; or the
                                                       * running light) */
    }
    return 1;
}

/* GLO on these screens: the help, as the top bar's hint says (the owner tapped GLO there and got GLOBAL, 2026-10-18).
 * A tap shows it and the next tap hides it; held, it shows while GLO is down. GLOBAL: from any other screen */
static void sq_glo_poll(void)
{
    int held;
    if (!squ.glo_down)
        return;
    held = (fm1_in.buttons >> panel.btn[B_GLO]) & 1u;
    if (held) {
        if (cu.now - squ.glo_down < 350u)
            return;
        if (cu.scr == SCR_SEQ)
            squ.mix = 1;                         /* (the four knobs: the tracks' volumes) */
        else
            squ.help_hold = 1;
        return;
    }
    if (!squ.help_hold && !squ.mix)
        cf_help(&squ.help);
    squ.help_hold = squ.mix = 0;
    squ.glo_down = 0;
}
