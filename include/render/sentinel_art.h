/*
 * sentinel_art.[ch] - The Glass Sentinel's drawings: six of the march, four of the halberd plant, five of the stamp, one recovery, two of the idle glow, two struck. Facing right, feet on the bottom row, its middle at column SENTINEL_ART_MID.
 */
#ifndef BERNIE_SENTINEL_ART_H
#define BERNIE_SENTINEL_ART_H

#include "render/shape_art.h"

#define SENTINEL_ART_W   126
#define SENTINEL_ART_H   122
#define SENTINEL_ART_MID 50
#define SENTINEL_ART_FRAMES 20

extern const ShapeArt art_sentinel[SENTINEL_ART_FRAMES];
extern const WreckKey k_sentinel_keys[];

#endif /* BERNIE_SENTINEL_ART_H */
