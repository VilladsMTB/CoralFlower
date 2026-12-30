/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower: drawing the screens into the framebuffer (cf_fb.c). Pure drawing: what to show comes from cf_ui.c
 * through the small structs below. Included after cf_state.h, before cf_ui.c.
 *
 *   y   0..15   the top bar: the sound or the screen's name, the battery
 *   y  16..155  the view: the plant (HOME) or the screen's own picture, popups over it
 *   y 158..197  the keys: the upper row (11 keys, 15 px) over the lower row (16 keys, 24 px: the note over the
 *               scale degree), as on the unit
 *   y 203..239  the four knobs: name, value, a bar (a gap above them and between them)
 */

#define Y_TOP 0
#define Y_VIEW 16
#define H_VIEW 140
#define Y_KEYS 158
#define Y_KNOBS 203

typedef struct { char name[12]; char val[14]; int16_t bar; uint8_t dis, sel; } cf_knob_t;   /* bar 0..255, -1 none */
typedef struct { char top[8]; char bot[8]; uint8_t style, btn, icon, tiny, glow, next; } cf_keycap_t;   /* btn: a chord button's cap;
                                                                                   * icon: a drum's picture (1 + lane);
                                                                                    * tiny: bot small in the corner;
                                                                                    * glow: the drone holds this note,
                                                                                    * its colour's ramp + 1 */
enum { KC_ROOT, KC_BTN, KC_ON, KC_DOWN, KC_OFF, KC_SOUNDING, KC_SCALE, KC_WHITE, KC_BLACK };

static void ui_knob_info(int k, cf_knob_t *o);           /* cf_ui.c */
static int ui_pages(int *at);                             /* cf_ui.c: how many pages the knobs have here; which is up */
static const char *ui_page_name(int i);                   /* .. and what the i-th of them is called */
static void ui_keycap(int key, cf_keycap_t *o);           /* cf_ui.c */

/* a page turned (SELECT): which way, when; the picture slides in from that side, that arrow and the page's number
 * light up */
static uint32_t cv_turn_ms;
static int8_t cv_turn_dir;
static void cv_turned(int d)
{
    cv_turn_ms = cu.now ? cu.now : 1u;
    cv_turn_dir = (int8_t)(d > 0 ? 1 : -1);
}
static int cv_lit(uint32_t ms) { return cv_turn_ms && cu.now - cv_turn_ms < ms; }
/* what a screen has to explain it says for some seconds as it opens (or its page turns); then the picture is alone */
static uint32_t cap_ms;
static uint8_t cap_ink(void)                     /* its ink now, 0: said */
{
    uint32_t t = cu.now - cap_ms;
    return t < 4500u ? FL_INK2 : t < 4650u ? FL_INK3 : t < 4800u ? FL_BG3 : 0;
}

/* ---------------------------------------------------------------- top bar --- */
static uint32_t cf_batt(void)                    /* 0..3 (main.c batt_raw; not read yet: 0) */
{
    return song.batt_raw >= 591 ? 3u : song.batt_raw >= 561 ? 2u : song.batt_raw >= 531 ? 1u : 0u;
}

/* 18 x 10 and a 2 x 4 cap: three 4 x 6 cells with a 1 px gap all round (symmetric on both sides). Three are green, two
 * orange, one is red; as good as empty it blinks, purple. On a computer's USB: what is missing fills one by one, and a
 * bolt over it (the unit cannot tell a plain charger). pale: over a picture that has the whole screen, all in one faint
 * ink, a clearer one when it is low; at night it goes as dark as the garden */
static void draw_battery(int x, int y, int pale)
{
    static const uint8_t INK[4] = {C_LOW, C_WARN(2), C_WARN(1), C_SWATCH(CF_COL_LIME)};
    uint32_t b = cf_batt(), i, n = b, usb_on = !song.batt_raw || (usb.config && !usb.suspended);
    uint8_t c = FL_INK;
    if (pale)
        c = b > 1u || usb_on ? cf_dark > 128u ? FL_INK2 : (uint8_t)(FL_INK3 | FB_LIT) : (uint8_t)((cf_dark > 128u ? FL_BG3 : FL_INK2) | FB_LIT);
    fb_rframe(x, y, 18, 10, c);
    fb_rect(x + 18, y + 3, 2, 4, c);
    if (usb_on && b < 3u)
        b = n = b + (cu.now / 450u) % (4u - b);
    else if (!b)
        n = (cu.now / 500u) & 1u;
    for (i = 0; i < n; i++)
        fb_rect(x + 2 + (int)i * 5, y + 2, 4, 6, pale ? c : INK[b]);
    if (!pale && usb.config && !usb.suspended)
        for (i = 0; i < 8u; i++) {
            static const uint8_t BOLT[8] = {0x31, 0x22, 0x13, 0x05, 0x32, 0x22, 0x12, 0x11};   /* (from, how wide) */
            int bx = x + 5 + (BOLT[i] >> 4), w = BOLT[i] & 15;
            fb_rect(bx - 1, y + 1 + (int)i, w + 2, 1, FL_BG);
            fb_rect(bx, y + 1 + (int)i, w, 1, FL_INK);
        }
}

/* a padlock, 8 x 10, as tall as the battery: the chord buttons latch. After the layout's name in the top bar */
static void draw_lock(int x, int y, uint8_t c)
{
    fb_hline(x + 2, y, 4, c);                     /* the shackle */
    fb_rect(x + 1, y + 1, 1, 3, c);
    fb_rect(x + 6, y + 1, 1, 3, c);
    fb_rect(x, y + 4, 8, 6, c);                   /* the body, a keyhole in it */
    fb_rect(x + 3, y + 6, 2, 2, FL_BG);
}

/* the screen's name, pale where it has pages, and a dot for each of them at the right, the one that is up a long one.
 * While SELECT turns (tabs_up): the pages by name instead, the one that is up in a lit box, dots where there are more */
static int tabs_up(void)
{
    int at;
    return cv_lit(1100) && ui_pages(&at) > 1;
}
static int top_edge(void)                        /* where the dots begin, or the battery's place */
{
    int at, n = ui_pages(&at);
    return n > 1 ? 202 - 7 * n : 212;
}
static int tab_w(int i) { return fb_text_w(&CF_FONT_UI, ui_page_name(i), 1) + 9; }
static void draw_topbar(const char *left)
{
    int at, n = ui_pages(&at), x = 4, i, a = 0, b = n, w = 0;
    fb_rect(0, Y_TOP, FB_W, 16, FL_BG);
    draw_battery(216, Y_TOP + 3, 0);
    fb_hline(0, Y_TOP + 15, FB_W, FL_BG1);
    if (!tabs_up()) {
        fb_text(&CF_FONT_UI, x, Y_TOP + 1, left, n > 1 ? FL_INK3 : FL_INK, 1);
        for (i = 0, x = top_edge() + 3; n > 1 && i < n; i++) {
            fb_rect(x, Y_TOP + 6, i == at ? 12 : 4, 4, i == at ? C_ACC(1) : FL_INK3);
            x += i == at ? 15 : 7;
        }
        return;
    }
    for (i = 0; i < n; i++)
        w += tab_w(i);
    while (w + 8 * ((a > 0) + (b < n)) > 210)    /* (what is farthest from it goes) */
        w -= at - a > b - 1 - at ? tab_w(a++) : tab_w(--b);
    if (a) {
        fb_rect(x, Y_TOP + 7, 1, 2, FL_INK3);
        fb_rect(x + 3, Y_TOP + 7, 2, 2, FL_INK3);
        x += 7;
    }
    for (i = a; i < b; i++) {
        w = tab_w(i);
        if (i == at)
            fb_rbox(x, Y_TOP + 1, w - 2, 13, 2, C_ACC(1));
        fb_text(&CF_FONT_UI, x + 4, Y_TOP + 1, ui_page_name(i), i == at ? FL_BG : FL_INK2, 1);
        x += w;
    }
    if (b < n) {
        fb_rect(x + 2, Y_TOP + 7, 2, 2, FL_INK3);
        fb_rect(x + 6, Y_TOP + 7, 1, 2, FL_INK3);
    }
}

/* ---------------------------------------------------------------- panels --- */
/* the lower half takes the scene's tint: what = 0 the floor under the keys and knobs, 1 a keycap or a knob cell, 2 a
 * raised one (a chord button, a knob just turned, the keys of the sounding root) */
static uint8_t cf_panel(int what) { return (uint8_t)(FL_L0 + what); }

/* ------------------------------------------------------------------ keys --- */
/* where key k's cap sits: lower keys on a 15 px grid, upper keys over the gaps between them */
static void key_box(int key, int *x, int *y, int *w, int *h)
{
    int at = cf_key_place(key);
    if (cf_key_is_upper(key)) {
        *x = (key - at) * 15 - 7;
        *y = Y_KEYS;
        *w = 14;
        *h = 15;
    } else {
        *x = at * 15;
        *y = Y_KEYS + 16;
        *w = 14;
        *h = 24;
    }
}

/* an upper key's name, or a chord button's (cf_theory.c cf_form_label): its first signs in the UI face, the digits after a
 * letter and the small signs at their top right in the micro face (M7 as M with a small 7), so that it fits the 14 px cap.
 * What does not fit so is all in the micro face (HOLD, 7s4) */
static void draw_button_name(int x, int y, int w, int h, const char *name, uint8_t ink)
{
    char l[8], s[8], b[8];
    int i, nl = 0, ns = 0, wl, ws, num = name[0] >= '0' && name[0] <= '9';
    for (i = 0; name[i] && i < 7; i++)
        if ((name[i] >= 0x10 && name[i] < 0x1C) || (!num && name[i] >= '0' && name[i] <= '9'))
            s[ns++] = CF_LABEL_SIGN(name[i]);
        else
            l[nl++] = name[i];
    l[nl] = s[ns] = 0;
    fb_signs(l, b, sizeof b);
    wl = fb_text_w(&CF_FONT_UI, b, 1);
    ws = ns ? fb_text_w(&CF_FONT_MICRO, s, 1) : 0;
    if (wl + ws > w + 1) {
        fb_text_c(&CF_FONT_MICRO, x + w / 2, y + (h - 5) / 2, name, ink, 1);
        return;
    }
    x += (w - wl - ws) / 2;
    fb_text(&CF_FONT_UI, x, y + (h - 8) / 2 - 3, b, ink, 1);
    if (ns)
        fb_text(&CF_FONT_MICRO, x + wl, y + (h - 8) / 2, s, ink, 1);
}

/* a drum's picture on its key (the sequencer's DRUMS) and by its row on the rhythm machine: 7 x 7, centred on cx, cy.
 * pic: the lane, or SQ_PIC_HAND + 0..3 for the hand drums' kit's congas and clave on lanes 5..8 (sq_lane_pic) */
#define SQ_PIC_HAND 11u
static void draw_drum_icon(int cx, int cy, uint32_t pic, uint8_t c)
{
    static const char *const IC[15][7] = {
        {"..###..", ".#...#.", "#..#..#", "#.###.#", "#..#..#", ".#...#.", "..###.."},   /* kick: the skin, the beater */
        {".#####.", "#.....#", "#######", "#.#.#.#", "#.#.#.#", "#######", "......."},   /* snare: the shell, its wires */
        {"#..#..#", ".#.#.#.", "..###..", "###.###", "..###..", ".#.#.#.", "#..#..#"},   /* clap: a burst */
        {".......", "..###..", "#######", "#######", "...#...", "...#...", "..###.."},   /* hat: two cymbals shut */
        {"..###..", "#######", ".......", "#######", "...#...", "...#...", "..###.."},   /* open hat: apart */
        {".......", ".#####.", "#.....#", "#######", "#.....#", "#######", "..#.#.."},   /* low tom: the big one */
        {".......", ".......", ".#####.", ".#...#.", ".#####.", ".#####.", "..#.#.."},   /* mid tom */
        {".......", ".......", ".......", "..###..", "..#.#..", "..###..", "..#.#.."},   /* high tom: the small one */
        {"#......", ".#.....", "..#....", "#######", "#..#..#", "#######", "......."},   /* rim: a stick on the edge */
        {"...#...", "..###..", "..###..", ".#####.", ".#####.", "#######", "...#..."},   /* bell */
        {"##.....", "..###..", ".....##", "...#...", "...#...", "...#...", "..###.."},   /* crash: a tilted cymbal */
        /* (the hand kit, the designer's for rc6: a conga a tall barrel with no legs, bigger as it goes lower, so it
         * can't pass for a tom; the clave two sticks) */
        {".#####.", ".#...#.", "#.....#", "#.....#", ".#...#.", ".#...#.", "..###.."},   /* conga low */
        {".......", "..###..", ".#...#.", ".#...#.", ".#...#.", "..#.#..", "..###.."},   /* conga mid */
        {".......", ".......", "..###..", "..#.#..", "..#.#..", "..#.#..", "..###.."},   /* conga high */
        {".....##", "....##.", "...##..", "..##...", ".......", "#######", "#######"},   /* clave */
    };
    int i, j;
    for (j = 0; j < 7; j++)
        for (i = 0; i < 7; i++)
            if (IC[pic % 15u][j][i] == '#')
                fb_pset(cx - 3 + i, cy - 3 + j, c);
}

/* a keycap: a chord button (upper row) shows its name; a root key (lower row) its note over the scale degree, both
 * in the UI face (the UI face's caps are 8 rows, 3 rows under the top of its cell). A name the UI face cannot fit
 * (OFF) is drawn in the micro face. */
static void draw_keycap(int key)
{
    cf_keycap_t c;
    int x, y, w, h;
    uint8_t fill, ink, ink2;
    char b[8];
    key_box(key, &x, &y, &w, &h);
    c.top[0] = c.bot[0] = 0;
    c.style = KC_ROOT;
    c.btn = 0;
    c.icon = 0;
    c.tiny = 0;
    c.glow = c.next = 0;
    ui_keycap(key, &c);
    switch (c.style) {
    case KC_ON: fill = C_ACC(1); ink = FL_BG; ink2 = FL_BG; break;
    case KC_DOWN: fill = FL_INK; ink = FL_BG; ink2 = FL_BG; break;
    case KC_SOUNDING: fill = cf_panel(2); ink = C_ACC(0); ink2 = C_ACC(1); break;
    case KC_BTN: fill = cf_panel(2); ink = FL_INK; ink2 = FL_INK2; break;
    case KC_OFF: fill = cf_panel(1); ink = FL_INK3; ink2 = FL_INK3; break;
    case KC_SCALE: fill = cf_panel(1); ink = C_SEC(1); ink2 = FL_INK; break;   /* the tonic: its letter coloured */
    case KC_WHITE:                               /* (Keys: two rows in the panel's own colour, as on the unit; each C coloured) */
    case KC_BLACK: fill = cf_panel(1); ink = c.bot[0] ? C_SEC(1) : c.style == KC_WHITE ? FL_INK : FL_INK2; ink2 = FL_INK3; break;
    default: fill = cf_panel(1); ink = FL_INK2; ink2 = FL_INK3; break;
    }
    if (c.glow) {                                /* the drone's notes: the whole key in its flower's colour, deep, over a
                                                  * line of it that breathes (0x80: in); played, bright */
        int r = (c.glow & 0x7F) - 1, hit = c.style == KC_ON || c.style == KC_DOWN || c.style == KC_SOUNDING;
        if (hit)
            fill = FL_C(r, 1), ink = ink2 = FL_BG;
        else
            fill = FL_C(r, 3), ink = FL_C(r, 0), ink2 = FL_C(r, 1);
        fb_rbox(x, y, w, h, 1, fill);
        if (!hit)
            fb_rect(x + 1, y + h - 3, w - 2, 3, FL_C(r, c.glow & 0x80 ? 0 : 1));
    } else
        fb_rbox(x, y, w, h, 1, fill);
    if (c.next)                                  /* (LIGHTS Next: a chord that goes on well, the wider the better) */
        fb_rect(x + w / 2 - 2 * c.next, y + h - 2, 4 * c.next, 2, C_ACC(3 - c.next));
    if (c.icon) {
        draw_drum_icon(x + w / 2, y + h / 2, c.icon - 1u, ink);
        return;
    }
    if (!c.top[0])
        return;
    if (c.tiny == 1 && c.style == KC_ON && !cf_key_is_upper(key))   /* (lit, for an eye that sees no colour: a dark bar) */
        fb_rect(x + 3, y + 2, w - 6, 2, FL_BG);
    fb_signs(c.top, b, sizeof b);
    if (c.btn || cf_key_is_upper(key)) {         /* (Side has chord buttons on the lower row too) */
        draw_button_name(x, y, w, h, c.top, ink);
    } else if (c.tiny == 2 || fb_text_w(&CF_FONT_UI, b, 1) > w) {
        fb_text_c(&CF_FONT_MICRO, x + w / 2, y + (h - 5) / 2, c.top, ink, 1);
    } else if (c.bot[0] && !c.tiny) {
        char d[8];
        fb_signs(c.bot, d, sizeof d);
        fb_text_c(&CF_FONT_UI, x + w / 2, y, b, ink, 1);
        fb_text_c(&CF_FONT_UI, x + w / 2, y + 10, d, ink2, 1);
    } else {
        fb_text_c(&CF_FONT_UI, x + w / 2, y + (h - 8) / 2 - 3, b, ink, 1);
        if (c.bot[0])
            fb_text_r(&CF_FONT_MICRO, x + w - 2, y + h - 7, c.bot, ink2, 1);
    }
}

static void draw_keys(void)
{
    int k;
    fb_rect(0, Y_KEYS, FB_W, Y_KNOBS - Y_KEYS, cf_panel(0));
    for (k = 0; k < CF_NKEYS; k++)
        draw_keycap(k);
}

/* ----------------------------------------------------------------- knobs --- */
static int draw_four(void);                      /* (cf_fourv.c) */
static int drn_dials(void);                      /* (cf_dialv.c: the drone's; 0: not here) */
static void draw_knobs(void)
{
    int k;
    if (draw_four())
        return;
    fb_rect(0, Y_KNOBS, FB_W, FB_H - Y_KNOBS, cf_panel(0));
    if (drn_dials())
        return;
    for (k = 0; k < 4; k++) {
        cf_knob_t o;
        int x = k * 60, lit, dim;
        o.name[0] = o.val[0] = 0;
        o.bar = -1;
        o.dis = 0;
        o.sel = 0;
        ui_knob_info(k, &o);
        lit = (int32_t)(cu.now - cu.knob_ms[k]) < 900 && cu.knob_ms[k];
        dim = o.dis && !lit;                     /* (what is turned is there to be read, also where it does nothing now) */
        fb_rbox(x + 2, Y_KNOBS, 56, 37, 2, cf_panel(lit ? 2 : 1));
        if (!o.name[0])
            continue;
        fb_text_c(&CF_FONT_UI, x + 30, Y_KNOBS + 2, o.name, dim ? FL_INK3 : o.dis ? FL_INK : lit ? C_ACC(0) : FL_INK2, 1);
        {
            /* a value of 8 letters or more ("WIDE STRINGS", "DEEP SUB", "16 steps") fills its cell edge to edge or
             * runs into the next one (the owner, 2026-10-19): two lines, broken at a space or after a hyphen (every
             * factory sound is two short words); with no break, or over a bar, its first 8 letters */
            char a[14], c[14];
            int i, cut = 0, w = fb_text_w(&CF_FONT_UI, o.val, 1);
            uint8_t ink = dim ? FL_INK3 : FL_INK;
            for (i = 1; i <= 8 && o.val[i]; i++)
                if (o.val[i] == ' ' || o.val[i - 1] == '-')
                    cut = i;
            if (w > 7 * 7 && cut && o.bar < 0) {
                const char *b = o.val + cut;
                str_cpy(a, o.val, (uint32_t)cut + 1u);
                while (*b == ' ')
                    b++;
                str_cpy(c, b, 9);
                fb_text_c(&CF_FONT_UI, x + 30, Y_KNOBS + 12, a, ink, 1);
                fb_text_c(&CF_FONT_UI, x + 30, Y_KNOBS + 22, c, ink, 1);
            } else {
                str_cpy(a, o.val, 9);
                fb_text_c(&CF_FONT_UI, x + 30, Y_KNOBS + 15, a, ink, 1);
            }
        }
        if (o.bar >= 0) {
            int bw = 42 * o.bar / 255;
            fb_rect(x + 9, Y_KNOBS + 31, 42, 2, FL_BG3);
            fb_rect(x + 9, Y_KNOBS + 31, bw, 2, dim ? FL_INK3 : cf_bare && cu.scr == SCR_GLO && !cu.page[SCR_GLO] ? C_FOUR(k, 1) : C_ACC(1));
        }
    }
}

/* ------------------------------------------------------------------ view --- */
static void draw_plant(int y0)
{
    if (cf_bare) {
        fb_rect(0, y0, FB_W, 2 * FLH, FL_BG);
        return;
    }
    fb_blit2x(y0, fl_px, FLH);
}

static void draw_big(const char *name, uint8_t c)
{
    char b[20];
    int z;
    fb_signs(name, b, sizeof b);
    z = 224 / (fb_text_w(&CF_FONT_UI, b, 1) + 1);
    z = z > 5 ? 5 : z;
    fb_text_c(&CF_FONT_UI, 120, Y_VIEW + 70 - 8 * z, b, c, z);
}
/* the chord's name, big, over the plant (sharp and flat as signs) */
/* HOME's chord name, its capitals' tops on the line `cap` (the key's in the corner): the root big, what follows it
 * (quality, extensions, bass) small at the top, as a chord symbol is written, then the scale degree; single notes
 * (Off) all big. (The UI face's capitals begin 3 rows under its cell, 6 at 2x.) */
static void draw_chord_name(int x, int cap, const char *name, const char *small, int single, int pale)   /* pale 0 .. 3 */
{
    static const uint8_t INK[5] = {FL_INK, FL_INK2, FL_INK3, FL_BG3, FL_BG3};
    const uint8_t ink = INK[pale & 3], ink2 = INK[(pale & 3) + 1];
    char b[20], r[4];
    int n = single ? (int)str_len(name) : 1 + (name[0] && (name[1] == '#' || name[1] == 'b'));
    str_cpy(r, name, (uint32_t)(n < 3 ? n : 3) + 1u);
    fb_signs(single ? name : r, b, sizeof b);
    x += fb_text_halo(&CF_FONT_UI, x, cap - 6, b, ink, FL_BG, 2);
    if (!single && name[n]) {
        fb_signs(name + n, b, sizeof b);
        x += 1 + fb_text_halo(&CF_FONT_UI, x + 1, cap - 3, b, ink, FL_BG, 1);
    }
    if (small && small[0]) {
        fb_signs(small, b, sizeof b);
        fb_text_halo(&CF_FONT_UI, x + 6, cap - 3, b, ink2, FL_BG, 1);
    }
}

/* the hints: the controls a screen gives another role, as JIANT shows them, each control's name on a light chip and
 * what it does after it. One place on every screen: the top bar, right of the screen's name, before the battery (the
 * owner's choice). A screen names them while it draws (draw_hints: h is name, action, name, action, .. n pairs), the
 * frame puts them up after (draw_top_hints); pairs that would not fit are left out from the last. */
static const char *const *cu_hints;
static int cu_nhints;
static void draw_hints(const char *const *h, int n)
{
    cu_hints = h;
    cu_nhints = n;
}
static int hint_w(const char *const *h, int n)
{
    int i, w = 0;
    for (i = 0; i < n; i++)
        w += (i ? 6 : 0) + fb_text_w(&CF_FONT_UI, h[2 * i], 1) + 6 + 3 + fb_text_w(&CF_FONT_UI, h[2 * i + 1], 1);
    return w;
}
/* a control's name as a chip, the one look a button or an encoder has wherever the screen names it (the top bar's
 * hints, the pictures' captions); y: the text's line. Returns its width */
static int draw_chip_c(int x, int y, const char *name, uint8_t c)
{
    int w = fb_text_w(&CF_FONT_UI, name, 1) + 6;
    fb_rbox(x, y + 1, w, 12, 2, c);
    fb_text(&CF_FONT_UI, x + 3, y, name, FL_BG, 1);
    return w;
}
static int draw_chip(int x, int y, const char *name) { return draw_chip_c(x, y, name, FL_INK2); }
/* a caption whose [NAMES] are controls, drawn as chips ("hold [SAVE] to keep it": a space next to a chip becomes a
 * 4-pixel gap); returns the width. draw 0: the width only */
static int chip_text(int x, int y, const char *s, uint8_t c, int draw)
{
    char b[32];
    int x0 = x;
    while (*s) {
        uint32_t n = 0;
        if (*s == '[') {
            for (s++; *s && *s != ']' && n < sizeof b - 1u; s++)
                b[n++] = *s;
            b[n] = 0;
            if (*s == ']')
                s++;
            x += draw ? draw_chip_c(x, y, b, c == FL_INK ? FL_INK2 : c) : fb_text_w(&CF_FONT_UI, b, 1) + 6;
            if (*s == ' ' || *s == ':' || *s == ',')
                x += *s == ' ' ? (s++, 4) : 1;
            continue;
        }
        while (*s && *s != '[' && n < sizeof b - 1u)
            b[n++] = *s++;
        if (*s == '[' && n && b[n - 1u] == ' ')
            n--;                                 /* (the space before a chip: a gap instead) */
        b[n] = 0;
        x += draw ? fb_text_halo(&CF_FONT_UI, x, y, b, c, FL_BG, 1) : fb_text_w(&CF_FONT_UI, b, 1);
        if (*s == '[')
            x += 4;
    }
    return x - x0;
}
static int draw_chip_text(int x, int y, const char *s, uint8_t c) { return chip_text(x, y, s, c, 1); }
/* .. centred on the screen (a caption under a screen's picture: the owner, 2026-10-19, "по центру, не прибивать к
 * краю") */
static void draw_chip_text_c(int y, const char *s, uint8_t c) { chip_text((FB_W - chip_text(0, 0, s, c, 0)) / 2, y, s, c, 1); }
/* .. for some seconds, then it goes (cap_ink) */
static void cap_c(int y, const char *s)
{
    if (cap_ink())
        draw_chip_text_c(y, s, cap_ink());
}
static void cap_at(int x, int y, const char *s)
{
    if (cap_ink())
        draw_chip_text(x, y, s, cap_ink());
}
static void draw_top_hints(int left)            /* left: where the screen's name ends */
{
    int n = cu_nhints, x, i, xr = top_edge() - (top_edge() < 212 ? 4 : 0);
    if (!cu_hints || tabs_up())
        return;
    while (n > 0 && hint_w(cu_hints, n) > xr - left - 8)
        n--;
    x = xr - hint_w(cu_hints, n);
    for (i = 0; i < n; i++) {
        x += draw_chip(x, Y_TOP + 1, cu_hints[2 * i]) + 3;
        x += fb_text(&CF_FONT_UI, x, Y_TOP + 1, cu_hints[2 * i + 1], FL_INK2, 1) + 6;
    }
}

/* a box for popups: a dark panel with an accent edge */
static void draw_panel(int x, int y, int w, int h)
{
    fb_rbox(x, y, w, h, 2, FL_BG1);
    fb_rframe(x, y, w, h, C_ACC(2));
}
