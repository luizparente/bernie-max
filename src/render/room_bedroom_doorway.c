/*
 * room_bedroom_doorway.c - The bedroom's doorway to the landing: a white frame, and through it the warm landing wall,
 *   a blue spill of light from downstairs, and the banister: a stained handrail running down to the newel post, and
 *   its balusters. (The door itself, standing open, is its own piece: room_bedroom_door.c.)
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"
#include "render/room_colors.h"
#include "render/soft_glow.h"

#define TRIM 6                  /* the frame's width at the sides... */
#define LINTEL 7                /* ...and at the top */
#define SPILL 0x8db4dc          /* the light that comes up the stairs */

/* The handrail's height at x of the piece: it runs down to the right. */
static int rail_y(int x)
{
    return 52 + (x - TRIM) * 22 / 50;
}

void room_bedroom_doorway_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    const int in_w = w - 2 * TRIM;
    const int in_h = h - LINTEL;

    /* The landing wall beyond: lighter than the bedroom's, warm. */
    pen_ramp(pen, TRIM, LINTEL, in_w, in_h, LN_HI, LN_LO, 5);
    pen_speckle(pen, TRIM, LINTEL, in_w, in_h, LN_LO, 8, 0xd001u);
    /* The cool light up the stairwell, fading out from the wall's bottom corner. */
    for (int y = h - 38; y < h; y++) {
        for (int x = TRIM; x < w - TRIM; x++) {
            const float f = (float)(y - (h - 38)) / 38.0f * (1.0f - (float)(x - TRIM) / (float)in_w * 0.6f);
            const int alpha = soft_glow_alpha(f, 170.0f, pen->wx + x, pen->wy + y);
            if (alpha > 0) {
                pen_dot(pen, x, y, rgb_mix(pen_peek(pen, x, y), SPILL, alpha));
            }
        }
    }

    /* The banister: balusters under the sloping rail, then the rail, then the newel post at the end of it. */
    for (int x = TRIM + 3; x < w - TRIM - 10; x += 6) {
        pen_box(pen, x, rail_y(x), 2, h - 5 - rail_y(x), BARN);
        pen_col(pen, x + 1, rail_y(x), h - 6, BARN_HI);
        pen_col(pen, x, rail_y(x) + 6, h - 6, BARN_LO);
    }
    pen_stroke(pen, TRIM, rail_y(TRIM), w - TRIM - 10, rail_y(w - TRIM - 10), 4, BARN);
    pen_stroke(pen, TRIM, rail_y(TRIM) - 1, w - TRIM - 10, rail_y(w - TRIM - 10) - 1, 1, BARN_HI);
    pen_stroke(pen, TRIM, rail_y(TRIM) + 2, w - TRIM - 10, rail_y(w - TRIM - 10) + 2, 1, BARN_LO);
    pen_box(pen, w - TRIM - 11, 38, 7, h - 38 - 3, BARN);                         /* the newel post */
    pen_col(pen, w - TRIM - 5, 40, h - 5, BARN_HI);
    pen_col(pen, w - TRIM - 11, 40, h - 5, BARN_LO);
    pen_box(pen, w - TRIM - 12, 36, 9, 3, BARN_HI);                               /* its cap */
    pen_run(pen, w - TRIM - 12, w - TRIM - 4, 38, BARN_DK);
    pen_box(pen, TRIM, h - 4, in_w, 4, BARN_LO);                                  /* the landing's floor board */
    pen_run(pen, TRIM, w - TRIM - 1, h - 4, BARN);

    /* The frame: white, lit from the upper right, with a shadow where it meets the wall. */
    pen_box(pen, 0, 0, w, LINTEL, WF);
    pen_box(pen, 0, 0, TRIM, h, WF);
    pen_box(pen, w - TRIM, 0, TRIM, h, WF);
    pen_run(pen, 0, w - 1, 0, WF_HI);
    pen_col(pen, w - 1, 0, h - 1, WF_HI);
    pen_col(pen, w - TRIM, LINTEL, h - 1, WF_HI);
    pen_col(pen, TRIM - 1, LINTEL, h - 1, WF_LO);
    pen_col(pen, 0, 1, h - 1, WF_LO);
    pen_run(pen, TRIM, w - TRIM - 1, LINTEL - 1, WF_LO);
    pen_run(pen, TRIM, w - TRIM - 1, LINTEL, WF_DK);
}
