/*
 * sfx_witch.[ch] - The witch (see sfx_witch.h).
 */
#include "sound/sfx_witch.h"

#include "sound/sfx_emit.h"

#define SFX_WITCH_PITCH_SPREAD 0.03f
#define SFX_WITCH_PASS_PITCH   0.88f    /* the second whoosh is the lower, deeper one of her passing close */

void sfx_observe_witch(Sfx *sfx, const Game *game)
{
    const Witch *witch = &game->witch;
    if (witch->events == 0) {
        return;
    }
    const float x = game->camera.x + witch->pos.x;               /* she is on the screen's own coordinates: the sound follows where she is */
    if (witch->events & WITCH_EVENT_ENTER) {
        sfx_emit(sfx, game, SOUND_WITCH_WHOOSH, x, SFX_WITCH_PITCH_SPREAD);
    }
    if (witch->events & WITCH_EVENT_PASS) {
        sfx_emit_pitched(sfx, game, SOUND_WITCH_WHOOSH, x, SFX_WITCH_PASS_PITCH, SFX_WITCH_PITCH_SPREAD);
    }
    if (witch->events & WITCH_EVENT_LAUGH) {
        sfx_emit(sfx, game, SOUND_WITCH_LAUGH, x, 0.0f);
    }
}
