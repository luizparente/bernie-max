/*
 * room_bedroom_floor.c - The light grey carpet Bernie walks on: a pile of flecks of light and shade, a lit lip at the
 *   wall and a darker band towards the bottom of the screen.
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"

void room_bedroom_floor_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;

    pen_ramp(pen, 0, 0, w, h, CP, CP_LO, 4);
    pen_speckle(pen, 0, 0, w, h, CP_HI, 34, 0xca01u);                  /* the pile */
    pen_speckle(pen, 0, 0, w, h, CP_LO, 26, 0xca02u);
    pen_speckle(pen, 0, 4, w, h - 4, CP_DK, 6, 0xca03u);
    for (int y = 6; y < h; y += 7) {                                  /* the faint stripes the vacuum leaves */
        for (int x = 0; x < w; x++) {
            if (bayer4(x, y) < 3) {
                pen_dot(pen, x, y, CP_HI);
            }
        }
    }
    /* The lip under his feet: a bright edge, and the wall's shadow behind it. */
    pen_box(pen, 0, 0, w, 1, CP_HI);
    for (int x = 0; x < w; x++) {
        if (bayer4(pen->wx + x, 3) < 9) {
            pen_dot(pen, x, 1, CP);
        }
    }
}
