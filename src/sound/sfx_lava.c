/*
 * sfx_lava.[ch] - The lava of the cave: the plunge, and a bubble now and then.
 */
#include "sound/sfx_lava.h"

#include "core/config.h"
#include "world/game_lava.h"
#include "sound/sfx_emit.h"

#define SFX_BUBBLE_PITCH_SPREAD 0.25f
#define SFX_SPIT_PITCH_SPREAD   0.15f

void sfx_observe_lava(Sfx *sfx, const Game *game)
{
    if (game->lava_falls > sfx->last_lava_falls) {
        sfx_emit(sfx, game, SOUND_LAVA_PLUNGE, game->lava_x, 0.0f);
    }
    sfx->last_lava_falls = game->lava_falls;
    if (game->lava_spits.launches > sfx->last_lava_spits) {
        sfx_emit(sfx, game, SOUND_LAVA_SPIT, game->lava_spits.last_x, SFX_SPIT_PITCH_SPREAD);
    }
    sfx->last_lava_spits = game->lava_spits.launches;

    if (game->params.theme != LEVEL_THEME_CAVE || !rng_percent(&sfx->rng, LAVA_BUBBLE_PERCENT_PER_TICK)) {
        return;
    }
    /* A lake on screen: the first column of lava in view. */
    const int first = (int)(game->camera.x / (float)TILE_SIZE);
    const int last = (int)((game->camera.x + (float)game->view_w) / (float)TILE_SIZE);
    for (int col = first; col <= last; col++) {
        if (lava_in_column(&game->map, col)) {
            sfx_emit(sfx, game, SOUND_LAVA_BUBBLE, ((float)col + 0.5f) * (float)TILE_SIZE, SFX_BUBBLE_PITCH_SPREAD);
            return;
        }
    }
}
