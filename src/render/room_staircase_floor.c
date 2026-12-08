/*
 * room_staircase_floor.c - The hall's floor strip: light grey-white tiles laid on the diagonal (diamonds) by the
 *   door, a metal strip where they end, and dark wood-look planks beyond, staggered like the living room's.
 */
#include "render/room_staircase_painters.h"

#include "render/paint.h"
#include "render/room_staircase_colors.h"
#include "world/room_staircase.h"

#define TILE_PITCH 16           /* a diamond is 16 wide (and 8 deep: the grout runs at a slope of a half) */
#define STRIP_W 3               /* the metal strip between the tiles and the planks */
#define PLANK_H 8               /* four boards deep */
#define PLANK_LEN 112           /* the boards' length, staggered a quarter at each row */

/* a mod b, never negative. */
static int wrap(int a, int b)
{
    return ((a % b) + b) % b;
}

static void tiles(const RoomPen *pen)
{
    static const uint32_t k_tone[4] = { TILE_HI, TILE, TILE, TILE_LO };
    for (int y = 0; y < pen->h; y++) {
        for (int x = 0; x < STAIRCASE_TILE_END; x++) {
            const int u = x + 2 * y;
            const int v = x - 2 * y;
            if (wrap(u, TILE_PITCH) < 2 || wrap(v, TILE_PITCH) < 2) {
                pen_dot(pen, x, y, TILE_GROUT);                         /* the grout, along both diagonals */
            } else {
                const uint32_t tone = k_tone[hash2((u - wrap(u, TILE_PITCH)) / TILE_PITCH,
                                                   (v - wrap(v, TILE_PITCH)) / TILE_PITCH, 0x71e5u) % 4u];
                pen_dot(pen, x, y, tone);                               /* each tile its own light shade */
            }
        }
    }
    pen_speckle(pen, 0, 2, STAIRCASE_TILE_END, pen->h - 2, TILE_LO, 8, 0x71e6u);
}

static uint32_t board_colour(int board, int row)
{
    static const uint32_t k_shade[4] = { PLANK_HI, PLANK, PLANK, PLANK_LO };
    const int tweak = (int)(hash2(board, row, 0xf10au) % 5u) - 2;       /* each board its own */
    return rgb_mix(k_shade[row], tweak < 0 ? PLANK_LO : PLANK_HI, tweak < 0 ? -tweak * 22 : tweak * 22);
}

static void planks(const RoomPen *pen, int from)
{
    for (int row = 0; row < pen->h / PLANK_H; row++) {
        const int y = row * PLANK_H;
        const int shift = row * (PLANK_LEN / 4);
        for (int x = from; x < pen->w; x++) {
            pen_box(pen, x, y + 1, 1, PLANK_H - 1, board_colour((x + shift) / PLANK_LEN, row));
            pen_dot(pen, x, y, PLANK_DK);                               /* the seam between rows */
            if ((x + shift) % PLANK_LEN == 0) {
                pen_col(pen, x, y, y + PLANK_H - 1, PLANK_DK);          /* the joint */
            }
        }
        pen_speckle(pen, from, y + 2, pen->w - from, PLANK_H - 3, PLANK_LO, 12, 0xa17u + (uint32_t)row);       /* grain */
        pen_speckle(pen, from, y + 1, pen->w - from, PLANK_H - 2, PLANK_HI, 8, 0xb29u + (uint32_t)row);
    }
}

void room_staircase_floor_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    tiles(pen);
    planks(pen, STAIRCASE_TILE_END + STRIP_W);

    /* The strip where one floor meets the other: brushed metal, lit on its left. */
    pen_box(pen, STAIRCASE_TILE_END, 0, STRIP_W, pen->h, 0xb4b9c8);
    pen_col(pen, STAIRCASE_TILE_END, 0, pen->h - 1, 0xe3e6ee);
    pen_col(pen, STAIRCASE_TILE_END + STRIP_W - 1, 0, pen->h - 1, 0x7d8296);

    /* The lip of the floor under his feet, and the wall's shadow behind it. */
    pen_box(pen, 0, 0, STAIRCASE_TILE_END, 1, TILE_HI);
    pen_box(pen, STAIRCASE_TILE_END + STRIP_W, 0, pen->w - STAIRCASE_TILE_END - STRIP_W, 1, PLANK_HI);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, 3) < 7) {
            pen_dot(pen, x, 1, x < STAIRCASE_TILE_END ? TILE_LO : PLANK_LO);
        }
    }
}
