/*
 * game_movers.[ch] - The moving platforms and the world (see game_movers.h).
 */
#include "world/game_movers.h"

#include <math.h>

#include "core/config.h"

/*
 * A one-way shelf has its top a few pixels over his feet and he overlaps it (he is walking from a moving platform onto it, or has just left it): he stands on the shelf. A lift is a hair
 * under the shelf it serves at the top of its travel and never exactly level: the shelf only held him when his feet were exactly level with it, so he dropped through it to the floor
 * below, and while a hair of him was in the shelf's row it was a wall to him (Player.on_steps). True when he was put on it.
 */
static bool step_onto_shelf(Game *game)
{
    Body *body = &game->player.body;
    const float feet = body->pos.y + body->size.y;
    const int row = (int)floorf(feet / (float)TILE_SIZE);                    /* the row his feet are in or stand on the top of */
    const float top = (float)(row * TILE_SIZE);
    const int first = tile_first_overlapped(body->pos.x);
    const int last = tile_last_overlapped(body->pos.x + body->size.x);
    if (feet - top > MOVER_STEP_OFF_SNAP_PX || tilemap_is_solid(&game->map, first, row - 1) || tilemap_is_solid(&game->map, last, row - 1)) {
        return false;
    }
    for (int col = first; col <= last; col++) {
        if (tile_type_is_one_way(tilemap_get(&game->map, col, row))) {
            body->pos.y = top - body->size.y;
            body->vel.y = 0.0f;
            game->player.on_ground = true;
            return true;
        }
    }
    return false;
}

void game_update_movers(Game *game)
{
    MoverField *movers = game->hotsprings.present ? &game->hotsprings.movers : &game->workshop.movers;
    Player *player = &game->player;
    Body *body = &player->body;
    movers_update(movers);
    const float prev_bottom = game->workshop.rider_bottom;
    int on = player->climbing || body->vel.y < 0.0f ? -1 : movers_landed_on(movers, body_rect(body), prev_bottom);
    if ((on >= 0 || game->workshop.riding) && !player->climbing && body->vel.y >= 0.0f && step_onto_shelf(game)) {
        on = -1;                                                  /* he is on the shelf, not on the slab */
    }
    if (on >= 0) {
        const Mover *mover = &movers->items[on];
        Body carried = *body;
        carried.vel = (Vec2){ mover->delta.x / TICK_DT, 0.0f };
        (void)physics_move(&game->map, &carried, TICK_DT);       /* along with it, as far as the walls let it */
        body->pos.x = carried.pos.x;
        body->pos.y = mover->pos.y - body->size.y;
        body->vel.y = 0.0f;
        player->on_ground = true;
        player->somersaulting = false;
        player->somersault_used = false;
    }
    game->workshop.riding = on >= 0;
    game->workshop.rider_bottom = body->pos.y + body->size.y;
}
