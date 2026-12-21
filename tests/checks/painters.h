/*
 * painters.h - How to stand a creature of tests/foes.h alone and paint just it: shared by the picture checks and the art sheet. A new creature is a case in
 * painters.c's paint_creature().
 */
#ifndef BERNIE_CHECKS_PAINTERS_H
#define BERNIE_CHECKS_PAINTERS_H

#include "surface.h"
#include "world/game.h"

typedef enum Pose { POSE_IDLE, POSE_STRUCK, POSE_FROZEN } Pose;

/* A world holding the creature of kind `kind` alone, in `pose`, `ticks` ticks on; he and his sister are out of the picture. Free it with game_free. */
void pose_creature(Game *game, int kind, Pose pose, int ticks);

/* Paints only that creature. */
void creature_mask(Shot *shot, int kind, const Game *game, Mask *mask);

/* The same, framed as the game's own screen (the camera's), for watching it leave. */
void creature_on_screen(Shot *shot, int kind, const Game *game, Mask *mask);

#endif /* BERNIE_CHECKS_PAINTERS_H */
