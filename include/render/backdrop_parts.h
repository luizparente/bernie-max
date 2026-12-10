/*
 * backdrop_parts.[ch] - The painters every backdrop is made of: a dithered sky, the moon or the sun, a layer of clouds, a range of
 *   mountains, a bank of mist, a row of pine silhouettes. They were the frozen forest's alone; Glimmer Lake's day is made with the
 *   very same ones and only its palette differs, because the whole game has to look like one game (the user, 2026-12-10: "the
 *   artistic style has to be the same so the game is consistent throughout"). A backdrop is its palette, here, and its assembly.
 *
 * Every strip they paint repeats seamlessly (BACKDROP_STRIP_W, or its range's own width). SDL surfaces only, no textures.
 */
#ifndef BERNIE_BACKDROP_PARTS_H
#define BERNIE_BACKDROP_PARTS_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "core/config.h"

/* Where the ground starts: the mountains and pines stand on this line. */
#define BACKDROP_HORIZON_Y (SCREEN_H - 2 * TILE_SIZE)

/* Every layer strip is this wide, so each repeats seamlessly. */
#define BACKDROP_STRIP_W 1056

/* Mountain strips: wide enough for a whole number of peaks and of the ripple, so they repeat seamlessly. */
#define BACKDROP_FAR_STRIP_W  1056
#define BACKDROP_NEAR_STRIP_W  704

/* A mountain range: its shape and the colours of its lit face, its shade, the haze at its foot and its snow. */
typedef struct BackdropRange {
    int phase;
    int period;
    int amplitude;
    int swell;          /* peak-to-peak height of the slow swell, in pixels */
    int min_height;
    int snow_line;
    uint32_t lit;       /* faces the light */
    uint32_t shade;
    uint32_t haze;      /* what the foot of the range fades into */
    uint32_t snow_lit;
    uint32_t snow_shade;
    uint32_t salt;
    int salt_phase;     /* where the swell starts */
} BackdropRange;

/* A cloud's three tones, lit top to shaded underside, and how solid it is. */
typedef struct BackdropClouds {
    uint32_t top;
    uint32_t mid;
    uint32_t base;
    int alpha;          /* of the body */
    int edge_alpha;     /* of the topmost row, dithered */
    int count;          /* clouds in a strip */
    int y_min;          /* the highest a cloud's middle sits... */
    int y_span;         /* ...and how far below that it may sit */
} BackdropClouds;

/* A pine silhouette's colours. */
typedef struct BackdropPine {
    uint32_t trunk;
    uint32_t body;
    uint32_t lit;
    uint32_t snow;
} BackdropPine;

/* The sky above the horizon: `count` bands (dark overhead to pale at the horizon) with a short dithered blend between. */
void backdrop_paint_sky(SDL_Surface *s, const uint32_t *bands, int count);

/* Below the horizon, where the floor is missing: `depth` from lightest (near the floor) to darkest, dithered as it falls. */
void backdrop_paint_depths(SDL_Surface *s, const uint32_t depth[4]);

/* A sphere (the moon or the sun) of radius BACKDROP_ORB_RADIUS, lit from the upper right in four tones; the moon has craters. */
#define BACKDROP_ORB_RADIUS 14
void backdrop_paint_orb(SDL_Surface *s, int cx, int cy, const uint32_t tones[4], bool craters);

/* The glow round a sphere: dithered steps of `tint` that fade into whatever is painted, out to `radius` (the sun's halo; the forest's moon has its own light). */
void backdrop_paint_halo(SDL_Surface *s, int cx, int cy, int radius, uint32_t tint);

/* A strip of clouds: flat-based puffs piled up, lit on top and shaded underneath, drifting layers painted at `salt`. */
SDL_Surface *backdrop_build_clouds(const BackdropClouds *tones, uint32_t salt);

/* The same, each cloud `size_percent` of the usual size (100 is backdrop_build_clouds): the sky's foreground clouds are bigger. */
SDL_Surface *backdrop_build_clouds_sized(const BackdropClouds *tones, uint32_t salt, int size_percent);

/* A strip of mountains (BACKDROP_FAR_STRIP_W or BACKDROP_NEAR_STRIP_W wide, by `width`). */
SDL_Surface *backdrop_build_mountains(const BackdropRange *range, int width);

/* A strip of low fog: `rgb` at up to `max_alpha`, dithered, centred on `centre_y`. */
SDL_Surface *backdrop_build_mist(int centre_y, int thickness, uint32_t rgb, int max_alpha, float phase);

/* Pine silhouettes spaced irregularly along the strip `s`, clear of its ends and of x in [skip_from, skip_to]. */
void backdrop_paint_pines(SDL_Surface *s, uint32_t seed, int min_gap, int jitter, int tiers_low, int tier_h, int base_half,
                          const BackdropPine *colours, int skip_from, int skip_to);

/* 0..1 eased in and out (a smoothstep). */
float backdrop_smooth(float v);

/* A pixel of a strip at any x (it wraps). */
void backdrop_put_wrapped(SDL_Surface *s, int x, int y, uint32_t rgb, int alpha);

#endif /* BERNIE_BACKDROP_PARTS_H */
