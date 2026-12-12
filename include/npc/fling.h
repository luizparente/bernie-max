/*
 * fling.h - How a struck creature leaves the screen.
 *
 * The penguins set the rule (penguin.h): a blow throws a creature up and away in a long, floaty arc that goes on past the edge of the screen, and it is not gone until it is
 * out of sight (a banished penguin flies "through everything" and leaves). The bats and the gulls do the same in a straight line. The Elf Workshop's and the village's
 * creatures used to be switched off after a timer, which is a creature that vanishes in the middle of the screen. They all use this instead, so a struck creature is never
 * there one tick and not the next: it flies the penguin's own arc (PENGUIN_THROW_SPEED_Y, PENGUIN_THROW_GRAVITY, FLING_* below), through walls and floor, aimed to carry it
 * FLING_MARGIN_PX past the edge of the screen in the direction of the blow (at least FLING_MIN_RANGE_PX), and is gone only once it is past that edge by its own width, has fallen
 * below the level, or has flown FLING_MAX_TIME. No SDL.
 */
#ifndef BERNIE_FLING_H
#define BERNIE_FLING_H

#include <stdbool.h>

#include "core/geometry.h"
#include "world/physics.h"

/* The stretch of the world that is on screen, [left, right], and how far down the level goes (a field keeps one, set every tick from the camera). Right <= left means "no screen known": then a creature flies just the one arc (as a penguin does); bottom <= 0 means "no bottom". */
typedef struct FlingScreen {
    float left;
    float right;
    float bottom;       /* the level's height in px: below it a flung creature has fallen out of the world */
} FlingScreen;

/* The launch velocity of a creature whose middle is at `centre_x`, struck toward `dir` (-1 or +1): up at the penguin's speed, sideways so the arc ends past the screen's edge. */
Vec2 fling_launch(float centre_x, int dir, FlingScreen screen);

/*
 * One tick of the flight: gravity, then the body moves straight through everything; `timer` counts the seconds flown. True while it is still to be there, false once it is
 * past the edge of the screen by its width, below the level, or has flown FLING_MAX_TIME.
 */
bool fling_step(Body *body, float *timer, FlingScreen screen);

#endif /* BERNIE_FLING_H */
