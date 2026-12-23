/*
 * level_halls.[ch] - The floor plan of the Snow Queen's Halls: the palace in the order of the brief. The Grand Entrance Hall (its sweeping staircases), the Hall of Mirrors (sliding panels, a coin room, the
 * alcove with the Sunlight Hand Mirror), the Chandelier Gallery (chasms crossed on swinging chandeliers, the hidden Frozen Conservatory, a second coin room), the Crystal Atrium (mirrored stairs, a glass lift,
 * floating crystal platforms, crumbling ledges) and the throne terrace. The set pieces are laid once each into the generator's run of floor and hazards; level_halls_furnish.c dresses the finished floor. No SDL.
 */
#ifndef BERNIE_LEVEL_HALLS_H
#define BERNIE_LEVEL_HALLS_H

#include <stdint.h>

#include "world/level_builder.h"
#include "world/level_hazards.h"

typedef enum HallsZone {
    HALLS_ZONE_ENTRANCE,
    HALLS_ZONE_MIRRORS,
    HALLS_ZONE_GALLERY,
    HALLS_ZONE_ATRIUM,
    HALLS_ZONE_EXIT,
    HALLS_ZONE_COUNT
} HallsZone;

HallsZone halls_zone_at(int col, int length_cols);

/* `base`, the plain weight of a hazard, as it is where the builder stands. */
int halls_scale_weight(const Builder *b, HazardKind kind, int base);

/* Lays every part of the plan that is due where the builder stands, each followed by flat floor; `limit` is the column the finish run begins at. */
void halls_emit_parts(Builder *b, int limit);

/* The throne terrace: the stairs up to it (whatever has not been climbed), and its mark. */
void halls_emit_exit(Builder *b);

/* Dresses the finished level: the polished floor, mirrors, machines, hazards, fairies and creatures (level_halls_furnish.c). */
void carve_halls(Level *level, const LevelParams *p, uint32_t seed);

#endif /* BERNIE_LEVEL_HALLS_H */
