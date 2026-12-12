/*
 * sfx_syrup.[ch] - The village's syrup (see sfx_syrup.h).
 */
#include "sound/sfx_syrup.h"

#include "core/config.h"
#include "sound/sfx_emit.h"
#include "world/game_syrup.h"

#define SFX_SYRUP_PITCH_SPREAD 0.2f

void sfx_observe_syrup(Sfx *sfx, const Game *game)
{
    if (game->syrup_falls > sfx->last_syrup_falls) {
        sfx_emit(sfx, game, SOUND_SYRUP_PLOP, game->syrup_x, 0.0f);
    }
    sfx->last_syrup_falls = game->syrup_falls;
    if (game->params.theme != LEVEL_THEME_VILLAGE || !rng_percent(&sfx->rng, SYRUP_BUBBLE_PERCENT_PER_TICK)) {
        return;
    }
    const int first = (int)(game->camera.x / (float)TILE_SIZE);
    const int last = (int)((game->camera.x + (float)game->view_w) / (float)TILE_SIZE);
    for (int col = first; col <= last; col++) {
        if (syrup_in_column(&game->map, col)) {
            sfx_emit(sfx, game, SOUND_SYRUP_BUBBLE, ((float)col + 0.5f) * (float)TILE_SIZE, SFX_SYRUP_PITCH_SPREAD);
            return;
        }
    }
}
