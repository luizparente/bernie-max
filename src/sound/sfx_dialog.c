/*
 * sfx_dialog.[ch] - Sounds of a talk (see the header).
 */
#include "sound/sfx_dialog.h"

#include "core/tuning.h"
#include "sound/sfx_emit.h"
#include "world/game_meeting.h"

#define SFX_DIALOG_BLIP_SPREAD 0.04f        /* a little pitch wobble, so the letters sing rather than buzz */

void sfx_observe_dialog(Sfx *sfx, const Game *game)
{
    const Dialog *dialog = &game->dialog;
    const float x = sfx_player_x(game);
    if ((dialog->events & DIALOG_EVENT_LETTER) != 0u) {
        const float pitch = dialog_speaker(dialog) == DIALOG_CLAIRE ? DIALOG_BLIP_PITCH_CLAIRE : DIALOG_BLIP_PITCH_BERNIE;
        const int before = sfx->count;
        sfx_emit_pitched(sfx, game, SOUND_DIALOG_BLIP, x, pitch, SFX_DIALOG_BLIP_SPREAD);
        if (sfx->count > before) {
            sfx->events[before].gain *= DIALOG_BLIP_GAIN;
        }
    }
    if ((dialog->events & DIALOG_EVENT_NEXT) != 0u) {
        const int before = sfx->count;
        sfx_emit(sfx, game, SOUND_DIALOG_NEXT, x, 0.0f);
        if (sfx->count > before) {
            sfx->events[before].gain *= DIALOG_NEXT_GAIN;
        }
    }
}
