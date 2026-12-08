/*
 * room_pillow.c - The four pillows on the sofa: the cream cable-knit one (variant 0), the one that
 *   says HO HO HO under a Santa hat (1), the one with a snowy house on it (2) and the plain cream
 *   one (3). Each sits on the seat with a flat foot and soft shoulders.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

/* The body of a pillow: its colour, lit on the right, shaded on the left, piped at the edge. */
static void body(const RoomPen *pen, uint32_t hi, uint32_t mid, uint32_t lo, uint32_t pipe)
{
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, 2, 0, w - 4, h, mid);                                  /* shoulders cut: a soft top */
    pen_box(pen, 0, 3, w, h - 3, mid);
    pen_box(pen, 1, 1, w - 2, h - 1, mid);
    pen_col(pen, w - 2, 2, h - 2, hi);                                  /* lit right side */
    pen_col(pen, w - 3, 3, h - 3, hi);
    pen_run(pen, 3, w - 4, 0, hi);                                      /* lit top edge */
    pen_col(pen, 0, 4, h - 1, lo);                                      /* shaded left side */
    pen_col(pen, 1, 3, h - 2, lo);
    pen_run(pen, 1, w - 2, h - 1, pipe);                                /* the foot, piped */
    pen_dot(pen, 1, 1, lo);
    pen_dot(pen, w - 2, 1, hi);
}

static void knit(const RoomPen *pen)
{
    body(pen, CREAM_HI, CREAM, CREAM_LO, CREAM_DK);
    for (int cable = 0; cable < 3; cable++) {                           /* three cables, each a plait */
        const int x = 6 + cable * 8;
        for (int y = 3; y < pen->h - 3; y++) {
            const int turn = (y / 3) % 2;
            pen_dot(pen, x + turn, y, CREAM_DK);
            pen_dot(pen, x + 1 - turn, y, CREAM_HI);
            pen_dot(pen, x + 2, y, CREAM_LO);
        }
    }
}

/* A letter of the pillow's slogan, 3 wide, 5 tall: H or O. */
static void letter(const RoomPen *pen, int x, int y, bool h)
{
    pen_col(pen, x, y, y + 4, RED);
    pen_col(pen, x + 2, y, y + 4, RED);
    if (h) {
        pen_dot(pen, x + 1, y + 2, RED);
    } else {
        pen_dot(pen, x + 1, y, RED);
        pen_dot(pen, x + 1, y + 4, RED);
    }
}

static void ho_ho_ho(const RoomPen *pen)
{
    body(pen, WHITE_HI, WHITE, WHITE_LO, WHITE_DK);
    const int cx = pen->w / 2;
    /* The hat: red, with a white band and bobble, tilted over to the right. */
    for (int y = 0; y < 7; y++) {
        pen_run(pen, cx - 6 + y / 2, cx + 4 - y / 3, 3 + y, y < 3 ? RED_HI : RED);
    }
    pen_run(pen, cx - 7, cx + 5, 10, WHITE_HI);
    pen_run(pen, cx - 7, cx + 5, 9, CREAM);
    pen_box(pen, cx + 4, 1, 3, 3, WHITE_HI);
    /* Three lines of it. */
    for (int line = 0; line < 3; line++) {
        letter(pen, cx - 4, 12 + line * 6, true);
        letter(pen, cx + 1, 12 + line * 6, false);
    }
}

static void house(const RoomPen *pen)
{
    body(pen, WHITE_HI, WHITE, WHITE_LO, WHITE_DK);
    pen_box(pen, 4, 18, pen->w - 8, 6, SNOW);                           /* the snow */
    pen_box(pen, 4, 18, pen->w - 8, 1, SNOW_HI);
    pen_box(pen, 8, 12, 12, 8, RED);                                    /* the house */
    pen_col(pen, 19, 12, 19, RED_HI);
    pen_col(pen, 8, 12, 19, RED_LO);
    for (int i = 0; i < 6; i++) {                                       /* its roof, snowy */
        pen_run(pen, 7 + i, 20 - i, 11 - i, i == 5 ? SNOW_HI : PLUM);
    }
    pen_run(pen, 8, 19, 11, SNOW);
    pen_box(pen, 12, 15, 3, 4, GOLD);                                   /* a lit window */
    pen_box(pen, 16, 15, 2, 2, GOLD_HI);
    for (int i = 0; i < 5; i++) {                                       /* a pine beside it */
        pen_run(pen, 24 - i, 24 + i, 7 + i * 3, PINE);
        pen_run(pen, 24 - i, 24 + i, 8 + i * 3, PINE_LO);
    }
    pen_dot(pen, 25, 9, SNOW_HI);
    pen_dot(pen, 5, 5, GOLD_HI);                                        /* a flake or two */
    pen_dot(pen, 22, 4, SNOW_HI);
}

static void plain(const RoomPen *pen)
{
    body(pen, CREAM_HI, CREAM, CREAM_LO, CREAM_DK);
    pen_disc(pen, pen->w / 2, pen->h / 2, 2, 2, CREAM_DK, CREAM_DK);      /* a button */
    pen_dot(pen, pen->w / 2 + 1, pen->h / 2 - 1, CREAM_LO);
    pen_run(pen, 4, pen->w - 5, 3, CREAM_LO);                           /* the stitched seam round the edge */
    pen_run(pen, 4, pen->w - 5, pen->h - 4, CREAM_LO);
    pen_col(pen, 3, 5, pen->h - 5, CREAM_LO);
    pen_col(pen, pen->w - 4, 5, pen->h - 5, CREAM);
}

void room_pillow_paint(const RoomPen *pen, int variant)
{
    switch (variant) {
    case 0:
        knit(pen);
        break;
    case 1:
        ho_ho_ho(pen);
        break;
    case 2:
        house(pen);
        break;
    default:
        plain(pen);
        break;
    }
}
