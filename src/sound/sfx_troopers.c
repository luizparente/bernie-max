/*
 * sfx_troopers.[ch] - The Frost Penguin Troopers: a rattling lean, a hiss of belly-slide, a dizzy wobble, a waddling step and the clang of a blow.
 */
#include "sound/sfx_troopers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_troopers(Sfx *sfx, const Game *game)
{
    if (!game->falls.present) {
        return;
    }
    for (int i = 0; i < MAX_TROOPERS; i++) {
        const Trooper *trooper = &game->falls.troopers.items[i];
        const float x = trooper->body.pos.x + trooper->body.size.x / 2.0f;
        if (trooper->events & TROOPER_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_TROOPER_WADDLE, x, SPREAD);
        }
        if (trooper->events & TROOPER_EVENT_LEAN) {
            sfx_emit(sfx, game, SOUND_TROOPER_LEAN, x, SPREAD);
        }
        if (trooper->events & TROOPER_EVENT_SLIDE) {
            sfx_emit(sfx, game, SOUND_TROOPER_SLIDE, x, SPREAD);
        }
        if (trooper->events & TROOPER_EVENT_DIZZY) {
            sfx_emit(sfx, game, SOUND_TROOPER_DIZZY, x, SPREAD);
        }
        if (trooper->events & TROOPER_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_TROOPER_HIT, x, SPREAD);
        }
    }
}
