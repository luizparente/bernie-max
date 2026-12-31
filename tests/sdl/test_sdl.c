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
#define _POSIX_C_SOURCE 200809L      /* setenv(): -std=c11 hides it on a strict libc (GitHub's runner), not on every machine */

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "core/config.h"
#include "platform/audio.h"
#include "platform/basepath.h"
#include "platform/gamepad.h"
#include "core/input.h"
#include "core/padmap.h"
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

#define CHECK_NEAR_F(actual, expected) CHECK(fabsf((actual) - (expected)) < 0.01f)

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

/* The controller's numbers (core/padmap.h), as a script writes them. */
enum { PAD_B = 0, PAD_A = 1, PAD_SELECT = 8, PAD_START = 9, AXIS_X = 0, AXIS_Y = 4, NEG = 0, MID = 1, POS = 2 };

static void write_save_file(const char *text);

/* A save that has the first stage cleared (the first stage still begins in the house, cleared or not). */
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
        { 220, STEP_ESCAPE, 0 },                    /* pause: CONTINUE, OPTIONS and MAIN MENU, no map */
        { 240, STEP_TAP, SDL_SCANCODE_UP },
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

/* The ending's test keys (world/finale_parts.h): each stands the player at its moment, and it is drawn and heard. */
static void test_each_part_of_the_ending_is_played_alone(void)
{
    static const char *const k_parts[] = { "dark-hole", "secret-chamber", "witch-fight", "witch-showdown", "sleigh-ride", "the-end" };
    const Step run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 120, STEP_TAP, SDL_SCANCODE_Z },
        { 500, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 600, STEP_QUIT, 0 },
    };
    silence_audio(1);
    for (int i = 0; i < COUNT(k_parts); i++) {
        fault_reset();
        const char *const args[] = { "--stage", k_parts[i] };
        CHECK(play(run, COUNT(run), 1500, 2, args) == EXIT_SUCCESS);
        CHECK(!script_overran());
    }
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
        { 100, STEP_TELEPORT, 0 },                  /* the goal: the stage is won, and the next stage (the cave) starts at once: no map, no menu */
        { 900, STEP_QUIT, 0 },
    };
    CHECK(play(won, COUNT(won), 2500, 2, forest) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(fault_calls(FAULT_GAME_INIT_STAGE) >= 2);               /* the forest, and the cave built right after it (2026-12-11, the user) */
    const Step menu[] = {
        { 40, STEP_ESCAPE, 0 },
        { 60, STEP_TAP, SDL_SCANCODE_UP },
        { 70, STEP_TAP, SDL_SCANCODE_RETURN },      /* MAIN MENU */
        { 200, STEP_QUIT, 0 },
    };
    CHECK(play(menu, COUNT(menu), 800, 2, forest) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* Glimmer Lake: the sky, the ice, the storm, the gulls and the sealions of a whole level, to its goal */
    const char *const lake[] = { "--stage", "glimmer-lake" };
    const Step lake_run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 200, STEP_TAP, SDL_SCANCODE_Z },
        { 400, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 450, STEP_TELEPORT, 0 },                  /* the goal */
        { 1200, STEP_QUIT, 0 },
    };
    CHECK(play(lake_run, COUNT(lake_run), 2500, 2, lake) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* Gingerbread Village: the candy street, its backdrop, tiles and music, played for a while (runs, jumps, punches, casts) */
    const char *const village[] = { "--stage", "gingerbread-village" };
    const Step village_run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 100, STEP_TAP, SDL_SCANCODE_Z },
        { 200, STEP_TAP, SDL_SCANCODE_X },
        { 400, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 600, STEP_QUIT, 0 },
    };
    CHECK(play(village_run, COUNT(village_run), 1500, 2, village) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* Blizzard Pass: the mountain pass, its wind, backdrop, fog, snow, tiles and music, played for a while (runs, jumps, punches, rings the staff's bell) */
    const char *const pass[] = { "--stage", "blizzard-pass" };
    const Step pass_run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 100, STEP_TAP, SDL_SCANCODE_Z },
        { 200, STEP_TAP, SDL_SCANCODE_X },
        { 400, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 600, STEP_QUIT, 0 },
    };
    CHECK(play(pass_run, COUNT(pass_run), 1500, 2, pass) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* Glacier Slide: the sledge ride (hops, snowballs, the sledge, the avalanche's haze, the music), played for a while */
    const char *const slide[] = { "--stage", "glacier-slide" };
    const Step slide_run[] = {
        { 60, STEP_TAP, SDL_SCANCODE_UP },
        { 120, STEP_TAP, SDL_SCANCODE_Z },
        { 200, STEP_KEY_DOWN, SDL_SCANCODE_X },
        { 400, STEP_KEY_UP, SDL_SCANCODE_X },
        { 500, STEP_TAP, SDL_SCANCODE_SPACE },
        { 700, STEP_QUIT, 0 },
    };
    CHECK(play(slide_run, COUNT(slide_run), 1500, 2, slide) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* Reindeer Stables: the yard, played for a while (running, jumping, punching, snow thrown, the backdrop, the creatures, the music) */
    const char *const stables[] = { "--stage", "reindeer-stables" };
    const Step stables_run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 90, STEP_TAP, SDL_SCANCODE_UP },
        { 200, STEP_TAP, SDL_SCANCODE_Z },
        { 300, STEP_TAP, SDL_SCANCODE_X },
        { 700, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 800, STEP_QUIT, 0 },
    };
    CHECK(play(stables_run, COUNT(stables_run), 1500, 2, stables) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* The Icebound Wreck: the frozen bay and the galleon, its list, backdrop, tiles and music, played for a while (runs, jumps, punches, looses the bow) */
    const char *const wreck[] = { "--stage", "icebound-wreck" };
    const Step wreck_run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 100, STEP_TAP, SDL_SCANCODE_Z },
        { 200, STEP_TAP, SDL_SCANCODE_X },
        { 400, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 600, STEP_QUIT, 0 },
    };
    CHECK(play(wreck_run, COUNT(wreck_run), 1500, 2, wreck) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* The Snow Fort: the ramparts, the gates, the maze, its creatures, the machines, backdrop, props and music, played for a while (runs, jumps, punches, raises the shield) */
    const char *const fort[] = { "--stage", "snow-fort" };
    const Step fort_run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 100, STEP_TAP, SDL_SCANCODE_Z },
        { 200, STEP_TAP, SDL_SCANCODE_X },
        { 400, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 600, STEP_QUIT, 0 },
    };
    /* Arctic Falls: the frozen river, the camp, the creatures and the waterfall's backdrop, music and spray, played for a while (runs, jumps, punches, casts) (also what the fort leads into) */
    const char *const falls[] = { "--stage", "arctic-falls" };
    const Step falls_run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 100, STEP_TAP, SDL_SCANCODE_Z },
        { 200, STEP_TAP, SDL_SCANCODE_X },
        { 400, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 600, STEP_QUIT, 0 },
    };
    CHECK(play(falls_run, COUNT(falls_run), 1500, 2, falls) == EXIT_SUCCESS);
    CHECK(play(fort_run, COUNT(fort_run), 1500, 2, fort) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* Abandoned Mine: the dark tunnels, the darkness pass, lamps, creatures and the cart's music, played for a while (runs, jumps, punches, casts) */
    const char *const mine[] = { "--stage", "abandoned-mine" };
    const Step mine_run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 100, STEP_TAP, SDL_SCANCODE_Z },
        { 200, STEP_TAP, SDL_SCANCODE_X },
        { 400, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 600, STEP_QUIT, 0 },
    };
    CHECK(play(mine_run, COUNT(mine_run), 1500, 2, mine) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* The Elf Workshop: the toy factory, its belts, backdrop, tiles and music, played for a while */
    const char *const workshop[] = { "--stage", "elf-workshop" };
    const Step workshop_run[] = {
        { 30, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },
        { 100, STEP_TAP, SDL_SCANCODE_Z },
        { 200, STEP_TAP, SDL_SCANCODE_X },
        { 400, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 600, STEP_QUIT, 0 },
    };
    CHECK(play(workshop_run, COUNT(workshop_run), 1500, 2, workshop) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* ...and its last belt carries him out: the machinery winds down, the stage is cleared and the pass is built next (the run is quit there) */
    const Step workshop_exit[] = {
        { 30, STEP_TELEPORT, 0 },
        { 1200, STEP_QUIT, 0 },
    };
    CHECK(play(workshop_exit, COUNT(workshop_exit), 2500, 2, workshop) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* ...and the pass's pole: the clouds part, the stage is cleared (nothing is built after it: the run ends) */
    const Step pass_exit[] = {
        { 30, STEP_TELEPORT, 0 },
        { 1200, STEP_QUIT, 0 },
    };
    CHECK(play(pass_exit, COUNT(pass_exit), 2500, 2, pass) == EXIT_SUCCESS);
    CHECK(!script_overran());

    /* a stage that cannot be built: a failure */
    fault_reset();
    fault_arm_always(FAULT_GAME_INIT_STAGE, 0);
    CHECK(play_for(10, 2, forest) == EXIT_FAILURE);
    fault_reset();

    /* no such stage, one not built yet, no stage at all */
    CHECK(play_for(10, 2, (const char *const[]){ "--stage", "the-garage" }) == EXIT_FAILURE);
    CHECK(play_for(10, 1, (const char *const[]){ "--stage" }) == EXIT_FAILURE);
    CHECK(play_for(10, 2, (const char *const[]){ "--room", "kitchen" }) == EXIT_FAILURE);    /* (the rooms are no longer started alone) */
    silence_audio(0);
}

/* New game: START GAME opens the map, and the first stage (not cleared yet) begins in the house; up in front of the
 * kitchen's open door is the forest, its far left the kitchen again. */
static void test_the_first_stage_from_the_map_starts_in_the_house_and_its_kitchen_door_leads_to_the_forest(void)
{
    fault_reset();
    silence_audio(1);
    remove_save_file();
    const char *const map[] = { "--map" };
    const Step steps[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },      /* START GAME: the map, even with no stage cleared */
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },     /* the first stage: the house, in the playroom */
        { 260, STEP_ENTER_ROOM, HOUSE_KITCHEN },    /* (the way there is walked in tests/test_housewalk.c) */
        { 270, STEP_PLACE, 612 },                   /* in front of the open half of the sliding door */
        { 280, STEP_KEY_DOWN, SDL_SCANCODE_UP },    /* the stage: the screen fades out and in */
        { 290, STEP_KEY_UP, SDL_SCANCODE_UP },
        { 360, STEP_KEY_DOWN, SDL_SCANCODE_LEFT },  /* to the far left of the forest: back in the kitchen */
        { 410, STEP_KEY_UP, SDL_SCANCODE_LEFT },     /* (let go while the screen is dark: he comes out standing at the door) */
        { 500, STEP_TAP, SDL_SCANCODE_UP },         /* the forest once more */
        { 580, STEP_TELEPORT, 0 },                  /* its goal: cleared, and the cave starts at once (no map between stages) */
        { 1660, STEP_ESCAPE, 0 },                   /* the cave: pause */
        { 1760, STEP_QUIT, 0 },
    };
    CHECK(play(steps, COUNT(steps), 3700, 1, map) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(save_says_cleared("frozen-forest"));                  /* kept at once */
    CHECK(fault_calls(FAULT_GAME_INIT_STAGE) >= 1);             /* and the cave was built straight after it */

    /* a house that cannot be built from the map: the game says so and stays on the map */
    remove_save_file();
    fault_reset();
    fault_arm_always(FAULT_GAME_INIT_ROOM, 0);
    const Step no_house[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },
        { 280, STEP_QUIT, 0 },
    };
    CHECK(play(no_house, COUNT(no_house), 900, 1, map) == EXIT_SUCCESS);
    CHECK(fault_fired(FAULT_GAME_INIT_ROOM));
    fault_reset();
    /* the pause menu in the house, from the map, offers the map: back on it, and then the menu */
    const Step pause[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },
        { 260, STEP_ESCAPE, 0 },
        { 280, STEP_TAP, SDL_SCANCODE_DOWN },
        { 290, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAP */
        { 450, STEP_ESCAPE, 0 },                    /* the map: back to the menu */
        { 500, STEP_QUIT, 0 },
    };
    CHECK(play(pause, COUNT(pause), 1100, 1, map) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(!save_says_cleared("frozen-forest"));                 /* nothing was won */

    /* the stage he is in, chosen again from the map: the same game, exactly where he left it, not a new one */
    const Step back[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },
        { 250, STEP_PLACE, 300 },                   /* somewhere of his own in the playroom */
        { 262, STEP_ESCAPE, 0 },
        { 280, STEP_TAP, SDL_SCANCODE_DOWN },
        { 290, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAP */
        { 450, STEP_TAP, SDL_SCANCODE_RETURN },     /* the stage he stands on: back into the game */
        { 520, STEP_QUIT, 0 },
    };
    CHECK(play(back, COUNT(back), 1100, 1, map) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(carry_log_count() == 1);                  /* one game was built in all */
    CHECK_NEAR_F(script_player_x(), 300.0f - 6.0f); /* and he is still where he was put (his left edge: his feet at 300, 12 wide) */

    /* ...but another stage chosen is a new game (the old one let go) */
    give_progress();                                /* (the next stage is open) */
    const Step elsewhere[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },
        { 250, STEP_PLACE, 300 },
        { 262, STEP_ESCAPE, 0 },
        { 280, STEP_TAP, SDL_SCANCODE_DOWN },
        { 290, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAP */
        { 350, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT }, /* along the path to the next stage */
        { 460, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 480, STEP_TAP, SDL_SCANCODE_RETURN },
        { 700, STEP_QUIT, 0 },
    };
    CHECK(play(elsewhere, COUNT(elsewhere), 1400, 1, map) == EXIT_SUCCESS);
    CHECK(carry_log_count() == 2);                  /* the house, and the stage he went to */

    /* the window closed in the house */
    const Step close_in_house[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },
        { 300, STEP_QUIT, 0 },
    };
    CHECK(play(close_in_house, COUNT(close_in_house), 1100, 1, map) == EXIT_SUCCESS);
    remove_save_file();
    silence_audio(0);
}

/* A machine with no vsync: the game waits a moment itself, on the menu, on the map and in a stage. */
static void test_a_screen_without_vsync(void)
{
    fault_reset();
    silence_audio(1);
    give_progress();
    fault_arm(FAULT_CREATE_RENDERER, 0);
    fault_arm(FAULT_RENDERER_INFO, 0);               /* (some SDLs say the plain renderer has it: here nobody says so) */
    const Step steps[] = {
        { 20, STEP_TAP, SDL_SCANCODE_RETURN },
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },      /* the first stage */
        { 400, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--map" };
    CHECK(play(steps, COUNT(steps), 800, 1, args) == EXIT_SUCCESS);
    CHECK(fault_fired(FAULT_CREATE_RENDERER) && fault_fired(FAULT_RENDERER_INFO));
    CHECK(script_game_ticks() > 0);
    fault_reset();
    silence_audio(0);
}

/* ---- The menu, the pause menu, and a new level each time ---------------------------------------------- */

static void test_the_menu_and_the_pause_menu(void)
{
    fault_reset();
    silence_audio(1);
    const Step steps[] = {
        { 10, STEP_TAP, SDL_SCANCODE_DOWN },
        { 20, STEP_TAP, SDL_SCANCODE_DOWN },
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },      /* HOW TO PLAY */
        { 60, STEP_ESCAPE, 0 },                     /* back */
        { 70, STEP_TAP, SDL_SCANCODE_UP },
        { 80, STEP_TAP, SDL_SCANCODE_UP },
        { 90, STEP_TAP, SDL_SCANCODE_RETURN },      /* START GAME */
        { 240, STEP_ESCAPE, 0 },                    /* paused */
        { 260, STEP_TAP, SDL_SCANCODE_UP },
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

/* ---- What he wears ------------------------------------------------------------------------------- */

static int save_says(const char *words)
{
    FILE *file = fopen(save_file_path(), "r");
    char text[2048] = { 0 };
    if (file != NULL) {
        (void)fread(text, 1, sizeof text - 1, file);
        fclose(file);
    }
    return strstr(text, words) != NULL;
}

/* An item taken in the start menu, one found in a stage and another taken up in its pause menu: all in the file at once, and there in the next session. */
static void test_what_he_finds_is_kept(void)
{
    fault_reset();
    silence_audio(1);
    write_save_file("{ \"world_map\": false, \"items\": { \"found\": [\"fire-lantern\"] } }");
    const Step steps[] = {
        { 20, STEP_TAP, SDL_SCANCODE_DOWN },
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },       /* OPTIONS */
        { 40, STEP_TAP, SDL_SCANCODE_DOWN },
        { 50, STEP_TAP, SDL_SCANCODE_RETURN },       /* ITEMS, on his bare hands */
        { 60, STEP_TAP, SDL_SCANCODE_RIGHT },
        { 70, STEP_TAP, SDL_SCANCODE_RETURN },       /* the boomerang: not found yet */
        { 80, STEP_TAP, SDL_SCANCODE_RIGHT },
        { 90, STEP_TAP, SDL_SCANCODE_RETURN },       /* the Fire Lantern */
        { 100, STEP_ESCAPE, 0 },
        { 110, STEP_ESCAPE, 0 },
        { 120, STEP_TAP, SDL_SCANCODE_UP },
        { 130, STEP_TAP, SDL_SCANCODE_RETURN },      /* START GAME */
        { 400, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--no-map" };
    CHECK(play(steps, COUNT(steps), 1200, 1, args) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(save_says("\"items\": { \"found\": [\"fire-lantern\"], \"held\": \"fire-lantern\" }"));
    CHECK(carry_log_count() >= 1 && carry_log_at(0).items.held == STAGE_ITEM_LANTERN);         /* he starts with it in his hand */

    const Step found[] = {
        { 20, STEP_TAP, SDL_SCANCODE_RETURN },       /* START GAME */
        { 300, STEP_GIVE_CANE, 0 },
        { 310, STEP_GIVE_BOOMERANG, 0 },
        { 400, STEP_ESCAPE, 0 },
        { 410, STEP_TAP, SDL_SCANCODE_DOWN },
        { 420, STEP_TAP, SDL_SCANCODE_RETURN },      /* OPTIONS */
        { 430, STEP_TAP, SDL_SCANCODE_DOWN },
        { 440, STEP_TAP, SDL_SCANCODE_RETURN },      /* ITEMS */
        { 450, STEP_TAP, SDL_SCANCODE_UP },          /* the last row, and... */
        { 460, STEP_TAP, SDL_SCANCODE_DOWN },        /* ...back to the first */
        { 470, STEP_TAP, SDL_SCANCODE_RIGHT },
        { 480, STEP_TAP, SDL_SCANCODE_RETURN },      /* the one beside the boomerang: the Fire Lantern */
        { 490, STEP_QUIT, 0 },
    };
    CHECK(play(found, COUNT(found), 1200, 1, args) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(save_says("\"found\": [\"boomerang\", \"fire-lantern\"]"));
    CHECK(save_says("\"held\": \"fire-lantern\""));                                           /* (the boomerang was in his hand when he found it) */
    remove_save_file();
    silence_audio(0);
}

/* Chosen in the start menu, changed in a stage's pause menu, seen on the map after it, and there again the next time the game is started. */
static void test_what_he_puts_on_is_kept(void)
{
    fault_reset();
    silence_audio(1);
    give_progress();
    const Step steps[] = {
        { 20, STEP_TAP, SDL_SCANCODE_DOWN },
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },       /* OPTIONS */
        { 40, STEP_TAP, SDL_SCANCODE_RETURN },       /* WARDROBE */
        { 50, STEP_TAP, SDL_SCANCODE_RIGHT },
        { 60, STEP_TAP, SDL_SCANCODE_RIGHT },
        { 70, STEP_TAP, SDL_SCANCODE_RETURN },       /* the bobble hat */
        { 80, STEP_ESCAPE, 0 },
        { 90, STEP_ESCAPE, 0 },                      /* the menu again */
        { 100, STEP_TAP, SDL_SCANCODE_UP },
        { 110, STEP_TAP, SDL_SCANCODE_RETURN },      /* START GAME -> the map */
        { 300, STEP_TAP, SDL_SCANCODE_RETURN },      /* the first stage */
        { 400, STEP_ESCAPE, 0 },
        { 410, STEP_TAP, SDL_SCANCODE_DOWN },
        { 420, STEP_TAP, SDL_SCANCODE_DOWN },
        { 430, STEP_TAP, SDL_SCANCODE_RETURN },      /* OPTIONS, in the stage */
        { 440, STEP_TAP, SDL_SCANCODE_RETURN },
        { 445, STEP_TAP, SDL_SCANCODE_UP },          /* round to the costumes, the last of the two... */
        { 455, STEP_TAP, SDL_SCANCODE_UP },          /* ...and up to the last row of the pants, over it: the red ones */
        { 465, STEP_TAP, SDL_SCANCODE_RETURN },
        { 480, STEP_ESCAPE, 0 },
        { 490, STEP_ESCAPE, 0 },                     /* the pause menu, still paused, on OPTIONS */
        { 500, STEP_TAP, SDL_SCANCODE_UP },
        { 510, STEP_TAP, SDL_SCANCODE_RETURN },      /* MAP */
        { 700, STEP_QUIT, 0 },
    };
    const char *const map[] = { "--map" };
    CHECK(play(steps, COUNT(steps), 1500, 1, map) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(save_says("\"wardrobe\": { \"hat\": \"bobble\", \"pants\": \"red\" }"));
    CHECK(save_says_cleared("frozen-forest"));                   /* and nothing else in the file was lost */

    /* Another session, with a controller: it starts in what he had on, and only the scarf changes. Start goes back, for want of an Esc. */
    const Step pad[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 20, STEP_PAD_TAP, PAD_A },                 /* START GAME */
        { 200, STEP_PAD_TAP, PAD_START },            /* paused */
        { 210, STEP_TAP, SDL_SCANCODE_UP },
        { 220, STEP_PAD_TAP, PAD_A },                /* MAIN MENU */
        { 400, STEP_TAP, SDL_SCANCODE_DOWN },
        { 410, STEP_PAD_TAP, PAD_START },            /* OPTIONS: Start chooses there, as ever */
        { 420, STEP_PAD_TAP, PAD_SELECT },           /* WARDROBE */
        { 430, STEP_TAP, SDL_SCANCODE_DOWN },
        { 440, STEP_TAP, SDL_SCANCODE_DOWN },        /* (from the bobble hat) the blue scarf */
        { 450, STEP_PAD_TAP, PAD_A },
        { 470, STEP_PAD_TAP, PAD_START },            /* back to the list... */
        { 480, STEP_PAD_TAP, PAD_START },            /* ...and to the menu */
        { 490, STEP_TAP, SDL_SCANCODE_UP },
        { 500, STEP_PAD_TAP, PAD_START },            /* START GAME */
        { 700, STEP_QUIT, 0 },
    };
    const char *const no_map[] = { "--no-map" };
    CHECK(play(pad, COUNT(pad), 1500, 1, no_map) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(save_says("\"wardrobe\": { \"hat\": \"bobble\", \"scarf\": \"blue\", \"pants\": \"red\" }"));
    CHECK(script_game_ticks() > 200);                /* he was in the game before and after */
    remove_save_file();
    silence_audio(0);
}

/* The knight armor: refused until the game is beaten, then worn, written down, and still on him in the next session. */
static void test_the_armor_after_the_game(void)
{
    const Step steps[] = {
        { 20, STEP_TAP, SDL_SCANCODE_DOWN },
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },       /* OPTIONS */
        { 40, STEP_TAP, SDL_SCANCODE_RETURN },       /* WARDROBE */
        { 50, STEP_TAP, SDL_SCANCODE_RIGHT },
        { 60, STEP_TAP, SDL_SCANCODE_UP },           /* round to the costumes: the armor */
        { 70, STEP_TAP, SDL_SCANCODE_RETURN },
        { 90, STEP_ESCAPE, 0 },
        { 100, STEP_ESCAPE, 0 },
        { 120, STEP_QUIT, 0 },
    };
    const Step play_on[] = {
        { 20, STEP_TAP, SDL_SCANCODE_RETURN },       /* START GAME -> the map */
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },      /* the stage */
        { 400, STEP_QUIT, 0 },
    };
    const char *const map[] = { "--map" };
    fault_reset();
    silence_audio(1);
    give_progress();
    CHECK(play(steps, COUNT(steps), 1500, 1, map) == EXIT_SUCCESS);
    CHECK(!save_says("wardrobe"));

    write_save_file("{ \"world_map\": true, \"progress\": { \"cleared\": [\"frozen-forest\", \"cold-cemetery\"] } }");
    CHECK(play(steps, COUNT(steps), 1500, 1, map) == EXIT_SUCCESS);
    CHECK(save_says("\"wardrobe\": { \"costume\": \"knight\" }"));
    CHECK(play(play_on, COUNT(play_on), 1500, 1, map) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(save_says("\"wardrobe\": { \"costume\": \"knight\" }"));
    remove_save_file();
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
        { 800, STEP_ESCAPE, 0 },                     /* pause: MAP under CONTINUE */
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

/* The second stage is played from the map itself (the first begins in the house): the cave, cleared, is saved. */
static void test_the_cave_stage_is_played_from_the_map(void)
{
    fault_reset();
    silence_audio(1);
    give_progress();
    const Step steps[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },       /* START GAME -> the map */
        { 100, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },  /* east along the road to Ember Caverns (open: the forest is cleared) */
        { 330, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 350, STEP_TAP, SDL_SCANCODE_RETURN },      /* the stage: no house, the cave itself */
        { 500, STEP_TELEPORT, 0 },                   /* its goal: cleared, and the next stage (the lake) starts at once */
        { 1500, STEP_ESCAPE, 0 },                    /* the lake: pause */
        { 1600, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--map" };
    CHECK(play(steps, COUNT(steps), 3200, 1, args) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(save_says_cleared("ember-caverns"));
    CHECK(fault_calls(FAULT_GAME_INIT_STAGE) >= 2);              /* the cave, and the lake after it */
    silence_audio(0);
}

/* The lake's plane takes him away: from the map, touching it flies on into Aurora Ridge, and the lake is won and kept whatever comes of the flight. */
static void test_the_lakes_plane_flies_on_into_the_sky_and_the_lake_is_kept(void)
{
    fault_reset();
    silence_audio(1);
    write_save_file("{ \"world_map\": true, \"progress\": { \"cleared\": [\"frozen-forest\", \"ember-caverns\"] } }");
    const Step steps[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },       /* START GAME -> the map */
        { 100, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },  /* east along the road to Ember Caverns... */
        { 330, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 350, STEP_KEY_DOWN, SDL_SCANCODE_RIGHT },  /* ...and on to Glimmer Lake (open: the cave is cleared) */
        { 580, STEP_KEY_UP, SDL_SCANCODE_RIGHT },
        { 600, STEP_TAP, SDL_SCANCODE_RETURN },      /* the lake */
        { 800, STEP_TELEPORT, 0 },                   /* the plane: he climbs in, it takes off, the fade, the sky (about 130 ticks) */
        { 1100, STEP_ESCAPE, 0 },                    /* in the sky: pause */
        { 1130, STEP_TAP, SDL_SCANCODE_DOWN },
        { 1140, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAP */
        { 1500, STEP_ESCAPE, 0 },                    /* the map: back to the menu */
        { 1600, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--map" };
    CHECK(play(steps, COUNT(steps), 3200, 1, args) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(save_says_cleared("glimmer-lake"));                   /* he took off from it */
    CHECK(!save_says_cleared("aurora-ridge"));                  /* and has not finished the flight */
    silence_audio(0);
}

static void test_money_and_what_he_holds_go_with_him_through_the_map(void)
{
    fault_reset();
    silence_audio(1);
    give_progress();
    const Step steps[] = {
        { 30, STEP_TAP, SDL_SCANCODE_RETURN },       /* START GAME -> the map */
        { 100, STEP_TAP, SDL_SCANCODE_RETURN },      /* the first stage, from the house: he has nothing */
        { 160, STEP_GIVE_MONEY, 8 },
        { 170, STEP_GIVE_CANE, 0 },
        { 210, STEP_ENTER_ROOM, HOUSE_KITCHEN },
        { 220, STEP_PLACE, 612 },                    /* in front of the open half of the sliding door */
        { 230, STEP_KEY_DOWN, SDL_SCANCODE_UP },     /* out into the forest */
        { 240, STEP_KEY_UP, SDL_SCANCODE_UP },
        { 330, STEP_TELEPORT, 0 },                   /* the goal: stage cleared, back on the map */
        { 1100, STEP_TAP, SDL_SCANCODE_RETURN },     /* the stage again, from the house: money and the cane come along */
        { 1160, STEP_GIVE_MONEY, 4 },
        { 1170, STEP_GIVE_BOOMERANG, 0 },            /* the cane for the boomerang, in the air */
        { 1200, STEP_ESCAPE, 0 },
        { 1230, STEP_TAP, SDL_SCANCODE_DOWN },
        { 1240, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAP: the pause menu's way back */
        { 1400, STEP_TAP, SDL_SCANCODE_RETURN },     /* the stage he is in, once more: the same game back, with all he had (no new game) */
        { 1500, STEP_ESCAPE, 0 },
        { 1530, STEP_TAP, SDL_SCANCODE_UP },
        { 1540, STEP_TAP, SDL_SCANCODE_RETURN },     /* MAIN MENU: the next game keeps his money and his items */
        { 1600, STEP_TAP, SDL_SCANCODE_RETURN },     /* START GAME -> the map */
        { 1700, STEP_TAP, SDL_SCANCODE_RETURN },     /* a stage */
        { 1800, STEP_QUIT, 0 },
    };
    const char *const args[] = { "--map" };
    CHECK(play(steps, COUNT(steps), 3500, 1, args) == EXIT_SUCCESS);
    CHECK(!script_overran());
    /* Every way into a place applies what he carries (the house, and the door out of its kitchen into the forest): so the
     * log is read from its ends, and for the one in the middle by what it holds. */
    const int entries = carry_log_count();
    CHECK(entries >= 3);
    if (entries >= 3) {
        const Carry first = carry_log_at(0);
        CHECK(first.money == 0 && first.sword_hits == 0 && first.items.found == 0u);
        bool again = false;
        for (int i = 1; i < entries - 1; i++) {
            const Carry c = carry_log_at(i);
            again = again || (c.money == 8 && c.sword_hits == 3 && c.items.held == STAGE_ITEM_NONE);      /* money and the cane come along */
        }
        CHECK(again);
        /* The stage chosen again from the map (1400) is the game he left, so it has no entry of its own; the last one is the
         * new game after the main menu. */
        const Carry fresh = carry_log_at(entries - 1);
        CHECK(fresh.money == 12 && fresh.sword_hits == 0);    /* money is always kept (the save file)... */
        CHECK(fresh.items.found == 1u << STAGE_ITEM_BOOMERANG && fresh.items.held == STAGE_ITEM_BOOMERANG);     /* ...and so is every item, with the one in his hand */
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
        { 200, STEP_TAP, SDL_SCANCODE_RETURN },
        { 260, STEP_ENTER_ROOM, HOUSE_KITCHEN },
        { 270, STEP_PLACE, 612 },
        { 280, STEP_KEY_DOWN, SDL_SCANCODE_UP },
        { 290, STEP_KEY_UP, SDL_SCANCODE_UP },
        { 420, STEP_TELEPORT, 0 },
        { 1300, STEP_QUIT, 0 },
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
    /* how many allocations the sound bank makes (the soundtracks wait for the first request, so none are made) */
    static const Fault kinds[] = { FAULT_MALLOC, FAULT_CALLOC };
    long bank_calls[2];
    fault_reset();
    CHECK(audio_init(&audio));
    CHECK(audio.music_thread == NULL && !audio.music_started);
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
    audio_set_music(&audio, MUSIC_TRACK_WINTER);
    audio_shutdown(&audio);
    fault_reset();
    fault_arm(FAULT_CREATE_THREAD, 0);
    CHECK(audio_init(&audio));
    audio_set_music(&audio, MUSIC_TRACK_WINTER);        /* no music, but sound */
    CHECK(audio.music_thread == NULL && audio.music_started);
    audio_set_music(&audio, MUSIC_TRACK_MAP);           /* not tried again */
    CHECK(audio.music_thread == NULL);
    audio_shutdown(&audio);
    fault_reset();

    /* the soundtrack asked for first is made first: the cave's is ready while the winter one is still being made */
    CHECK(audio_init(&audio));
    audio_set_music(&audio, MUSIC_TRACK_CAVE);
    bool cave_ready = false;
    bool winter_ready = false;
    for (int waited = 0; waited < 20000 && !cave_ready; waited += 2) {
        SDL_LockAudioDevice(audio.device);
        cave_ready = audio.track_ready[MUSIC_TRACK_CAVE];
        winter_ready = audio.track_ready[MUSIC_TRACK_WINTER];
        SDL_UnlockAudioDevice(audio.device);
        if (!cave_ready) {
            real_delay(2);
        }
    }
    CHECK(cave_ready && !winter_ready);
    audio_shutdown(&audio);

    /* silence when there is no device */
    Audio none;
    memset(&none, 0, sizeof none);
    const SoundEvent jump = { SOUND_JUMP, 1.0f, 0.0f, 1.0f };
    const SoundLoop whirr = { SOUND_BOOMERANG_WHIRR, 1.0f, 0.0f, 1.0f };
    audio_play(&none, &jump);
    audio_set_loop(&none, &whirr);
    audio_set_music(&none, MUSIC_TRACK_CAVE);       /* (no device: nothing to do) */

    /* the real thing, on the dummy card */
    CHECK(audio_init(&audio));
    audio_set_music(&audio, MUSIC_TRACK_WINTER);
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

    /* the soundtracks, once rendered, are replaced by tiny ones so that their seams are reached */
    SDL_WaitThread(audio.music_thread, NULL);
    audio.music_thread = NULL;
    SDL_LockAudioDevice(audio.device);
    for (int t = 0; t < MUSIC_TRACK_COUNT; t++) {
        music_free(&audio.tracks[t]);
        audio.tracks[t].frames = 64;
        audio.tracks[t].data = calloc((size_t)audio.tracks[t].frames * 2, sizeof *audio.tracks[t].data);
        audio.track_position[t] = 0;
        audio.track_ready[t] = audio.tracks[t].data != NULL;
        audio.track_gain[t] = 0.0f;
    }
    audio.track_ready[MUSIC_TRACK_CAVE] = false;        /* one that is still being rendered: waited for in silence */
    SDL_UnlockAudioDevice(audio.device);
    CHECK(audio.music_wanted == MUSIC_TRACK_WINTER);

    /* asking for another soundtrack: it fades in as the first fades out, and each wraps */
    real_delay(100);
    CHECK(audio.track_gain[MUSIC_TRACK_WINTER] > 0.0f);
    audio_set_music(&audio, MUSIC_TRACK_MAP);
    CHECK(audio.music_wanted == MUSIC_TRACK_MAP);
    audio_set_music(&audio, MUSIC_TRACK_COUNT);         /* not a track: ignored */
    audio_set_music(&audio, (MusicTrack)-1);
    CHECK(audio.music_wanted == MUSIC_TRACK_MAP);
    real_delay(1800);
    CHECK(audio.track_gain[MUSIC_TRACK_MAP] >= 0.99f);
    CHECK(audio.track_gain[MUSIC_TRACK_WINTER] <= 0.01f);
    audio_set_music(&audio, MUSIC_TRACK_CAVE);          /* not rendered yet: everything fades out */
    real_delay(1800);
    CHECK(audio.track_gain[MUSIC_TRACK_MAP] <= 0.01f);
    audio_set_music(&audio, MUSIC_TRACK_WINTER);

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

/* ---- A USB controller ------------------------------------------------------------------------------ */

/* Plugged in during play, it drives him: the stick walks, B jumps, A attacks as the place allows. */
static void test_a_usb_controller_plays_the_game(void)
{
    fault_reset();
    silence_audio(1);
    const char *const level[] = { "--no-menu", "--seed", "3", "--difficulty", "0.8" };
    const Step walk[] = {
        { 5, STEP_PAD_PLUG, 12 },                   /* a pad with the buttons of the real one */
        { 12, STEP_PAD_DOWN, PAD_A },               /* standing at the start, on snow: a snowball, for as long as it is held */
        { 18, STEP_PAD_UP, PAD_A },
        { 20, STEP_PAD_AXIS, AXIS_X + POS },
        { 50, STEP_PAD_AXIS, AXIS_X + MID },
        { 55, STEP_PAD_AXIS, AXIS_X + NEG },
        { 80, STEP_PAD_AXIS, AXIS_X + MID },
        { 85, STEP_PAD_AXIS, AXIS_Y + POS },        /* down */
        { 100, STEP_PAD_AXIS, AXIS_Y + NEG },       /* up */
        { 110, STEP_PAD_AXIS, AXIS_Y + MID },
        { 115, STEP_PAD_TAP, PAD_B },               /* jump */
        { 235, STEP_PAD_HAT, PAD_HAT_LEFT },        /* a pad whose direction pad is a hat */
        { 250, STEP_PAD_HAT, 0 },
        { 255, STEP_PAD_TAP, PAD_SELECT },          /* Select does nothing in the game: it neither pauses nor anything else */
        { 260, STEP_PAD_UNPLUG, 0 },
        { 300, STEP_QUIT, 0 },
    };
    CHECK(play(walk, COUNT(walk), 1000, 5, level) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK(script_game_ticks() > 280);               /* all 300 frames were the game's: nothing paused it */
    const unsigned seen = script_buttons_seen();
    CHECK((seen & BUTTON_RIGHT) != 0u && (seen & BUTTON_LEFT) != 0u);
    CHECK((seen & BUTTON_DOWN) != 0u && (seen & BUTTON_UP) != 0u);
    CHECK((seen & BUTTON_JUMP) != 0u);
    CHECK((seen & BUTTON_SNOW) != 0u);              /* A, on snow */
    CHECK((seen & BUTTON_UP) != 0u);                /* (Up also jumps: BUTTON_JUMP came with it, as the keyboard's Up does) */
    CHECK((seen & BUTTON_PUNCH) == 0u && (seen & BUTTON_ATTACK) == 0u);    /* (the game never sees A itself) */
    CHECK(script_pads_open() == 0);                 /* all let go when the game ends */

    /* Start pauses (the game stands still), Select chooses CONTINUE, Start again pauses and Start closes it, and A and B choose too */
    const Step pausing[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 60, STEP_PAD_TAP, PAD_START },            /* paused */
        { 200, STEP_PAD_TAP, PAD_SELECT },          /* CONTINUE */
        { 220, STEP_PAD_TAP, PAD_START },           /* paused again */
        { 250, STEP_PAD_TAP, PAD_START },           /* ...and Start closes it, as Esc does, with no change */
        { 270, STEP_PAD_TAP, PAD_START },           /* once more */
        { 290, STEP_PAD_TAP, PAD_A },               /* A chooses CONTINUE (nothing is thrown) */
        { 310, STEP_PAD_TAP, PAD_START },
        { 330, STEP_PAD_TAP, PAD_B },               /* B chooses CONTINUE */
        { 400, STEP_QUIT, 0 },
    };
    CHECK(play(pausing, COUNT(pausing), 1000, 5, level) == EXIT_SUCCESS);
    CHECK(!script_overran());
    /* 400 frames, of which 60..200, 220..250, 270..290, 310..330 were spent in the pause menu: 210 */
    CHECK(script_game_ticks() > 160 && script_game_ticks() < 240);
    CHECK((script_buttons_seen() & BUTTON_SNOW) == 0u);

    /* A pad only paused for good: Start and then nothing but waiting */
    const Step frozen[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 50, STEP_PAD_TAP, PAD_START },
        { 300, STEP_QUIT, 0 },
    };
    CHECK(play(frozen, COUNT(frozen), 600, 5, level) == EXIT_SUCCESS);
    CHECK(script_game_ticks() < 100);
    silence_audio(0);
}

/* A is a punch where there is no snow (the house) and a swing with a cane in his hand, a snowball on snow with a boomerang that is away. */
static void test_the_attack_button_picks_the_attack(void)
{
    fault_reset();
    silence_audio(1);
    const char *const house[] = { "--stage", "house" };
    const Step in_the_house[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 60, STEP_PAD_TAP, PAD_A },
        { 120, STEP_QUIT, 0 },
    };
    CHECK(play(in_the_house, COUNT(in_the_house), 400, 2, house) == EXIT_SUCCESS);
    CHECK((script_buttons_seen() & BUTTON_PUNCH) != 0u);
    CHECK((script_buttons_seen() & BUTTON_SNOW) == 0u);          /* no snow indoors */

    const char *const forest[] = { "--stage", "frozen-forest" };
    const Step with_a_cane[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 30, STEP_GIVE_CANE, 0 },
        { 60, STEP_PAD_TAP, PAD_A },
        { 120, STEP_QUIT, 0 },
    };
    CHECK(play(with_a_cane, COUNT(with_a_cane), 400, 2, forest) == EXIT_SUCCESS);
    CHECK((script_buttons_seen() & BUTTON_PUNCH) != 0u);         /* swung, not thrown */
    CHECK((script_buttons_seen() & BUTTON_SNOW) == 0u);

    const Step boomerang_away[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 30, STEP_GIVE_BOOMERANG, 0 },
        { 60, STEP_PAD_TAP, PAD_A },
        { 120, STEP_QUIT, 0 },
    };
    CHECK(play(boomerang_away, COUNT(boomerang_away), 400, 2, forest) == EXIT_SUCCESS);
    silence_audio(0);
}

/* Select, Start, A and B all choose in the main menu; the map takes Select, A and B. */
static void test_a_usb_controller_drives_the_menu_and_the_map(void)
{
    fault_reset();
    silence_audio(1);
    give_progress();
    const char *const menu[] = { "--no-map" };
    const Step start[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 40, STEP_PAD_AXIS, AXIS_Y + POS },        /* down: OPTIONS */
        { 45, STEP_PAD_AXIS, AXIS_Y + MID },
        { 50, STEP_PAD_AXIS, AXIS_Y + NEG },        /* and up again */
        { 55, STEP_PAD_AXIS, AXIS_Y + MID },
        { 80, STEP_PAD_TAP, PAD_SELECT },           /* START GAME */
        { 200, STEP_QUIT, 0 },
    };
    CHECK(play(start, COUNT(start), 600, 1, menu) == EXIT_SUCCESS);
    CHECK(script_game_ticks() > 50);

    const Step with_start[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 30, STEP_PAD_TAP, PAD_START },            /* Start chooses in the main menu: START GAME */
        { 200, STEP_QUIT, 0 },
    };
    CHECK(play(with_start, COUNT(with_start), 600, 1, menu) == EXIT_SUCCESS);
    CHECK(script_game_ticks() > 50);

    const Step with_a[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 30, STEP_PAD_TAP, PAD_A },
        { 200, STEP_QUIT, 0 },
    };
    CHECK(play(with_a, COUNT(with_a), 600, 1, menu) == EXIT_SUCCESS);
    CHECK(script_game_ticks() > 50);

    const Step with_b[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 30, STEP_PAD_TAP, PAD_B },
        { 200, STEP_QUIT, 0 },
    };
    CHECK(play(with_b, COUNT(with_b), 600, 1, menu) == EXIT_SUCCESS);
    CHECK(script_game_ticks() > 50);

    /* the map: Select begins the game, which opens the map; a walk along a path with the stick; Select enters the stage */
    const char *const mapped[] = { "--map" };
    const Step map[] = {
        { 5, STEP_PAD_PLUG, 12 },
        { 30, STEP_PAD_TAP, PAD_SELECT },           /* START GAME -> the map */
        { 160, STEP_PAD_AXIS, AXIS_X + POS },
        { 260, STEP_PAD_AXIS, AXIS_X + MID },
        { 270, STEP_PAD_TAP, PAD_A },               /* a stage */
        { 700, STEP_QUIT, 0 },
    };
    CHECK(play(map, COUNT(map), 1500, 1, mapped) == EXIT_SUCCESS);
    remove_save_file();
    silence_audio(0);
}

/* Any number of controllers, plugged and unplugged at any moment: the ones past the limit are not kept, and every one that is plugged in later still works. */
static void test_controllers_come_and_go(void)
{
    fault_reset();
    silence_audio(1);
    const char *const level[] = { "--no-menu", "--seed", "3", "--difficulty", "0.8" };
    enum { PLUGS = 20 };                            /* more than the game keeps, whatever real controllers are plugged in too */
    Step steps[PLUGS * 2 + 8];
    int count = 0;
    for (int pad = 0; pad < PLUGS; pad++) {
        steps[count++] = (Step){ 5 + pad, STEP_PAD_PLUG, pad == PLUGS - 1 ? 40 : 12 };   /* the last has more buttons than a mask holds */
    }
    steps[count++] = (Step){ 40, STEP_PAD_DOWN, PAD_B };
    steps[count++] = (Step){ 60, STEP_PAD_UP, PAD_B };
    for (int pad = 0; pad < PLUGS; pad++) {
        steps[count++] = (Step){ 100 + pad, STEP_PAD_UNPLUG, 0 };      /* every one of them, the ones that were never kept too */
    }
    steps[count++] = (Step){ 140, STEP_PAD_PLUG, 12 };                 /* and a new one, in another port */
    steps[count++] = (Step){ 150, STEP_PAD_TAP, PAD_B };
    steps[count++] = (Step){ 200, STEP_QUIT, 0 };
    CHECK(play(steps, count, 600, 5, level) == EXIT_SUCCESS);
    CHECK(!script_overran());
    CHECK((script_buttons_seen() & BUTTON_JUMP) != 0u);        /* the plug that came last works */
    silence_audio(0);
}

/* The Start button, with no game, no problem. */
static void test_the_pad_buttons_with_nothing_plugged_in(void)
{
    fault_reset();
    CHECK(gamepad_count() == 0);
    CHECK(gamepad_read() == 0u);
    SDL_Event down;
    memset(&down, 0, sizeof down);
    down.type = SDL_JOYBUTTONDOWN;
    down.jbutton.button = PAD_START;
    CHECK(gamepad_event(&down));
    down.jbutton.button = PAD_A;
    CHECK(!gamepad_event(&down));
    down.type = SDL_JOYBUTTONUP;
    down.jbutton.button = PAD_START;
    CHECK(!gamepad_event(&down));
    down.type = SDL_JOYDEVICEREMOVED;                          /* one that was never there */
    down.jdevice.which = 77;
    CHECK(!gamepad_event(&down));
    CHECK(gamepad_count() == 0);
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
    RUN(test_each_part_of_the_ending_is_played_alone);
    RUN(test_the_first_stage_from_the_map_starts_in_the_house_and_its_kitchen_door_leads_to_the_forest);
    RUN(test_a_screen_without_vsync);
    RUN(test_the_menu_and_the_pause_menu);
    RUN(test_what_he_puts_on_is_kept);
    RUN(test_the_armor_after_the_game);
    RUN(test_what_he_finds_is_kept);
    RUN(test_the_map_and_a_stage_cleared);
    RUN(test_the_cave_stage_is_played_from_the_map);
    RUN(test_the_lakes_plane_flies_on_into_the_sky_and_the_lake_is_kept);
    RUN(test_money_and_what_he_holds_go_with_him_through_the_map);
    RUN(test_what_fails_at_start_up);
    RUN(test_each_picture_failing_in_turn);
    RUN(test_what_fails_in_the_game_itself);
    RUN(test_the_save_file_beside_the_game);
    RUN(test_the_path_beside_the_game);
    RUN(test_the_sound_card);
    RUN(test_the_whole_game_with_sound);
    RUN(test_draw_states);
    RUN(test_the_outfit_drawn);
    RUN(test_the_items_drawn);
    RUN(test_the_creatures_drawn_from_shapes);
    RUN(test_the_village_drawn);
    RUN(test_the_stables_drawn);
    RUN(test_the_workshop_drawn);
    RUN(test_the_pass_drawn);
    RUN(test_the_slide_drawn);
    RUN(test_the_wreck_drawn);
    RUN(test_every_state_drawn);
    RUN(test_the_ending_drawn);
    RUN(test_the_falls_drawn);
    RUN(test_the_fort_drawn);
    RUN(test_the_ice_shards_and_ground_tops_drawn);
    RUN(test_the_mine_drawn);
    RUN(test_the_flame_light_drawn);
    RUN(test_the_one_glow);
    RUN(test_no_feet_show_under_what_stands);
    RUN(test_the_ground_is_drawn_the_same_before_and_after_the_blocks_on_it_are_broken);
    RUN(test_the_tumble_drawn);
    RUN(test_claire_drawn);
    RUN(test_barney_drawn);
    RUN(test_bernie_as_the_icon);
    RUN(test_the_icons_head_is_scaled_in_whole_pixels);
    RUN(test_the_art_that_is_wrong);
    RUN(test_the_screens_that_fail_to_build);
    RUN(test_room_staircase_drawn);
    RUN(test_room_upper_staircase_drawn);
    RUN(test_room_bedroom_drawn);
    RUN(test_room_playroom_drawn);
    RUN(test_room_kitchen_drawn);
    RUN(test_the_map_drawn_in_every_state);
    RUN(test_the_room_drawn);
    RUN(test_a_usb_controller_plays_the_game);
    RUN(test_the_attack_button_picks_the_attack);
    RUN(test_a_usb_controller_drives_the_menu_and_the_map);
    RUN(test_controllers_come_and_go);
    RUN(test_the_pad_buttons_with_nothing_plugged_in);
    RUN(test_the_keyboard_is_sampled);
    remove_save_file();
    printf("sdl tests: %d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
