/*
 * sfx_emit.[ch] - Queueing a sound for the mixer, and the pitch spreads and
 *   timing shared by more than one observer.
 */
#include "sound/sfx_emit.h"

float sfx_player_x(const Game *game)
{
    return game->player.body.pos.x + game->player.body.size.x / 2.0f;
}

void sfx_emit_pitched(Sfx *sfx, const Game *game, SoundId sound, float x, float base, float pitch_spread)
{
    const int before = sfx->count;
    sfx_emit(sfx, game, sound, x, pitch_spread);
    if (sfx->count > before) {
        sfx->events[before].pitch *= base;
    }
}

void sfx_emit(Sfx *sfx, const Game *game, SoundId sound, float x,
              float pitch_spread)
{
    if (sfx->count >= SFX_MAX_EVENTS) {
        return;
    }
    SoundEvent *event = &sfx->events[sfx->count];
    event->sound = sound;
    event->pitch = 1.0f + rng_float(&sfx->rng, -pitch_spread, pitch_spread);
    sfx_place(game, x, &event->gain, &event->pan);
    if (event->gain > 0.0f) {
        sfx->count++;
    }
}
