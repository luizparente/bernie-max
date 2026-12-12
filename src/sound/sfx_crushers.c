/*
 * sfx_crushers.[ch] - The Candy Cane Crushers (see sfx_crushers.h).
 */
#include "sound/sfx_crushers.h"

#include "sound/sfx_emit.h"

#define SFX_CRUSHER_PITCH_SPREAD 0.06f

void sfx_observe_crushers(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_CRUSHERS; i++) {
        const Crusher *crusher = &game->crushers.items[i];
        const float x = crusher->body.pos.x + crusher->body.size.x / 2.0f;
        if (crusher->events & CRUSHER_EVENT_HOP) {
            sfx_emit(sfx, game, SOUND_CRUSHER_HOP, x, SFX_CRUSHER_PITCH_SPREAD);
        }
        if (crusher->events & CRUSHER_EVENT_LAND) {
            sfx_emit(sfx, game, SOUND_CRUSHER_LAND, x, SFX_CRUSHER_PITCH_SPREAD);
        }
        if (crusher->events & CRUSHER_EVENT_HIT) {
            sfx_emit(sfx, game, SOUND_CRUSHER_HIT, x, SFX_CRUSHER_PITCH_SPREAD);
        }
        if (crusher->events & CRUSHER_EVENT_BROKEN) {
            sfx_emit(sfx, game, SOUND_CRUSHER_BREAK, x, SFX_CRUSHER_PITCH_SPREAD);
        }
    }
}
