/*
 * room_kitchen_floor.c - The large-format grey floor tiles: two rows of tiles, each its own shade, a diamond of marble
 *   veining in each, grout lines between, and the lip of the floor under his feet.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define TILE_W 64
#define TILE_H 16

/* One tile: its shade, a faint diamond and a few veins running across it. */
static void tile(const RoomPen *pen, int col, int row)
{
    const int x = col * TILE_W;
    const int y = row * TILE_H;
    const int tweak = (int)(hash2(col, row, 0x7e11u) % 5u) - 2;
    const uint32_t base = rgb_mix(row == 0 ? KT_HI : KT, tweak < 0 ? KT_LO : KT_HI, (tweak < 0 ? -tweak : tweak) * 20);
    pen_box(pen, x + 1, y + 1, TILE_W - 1, TILE_H - 1, base);
    const int cx = x + TILE_W / 2;
    const int cy = y + TILE_H / 2;
    const uint32_t soft = rgb_mix(base, KT_VEIN_DK, 70);
    pen_line(pen, cx - 16, cy, cx, cy - 6, soft);                       /* the diamond */
    pen_line(pen, cx, cy - 6, cx + 16, cy, soft);
    pen_line(pen, cx + 16, cy, cx, cy + 6, soft);
    pen_line(pen, cx, cy + 6, cx - 16, cy, soft);
    for (int v = 0; v < 3; v++) {                                        /* veins, a light one with a dark one beside it */
        const int vx = x + 4 + (int)(hash2(col, row * 3 + v, 0x7e12u) % 40u);
        const int len = 6 + (int)(hash2(col, row * 3 + v, 0x7e13u) % 8u);
        pen_line(pen, vx, y + 2, vx + len, y + 2 + len / 2, KT_VEIN_LT);
        pen_line(pen, vx + 1, y + 3, vx + len + 1, y + 3 + len / 2, soft);
    }
    pen_speckle(pen, x + 1, y + 1, TILE_W - 1, TILE_H - 1, KT_VEIN_LT, 7, 0x7e14u + (uint32_t)(col + 9 * row));
    pen_run(pen, x + 1, x + TILE_W - 1, y + 1, KT_HI);                  /* a lit edge under the grout, a shaded one on the right */
    pen_col(pen, x + TILE_W - 1, y + 1, y + TILE_H - 1, KT_LO);
}

void room_kitchen_floor_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    pen_box(pen, 0, 0, pen->w, pen->h, KT_GROUT);
    for (int row = 0; row < pen->h / TILE_H; row++) {
        for (int col = 0; col < (pen->w + TILE_W - 1) / TILE_W; col++) {
            tile(pen, col, row);
        }
    }
    pen_box(pen, 0, 0, pen->w, 1, KT_HI);                               /* the lip under his feet, and the wall's shadow behind it */
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, 3) < 9) {
            pen_dot(pen, x, 1, KT_LO);
        }
    }
}
