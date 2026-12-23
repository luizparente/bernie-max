/*
 * shot_break.[ch] - What a weapon throws, rings or shines breaks the breakable walls where it meets them: the fort's cracked bricks and the falls' frost wall, as it already broke presents
 * (the user, 2026-12-21: every weapon, in every stage). The blocks burst into their pieces. No SDL.
 */
#ifndef BERNIE_SHOT_BREAK_H
#define BERNIE_SHOT_BREAK_H

#include "core/geometry.h"
#include "world/debris.h"
#include "world/tilemap.h"

/* The cracked bricks in `area`. How many gave way. */
int shot_break_cracked(TileMap *map, Rect area, DebrisPool *debris);

/* The cracked bricks and the frost walls (a whole column at a time) in `area`. How many gave way. */
int shot_break_walls(TileMap *map, Rect area, DebrisPool *debris);

#endif /* BERNIE_SHOT_BREAK_H */
