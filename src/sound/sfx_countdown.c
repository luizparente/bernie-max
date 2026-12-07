/*
 * sfx_countdown.[ch] - The bleep for each number of the respawn countdown.
 */
#include "sound/sfx_countdown.h"

#include "sound/sfx_emit.h"

void sfx_observe_countdown(Sfx *sfx, const Game *game)
{
    const int number = game_respawn_seconds(game);
    if (number > 0 && number != sfx->last_countdown) {
        sfx_emit(sfx, game, SOUND_COUNTDOWN,
             game->camera.x + (float)game->view_w / 2.0f, 0.0f);
    }
    sfx->last_countdown = number;
}
