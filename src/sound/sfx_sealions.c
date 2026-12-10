/*
 * sfx_sealions.[ch] - The sealions (see sfx_sealions.h).
 */
#include "sound/sfx_sealions.h"

#include "sound/sfx_emit.h"

#define SFX_SEALION_PITCH_SPREAD 0.06f

void sfx_observe_sealions(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_SEALIONS; i++) {
        const Sealion *s = &game->sealions.items[i];
        const float x = s->events & (SEALION_EVENT_WARN | SEALION_EVENT_BURST) ? s->home.x : s->body.pos.x + s->body.size.x / 2.0f;
        if (s->events & SEALION_EVENT_SNORE) {
            sfx_emit(sfx, game, SOUND_SEALION_SNORE, x, SFX_SEALION_PITCH_SPREAD);
        }
        if (s->events & SEALION_EVENT_ROAR) {
            sfx_emit(sfx, game, SOUND_SEALION_ROAR, x, SFX_SEALION_PITCH_SPREAD);
        }
        if (s->events & SEALION_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_SEALION_STEP, x, SFX_SEALION_PITCH_SPREAD);
        }
        if (s->events & SEALION_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_SEALION_HIT, x, SFX_SEALION_PITCH_SPREAD);
        }
        if (s->events & SEALION_EVENT_WARN) {
            sfx_emit(sfx, game, SOUND_SEALION_WARN, x, 0.0f);
        }
        if (s->events & SEALION_EVENT_BURST) {
            sfx_emit(sfx, game, SOUND_ICE_BREAKTHROUGH, x, 0.0f);
        }
        if (s->events & SEALION_EVENT_SPLASH) {
            sfx_emit(sfx, game, SOUND_WATER_SPLASH, x, SFX_SEALION_PITCH_SPREAD);
        }
        if (s->events & SEALION_EVENT_LAND) {
            sfx_emit(sfx, game, SOUND_SEALION_STEP, x, SFX_SEALION_PITCH_SPREAD);
        }
    }
}
