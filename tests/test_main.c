#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test.h"

int g_test_checks;
int g_test_failures;

#define RUN_SUITE(suite)                                                     \
    do {                                                                     \
        const int before_ = g_test_failures;                                 \
        const char *only_ = getenv("TESTS");   /* TESTS=name runs only the suites whose name contains it */ \
        if (only_ == NULL || strstr(#suite, only_) != NULL) {                \
            suite();                                                         \
        }                                                                    \
        printf("%-18s %s\n", #suite,                                         \
               g_test_failures == before_ ? "ok" : "FAILED");                \
    } while (0)

int main(void)
{
    RUN_SUITE(test_rng);
    RUN_SUITE(test_json);
    RUN_SUITE(test_alloc);
    RUN_SUITE(test_input);
    RUN_SUITE(test_tilemap);
    RUN_SUITE(test_physics);
    RUN_SUITE(test_projectile);
    RUN_SUITE(test_debris);
    RUN_SUITE(test_view);
    RUN_SUITE(test_keymap);
    RUN_SUITE(test_pad);
    RUN_SUITE(test_levels);
    RUN_SUITE(test_livingroom);
    RUN_SUITE(test_house);
    RUN_SUITE(test_cave);
    RUN_SUITE(test_lake);
    RUN_SUITE(test_plane);
    RUN_SUITE(test_sky);
    RUN_SUITE(test_bird);
    RUN_SUITE(test_plane_hit);
    RUN_SUITE(test_witch);
    RUN_SUITE(test_takeoff);
    RUN_SUITE(test_sledge_off);
    RUN_SUITE(test_gull);
    RUN_SUITE(test_village);
    RUN_SUITE(test_village_presentation);
    RUN_SUITE(test_cannon);
    RUN_SUITE(test_pass_machines);
    RUN_SUITE(test_pass_creatures);
    RUN_SUITE(test_mine_creatures);
    RUN_SUITE(test_mine_level);
    RUN_SUITE(test_rockfall);
    RUN_SUITE(test_mine_game);
    RUN_SUITE(test_quake);
    RUN_SUITE(test_pass_game);
    RUN_SUITE(test_pass_level);
    RUN_SUITE(test_tank);
    RUN_SUITE(test_villagers);
    RUN_SUITE(test_constructs);
    RUN_SUITE(test_village_snowballs);
    RUN_SUITE(test_stage_snowballs);
    RUN_SUITE(test_village_sky);
    RUN_SUITE(test_workshop_machines);
    RUN_SUITE(test_workshop_creatures);
    RUN_SUITE(test_fling);
    RUN_SUITE(test_workshop_level);
    RUN_SUITE(test_workshop_presentation);
    RUN_SUITE(test_workshop_strikers);
    RUN_SUITE(test_claire);
    RUN_SUITE(test_barney);
    RUN_SUITE(test_wreck);
    RUN_SUITE(test_fort);
    RUN_SUITE(test_fort_creatures);
    RUN_SUITE(test_falls);
    RUN_SUITE(test_clocktower);
    RUN_SUITE(test_clock_works);
    RUN_SUITE(test_clock_creatures);
    RUN_SUITE(test_clock_game);
    RUN_SUITE(test_hotsprings);
    RUN_SUITE(test_halls);
    RUN_SUITE(test_finale_creatures);
    RUN_SUITE(test_finale);
    RUN_SUITE(test_breaks);
    RUN_SUITE(test_reach);
    RUN_SUITE(test_gap_observers);
    RUN_SUITE(test_gap_creatures);
    RUN_SUITE(test_gap_rules);
    RUN_SUITE(test_gap_world);
    RUN_SUITE(test_mover_floor);
    RUN_SUITE(test_wreck_game);
    RUN_SUITE(test_stables_creatures);
    RUN_SUITE(test_stables_game);
    RUN_SUITE(test_dialog);
    RUN_SUITE(test_slide_course);
    RUN_SUITE(test_slide_game);
    RUN_SUITE(test_slide_presentation);
    RUN_SUITE(test_workshop_new);
    RUN_SUITE(test_sealion);
    RUN_SUITE(test_icy_sword);
    RUN_SUITE(test_lake_presentation);
    RUN_SUITE(test_thin_ice);
    RUN_SUITE(test_lantern);
    RUN_SUITE(test_lava_spit);
    RUN_SUITE(test_bat);
    RUN_SUITE(test_room_staircase);
    RUN_SUITE(test_room_upper_staircase);
    RUN_SUITE(test_room_bedroom);
    RUN_SUITE(test_room_playroom);
    RUN_SUITE(test_room_kitchen);
    RUN_SUITE(test_camera);
    RUN_SUITE(test_levelgen);
    RUN_SUITE(test_game);
    RUN_SUITE(test_carry);
    RUN_SUITE(test_stage_item);
    RUN_SUITE(test_housewalk);
    RUN_SUITE(test_fx);
    RUN_SUITE(test_candycane);
    RUN_SUITE(test_penguin);
    RUN_SUITE(test_enemy_ramp);
    RUN_SUITE(test_tree);
    RUN_SUITE(test_snowman);
    RUN_SUITE(test_bernie_anim);
    RUN_SUITE(test_synth);
    RUN_SUITE(test_music);
    RUN_SUITE(test_music_kit);
    RUN_SUITE(test_music_tracks);
    RUN_SUITE(test_sfx);
    RUN_SUITE(test_player);
    RUN_SUITE(test_boomerang);
    RUN_SUITE(test_coins);
    RUN_SUITE(test_menu);
    RUN_SUITE(test_font);
    RUN_SUITE(test_pause);
    RUN_SUITE(test_options);
    RUN_SUITE(test_outfit);
    RUN_SUITE(test_title);
    RUN_SUITE(test_worlds);
    RUN_SUITE(test_savefile);
    RUN_SUITE(test_worldmap);

    printf("\n%d checks, %d failed\n", g_test_checks, g_test_failures);
    return g_test_failures == 0 ? 0 : 1;
}
