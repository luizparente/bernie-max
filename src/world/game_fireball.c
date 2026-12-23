/*
 * game_fireball.[ch] - The Fire Lantern's fireball and the world.
 */
#include "world/game_fireball.h"

#include "items/sunbeam.h"

/* The Sunlight Hand Mirror's beam glances off the floating crystals too (the moving platforms), which the map does not hold. */
static void fly_the_sunbeam(Game *game)
{
    Rect crystals[MAX_MOVERS];
    int count = 0;
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &game->workshop.movers.items[i];
        if (mover->active) {
            crystals[count++] = mover_rect(mover);
        }
    }
    game->fireball.events = 0;
    sunbeam_fly(&game->fireball, &game->map, &game->debris, crystals, count, game->camera.x, game->camera.x + (float)game->view_w);
}

void game_update_fireball(Game *game)
{
    if (sunbeam_is(game->fireball.kind) && game->fireball.state == FIREBALL_FLYING && !game->fireball.fresh) {
        fly_the_sunbeam(game);
        return;
    }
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
