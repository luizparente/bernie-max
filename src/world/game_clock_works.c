/*
 * game_clock_works.[ch] - See game_clock_works.h.
 */
#include "world/game_clock_works.h"

#include "world/game_player.h"
#include "world/game_thing_blows.h"
#include "world/game_watch.h"

void game_update_clock_machines(Game *game)
{
    if (game->clocktower.present) {
        clock_machines_update(&game->clocktower.machines, &game->workshop.movers, game->clocktower.pulse_at, game_watch_stop_radius(game));
    }
}

/* A lever, a key or a brass panel in `area`. How many answered. */
static int work(void *field, Rect area, int dir)
{
    (void)dir;
    Clocktower *tower = field;
    return clock_switches_strike(&tower->switches, &tower->machines, &tower->props, area) + clock_panels_strike(&tower->panels, area);
}

void game_update_clock_works(Game *game)
{
    Clocktower *tower = &game->clocktower;
    tower->events &= (uint8_t)~CLOCK_EVENT_CLANK;
    clock_switches_update(&tower->switches);
    clock_panels_update(&tower->panels, &game->map, villagers_all_freed(&game->villagers));
    game_strike_things(game, work, tower);
}

void game_shove_player_from_clock_works(Game *game)
{
    const Rect him = body_rect(&game->player.body);
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        const ClockMachine *machine = &game->clocktower.machines.items[i];
        if (machine->active && clock_machine_hurts(machine, him)) {
            if (player_bump(&game->player, game_player_center_x(game) < machine->x ? -1 : 1)) {
                game->clocktower.events |= CLOCK_EVENT_CLANK;
            }
            return;
        }
    }
}
