/*
 * sfx_gargoyles.[ch] - The Chime Gargoyles: the low bell tone as one rears, the clang of the hammer and the ring of sound racing out, its grunt at the first blow and the stone breaking at the last.
 */
#include "sound/sfx_gargoyles.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f
void sfx_observe_gargoyles(Sfx *sfx, const Game *game)
{
    if (!game->clocktower.present) {
        return;
    }
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        const Gargoyle *gargoyle = &game->clocktower.gargoyles.items[i];
        const float x = gargoyle->body.pos.x + gargoyle->body.size.x / 2.0f;
        if (gargoyle->events & GARGOYLE_EVENT_REAR) {
            sfx_emit(sfx, game, SOUND_GARGOYLE_REAR, x, SPREAD);
        }
        if (gargoyle->events & GARGOYLE_EVENT_SLAM) {
            sfx_emit(sfx, game, SOUND_GARGOYLE_SLAM, x, SPREAD);
            sfx_emit(sfx, game, SOUND_GARGOYLE_RING, x, SPREAD);
        }
        if (gargoyle->events & GARGOYLE_EVENT_HURT) {
            sfx_emit(sfx, game, SOUND_GARGOYLE_HURT, x, SPREAD);
        }
        if (gargoyle->events & GARGOYLE_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_GARGOYLE_HIT, x, SPREAD);
        }
    }
}
