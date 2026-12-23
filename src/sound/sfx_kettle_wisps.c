/*
 * sfx_kettle_wisps.[ch] - What the Hot Springs' Kettle Wisps sound like.
 */
#include "sound/sfx_kettle_wisps.h"

#include <stddef.h>

#include "sound/sfx_emit.h"

#define SPREAD 0.06f

void sfx_observe_kettle_wisps(Sfx *sfx, const Game *game)
{
    static const struct { uint8_t event; SoundId sound; } k_cues[] = {
        { WISP_EVENT_WHISTLE, SOUND_WISP_WHISTLE }, { WISP_EVENT_BURST, SOUND_WISP_BURST }, { WISP_EVENT_STRUCK, SOUND_WISP_HIT },
    };
    for (int i = 0; i < MAX_WISPS; i++) {
        const KettleWisp *wisp = &game->hotsprings.wisps.items[i];
        for (size_t c = 0; c < sizeof k_cues / sizeof k_cues[0]; c++) {
            if (wisp->events & k_cues[c].event) {
                sfx_emit(sfx, game, k_cues[c].sound, wisp->body.pos.x, SPREAD);
            }
        }
    }
}
