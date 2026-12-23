/*
 * sfx_steam_macaques.[ch] - What the Hot Springs' Steam Macaques sound like.
 */
#include "sound/sfx_steam_macaques.h"

#include <stddef.h>

#include "sound/sfx_emit.h"

#define SPREAD 0.12f

void sfx_observe_steam_macaques(Sfx *sfx, const Game *game)
{
    static const struct { uint8_t event; SoundId sound; } k_cues[] = {
        { MACAQUE_EVENT_STEP, SOUND_MACAQUE_STEP }, { MACAQUE_EVENT_HOP, SOUND_MACAQUE_HOP }, { MACAQUE_EVENT_LAND, SOUND_MACAQUE_LAND },
        { MACAQUE_EVENT_ADJUST, SOUND_MACAQUE_ADJUST }, { MACAQUE_EVENT_STRUCK, SOUND_MACAQUE_HIT },
    };
    for (int i = 0; i < MAX_MACAQUES; i++) {
        const SteamMacaque *macaque = &game->hotsprings.macaques.items[i];
        for (size_t c = 0; c < sizeof k_cues / sizeof k_cues[0]; c++) {
            if (macaque->events & k_cues[c].event) {
                sfx_emit(sfx, game, k_cues[c].sound, macaque->body.pos.x, SPREAD);
            }
        }
    }
}
