/*
 * options.h - The options menu: OPTIONS of the start menu (menu.h) and of the pause menu (pause.h)
 * both open this same one, over whatever they show, and get the player back when it is closed.
 *
 * It is a list of entries, each a page of its own: WARDROBE (wardrobe.h) and ITEMS (items_page.h). Another
 * option is a row in OptionsItem, its label, and the page it opens. `outfit` is what Bernie wears and `items`
 * what he has found, with the one in his hand (and `beaten`, whether the game is): the owner sets them when the menu they belong to is made, and
 * watches them for a change (main.c, which has his pictures repainted, his hand filled and the save file
 * written). No SDL.
 */
#ifndef BERNIE_OPTIONS_H
#define BERNIE_OPTIONS_H

#include <stdbool.h>

#include "core/input.h"
#include "items/stage_item.h"
#include "player/outfit.h"
#include "ui/items_page.h"
#include "ui/wardrobe.h"

typedef enum OptionsItem {
    OPTIONS_ITEM_WARDROBE,
    OPTIONS_ITEM_ITEMS,
    OPTIONS_ITEM_COUNT
} OptionsItem;

typedef enum OptionsScreen {
    OPTIONS_CLOSED,
    OPTIONS_LIST,
    OPTIONS_WARDROBE,
    OPTIONS_ITEMS
} OptionsScreen;

typedef struct OptionsMenu {
    OptionsScreen screen;
    int selected;               /* an OptionsItem */
    int ticks;                  /* since the page on the screen was opened */
    SquareCursor wardrobe;      /* the cursor of each page */
    SquareCursor items_page;
    Outfit outfit;              /* what he wears */
    bool beaten;                /* the game is: the costumes are his to wear (world/unlocks.h) */
    ItemBag items;              /* what he has found, and what is in his hand */
    unsigned events;            /* MENU_EVENT_* of the last update (menu.h) */
} OptionsMenu;

/* Opens it on its list. `outfit` and `items` are left as they are. */
void options_open(OptionsMenu *options);

/*
 * One tick while open. `escape` (Esc went down) goes back a page: from the
 * wardrobe or the items to the list, and from the list out (OPTIONS_CLOSED).
 */
void options_update(OptionsMenu *options, const Input *input, bool escape);

const char *options_label(int item);

#endif /* BERNIE_OPTIONS_H */
