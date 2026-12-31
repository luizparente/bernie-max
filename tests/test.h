/*
 * test.h - Minimal unit-test helpers (no external dependency).
 */
#ifndef BERNIE_TEST_H
#define BERNIE_TEST_H

#include <math.h>
#include <stdio.h>

extern int g_test_checks;
extern int g_test_failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        g_test_checks++;                                                     \
        if (!(condition)) {                                                  \
            g_test_failures++;                                               \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__,        \
                    #condition);                                             \
        }                                                                    \
    } while (0)

#define CHECK_NEAR(actual, expected, tolerance)                              \
    do {                                                                     \
        const double a_ = (double)(actual);                                  \
        const double e_ = (double)(expected);                                \
        g_test_checks++;                                                     \
        if (fabs(a_ - e_) > (double)(tolerance)) {                           \
            g_test_failures++;                                               \
            fprintf(stderr, "  FAIL %s:%d: %s = %g, expected %g (+/- %g)\n", \
                    __FILE__, __LINE__, #actual, a_, e_,                     \
                    (double)(tolerance));                                    \
        }                                                                    \
    } while (0)

/* Suites, one per test_*.c file. */
void test_rng(void);
void test_json(void);
void test_alloc(void);
void test_input(void);
void test_tilemap(void);
void test_physics(void);
void test_projectile(void);
void test_debris(void);
void test_view(void);
void test_keymap(void);
void test_pad(void);
void test_levels(void);
void test_livingroom(void);
void test_house(void);
void test_room_staircase(void);
void test_room_upper_staircase(void);
void test_room_bedroom(void);
void test_room_playroom(void);
void test_room_kitchen(void);
void test_camera(void);
void test_levelgen(void);
void test_game(void);
void test_carry(void);
void test_stage_item(void);
void test_housewalk(void);
void test_cave(void);
void test_lake(void);
void test_plane(void);
void test_sky(void);
void test_bird(void);
void test_plane_hit(void);
void test_witch(void);
void test_takeoff(void);
void test_sledge_off(void);
void test_gull(void);
void test_village(void);
void test_village_presentation(void);
void test_cannon(void);
void test_pass_machines(void);
void test_pass_creatures(void);
void test_mine_creatures(void);
void test_mine_level(void);
void test_rockfall(void);
void test_mine_game(void);
void test_quake(void);
void test_pass_game(void);
void test_pass_level(void);
void test_tank(void);
void test_villagers(void);
void test_constructs(void);
void test_village_snowballs(void);
void test_stage_snowballs(void);
void test_village_sky(void);
void test_workshop_machines(void);
void test_workshop_creatures(void);
void test_fling(void);
void test_workshop_level(void);
void test_workshop_presentation(void);
void test_workshop_strikers(void);
void test_claire(void);
void test_barney(void);
void test_wreck(void);
void test_fort(void);
void test_fort_creatures(void);
void test_falls(void);
void test_clocktower(void);
void test_clock_works(void);
void test_clock_creatures(void);
void test_clock_game(void);
void test_hotsprings(void);
void test_halls(void);
void test_finale_creatures(void);
void test_finale(void);
void test_breaks(void);
void test_reach(void);
void test_gap_observers(void);
void test_gap_creatures(void);
void test_gap_rules(void);
void test_gap_world(void);
void test_mover_floor(void);
void test_wreck_game(void);
void test_stables_creatures(void);
void test_stables_game(void);
void test_dialog(void);
void test_slide_course(void);
void test_slide_game(void);
void test_slide_presentation(void);
void test_workshop_new(void);
void test_sealion(void);
void test_icy_sword(void);
void test_lake_presentation(void);
void test_thin_ice(void);
void test_lantern(void);
void test_lava_spit(void);
void test_bat(void);
void test_fx(void);
void test_candycane(void);
void test_penguin(void);
void test_enemy_ramp(void);
void test_tree(void);
void test_snowman(void);
void test_bernie_anim(void);
void test_synth(void);
void test_music(void);
void test_music_kit(void);
void test_music_tracks(void);
void test_sfx(void);
void test_player(void);
void test_boomerang(void);
void test_coins(void);
void test_menu(void);
void test_font(void);
void test_pause(void);
void test_options(void);
void test_outfit(void);
void test_title(void);
void test_worlds(void);
void test_savefile(void);
void test_worldmap(void);

#endif /* BERNIE_TEST_H */
