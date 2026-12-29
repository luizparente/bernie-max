#include "ui/options.h"

#include "ui/menu.h"

static void show(OptionsMenu *options, OptionsScreen screen)
{
    options->screen = screen;
    options->ticks = 0;
}

void options_open(OptionsMenu *options)
{
    options->selected = OPTIONS_ITEM_WARDROBE;
    options->events = 0;
    show(options, OPTIONS_LIST);
}

void options_update(OptionsMenu *options, const Input *input, bool escape)
{
    options->events = 0;
    options->ticks++;
    if (escape) {
        options->events = MENU_EVENT_BACK;
        show(options, options->screen == OPTIONS_WARDROBE ? OPTIONS_LIST : OPTIONS_CLOSED);
    } else if (options->screen == OPTIONS_WARDROBE) {
        options->events = wardrobe_update(&options->wardrobe, &options->outfit, input);
    } else if (menu_input_chooses(input)) {     /* (one entry: there is nothing to move to yet) */
        options->events = MENU_EVENT_CHOOSE;
        wardrobe_open(&options->wardrobe, &options->outfit);
        show(options, OPTIONS_WARDROBE);
    }
}

const char *options_label(int item)
{
    return item == OPTIONS_ITEM_WARDROBE ? "WARDROBE" : "";
}
