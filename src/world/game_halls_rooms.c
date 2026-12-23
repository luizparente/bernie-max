/*
 * game_halls_rooms.[ch] - See game_halls_rooms.h.
 */
#include "world/game_halls_rooms.h"

#include <stddef.h>

#include "world/game_warps.h"

void game_update_halls_rooms(Game *game)
{
    Halls *halls = &game->halls;
    if (game->villagers.rewarded && !halls->loft_open && halls->loft_in.x > 0.0f) {
        halls->loft_open = true;
        HallsProp *frame = halls_props_add(&halls->props, QPROP_WARP_FRAME, halls->loft_in.x, halls->loft_in.y);
        if (frame != NULL) {
            (void)warps_add(&game->workshop.warps, halls->loft_in, halls->loft_out, true);
            halls_event(halls, HEV_LOFT, halls->loft_in);
        }
    }
    game_update_warps(game);
    for (int i = 0; i < MAX_WARPS; i++) {
        const Warp *warp = &game->workshop.warps.items[i];
        if (warp->events & WARP_EVENT_ENTER) {
            halls_event(halls, HEV_WARP, warp->in);
        }
        if (warp->events & WARP_EVENT_EXIT) {
            halls_event(halls, HEV_WARP, warp->out);
        }
    }
}
