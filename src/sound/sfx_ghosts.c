/*
 * sfx_ghosts.[ch] - The cemetery's ghosts: the moan that warns, the rush, the blow that pops one.
 */
#include "sound/sfx_ghosts.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.08f

void sfx_observe_ghosts(Sfx *sfx, const Game *game)
{
    for (int i = 0; i < MAX_GHOSTS; i++) {
        const Ghost *g = &game->finale.ghosts.items[i];
        const float x = g->body.pos.x + g->body.size.x / 2.0f;
        if ((g->events & GHOST_EVENT_MOAN) != 0) {
            sfx_emit(sfx, game, SOUND_GHOST_MOAN, x, SPREAD);
        }
        if ((g->events & GHOST_EVENT_LUNGE) != 0) {
            sfx_emit(sfx, game, SOUND_GHOST_LUNGE, x, SPREAD);
        }
        if ((g->events & GHOST_EVENT_STRUCK) != 0) {
            sfx_emit(sfx, game, SOUND_GHOST_HIT, x, SPREAD);
        }
    }
}
