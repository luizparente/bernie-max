/*
 * sfx_grunts.[ch] - The Gumdrop Grunts (see sfx_grunts.h).
 */
#include "sound/sfx_grunts.h"

#include "sound/sfx_emit.h"

#define SFX_GRUNT_PITCH_SPREAD 0.12f

void sfx_observe_grunts(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_GRUNTS; i++) {
        const Grunt *grunt = &game->grunts.items[i];
        const float x = grunt->body.pos.x + grunt->body.size.x / 2.0f;
        if (grunt->events & GRUNT_EVENT_STEP) {
            sfx_emit(sfx, game, SOUND_GRUNT_WOBBLE, x, SFX_GRUNT_PITCH_SPREAD);
        }
        if (grunt->events & GRUNT_EVENT_STOMPED) {
            sfx_emit(sfx, game, SOUND_GRUNT_SQUISH, x, SFX_GRUNT_PITCH_SPREAD);
        }
        if (grunt->events & GRUNT_EVENT_STRUCK) {
            sfx_emit(sfx, game, SOUND_GRUNT_POP, x, SFX_GRUNT_PITCH_SPREAD);
        }
    }
}
