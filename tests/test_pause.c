#include <string.h>

#include "ui/font.h"
#include "ui/menu.h"
#include "ui/pause.h"
#include "sound/sfx.h"
#include "test.h"

static void tick(Pause *pause, Input *input, uint32_t held, bool escape)
{
    input_update(input, held);
    pause_update(pause, input, escape);
}

static void test_it_opens_on_continue(void)
{
    Pause pause;
    pause_open(&pause);
    CHECK(pause.selected == PAUSE_ITEM_CONTINUE);
    CHECK(pause.outcome == PAUSE_OUTCOME_NONE);
    CHECK(font_can_write(pause_label(PAUSE_ITEM_CONTINUE)));
    CHECK(font_can_write(pause_label(PAUSE_ITEM_MAIN_MENU)));
}

static void test_up_and_down_move_and_wrap(void)
{
    Pause pause;
    Input input = { 0, 0, 0 };
    pause_open(&pause);
    tick(&pause, &input, BUTTON_DOWN, false);
    CHECK(pause.selected == PAUSE_ITEM_OPTIONS);
    CHECK((pause.events & MENU_EVENT_MOVE) != 0u);
    tick(&pause, &input, 0, false);
    CHECK(pause.events == 0u);
    tick(&pause, &input, BUTTON_DOWN, false);
    CHECK(pause.selected == PAUSE_ITEM_MAIN_MENU);
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_DOWN, false);
    CHECK(pause.selected == PAUSE_ITEM_CONTINUE);       /* wraps */
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_UP | BUTTON_JUMP, false);   /* Up also jumps: it moves */
    CHECK(pause.selected == PAUSE_ITEM_MAIN_MENU);
    CHECK(pause.outcome == PAUSE_OUTCOME_NONE);
}

static void test_choosing_continue_and_main_menu(void)
{
    const uint32_t keys[] = { BUTTON_CONFIRM, BUTTON_PUNCH, BUTTON_JUMP };
    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        Pause pause;
        Input input = { 0, 0, 0 };
        pause_open(&pause);
        tick(&pause, &input, keys[i], false);
        CHECK(pause.outcome == PAUSE_OUTCOME_CONTINUE);
        CHECK((pause.events & MENU_EVENT_CHOOSE) != 0u);

        pause_open(&pause);
        input = (Input){ 0, 0, 0 };
        tick(&pause, &input, BUTTON_UP, false);
        tick(&pause, &input, 0, false);
        tick(&pause, &input, keys[i], false);
        CHECK(pause.outcome == PAUSE_OUTCOME_MAIN_MENU);
    }
}

/* Esc closes it whatever is chosen, and Esc is not a way to the main menu. */
static void test_escape_continues(void)
{
    Pause pause;
    Input input = { 0, 0, 0 };
    pause_open(&pause);
    tick(&pause, &input, BUTTON_DOWN, false);
    tick(&pause, &input, 0, true);
    CHECK(pause.outcome == PAUSE_OUTCOME_CONTINUE);
    CHECK((pause.events & MENU_EVENT_BACK) != 0u);
    SoundEvent sounds[SFX_MAX_EVENTS];
    CHECK(menu_event_sounds(pause.events, sounds, SFX_MAX_EVENTS) == 1);
}

static void test_a_decision_is_final(void)
{
    Pause pause;
    Input input = { 0, 0, 0 };
    pause_open(&pause);
    tick(&pause, &input, BUTTON_CONFIRM, false);
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_DOWN, false);
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_CONFIRM, false);
    CHECK(pause.outcome == PAUSE_OUTCOME_CONTINUE);
    CHECK(pause.selected == PAUSE_ITEM_CONTINUE);
}

static void test_with_a_map_there_is_one_more_choice_under_continue(void)
{
    Pause pause;
    Input input = { 0, 0, 0 };
    pause_open_with_map(&pause);
    CHECK(pause.count == 4 && pause.selected == PAUSE_ITEM_CONTINUE);
    CHECK(pause.items[0] == PAUSE_ITEM_CONTINUE && pause.items[1] == PAUSE_ITEM_MAP &&
          pause.items[2] == PAUSE_ITEM_OPTIONS && pause.items[3] == PAUSE_ITEM_MAIN_MENU);
    CHECK(font_can_write(pause_label(PAUSE_ITEM_MAP)) && font_can_write(pause_label(PAUSE_ITEM_OPTIONS)));

    tick(&pause, &input, BUTTON_DOWN, false);
    CHECK(pause.selected == PAUSE_ITEM_MAP);
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_DOWN, false);
    CHECK(pause.selected == PAUSE_ITEM_OPTIONS);
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_DOWN, false);
    CHECK(pause.selected == PAUSE_ITEM_MAIN_MENU);
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_DOWN, false);
    CHECK(pause.selected == PAUSE_ITEM_CONTINUE);            /* wraps over all four */
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_UP, false);
    CHECK(pause.selected == PAUSE_ITEM_MAIN_MENU);
}

static void test_choosing_the_map_leaves_for_it(void)
{
    Pause pause;
    Input input = { 0, 0, 0 };
    pause_open_with_map(&pause);
    tick(&pause, &input, BUTTON_DOWN, false);
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_CONFIRM, false);
    CHECK(pause.outcome == PAUSE_OUTCOME_MAP);

    /* Without a map, the choice is not there to be made. */
    pause_open(&pause);
    CHECK(pause.count == 3);
    for (int i = 0; i < pause.count; i++) {
        CHECK(pause.items[i] != PAUSE_ITEM_MAP);
    }
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_UP, false);
    tick(&pause, &input, 0, false);
    tick(&pause, &input, BUTTON_CONFIRM, false);
    CHECK(pause.outcome == PAUSE_OUTCOME_MAIN_MENU);
}

static void test_a_choice_that_is_not_on_the_list_starts_from_the_top(void)
{
    Pause pause;
    Input input = { 0, 0, 0 };
    pause_open(&pause);
    pause.selected = 99;                                /* not any entry: a damaged state */
    tick(&pause, &input, BUTTON_DOWN, false);
    CHECK(pause.selected == PAUSE_ITEM_OPTIONS);        /* counted from the first row */
}

/* OPTIONS opens over the pause menu: the game stays paused, Esc comes back a page at a time, and what he put on is there for main.c to see. */
static void test_the_options_open_over_the_pause_menu(void)
{
    Pause pause;
    Input input = { 0, 0, 0 };
    pause_open(&pause);
    CHECK(pause.options.screen == OPTIONS_CLOSED);
    const uint32_t keys[] = { BUTTON_DOWN, BUTTON_CONFIRM, BUTTON_CONFIRM, BUTTON_RIGHT, BUTTON_CONFIRM };
    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        tick(&pause, &input, keys[i], false);
        CHECK(pause.events != 0u);                      /* each press is heard */
        CHECK(pause.outcome == PAUSE_OUTCOME_NONE);
        tick(&pause, &input, 0, false);
    }
    CHECK(pause.options.screen == OPTIONS_WARDROBE);
    CHECK(pause.options.outfit.worn[OUTFIT_SHIRT] == 1);
    CHECK(pause.selected == PAUSE_ITEM_OPTIONS);
    tick(&pause, &input, 0, true);
    CHECK(pause.options.screen == OPTIONS_LIST && pause.outcome == PAUSE_OUTCOME_NONE);
    tick(&pause, &input, 0, true);
    CHECK(pause.options.screen == OPTIONS_CLOSED && pause.outcome == PAUSE_OUTCOME_NONE);
    tick(&pause, &input, 0, true);
    CHECK(pause.outcome == PAUSE_OUTCOME_CONTINUE);
}

void test_pause(void)
{
    test_the_options_open_over_the_pause_menu();
    test_it_opens_on_continue();
    test_up_and_down_move_and_wrap();
    test_choosing_continue_and_main_menu();
    test_escape_continues();
    test_a_decision_is_final();
    test_with_a_map_there_is_one_more_choice_under_continue();
    test_choosing_the_map_leaves_for_it();
    test_a_choice_that_is_not_on_the_list_starts_from_the_top();
}
