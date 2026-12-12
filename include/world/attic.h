/*
 * attic.[ch] - The Elf Workshop's hidden loft: a boxed-in loft hanging over the Packing Hall's gallery, with a ladder stub that stops under a shut hatch. It is the hidden
 *   side route of the brief: when the last of the five caged elves is freed the hatch swings open (ATTIC_OPEN_TIME), the ladder goes through, and the loft is a stash of
 *   gift boxes, the Clockwork Yo-Yo's own box (level_workshop.c stands it there, WORKSHOP_YOYO_ATTIC_COLS in from the hatch: he must free all five elves to get it) and a SECRET chute (warp.h) in its floor, flush with it, which drops him out of a pipe well on into the boiler hall.
 *   The hatch is a brick tile in the map until it opens (so it is solid and the creatures and the painter treat it as the wall it looks like); opening writes a ladder tile.
 *   No SDL.
 */
#ifndef BERNIE_ATTIC_H
#define BERNIE_ATTIC_H

#include <stdbool.h>
#include <stdint.h>

#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum AtticState {
    ATTIC_SHUT,
    ATTIC_OPENING,
    ATTIC_OPEN
} AtticState;

enum {
    ATTIC_EVENT_OPEN = 1,       /* the hatch has begun to swing */
    ATTIC_EVENT_OPENED = 2      /* ...and is fully open: the ladder goes through */
};

typedef struct Attic {
    bool present;       /* the level has one (a short level has no hall, so none) */
    int left;           /* its left wall's column... */
    int right;          /* ...and its right wall's */
    int hatch_col;      /* the ladder's column, and... */
    int hatch_row;      /* ...the row of the hatch in the loft's floor */
    AtticState state;
    float timer;        /* seconds into ATTIC_OPENING */
    uint8_t events;
} Attic;

/*
 * Builds the loft over the gallery with its hatch (and the ladder under it) in column `hatch_col`: walls, roof and floor of bricks, the ladder stub up to the shut hatch and
 * ATTIC_PRESENTS gift boxes on the floor. Returns it.
 */
Attic attic_build(TileMap *map, int hatch_col);

/* The loft's floor row. */
int attic_floor_row(void);

/* The middle (x, px) of the flush chute mouth in the floor near its far end. */
float attic_chute_x(const Attic *attic);

/* One tick: `freed` says all five elves are free. The hatch opens once. */
void attic_update(Attic *attic, TileMap *map, bool freed);

/* True once the ladder goes through. */
bool attic_is_open(const Attic *attic);

#endif /* BERNIE_ATTIC_H */
