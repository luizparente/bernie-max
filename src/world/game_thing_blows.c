/*
 * game_thing_blows.c - See game_thing_blows.h.
 */
#include "world/game_thing_blows.h"

#include <math.h>

#include "core/config.h"
#include "player/player_punch.h"
#include "world/clock_machines.h"
#include "world/game_player.h"
#include "world/game_recoil.h"

/* A thing may be solid, and then a shot breaks against it before it is ever inside it: it is struck as the shot arrives. */
static Rect arriving(const Projectile *shot)
{
    Rect area = body_rect(&shot->body);
    const float ahead = fabsf(shot->body.vel.x) * TICK_DT * 2.0f;
    area.x -= shot->body.vel.x < 0.0f ? ahead : 0.0f;
    area.w += ahead;
    return area;
}

void game_strike_machines(Game *game, BlowStrike strike, void *field)
{
    game_apply_blows(game, strike, field);
    Rect blade;
    if (player_sword_is_icy(&game->player) && player_fist_rect(&game->player, &blade) && strike(field, blade, (int)game->player.facing) > 0) {
        game_recoil_from_blow(game);
    }
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *shot = &game->projectiles.items[i];
        if (shot->state == PROJECTILE_FLYING && strike(field, arriving(shot), shot->body.vel.x < 0.0f ? -1 : 1) > 0) {
            (void)projectile_spend(&game->projectiles, i, &game->debris);
        }
    }
}

void game_strike_things(Game *game, BlowStrike strike, void *field)
{
    game_strike_machines(game, strike, field);
    if (game->player.watch_pulse == 0) {
        return;                                                 /* (the ring opens this tick; game_update_watch takes it up at the tick's end) */
    }
    const float radius = game->player.watch_pulse > 1 ? WATCH_RADIUS_WIDE_PX : WATCH_RADIUS_PX;
    const Vec2 centre = { game_player_center_x(game), game_player_center_y(game) };
    const int col_lo = (int)((centre.x - radius) / TILE_SIZE), col_hi = (int)((centre.x + radius) / TILE_SIZE);
    const int row_lo = (int)((centre.y - radius) / TILE_SIZE), row_hi = (int)((centre.y + radius) / TILE_SIZE);
    for (int row = row_lo; row <= row_hi; row++) {
        for (int col = col_lo; col <= col_hi; col++) {
            const Rect cell = { (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE };
            if (clock_in_ring(cell, centre, radius)) {
                (void)strike(field, cell, (float)cell.x < centre.x ? -1 : 1);
            }
        }
    }
}
