/*
 * room_upper_staircase_picture.c - The framed painting on the landing's back wall (the user's own, IMG_4740): a black wooden
 *   frame, a wide cream linen mat, and a sunset painting: a warm orange sky, deeper amber at the horizon, a dark branch
 *   hanging over from the top left with a dense clump of foliage at the upper right, thin grey-blue clouds on the right, and
 *   standing on a dark rolling hill, in black silhouette, a slatted farm wagon with spoked wheels and a round bale beside it.
 */
#include "render/room_upper_staircase_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_upper_staircase_colors.h"

#define FRAME 3                 /* the black frame */
#define MAT 3                   /* the cream mat inside it */

/* The wagon and the bale, standing on the hill at `ground` (x, y of the painting). */
static void wagon(const RoomPen *pen, int x, int ground, uint32_t sky)
{
    pen_box(pen, x + 1, ground - 6, 20, 2, US_PAINT_DARK);                      /* the bed */
    pen_box(pen, x + 2, ground - 13, 8, 7, US_PAINT_DARK);                      /* the box at the back, slatted */
    pen_box(pen, x + 13, ground - 10, 8, 4, US_PAINT_DARK);                     /* the box at the front */
    pen_col(pen, x + 6, ground - 15, ground - 13, US_PAINT_DARK);               /* the lantern post */
    for (int i = 0; i < 3; i++) {                                               /* the gaps between the slats */
        pen_dot(pen, x + 3 + i * 3, ground - 11, sky);
        pen_dot(pen, x + 14 + i * 3, ground - 8, sky);
    }
    for (int i = 0; i < 2; i++) {                                               /* two wheels, the front one bigger: rim and spokes */
        const int r = i == 0 ? 3 : 4;
        const int cx = x + (i == 0 ? 4 : 16);
        const int cy = ground - (i == 0 ? 1 : 2);
        pen_disc(pen, cx, cy, r, r, US_PAINT_DARK, US_PAINT_DARK);
        pen_disc(pen, cx, cy, r - 1, r - 1, sky, sky);
        pen_line(pen, cx - r, cy, cx + r, cy, US_PAINT_DARK);
        pen_line(pen, cx, cy - r, cx, cy + r, US_PAINT_DARK);
        pen_dot(pen, cx - 1, cy - 1, US_PAINT_DARK);
        pen_dot(pen, cx + 1, cy + 1, US_PAINT_DARK);
    }
    pen_disc(pen, x - 8, ground, 4, 3, US_PAINT_DARK, US_PAINT_DARK);           /* the bale, a round bump on the hill */
}

/* The branch hanging over from the top left, its twig, the clump of leaves at the upper right and the leaves that hang
 * (the painting's top left is at (x, y), it is w wide). */
static void branch(const RoomPen *pen, int x, int y, int w)
{
    pen_stroke(pen, x, y + 4, x + w * 40 / 100, y + 2, 2, US_PAINT_DARK);
    pen_stroke(pen, x + w * 20 / 100, y + 4, x + w * 28 / 100, y + 7, 1, US_PAINT_DARK);
    pen_stroke(pen, x + w * 42 / 100, y + 2, x + w * 58 / 100, y + 11, 1, US_PAINT_DARK);   /* the twig that droops towards the clump */
    pen_disc(pen, x + w - 11, y + 7, 11, 7, US_FOLIAGE, US_PAINT_DARK);         /* the clump, dense and dark */
    pen_disc(pen, x + w - 20, y + 4, 6, 4, US_FOLIAGE, US_PAINT_DARK);
    pen_disc(pen, x + w - 5, y + 12, 5, 4, US_FOLIAGE, US_PAINT_DARK);
    pen_box(pen, x + w - 14, y + 13, 4, 3, US_PAINT_DARK);                      /* leaves hanging below it */
    pen_box(pen, x + w - 25, y + 9, 3, 3, US_PAINT_DARK);
    pen_speckle(pen, x + w - 26, y, 26, 8, US_SKY_TOP, 26, 0x91cu);             /* light through the leaves */
    pen_speckle(pen, x + w - 22, y + 8, 22, 8, US_SKY_MID, 18, 0x91du);
    pen_disc(pen, x + 5, y + 4, 5, 2, US_FOLIAGE, US_PAINT_DARK);               /* a little foliage on the branch, at the left */
}

void room_upper_staircase_picture_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, 0, 0, w, h, BLACK_LO);                                         /* the frame, lit on its top and right */
    pen_run(pen, 0, w - 1, 0, BLACK_HI);
    pen_col(pen, w - 1, 0, h - 1, BLACK);
    pen_col(pen, 0, 1, h - 1, BLACK_DK);
    pen_box(pen, FRAME, FRAME, w - 2 * FRAME, h - 2 * FRAME, CREAM);            /* the cream linen mat, lit on top and right */
    pen_run(pen, FRAME, w - FRAME - 1, FRAME, CREAM_HI);
    pen_col(pen, w - FRAME - 1, FRAME, h - FRAME - 1, CREAM_HI);
    pen_run(pen, FRAME, w - FRAME - 1, h - FRAME - 1, CREAM_LO);
    pen_speckle(pen, FRAME, FRAME, w - 2 * FRAME, h - 2 * FRAME, CREAM_LO, 16, 0x91eu);

    const int ix = FRAME + MAT;
    const int iy = FRAME + MAT;
    const int iw = w - 2 * ix;
    const int ih = h - 2 * iy;
    const int ground = ih * 66 / 100;                                           /* the hill's top, a third from the bottom */
    const int horizon = ground - 1;
    pen_ramp(pen, ix, iy, iw, horizon * 55 / 100, US_SKY_TOP, US_SKY_MID, 4);   /* the sky: orange, paler in the middle... */
    pen_ramp(pen, ix, iy + horizon * 55 / 100, iw, horizon - horizon * 55 / 100 + 2, US_SKY_MID, US_SKY_HORIZON, 4);   /* ...amber at the horizon */
    pen_run(pen, ix + iw * 45 / 100, ix + iw - 2, iy + horizon * 60 / 100, US_CLOUD);   /* the thin clouds, on the right */
    pen_run(pen, ix + iw * 55 / 100, ix + iw - 1, iy + horizon * 60 / 100 + 1, US_CLOUD);
    pen_run(pen, ix + iw * 50 / 100, ix + iw - 3, iy + horizon * 84 / 100, US_CLOUD);
    pen_run(pen, ix + iw * 62 / 100, ix + iw - 1, iy + horizon * 84 / 100 + 1, US_CLOUD);

    for (int x = 0; x < iw; x++) {                                              /* the dark rolling hill across the bottom third */
        const int rise = (x > iw * 25 / 100 && x < iw * 70 / 100) ? 1 : 0;
        const int top = ground - rise + (x * 3 / iw);
        pen_box(pen, ix + x, iy + top, 1, ih - top, US_PAINT_DARK);
    }
    wagon(pen, ix + iw * 30 / 100, iy + ground, US_SKY_HORIZON);
    branch(pen, ix, iy, iw);
}
