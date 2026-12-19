/*
 * game_sledge_off.[ch] - The end of the Icebound Wreck: Bernie and Claire ride off on the sledge into Glacier Slide (the user, 2026-12-19: "in the previous stage
 * before this one, add the sledge. after Bernie and Claire cross the pole, they both jump right on the sledge and slide off to the right into the next stage").
 *
 * Crossing the pole of a wreck still wins the stage (game_finish_stage), but instead of hops for joy this is what happens, all of it a pure function of the ticks
 * since the finish (clear_ticks), so nothing is stored but where each of them stood (Game.clear_pos, Game.clear_claire_pos):
 *   - the sledge waits SLEDGE_OFF_PARKED_PX past the pole (the scenery of render/draw_wreck_slide_way.c has it standing there all stage);
 *   - for SLEDGE_OFF_BOARD_SECONDS he hops from where he stood onto its seat on an arc of SLEDGE_OFF_HOP_PX, she after him (SLEDGE_OFF_CLAIRE_LAG later,
 *     landing at the same moment), both facing right;
 *   - SLEDGE_OFF_SHOVE_SECONDS later it is pushed off and runs along the ice to the right, faster and faster (SLEDGE_OFF_ACCEL), the camera going with it, until
 *     it is off the screen; the finish lasts SLEDGE_OFF_SECONDS in all (game_stage_clear.c), the last of it the plain fade, and main.c builds the next stage,
 *     Glacier Slide, as it does after every stage (`stage_next`).
 * Only a wreck that is a single stage with its pole does this; every other stage ends as it always did. Claire only if the level has her. No SDL.
 */
#ifndef BERNIE_GAME_SLEDGE_OFF_H
#define BERNIE_GAME_SLEDGE_OFF_H

#include <stdbool.h>

#include "core/geometry.h"
#include "world/game.h"

/* True for a stage that ends with the sledge ride (the wreck, a single stage with a pole): the finish is then longer and has no hops for joy (NULL: false). */
bool game_leaves_by_sledge(const Game *game);

/* True from the finish of such a stage: they are on their way. */
bool game_sledge_departing(const Game *game);

/* True once both are on the sledge (it is drawn with them, and they are not drawn on their own). */
bool game_sledge_off_aboard(const Game *game);

/* The sledge's origin in the world (the middle of its runners): parked beside the pole until the shove, then running right. */
Vec2 game_sledge_off_pos(const Game *game);

/* Its speed to the right, px/s: 0 until the shove. */
float game_sledge_off_speed(const Game *game);

/* True on the one tick they land on the seat... */
bool game_sledge_off_just_landed(const Game *game);

/* ...and on the one tick the sledge is shoved off (for the sounds). */
bool game_sledge_off_just_shoved(const Game *game);

/* One tick of it, after clear_ticks has counted: moves his body and hers. Does nothing unless game_sledge_departing. */
void game_update_sledge_off(Game *game);

#endif /* BERNIE_GAME_SLEDGE_OFF_H */
