/*
 * sfx_kite_scouts.[ch] - The Kite Scouts: the cloth snaps, the frame creaks as it rocks, the pouch lets the bomb go, the bomb bursts, and a blow rips the kite.
 */
#include "sound/sfx_kite_scouts.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_kite_scouts(Sfx *sfx, const Game *game)
{
    if (!game->fort.present) {
        return;
    }
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        const KiteScout *scout = &game->fort.kites.items[i];
        const float x = scout->body.pos.x + scout->body.size.x / 2.0f;
        if (scout->events & KITE_EVENT_FLAP) {
            sfx_emit(sfx, game, SOUND_KITE_FLAP, x, SPREAD);
        }
        if (scout->events & KITE_EVENT_ROCK) {
            sfx_emit(sfx, game, SOUND_KITE_ROCK, x, SPREAD);
        }
        if (scout->events & KITE_EVENT_DROP) {
            sfx_emit(sfx, game, SOUND_KITE_DROP, x, SPREAD);
        }
        if (scout->events & KITE_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_KITE_HIT, x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_KITE_BOMBS; i++) {
        const KiteBomb *bomb = &game->fort.kites.bombs[i];
        if (bomb->events & KITE_BOMB_EVENT_BURST) {
            sfx_emit(sfx, game, SOUND_KITE_BOMB_BURST, bomb->pos.x + KITE_BOMB_SIZE / 2.0f, SPREAD);
        }
    }
}
