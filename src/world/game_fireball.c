/*
 * game_fireball.[ch] - The Fire Lantern's fireball and the world.
 */
#include "world/game_fireball.h"

void game_update_fireball(Game *game)
{
    fireball_update(&game->fireball, &game->map, &game->debris, game->camera.x,
                    game->camera.x + (float)game->view_w);
}

void game_strike_penguins_with_fireball(Game *game)
{
    if (!fireball_flying(&game->fireball)) {
        return;
    }
    const Rect box = fireball_rect(&game->fireball);
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &game->penguins.items[i];
        if (penguin_can_be_struck(penguin) && rect_overlaps(box, penguin_rect(penguin))) {
            penguins_throw(&game->penguins, i, game->fireball.dir);
            game->fireball.events |= FIREBALL_EVENT_STRUCK;
        }
    }
}
