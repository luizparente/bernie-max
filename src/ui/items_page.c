#include "ui/items_page.h"

#include "ui/menu.h"

static int count_of(int section)
{
    (void)section;                  /* (there is only the one) */
    return STAGE_ITEM_COUNT;
}

const SquareGrid k_items_grid = { .sections = 1, .count = count_of, .heading_h = SQUARES_MARGIN, .view_h = 129 };

void items_page_open(SquareCursor *cursor, const ItemBag *bag)
{
    squares_open(&k_items_grid, cursor, 0, (int)bag->held);
}

unsigned items_page_update(SquareCursor *cursor, ItemBag *bag, const Input *input)
{
    if (squares_update(&k_items_grid, cursor, input)) {
        return MENU_EVENT_MOVE;
    }
    if (menu_input_chooses(input)) {
        if (!item_bag_has(bag, cursor->index)) {
            return MENU_EVENT_REFUSE;
        }
        bag->held = (StageItem)cursor->index;
        return MENU_EVENT_CHOOSE;
    }
    return 0u;
}
