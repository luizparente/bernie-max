/*
 * sfx_warps.[ch] - The Elf Workshop's toy-chute warps: the whoomp down a pipe and the pop out of the other. (see sfx_warps.h)
 */
#include "sound/sfx_warps.h"

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_warps(Sfx *sfx, const Game *game)
{
    if (game->pass.present || game->clocktower.present || game->halls.present) {
        return;                                 /* (the pass's snowbank tunnels sound in sfx_pass.c, the tower's mail tubes in sfx_clock_works.c, the halls' mirrors in sfx_halls.c) */
    }
    for (int i = 0; i < MAX_WARPS; i++) {
        const Warp *warp = &game->workshop.warps.items[i];
        if (warp->events & WARP_EVENT_ENTER) {
            sfx_emit(sfx, game, SOUND_WARP_ENTER, warp->in.x, SPREAD);
        }
        if (warp->events & WARP_EVENT_EXIT) {
            sfx_emit(sfx, game, SOUND_WARP_EXIT, warp->out.x, SPREAD);
        }
    }
}
