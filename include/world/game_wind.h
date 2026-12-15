/*
 * game_wind.[ch] - The wind and the people it blows on: it runs its clock, dies away over the last WIND_FAR_EDGE_COLS before the pole, and gives Bernie and Claire the push that
 * is blowing where each stands (nothing in a shelter or the bell's calm), and tells each whether they wade through a drift. Before they move: the push is a part of this tick's walk.
 */
#ifndef BERNIE_GAME_WIND_H
#define BERNIE_GAME_WIND_H

#include "world/game.h"

void game_update_wind(Game *game);

#endif /* BERNIE_GAME_WIND_H */
