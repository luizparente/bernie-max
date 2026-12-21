/*
 * sfx_ice_knights.[ch] - The Ice Knights: armoured steps, the shield's scrape as it is lowered, the charge, the crack of a first blow and the crash of a second.
 */
#include "sound/sfx_ice_knights.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_ice_knights(Sfx *sfx, const Game *game)
{
    if (!game->fort.present) {
        return;
    }
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        const IceKnight *knight = &game->fort.knights.items[i];
        const float x = knight->body.pos.x + knight->body.size.x / 2.0f;
        if (knight->events & KNIGHT_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_KNIGHT_STEP, x, SPREAD);
        }
        if (knight->events & KNIGHT_EVENT_WINDUP) {
            sfx_emit(sfx, game, SOUND_KNIGHT_SCRAPE, x, SPREAD);
        }
        if (knight->events & KNIGHT_EVENT_CHARGE) {
            sfx_emit(sfx, game, SOUND_KNIGHT_CHARGE, x, SPREAD);
        }
        if (knight->events & KNIGHT_EVENT_CRACKED) {
            sfx_emit(sfx, game, SOUND_KNIGHT_CRACK, x, SPREAD);
        }
        if (knight->events & KNIGHT_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_KNIGHT_HIT, x, SPREAD);
        }
    }
}
