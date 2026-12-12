/*
 * sfx_attic.[ch] - The Elf Workshop's hidden loft: the hatch swinging open. (see sfx_attic.h)
 */
#include "sound/sfx_attic.h"

#include "core/config.h"
#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_attic(Sfx *sfx, const Game *game)
{
    const Attic *attic = &game->workshop.attic;
    if (attic->present && (attic->events & ATTIC_EVENT_OPEN)) {
        sfx_emit(sfx, game, SOUND_ATTIC_OPEN, (float)(attic->hatch_col * TILE_SIZE), SPREAD);
    }
}
