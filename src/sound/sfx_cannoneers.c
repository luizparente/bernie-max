/*
 * sfx_cannoneers.[ch] - The Frozen Cannoneers: the fuse, the boom, a hit and the throw; and where a ball lands.
 */
#include "sound/sfx_cannoneers.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_cannoneers(Sfx *sfx, const Game *game)
{
    if (!game->wreck.present) {
        return;
    }
    for (int i = 0; i < MAX_CANNONEERS; i++) {
        const Cannoneer *cannoneer = &game->wreck.cannoneers.items[i];
        const float x = cannoneer->body.pos.x + cannoneer->body.size.x / 2.0f;
        if (cannoneer->events & CANNONEER_EVENT_LIGHT) {
            sfx_emit(sfx, game, SOUND_CANNONEER_FUSE, x, SPREAD);
        }
        if (cannoneer->events & CANNONEER_EVENT_FIRE) {
            sfx_emit(sfx, game, SOUND_CANNONEER_FIRE, x, SPREAD);
        }
        if (cannoneer->events & CANNONEER_EVENT_HURT) {
            sfx_emit(sfx, game, SOUND_CANNONEER_HURT, x, SPREAD);
        }
        if (cannoneer->events & CANNONEER_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_CANNONEER_HIT, x, SPREAD);
        }
    }
    for (int i = 0; i < MAX_CANNONBALLS; i++) {
        const Cannonball *ball = &game->wreck.cannoneers.balls[i];
        if (ball->events & (CANNONBALL_EVENT_HIT | CANNONBALL_EVENT_BURST)) {
            sfx_emit(sfx, game, SOUND_CANNONBALL_BURST, ball->pos.x, SPREAD);
        }
    }
}
