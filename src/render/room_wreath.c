/*
 * room_wreath.c - The wreath on the wall above the window: a ring of pine with gold baubles
 *   and a red bow at its foot.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

void room_wreath_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int cx = pen->w / 2;
    const int cy = pen->h / 2 - 1;
    const int outer = pen->w / 2 - 1;
    const int inner = outer - 6;
    for (int y = 0; y < pen->h; y++) {
        for (int x = 0; x < pen->w; x++) {
            const int dx = x - cx;
            const int dy = y - cy;
            const int d2 = dx * dx + dy * dy;
            if (d2 > outer * outer || d2 < inner * inner) {
                continue;
            }
            const uint32_t n = hash2(x, y, 0x3e3u) % 8u;
            uint32_t rgb = PINE;
            if ((dx - dy) > 4) {                    /* the side towards the light */
                rgb = n < 5 ? PINE_HI : PINE;
            } else if ((dx - dy) < -4) {
                rgb = n < 5 ? PINE_LO : PINE_DK;
            } else {
                rgb = n < 3 ? PINE_HI : (n < 6 ? PINE : PINE_LO);
            }
            pen_dot(pen, x, y, rgb);
        }
    }
    static const int k_bauble[6][2] = { { -9, -3 }, { -5, 7 }, { 3, -9 }, { 9, 2 }, { 6, 8 }, { -8, 4 } };
    for (int i = 0; i < 6; i++) {
        const int bx = cx + k_bauble[i][0];
        const int by = cy + k_bauble[i][1];
        pen_box(pen, bx, by, 2, 2, i % 2 == 0 ? GOLD : RED_HI);
        pen_dot(pen, bx, by, i % 2 == 0 ? GOLD_HI : WHITE_HI);
    }
    /* The bow: two loops and a knot, tails hanging. */
    const int by = cy + outer - 3;
    pen_box(pen, cx - 5, by - 1, 4, 4, RED);
    pen_box(pen, cx + 2, by - 1, 4, 4, RED);
    pen_box(pen, cx - 4, by, 2, 2, RED_HI);
    pen_box(pen, cx + 3, by, 2, 2, RED_HI);
    pen_box(pen, cx - 1, by, 3, 3, RED_LO);
    pen_line(pen, cx - 1, by + 3, cx - 3, by + 6, RED);
    pen_line(pen, cx + 1, by + 3, cx + 3, by + 6, RED);
}
