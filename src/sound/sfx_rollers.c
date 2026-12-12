/*
 * sfx_rollers.[ch] - The workshop's rolling toys (see sfx_rollers.h).
 */
#include "sound/sfx_rollers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_rollers(Sfx *sfx, const Game *game)
{
    const RollerField *rollers = &game->workshop.rollers;
    for (int i = 0; i < MAX_CHUTES; i++) {
        if (rollers->chutes[i].events & CHUTE_EVENT_DROP) {
            sfx_emit(sfx, game, SOUND_ROLLER_DROP, rollers->chutes[i].mouth.x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_ROLLERS; i++) {
        if (rollers->items[i].events & ROLLER_EVENT_POP) {
            sfx_emit(sfx, game, SOUND_ROLLER_POP, rollers->items[i].body.pos.x, SPREAD);
        }
    }
}
