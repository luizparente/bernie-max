/*
 * game_clocktower.[ch] - The Clocktower as a whole (see game_clocktower.h).
 */
#include "world/game_clocktower.h"

#include "core/config.h"
#include "world/game_clock_works.h"
#include "world/game_cog_beetles.h"
#include "world/game_cuckoos.h"
#include "world/game_gargoyles.h"
#include "world/game_stage_clear.h"
#include "world/game_warps.h"

#define TOLLS 3

/* The bell has been reached: the jammed gear snaps free and the whole tower starts again, and the great bell tolls midnight. */
static void midnight(Game *game)
{
    Clocktower *tower = &game->clocktower;
    tower->events &= (uint8_t)~(CLOCK_EVENT_TOLL | CLOCK_EVENT_SNAP);
    if (!game_stage_cleared(game)) {
        return;
    }
    if (tower->finale <= 0.0f) {
        tower->events |= CLOCK_EVENT_SNAP;
        for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
            tower->machines.items[i].halted = false;
        }
        for (int i = 0; i < MAX_CLOCK_PROPS; i++) {
            ClockProp *prop = &tower->props.items[i];
            prop->state = prop->active && prop->kind == CPROP_BELL ? 1 : prop->state;
        }
    }
    tower->finale += TICK_DT;
    if (tower->tolls < TOLLS && tower->finale >= (float)tower->tolls * CLOCK_TOLL_EVERY) {
        tower->tolls++;
        tower->events |= CLOCK_EVENT_TOLL;
    }
}

void game_update_clocktower(Game *game)
{
    if (!game->clocktower.present) {
        return;
    }
    game_update_clock_works(game);
    game_update_cog_beetles(game);
    game_update_cuckoos(game);
    game_update_gargoyles(game);
    game_update_warps(game);                    /* the pneumatic mail tubes */
    midnight(game);
}

void game_shove_player_from_clocktower(Game *game)
{
    if (!game->clocktower.present) {
        return;
    }
    game_shove_player_from_clock_works(game);
    game_shove_player_from_cog_beetles(game);
    game_shove_player_from_cuckoos(game);
    game_shove_player_from_gargoyles(game);
}
