/*
 * sfx_chuggers.[ch] - The Choo-Choo Chuggers (see sfx_chuggers.h).
 */
#include "sound/sfx_chuggers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_chuggers(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        const Chugger *chugger = &game->workshop.chuggers.items[i];
        const float x = chugger->body.pos.x + chugger->body.size.x / 2.0f;
        if (chugger->events & CHUGGER_EVENT_WHISTLE) {
            sfx_emit(sfx, game, SOUND_CHUGGER_WHISTLE, x, SPREAD);
        }
        if (chugger->events & CHUGGER_EVENT_CHARGE) {
            sfx_emit(sfx, game, SOUND_CHUGGER_CHARGE, x, SPREAD);
        }
        if (chugger->events & CHUGGER_EVENT_ARRIVE) {
            sfx_emit(sfx, game, SOUND_CHUGGER_ARRIVE, x, SPREAD);
        }
        if (chugger->events & CHUGGER_EVENT_HIT) {
            sfx_emit(sfx, game, chugger->state == CHUGGER_DOWN ? SOUND_CHUGGER_DOWN : SOUND_CHUGGER_HIT, x, SPREAD);
        }
        if (chugger->events & CHUGGER_EVENT_CLANK) {
            sfx_emit(sfx, game, SOUND_CHUGGER_CLANK, x, SPREAD);
        }
    }
}
