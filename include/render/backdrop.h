/*
 * backdrop.h - The scenery behind the game: a moonlit snowy night.
 *
 * A fixed sky (gradient, moon, twinkling stars, aurora) behind a stack of
 * parallax layers (clouds, mountain ranges, mist, a far forest with a lit
 * cabin, near pines). Each far layer scrolls slower than the camera, and the
 * clouds and mist also drift on their own. Everything is painted once at
 * start-up from plain pixel maths, and animated at draw time with colour and
 * position only, so no frame ever contains anything but crisp square pixels.
 */
#ifndef BERNIE_BACKDROP_H
#define BERNIE_BACKDROP_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "render/lighting.h"

enum {
    BACKDROP_LAYERS = 7,
    BACKDROP_MAX_STARS = 192,
    BACKDROP_MAX_LIGHTS = 4
};

/* A strip of scenery that repeats seamlessly. */
typedef struct ParallaxLayer {
    SDL_Texture *texture;
    int width;              /* of one repeat, in pixels */
    int speed_percent;      /* share of the camera's movement */
    float drift;            /* extra pixels per second to the right (or left) */
} ParallaxLayer;

typedef struct Star {
    int x;
    int y;
    float phase;            /* twinkle offset, radians */
    float rate;             /* twinkle speed, radians per second */
    uint32_t rgb;
    bool bright;            /* big enough to flare into a cross at its peak */
} Star;

/* A lit window on a parallax layer; it glows and flickers. */
typedef struct BackdropLight {
    int layer;
    int x;                  /* in the layer's own strip */
    int y;
} BackdropLight;

typedef struct Backdrop {
    SDL_Texture *sky;
    SDL_Texture *aurora;
    int aurora_h;
    ParallaxLayer layers[BACKDROP_LAYERS];  /* far to near */
    Star stars[BACKDROP_MAX_STARS];
    int star_count;
    BackdropLight lights[BACKDROP_MAX_LIGHTS];
    int light_count;
    int moon_x;
    int moon_y;
    int view_w;
} Backdrop;

/* One parallax strip, shared with the cave's backdrop: makes a layer from a painted surface (which it takes, and
 * frees; false for NULL or on failure), and draws one for the camera and time. */
bool backdrop_layer_make(ParallaxLayer *layer, SDL_Renderer *renderer,
                         SDL_Surface *surface, int speed_percent, float drift);
void backdrop_layer_draw(SDL_Renderer *renderer, const ParallaxLayer *layer,
                         int camera_px, float time, int view_w);

/* Paints the scenery for a screen `view_w` pixels wide. On failure nothing is
 * left allocated. */
bool backdrop_create(Backdrop *backdrop, SDL_Renderer *renderer,
                     int view_w);
void backdrop_destroy(Backdrop *backdrop);

/*
 * Draws the whole backdrop. `camera_px` is the camera's whole-pixel position
 * and `time` the seconds since the game began (it drives every animation).
 */
void backdrop_draw(SDL_Renderer *renderer, const Backdrop *backdrop,
                   const Lighting *lighting, int camera_px, float time);

#endif /* BERNIE_BACKDROP_H */
