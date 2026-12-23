/*
 * surface.h - A picture of one thing alone. It is painted twice, over two different grounds: a pixel that is the same both times was painted solid by it
 * (a soft glow or a shadow blends with what is under it, so it differs and is left out). No need to know how the painter works.
 */
#ifndef BERNIE_CHECKS_SURFACE_H
#define BERNIE_CHECKS_SURFACE_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "render/sprites.h"

#define SHOT_W 480
#define SHOT_H 224

typedef struct Shot {
    SDL_Surface *surface;
    SDL_Renderer *renderer;
    SpriteSheet sheet;
} Shot;

typedef struct Mask {
    uint32_t rgb[SHOT_W * SHOT_H];
    uint8_t on[SHOT_W * SHOT_H];
    uint32_t paint[SHOT_W * SHOT_H];        /* what it added itself, and... */
    uint8_t through[SHOT_W * SHOT_H];       /* ...how much of the ground still shows (0 solid .. 255 untouched): the art sheet shows a see-through thing as it looks */
} Mask;

typedef void (*PaintFn)(Shot *shot, const void *context);

bool shot_open(Shot *shot);
void shot_close(Shot *shot);

/* The solid pixels of what `paint` draws. */
void shot_mask(Shot *shot, PaintFn paint, const void *context, Mask *mask);

bool mask_empty(const Mask *mask);

/* The bounding box of the painted pixels (undefined for an empty mask). */
SDL_Rect mask_bounds(const Mask *mask);

/* Pixels that are not part of the biggest connected piece (8 ways). */
int mask_stray(const Mask *mask);

/* Writes the picture, its stray pixels in yellow, to build/checks/<name>.bmp (':' becomes '_'). */
void mask_save(const Mask *mask, const char *name);

#endif /* BERNIE_CHECKS_SURFACE_H */
