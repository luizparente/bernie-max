/*
 * game_harpoon.[ch] - The Narwhal Harpoon and the world: a harpoon that has bitten into a wall becomes a step (harpoon_steps.h); the steps age and let go. Runs every tick right after the fireball moved.
 */
#ifndef BERNIE_GAME_HARPOON_H
#define BERNIE_GAME_HARPOON_H

#include "world/game.h"

void game_update_harpoon(Game *game);

#endif /* BERNIE_GAME_HARPOON_H */
