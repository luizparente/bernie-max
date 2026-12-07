#include "ui/pause.h"

#include "ui/menu.h"

void pause_open(Pause *pause)
{
    *pause = (Pause){ .selected = PAUSE_ITEM_CONTINUE };
}

void pause_update(Pause *pause, const Input *input, bool escape)
{
    pause->events = 0;
    pause->ticks++;
    if (pause->outcome != PAUSE_OUTCOME_NONE) {
        return;
    }
    if (escape) {
        pause->outcome = PAUSE_OUTCOME_CONTINUE;
        pause->events |= MENU_EVENT_BACK;
    } else if (input_was_pressed(input, BUTTON_UP)) {
        pause->selected = (pause->selected + PAUSE_ITEM_COUNT - 1) % PAUSE_ITEM_COUNT;
        pause->events |= MENU_EVENT_MOVE;
    } else if (input_was_pressed(input, BUTTON_DOWN)) {
        pause->selected = (pause->selected + 1) % PAUSE_ITEM_COUNT;
        pause->events |= MENU_EVENT_MOVE;
    } else if (menu_input_chooses(input)) {
        pause->outcome = pause->selected == PAUSE_ITEM_CONTINUE
                             ? PAUSE_OUTCOME_CONTINUE : PAUSE_OUTCOME_MAIN_MENU;
        pause->events |= MENU_EVENT_CHOOSE;
    }
}

const char *pause_label(int item)
{
    static const char *const k_labels[PAUSE_ITEM_COUNT] = { "CONTINUE", "MAIN MENU" };
    return item >= 0 && item < PAUSE_ITEM_COUNT ? k_labels[item] : "";
}
