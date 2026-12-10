/*
 * player_body.[ch] - Facts about Bernie's body that more than one ability
 *   asks: where his feet are, his height and headroom, whether his hands are
 *   busy, whether snow or the boomerang holds the buttons.
 */
#ifndef BERNIE_PLAYER_BODY_H
#define BERNIE_PLAYER_BODY_H

#include "player/player.h"

float player_feet_y(const Player *player);

/* True when the tile under the middle of his feet is snow-topped ground. */
bool player_standing_on_snow(const Player *player, const TileMap *map);

/* True when the tile under the middle of his feet is ice (the lake's floor and its thin ice): he slides. */
bool player_standing_on_ice(const Player *player, const TileMap *map);

/* True when a solid tile (not a one-way one) is under his feet: he is on the ground, not up on a step. */
bool player_standing_on_solid(const Player *player, const TileMap *map);

int player_middle_col(const Player *player);

bool player_is_busy(const Player *player);

/* Changes the box height while keeping the feet in place. */
void player_set_height(Player *player, float height);

bool player_has_headroom(const Player *player, const TileMap *map);

void player_update_facing(Player *player, int dir);

/*
 * Shift only does anything on a snowy surface (ground with an open top, not
 * bricks or presents): there it plants him and scoops snow; elsewhere it is
 * ignored altogether.
 */
bool player_snow_key_down(const Player *player, const Input *input);

/* Braced for a boomerang throw: feet planted until the arm has snapped through. */
bool player_boom_planted(const Player *player);

/*
 * True when the first solid block above Bernie's head, within
 * PLAYER_UPPERCUT_REACH, is a present he would break by jumping into it. A
 * brick in the way means he would hit that instead.
 */
bool player_present_overhead(const Player *player, const TileMap *map);

#endif /* BERNIE_PLAYER_BODY_H */
