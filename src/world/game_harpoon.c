/*
 * game_harpoon.[ch] - The Narwhal Harpoon and the world (see game_harpoon.h).
 */
#include "world/game_harpoon.h"

#include "items/harpoon.h"

static bool is_harpoon(const Fireball *fireball)
{
    return fireball->kind == FIREBALL_HARPOON || fireball->kind == FIREBALL_HARPOON_LONG;
}

void game_update_harpoon(Game *game)
{
    Fireball *fireball = &game->fireball;
    harpoon_steps_update(&game->harpoon_steps, &game->map);
    if (!is_harpoon(fireball)) {
        return;
    }
    if (fireball->state == FIREBALL_STUCK) {
        int col = 0;
        int row = 0;
        harpoon_step_cell(fireball, &col, &row);
        const int dir = fireball->dir;
        const uint16_t events = fireball->events;
        (void)harpoon_steps_add(&game->harpoon_steps, &game->map, col, row, dir);
        fireball_clear(fireball);
        fireball->events = events;                          /* (the rule that made it stuck guaranteed the cell was empty) */
    }
}
