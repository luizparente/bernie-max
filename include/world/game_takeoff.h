/*
 * game_takeoff.[ch] - The end of Glimmer Lake: the red biplane takes off with Bernie (the user, 2026-12-10: "do that" - the lake's plane
 * "takes off and carries Bernie straight into the sky stage").
 *
 * Touching the plane in a lake stage still wins the stage (game_finish_stage), but instead of his hops for joy this is what happens, all of it a
 * pure function of the ticks since the finish (clear_ticks), so nothing is stored but where he stood (Game.clear_pos):
 *   - aboard it: for TAKEOFF_BOARD_SECONDS he hops from where he stood into the cockpit (an arc of TAKEOFF_HOP_PX), the plane standing with its propeller
 *     running as it has all along;
 *   - then the plane runs along the ice, faster and faster (TAKEOFF_ROLL_ACCEL), the wheels leave it TAKEOFF_LIFT_SECONDS later and it climbs
 *     (TAKEOFF_CLIMB_ACCEL) with its nose up (TAKEOFF_NOSE_STEPS), the camera going with it;
 *   - TAKEOFF_LEAVE_SECONDS after the finish it is `ready`: whoever walks him on (housewalk.h: the one dithered fade of the whole game) takes him into
 *     the sky stage, which carries on the same flight. With nobody to do it the stage ends as every stage ends (STAGE_CLEAR_SECONDS).
 * The plane is the game's own `plane` (plane.h) from the moment he is aboard, so the drawing, the smoke, the engine's sound, his scarf and his seat are
 * the very ones of the flying stage. Only a lake stage (a single stage with a goal) does this; every other goal is a pole. No SDL.
 */
#ifndef BERNIE_GAME_TAKEOFF_H
#define BERNIE_GAME_TAKEOFF_H

#include <stdbool.h>

#include "world/game.h"

/* True from the finish of a lake stage: the plane is taking him away (NULL: false). */
bool game_taking_off(const Game *game);

/* True once he is in the cockpit and the plane is the moving one (game->plane), no longer the parked one. */
bool game_takeoff_aboard(const Game *game);

/* True at TAKEOFF_LEAVE_SECONDS: time to fly on into the next stage. */
bool game_takeoff_ready(const Game *game);

/* One tick of it, after clear_ticks has counted: moves his body, the plane and its nose. Does nothing unless game_taking_off. */
void game_update_takeoff(Game *game);

#endif /* BERNIE_GAME_TAKEOFF_H */
