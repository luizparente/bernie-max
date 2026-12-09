/*
 * test_sdl.c - The real game, run headless: window, renderer, sound and all.
 *
 * `make test` covers the engine. This program covers what the engine cannot: main.c,
 * the platform layer (window, event loop, audio mixer, save-file path) and every
 * frame the renderer paints, by playing the actual game on SDL's dummy video and
 * audio drivers from a script of key presses (sdl_harness.h), and by making each
 * start-up step fail in turn to run the "could not" paths a healthy machine never
 * takes. `make coverage` runs it; it is part of the 100% rule (CLAUDE.md).
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "core/config.h"
#include "platform/audio.h"
#include "platform/basepath.h"
#include "platform/keymap.h"
#include "platform/platform.h"
#include "sdl_check.h"
#include "world/house.h"
#include "sdl_harness.h"
#include "sound/music.h"
#include "sound/synth.h"
#include "world/savefile.h"

int g_checks;
int g_failures;

/* Runs the game with these arguments and this script; returns its exit status. */
static int play(const Step *steps, int count, int limit, int argc, const char *const *args)
{
    enum { MAX_ARGS = 16, ARG_SIZE = 64 };
    static char storage[MAX_ARGS][ARG_SIZE];        /* main() wants writable strings */
    char *argv[MAX_ARGS + 1];
    (void)snprintf(storage[0], ARG_SIZE, "bernie-max");
    argv[0] = storage[0];
    for (int i = 0; i < argc && i + 1 < MAX_ARGS; i++) {
        (void)snprintf(storage[i + 1], ARG_SIZE, "%s", args[i]);
        argv[i + 1] = storage[i + 1];
    }
    argv[argc + 1] = NULL;
    script_set(steps, count, limit);
    return app_main(argc + 1, argv);
}

/* Quits after a while, whatever is on the screen. */
static int play_for(int frames, int argc, const char *const *args)
{
    const Step quit[] = { { frames, STEP_QUIT, 0 } };
    return play(quit, 1, frames + 600, argc, args);
}

static void write_save_file(const char *text);

/* A save that has the first stage cleared: START GAME opens the map, not the house of a new game. */
static void give_progress(void)
{
    write_save_file("{ \"world_map\": true, \"progress\": { \"cleared\": [\"frozen-forest\"] } }");
}

/* Does the save file say this stage is cleared? */
static int save_says_cleared(const char *key)
{
    FILE *file = fopen(save_file_path(), "r");
    char text[2048] = { 0 };
    if (file != NULL) {
        (void)fread(text, 1, sizeof text - 1, file);
        fclose(file);
    }
    const char *cleared = strstr(text, "\"cleared\"");
    return cleared != NULL && strstr(cleared, key) != NULL;
}

/* ---- The command line -------------------------------------------------------------------------- */

static void test_the_command_line(void)
{
    fault_reset();
    CHECK(play(NULL, 0, 10, 1, (const char *const[]){ "--help" }) == EXIT_SUCCESS);
    CHECK(play(NULL, 0, 10, 1, (const char *const[]){ "-h" }) == EXIT_SUCCESS);
    CHECK(play(NULL, 0, 10, 1, (const char *const[]){ "--bogus" }) == EXIT_FAILURE);
    CHECK(play(NULL, 0, 10, 1, (const char *const[]){ "--seed" }) == EXIT_FAILURE);
    CHECK(play(NULL, 0, 10, 2, (const char *const[]){ "--seed", "banana" }) == EXIT_FAILURE);
    CHECK(play(NULL, 0, 10, 2, (const char *const[]){ "--seed", "99999999999" }) == EXIT_FAILURE);
    CHECK(play(NULL, 0, 10, 2, (const char *const[]){ "--difficulty", "2" }) == EXIT_FAILURE);
    CHECK(play(NULL, 0, 10, 2, (const char *const[]){ "--difficulty", "x" }) == EXIT_FAILURE);
    CHECK(play(NULL, 0, 10, 2, (const char *const[]){ "--difficulty", "nan" }) == EXIT_FAILURE);
}

/* ---- A level, played ---------------------------------------------------------------------------- */

static void test_a_level_is_played(void)
{
    fault_reset();
    silence_audio(1);
    const Step steps[] = {
        { 10, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 20, STEP_STALL, 0 },                      /* a long stall is not a catch-up storm */
        { 25, STEP_KEY_EVENT, SDL_SCANCODE_A },     /* a key the game has no use for */
        { 30, STEP_TAP, SDL_SCANCODE_Z },
        { 60, STEP_KEY_DOWN, SDL_SCANCODE_X },
        { 70, STEP_KEY_UP, SDL_SCANCODE_X },
        { 80, STEP_F1, 0 },
        { 90, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 100, STEP_KEY_DOWN, SDL_SCANCODE_DOWN },
        { 130, STEP_KEY_UP, SDL_SCANCODE_DOWN },
        { 140, STEP_KEY_DOWN, SDL_SCANCODE_LSHIFT },
        { 260, STEP_KEY_UP, SDL_SCANCODE_LSHIFT },
        { 270, STEP_ESCAPE, 0 },                    /* pause */
        { 290, STEP_TAP, SDL_SCANCODE_DOWN },
        { 300, STEP_TAP, SDL_SCANCODE_UP },
        { 320, STEP_ESCAPE, 0 },                    /* ...and Esc closes it */
        { 340, STEP_ESCAPE, 0 },
        { 360, STEP_TAP, SDL_SCANCODE_RETURN },     /* CONTINUE */
        { 400, STEP_KEY_DOWN, SDL_SCANCODE_LEFT },
        { 450, STEP_TELEPORT, 0 },                  /* the goal of an endless level: the next level */
        { 800, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--no-menu", "--seed", "3", "--difficulty", "0.8" };
    CHECK(play(steps, COUNT(steps), 2000, 5, args) == EXIT_SUCCESS);
    CHECK(!script_overran());
    silence_audio(0);
}

/* ---- The house and the stages ---------------------------------------------------------------------- */

static void test_the_house_is_played(void)
{
    fault_reset();
    silence_audio(1);
    const Step steps[] = {
        { 10, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 40, STEP_TAP, SDL_SCANCODE_Z },
        { 80, STEP_F1, 0 },
        { 200, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 220, STEP_ESCAPE, 0 },                    /* pause: CONTINUE and MAIN MENU, no map */
        { 240, STEP_TAP, SDL_SCANCODE_DOWN },
        { 250, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAIN MENU: the start menu, after the house */
        { 400, STEP_QUIT, 0 },
    };
    const char *const house[] = { "--stage", "house" };
    CHECK(play(steps, COUNT(steps), 1500, 2, house) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* a house that cannot be built: no game, a failure */
    fault_reset();
    fault_arm_always(FAULT_GAME_INIT_ROOM, 0);
    CHECK(play_for(10, 2, house) == EXIT_FAILURE);
    CHECK(fault_fired(FAULT_GAME_INIT_ROOM));
    fault_reset();

    /* walking at the first wall of the playroom: it leads on, into the landing, and the fade is drawn */
    const Step walk_left[] = {
        { 5, STEP_KEY_DOWN, SDL_SCANCODE_LEFT },
        { 400, STEP_KEY_UP, SDL_SCANCODE_LEFT },
        { 410, STEP_QUIT, 0 },
    };
    CHECK(play(walk_left, COUNT(walk_left), 800, 2, house) == EXIT_SUCCESS);
    CHECK(!script_overran());
    silence_audio(0);
}

static void test_a_stage_is_played_alone_to_test_it(void)
{
    fault_reset();
    silence_audio(1);
    const char *const forest[] = { "--stage", "frozen-forest" };
    const Step won[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 60, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 100, STEP_TELEPORT, 0 },                  /* the goal: the stage is won, and the menu follows */
        { 900, STEP_QUIT, 0 },
    };
    CHECK(play(won, COUNT(won), 2500, 2, forest) == EXIT_SUCCESS);
    CHECK(!script_overran());
    const Step menu[] = {
        { 40, STEP_ESCAPE, 0 },
        { 60, STEP_TAP, SDL_SCANCODE_DOWN },
        { 70, STEP_TAP, SDL_SCANCODE_RETURN },      /* MAIN MENU */
        { 200, STEP_QUIT, 0 },
    };
    CHECK(play(menu, COUNT(menu), 800, 2, forest) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* a stage that cannot be built: a failure */
    fault_reset();
    fault_arm_always(FAULT_GAME_INIT_STAGE, 0);
    CHECK(play_for(10, 2, forest) == EXIT_FAILURE);
    fault_reset();

    /* no such stage, one not built yet, no stage at all */
    CHECK(play_for(10, 2, (const char *const[]){ "--stage", "the-garage" }) == EXIT_FAILURE);
    CHECK(play_for(10, 2, (const char *const[]){ "--stage", "crystal-cave" }) == EXIT_FAILURE);
    CHECK(play_for(10, 1, (const char *const[]){ "--stage" }) == EXIT_FAILURE);
    CHECK(play_for(10, 2, (const char *const[]){ "--room", "kitchen" }) == EXIT_FAILURE);    /* (the rooms are no longer started alone) */
    silence_audio(0);
}

/* Up in front of the kitchen's open door, in the house of a new game, is the first stage; its far left is the kitchen again. */
static void test_a_new_game_starts_in_the_house_and_its_kitchen_door_leads_to_the_forest(void)
{
    fault_reset();
    silence_audio(1);
    remove_save_file();
    const char *const map[] = { "--map" };
    const Step steps[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },      /* START GAME: no stage is cleared, so the house, in the playroom */
        { 100, STEP_ENTER_ROOM, HOUSE_KITCHEN },    /* (the way there is walked in tests/test_housewalk.c) */
        { 110, STEP_PLACE, 612 },                   /* in front of the open half of the sliding door */
        { 120, STEP_KEY_DOWN, SDL_SCANCODE_UP },    /* the stage: the screen fades out and in */
        { 130, STEP_KEY_UP, SDL_SCANCODE_UP },
        { 200, STEP_KEY_DOWN, SDL_SCANCODE_LEFT },  /* to the far left of the forest: back in the kitchen */
        { 250, STEP_KEY_UP, SDL_SCANCODE_LEFT },     /* (let go while the screen is dark: he comes out standing at the door) */
        { 340, STEP_TAP, SDL_SCANCODE_UP },         /* the forest once more */
        { 420, STEP_TELEPORT, 0 },                  /* its goal: cleared, and the map after it */
        { 1500, STEP_ESCAPE, 0 },                   /* the map: back to the menu */
        { 1600, STEP_QUIT, 0 },
    };
    CHECK(play(steps, COUNT(steps), 3500, 1, map) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(save_says_cleared("frozen-forest"));                  /* kept at once */

    /* a house that cannot be built at START GAME: a failure; and the pause menu in it has no map */
    remove_save_file();
    fault_reset();
    fault_arm_always(FAULT_GAME_INIT_ROOM, 0);
    CHECK(play(steps, 1, 300, 1, map) == EXIT_FAILURE);
    fault_reset();
    const Step pause[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },
        { 100, STEP_ESCAPE, 0 },
        { 120, STEP_TAP, SDL_SCANCODE_DOWN },
        { 130, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAIN MENU */
        { 250, STEP_QUIT, 0 },
    };
    CHECK(play(pause, COUNT(pause), 800, 1, map) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(!save_says_cleared("frozen-forest"));                 /* nothing was won */

    /* the window closed in the house of a new game */
    CHECK(play_for(100, 1, map) == EXIT_SUCCESS);
    remove_save_file();
    silence_audio(0);
}

/* A machine with no vsync: the game waits a moment itself, on the menu and on the map too. */
static void test_a_screen_without_vsync(void)
{
    fault_reset();
    silence_audio(1);
    give_progress();
    fault_arm(FAULT_CREATE_RENDERER, 0);
    const Step steps[] = {
        { 20, STEP_TAP, SDL_SCANCODE_RETURN },
        { 140, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--map" };
    CHECK(play(steps, COUNT(steps), 800, 1, args) == EXIT_SUCCESS);
    CHECK(fault_fired(FAULT_CREATE_RENDERER));
    fault_reset();
    silence_audio(0);
}

/* ---- The menu, the pause menu, and a new level each time ---------------------------------------------- */

static void test_the_menu_and_the_pause_menu(void)
{
    fault_reset();
    silence_audio(1);
    const Step steps[] = {
        { 20, STEP_TAP, SDL_SCANCODE_DOWN },
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },      /* HOW TO PLAY */
        { 60, STEP_ESCAPE, 0 },                     /* back */
        { 80, STEP_TAP, SDL_SCANCODE_UP },
        { 90, STEP_TAP, SDL_SCANCODE_RETURN },      /* START GAME */
        { 240, STEP_ESCAPE, 0 },                    /* paused */
        { 260, STEP_TAP, SDL_SCANCODE_DOWN },
        { 270, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAIN MENU */
        { 400, STEP_TAP, SDL_SCANCODE_RETURN },     /* START GAME, a new level */
        { 560, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--no-map" };
    CHECK(play(steps, COUNT(steps), 2500, 1, args) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* QUIT on the menu */
    const Step quit[] = {
        { 20, STEP_TAP, SDL_SCANCODE_UP },
        { 40, STEP_TAP, SDL_SCANCODE_RETURN },
    };
    CHECK(play(quit, COUNT(quit), 800, 1, args) == EXIT_SUCCESS);
    CHECK(!script_overran());
    /* the window closed on the menu */
    CHECK(play_for(60, 1, args) == EXIT_SUCCESS);
    silence_audio(0);
}

/* ---- The map, a stage, and a stage cleared ------------------------------------------------------- */

static void test_the_map_and_a_stage_cleared(void)
{
    fault_reset();
    silence_audio(1);
    give_progress();
    const Step steps[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },       /* START GAME -> the map */
        { 160, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },  /* walk a path */
        { 260, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 270, STEP_KEY_DOWN, SDL_SCANCODE_LEFT },
        { 400, STEP_KEY_UP, SDL_SCANCODE_LEFT },
        { 410, STEP_KEY_DOWN, SDL_SCANCODE_UP },
        { 470, STEP_KEY_UP, SDL_SCANCODE_UP },
        { 480, STEP_KEY_DOWN, SDL_SCANCODE_DOWN },
        { 560, STEP_KEY_UP, SDL_SCANCODE_DOWN },
        { 570, STEP_TAP, SDL_SCANCODE_RETURN },      /* a stage (or "not yet") */
        { 800, STEP_ESCAPE, 0 },                     /* pause: MAP between CONTINUE and MAIN MENU */
        { 830, STEP_TAP, SDL_SCANCODE_DOWN },
        { 840, STEP_TAP, SDL_SCANCODE_RETURN },      /* MAP */
        { 1000, STEP_TAP, SDL_SCANCODE_RETURN },     /* enter the stage again */
        { 1200, STEP_TELEPORT, 0 },                  /* to the goal: stage cleared */
        { 1900, STEP_ESCAPE, 0 },                    /* back on the map: Esc goes to the menu */
        { 2100, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--map" };
    CHECK(play(steps, COUNT(steps), 3500, 1, args) == EXIT_SUCCESS);
    CHECK(!script_overran());
    silence_audio(0);
}

/* ---- What he carries, from stage to stage ---------------------------------------------------------- */

static void test_money_and_what_he_holds_go_with_him_through_the_map(void)
{
    fault_reset();
    silence_audio(1);
    give_progress();
    const Step steps[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },       /* START GAME -> the map */
        { 100, STEP_TAP, SDL_SCANCODE_RETURN },      /* the first stage: he has nothing */
        { 160, STEP_GIVE_MONEY, 8 },
        { 170, STEP_GIVE_CANE, 0 },
        { 200, STEP_TELEPORT, 0 },                   /* the goal: stage cleared, back on the map */
        { 900, STEP_TAP, SDL_SCANCODE_RETURN },      /* the stage again: money and the cane come along */
        { 960, STEP_GIVE_MONEY, 4 },
        { 970, STEP_GIVE_BOOMERANG, 0 },             /* the cane for the boomerang, in the air */
        { 1000, STEP_ESCAPE, 0 },
        { 1030, STEP_TAP, SDL_SCANCODE_DOWN },
        { 1040, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAP: the pause menu's way back */
        { 1200, STEP_TAP, SDL_SCANCODE_RETURN },     /* the stage once more: money and the boomerang */
        { 1300, STEP_ESCAPE, 0 },
        { 1330, STEP_TAP, SDL_SCANCODE_UP },
        { 1340, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAIN MENU: the next game starts empty-handed */
        { 1400, STEP_TAP, SDL_SCANCODE_RETURN },     /* START GAME -> the map */
        { 1500, STEP_TAP, SDL_SCANCODE_RETURN },     /* a stage */
        { 1600, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--map" };
    CHECK(play(steps, COUNT(steps), 3500, 1, args) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(carry_log_count() == 4);
    if (carry_log_count() == 4) {
        const Carry first = carry_log_at(0);
        CHECK(first.money == 0 && first.sword_hits == 0 && !first.has_boomerang);
        const Carry again = carry_log_at(1);
        CHECK(again.money == 8 && again.sword_hits == 3 && !again.has_boomerang);
        const Carry back = carry_log_at(2);
        CHECK(back.money == 12 && back.sword_hits == 0 && back.has_boomerang);
        const Carry fresh = carry_log_at(3);
        CHECK(fresh.money == 0 && fresh.sword_hits == 0 && !fresh.has_boomerang);
    }
    silence_audio(0);
}

/* ---- Failures --------------------------------------------------------------------------------- */

static void test_what_fails_at_start_up(void)
{
    const char *const quick[] = { "--no-menu", "--no-map" };
    const Fault start_up[] = { FAULT_SDL_INIT, FAULT_CREATE_WINDOW, FAULT_CREATE_RENDERER };
    for (int i = 0; i < COUNT(start_up); i++) {
        fault_reset();
        fault_arm_always(start_up[i], 0);
        CHECK(play_for(10, 2, quick) == EXIT_FAILURE);
        CHECK(fault_fired(start_up[i]));
    }
    /* no accelerated renderer: the plain one will do */
    fault_reset();
    fault_arm(FAULT_CREATE_RENDERER, 0);
    silence_audio(1);
    CHECK(play_for(10, 2, quick) == EXIT_SUCCESS);
    CHECK(fault_fired(FAULT_CREATE_RENDERER));

    /* the sprites cannot be made: no game, a failure */
    const Fault art[] = { FAULT_SURFACE, FAULT_TEXTURE_FROM_SURFACE, FAULT_SPRITES_CREATE };
    for (int i = 0; i < COUNT(art); i++) {
        fault_reset();
        fault_arm(art[i], 0);
        play_for(10, 2, quick);
        CHECK(fault_fired(art[i]));
    }
    fault_reset();
    silence_audio(0);
}

/* Every picture made with the game's art, failed one at a time (the game quits cleanly). */
static void test_each_picture_failing_in_turn(void)
{
    const char *const quick[] = { "--no-menu", "--no-map" };
    static const Fault kinds[] = { FAULT_SURFACE, FAULT_TEXTURE_FROM_SURFACE, FAULT_CREATE_TEXTURE,
                                   FAULT_UPDATE_TEXTURE, FAULT_SDL_CALLOC };
    silence_audio(1);
    for (int k = 0; k < COUNT(kinds); k++) {
        fault_reset();
        play_for(5, 2, quick);
        const long total = fault_calls(kinds[k]);
        for (long nth = 0; nth < total; nth++) {
            fault_reset();
            fault_arm(kinds[k], nth);
            play_for(5, 2, quick);
        }
    }
    /* the menu's and the map's pictures too */
    give_progress();
    const char *const with_map[] = { "--map" };
    for (int k = 0; k < COUNT(kinds); k++) {
        fault_reset();
        const Step go[] = { { 20, STEP_TAP, SDL_SCANCODE_RETURN }, { 140, STEP_QUIT, 0 } };
        play(go, COUNT(go), 800, 1, with_map);
        const long total = fault_calls(kinds[k]);
        for (long nth = 0; nth < total; nth++) {
            fault_reset();
            fault_arm(kinds[k], nth);
            play(go, COUNT(go), 800, 1, with_map);
        }
    }
    fault_reset();
    silence_audio(0);
}

static void test_what_fails_in_the_game_itself(void)
{
    silence_audio(1);
    const char *const quick[] = { "--no-menu", "--no-map" };
    fault_reset();
    fault_arm_always(FAULT_GAME_INIT, 0);
    CHECK(play_for(10, 2, quick) == EXIT_FAILURE);

    /* no menu to show: just play */
    fault_reset();
    fault_arm_always(FAULT_MENU_INIT, 0);
    CHECK(play_for(10, 1, (const char *const[]){ "--no-map" }) == EXIT_SUCCESS);
    fault_reset();
    fault_arm_always(FAULT_MENU_ART, 0);
    CHECK(play_for(10, 1, (const char *const[]){ "--no-map" }) == EXIT_SUCCESS);

    /* the map or a stage that cannot be built: back to the menu / the map */
    give_progress();
    const char *const map[] = { "--map" };
    const Step to_map[] = { { 20, STEP_TAP, SDL_SCANCODE_RETURN }, { 400, STEP_QUIT, 0 } };
    const Fault map_faults[] = { FAULT_WORLD_GET, FAULT_WORLDMAP_ART, FAULT_WORLDMAP_INIT };
    for (int i = 0; i < COUNT(map_faults); i++) {
        fault_reset();
        fault_arm_always(map_faults[i], 0);
        CHECK(play(to_map, COUNT(to_map), 1500, 1, map) == EXIT_SUCCESS);
        CHECK(fault_fired(map_faults[i]));
    }
    const Step enter[] = {
        { 20, STEP_TAP, SDL_SCANCODE_RETURN },
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },
        { 400, STEP_QUIT, 0 },
    };
    const Fault stage_faults[] = { FAULT_GAME_INIT_STAGE, FAULT_STAGE_AT };
    for (int i = 0; i < COUNT(stage_faults); i++) {
        fault_reset();
        fault_arm_always(stage_faults[i], 0);
        CHECK(play(enter, COUNT(enter), 1500, 1, map) == EXIT_SUCCESS);
    }
    fault_reset();
    silence_audio(0);
}

/* ---- The save file ----------------------------------------------------------------------------- */

static void write_save_file(const char *text)
{
    FILE *file = fopen(save_file_path(), "w");
    CHECK(file != NULL);
    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static void test_the_save_file_beside_the_game(void)
{
    silence_audio(1);
    const Step cleared[] = {
        { 20, STEP_TAP, SDL_SCANCODE_RETURN },
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },
        { 400, STEP_TELEPORT, 0 },
        { 1200, STEP_QUIT, 0 },
    };
    const char *const map[] = { "--map" };

    /* none yet: made, with the defaults */
    fault_reset();
    remove_save_file();
    CHECK(play_for(20, 1, map) == EXIT_SUCCESS);
    FILE *file = fopen(save_file_path(), "r");
    CHECK(file != NULL);
    if (file != NULL) {
        fclose(file);
    }

    /* one that cannot be read as JSON: kept as .bad, and a fresh one made */
    write_save_file("{ this is not json");
    CHECK(play_for(20, 1, map) == EXIT_SUCCESS);
    char bad[1100];
    (void)snprintf(bad, sizeof bad, "%s.bad", save_file_path());
    file = fopen(bad, "r");
    CHECK(file != NULL);
    if (file != NULL) {
        fclose(file);
    }

    /* one that says the map is off: the endless run of random levels */
    write_save_file("{ \"world_map\": false }");
    CHECK(play_for(40, 1, (const char *const[]){ "--no-menu" }) == EXIT_SUCCESS);

    /* a stage cleared is kept; when it cannot be kept the game says so and goes on */
    give_progress();
    fault_reset();
    CHECK(play(cleared, COUNT(cleared), 3000, 1, map) == EXIT_SUCCESS);
    give_progress();
    fault_reset();
    fault_arm_always(FAULT_SAVE_STORE, 0);
    CHECK(play(cleared, COUNT(cleared), 3000, 1, map) == EXIT_SUCCESS);

    /* nowhere to keep it at all (so nothing is cleared yet: the first stage is won from the house) */
    const Step from_the_house[] = {
        { 20, STEP_TAP, SDL_SCANCODE_RETURN },
        { 100, STEP_ENTER_ROOM, HOUSE_KITCHEN },
        { 110, STEP_PLACE, 612 },
        { 120, STEP_KEY_DOWN, SDL_SCANCODE_UP },
        { 130, STEP_KEY_UP, SDL_SCANCODE_UP },
        { 250, STEP_TELEPORT, 0 },
        { 1200, STEP_QUIT, 0 },
    };
    fault_reset();
    fault_arm_always(FAULT_BASE_PATH, 0);
    CHECK(play(from_the_house, COUNT(from_the_house), 3000, 1, map) == EXIT_SUCCESS);
    CHECK(fault_fired(FAULT_BASE_PATH));
    fault_reset();
    remove_save_file();
    silence_audio(0);
}

static void test_the_path_beside_the_game(void)
{
    fault_reset();
    char path[1024];
    CHECK(platform_path_beside_exe("x.json", path, sizeof path));
    CHECK(strstr(path, "x.json") != NULL);
    char tiny[4];
    CHECK(!platform_path_beside_exe("a-name-too-long-to-fit", tiny, sizeof tiny));
    CHECK(tiny[0] == '\0');
    CHECK(!platform_path_beside_exe("x", tiny, 0));            /* no room at all */
    fault_arm(FAULT_BASE_PATH, 0);
    CHECK(!platform_path_beside_exe("x", path, sizeof path));
    CHECK(path[0] == '\0');
    fault_reset();
}

/* ---- Sound -------------------------------------------------------------------------------- */

static void test_the_sound_card(void)
{
    fault_reset();
    Audio audio;
    /* no audio subsystem, no device, a sound that cannot be rendered, no thread: */
    fault_arm(FAULT_SDL_INIT_SUBSYSTEM, 0);
    CHECK(!audio_init(&audio));
    fault_reset();
    fault_arm(FAULT_OPEN_AUDIO, 0);
    CHECK(!audio_init(&audio));
    audio_shutdown(&audio);
    /* how many allocations the sound bank makes (no thread, so no soundtrack) */
    static const Fault kinds[] = { FAULT_MALLOC, FAULT_CALLOC };
    long bank_calls[2];
    fault_reset();
    fault_arm(FAULT_CREATE_THREAD, 0);
    CHECK(audio_init(&audio));
    bank_calls[0] = fault_calls(FAULT_MALLOC);
    bank_calls[1] = fault_calls(FAULT_CALLOC);
    audio_shutdown(&audio);
    /* a sound that cannot be rendered: no sound at all */
    int refused = 0;
    for (int k = 0; k < 2; k++) {
        if (bank_calls[k] > 0) {
            fault_reset();
            fault_arm(kinds[k], bank_calls[k] / 2);
            if (!audio_init(&audio)) {
                refused++;
            } else {
                audio_shutdown(&audio);
            }
        }
    }
    CHECK(refused > 0);
    /* a soundtrack that cannot be rendered: the effects go on without it */
    fault_reset();
    fault_arm_always(FAULT_MALLOC, bank_calls[0]);
    fault_arm_always(FAULT_CALLOC, bank_calls[1]);
    CHECK(audio_init(&audio));
    audio_shutdown(&audio);
    fault_reset();
    fault_arm(FAULT_CREATE_THREAD, 0);
    CHECK(audio_init(&audio));                  /* no music, but sound */
    CHECK(audio.music_thread == NULL);
    audio_shutdown(&audio);
    fault_reset();

    /* silence when there is no device */
    Audio none;
    memset(&none, 0, sizeof none);
    const SoundEvent jump = { SOUND_JUMP, 1.0f, 0.0f, 1.0f };
    const SoundLoop whirr = { SOUND_BOOMERANG_WHIRR, 1.0f, 0.0f, 1.0f };
    audio_play(&none, &jump);
    audio_set_loop(&none, &whirr);

    /* the real thing, on the dummy card */
    CHECK(audio_init(&audio));
    const SoundEvent wrong_low = { (SoundId)-1, 1.0f, 0.0f, 1.0f };
    const SoundEvent wrong_high = { SOUND_COUNT, 1.0f, 0.0f, 1.0f };
    audio_play(&audio, &wrong_low);
    audio_play(&audio, &wrong_high);
    const SoundLoop not_a_loop = { SOUND_JUMP, 1.0f, 0.0f, 1.0f };
    const SoundLoop out_low = { (SoundId)-1, 1.0f, 0.0f, 1.0f };
    const SoundLoop out_high = { SOUND_COUNT, 1.0f, 0.0f, 1.0f };
    audio_set_loop(&audio, &not_a_loop);
    audio_set_loop(&audio, &out_low);
    audio_set_loop(&audio, &out_high);

    /* the soundtrack, once rendered, is replaced by a tiny one so that its seam is reached */
    SDL_WaitThread(audio.music_thread, NULL);
    audio.music_thread = NULL;
    SDL_LockAudioDevice(audio.device);
    music_free(&audio.music);
    audio.music.frames = 64;
    audio.music.data = calloc((size_t)audio.music.frames * 2, sizeof *audio.music.data);
    audio.music_position = 0;
    audio.music_ready = audio.music.data != NULL;
    SDL_UnlockAudioDevice(audio.device);

    /* more sounds than voices: the oldest is cut off; a loop that glides; the loop wrapping */
    for (int i = 0; i < AUDIO_MAX_VOICES + 4; i++) {
        const SoundEvent event = { (SoundId)(i % SOUND_COUNT), 1.0f, (float)(i % 3) - 1.0f, 1.0f };
        audio_play(&audio, &event);
    }
    audio_set_loop(&audio, &whirr);
    real_delay(200);
    const SoundLoop louder = { SOUND_BOOMERANG_WHIRR, 0.5f, -0.5f, 1.5f };
    audio_set_loop(&audio, &louder);
    real_delay(1500);                           /* the short sounds end; the loop comes round */
    const SoundLoop quiet = { SOUND_BOOMERANG_WHIRR, 0.0f, 0.0f, 1.0f };
    audio_set_loop(&audio, &quiet);
    real_delay(200);
    audio_shutdown(&audio);
    audio_shutdown(&audio);                     /* twice is harmless */
}

static void test_the_whole_game_with_sound(void)
{
    fault_reset();
    silence_audio(0);
    const Step steps[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },
        { 120, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 150, STEP_TAP, SDL_SCANCODE_Z },
        { 300, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--no-map" };
    CHECK(play(steps, COUNT(steps), 1000, 1, args) == EXIT_SUCCESS);
}

/* ---- The key map ---------------------------------------------------------------------------- */

static void test_the_keyboard_is_sampled(void)
{
    fault_reset();
    script_set(NULL, 0, 0);
    CHECK(platform_read_buttons() == 0);
}

/* SDL_TESTS=name runs only the tests whose name contains it (to find the slow ones). */
#define RUN(test)                                                                  \
    do {                                                                           \
        const char *only_ = getenv("SDL_TESTS");                                   \
        if (only_ == NULL || strstr(#test, only_) != NULL) {                       \
            const clock_t t0_ = clock();                                     \
            test();                                                                \
            printf("%-48s %5u ms\n", #test, (unsigned)((clock() - t0_) * 1000 / CLOCKS_PER_SEC));     \
            fflush(stdout);                                                        \
        }                                                                          \
    } while (0)

int main(void)
{
    fault_reset();
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    setenv("SDL_AUDIODRIVER", "dummy", 1);
    RUN(test_the_command_line);
    RUN(test_a_level_is_played);
    RUN(test_the_house_is_played);
    RUN(test_a_stage_is_played_alone_to_test_it);
    RUN(test_a_new_game_starts_in_the_house_and_its_kitchen_door_leads_to_the_forest);
    RUN(test_a_screen_without_vsync);
    RUN(test_the_menu_and_the_pause_menu);
    RUN(test_the_map_and_a_stage_cleared);
    RUN(test_money_and_what_he_holds_go_with_him_through_the_map);
    RUN(test_what_fails_at_start_up);
    RUN(test_each_picture_failing_in_turn);
    RUN(test_what_fails_in_the_game_itself);
    RUN(test_the_save_file_beside_the_game);
    RUN(test_the_path_beside_the_game);
    RUN(test_the_sound_card);
    RUN(test_the_whole_game_with_sound);
    RUN(test_draw_states);
    RUN(test_the_art_that_is_wrong);
    RUN(test_the_screens_that_fail_to_build);
    RUN(test_room_staircase_drawn);
    RUN(test_room_upper_staircase_drawn);
    RUN(test_room_bedroom_drawn);
    RUN(test_room_playroom_drawn);
    RUN(test_room_kitchen_drawn);
    RUN(test_the_map_drawn_in_every_state);
    RUN(test_the_room_drawn);
    RUN(test_the_keyboard_is_sampled);
    remove_save_file();
    printf("sdl tests: %d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
