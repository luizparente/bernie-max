#include "ui/wardrobe.h"

#include "ui/menu.h"

/* ---- The layout ---------------------------------------------------------------- */

static int rows_of(int piece)
{
    return (outfit_count(piece) + WARDROBE_COLS - 1) / WARDROBE_COLS;
}

int wardrobe_heading_y(int piece)
{
    int y = 0;
    for (int above = 0; above < piece; above++) {
        y += WARDROBE_HEADING_H + rows_of(above) * WARDROBE_PITCH + WARDROBE_SECTION_GAP;
    }
    return y;
}

Rect wardrobe_cell(int piece, int index)
{
    const int x = WARDROBE_MARGIN + index % WARDROBE_COLS * WARDROBE_PITCH;
    const int y = wardrobe_heading_y(piece) + WARDROBE_HEADING_H + index / WARDROBE_COLS * WARDROBE_PITCH;
    return (Rect){ (float)x, (float)y, (float)WARDROBE_CELL, (float)WARDROBE_CELL };
}

int wardrobe_height(void)
{
    return wardrobe_heading_y(OUTFIT_PIECES) - WARDROBE_SECTION_GAP;
}

int wardrobe_scroll_max(void)
{
    const int over = wardrobe_height() - WARDROBE_VIEW_H;
    return over > 0 ? over : 0;
}

/* Where the window has to be for the cursor's row to be seen whole, with its heading when it is a piece's first row: `scroll` if it is already. */
static int scroll_for(const Wardrobe *wardrobe, int scroll)
{
    const int cell_y = (int)wardrobe_cell(wardrobe->piece, wardrobe->index).y;
    const int top = wardrobe->index < WARDROBE_COLS ? wardrobe_heading_y(wardrobe->piece) : cell_y - WARDROBE_MARGIN;
    const int bottom = cell_y + WARDROBE_PITCH;
    if (top < scroll) {
        scroll = top;
    } else if (bottom > scroll + WARDROBE_VIEW_H) {
        scroll = bottom - WARDROBE_VIEW_H;
    }
    return scroll > wardrobe_scroll_max() ? wardrobe_scroll_max() : scroll;
}

/* ---- The cursor ------------------------------------------------------------------ */

void wardrobe_open(Wardrobe *wardrobe, const Outfit *outfit)
{
    *wardrobe = (Wardrobe){ .piece = OUTFIT_SHIRT, .index = outfit->worn[OUTFIT_SHIRT] };
    wardrobe->scroll = scroll_for(wardrobe, 0);
}

/* Along the row, round its ends (the last row of a piece may be short). */
static void move_along(Wardrobe *wardrobe, int step)
{
    const int first = wardrobe->index - wardrobe->index % WARDROBE_COLS;
    const int left = outfit_count(wardrobe->piece) - first;
    const int length = left < WARDROBE_COLS ? left : WARDROBE_COLS;
    wardrobe->index = first + (wardrobe->index - first + step + length) % length;
}

/* To the next row, of this piece or of the next one, in the same column (or the last there is). */
static void move_rows(Wardrobe *wardrobe, int step)
{
    const int col = wardrobe->index % WARDROBE_COLS;
    int row = wardrobe->index / WARDROBE_COLS + step;
    if (row < 0 || row >= rows_of(wardrobe->piece)) {
        wardrobe->piece = (wardrobe->piece + step + OUTFIT_PIECES) % OUTFIT_PIECES;
        row = step > 0 ? 0 : rows_of(wardrobe->piece) - 1;
    }
    const int last = outfit_count(wardrobe->piece) - 1;
    const int index = row * WARDROBE_COLS + col;
    wardrobe->index = index < last ? index : last;
}

unsigned wardrobe_update(Wardrobe *wardrobe, Outfit *outfit, const Input *input)
{
    unsigned events = 0;
    if (input_was_pressed(input, BUTTON_UP)) {
        move_rows(wardrobe, -1);
        events = MENU_EVENT_MOVE;
    } else if (input_was_pressed(input, BUTTON_DOWN)) {
        move_rows(wardrobe, 1);
        events = MENU_EVENT_MOVE;
    } else if (input_was_pressed(input, BUTTON_LEFT)) {
        move_along(wardrobe, -1);
        events = MENU_EVENT_MOVE;
    } else if (input_was_pressed(input, BUTTON_RIGHT)) {
        move_along(wardrobe, 1);
        events = MENU_EVENT_MOVE;
    } else if (menu_input_chooses(input)) {
        outfit->worn[wardrobe->piece] = wardrobe->index;
        events = MENU_EVENT_CHOOSE;
    }

    /* The window glides after the cursor, a quarter of the way each tick and at least a pixel. */
    const int away = scroll_for(wardrobe, wardrobe->scroll) - wardrobe->scroll;
    wardrobe->scroll += away / 4 != 0 ? away / 4 : (away > 0) - (away < 0);
    return events;
}
