/*
 * room_bedroom_window.c - The window at the right of the bedroom, hung on the wall: the night outside (stars, the dark
 *   roofs of the street, warm lit windows and a street lamp, a few lights that twinkle), a black frame in a white trim,
 *   the deep white sill (not solid: nothing under the window), a black curtain rod with a long white sheer curtain at
 *   each side (straight, sharp edges) (the right one the left one in a mirror), hanging to the floor. The piece's box runs down to the floor
 *   for the curtains; below the sill it is transparent between them.
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"
#include "render/room_colors.h"

#define ROD_Y 3
#define TRIM_X 14               /* the white trim round the window... */
#define TRIM_Y 10
#define SILL_Y 104              /* ...down to the sill's top, the walking line */
#define SILL_H 8
#define GLASS_X 20
#define GLASS_Y 16
#define GLASS_W 120
#define GLASS_H 82
#define CURTAIN_W 34
#define CURTAIN_END 165         /* the hem */

/* A roof against the night: a dark block under a pitched top, and a couple of warm lit windows. */
static void roof_house(const RoomPen *pen, int x, int w, int h, int salt)
{
    const int base = GLASS_Y + GLASS_H - 4;
    const int wall = h - w / 4;
    pen_box(pen, x, base - wall, w, wall + 4, NG_DK);
    for (int i = 0; i < w / 4; i++) {
        pen_run(pen, x + i * 2, x + w - 1 - i * 2, base - wall - 1 - i, NG_DK);
    }
    pen_run(pen, x + 1, x + w - 2, base - wall, NG_LO);                          /* the eave, catching the sky */
    for (int i = 0; i < 2; i++) {
        const int wx = x + 3 + (int)(hash2(x, i, (uint32_t)salt) % (uint32_t)(w - 8));
        const int wy = base - wall + 3 + i * 5;
        pen_box(pen, wx, wy, 2, 2, LIGHT_WARM);
        pen_dot(pen, wx, wy, GOLD_HI);
    }
}

/* The sheer curtain: pale pleats gathered towards the rod's left end, a sharp straight edge down the free side (a darker
 * line, no dither and no wobble: the user, 2026-12-08, "sharp and straight on both ends") and a straight hem. */
static void curtain(const RoomPen *pen)
{
    for (int y = ROD_Y + 2; y < CURTAIN_END; y++) {
        for (int x = 3; x < CURTAIN_W - 1; x++) {
            const int pleat = x % 7;
            pen_dot(pen, x, y, pleat < 2 ? WF_HI : (pleat < 5 ? 0xe4e9f2 : 0xc9d0e0));
        }
        pen_dot(pen, CURTAIN_W - 1, y, 0xaab2c8);                            /* the free edge */
    }
    pen_run(pen, 3, CURTAIN_W - 1, CURTAIN_END, 0xaab2c8);                    /* the hem */
    pen_run(pen, 3, CURTAIN_W - 2, CURTAIN_END - 1, 0xc9d0e0);
    for (int x = 4; x < CURTAIN_W - 4; x += 5) {                               /* the rings on the rod */
        pen_dot(pen, x, ROD_Y + 3, BLACK_HI);
    }
}

void room_bedroom_window_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;

    /* The frame: white trim, the black frame inside it. */
    pen_box(pen, TRIM_X, TRIM_Y, w - 2 * TRIM_X, SILL_Y - TRIM_Y, WF);
    pen_run(pen, TRIM_X, w - TRIM_X - 1, TRIM_Y, WF_HI);
    pen_col(pen, w - TRIM_X - 1, TRIM_Y, SILL_Y - 1, WF_HI);
    pen_col(pen, TRIM_X, TRIM_Y + 1, SILL_Y - 1, WF_LO);
    pen_box(pen, TRIM_X + 3, TRIM_Y + 3, w - 2 * TRIM_X - 6, SILL_Y - TRIM_Y - 5, BLACK);
    pen_run(pen, TRIM_X + 3, w - TRIM_X - 4, TRIM_Y + 3, BLACK_LO);

    /* The night: deep blue overhead, a city glow low down; stars; the roofs of the street; a street lamp. */
    pen_ramp(pen, GLASS_X, GLASS_Y, GLASS_W, GLASS_H, NG_LO, NG_HI, 6);
    pen_speckle(pen, GLASS_X, GLASS_Y, GLASS_W, GLASS_H * 2 / 3, SNOW_HI, 2, 0xbd30u);
    pen_speckle(pen, GLASS_X, GLASS_Y, GLASS_W, GLASS_H * 2 / 3, GOLD_HI, 1, 0xbd31u);
    roof_house(pen, 22, 24, 22, 1);
    roof_house(pen, 52, 20, 16, 2);
    roof_house(pen, 80, 26, 20, 3);
    roof_house(pen, 112, 22, 14, 4);
    pen_box(pen, GLASS_X + 3, GLASS_Y + GLASS_H - 4, GLASS_W - 6, 4, NG_DK);     /* the street below */
    pen_box(pen, 76, GLASS_Y + GLASS_H - 34, 2, 30, NG_DK);                    /* the street lamp */
    pen_disc(pen, 77, GLASS_Y + GLASS_H - 36, 3, 2, LIGHT_WARM, GOLD);
    pen_light(pen, 77, GLASS_Y + GLASS_H - 36, GOLD_HI);
    pen_light(pen, 38, GLASS_Y + GLASS_H - 22, LIGHT_WARM);
    pen_light(pen, 118, GLASS_Y + GLASS_H - 14, GOLD_HI);
    /* The mullion between the narrow pane and the sliding one, and its catch. */
    pen_box(pen, 60, GLASS_Y, 3, GLASS_H, BLACK);
    pen_col(pen, 62, GLASS_Y, GLASS_Y + GLASS_H - 1, BLACK_HI);
    pen_box(pen, 64, GLASS_Y + 38, 2, 6, WF_LO);
    pen_run(pen, GLASS_X, GLASS_X + GLASS_W - 1, GLASS_Y + GLASS_H - 1, BLACK_LO);   /* the frame's bottom edge */

    /* The sill: a deep white board, lit on top (the walking line), its edge in shade, the shadow it throws on the wall. */
    pen_box(pen, 3, SILL_Y, w - 6, SILL_H, WF);
    pen_run(pen, 3, w - 4, SILL_Y, WF_HI);
    pen_run(pen, 3, w - 4, SILL_Y + 1, WF_HI);
    pen_run(pen, 3, w - 4, SILL_Y + SILL_H - 2, WF_LO);
    pen_run(pen, 3, w - 4, SILL_Y + SILL_H - 1, WF_DK);
    pen_col(pen, w - 4, SILL_Y, SILL_Y + SILL_H - 1, WF_HI);
    pen_col(pen, 3, SILL_Y + 2, SILL_Y + SILL_H - 1, WF_LO);
    for (int x = 3; x < w - 3; x++) {
        if (bayer4(pen->wx + x, pen->wy + SILL_Y + SILL_H) < 7) {
            pen_dot(pen, x, SILL_Y + SILL_H, WF_DK);
        }
    }

    /* The curtains, one at each side (the right one is the left in a mirror), and the rod they hang on: black, a ball at each end. */
    RoomPen mirror = *pen;
    mirror.flip = true;
    curtain(pen);
    curtain(&mirror);
    pen_box(pen, 3, ROD_Y, w - 6, 3, BLACK);
    pen_run(pen, 3, w - 4, ROD_Y, BLACK_HI);
    pen_run(pen, 3, w - 4, ROD_Y + 2, BLACK_DK);
    pen_disc(pen, 2, ROD_Y + 1, 2, 2, BLACK_HI, BLACK_LO);
    pen_disc(pen, w - 3, ROD_Y + 1, 2, 2, BLACK_HI, BLACK_LO);
}
