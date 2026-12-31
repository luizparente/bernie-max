/*
 * companion.[ch] - What whoever goes along with Bernie (Claire, Barney) has in common: left behind and off the screen, they do not pop up beside him, they come running in from
 *   the edge of the screen they are off (the user, 2026-12-14). No SDL.
 */
#ifndef BERNIE_COMPANION_H
#define BERNIE_COMPANION_H

#include <stdbool.h>

#include "core/geometry.h"
#include "world/tilemap.h"

/* The screen's edges in the world; `right` <= `left` when no screen is known. */
typedef struct CompanionView {
    float left;
    float right;
} CompanionView;

/* Is `body` beyond a side of the screen, or fallen out of the world? (False when no screen is known.) */
bool companion_off_screen(Rect body, const TileMap *map, CompanionView view);

/*
 * The floor a run in can start from: along the columns beyond the edge `body` is off, the first one with something to stand on near the height Bernie's feet are at (`leader_feet_y`)
 * and room for a body of that size. `side` is -1 for the left edge, +1 for the right one.
 */
bool companion_entry_spot(Rect body, const TileMap *map, CompanionView view, float leader_feet_y, Vec2 *feet, int *side);

#endif /* BERNIE_COMPANION_H */
