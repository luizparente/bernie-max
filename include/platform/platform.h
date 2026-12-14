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

#include "core/view.h"

typedef struct Platform {
    SDL_Window *window;
    SDL_Renderer *renderer;
    bool vsync;     /* presenting blocks until the next display refresh */
    ViewSize view;  /* whole-number scale and logical width fitted to the display */
} Platform;

/* One-shot requests collected while draining the OS event queue. */
typedef struct PlatformEvents {
    bool quit;          /* the window was closed */
    bool escape;        /* Esc went down: what it means is up to the screen */
    bool toggle_debug;
    bool pad_start;     /* the controller's Start went down: the game's pause, as Esc is (menus and the map ignore it) */
} PlatformEvents;

/*
 * Opens the game fullscreen at the desktop resolution (the game always runs
 * fullscreen). The logical screen is SCREEN_H tall and `view.width` wide: the
 * width is chosen so that, at a whole-number scale, it fills the display's
 * full width. Pixels stay square and crisp; nothing is stretched.
 */
bool platform_init(Platform *platform);
void platform_shutdown(Platform *platform);

PlatformEvents platform_poll_events(void);

/* Samples the keyboard and every USB controller into a Button bitmask (see input.h); a controller's A is BUTTON_ATTACK (player/player_attack.h). */
uint32_t platform_read_buttons(void);

#endif /* BERNIE_PLATFORM_H */
