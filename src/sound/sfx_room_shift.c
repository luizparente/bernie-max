#include "sound/sfx_room_shift.h"

#include "sound/sfx_emit.h"

void sfx_observe_room_shift(Sfx *sfx, const Game *game)
{
    if (game->room_entries > sfx->last_room_entries) {
        sfx_emit(sfx, game, SOUND_ROOM_SHIFT, game->camera.x + (float)game->view_w / 2.0f, 0.0f);
    }
    sfx->last_room_entries = game->room_entries;
}
