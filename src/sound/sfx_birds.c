/*
 * sfx_birds.[ch] - The evil birds (see sfx_birds.h).
 */
#include "sound/sfx_birds.h"

#include <math.h>

#include "sound/sfx_emit.h"

#define SFX_BIRD_PITCH_SPREAD 0.06f
#define SFX_BIRD_SIZE_PITCH   0.45f     /* a bird of twice the size sounds this power of a half lower: 2^-0.45 */

void sfx_observe_birds(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_BIRDS; i++) {
        const Bird *bird = &game->birds.items[i];
        if (!bird->active || bird->events == 0) {
            continue;
        }
        const float base = powf(1.0f / bird->size, SFX_BIRD_SIZE_PITCH);
        if (bird->events & BIRD_EVENT_NOTICE) {
            sfx_emit_pitched(sfx, game, SOUND_BIRD_CAW, bird->pos.x, base, SFX_BIRD_PITCH_SPREAD);
        }
        if (bird->events & BIRD_EVENT_FLAP) {
            sfx_emit_pitched(sfx, game, SOUND_BIRD_FLAP, bird->pos.x, base, SFX_BIRD_PITCH_SPREAD);
        }
        if (bird->events & BIRD_EVENT_LUNGE) {
            sfx_emit_pitched(sfx, game, SOUND_BIRD_LUNGE, bird->pos.x, base, SFX_BIRD_PITCH_SPREAD);
        }
        if (bird->events & BIRD_EVENT_BUMP) {
            sfx_emit_pitched(sfx, game, SOUND_BIRD_BUMP, bird->pos.x, base, SFX_BIRD_PITCH_SPREAD);
        }
    }
}
