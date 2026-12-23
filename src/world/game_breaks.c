/*
 * game_breaks.[ch] - A held weapon frees and breaks what it reaches (see game_breaks.h).
 */
#include "world/game_breaks.h"

#include "core/config.h"
#include "items/shot_break.h"
#include "player/player_punch.h"
#include "world/clock_machines.h"
#include "world/debris.h"
#include "world/game_item_blow.h"

static bool armed(const Player *player)
{
    return player->has_lantern || player->has_boomerang || player_has_sword(player);
}

/* One box a weapon covers this tick; true when it did something. */
static bool reach(Game *game, Rect box)
{
    const int presents = player_break_tiles(&game->map, box, &game->debris);
    const int cracked = shot_break_cracked(&game->map, box, &game->debris);
    game->break_events |= cracked > 0 ? BREAK_EVENT_CRACKED : 0;
    const int walls = shot_break_walls(&game->map, box, &game->debris);       /* (the cracked ones are already gone: the frost) */
    game->break_events |= walls > 0 ? BREAK_EVENT_FROST : 0;
    const int freed = villagers_swirl(&game->villagers, box);
    return presents + cracked + walls + freed > 0;
}

void game_breaks_ring(Game *game, Vec2 centre, float radius)
{
    const int col_lo = (int)((centre.x - radius) / TILE_SIZE), col_hi = (int)((centre.x + radius) / TILE_SIZE);
    const int row_lo = (int)((centre.y - radius) / TILE_SIZE), row_hi = (int)((centre.y + radius) / TILE_SIZE);
    for (int row = row_lo; row <= row_hi; row++) {
        for (int col = col_lo; col <= col_hi; col++) {
            const Rect cell = { (float)(col * TILE_SIZE) + 1.0f, (float)(row * TILE_SIZE) + 1.0f, TILE_SIZE - 2.0f, TILE_SIZE - 2.0f };
            if (clock_in_ring(cell, centre, radius)) {
                (void)reach(game, cell);
            }
        }
    }
    for (int i = 0; i < MAX_VILLAGERS; i++) {                                   /* a captive the ring only grazes is freed too */
        const Villager *villager = &game->villagers.items[i];
        if (villager->active && clock_in_ring(villager_rect(villager), centre, radius)) {
            (void)villagers_swirl(&game->villagers, villager_rect(villager));
        }
    }
}

/* A thrown cane breaks on a breakable wall, and takes the wall with it. */
static void canes_in_flight(Game *game)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *cane = &game->projectiles.items[i];
        if (cane->state != PROJECTILE_FLYING || cane->kind != PROJECTILE_CANE) {
            continue;
        }
        Rect ahead = body_rect(&cane->body);
        ahead.x += cane->body.vel.x * TICK_DT;
        ahead.y += cane->body.vel.y * TICK_DT;
        const int walls = shot_break_walls(&game->map, ahead, &game->debris);
        if (walls > 0) {
            game->break_events |= BREAK_EVENT_CRACKED;
            (void)debris_burst_cane(&game->debris, (Vec2){ ahead.x + ahead.w / 2.0f, ahead.y + ahead.h / 2.0f });
            cane->state = PROJECTILE_INACTIVE;
        }
    }
}

void game_update_breaks(Game *game)
{
    Player *player = &game->player;
    Rect box;
    if (armed(player) && player_swing_rect(player, &box)) {
        (void)reach(game, box);                                 /* the swing or the cast itself, at arm's length: every weapon there is or will be */
    }
    if (player->has_boomerang && player->boomerang.flying) {
        (void)reach(game, boomerang_rect(&player->boomerang));
    }
    canes_in_flight(game);
    if (fireball_flying(&game->fireball) && villagers_swirl(&game->villagers, fireball_rect(&game->fireball)) > 0) {
        game->fireball.events |= FIREBALL_EVENT_STRUCK;
    }
    int dir = 0;
    if (game_item_blow(game, &box, &dir) && reach(game, box)) {
        game_item_landed(game);                                 /* the staff's ring, the shield's dash, the yo-yo, the reins and the fan's gust */
    }
}
