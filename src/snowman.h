/*
 * snowman.h - Snowmen standing on the terrace platforms.
 *
 * Scenery only: nobody collides with one. There is one on top of every platform
 * the level generator hangs in the air. Each is a little different, from a
 * random stream of its own so the tiles of a level never depend on them: which
 * way it faces, the shape of its twig arms and the colour of its scarf (one
 * solid colour out of SNOWMAN_SCARF_COLOURS). All of them are SNOWMAN_SCALE times
 * as tall as the biggest penguin, hat included. No SDL here: the sprite painter and the
 * renderer ask for the sizes, and fx.c moves the scarves in the wind.
 */
#ifndef BERNIE_SNOWMAN_H
#define BERNIE_SNOWMAN_H

#include <stdbool.h>
#include <stdint.h>

#include "geometry.h"
#include "tuning.h"

typedef struct Snowman {
    bool active;
    Vec2 base;          /* where it meets the platform: x is its middle */
    bool mirrored;      /* faces left (the picture is drawn facing right) */
    int look;           /* 0 .. SNOWMAN_LOOKS - 1: the twig arms */
    int scarf_colour;   /* 0 .. SNOWMAN_SCARF_COLOURS - 1 */
} Snowman;

typedef struct SnowmanField {
    Snowman items[MAX_SNOWMEN];
} SnowmanField;

void snowmen_clear(SnowmanField *snowmen);

/* Adds one (the look and colour are clamped). False when the field is full. */
bool snowmen_add(SnowmanField *snowmen, Vec2 base, bool mirrored, int look,
                 int scarf_colour);

int snowmen_count(const SnowmanField *snowmen);

/*
 * How it is built, in whole pixels, from the top: the hat, the head, the bottom
 * ball. The brim overlaps the head by two rows and the head the bottom ball by
 * two.
 */
int snowman_height(void);
int snowman_body_diameter(void);        /* the bottom ball, the biggest */
int snowman_head_diameter(void);
int snowman_hat_height(void);

/* Where the scarf is tied: the neck, on the back (away from the nose). */
Vec2 snowman_neck(const Snowman *snowman);

/* The colour of scarf `colour`, as 0xRRGGBB; out of range is clamped. */
uint32_t snowman_scarf_rgb(int colour);

#endif /* BERNIE_SNOWMAN_H */
