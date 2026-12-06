/*
 * main.c - Entry point and fixed-timestep game loop.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "audio.h"
#include "config.h"
#include "fx.h"
#include "game.h"
#include "input.h"
#include "levelgen.h"
#include "platform.h"
#include "render.h"
#include "rng.h"
#include "sfx.h"
#include "sprites.h"

/* A long stall (window drag, breakpoint) must not trigger a catch-up storm. */
#define MAX_FRAME_SECONDS 0.25

/* Difficulty of the generated levels, from 0 (gentle) to 1 (demanding). */
#define DEFAULT_DIFFICULTY 0.5f

typedef struct Options {
    bool show_help;
    bool have_seed;
    uint32_t seed;
    float difficulty;
} Options;

static void print_usage(const char *program)
{
    printf("%s\n\n"
           "usage: %s [--seed N] [--difficulty D] [--help]\n\n"
           "Every level is generated at random, so each play is different.\n"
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
           "  Esc                  quit\n",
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

/* Runs until the player quits. */
static void run(Platform *platform, const SpriteSheet *sheet, Game *game,
                Audio *audio)
{
    Fx fx;
    fx_init(&fx, platform->view.width, game->seed);
    Sfx sfx;
    sfx_init(&sfx, game->seed);
    const double ticks_per_second = (double)SDL_GetPerformanceFrequency();
    const double tick_seconds = (double)TICK_DT;
    Uint64 previous = SDL_GetPerformanceCounter();
    double accumulator = 0.0;
    Input input = { 0, 0, 0 };
    bool debug_overlay = false;
    bool running = true;
    uint32_t announced_seed = game->seed;

    printf("level seed: %u\n", (unsigned)game->seed);

    while (running) {
        const Uint64 now = SDL_GetPerformanceCounter();
        double elapsed = (double)(now - previous) / ticks_per_second;
        previous = now;
        if (elapsed > MAX_FRAME_SECONDS) {
            elapsed = MAX_FRAME_SECONDS;
        }
        accumulator += elapsed;

        const PlatformEvents events = platform_poll_events();
        running = !events.quit;
        debug_overlay ^= events.toggle_debug;

        /* Fixed-step simulation, decoupled from the display refresh rate. */
        while (accumulator >= tick_seconds) {
            input_update(&input, platform_read_buttons());
            game_update(game, &input);
            fx_update(&fx, game);
            sfx_update(&sfx, game);
            for (int i = 0; i < sfx.count; i++) {
                audio_play(audio, &sfx.events[i]);
            }
            audio_set_loop(audio, &sfx.loop);
            accumulator -= tick_seconds;
            if (game->seed != announced_seed) {
                announced_seed = game->seed;
                printf("level seed: %u\n", (unsigned)announced_seed);
            }
        }

        render_game(platform->renderer, sheet, game, &fx, debug_overlay);
        SDL_RenderPresent(platform->renderer);
        if (!platform->vsync) {
            SDL_Delay(1);   /* do not spin a core when vsync is unavailable */
        }
    }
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
        if (game_init(&game, platform.view.width, options.seed, &params)) {
            run(&platform, &sheet, &game, &audio);
            game_free(&game);
            status = EXIT_SUCCESS;
        } else {
            fprintf(stderr, "failed to build the level\n");
        }
        sprites_destroy(&sheet);
    }
    audio_shutdown(&audio);
    platform_shutdown(&platform);
    return status;
}
