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

/* The list: up and down along it (wrapping), and the page that is chosen opens. */
static void update_list(OptionsMenu *options, const Input *input)
{
    const int step = input_was_pressed(input, BUTTON_UP) ? -1 : (input_was_pressed(input, BUTTON_DOWN) ? 1 : 0);
    if (step != 0) {
        options->selected = (options->selected + step + OPTIONS_ITEM_COUNT) % OPTIONS_ITEM_COUNT;
        options->events = MENU_EVENT_MOVE;
    } else if (menu_input_chooses(input)) {
        options->events = MENU_EVENT_CHOOSE;
        if (options->selected == OPTIONS_ITEM_ITEMS) {
            items_page_open(&options->items_page, &options->items);
            show(options, OPTIONS_ITEMS);
        } else {
            wardrobe_open(&options->wardrobe, &options->outfit);
            show(options, OPTIONS_WARDROBE);
        }
    }
}

void options_update(OptionsMenu *options, const Input *input, bool escape)
{
    options->events = 0;
    options->ticks++;
    if (escape) {
        options->events = MENU_EVENT_BACK;
        show(options, options->screen == OPTIONS_LIST ? OPTIONS_CLOSED : OPTIONS_LIST);
    } else if (options->screen == OPTIONS_WARDROBE) {
        options->events = wardrobe_update(&options->wardrobe, &options->outfit, options->beaten, input);
    } else if (options->screen == OPTIONS_ITEMS) {
        options->events = items_page_update(&options->items_page, &options->items, input);
    } else {
        update_list(options, input);
    }
}

const char *options_label(int item)
{
    static const char *const k_labels[OPTIONS_ITEM_COUNT] = { "WARDROBE", "ITEMS" };
    return item >= 0 && item < OPTIONS_ITEM_COUNT ? k_labels[item] : "";
}
