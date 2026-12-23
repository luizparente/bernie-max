/*
 * sfx_stables.[ch] - Reindeer Stables' creatures (see sfx_stables.h).
 */
#include "sound/sfx_stables.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_crow_field(Sfx *sfx, const Game *game, const CrowField *field)
{
    for (int i = 0; i < MAX_CROWS; i++) {
        const Crow *c = &field->items[i];
        const float x = c->body.pos.x + c->body.size.x / 2.0f;
        if (c->events & CROW_EVENT_RUFFLE) {
            sfx_emit(sfx, game, SOUND_CROW_CAW, x, SPREAD);
        }
        if (c->events & CROW_EVENT_FLAP) {
            sfx_emit(sfx, game, SOUND_CROW_FLAP, x, SPREAD);
        }
        if (c->events & CROW_EVENT_DROP) {
            sfx_emit(sfx, game, SOUND_CROW_DROP, x, SPREAD);
        }
        if (c->events & CROW_EVENT_CLANG) {
            sfx_emit(sfx, game, SOUND_CROW_CLANG, c->shoe.x, SPREAD);
        }
        if (c->events & CROW_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_CROW_HIT, x, SPREAD);
        }
    }
}

void sfx_observe_stables(Sfx *sfx, const Game *game)
{
    if (!game->stables.present) {
        return;
    }
    const RingField *rings = &game->stables.rings;
    if (rings->events & RING_EVENT_HOOKED) {
        sfx_emit(sfx, game, SOUND_REINS_HOOK, rings->items[rings->hooked].pos.x, SPREAD);
    }
    if (rings->events & RING_EVENT_RELEASED) {
        sfx_emit(sfx, game, SOUND_REINS_LET_GO, sfx_player_x(game), SPREAD);
    }
    for (int i = 0; i < MAX_SCARECROWS; i++) {
        const Scarecrow *s = &game->stables.scarecrows.items[i];
        const float x = s->body.pos.x + s->body.size.x / 2.0f;
        if (s->events & SCARECROW_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_SCARECROW_RUSTLE, x, SPREAD);
        }
        if (s->events & SCARECROW_EVENT_RAISE) {
            sfx_emit(sfx, game, SOUND_SCARECROW_RAISE, x, SPREAD);
        }
        if (s->events & SCARECROW_EVENT_LUNGE) {
            sfx_emit(sfx, game, SOUND_SCARECROW_LUNGE, x, SPREAD);
        }
        if (s->events & SCARECROW_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_SCARECROW_HIT, x, SPREAD);
        }
    }
    sfx_crow_field(sfx, game, &game->stables.crows);
    for (int i = 0; i < MAX_BRUTES; i++) {
        const Brute *b = &game->stables.brutes.items[i];
        const float x = b->body.pos.x + b->body.size.x / 2.0f;
        if (b->events & BRUTE_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_BRUTE_STEP, x, SPREAD);
        }
        if (b->events & BRUTE_EVENT_WINDUP) {
            sfx_emit(sfx, game, SOUND_BRUTE_WHIRL, x, SPREAD);
        }
        if (b->events & BRUTE_EVENT_SWING) {
            sfx_emit(sfx, game, SOUND_BRUTE_SWING, x, SPREAD);
        }
        if (b->events & BRUTE_EVENT_HIT) {
            sfx_emit(sfx, game, SOUND_BRUTE_HURT, x, SPREAD);
        }
        if (b->events & BRUTE_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_BRUTE_HIT, x, SPREAD);
        }
    }
}
