/* SPDX-License-Identifier: GPL-3.0-only
 * CoralFlower Custom Edition: the breath. One slow clock for all that breathes: in, a moment full, out, at first quick
 * and then slower and slower, a moment empty. The DRONE's voices, the AIR that is heard and its picture go by it, so
 * does everything that sounds with ALGORITHM's Breath (cf_fx.c cfw_breath), and the flower, faintly, when nothing else
 * goes on. How long one takes may change at any moment: only the clock runs faster or slower, nothing jumps. Included by
 * cf_ui.c. */
#define BRT_FULL 27000u                          /* where it is full, of 65536; .. */
#define BRT_OUT 30500u                           /* .. it starts to go out; .. */
#define BRT_EMPTY 60000u                         /* .. it is empty */
#define BRT_REST_MS 9500u                        /* the flower's, left to itself */
static struct {
    uint32_t ph;
    uint8_t lung, flow, out, at;                 /* how full, how much air moves; it goes out, and how far it is; 0 .. 255 */
    uint8_t turns;                               /* so many times it has turned to go out */
} brt;

/* ALGORITHM's Breath: how deep (0 .. 255), and how long one takes, 0: it does not say. Right deep and slow, left light
 * and fast */
static int brt_deep(void)
{
    int a = cfx_at[CFX_H_BREATH];
    return (a > 0 ? a * 245 : -a * 150) / CFX_FULL;
}
static uint32_t brt_hand_ms(void)
{
    int a = cfx_amt[CFX_H_BREATH];
    return !a ? 0u : a > 0 ? 7000u + (uint32_t)a * 750u : 5600u - (uint32_t)-a * 280u;
}
static void brt_tick(uint32_t dt, uint32_t ms)   /* once a frame; a breath takes ms */
{
    int p, away = 0;
    brt.ph = (brt.ph + dt * 65536u / ms) & 65535u;
    if (brt.ph < BRT_OUT) {
        p = brt.ph < BRT_FULL ? (int)(brt.ph * 256u / BRT_FULL) : 256;
        brt.lung = (uint8_t)(((16384 - fl_fcos(p * 2)) * 255) >> 15);
        brt.flow = (uint8_t)((fl_fsin(p * 2) * 190) >> 14);
        brt.out = 0;
    } else {
        p = brt.ph < BRT_EMPTY ? (int)((brt.ph - BRT_OUT) * 256u / (BRT_EMPTY - BRT_OUT)) : 256;
        away = (256 - p) * (256 - p) >> 8;
        brt.lung = (uint8_t)(((((16384 + fl_fcos(p * 2)) * 255) >> 15) + away * 255 / 256) / 2);
        brt.flow = (uint8_t)(((fl_fsin(p * 2) * 150) >> 14) + ((256 - p) * 90 >> 8));
        brt.turns = (uint8_t)(brt.turns + !brt.out);
        brt.out = 1;
    }
    brt.at = (uint8_t)(p > 255 ? 255 : p);
    {
        int deep = brt_deep(), e = 255 - brt.lung;
        cfw.less = e * deep;
        cfw.shut = e * deep * 115 >> 8;
    }
}
