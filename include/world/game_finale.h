/*
 * game_finale.[ch] - The ending's rules, in the order game_update asks for them (finale.h has the line of phases). The chamber is game_chamber.h, the cemetery's last act game_showdown.h, the
 * fight game_witch_fight.h, the dead game_graveyard.h, the ride and the last words game_sleigh_ride.h. Everything here does nothing in any other stage.
 */
#ifndef BERNIE_GAME_FINALE_H
#define BERNIE_GAME_FINALE_H

#include <stdbool.h>

#include "world/finale_script.h"
#include "world/game.h"

/* After a level of the ending starts: they fall in from above (the catacombs). */
void game_finale_reset(Game *game);

/* The ride and the last words are screens of their own: true when this tick was theirs. */
bool game_update_finale_scene(Game *game, const Input *input);

/* What his hands are doing: the player's buttons, or nothing while the story has him. */
Input game_finale_input(const Game *game, const Input *input);

/* One tick of the level's part of the story (and of its dead); `input` is the player's own, for the talk. */
void game_update_finale(Game *game, const Input *input);

/* The dead and the Witch's tricks that catch him. */
void game_shove_player_from_finale(Game *game);

/* Thrown things against the dead and the Witch. */
void game_strike_finale_with_projectiles(Game *game);

/* Once he is on the ground of the fight the screen does not go back (it slides there, never jumps). */
void game_hold_finale_camera(Game *game);

/* The story moves one of them: `u` 0..1 of a hop `height` high, from the body position `from` to standing on `feet`, facing right. */
void game_finale_hop(Player *player, Vec2 from, Vec2 feet, float u, float height);

/* Opens a talk of the script. */
void game_finale_talk(Game *game, FinaleTalk talk);

/* Runs the open talk; true once it is over. */
bool game_finale_talk_over(Game *game, const Input *input);

#endif /* BERNIE_GAME_FINALE_H */
