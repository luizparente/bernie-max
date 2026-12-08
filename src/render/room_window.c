/*
 * room_window.c - The window at the left of the room: the snowy night outside, a pale curtain
 *   at each side, and the string of lights across the top (they blink). Twice as wide as it
 *   was first drawn (designed at 160 x 112): more night, more pines, and the string hangs in two swags.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

#define FRAME 4                 /* the frame's thickness */

/* A pine of the night outside: a dark triangle with snow on its shoulders. */
static void far_pine(const RoomPen *pen, int cx, int base, int h)
{
    for (int i = 0; i < h; i++) {
        const int half = i * (h / 4 + 1) / h + (i > 2 ? 1 : 0);
        pen_run(pen, cx - half, cx + half, base - h + i, i % 3 == 1 ? NIGHT_LO : 0x0a1646);
        if (i % 3 == 2) {
            pen_dot(pen, cx + half, base - h + i, SNOW_LO);
        }
    }
    pen_dot(pen, cx, base - h, SNOW);
}

static void curtain(const RoomPen *pen, int x, int w)
{
    for (int i = 0; i < w; i++) {                                 /* pleats: light, middle, shade */
        const uint32_t tone = (i % 4 == 0) ? CREAM_HI : (i % 4 == 3 ? CREAM_LO : CREAM);
        pen_box(pen, x + i, FRAME + 3, 1, pen->h - FRAME - 5, tone);
    }
    pen_run(pen, x, x + w - 1, pen->h - 3, CREAM_DK);             /* the hem */
}

void room_window_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;

    /* The frame, white, lit from the upper right. */
    pen_box(pen, 0, 0, w, h, WHITE);
    pen_box(pen, 0, 0, w, 1, WHITE_HI);
    pen_col(pen, w - 1, 0, h - 1, WHITE_HI);
    pen_col(pen, 0, 1, h - 1, WHITE_LO);
    pen_run(pen, 1, w - 1, h - 1, WHITE_LO);

    /* The night: deep blue at the top, paler where the snow glows at the bottom. */
    const int gx = FRAME;
    const int gy = FRAME;
    const int gw = w - 2 * FRAME;
    const int gh = h - 2 * FRAME - 4;
    pen_ramp(pen, gx, gy, gw, gh, NIGHT_LO, NIGHT_HI, 6);
    pen_speckle(pen, gx, gy, gw, gh * 2 / 3, SNOW_HI, 3, 0x57a2u);                  /* stars */
    pen_speckle(pen, gx, gy, gw, gh * 2 / 3, GOLD_HI, 1, 0x57a3u);
    /* The snowy hills and the pines on them. */
    for (int x = gx; x < gx + gw; x++) {
        const int hill = gy + gh - 16 + (int)(hash2(x / 6, 0, 0xb11u) % 3u) + ((x * 7) % 11 < 5 ? 1 : 0);
        pen_box(pen, x, hill, 1, gy + gh - hill, SNOW);
        pen_dot(pen, x, hill, SNOW_HI);
    }
    pen_box(pen, gx, gy + gh - 4, gw, 4, SNOW_LO);
    far_pine(pen, 22, gy + gh - 8, 22);
    far_pine(pen, 52, gy + gh - 7, 26);
    far_pine(pen, 62, gy + gh - 9, 15);
    far_pine(pen, 96, gy + gh - 8, 20);
    far_pine(pen, 112, gy + gh - 7, 28);
    far_pine(pen, 124, gy + gh - 9, 16);
    far_pine(pen, 142, gy + gh - 8, 23);
    /* The mullion, and the sill that sticks out under the window. */
    pen_col(pen, w / 2, FRAME, FRAME + gh - 1, WHITE);
    pen_col(pen, w / 2 + 1, FRAME, FRAME + gh - 1, WHITE_LO);
    pen_run(pen, 0, w - 1, h - 4, WHITE_HI);
    pen_box(pen, 0, h - 3, w, 2, WHITE);

    /* A curtain at each side on a rod. */
    curtain(pen, FRAME, 16);
    curtain(pen, w - FRAME - 12, 12);
    pen_run(pen, 1, w - 2, FRAME + 1, BLACK_LO);
    pen_run(pen, 1, w - 2, FRAME + 2, BLACK);
    pen_box(pen, 0, FRAME, 2, 4, GOLD_LO);
    pen_box(pen, w - 2, FRAME, 2, 4, GOLD);

    /* The string of lights: a cord in a swag over each half of the window and a bulb every six pixels. */
    static const uint32_t k_bulb[4] = { 0xffe27a, 0xff9f5a, 0xfff0b8, 0xffcf4a };
    for (int x = FRAME + 2; x < w - FRAME - 1; x++) {
        const int d = x - (x < w / 2 ? w / 4 : 3 * w / 4);                 /* from the middle of its swag */
        const int sag = FRAME + 6 + (w / 4 * w / 4 - d * d) / 150;         /* lowest in the middle of each */
        pen_dot(pen, x, sag, BLACK_LO);
        if ((x - FRAME - 2) % 6 == 0) {
            const uint32_t bulb = k_bulb[((x - FRAME) / 6) % 4];
            pen_dot(pen, x, sag + 1, BLACK_LO);
            pen_box(pen, x, sag + 2, 2, 2, rgb_mix(bulb, BLACK_LO, 150));   /* dim: the light blinks on it */
            pen_light(pen, x, sag + 2, bulb);
        }
    }
}
