/*
 * game_fling.[ch] - What is on screen, for the creatures a blow sends flying (see game_fling.h).
 */
#include "world/game_fling.h"

FlingScreen game_fling_screen(const Game *game)
{
    return (FlingScreen){ game->camera.x, game->camera.x + (float)game->view_w, tilemap_pixel_height(&game->map) };
}
