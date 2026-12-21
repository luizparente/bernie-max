/*
 * geyser.[ch] - The freezing geysers of Arctic Falls' rapids.
 *
 * A vent in the ice that cycles on its own clock: quiet (GEYSER_REST_TIME), then BUBBLING (GEYSER_BUBBLE_TIME: the water boils in its mouth with a hiss: the warning, the brief's), then ERUPTING
 * (GEYSER_ERUPT_TIME) a column of freezing water GEYSER_HEIGHT_ROWS tiles tall that shoves him away like a thorn (game_geysers.h). Each begins at a phase of its own, rolled once at spawn, so a row of them
 * never beats together; laid on flat floor of the rapids from a stream of its own. No SDL.
 */
#ifndef BERNIE_GEYSER_H
#define BERNIE_GEYSER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum GeyserState {
    GEYSER_RESTING,
    GEYSER_BUBBLING,
    GEYSER_ERUPTING
} GeyserState;

enum {
    GEYSER_EVENT_BUBBLE = 1,        /* it has begun to bubble */
    GEYSER_EVENT_ERUPT = 2,         /* it has erupted */
    GEYSER_EVENT_SUBSIDE = 4        /* the column falls back */
};

typedef struct Geyser {
    bool active;
    GeyserState state;
    float x;                /* the middle of its mouth */
    float floor_y;          /* the ice it stands in */
    float timer;            /* seconds in this state */
    uint8_t events;
} Geyser;

typedef struct GeyserField {
    Geyser items[MAX_GEYSERS];
} GeyserField;

void geysers_clear(GeyserField *geysers);

/* A geyser at world x on the floor at `floor_y`, already `phase` seconds into its cycle. False when full. */
bool geysers_add(GeyserField *geysers, float x, float floor_y, float phase);

/* Along columns `first_col`..`last_col` on flat floor (GEYSER_HEIGHT_ROWS of air over it), 12..22 columns apart, from `seed`'s own stream. How many. */
int geysers_place(GeyserField *geysers, const TileMap *map, uint32_t seed, int first_col, int last_col);

void geysers_update(GeyserField *geysers);

/* The column of water while it erupts (nothing, w = h = 0, otherwise). */
Rect geyser_rect(const Geyser *geyser);

/* The erupting geyser touching `body` (the first), or -1. */
int geysers_touching(const GeyserField *geysers, Rect body);
int geysers_count(const GeyserField *geysers);

/* 0..1 through the bubbling (the warning grows), 1 while erupting, 0 at rest. */
float geyser_energy(const Geyser *geyser);

#endif /* BERNIE_GEYSER_H */
