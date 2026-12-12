/*
 * sfx_cogs.[ch] - The Elf Workshop's wall gears: the clack of a tooth. (see sfx_cogs.h)
 */
#include "sound/sfx_cogs.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_cogs(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_COGS; i++) {
        const Cog *cog = &game->workshop.cogs.items[i];
        if (cog->events & COG_EVENT_TOOTH) {
            sfx_emit(sfx, game, SOUND_COG_CLACK, cog->centre.x, SPREAD);
        }
    }
}
