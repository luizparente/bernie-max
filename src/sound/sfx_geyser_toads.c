/*
 * sfx_geyser_toads.[ch] - What the Hot Springs' Geyser Toads sound like, and the splash where their water lands.
 */
#include "sound/sfx_geyser_toads.h"

#include <stddef.h>

#include "sound/sfx_emit.h"

#define SPREAD 0.08f

void sfx_observe_geyser_toads(Sfx *sfx, const Game *game)
{
    static const struct { uint16_t event; SoundId sound; } k_cues[] = {
        { TOAD_EVENT_GURGLE, SOUND_TOAD_GURGLE }, { TOAD_EVENT_SPIT, SOUND_TOAD_SPIT }, { TOAD_EVENT_HOP, SOUND_TOAD_HOP },
        { TOAD_EVENT_LAND, SOUND_TOAD_LAND }, { TOAD_EVENT_HURT, SOUND_TOAD_HURT }, { TOAD_EVENT_STRUCK, SOUND_TOAD_HIT },
    };
    for (int i = 0; i < MAX_TOADS; i++) {
        const GeyserToad *toad = &game->hotsprings.toads.items[i];
        for (size_t c = 0; c < sizeof k_cues / sizeof k_cues[0]; c++) {
            if (toad->events & k_cues[c].event) {
                sfx_emit(sfx, game, k_cues[c].sound, toad->body.pos.x, SPREAD);
            }
        }
    }
    for (int i = 0; i < MAX_TOAD_GLOBS; i++) {
        const ToadSplash *splash = &game->hotsprings.toads.splashes[i];
        if (splash->active && splash->age <= 0.0f) {                    /* born this tick */
            sfx_emit(sfx, game, SOUND_TOAD_SPLASH, splash->at.x, SPREAD);
        }
    }
}
