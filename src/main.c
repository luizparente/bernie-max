/*
 * main.c - Entry point and fixed-timestep game loop.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "platform/audio.h"
#include "core/config.h"
#include "presentation/fx.h"
#include "world/game.h"
#include "core/input.h"
#include "world/levelgen.h"
#include "ui/menu.h"
#include "ui/pause.h"
#include "platform/platform.h"
#include "render/render.h"
#include "render/render_menu.h"
#include "core/rng.h"
#include "sound/sfx.h"
#include "render/sprites.h"

/* A long stall (window drag, breakpoint) must not trigger a catch-up storm. */
#define MAX_FRAME_SECONDS 0.25

/* Difficulty of the generated levels, from 0 (gentle) to 1 (demanding). */
#define DEFAULT_DIFFICULTY 0.5f

/* The game fades in from black over this long, as the menu fades out. */
#define GAME_FADE_IN_SECONDS 0.4

typedef struct Options {
    bool show_help;
    bool skip_menu;
    bool have_seed;
    uint32_t seed;
    float difficulty;
} Options;

static void print_usage(const char *program)
{
    printf("%s\n\n"
           "usage: %s [--seed N] [--difficulty D] [--no-menu] [--help]\n\n"
           "Every level is generated at random, so each play is different.\n"
           "The game opens on its start menu (arrows, Enter, Esc).\n"
           "  --no-menu        skip the menu and play at once\n"
           "  --seed N         play the level built from seed N (each level's\n"
           "                   seed is printed as it starts, to replay it)\n"
           "  --difficulty D   from 0 (gentle) to 1 (demanding), default %.1f\n"
           "The game always runs fullscreen.\n\n"
           "controls:\n"
           "  Left/Right or A/D    move\n"
           "  Down or S            duck\n"
           "  Z, Space, Up or W    jump (hold for a higher jump)\n"
           "  X, J, Ctrl or Alt    punch (breaks presents)\n"
           "  hold Shift           scoop up snow and throw it, over and over\n"
           "                       (only standing on snowy ground)\n"
           "                       (he cannot walk or jump meanwhile; keep it down\n"
           "                       until the ball leaves his hand, or the throw\n"
           "                       is aborted)\n"
           "  Down in front of the golden boomerang (once per level, in the first\n"
           "                       half) picks it up; Shift then throws it: it flies\n"
           "                       out, curves back and returns to his hand wherever\n"
           "                       he is, knocking down penguins and breaking presents\n"
           "  Down in front of any item stuck in the ground (a candy cane, the\n"
           "                       boomerang) takes it; with a full hand it swaps: what\n"
           "                       he holds is stuck back where the other stood.\n"
           "                       A held cane or the boomerang may be thrown in\n"
           "                       mid-air too\n"
           "  F1                   show hitboxes\n"
           "  Esc                  pause (Continue / Main menu)\n",
           GAME_TITLE, program, (double)DEFAULT_DIFFICULTY);
}

static bool parse_seed(const char *text, uint32_t *seed)
{
    char *end;
    errno = 0;
    const unsigned long long value = strtoull(text, &end, 0);
    if (end == text || *end != '\0' || errno != 0 || value > UINT32_MAX) {
        return false;
    }
    *seed = (uint32_t)value;
    return true;
}

static bool parse_difficulty(const char *text, float *difficulty)
{
    char *end;
    errno = 0;
    const float value = strtof(text, &end);
    if (end == text || *end != '\0' || errno != 0 || !(value >= 0.0f) ||
        value > 1.0f) {
        return false;
    }
    *difficulty = value;
    return true;
}

/* Returns false (after printing why) if the command line is invalid. */
static bool parse_args(int argc, char **argv, Options *options)
{
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        const bool has_value = i + 1 < argc;

        if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0) {
            options->show_help = true;
        } else if (strcmp(arg, "--no-menu") == 0) {
            options->skip_menu = true;
        } else if (strcmp(arg, "--seed") == 0 && has_value) {
            if (!parse_seed(argv[++i], &options->seed)) {
                fprintf(stderr, "invalid seed: %s\n", argv[i]);
                return false;
            }
            options->have_seed = true;
        } else if (strcmp(arg, "--difficulty") == 0 && has_value) {
            if (!parse_difficulty(argv[++i], &options->difficulty)) {
                fprintf(stderr, "difficulty must be from 0 to 1: %s\n",
                        argv[i]);
                return false;
            }
        } else {
            fprintf(stderr, "unknown or incomplete argument: %s\n", arg);
            return false;
        }
    }
    return true;
}

/* A seed that differs from run to run: the clock, mixed with the CPU timer. */
static uint32_t fresh_seed(void)
{
    const uint64_t clock = (uint64_t)time(NULL);
    const uint64_t timer = (uint64_t)SDL_GetPerformanceCounter();
    return rng_hash((uint32_t)(clock ^ (clock >> 32)) ^
                    rng_hash((uint32_t)(timer ^ (timer >> 32))));
}

/* Time keeping for a fixed-step loop: how many ticks the last frame was worth. */
typedef struct Clock {
    Uint64 previous;
    double accumulator;
} Clock;

static void clock_start(Clock *clock)
{
    clock->previous = SDL_GetPerformanceCounter();
    clock->accumulator = 0.0;
}

/* Takes the time since the last call into account. */
static void clock_advance(Clock *clock)
{
    const Uint64 now = SDL_GetPerformanceCounter();
    double elapsed = (double)(now - clock->previous) /
                     (double)SDL_GetPerformanceFrequency();
    clock->previous = now;
    if (elapsed > MAX_FRAME_SECONDS) {
        elapsed = MAX_FRAME_SECONDS;
    }
    clock->accumulator += elapsed;
}

/* True (once for each) while a whole tick's time is waiting. */
static bool clock_tick(Clock *clock)
{
    if (clock->accumulator < (double)TICK_DT) {
        return false;
    }
    clock->accumulator -= (double)TICK_DT;
    return true;
}

/*
 * The start menu. Returns true to go on to the game, false to quit (the window
 * closed, QUIT chosen, or Esc on the first page).
 */
static bool run_menu(Platform *platform, const SpriteSheet *sheet, Audio *audio,
                     uint32_t seed)
{
    Menu menu;
    MenuArt art;
    if (!menu_init(&menu, platform->view.width, seed)) {
        return true;                /* no menu to show: just play */
    }
    if (!menu_art_create(&art, platform->renderer, platform->view.width)) {
        menu_free(&menu);
        return true;
    }
    Fx fx;
    fx_init(&fx, platform->view.width, seed);
    Sfx sfx;
    sfx_init(&sfx, seed);
    Clock clock;
    clock_start(&clock);
    /* A key still held from before (Enter, in the pause menu) is not a new press. */
    Input input = { platform_read_buttons(), 0, 0 };
    bool escape = false;
    bool window_closed = false;

    while (menu.outcome == MENU_OUTCOME_NONE && !window_closed) {
        clock_advance(&clock);
        const PlatformEvents events = platform_poll_events();
        window_closed = events.quit;
        escape = escape || events.escape;

        while (clock_tick(&clock)) {
            input_update(&input, platform_read_buttons());
            menu_update(&menu, &input, escape);
            escape = false;
            fx_update(&fx, &menu.world);
            sfx_update(&sfx, &menu.world);     /* his hops: jumps and landings */
            for (int i = 0; i < sfx.count; i++) {
                audio_play(audio, &sfx.events[i]);
            }
            SoundEvent sounds[SFX_MAX_EVENTS];
            const int heard = menu_sounds(&menu, sounds, SFX_MAX_EVENTS);
            for (int i = 0; i < heard; i++) {
                audio_play(audio, &sounds[i]);
            }
        }

        render_menu(platform->renderer, sheet, &menu, &fx, &art);
        SDL_RenderPresent(platform->renderer);
        if (!platform->vsync) {
            SDL_Delay(1);
        }
    }
    const bool play = !window_closed && menu.outcome == MENU_OUTCOME_START;
    menu_art_destroy(&art);
    menu_free(&menu);
    return play;
}

typedef enum RunEnd {
    RUN_QUIT,           /* the window was closed */
    RUN_MAIN_MENU       /* back to the start menu from the pause menu */
} RunEnd;

/* Plays until the window is closed or the player goes back to the main menu. */
static RunEnd run(Platform *platform, const SpriteSheet *sheet, Game *game,
                  Audio *audio, bool fade_in)
{
    Fx fx;
    fx_init(&fx, platform->view.width, game->seed);
    Sfx sfx;
    sfx_init(&sfx, game->seed);
    Clock clock;
    clock_start(&clock);
    /* What is held when it starts (the key that chose START) is not a new press. */
    Input input = { platform_read_buttons(), 0, 0 };
    bool debug_overlay = false;
    bool running = true;
    RunEnd end = RUN_QUIT;
    uint32_t announced_seed = game->seed;
    double since_start = 0.0;
    Pause pause;
    bool paused = false;
    bool escape = false;            /* Esc went down while the pause menu was open */

    printf("level seed: %u\n", (unsigned)game->seed);

    while (running) {
        clock_advance(&clock);

        const PlatformEvents events = platform_poll_events();
        running = !events.quit;
        debug_overlay ^= events.toggle_debug;
        if (events.escape && !paused) {
            paused = true;
            pause_open(&pause);
            const SoundLoop silence = { 0 };        /* the boomerang stops whirring */
            audio_set_loop(audio, &silence);
        } else if (events.escape) {
            escape = true;
        }

        /* Fixed-step simulation, decoupled from the display refresh rate. */
        while (running && clock_tick(&clock)) {
            input_update(&input, platform_read_buttons());
            if (paused) {
                /* The game stands still: only the pause menu runs. */
                pause_update(&pause, &input, escape);
                escape = false;
                SoundEvent sounds[SFX_MAX_EVENTS];
                const int heard = menu_event_sounds(pause.events, sounds, SFX_MAX_EVENTS);
                for (int i = 0; i < heard; i++) {
                    audio_play(audio, &sounds[i]);
                }
                if (pause.outcome == PAUSE_OUTCOME_CONTINUE) {
                    paused = false;
                } else if (pause.outcome == PAUSE_OUTCOME_MAIN_MENU) {
                    end = RUN_MAIN_MENU;
                    running = false;
                }
                continue;
            }
            since_start += (double)TICK_DT;
            game_update(game, &input);
            fx_update(&fx, game);
            sfx_update(&sfx, game);
            for (int i = 0; i < sfx.count; i++) {
                audio_play(audio, &sfx.events[i]);
            }
            audio_set_loop(audio, &sfx.loop);
            if (game->seed != announced_seed) {
                announced_seed = game->seed;
                printf("level seed: %u\n", (unsigned)announced_seed);
            }
        }

        render_game(platform->renderer, sheet, game, &fx, debug_overlay);
        if (paused) {
            render_pause(platform->renderer, platform->view.width, &pause);
        }
        if (fade_in && since_start < GAME_FADE_IN_SECONDS) {
            render_fade(platform->renderer, platform->view.width,
                        (float)(1.0 - since_start / GAME_FADE_IN_SECONDS));
        }
        SDL_RenderPresent(platform->renderer);
        if (!platform->vsync) {
            SDL_Delay(1);   /* do not spin a core when vsync is unavailable */
        }
    }
    return end;
}

int main(int argc, char **argv)
{
    Options options = { .difficulty = DEFAULT_DIFFICULTY };

    if (!parse_args(argc, argv, &options)) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
    if (options.show_help) {
        print_usage(argv[0]);
        return EXIT_SUCCESS;
    }
    if (!options.have_seed) {
        options.seed = fresh_seed();
    }

    int status = EXIT_FAILURE;
    Platform platform;
    SpriteSheet sheet;
    Game game;
    Audio audio;

    if (!platform_init(&platform)) {
        return EXIT_FAILURE;
    }
    (void)audio_init(&audio);     /* no sound card: play in silence */
    if (sprites_create(&sheet, platform.renderer, platform.view.width)) {
        const LevelParams params =
            level_params_for_difficulty(options.difficulty);
        /* The menu, a game, and (from the pause menu) the menu again, until quit. */
        bool show_menu = !options.skip_menu;
        status = EXIT_SUCCESS;
        for (bool again = true; again;) {
            if (show_menu && !run_menu(&platform, &sheet, &audio, options.seed)) {
                break;
            }
            if (!game_init(&game, platform.view.width, options.seed, &params)) {
                fprintf(stderr, "failed to build the level\n");
                status = EXIT_FAILURE;
                break;
            }
            again = run(&platform, &sheet, &game, &audio, show_menu) == RUN_MAIN_MENU;
            game_free(&game);
            show_menu = true;
            if (!options.have_seed) {
                options.seed = fresh_seed();        /* the next game is a new level */
            }
        }
        sprites_destroy(&sheet);
    }
    audio_shutdown(&audio);
    platform_shutdown(&platform);
    return status;
}
