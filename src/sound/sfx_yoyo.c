/*
 * sfx_yoyo.[ch] - The Clockwork Yo-Yo (see sfx_yoyo.h).
 */
#include "sound/sfx_yoyo.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_yoyo(Sfx *sfx, const Game *game)
{
    const Yoyo *yoyo = &game->yoyo;
    const float x = yoyo->pos.x;
    if (yoyo->events & YOYO_EVENT_THROW) {
        sfx_emit(sfx, game, SOUND_YOYO_THROW, x, SPREAD);
    }
    if (yoyo->events & YOYO_EVENT_SPIN) {
        sfx_emit(sfx, game, SOUND_YOYO_SPIN, x, SPREAD);
    }
    if (yoyo->events & YOYO_EVENT_CATCH) {
        sfx_emit(sfx, game, SOUND_YOYO_CATCH, x, SPREAD);
    }
    if (yoyo->events & YOYO_EVENT_HIT) {
        sfx_emit(sfx, game, SOUND_YOYO_HIT, x, SPREAD);
    }
}
