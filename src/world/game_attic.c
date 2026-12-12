/*
 * game_attic.[ch] - The hidden loft and the world (see game_attic.h).
 */
#include "world/game_attic.h"

void game_update_attic(Game *game)
{
    attic_update(&game->workshop.attic, &game->map, villagers_all_freed(&game->villagers));
}
