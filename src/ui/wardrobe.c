#include "ui/wardrobe.h"

#include "ui/menu.h"

const SquareGrid k_wardrobe_grid = { .sections = OUTFIT_PIECES, .count = outfit_count, .heading_h = 14, .view_h = 136 };

void wardrobe_open(SquareCursor *cursor, const Outfit *outfit)
{
    squares_open(&k_wardrobe_grid, cursor, OUTFIT_HAT, outfit->worn[OUTFIT_HAT]);
}

unsigned wardrobe_update(SquareCursor *cursor, Outfit *outfit, bool beaten, const Input *input)
{
    if (squares_update(&k_wardrobe_grid, cursor, input)) {
        return MENU_EVENT_MOVE;
    }
    if (menu_input_chooses(input)) {
        if (!beaten && outfit_needs_the_end(cursor->section, cursor->index)) {
            return MENU_EVENT_REFUSE;
        }
        outfit_wear(outfit, cursor->section, cursor->index);
        return MENU_EVENT_CHOOSE;
    }
    return 0u;
}
