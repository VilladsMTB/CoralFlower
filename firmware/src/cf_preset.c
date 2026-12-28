/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: presets. SAVE on HOME, or on the DRONE, opens a window sill with sixteen pots, one over each
 * lower key. A key tapped takes its preset; held, it keeps everything there as it is now: the sounds with their edits,
 * how the keys play them, the effects, ALGORITHM's four, the arpeggiator, the theme, and the drone if it rings. The tempo
 * and the loops stay out of it, so presets can change while they play. SAVE held and a key tapped: taken without a sound,
 * and back to playing as SAVE comes up.
 *
 * They are kept where nothing else is (storage.c OBJ_CFPRE0 ..), two an object, each object an A/B pair as the others.
 * Included in cf_ui.c after cf_drone.c; the picture is cf_presetv.c's. */

#define PRE_N 16u
#define PRE_MAGIC 0x31504643u                    /* "CFP1" */
#define PRE_HOLD_MS 700u
#define PRE_HEAR_MS 700u
#define PRE_PAGE 3u                              /* SAVE's page after the three sounds' */
enum { PRE_KEY_STAYS = 1, PRE_FX_STAYS = 2, PRE_LOOK_COMES = 4 };   /* cx.how: what comes along with one */

typedef struct {
    uint32_t magic;                              /* PRE_MAGIC, else there is none */
    cf_set_t s;                                  /* of the settings what pre_part takes, cx in the spare bytes */
    cfk_rec_t snd[2];                            /* the chords' sound and the bass's, as they are */
    uint8_t arp_on, rings, rsv[2];               /* rings: the drone does, */
    uint8_t drone[32];                           /* .. as this (cf_drone.c drk_rec_t) */
    uint32_t check;                              /* FNV-1a of what is before it */
} pre_rec_t;
typedef struct { pre_rec_t r[2]; } pre_pair_t;
_Static_assert(sizeof(pre_pair_t) <= ST_PAYLOAD_MAX, "two presets an object");

typedef struct {                                 /* what the picture shows of one */
    uint8_t on, keys, quant, tonic, scale, arp, rings, kind, hue;
    char name[13];
} pre_ix_t;
static struct {
    pre_rec_t was;                               /* what `back` gives back */
    pre_ix_t ix[PRE_N];
    uint32_t mine;                               /* keys pressed here: letting go of them is no note's end */
    uint32_t t, act, looked, heard, sum;         /* when: the key went down; something was taken or kept; .. */
    uint8_t read;                                /* ix is what is in flash */
    uint8_t key, fired, at;                      /* the key held + 1, its hold done; the pot last touched */
    uint8_t back;                                /* 1: `was` is how it all was before the last one taken, 2: what pot `at` had */
    uint8_t prev;                                /* .. and cx.preset then */
    uint8_t save, used, from;                    /* SAVE down since: 1 it opened the page, 2 on it; a pot used since; from where */
    uint8_t changed, help;                       /* it is not as kept any more */
    uint8_t rang;                                /* one of them began the drone */
    uint8_t hear;                                /* the key + 1 that plays the one just taken */
} pre __attribute__((section(".ble_bss"), aligned(4)));

static uint8_t *crb_lend(uint32_t n);            /* (cf_backup.c: its room, 0 while a backup is being put back) */
static void ui_say(const char *a, const char *b);
static void cf_led(uint8_t *m, uint32_t id, int on);
static uint8_t sel_first(void);
static void cf_glide_keep(int put);

static int pre_page(void) { return cu.scr == SCR_SAVE && cu.page[SCR_SAVE] == PRE_PAGE; }
static int pre_slot(int key)                     /* the pot over a key; -1: an upper one */
{
    return key < 0 || key >= CF_NKEYS || cf_key_is_upper(key) ? -1 : (int)sq_row(key);
}

/* ------------------------------------------------------------ what one holds --- */
static void pre_part(cf_set_t *d, const cf_set_t *s)   /* the settings that are a preset's, s's into d */
{
    d->chord = s->chord;
    d->glide_always = s->glide_always;
    d->vel = s->vel;
    d->bass_on = s->bass_on;
    d->octaver = s->octaver;
    d->bass_oct = s->bass_oct;
    d->bass_level = s->bass_level;
    d->level_chord = s->level_chord;
    d->env_link = s->env_link;
    d->retrig = s->retrig;
    d->accent = s->accent;
    d->backdrop = s->backdrop;
    d->fx = s->fx;
    d->arp = s->arp;
}
static uint32_t pre_sum(const pre_rec_t *r) { return cfs_fnv(r, (uint32_t)__builtin_offsetof(pre_rec_t, rings)); }
static uint32_t pre_check(const pre_rec_t *r) { return cfs_fnv(r, (uint32_t)__builtin_offsetof(pre_rec_t, check)); }
static int pre_ok(const pre_rec_t *r) { return r->magic == PRE_MAGIC && r->check == pre_check(r); }
static int pre_pair_ok(const pre_pair_t *p)      /* (a backup's: each a preset or nothing) */
{
    return (!p->r[0].magic || pre_ok(&p->r[0])) && (!p->r[1].magic || pre_ok(&p->r[1]));
}
/* the part whose sound is a preset's: what the keys play. Over LOOP's own loop that is a layer, and the bass is no part of it */
static uint32_t pre_at(void) { return sq_free() ? sq_live_part() : 0u; }
static void pre_build(pre_rec_t *r)              /* everything as it is now */
{
    cf_own_t o = cx;
    uint32_t part;
    memset(r, 0, sizeof *r);
    r->magic = PRE_MAGIC;
    pre_part(&r->s, &cs);
    cx_hands_put(&o, drn_hands());
    o.flags &= CX_SUS;
    o.human = o.garden = o.night = o.preset = o.how = 0;
    cfs_own_put(&r->s, &o);
    for (part = 0; part < 2u - (uint32_t)sq_free(); part++) {
        cfk_sound(part ? part : pre_at(), &r->snd[part]);
        r->snd[part].edited = (uint8_t)cfk_edited(part ? part : pre_at());
    }
    if (part == 1u) {                            /* (over the loop: HOME's bass, by its name) */
        cfk_rec_t *q = &r->snd[1];
        cf_snd_t m;
        uint32_t e, pos;
        sq_home_at(1, &e, &pos);
        cf_snd_meta(e, pos, &m);
        q->engine = m.engine;
        q->kind = m.kind;
        q->fk = m.fk;
        q->slot = m.slot;
        str_cpy(q->name, m.name, sizeof q->name);
    }
    r->arp_on = cu.arp_on;
    r->rings = dru.on;
    drn_keep();
    memcpy(r->drone, drk.a, sizeof drk.a);
    memcpy(r->drone + sizeof drk.a, drk.b, sizeof drk.b);
    r->check = pre_check(r);
}
/* six to begin with: they stand where nothing was ever kept. The chord buttons stay the player's own */
#define PRE_READY 6u
#define PRE_GARDEN 0x80u
static const struct {
    char snd[13], bass[12];
    uint8_t fm;                                  /* 1: the sound is an FM one, 2: the bass is */
    uint8_t tonic, scale, keys, level;           /* keys: 0 chords, 1 Keys, | SUSTAIN << 1 */
    uint8_t arp, rate, oct;                      /* the mode + 1, or a garden phrase; 0: off */
    uint8_t on, rev[3], dly[3], cho;             /* the effects that are on, three of them as they are set */
    int8_t amt[CFX_H_N];                         /* BLOOM, TIDE, ECHO, EMBER, BREATH */
    uint8_t scene;                               /* the drone's + 1; 0: it is silent */
} PRE_ONE[PRE_READY] = {
#define FXR (1u << CFX_REVERB)
#define FXD (1u << CFX_DELAY)
#define FXC (1u << CFX_CHORUS)
    {"WARM PAD", "DEEP SUB", 0, 0, CF_SC_MAJOR, 0, 114, 0, 0, 0, FXR | FXC, {1, 74, 34}, {40, 35, 8}, 50, {2, 5, 0, 0, 6}, 0},
    {"FELT PIANO", "WOOD BASS", 0, 5, CF_SC_MAJOR, 3, 120, 0, 0, 0, FXR | FXC, {2, 46, 16}, {40, 35, 8}, 46, {0, 3, 0, 2, 0}, 0},
    {"HARP", "DEEP SUB", 1, 9, CF_SC_MINOR, 0, 118, PRE_GARDEN | GARDEN_TIDE, 4, 2, FXR | FXD, {1, 70, 30}, {60, 40, 14}, 40, {2, 0, 5, 0, 0}, 0},
    {"SLOW STRINGS", "DEEP SUB", 0, 2, CF_SC_DORIAN, 0, 114, 0, 0, 0, FXR, {1, 82, 40}, {40, 35, 8}, 40, {0, 4, 0, 0, 5}, 1},
    {"VINYL KEYS", "RUBBER BASS", 0, 5, CF_SC_MAJOR, 0, 114, 0, 0, 0, FXR | FXC, {0, 40, 14}, {40, 35, 8}, 60, {-3, 6, 0, 5, 0}, 0},
    {"GLOW PLUCK", "ACID BASS", 0, 9, CF_SC_MINOR, 0, 112, 1, 6, 2, FXR | FXD, {2, 50, 18}, {60, 45, 16}, 40, {3, 0, 4, 0, 0}, 0},
#undef FXR
#undef FXD
#undef FXC
};
static void pre_ready(uint32_t i, pre_rec_t *r)  /* the i-th of them; what it does not say is as it is now */
{
    cf_set_t d, *s = &r->s;
    cf_own_t o;
    uint32_t part, k, e;
    cs_defaults(&d);
    pre_build(r);
    cfs_own_get(s, &o);
    s->chord.quantize = d.chord.quantize;
    s->chord.octave = 0;
    s->chord.tonic = PRE_ONE[i].tonic;
    s->chord.scale = PRE_ONE[i].scale;
    s->chord.keys = PRE_ONE[i].keys;
    s->level_chord = PRE_ONE[i].level;
    s->fx = d.fx;
    s->fx.on = PRE_ONE[i].on;
    memcpy(s->fx.v[CFX_REVERB], PRE_ONE[i].rev, 3);
    memcpy(s->fx.v[CFX_DELAY], PRE_ONE[i].dly, 3);
    s->fx.v[CFX_CHORUS][2] = PRE_ONE[i].cho;
    cx_hands_put(&o, PRE_ONE[i].amt);
    o.glide = 0;
    s->arp = d.arp;
    r->arp_on = PRE_ONE[i].arp != 0;
    if (r->arp_on) {
        s->arp.mode = PRE_ONE[i].arp & PRE_GARDEN ? CF_ARP_GARDEN : (uint8_t)(PRE_ONE[i].arp - 1u);
        o.arp_style = PRE_ONE[i].arp & PRE_GARDEN ? PRE_ONE[i].arp & 0x7Fu : o.arp_style;
        s->arp.rate = PRE_ONE[i].rate;
        s->arp.oct = PRE_ONE[i].oct;
    }
    cfs_own_put(s, &o);
    for (part = 0; part < 2u; part++) {          /* (which sounds, without their parameters: np 0) */
        cfk_rec_t *q = &r->snd[part];
        const char *name = part ? PRE_ONE[i].bass : PRE_ONE[i].snd;
        e = PRE_ONE[i].fm >> part & 1u ? ENGI_FM6 : ENGI_VA;
        for (k = 0; k + 1u < ENGINES[e]->npresets && !cb_streq(ENGINES[e]->presets[k].name, name); k++)
            ;
        memset(q, 0, sizeof *q);
        q->engine = (uint8_t)e;
        q->kind = PK_FACTORY;
        q->fk = (uint8_t)k;
        str_cpy(q->name, name, sizeof q->name);
    }
    r->rings = PRE_ONE[i].scene != 0;
    if (r->rings)
        drn_give(r->drone, PRE_ONE[i].scene - 1u);
    r->check = pre_check(r);
}
static void pre_sound(uint32_t part, const cfk_rec_t *r)
{
    const track_t *t = &trk[part];
    cf_snd_t m;
    cf_sref_t ref;
    uint32_t e, pos, i;
    int other = r->edited;
    memset(&m, 0, sizeof m);
    m.engine = r->engine;
    m.kind = r->kind;
    m.fk = r->fk;
    m.slot = r->slot;
    memcpy(m.name, r->name, sizeof m.name);
    cfps_ref_of(&ref, &m);
    if (!cfps_ref_where(&ref, &e, &pos)) {       /* (one of the user's own that is gone: its engine's first, made into it) */
        e = r->engine % NENGINES;
        pos = 0;
        other = 1;
    }
    cf_pool_load(part, e, pos);
    ui_snd_heard(part);
    cf_glide_keep(0);
    if (part && cs.env_link && !sq_free())       /* (linked, the bass has the chords' envelope: no edit of it either) */
        cf_env_follow();
    for (i = 0; i < r->np; i++)
        other |= !param_kept(i) && t->p[i] != r->p[i];
    if (other && r->np) {
        cfk_put(part, r);
        cf_edited(part);
        cf_glide_keep(1);
    }
}
static void pre_apply(const pre_rec_t *r)
{
    cf_set_t s = r->s;
    cf_own_t o;
    uint8_t look = cs.accent;
    cfs_own_get(&s, &o);
    if (cx.how & PRE_KEY_STAYS) {
        s.chord.quantize = cs.chord.quantize;
        s.chord.tonic = cs.chord.tonic;
        s.chord.scale = cs.chord.scale;
    }
    if (cx.how & PRE_FX_STAYS)
        s.fx = cs.fx;
    else
        cx_hands_get(&o, cfx_amt);
    if (!(cx.how & PRE_LOOK_COMES)) {
        s.accent = cs.accent;
        s.backdrop = cs.backdrop;
    }
    pre_part(&cs, &s);
    cfs_sanitize(&cs);
    cx.arp_style = o.arp_style;
    cx.arp_change = o.arp_change;
    cx.arp_seed = o.arp_seed;
    cx.glide = o.glide;
    cx.flags = (uint8_t)((cx.flags & ~CX_SUS) | (o.flags & CX_SUS));
    cu.arp_on = r->arp_on;
    cu.sel_btn = cs.chord.algo >= CF_ALG_SIDE ? 0u : sel_first();
    pre_sound(pre_at(), &r->snd[0]);
    if (!sq_free())
        pre_sound(CF_PART_BASS, &r->snd[1]);
    if (r->rings) {                              /* (the key stays: it rings in that) */
        pre.rang = pre.rang || !dru.on;
        drn_take(r->drone, 1, wrapi(cs.chord.tonic - r->s.chord.tonic + 5, 12) - 5);
    } else if (pre.rang)                         /* (a preset began it, this one has none; one's own rings on) */
        drn_quit();
    else if (dru.live)                           /* (AUTO goes on, round the new places) */
        memcpy(dru.mhand, cfx_amt, sizeof dru.mhand);
    if (cs.accent != look)
        cf_palette_build();
    cu_spell_update();
    cf_send_config();
}

/* ---------------------------------------------------------------- the flash --- */
static void pre_note(uint32_t i, const pre_rec_t *r)   /* pot i holds r */
{
    pre_ix_t *x = &pre.ix[i];
    uint32_t k, h = 7;
    memset(x, 0, sizeof *x);
    if (!pre_ok(r))
        return;
    x->on = 1;
    x->keys = r->s.chord.keys & 1u;
    x->quant = r->s.chord.quantize;
    x->tonic = r->s.chord.tonic % 12u;
    x->scale = r->s.chord.scale % CF_NSCALES;
    x->arp = r->arp_on;
    x->rings = r->rings;
    str_cpy(x->name, r->snd[0].name, sizeof x->name);
    for (k = 0; x->name[k]; k++)
        h = h * 33u + (uint8_t)x->name[k];
    h += (uint32_t)x->tonic * 5u + x->keys;
    x->kind = (uint8_t)(h >> 4 & 3u);
    x->hue = (uint8_t)(h % 12u);
}
static pre_pair_t *pre_pair(uint32_t i)          /* the two pot i is one of, as kept; 0: not now */
{
    pre_pair_t *p;
    uint32_t k;
    st_async_drain();                            /* (the last one kept may still be on its way out of the same room) */
    p = (pre_pair_t *)crb_lend(sizeof *p);
    if (!p)
        cf_message("Not while a backup\nis being put back");
    else if (cr_safe || st_load(OBJ_CFPRE0 + i / 2u, p, sizeof *p) != (int)sizeof *p) {
        memset(p, 0, sizeof *p);                 /* (nothing kept in either yet) */
        for (k = i & ~1u; k <= (i | 1u) && k < PRE_READY; k++)
            pre_ready(k, &p->r[k & 1u]);
    }
    return p;
}
static void pre_read(void)
{
    uint32_t i;
    for (i = 0; i < PRE_N; i++) {
        const pre_pair_t *p = i & 1u ? (const pre_pair_t *)crb_lend(sizeof *p) : pre_pair(i);
        if (!p)
            return;
        pre_note(i, &p->r[i & 1u]);
        if (i + 1u == cx.preset && p->r[i & 1u].snd[0].np)
            pre.sum = pre_sum(&p->r[i & 1u]);
    }
    pre.read = 1;
    if (cx.preset && !pre.ix[(cx.preset - 1u) % PRE_N].on)
        cx.preset = 0;
}
static void pre_wrote(int rc)
{
    if (rc >= 0)
        return;
    pre.read = 0;                                /* (what is there is looked up again) */
    cf_message("It could not be kept:\ntry once more");
}
static void pre_swap(uint32_t i, pre_pair_t *p)  /* pot i's and `was` change places, and which was the last one taken */
{
    uint32_t *a = (uint32_t *)&p->r[i & 1u], *b = (uint32_t *)&pre.was, k, t;
    for (k = 0; k < sizeof pre.was / 4u; k++) {
        t = a[k];
        a[k] = b[k];
        b[k] = t;
    }
    t = cx.preset;
    cx.preset = pre.prev;
    pre.prev = (uint8_t)t;
    if (cx.preset == i + 1u)
        pre.sum = pre_sum(&p->r[i & 1u]);
    else if (cx.preset != t)
        pre.sum = 0;
    pre.back = 2;
    pre.act = cu.now;
    pre_note(i, &p->r[i & 1u]);
    if (cr_safe || st_async_put_ref(OBJ_CFPRE0 + i / 2u, p, sizeof *p, 0, pre_wrote) < 0)
        pre_wrote(-1);
}

/* ---------------------------------------------------------------- the hands --- */
static void pre_hear(int on)                     /* nothing else sounds: the one just taken says what it is, a moment */
{
    int again = pre.hear, k = 5;
    if (again)
        cf_post(CFE_KEY, pre.hear - 1u, 0, 0);
    pre.hear = 0;
    if (!on || pre.save || dru.on || cf_sn.running || cf_sn.out.hold || (cu.arp_on && cs.arp.latch) ||
        (!again && cf_sn.out.sounding))
        return;
    while (k < CF_NKEYS && (cf_key_is_upper(k) || cf_key_root_note(&cfc_shadow, k) % 12 != cs.chord.tonic))
        k++;
    if (k >= CF_NKEYS)
        return;
    cf_post(CFE_KEY, (uint32_t)k, 0, 1);
    pre.hear = (uint8_t)(k + 1);
    pre.heard = cu.now;
}
static int pre_differs(void)                     /* from what was taken or kept last (it costs a tenth of a ms) */
{
    pre_rec_t *r = (pre_rec_t *)crb_lend(sizeof *r);
    if (!r || !pre.sum)
        return 0;
    pre_build(r);
    return pre_sum(r) != pre.sum;
}
static void pre_take(uint32_t i)                 /* pot i's, now */
{
    pre_pair_t *p = pre_pair(i);
    if (!p || !pre_ok(&p->r[i & 1u])) {
        pre.read = 0;
        return;
    }
    pre_build(&pre.was);
    pre.prev = cx.preset;
    pre.back = 1;
    pre_apply(&p->r[i & 1u]);
    cx.preset = (uint8_t)(i + 1u);
    pre.at = (uint8_t)i;
    pre.act = cu.now;
    pre.changed = 0;
    pre_build(p->r);
    pre.sum = pre_sum(p->r);
    pre_hear(1);
}
static void pre_tap(uint32_t i)                  /* .. or, tapped again with nothing changed since: as it was before */
{
    if (!pre.ix[i].on) {
        cf_message("An empty pot: hold its key\nto keep all of this in it");
        return;
    }
    st_async_drain();
    if (pre.back != 1 || cx.preset != i + 1u || pre_differs()) {
        pre_take(i);
        return;
    }
    pre_apply(&pre.was);
    if (!pre.was.rings)
        drn_take(pre.was.drone, 0, 0);
    cx.preset = pre.prev;
    pre.back = 0;
    pre.sum = 0;
    cf_message("As it was before");
    pre_hear(1);
}
static void pre_keep(uint32_t i)                 /* a key held: all of it, into its pot */
{
    pre_pair_t *p = pre_pair(i);
    uint32_t k, n = pre.ix[i].on;                /* (over another one: nothing new) */
    if (!p)
        return;
    pre_build(&pre.was);
    pre.prev = (uint8_t)(i + 1u);
    pre.changed = 0;
    pre_swap(i, p);
    for (k = 0; k < PRE_N && pre.ix[k].on; k++)
        ;
    if (!n && k == PRE_N)                        /* (every pot has its flower) */
        ngt_gold_call();
}
static void pre_clear(void)                      /* SEL: what was just kept or cleared goes back; else the pot is emptied */
{
    uint32_t i = pre.at % PRE_N;
    pre_pair_t *p;
    if (pre.back != 2 && !pre.ix[i].on) {
        cf_message("This pot is empty");
        return;
    }
    if (!(p = pre_pair(i)))
        return;
    if (pre.back != 2) {
        memset(&pre.was, 0, sizeof pre.was);
        pre.prev = cx.preset == i + 1u ? 0u : cx.preset;
    }
    pre_swap(i, p);
}
static void pre_turn(int d)                      /* PRESETS, KNOB 1: the next pot with something in it */
{
    uint32_t k, i = pre.at;
    for (k = 0; k < PRE_N; k++) {
        i = (uint32_t)wrapi((int)i + (d > 0 ? 1 : -1), (int)PRE_N);
        if (pre.ix[i].on) {
            pre_take(i);
            return;
        }
    }
    cf_message("All pots are empty:\nhold a key to fill one");
}

static void pre_enter(uint32_t from)             /* the page comes up, from a screen SAVE goes back to */
{
    pre.from = (uint8_t)from;
    pre.key = pre.used = pre.help = 0;
    if (cx.preset && pre.back != 2)
        pre.at = (uint8_t)(cx.preset - 1u);
}
static void pre_open(void)
{
    uint32_t from = cu.scr;
    cu.page[SCR_SAVE] = PRE_PAGE;
    ui_open(SCR_SAVE);
    pre_enter(from);
    pre.save = 1;
}
static void pre_leave(void)
{
    ui_open(pre.from);
    if (pre.used && cx.preset && pre.ix[(cx.preset - 1u) % PRE_N].on) {
        char b[16];
        str_cpy(b, "Preset ", sizeof b);
        kint(b + 7, cx.preset, ": ");
        ui_say(b, pre.ix[(cx.preset - 1u) % PRE_N].name);
    }
}
static int pre_key(int key, int down)            /* 1: it was a pot's */
{
    int i = pre_slot(key);
    if (i < 0)                                   /* (an upper key: nothing goes down here; one held since HOME comes up) */
        return down && pre_page();
    if (!down) {
        int mine = (int)((pre.mine >> key) & 1u);
        pre.mine &= ~(1u << key);
        if (mine && pre.key == key + 1) {
            pre.key = 0;
            if (!pre.fired && pre_page())
                pre_tap((uint32_t)i);
        }
        return mine;
    }
    if (!pre_page())
        return 0;
    if (pre.back == 2 && pre.at != i)
        pre.back = 0;
    pre.mine |= 1u << key;
    pre.key = (uint8_t)(key + 1);
    pre.at = (uint8_t)i;
    pre.t = cu.now;
    pre.fired = pre.help = 0;
    pre.used = 1;
    return 1;
}
static void pre_poll(void)                       /* every frame */
{
    pre.rang = pre.rang && dru.on;
    if (pre.hear && (!pre_page() || cu.now - pre.heard >= PRE_HEAR_MS))
        pre_hear(0);
    if (!pre_page()) {
        pre.key = pre.save = 0;
        return;
    }
    if (!pre.read)
        pre_read();
    if (pre.key && !pre.fired && cu.now - pre.t >= PRE_HOLD_MS) {
        pre.fired = 1;
        pre_keep(pre.at);
    }
    if (pre.save && !((fm1_in.buttons >> panel.btn[B_SAVE]) & 1u)) {   /* SAVE comes up: back, unless it only opened */
        int leave = pre.save == 2 || pre.used;
        if (pre.key && !pre.fired) {
            pre.fired = 1;
            pre_tap(pre.at);
        }
        pre.save = 0;
        if (leave) {
            pre_leave();
            return;
        }
    }
    if (cu.now - pre.looked >= 250u && !st_async_busy()) {
        pre.looked = cu.now;
        pre.changed = (uint8_t)(cx.preset && pre_differs());
    }
}

/* ------------------------------------------------- the caps, the lights, the knobs --- */
static int pre_keycap(int key, cf_keycap_t *o)
{
    int i = pre_slot(key);
    if (!pre_page())
        return 0;
    o->style = KC_OFF;
    if (i < 0)                                   /* (the upper keys: nothing here, and dark) */
        return 1;
    if (pre.ix[i].on || pre.key == key + 1) {
        kint(o->top, i + 1, 0);
        o->tiny = i > 8 ? 2 : 0;                 /* (two figures as small as they come: they ran into the next ones) */
    } else
        kfmt(o->top, 8, ".");
    o->style = pre.key == key + 1 ? KC_DOWN : !pre.ix[i].on ? KC_OFF : cx.preset == i + 1 ? KC_ON : KC_SOUNDING;
    return 1;
}
static int pre_led(uint32_t k, uint8_t *lit, uint8_t *dim)   /* what is kept is dim, the last one taken lit, held it flickers */
{
    int i = pre_slot((int)k);
    if (!pre_page() || i < 0)
        return pre_page();
    if (pre.key == k + 1u)
        cf_led(pre.fired || (cu.now / 90u) & 1u ? lit : dim, 14u + k, 1);
    else
        cf_led(cx.preset == i + 1 ? lit : dim, 14u + k, pre.ix[i].on);
    return 1;
}
static void pre_info(int k, cf_knob_t *o)
{
    static const char *const NAME[4] = {"PRESET", "KEY", "EFFECTS", "LOOK"};
    kfmt(o->name, 12, NAME[k & 3]);
    if (k)
        kfmt(o->val, 14, ((cx.how ^ (PRE_KEY_STAYS | PRE_FX_STAYS)) >> (k - 1)) & 1 ? "Follows" : "Stays");
    else if (cx.preset)
        kint(o->val, cx.preset, pre.changed ? "+" : 0);
    else
        kfmt(o->val, 14, "None");
}
static void pre_knob(int k, int d)
{
    static const uint8_t BIT[4] = {0, PRE_KEY_STAYS, PRE_FX_STAYS, PRE_LOOK_COMES};
    if (!k)
        pre_turn(d);
    else if ((d > 0) == (k == 3))
        cx.how |= BIT[k & 3];
    else
        cx.how &= (uint8_t)~BIT[k & 3];
}
