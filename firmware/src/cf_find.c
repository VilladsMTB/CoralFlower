/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: SEL's second page, which chord is it? (SEL pressed again; in Keys SEL opens it at once.)
 *
 * The keys are a plain piano here, each its own note and heard as it is: a key pressed joins the chord, pressed again
 * it leaves, and the screen names what the lit keys are, with each note's degree, and its second name when it has one
 * (C6 is Am7 over C). The other way round, KNOB 1-3 ask for a chord and the keys that make it light up; KNOB 4 turns
 * it over (inversions). SELECT clears. Nothing here changes a chord button. HOME names the chord in Keys with the same
 * rules. Included by cf_ui.c. */

static struct { uint8_t on, was; uint32_t keys; } fnd;   /* open; cs.chord.keys before; the lit keys */

typedef struct { int8_t root, other, bass; uint8_t n; uint16_t pcs; uint32_t mask, omask; } fnd_t;

/* the notes seen from root: a degree a bit, those over a seventh or beside a third as ninth, eleventh and thirteenth,
 * the way cf_chord_name reads a mask */
static uint32_t fnd_mask(uint32_t pcs, int root)
{
    uint32_t r = 0, m;
    int i;
    for (i = 0; i < 12; i++)
        r |= ((pcs >> ((root + i) % 12)) & 1u) << i;
    m = r & 0xFD9u;                              /* (1, the thirds, fifths, sixth, sevenths) */
    m |= (r >> 1 & 1u) << 13;
    m |= (r >> 2 & 1u) << (r & 0x18u ? 14 : 2);
    m |= (r >> 5 & 1u) << (r & 0x18u ? 17 : 5);
    if ((r & 0x18u) == 0x18u)
        m = (m & ~8u) | 1u << 15;
    if ((r & 0xC0u) == 0xC0u)
        m = (m & ~0x40u) | 1u << 18;
    if ((r & 0x200u) && (r & 0xC00u))
        m = (m & ~0x200u) | 1u << 21;
    return m;
}
/* how much of a chord the notes are over that root: a third and a fifth make one, the bass is likely the root, what a
 * chord symbol has to add takes away */
static int fnd_score(uint32_t pcs, int root, int bass)
{
    uint32_t r = 0;
    int i, s;
    for (i = 0; i < 12; i++)
        r |= ((pcs >> ((root + i) % 12)) & 1u) << i;
#define HAS(k) ((int)((r >> (k)) & 1u))
    s = HAS(3) || HAS(4) ? 4 : HAS(5);
    s += HAS(7) ? 3 : HAS(3) && HAS(6) && !HAS(4) ? 2 : HAS(4) && HAS(8) ? 1 : -1;
    s -= HAS(1) * 2;
    s -= HAS(8) && HAS(7) ? 3 : 0;
    s -= HAS(3) && HAS(4) && !HAS(10) ? 3 : 0;
    s -= HAS(10) && HAS(11) ? 4 : 0;
    s -= HAS(11) && HAS(3);
    s -= HAS(5) && HAS(4) ? 2 : 0;
    s -= HAS(6) && HAS(4) && !HAS(7);
    s -= HAS(9) && !HAS(10) && !HAS(11);
    s -= HAS(6) && HAS(7) ? (HAS(4) && (HAS(10) || HAS(11)) ? 1 : 2) : 0;
#undef HAS
    return s + (root == bass ? 3 : 0);
}
static void fnd_read(uint32_t pcs, int bass, fnd_t *o)   /* pitch classes and the lowest one -> root and mask */
{
    int k, best = -100, next = -100;
    o->root = o->other = -1;
    o->bass = (int8_t)bass;
    o->n = 0;
    o->pcs = (uint16_t)pcs;
    o->mask = o->omask = 0;
    for (k = 0; k < 12; k++) {                   /* (from the bass up: of two as good, the lower) */
        int r = (bass + k) % 12, s;
        if (!((pcs >> r) & 1u))
            continue;
        o->n++;
        s = fnd_score(pcs, r, bass);
        if (s > best) {
            next = best, o->other = o->root;
            best = s, o->root = (int8_t)r;
        } else if (s > next)
            next = s, o->other = (int8_t)r;
    }
    if (next < 5 || o->n < 3)
        o->other = -1;
    if (o->root >= 0)
        o->mask = fnd_mask(pcs, o->root);
    if (o->other >= 0)
        o->omask = fnd_mask(pcs, o->other);
}
/* have the notes a chord's name: three or more, or a root and its fifth */
static int fnd_chord(const fnd_t *o) { return o->n >= 3 || (o->mask == 0x81u && o->root == o->bass); }
static void fnd_spell(int root, uint32_t mask, cf_spell_t *sp)   /* sharps or flats as in the root's own key */
{
    cf_key_spell(root, (mask >> 3) & 1u ? CF_SC_MINOR : CF_SC_MAJOR, sp);
}
static void fnd_name(int root, uint32_t mask, int bass, char out[16])
{
    cf_spell_t sp;
    fnd_spell(root, mask, &sp);
    cf_chord_name(root, mask, bass, &sp, out);
}
static void fnd_lit(fnd_t *o)                    /* the lit keys' chord */
{
    uint32_t pcs = 0;
    int k, low = -1;
    for (k = CF_NKEYS - 1; k >= 0; k--)
        if ((fnd.keys >> k) & 1u)
            low = k, pcs |= 1u << (53 + k) % 12;
    fnd_read(pcs, low < 0 ? 0 : (53 + low) % 12, o);
}
static void fnd_open(int on)
{
    if (!on == !fnd.on)
        return;
    fnd.on = (uint8_t)on;
    if (on)
        fnd.was = cs.chord.keys;
    if (fnd.was && !(fnd.was >> CF_KEYS_CH))
        return;
    cs.chord.keys = (uint8_t)(on ? (fnd.was & 7u) | 1u : fnd.was);   /* (the keys a piano as long as it is open) */
    cu_spell_update();
    cf_send_config();
}
/* the form the lit keys are, as SEL's knobs would set it; its place among the ADDs, -1: none of them */
static int fnd_form(const fnd_t *o, cf_form_t *f)
{
    int i, k;
    f->type = CF_T_MAJ;
    f->add = 0;
    f->inv = 0;
    f->bass = 0;
    if (o->root < 0)
        return 0;
    f->type = (uint8_t)cf_mask_type(o->mask);
    if (f->type == CF_T_NONE)
        f->type = CF_T_MAJ;
    for (i = 0; i < CF_NADDS; i++) {
        uint32_t m, pcs = 0;
        f->add = CF_ADDS[i];
        m = cf_form_mask(f);
        for (k = 0; k < 24; k++)
            if ((m >> k) & 1u)
                pcs |= 1u << (o->root + k) % 12;
        if (pcs == o->pcs)
            return i;
    }
    f->add = 0;
    return -1;
}
static void fnd_turn(int k, int d)               /* the knobs: a chord asked for, its keys lit */
{
    fnd_t o;
    cf_form_t f;
    int i, add, root;
    int8_t tone[12];
    fnd_lit(&o);
    d = d > 0 ? 1 : -1;
    if (k == 3) {                                /* INV: the lowest note goes over the others, or the highest under */
        for (i = d > 0 ? 0 : CF_NKEYS - 1; i >= 0 && i < CF_NKEYS && !((fnd.keys >> i) & 1u); i += d)
            ;
        for (add = i + 12 * d; add >= 0 && add < CF_NKEYS && (fnd.keys >> add) & 1u; add += 12 * d)
            ;
        if (o.n > 1 && add >= 0 && add < CF_NKEYS)
            fnd.keys = (fnd.keys & ~(1u << i)) | 1u << add;
        return;
    }
    add = fnd_form(&o, &f);
    root = o.root < 0 ? 0 : o.root;
    if (o.root >= 0 && k == 0)
        root = wrapi(root + d, 12);
    else if (o.root >= 0 && k == 1)
        f.type = (uint8_t)(1 + wrapi(f.type - 1 + d, CF_NTYPES - 1));
    else if (o.root >= 0)
        f.add = CF_ADDS[wrapi((add < 0 ? 0 : add) + d, CF_NADDS)];
    fnd.keys = 0;
    add = cf_mask_tones(cf_form_mask(&f), tone);
    for (i = 0; i < add; i++) {
        int at = (root + 7) % 12 + tone[i];      /* (from F, the leftmost key) */
        fnd.keys |= 1u << (at < CF_NKEYS ? at : at - 12);
    }
}
static void fnd_info(int k, cf_knob_t *o)
{
    static const char *const NAME[4] = {"ROOT", "TYPE", "ADD", "INV"};
    fnd_t c;
    cf_form_t f;
    int add, i, n = 0;
    fnd_lit(&c);
    add = fnd_form(&c, &f);
    kfmt(o->name, 12, NAME[k]);
    kfmt(o->val, 14, "-");
    if (c.root < 0 || (c.n < 3 && k == 3))
        return;
    if (k == 0) {
        cf_spell_t sp;
        char nm[4];
        fnd_spell(c.root, c.mask, &sp);
        cf_pc_name(c.root, &sp, nm);
        fb_signs(nm, o->val, 8);
    } else if (k == 1 && c.n > 1)
        kfmt(o->val, 14, cf_type_name(cf_mask_type(c.mask)));
    else if (k == 2 && c.n > 1)
        kfmt(o->val, 14, add < 0 ? "Other" : cf_adds_name(add));
    else if (k == 3) {                           /* (the lowest note's place in the chord) */
        static const char *const INV[4] = {"Root", "1st", "2nd", "3rd"};
        int8_t tone[12];
        int m = cf_mask_tones(c.mask, tone);
        for (i = 0; i < m; i++)
            if ((c.root + tone[i]) % 12 == c.bass)
                n = i;
        kfmt(o->val, 14, INV[n > 3 ? 3 : n]);
    }
}
