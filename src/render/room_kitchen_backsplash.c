/*
 * room_kitchen_backsplash.c - The backsplash: a mosaic of thin linear stone strips, laid in rows with a hair of
 *   grout round each, in white, two greys and charcoal, shaded where the wall cabinets hang over it.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define ROW_H 4

static uint32_t strip_colour(int pick)
{
    static const uint32_t k_stone[8] = { KS_1, KS_1, KS_2, KS_2, KS_2, KS_3, KS_3, KS_4 };
    return k_stone[pick & 7];
}

void room_kitchen_backsplash_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    pen_box(pen, 0, 0, pen->w, pen->h, KS_GROUT);
    for (int row = 0; row * ROW_H < pen->h; row++) {
        int x = -(int)(hash2(row, 0, 0xb5a1u) % 9u);                                  /* each row starts somewhere else */
        for (int i = 0; x < pen->w; i++) {
            const uint32_t h = hash2(row, i, 0xb5a2u);
            const int len = 7 + (int)(h % 14u);
            const uint32_t stone = strip_colour((int)(h >> 8));
            const int y = row * ROW_H;
            pen_box(pen, x, y, len - 1, ROW_H - 1, stone);
            pen_run(pen, x, x + len - 2, y, rgb_mix(stone, KS_1, 90));                /* a lit top edge */
            pen_run(pen, x, x + len - 2, y + ROW_H - 2, rgb_mix(stone, KS_GROUT, 60));   /* and a shaded foot */
            if ((h >> 16) % 4u == 0) {                                                /* a strip with a vein in it */
                pen_run(pen, x + 2, x + len - 4, y + 1, rgb_mix(stone, KS_4, 110));
            }
            x += len;
        }
    }
    for (int y = 0; y < 10; y++) {                                                    /* shade under the wall cabinets */
        for (int x = 0; x < pen->w; x++) {
            if (bayer4(pen->wx + x, pen->wy + y) < 9 - y) {
                pen_dot(pen, x, y, rgb_mix(pen_peek(pen, x, y), KS_GROUT, 150));
            }
        }
    }
}
