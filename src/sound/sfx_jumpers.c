/*
 * sfx_jumpers.[ch] - The Jack-in-the-Box Jumpers (see sfx_jumpers.h).
 */
#include "sound/sfx_jumpers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_jumpers(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_JUMPERS; i++) {
        const Jumper *jumper = &game->workshop.jumpers.items[i];
        if (jumper->events & JUMPER_EVENT_RATTLE) {
            sfx_emit(sfx, game, SOUND_JUMPER_RATTLE, jumper->feet.x, SPREAD);
        }
        if (jumper->events & JUMPER_EVENT_BURST) {
            sfx_emit(sfx, game, SOUND_JUMPER_BURST, jumper->feet.x, SPREAD);
        }
        if (jumper->events & JUMPER_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_JUMPER_HIT, jumper->feet.x, SPREAD);
        }
        if (jumper->events & JUMPER_EVENT_CLOSE) {
            sfx_emit(sfx, game, SOUND_JUMPER_CLOSE, jumper->feet.x, SPREAD);
        }
    }
}
