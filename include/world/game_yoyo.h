/*
 * game_yoyo.[ch] - The Clockwork Yo-Yo and the world: a throw (the lantern's cast, made by player_lantern.h as the arm comes forward) sends it out from his fist,
 * a hold turns it into a spin, and while it is out every creature, valve and cage meets its box like a fist (`game_yoyo_blow` is the one answer they ask).
 */
#ifndef BERNIE_GAME_YOYO_H
#define BERNIE_GAME_YOYO_H

#include <stdbool.h>

#include "core/input.h"
#include "world/game.h"

/* One tick: throws it when the arm has come forward, and runs it. Put away (not in his hand) it is cleared. */
void game_update_yoyo(Game *game, const Input *input);

/* Is the yo-yo striking now? Gives its box and the way it flings what it hits. */
bool game_yoyo_blow(const Game *game, Rect *box, int *dir);

/* The yo-yo throws the evil penguins and bursts the snowballs thrown at him, as the fireball and the boomerang do. */
void game_strike_penguins_with_yoyo(Game *game);
void game_burst_snowballs_with_yoyo(Game *game);

/* A rule whose creature the yo-yo has just struck says so: the yo-yo's own hit sound plays. */
void game_yoyo_landed(Game *game);

#endif /* BERNIE_GAME_YOYO_H */
