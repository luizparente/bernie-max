/*
 * game_tank.[ch] - The Cannon Tank and the world: it wakes when he walks into the arena (the door shuts behind him and the camera holds the arena), every blow he
 * has is tried on its core, touching it or its shells shoves him, and when it blows apart the stage is won as at a pole.
 */
#ifndef BERNIE_GAME_TANK_H
#define BERNIE_GAME_TANK_H

#include "world/game.h"

/* One tick of the boss fight: wake, lock, fight, strike. */
/* What the arena's door did in the last tick (bits of Game.arena_door_events). */
enum {
    ARENA_DOOR_EVENT_BEGIN = 1,     /* it starts to grow */
    ARENA_DOOR_EVENT_ROSE = 2,      /* a row of iron came up out of the ground (the column's x and the row are in `arena_door_row_at`) */
    ARENA_DOOR_EVENT_SHUT = 4       /* the last row: the door is whole */
};

void game_update_tank(Game *game);

/* The door's column and the surface row of the iron tile that came up this tick, for the dust (only when ARENA_DOOR_EVENT_ROSE is set). */
Vec2 game_arena_door_dust_at(const Game *game);

/* The tank, a shell or a burst touching him shoves him like a penguin does. */
void game_shove_player_from_tank(Game *game);

/* Once he is in the arena the camera may not go back: its floor starts where it was and glides on to the arena's start (never a jump). */
void game_hold_arena_camera(Game *game);

/* Has the tank blown apart (the stage is won)? */
bool game_tank_defeated(const Game *game);

#endif /* BERNIE_GAME_TANK_H */
