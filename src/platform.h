/*
 * platform.h - SDL window, renderer and keyboard sampling.
 *
 * This is the only module (besides sprites/render) that talks to SDL; the
 * simulation never sees anything but an Input bitmask.
 */
#ifndef BERNIE_PLATFORM_H
#define BERNIE_PLATFORM_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct Platform {
    SDL_Window *window;
    SDL_Renderer *renderer;
    bool vsync;     /* presenting blocks until the next display refresh */
} Platform;

/* One-shot requests collected while draining the OS event queue. */
typedef struct PlatformEvents {
    bool quit;
    bool toggle_debug;
} PlatformEvents;

/*
 * Opens the game fullscreen at the desktop resolution (the game always runs
 * fullscreen). The picture is drawn at the logical resolution and scaled by
 * whole factors, centred with black borders, so pixels stay crisp.
 */
bool platform_init(Platform *platform);
void platform_shutdown(Platform *platform);

PlatformEvents platform_poll_events(void);

/* Samples the keyboard into a Button bitmask (see input.h). */
uint32_t platform_read_buttons(void);

#endif /* BERNIE_PLATFORM_H */
