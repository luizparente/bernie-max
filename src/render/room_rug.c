/*
 * room_rug.c - A rug lying on the floor strip: the grey shag one under the sofa (variant 0) and
 *   the patterned one under the table (variant 1). The strip is the floor seen a little from above,
 *   so a rug is a flat shape on it with a fringe, and it is painted straight on the floor.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

/* How far in from its edge a pixel of the rug is (0 outside), so the corners are round. */
static bool in_rug(const RoomPen *pen, int x, int y)
{
    const int cut = (x < 3 || x >= pen->w - 3) ? 1 : 0;
    return y >= cut && y < pen->h - cut;
}

static void shag(const RoomPen *pen)
{
    for (int y = 0; y < pen->h; y++) {
        for (int x = 0; x < pen->w; x++) {
            if (!in_rug(pen, x, y)) {
                continue;
            }
            const uint32_t n = hash2(x / 2, y, 0x5a9u) % 10u;                /* the tufts */
            uint32_t rgb = TUFT_LO;
            if (y < 4) {
                rgb = n < 6 ? TUFT_HI : TUFT;                                 /* the far edge catches light */
            } else if (y >= pen->h - 5) {
                rgb = n < 5 ? TUFT_DK : TUFT_LO;                              /* the near edge is in shade */
            } else {
                rgb = n < 2 ? TUFT_HI : (n < 6 ? TUFT : (n < 9 ? TUFT_LO : TUFT_DK));   /* light tufts, a few dark gaps between */
            }
            pen_dot(pen, x, y, rgb);
        }
    }
    /* A ragged edge: tufts that stick out. */
    for (int x = 3; x < pen->w - 3; x++) {
        const uint32_t n = hash2(x, 0, 0x5a8u);
        if (n % 3u == 0) {
            pen_dot(pen, x, pen->h - 1 + (int)(n % 2u) - 1, TUFT_DK);
        }
        if (n % 5u == 0) {
            pen_dot(pen, x, 0, TUFT);
        }
    }
}

/* A small diamond outlined in light, centred on (cx, cy). */
static void diamond(const RoomPen *pen, int cx, int cy, int r)
{
    for (int i = 0; i <= r; i++) {
        pen_dot(pen, cx - r + i, cy - i, SHAG_HI);
        pen_dot(pen, cx + r - i, cy - i, SHAG_HI);
        pen_dot(pen, cx - r + i, cy + i, SHAG_HI);
        pen_dot(pen, cx + r - i, cy + i, SHAG_HI);
    }
}

static void patterned(const RoomPen *pen)
{
    for (int y = 0; y < pen->h; y++) {
        for (int x = 0; x < pen->w; x++) {
            if (in_rug(pen, x, y)) {
                const bool border = x < 5 || x >= pen->w - 5 || y < 3 || y >= pen->h - 3;
                pen_dot(pen, x, y, border ? SHAG_DK : SHAG_LO);
            }
        }
    }
    pen_run(pen, 7, pen->w - 8, 4, SHAG);                                      /* a line inside the border */
    pen_run(pen, 7, pen->w - 8, pen->h - 5, SHAG);
    for (int cx = 18; cx < pen->w - 12; cx += 16) {                            /* a row of diamonds */
        diamond(pen, cx, pen->h / 2, 5);
        pen_dot(pen, cx, pen->h / 2, SHAG_HI);
    }
    pen_run(pen, 4, pen->w - 5, 0, SHAG);                                      /* the lit far edge */
    pen_run(pen, 4, pen->w - 5, pen->h - 1, SHAG_DK);                          /* the shaded near edge */
    for (int y = 3; y < pen->h - 3; y += 2) {                                  /* the fringe at both ends */
        pen_dot(pen, 1, y, CREAM);
        pen_dot(pen, 2, y, CREAM_LO);
        pen_dot(pen, pen->w - 2, y, CREAM);
        pen_dot(pen, pen->w - 3, y, CREAM_LO);
    }
}

void room_rug_paint(const RoomPen *pen, int variant)
{
    if (variant == 0) {
        shag(pen);
    } else {
        patterned(pen);
    }
}
