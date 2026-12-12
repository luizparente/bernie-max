/*
 * sfx_presses.[ch] - The workshop's stamping presses (see sfx_presses.h).
 */
#include "sound/sfx_presses.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_presses(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_PRESSES; i++) {
        const Press *press = &game->workshop.presses.items[i];
        if (press->events & PRESS_EVENT_WARN) {
            sfx_emit(sfx, game, SOUND_PRESS_WARN, press->base.x, SPREAD);
        }
        if (press->events & PRESS_EVENT_SLAM) {
            sfx_emit(sfx, game, SOUND_PRESS_SLAM, press->base.x, SPREAD);
        }
        if (press->events & PRESS_EVENT_RISE) {
            sfx_emit(sfx, game, SOUND_PRESS_RISE, press->base.x, SPREAD);
        }
    }
}
