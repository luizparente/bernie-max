#include "ui/pause.h"

#include "ui/menu.h"

void pause_open(Pause *pause)
{
    *pause = (Pause){ .items = { PAUSE_ITEM_CONTINUE, PAUSE_ITEM_OPTIONS, PAUSE_ITEM_MAIN_MENU }, .count = 3,
                      .selected = PAUSE_ITEM_CONTINUE };
}

void pause_open_with_map(Pause *pause)
{
    *pause = (Pause){ .items = { PAUSE_ITEM_CONTINUE, PAUSE_ITEM_MAP, PAUSE_ITEM_OPTIONS,
                                 PAUSE_ITEM_MAIN_MENU }, .count = 4, .selected = PAUSE_ITEM_CONTINUE };
}

/* Where `selected` is on the list. */
static int row_of(const Pause *pause)
{
    for (int i = 0; i < pause->count; i++) {
        if (pause->items[i] == (PauseItem)pause->selected) {
            return i;
        }
    }
    return 0;
}

static PauseOutcome outcome_of(PauseItem item)
{
    switch (item) {
    case PAUSE_ITEM_CONTINUE:
        return PAUSE_OUTCOME_CONTINUE;
    case PAUSE_ITEM_MAP:
        return PAUSE_OUTCOME_MAP;
    case PAUSE_ITEM_OPTIONS:
        return PAUSE_OUTCOME_NONE;          /* (they open over the list) */
    case PAUSE_ITEM_MAIN_MENU:
    case PAUSE_ITEM_COUNT:
    default:
        return PAUSE_OUTCOME_MAIN_MENU;
    }
}

void pause_update(Pause *pause, const Input *input, bool escape)
{
    pause->events = 0;
    pause->ticks++;
    if (pause->outcome != PAUSE_OUTCOME_NONE) {
        return;
    }
    if (pause->options.screen != OPTIONS_CLOSED) {
        options_update(&pause->options, input, escape);
        pause->events = pause->options.events;
    } else if (escape) {
        pause->outcome = PAUSE_OUTCOME_CONTINUE;
        pause->events |= MENU_EVENT_BACK;
    } else if (input_was_pressed(input, BUTTON_UP)) {
        pause->selected = pause->items[(row_of(pause) + pause->count - 1) % pause->count];
        pause->events |= MENU_EVENT_MOVE;
    } else if (input_was_pressed(input, BUTTON_DOWN)) {
        pause->selected = pause->items[(row_of(pause) + 1) % pause->count];
        pause->events |= MENU_EVENT_MOVE;
    } else if (menu_input_chooses(input)) {
        pause->outcome = outcome_of((PauseItem)pause->selected);
        pause->events |= MENU_EVENT_CHOOSE;
        if (pause->selected == PAUSE_ITEM_OPTIONS) {
            options_open(&pause->options);
        }
    }
}

const char *pause_label(int item)
{
    static const char *const k_labels[PAUSE_ITEM_COUNT] = { "CONTINUE", "MAIN MENU",
                                                           "MAP", "OPTIONS" };
    return item >= 0 && item < PAUSE_ITEM_COUNT ? k_labels[item] : "";
}
