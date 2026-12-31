/*
 * sdl_check.h - CHECK for the headless SDL tests (the engine's own is tests/test.h).
 */
#ifndef BERNIE_TEST_SDL_CHECK_H
#define BERNIE_TEST_SDL_CHECK_H

#include <stdio.h>

extern int g_checks;
extern int g_failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        g_checks++;                                                          \
        if (!(condition)) {                                                  \
            g_failures++;                                                    \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__,        \
                    #condition);                                             \
        }                                                                    \
    } while (0)

#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

/* The suites of the other files. */
void test_draw_states(void);
void test_the_outfit_drawn(void);
void test_the_items_drawn(void);
void test_the_creatures_drawn_from_shapes(void);
void test_the_village_drawn(void);
void test_the_stables_drawn(void);
void test_the_workshop_drawn(void);
void test_the_pass_drawn(void);
void test_the_slide_drawn(void);
void test_the_wreck_drawn(void);
void test_every_state_drawn(void);
void test_the_ending_drawn(void);
void test_the_fort_drawn(void);
void test_the_falls_drawn(void);
void test_the_ice_shards_and_ground_tops_drawn(void);
void test_the_mine_drawn(void);
void test_the_flame_light_drawn(void);
void test_the_one_glow(void);
void test_no_feet_show_under_what_stands(void);
void test_the_ground_is_drawn_the_same_before_and_after_the_blocks_on_it_are_broken(void);
void test_the_tumble_drawn(void);
void test_claire_drawn(void);
void test_barney_drawn(void);
void test_bernie_as_the_icon(void);
void test_the_icons_head_is_scaled_in_whole_pixels(void);
void test_the_art_that_is_wrong(void);
void test_the_screens_that_fail_to_build(void);
void test_the_map_drawn_in_every_state(void);
void test_the_room_drawn(void);
void test_room_staircase_drawn(void);
void test_room_upper_staircase_drawn(void);
void test_room_bedroom_drawn(void);
void test_room_playroom_drawn(void);
void test_room_kitchen_drawn(void);

#endif /* BERNIE_TEST_SDL_CHECK_H */
