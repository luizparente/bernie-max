/*
 * options.h - The options menu: OPTIONS of the start menu (menu.h) and of the pause menu (pause.h)
 * both open this same one, over whatever they show, and get the player back when it is closed.
 *
 * It is a list of entries, each a page of its own; there is one so far, WARDROBE (wardrobe.h). Another
 * option is a row in OptionsItem, its label, and the page it opens. `outfit` is what Bernie wears: the
 * owner sets it when the menu it belongs to is made, and watches it for a change (main.c, which has
 * his pictures repainted and the save file written). No SDL.
 */
#ifndef BERNIE_OPTIONS_H
#define BERNIE_OPTIONS_H

#include <stdbool.h>

#include "core/input.h"
#include "player/outfit.h"
#include "ui/wardrobe.h"

typedef enum OptionsItem {
    OPTIONS_ITEM_WARDROBE,
    OPTIONS_ITEM_COUNT
} OptionsItem;

typedef enum OptionsScreen {
    OPTIONS_CLOSED,
    OPTIONS_LIST,
    OPTIONS_WARDROBE
} OptionsScreen;

typedef struct OptionsMenu {
    OptionsScreen screen;
    int selected;               /* an OptionsItem */
    int ticks;                  /* since the page on the screen was opened */
    Wardrobe wardrobe;
    Outfit outfit;              /* what he wears */
    unsigned events;            /* MENU_EVENT_* of the last update (menu.h) */
} OptionsMenu;

/* Opens it on its list. `outfit` is left as it is. */
void options_open(OptionsMenu *options);

/*
 * One tick while open. `escape` (Esc went down) goes back a page: from the
 * wardrobe to the list, and from the list out (OPTIONS_CLOSED).
 */
void options_update(OptionsMenu *options, const Input *input, bool escape);

const char *options_label(int item);

#endif /* BERNIE_OPTIONS_H */
