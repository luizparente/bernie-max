/*
 * game_birds.[ch] - The evil birds and the plane (see game_birds.h).
 */
#include "world/game_birds.h"

#include "world/plane.h"

void game_update_birds(Game *game)
{
    birds_update(&game->birds, game->plane.pos, plane_hurtable(&game->plane), game->camera.x, game->camera.x + (float)game->view_w);
}

bool game_knock_plane_with_birds(Game *game)
{
    if (!plane_hurtable(&game->plane)) {
        return false;
    }
    const int hit = birds_touching(&game->birds, plane_rect(&game->plane));
    if (hit < 0) {
        return false;
    }
    bird_bump(&game->birds.items[hit]);
    return plane_knock(&game->plane);
}
