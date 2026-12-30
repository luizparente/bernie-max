#include "ui/squares.h"

/* ---- The layout ---------------------------------------------------------------- */

static int rows_of(const SquareGrid *grid, int section)
{
    return (grid->count(section) + SQUARES_COLS - 1) / SQUARES_COLS;
}

int squares_heading_y(const SquareGrid *grid, int section)
{
    int y = 0;
    for (int above = 0; above < section; above++) {
        y += grid->heading_h + rows_of(grid, above) * SQUARES_PITCH + SQUARES_SECTION_GAP;
    }
    return y;
}

Rect squares_cell(const SquareGrid *grid, int section, int index)
{
    const int x = SQUARES_MARGIN + index % SQUARES_COLS * SQUARES_PITCH;
    const int y = squares_heading_y(grid, section) + grid->heading_h + index / SQUARES_COLS * SQUARES_PITCH;
    return (Rect){ (float)x, (float)y, (float)SQUARES_CELL, (float)SQUARES_CELL };
}

int squares_height(const SquareGrid *grid)
{
    return squares_heading_y(grid, grid->sections) - SQUARES_SECTION_GAP;
}

int squares_scroll_max(const SquareGrid *grid)
{
    const int over = squares_height(grid) - grid->view_h;
    return over > 0 ? over : 0;
}

/* Where the window has to be for the cursor's row to be seen whole, with its heading when it is a section's first row: where it is, if it is already. */
static int scroll_for(const SquareGrid *grid, const SquareCursor *cursor)
{
    int scroll = cursor->scroll;
    const int cell_y = (int)squares_cell(grid, cursor->section, cursor->index).y;
    const int top = cursor->index < SQUARES_COLS ? squares_heading_y(grid, cursor->section) : cell_y - SQUARES_MARGIN;
    const int bottom = cell_y + SQUARES_PITCH;
    if (top < scroll) {
        scroll = top;
    } else if (bottom > scroll + grid->view_h) {
        scroll = bottom - grid->view_h;
    }
    const int most = squares_scroll_max(grid);
    return scroll > most ? most : scroll;
}

/* ---- The cursor ------------------------------------------------------------------ */

void squares_open(const SquareGrid *grid, SquareCursor *cursor, int section, int index)
{
    *cursor = (SquareCursor){ .section = section, .index = index };
    cursor->scroll = scroll_for(grid, cursor);
}

/* Along the row, round its ends (the last row of a section may be short). */
static void move_along(const SquareGrid *grid, SquareCursor *cursor, int step)
{
    const int first = cursor->index - cursor->index % SQUARES_COLS;
    const int left = grid->count(cursor->section) - first;
    const int length = left < SQUARES_COLS ? left : SQUARES_COLS;
    cursor->index = first + (cursor->index - first + step + length) % length;
}

/* To the next row, of this section or of the next one, in the same column (or the last there is). */
static void move_rows(const SquareGrid *grid, SquareCursor *cursor, int step)
{
    const int col = cursor->index % SQUARES_COLS;
    int row = cursor->index / SQUARES_COLS + step;
    if (row < 0 || row >= rows_of(grid, cursor->section)) {
        cursor->section = (cursor->section + step + grid->sections) % grid->sections;
        row = step > 0 ? 0 : rows_of(grid, cursor->section) - 1;
    }
    const int last = grid->count(cursor->section) - 1;
    const int index = row * SQUARES_COLS + col;
    cursor->index = index < last ? index : last;
}

bool squares_update(const SquareGrid *grid, SquareCursor *cursor, const Input *input)
{
    bool moved = true;
    if (input_was_pressed(input, BUTTON_UP)) {
        move_rows(grid, cursor, -1);
    } else if (input_was_pressed(input, BUTTON_DOWN)) {
        move_rows(grid, cursor, 1);
    } else if (input_was_pressed(input, BUTTON_LEFT)) {
        move_along(grid, cursor, -1);
    } else if (input_was_pressed(input, BUTTON_RIGHT)) {
        move_along(grid, cursor, 1);
    } else {
        moved = false;
    }

    /* The window glides after the cursor, a quarter of the way each tick and at least a pixel. */
    const int away = scroll_for(grid, cursor) - cursor->scroll;
    cursor->scroll += away / 4 != 0 ? away / 4 : (away > 0) - (away < 0);
    return moved;
}
