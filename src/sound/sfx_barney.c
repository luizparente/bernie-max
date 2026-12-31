/*
 * sfx_barney.[ch] - Barney (see sfx_barney.h).
 */
#include "sound/sfx_barney.h"

#include "sound/sfx_emit.h"
#include "world/game_barney_talk.h"

#define SFX_BARNEY_SPREAD 0.05f

void sfx_observe_barney(Sfx *sfx, const Game *game)
{
    const Barney *barney = &game->barney;
    if (!barney->present) {
        return;
    }
    if ((game->dialog.events & DIALOG_EVENT_NEXT) != 0u && dialog_speaker(&game->dialog) == DIALOG_BARNEY) {
        sfx_emit(sfx, game, SOUND_BARNEY_BARK, barney->feet.x, 0.0f);
    }
    if (game->dialog.active) {
        return;                         /* (the world stands still: its last events are not new) */
    }
    if (barney->events & BARNEY_EVENT_YIP) {
        sfx_emit(sfx, game, SOUND_BARNEY_YIP, barney->feet.x, SFX_BARNEY_SPREAD);
    }
    if (barney->events & BARNEY_EVENT_REJOIN) {
        sfx_emit(sfx, game, SOUND_BARNEY_HOP, barney->feet.x, SFX_BARNEY_SPREAD);
    }
}
