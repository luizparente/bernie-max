/*
 * room_picture.c - The framed painting over the table, after the real one on the user's wall: a
 *   snowy village at dusk in oils, in a thick pewter frame with a black liner and a wide cream linen
 *   mat. Inside, a lavender-grey sky, dark brown barns with snow on their roofs (a big gabled one with a
 *   chimney in the middle, a lean-to shed in front of it, a row of darker roofs behind at the left, a
 *   house with a balcony at the right), a big bare tree dusted with snow in front of the barn, a small
 *   one at the far right, a fence, and a snowy road with lilac snow banks in front.
 *
 *   It is drawn as it is (48 x 35, one pixel is one pixel): the frame 3 px, the liner 1, the mat 2, and
 *   the painting 36 x 23 inside, so every shape of it is placed by hand.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

/* The frame: pewter, brushed, with a dark liner next to the mat. */
#define PEW_HI   0xc3c5cfu
#define PEW      0x82848fu
#define PEW_LO   0x555762u
#define LINER    0x15141bu
#define MAT      0xe9e0c8u
#define MAT_LO   0xc9bfa4u

/* The painting: lilac sky, brown wood, lilac-white snow. */
#define SKY_TOP  0x8c87a2u
#define SKY_LOW  0xbab3cbu
#define PIC_SNOW_HI  0xe6e1f0u
#define PIC_SNOW     0xcdc6dfu
#define PIC_SNOW_LO  0xa59cbeu
#define PIC_SNOW_DK  0x8a80a6u
#define ROAD     0xa8a2b9u
#define WOOD_BR  0x4c372bu
#define WOOD_DKR 0x2f2320u
#define WOOD_LT  0x6e5240u
#define LAMP_AM  0xc29a55u
#define TWIG     0x5b4a58u

enum { FRAME = 3, MAT_W = 2, ART_X = 6, ART_Y = 6, ART_W = 36, ART_H = 23 };

/* The painting's own coordinates (0, 0 is its top left corner). */
static void dot(const RoomPen *pen, int x, int y, uint32_t rgb)
{
    pen_dot(pen, ART_X + x, ART_Y + y, rgb);
}

static void box(const RoomPen *pen, int x, int y, int w, int h, uint32_t rgb)
{
    pen_box(pen, ART_X + x, ART_Y + y, w, h, rgb);
}

static void run(const RoomPen *pen, int x0, int x1, int y, uint32_t rgb)
{
    pen_run(pen, ART_X + x0, ART_X + x1, ART_Y + y, rgb);
}

static void frame(const RoomPen *pen)
{
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, 0, 0, w, h, PEW);
    pen_speckle(pen, 0, 0, w, h, PEW_HI, 30, 0x91cu);                     /* the brushed, silvery grain */
    pen_speckle(pen, 0, 0, w, h, PEW_LO, 22, 0x91du);
    pen_run(pen, 0, w - 1, 0, PEW_HI);                                    /* lit on its top and right, dark on its foot and left */
    pen_col(pen, w - 1, 0, h - 1, PEW_HI);
    pen_run(pen, 0, w - 1, h - 1, PEW_LO);
    pen_col(pen, 0, 0, h - 1, PEW_LO);
    pen_box(pen, FRAME, FRAME, w - 2 * FRAME, h - 2 * FRAME, LINER);      /* the liner */
    pen_box(pen, FRAME + 1, FRAME + 1, w - 2 * FRAME - 2, h - 2 * FRAME - 2, MAT);   /* the mat */
    pen_run(pen, FRAME + 1, w - FRAME - 2, FRAME + 1, MAT_LO);            /* its bevel, in shade at the top and left */
    pen_col(pen, FRAME + 1, FRAME + 1, h - FRAME - 2, MAT_LO);
}

/* The sky and the ground, before anything stands on it. */
static void land(const RoomPen *pen)
{
    pen_ramp(pen, ART_X, ART_Y, ART_W, 15, SKY_TOP, SKY_LOW, 5);
    box(pen, 0, 14, ART_W, ART_H - 14, PIC_SNOW);                              /* the field */
    run(pen, 0, ART_W - 1, 14, PIC_SNOW_HI);
    box(pen, 0, 15, ART_W, 2, PIC_SNOW_HI);                                    /* the bank behind the road */
    for (int x = 0; x < ART_W; x++) {                                      /* the road, rising to the left */
        const int y = 17 + (x < 12 ? 0 : (x - 10) / 12);
        box(pen, x, y, 1, 2 + (ART_W - x) / 18, ROAD);
        dot(pen, x, y + 2 + (ART_W - x) / 18, PIC_SNOW_LO);
    }
    box(pen, 0, 20, ART_W, 3, PIC_SNOW_LO);                                    /* the foreground bank, shaded lilac */
    pen_speckle(pen, ART_X, ART_Y + 20, ART_W, 3, PIC_SNOW, 120, 0x91eu);
    pen_speckle(pen, ART_X, ART_Y + 20, ART_W, 3, PIC_SNOW_DK, 40, 0x91fu);
    box(pen, 24, 21, 12, 2, ROAD);                                         /* the dark road wedge at the corner */
    pen_speckle(pen, ART_X + 24, ART_Y + 21, 12, 2, PIC_SNOW_LO, 70, 0x920u);
}

/* The darker row of buildings behind, at the left: a snow roof, a dormer or two, the walls. */
static void back_row(const RoomPen *pen)
{
    box(pen, 0, 10, 10, 3, WOOD_DKR);
    for (int x = 0; x < 11; x++) {
        const int y = 9 - x * 3 / 10;
        box(pen, x, y, 1, 2, PIC_SNOW);
        dot(pen, x, y, PIC_SNOW_HI);
    }
    run(pen, 0, 8, 11, PIC_SNOW_LO);
    box(pen, 2, 8, 2, 2, WOOD_BR);
    dot(pen, 6, 7, WOOD_BR);
    dot(pen, 3, 12, LAMP_AM);
}

/* The big barn: a dark gable end, a chimney, and the long snow roof sloping down to the right. */
static void barn(const RoomPen *pen)
{
    box(pen, 9, 8, 9, 7, WOOD_BR);                                         /* the gable end */
    box(pen, 10, 7, 7, 1, WOOD_BR);
    box(pen, 11, 6, 5, 1, WOOD_BR);
    box(pen, 12, 5, 3, 1, WOOD_BR);
    dot(pen, 13, 4, WOOD_BR);
    box(pen, 12, 1, 2, 4, WOOD_DKR);                                       /* the chimney, snow on its cap */
    run(pen, 12, 13, 1, PIC_SNOW_HI);
    box(pen, 9, 8, 1, 7, WOOD_DKR);                                        /* the gable's shaded edge */
    dot(pen, 9, 7, PIC_SNOW);
    dot(pen, 10, 6, PIC_SNOW);
    dot(pen, 11, 5, PIC_SNOW_HI);
    dot(pen, 12, 4, PIC_SNOW_HI);
    box(pen, 18, 9, 10, 6, WOOD_BR);                                       /* the long wall under the roof */
    for (int x = 13; x <= 29; x++) {                                       /* the roof: lit snow over a lilac underside */
        const int y = 4 + (x - 13) * 5 / 16;
        box(pen, x, y, 1, 2, PIC_SNOW_HI);
        dot(pen, x, y + 2, PIC_SNOW);
        dot(pen, x, y + 3, PIC_SNOW_LO);
    }
    run(pen, 18, 27, 12, WOOD_DKR);                                        /* the eaves' shadow on the wall */
    dot(pen, 12, 10, LAMP_AM);
    dot(pen, 21, 13, LAMP_AM);
    dot(pen, 25, 13, LAMP_AM);
}

/* The house with the balcony at the right. */
static void balcony_house(const RoomPen *pen)
{
    box(pen, 26, 9, 6, 6, WOOD_BR);
    run(pen, 28, 30, 6, PIC_SNOW_HI);                                          /* its little snow roof */
    run(pen, 27, 31, 7, PIC_SNOW_HI);
    run(pen, 26, 32, 8, PIC_SNOW);
    run(pen, 26, 31, 11, WOOD_LT);                                         /* the balcony, with its rail */
    for (int x = 26; x <= 31; x += 2) {
        dot(pen, x, 10, WOOD_LT);
    }
    box(pen, 29, 12, 2, 3, WOOD_DKR);                                      /* the door */
    dot(pen, 27, 13, LAMP_AM);
}

/* The lean-to shed in front of the barn, at the left: a pale snow roof, a dark wall. */
static void shed(const RoomPen *pen)
{
    box(pen, 6, 12, 8, 3, WOOD_BR);
    run(pen, 6, 13, 12, WOOD_DKR);
    box(pen, 7, 9, 8, 3, PIC_SNOW);                                            /* the roof */
    box(pen, 5, 11, 2, 1, PIC_SNOW);
    run(pen, 7, 14, 9, PIC_SNOW_HI);
    run(pen, 5, 14, 11, PIC_SNOW_LO);
    dot(pen, 6, 10, PIC_SNOW);
    dot(pen, 12, 13, LAMP_AM);
}

/* A bare tree dusted with snow: a trunk and twigs, and a loose cloud of lilac-white branches over them. */
static void tree(const RoomPen *pen, int cx, int top, int base, int half, int rows, uint32_t salt)
{
    box(pen, cx, top + rows - 2, 1, base - (top + rows - 2), WOOD_DKR);      /* the trunk */
    for (int r = 0; r < rows; r++) {
        const int span = half - (r < rows / 3 ? (rows / 3 - r) : 0) - (r > rows - 3 ? r - rows + 3 : 0);
        for (int x = cx - span; x <= cx + span; x++) {
            const uint32_t h = hash2(x, r, salt) % 8u;
            if (h < 5) {
                dot(pen, x, top + r, h < 1 ? PIC_SNOW_HI : (h < 3 ? PIC_SNOW_LO : PIC_SNOW_DK));
            } else if (h < 6) {
                dot(pen, x, top + r, TWIG);
            }
        }
    }
    dot(pen, cx, top + rows - 3, WOOD_DKR);
}

/* The fence along the road: posts with rails, snow on top. */
static void fence(const RoomPen *pen, int x0, int x1, int y)
{
    run(pen, x0, x1, y + 1, TWIG);
    for (int x = x0; x <= x1; x += 3) {
        dot(pen, x, y, PIC_SNOW_HI);
        dot(pen, x, y + 1, WOOD_BR);
        dot(pen, x, y + 2, WOOD_BR);
    }
}

void room_picture_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    frame(pen);
    land(pen);
    back_row(pen);
    barn(pen);
    balcony_house(pen);
    shed(pen);
    fence(pen, 0, 9, 14);
    fence(pen, 15, 24, 14);
    tree(pen, 33, 4, 14, 2, 8, 0x1a1u);                                    /* the small one at the far right */
    tree(pen, 21, 1, 15, 4, 11, 0x1a2u);                                   /* the big one, in front of the barn */
}
