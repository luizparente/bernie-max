/*
 * game_thin_ice.[ch] - The lake's thin ice, as a rule of the game (see game_thin_ice.h).
 */
#include "world/game_thin_ice.h"

#include <math.h>

#include "core/config.h"

/* Is the tile under any part of his feet thin ice, and is he standing there (not up in the air)? Steps the patch if so. */
static void step_where_he_stands(Game *game)
{
    const Player *player = &game->player;
    if (!player->on_ground || game_player_down(game)) {
        return;
    }
    const Body *body = &player->body;
    const int row = (int)floorf((body->pos.y + body->size.y + 0.5f) / (float)TILE_SIZE);
    const int first = (int)floorf((body->pos.x + 1.0f) / (float)TILE_SIZE);
    const int last = (int)floorf((body->pos.x + body->size.x - 1.0f) / (float)TILE_SIZE);
    for (int col = first; col <= last; col++) {
        if (tilemap_get(&game->map, col, row) == TILE_THIN_ICE) {
            (void)thin_ice_step(&game->thin_ice, col);
        }
    }
}

/* A sealion standing on thin ice weighs it down like he does. */
static void step_where_sealions_stand(Game *game)
{
    for (int i = 0; i < MAX_SEALIONS; i++) {
        const Sealion *sealion = &game->sealions.items[i];
        if (!sealion->active || !sealion_visible(sealion) || sealion->phase == SEALION_BREACH) {
            continue;
        }
        const int row = (int)floorf((sealion->body.pos.y + sealion->body.size.y + 0.5f) / (float)TILE_SIZE);
        const int first = (int)floorf((sealion->body.pos.x + 1.0f) / (float)TILE_SIZE);
        const int last = (int)floorf((sealion->body.pos.x + sealion->body.size.x - 1.0f) / (float)TILE_SIZE);
        for (int col = first; col <= last; col++) {
            if (tilemap_get(&game->map, col, row) == TILE_THIN_ICE) {
                (void)thin_ice_step(&game->thin_ice, col);
            }
        }
    }
}

void game_update_thin_ice(Game *game)
{
    thin_ice_begin_tick(&game->thin_ice);
    step_where_he_stands(game);
    step_where_sealions_stand(game);
    thin_ice_update(&game->thin_ice, &game->map);
}
