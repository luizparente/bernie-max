/*
 * sfx_shield.[ch] - The Holly Shield (see sfx_shield.h).
 */
#include "sound/sfx_shield.h"

#include "player/player_shield.h"
#include "sound/sfx_emit.h"

#define SPREAD 0.05f

void sfx_observe_shield(Sfx *sfx, const Game *game)
{
    const Player *player = &game->player;
    const float x = player->body.pos.x + player->body.size.x / 2.0f;
    if (player->shield_events & SHIELD_EVENT_RAISED) {
        sfx_emit(sfx, game, SOUND_SHIELD_RAISE, x, SPREAD);
    }
    if (player->shield_events & SHIELD_EVENT_DASH) {
        sfx_emit(sfx, game, SOUND_SHIELD_DASH, x, SPREAD);
    }
    if (player->shield_events & SHIELD_EVENT_GLANCE) {
        sfx_emit(sfx, game, SOUND_SHIELD_GLANCE, x, SPREAD);
    }
    if (player->shield_events & SHIELD_EVENT_SMASH) {
        sfx_emit(sfx, game, SOUND_SHIELD_SMASH, x, SPREAD);
    }
}
