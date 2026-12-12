/*
 * sfx_tinsel.[ch] - The Elf Workshop's tangled tinsel: the shiver of foil as he brushes it. (see sfx_tinsel.h)
 */
#include "sound/sfx_tinsel.h"

#include "core/config.h"
#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_tinsel(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_TINSELS; i++) {
        const Tinsel *tinsel = &game->workshop.tinsels.items[i];
        if (tinsel->events & TINSEL_EVENT_TANGLE) {
            sfx_emit(sfx, game, SOUND_TINSEL_JINGLE, (float)(tinsel->first_col * TILE_SIZE) + (float)(tinsel->cols * TILE_SIZE) / 2.0f, SPREAD);
        }
    }
}
