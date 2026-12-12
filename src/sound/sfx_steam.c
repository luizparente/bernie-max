/*
 * sfx_steam.[ch] - The workshop's steam vents (see sfx_steam.h).
 */
#include "sound/sfx_steam.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_steam(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_STEAMS; i++) {
        const Steam *steam = &game->workshop.steams.items[i];
        if (steam->events & STEAM_EVENT_HISS) {
            sfx_emit(sfx, game, SOUND_STEAM_HISS, steam->base.x, SPREAD);
            if (steam->clock) {
                sfx_emit(sfx, game, SOUND_CUCKOO, steam->base.x, SPREAD);
            }
        }
        if (steam->events & STEAM_EVENT_BURST) {
            sfx_emit(sfx, game, SOUND_STEAM_BURST, steam->base.x, SPREAD);
        }
    }
}
