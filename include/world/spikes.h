/*
 * spikes.h - The rock-candy spikes of Gingerbread Village.
 *
 * A cluster of sharp rock-candy crystals, one or two tiles wide, SPIKE_HEIGHT tall, standing on the street: walking into one shoves him back like a penguin does (he jumps
 * them: they are never wider than SPIKE_WIDTH_TILES_MAX). They cannot be struck or removed. They stand SPIKE_GAP_MIN_COLS to SPIKE_GAP_MAX_COLS apart where there is
 * SPIKE_AIR_ROWS of open air over flat street, from a stream of their own, never within a few columns of a spring. No SDL.
 */
#ifndef BERNIE_SPIKES_H
#define BERNIE_SPIKES_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/spring.h"
#include "world/tilemap.h"

enum {
    SPIKE_EVENT_HIT = 1     /* he has just run into it */
};

typedef struct Spike {
    bool active;
    Vec2 feet;              /* bottom of the left end of the cluster... */
    int tiles;              /* ...and how many tiles wide (1..SPIKE_WIDTH_TILES_MAX) */
    int variant;            /* which crystals (pink, blue, mint) */
    uint8_t events;
} Spike;

typedef struct SpikeField {
    Spike items[MAX_SPIKES];
} SpikeField;

void spikes_clear(SpikeField *spikes);

bool spikes_add(SpikeField *spikes, Vec2 feet, int tiles, int variant);

/* On flat street, in columns `first_col`..`last_col`, keeping clear of `springs` (may be NULL); from `seed`. Returns how many. */
int spikes_place(SpikeField *spikes, const TileMap *map, uint32_t seed, int first_col, int last_col, const SpringField *springs);

void spikes_update(SpikeField *spikes);

Rect spike_rect(const Spike *spike);

/* The cluster `body` touches (the first), or -1; it sets SPIKE_EVENT_HIT. */
int spikes_touching(SpikeField *spikes, Rect body);

int spikes_count(const SpikeField *spikes);

#endif /* BERNIE_SPIKES_H */
