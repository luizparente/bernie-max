/*
 * main.c - Entry point and fixed-timestep game loop.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "game.h"
#include "input.h"
#include "platform.h"
#include "render.h"
#include "sprites.h"

/* A long stall (window drag, breakpoint) must not trigger a catch-up storm. */
#define MAX_FRAME_SECONDS 0.25
#define DEFAULT_WINDOW_SCALE 3
#define MAX_WINDOW_SCALE 10

static void print_usage(const char *program)
{
    printf("%s\n\n"
           "usage: %s [--scale N]\n\n"
           "  --scale N   window size as a multiple of %dx%d (default %d)\n\n"
           "controls:\n"
           "  Left/Right or A/D    move\n"
           "  Down or S            duck\n"
           "  Z, Space, Up or W    jump (hold for a higher jump)\n"
           "  X or J               punch (breaks presents)\n"
           "  C or K               throw a snowball (two at a time)\n"
           "  F1                   show hitboxes\n"
           "  F11                  fullscreen\n"
           "  Esc                  quit\n",
           GAME_TITLE, program, SCREEN_W, SCREEN_H, DEFAULT_WINDOW_SCALE);
}

/* Returns false (after printing why) if the command line is invalid. */
static bool parse_args(int argc, char **argv, int *scale, bool *show_help)
{
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            *show_help = true;
        } else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) {
            char *end = NULL;
            errno = 0;
            const long value = strtol(argv[++i], &end, 10);
            if (errno != 0 || *end != '\0' || value < 1 ||
                value > MAX_WINDOW_SCALE) {
                fprintf(stderr, "--scale expects a number from 1 to %d\n",
                        MAX_WINDOW_SCALE);
                return false;
            }
            *scale = (int)value;
        } else {
            fprintf(stderr, "unknown argument: %s\n", argv[i]);
            return false;
        }
    }
    return true;
}

/* Runs until the player quits. */
static void run(Platform *platform, const SpriteSheet *sheet, Game *game)
{
    const double ticks_per_second = (double)SDL_GetPerformanceFrequency();
    const double tick_seconds = (double)TICK_DT;
    Uint64 previous = SDL_GetPerformanceCounter();
    double accumulator = 0.0;
    Input input = { 0, 0, 0 };
    bool debug_overlay = false;
    bool running = true;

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
        if (events.toggle_fullscreen) {
            platform_toggle_fullscreen(platform);
        }

        /* Fixed-step simulation, decoupled from the display refresh rate. */
        while (accumulator >= tick_seconds) {
            input_update(&input, platform_read_buttons());
            game_update(game, &input);
            accumulator -= tick_seconds;
        }

        render_game(platform->renderer, sheet, game, debug_overlay);
        SDL_RenderPresent(platform->renderer);
        if (!platform->vsync) {
            SDL_Delay(1);   /* do not spin a core when vsync is unavailable */
        }
    }
}

int main(int argc, char **argv)
{
    int scale = DEFAULT_WINDOW_SCALE;
    bool show_help = false;

    if (!parse_args(argc, argv, &scale, &show_help)) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
    if (show_help) {
        print_usage(argv[0]);
        return EXIT_SUCCESS;
    }

    int status = EXIT_FAILURE;
    Platform platform;
    SpriteSheet sheet;
    Game game;

    if (!platform_init(&platform, scale)) {
        return EXIT_FAILURE;
    }
    if (sprites_create(&sheet, platform.renderer)) {
        if (game_init(&game)) {
            run(&platform, &sheet, &game);
            game_free(&game);
            status = EXIT_SUCCESS;
        } else {
            fprintf(stderr, "failed to load the level\n");
        }
        sprites_destroy(&sheet);
    }
    platform_shutdown(&platform);
    return status;
}
