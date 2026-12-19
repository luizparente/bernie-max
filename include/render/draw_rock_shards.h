/*
 * draw_rock_shards.[ch] - A rock that hits the ground blows up in pieces (the user, 2026-12-18: "make the stakes blow up in pieces when they fall from the ceiling and hit the ground"). A stalactite, a
 * cave-in's rock or a boulder that has burst (ROCK_BROKEN) throws SHARD_COUNT_* chips of its own stone up and out of where it hit; they fall under the rock's gravity, bounce off the floor it landed
 * on (losing most of their speed each time), skid and lie there until ROCK_SHATTER_TIME is up, blinking out for the last SHARD_BLINK_TIME. Every piece is a pure function of the seconds since the burst
 * (`Rock.timer`), so nothing is stored and the same burst looks the same twice. A boulder's pieces fly away from the wall it hit. Lit from the upper right like everything else. Render only.
 */
#ifndef BERNIE_DRAW_ROCK_SHARDS_H
#define BERNIE_DRAW_ROCK_SHARDS_H

#include <SDL.h>

#include "world/rockfall.h"

enum {
    SHARD_REACH_X = 72,     /* no piece ever lies farther than this either side of where the rock hit (px) */
    SHARD_REACH_UP = 64     /* ...or flies higher than this above the floor it landed on */
};

/* How many pieces a rock of this kind breaks into (0 for a pebble: it is dust). */
int rock_shard_count(RockKind kind);

/* Paints the pieces of a ROCK_BROKEN rock; `origin_x` is the screen x of world x 0. Does nothing for any other rock. */
void draw_rock_shards(SDL_Renderer *renderer, const Rock *rock, int origin_x);

#endif /* BERNIE_DRAW_ROCK_SHARDS_H */
