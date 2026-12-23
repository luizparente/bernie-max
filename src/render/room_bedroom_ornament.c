/*
 * room_bedroom_ornament.c - The little things that stand on the shelf over the bed and on the bedside table. Each
 *   stands on the bottom of its box: 0 a row of three little houses (cream, pitched roofs, a lit window),
 *   1 a radio (dark, a speaker grille, a dial and a knob), 2 a small figure (a gnome in a red hat), 3 a lamp (a
 *   black base, a cream shade) and 4 a stack of two books.
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"
#include "render/room_colors.h"

/* A house of `w` x `h` at x, standing on the box's bottom: a pitched roof over cream walls, a lit window. */
static void house(const RoomPen *pen, int x, int w, int h, uint32_t roof)
{
    const int base = pen->h;
    const int wall = h * 3 / 5;
    pen_box(pen, x, base - wall, w, wall, CREAM);
    pen_col(pen, x + w - 1, base - wall, base - 1, CREAM_HI);
    pen_col(pen, x, base - wall, base - 1, CREAM_LO);
    for (int i = 0; i < h - wall; i++) {                                  /* the roof, a step wider at each row */
        const int inset = i * w / (2 * (h - wall));
        pen_run(pen, x - 1 + inset, x + w - inset, base - wall - 1 - i, roof);
    }
    pen_box(pen, x + w / 2 - 1, base - wall + 2, 2, 2, LIGHT_WARM);
}

static void houses(const RoomPen *pen)
{
    house(pen, 0, 10, 13, BARN_LO);
    house(pen, 11, 11, 14, PLUM);
    house(pen, 23, 7, 10, BLACK);
}

static void radio(const RoomPen *pen)
{
    const int w = pen->w;
    const int h = pen->h;
    pen_round(pen, 0, 0, w, h, BLACK);
    pen_run(pen, 1, w - 2, 0, BLACK_HI);
    pen_col(pen, 0, 2, h - 2, BLACK_LO);
    pen_box(pen, 2, 3, 9, h - 5, BLACK_LO);                                /* the speaker grille */
    for (int y = 4; y < h - 2; y += 2) {
        pen_run(pen, 3, 9, y, BLACK_HI);
    }
    pen_box(pen, 13, 3, 6, 3, LIGHT_WARM);                                 /* the dial */
    pen_dot(pen, 15, 4, BARN);
    pen_disc(pen, 16, 9, 1, 1, WHITE, WHITE_LO);                           /* the knob */
    pen_run(pen, 3, w - 4, 1, BLACK_HI);                                   /* its carrying handle's highlight */
}

static void figure(const RoomPen *pen)
{
    const int w = pen->w;
    pen_box(pen, 1, 9, w - 2, 6, RED);                                     /* the coat */
    pen_col(pen, w - 2, 9, 14, RED_HI);
    pen_col(pen, 1, 9, 14, RED_LO);
    pen_box(pen, 1, 13, w - 2, 2, BLACK_LO);                               /* the boots */
    pen_box(pen, 2, 7, w - 4, 4, WHITE);                                   /* the beard */
    pen_box(pen, 3, 5, w - 6, 2, 0xf0b890);                                /* the face */
    pen_round(pen, 1, 0, w - 2, 5, RED);                                   /* the hat */
    pen_col(pen, w - 2, 1, 4, RED_HI);
    pen_dot(pen, w / 2, 0, WHITE);
}

static void lamp(const RoomPen *pen)
{
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, w / 2 - 1, 8, 2, h - 10, BLACK);                          /* the stem */
    pen_box(pen, 1, h - 3, w - 2, 3, BLACK);                               /* the base */
    pen_run(pen, 1, w - 2, h - 3, BLACK_HI);
    for (int y = 0; y < 8; y++) {                                          /* the shade: wider at the foot */
        const int inset = (7 - y) / 3;
        pen_run(pen, inset, w - 1 - inset, y, y % 4 == 0 ? CREAM_HI : CREAM);
        pen_dot(pen, w - 1 - inset, y, CREAM_HI);
        pen_dot(pen, inset, y, CREAM_LO);
    }
    pen_run(pen, 0, w - 1, 8, CREAM_LO);
    pen_lamp(pen, w / 2, 6, LIGHT_WARM);
}

static void books(const RoomPen *pen)
{
    const int w = pen->w;
    pen_box(pen, 0, 4, w, 4, TL_LO);                                       /* the bottom book */
    pen_run(pen, 0, w - 1, 4, TL);
    pen_run(pen, 0, w - 1, 7, TL_DK);
    pen_box(pen, 2, 0, w - 5, 4, PK_LO);                                   /* the one on it, a little back */
    pen_run(pen, 2, w - 4, 0, PK);
    pen_col(pen, w - 4, 0, 3, PK_HI);
    pen_dot(pen, 5, 5, GOLD);
}

void room_bedroom_ornament_paint(const RoomPen *pen, int variant)
{
    switch (variant) {
    case 0:
        houses(pen);
        break;
    case 1:
        radio(pen);
        break;
    case 2:
        figure(pen);
        break;
    case 3:
        lamp(pen);
        break;
    default:
        books(pen);
        break;
    }
}
