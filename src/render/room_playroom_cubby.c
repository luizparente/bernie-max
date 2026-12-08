/*
 * room_playroom_cubby.c - The long low storage unit of light birch: two rows of ten square cubbies, the left ones holding
 *   books and boxes, the right ones colour-coded plastic bins (teal, green, blue) with their handles.
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define CUBE 16                 /* one cubby, frame included */
#define CUBES 10                /* the unit is this many cubbies long, in two rows */

/* One cell: the empty back (a darker wood, lit from above), then what is in it. */
static void cell(const RoomPen *pen, int cx, int cy, char what)
{
    const int x = cx * CUBE;
    const int y = cy * CUBE;
    pen_box(pen, x + 2, y + 2, CUBE - 4, CUBE - 4, BIRCH_LO);
    pen_run(pen, x + 2, x + CUBE - 3, y + 2, BIRCH_DK);
    pen_box(pen, x + 2, y + 3, CUBE - 4, 1, BIRCH_DK);
    static const uint32_t k_spine[5] = { 0xd9483f, 0xf2bd34, 0x4d8bc9, 0x72b650, 0xf0dcb6 };
    switch (what) {
    case 'k':                                                           /* books standing in a row */
        for (int i = 0; i < 4; i++) {
            const int h = 8 - (i % 2);
            pen_box(pen, x + 3 + i * 3, y + CUBE - 2 - h, 3, h, k_spine[(cx + cy + i) % 5]);
            pen_col(pen, x + 3 + i * 3, y + CUBE - 2 - h, y + CUBE - 3, BLACK_LO);
        }
        break;
    case 'x':                                                           /* a cardboard box, lid and all */
        pen_box(pen, x + 3, y + 5, CUBE - 6, CUBE - 7, WICKER);
        pen_box(pen, x + 3, y + 5, CUBE - 6, 3, WICKER_HI);
        pen_run(pen, x + 3, x + CUBE - 4, y + CUBE - 3, WICKER_LO);
        pen_box(pen, x + 6, y + 9, 4, 2, WICKER_DK);
        break;
    case 't':
    case 'g':
    case 'b': {                                                         /* a plastic bin: a drawer with a handle */
        const bool teal = what == 't';
        const bool green = what == 'g';
        const uint32_t hi = teal ? BIN_TEAL_HI : (green ? BIN_GREEN_HI : BIN_BLUE_HI);
        const uint32_t mid = teal ? BIN_TEAL : (green ? BIN_GREEN : BIN_BLUE);
        const uint32_t lo = teal ? BIN_TEAL_LO : (green ? BIN_GREEN_LO : BIN_BLUE_LO);
        pen_box(pen, x + 2, y + 3, CUBE - 4, CUBE - 5, mid);
        pen_run(pen, x + 2, x + CUBE - 3, y + 3, hi);
        pen_col(pen, x + CUBE - 3, y + 3, y + CUBE - 3, hi);
        pen_run(pen, x + 2, x + CUBE - 3, y + CUBE - 3, lo);
        pen_box(pen, x + 5, y + 6, 6, 3, lo);                           /* the handle's slot */
        pen_run(pen, x + 5, x + 10, y + 9, hi);
        break;
    }
    default:                                                            /* empty: a cube of shadow in one corner */
        pen_box(pen, x + 2, y + 4, 2, CUBE - 6, BIRCH_DK);
        break;
    }
}

void room_playroom_cubby_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    static const char *const k_rows[2] = { "kexktgbtgb", "ekxegbtgbt" };
    pen_box(pen, 0, 0, pen->w, pen->h, BIRCH);                          /* the frame: every divider and the sides */
    pen_run(pen, 0, pen->w - 1, 0, BIRCH_HI);
    pen_run(pen, 0, pen->w - 1, 1, BIRCH_HI);
    pen_run(pen, 0, pen->w - 1, CUBE - 1, BIRCH_LO);                    /* the shelf between the rows */
    pen_run(pen, 0, pen->w - 1, pen->h - 1, BIRCH_DK);
    for (int row = 0; row < 2; row++) {
        for (int col = 0; col < CUBES; col++) {
            cell(pen, col, row, k_rows[row][col]);
        }
    }
    for (int col = 1; col < CUBES; col++) {                             /* the dividers' lit edge */
        pen_col(pen, col * CUBE + 1, 2, pen->h - 2, BIRCH_HI);
    }
}
