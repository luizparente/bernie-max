/*
 * level_fort_props.[ch] - Lays the Snow Fort's scenery (fort_props.h) over the finished level: the courtyard's training dummies and weapon racks, the KEEP OUT sign at the stair into the maze, the
 * tally marks, the torches, the footprints and the drag marks in the dungeon, the Baron's heraldry on the walls and the ground detail (snowballs, shovels, buckets, sleds, snow sculptures)
 * along every open stretch. It runs LAST (after the machines, the pups, the hazards and the creatures), because the torches mark the calm stretches: they are refused wherever one of those is near.
 * No SDL.
 */
#ifndef BERNIE_LEVEL_FORT_PROPS_H
#define BERNIE_LEVEL_FORT_PROPS_H

#include <stdint.h>

#include "world/levelgen.h"

/* Everything above, each kind from a stream of its own. Returns how many props stand. */
int fort_props_lay(Level *level, uint32_t seed);

#endif /* BERNIE_LEVEL_FORT_PROPS_H */
