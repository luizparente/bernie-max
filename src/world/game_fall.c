/*
 * game_fall.[ch] - Falling into a pit: the safe ground, the landing spot and
 *   putting back what he held.
 */
#include "world/game_fall.h"
#include "world/game_lanterns.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "world/carry.h"
#include "world/game_lava.h"
#include "world/game_player.h"

static int col_of(float x)
{
    return (int)floorf(x / (float)TILE_SIZE);
}

/*
 * Is there flat ground at `row` under the span [left, right], with the whole
 * column above it open (nothing to land on first, nothing to hit his head on)?
 */
static bool open_ground(const TileMap *map, float left, float right, int row)
{
    if (left < 0.0f || right >= (float)(map->cols * TILE_SIZE)) {
        return false;
    }
    for (int col = col_of(left); col <= col_of(right); col++) {
        if (!tilemap_is_solid(map, col, row)) {
            return false;
        }
        for (int r = 0; r < row; r++) {
            if (tilemap_is_solid(map, col, r) && tilemap_get(map, col, r) != TILE_ROCK) {
                return false;       /* (the cave's roof is over everything: it is not in his way) */
            }
        }
    }
    return true;
}

/* The first solid row going down the column of x, or -1 (a pit all the way). */
static int first_solid_row(const TileMap *map, float x)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_is_solid(map, col_of(x), row) && tilemap_get(map, col_of(x), row) != TILE_ROCK) {
            return row;
        }
    }
    return -1;
}

/*
 * Where he comes down: the spot nearest to where he last stood (outward in
 * steps, either side) with firm ground, wider than he is by an edge margin on
 * both sides and open all the way up to the top of the screen. The ground
 * he stood on is wanted first (not a platform over his head); failing that,
 * any ground; failing that, the start of the level.
 */
static Vec2 find_landing(const Game *game)
{
    const float half = PLAYER_WIDTH / 2.0f + RESPAWN_EDGE_MARGIN_PX;

    for (int any_row = 0; any_row < 2; any_row++) {
        for (float d = 0.0f; d <= RESPAWN_SEARCH_PX; d += 2.0f) {
            for (int side = 0; side < 2; side++) {
                if (d == 0.0f && side == 1) {
                    continue;
                }
                const float x = game->safe_feet.x + (side == 0 ? d : -d);
                const int row = any_row ? first_solid_row(&game->map, x)
                                        : game->safe_row;
                if (row >= 0 &&
                    open_ground(&game->map, x - half, x + half - 0.01f, row)) {
                    return (Vec2){ x, (float)(row * TILE_SIZE) };
                }
            }
        }
    }
    return game->spawn;
}

void game_note_safe_ground(Game *game)
{
    const Player *player = &game->player;
    if (!player->on_ground || player->climbing) {
        return;
    }
    const Body *body = &player->body;
    const float feet = body->pos.y + body->size.y;
    const int row = (int)floorf((feet + 0.5f) / (float)TILE_SIZE);
    if (tilemap_is_solid(&game->map, col_of(body->pos.x + 1.0f), row) &&
        tilemap_is_solid(&game->map, col_of(body->pos.x + body->size.x - 1.0f), row)) {
        game->safe_feet = (Vec2){ body->pos.x + body->size.x / 2.0f, feet };
        game->safe_row = row;
    }
}

/*
 * He has fallen out of the world. The level stays as it is; he waits out the
 * countdown out of sight, parked above the screen where he will land.
 */
/* Is there room for the boomerang to stand with its foot at `x`, on the line of `base`? */
static bool boomerang_spot_is_free(const Game *game, float x, float y)
{
    const TileMap *map = &game->map;
    const int row = (int)floorf(y / (float)TILE_SIZE + 0.5f);
    const int col = col_of(x);
    if (col < 0 || col >= map->cols || !tilemap_is_solid(map, col, row) ||
        tilemap_is_solid(map, col, row - 1) || tilemap_is_solid(map, col, row - 2)) {
        return false;
    }
    for (int i = 0; i < MAX_CANES; i++) {
        const Cane *cane = &game->canes.items[i];
        if (cane->active && fabsf(cane->base.x - x) < (float)TILE_SIZE * 0.75f &&
            fabsf(cane->base.y - y) < 4.0f) {
            return false;
        }
    }
    const Vec2 others[3] = { game->boomerang_item.base, game->lantern_item.base, game->lost_item.base };      /* nor on top of the other pickups */
    const bool standing[3] = { game->boomerang_item.active, game->lantern_item.active, game->lost_item.active };
    for (int i = 0; i < 3; i++) {
        if (standing[i] && fabsf(others[i].x - x) < (float)TILE_SIZE * 0.75f && fabsf(others[i].y - y) < 4.0f) {
            return false;
        }
    }
    return true;
}

/*
 * The boomerang's home, for when no bank is in reach of the pit: where it was taken
 * from (the item keeps its place when it is taken). If a cane has been stuck
 * there since (swapped for it), it goes on the nearest free stone
 * beside the spot, on the same line.
 */
static void return_boomerang(Game *game)
{
    BoomerangPickup *item = &game->boomerang_item;
    const Vec2 home = item->base;
    for (int step = 0; step <= 4; step++) {
        for (int side = 0; side < 2; side++) {
            if (step == 0 && side == 1) {
                continue;
            }
            const float x = home.x + (float)((side == 0 ? step : -step) * TILE_SIZE);
            if (boomerang_spot_is_free(game, x, home.y)) {
                boomerang_pickup_set(item, (Vec2){ x, home.y }, item->flipped,
                                     item->tilt);
                return;
            }
        }
    }
    boomerang_pickup_set(item, home, item->flipped, item->tilt);   /* no room: as it was */
}

/*
 * The same for the Fire Lantern: back where it was taken, or on the nearest free floor beside. One he brought from another stage was taken nowhere here: it goes beside the stage's own, or to
 * the level's start where the stage has none.
 */
static void return_lantern(Game *game, FireLanternPickup *item)
{
    const Vec2 own = game->lantern_item.base.y > 0.0f ? game->lantern_item.base : game->spawn;
    const Vec2 home = item->base.y > 0.0f ? item->base : own;
    for (int step = 0; step <= 4; step++) {
        for (int side = 0; side < 2; side++) {
            if (step == 0 && side == 1) {
                continue;
            }
            const float x = home.x + (float)((side == 0 ? step : -step) * TILE_SIZE);
            if (boomerang_spot_is_free(game, x, home.y)) {
                fire_lantern_pickup_set(item, (Vec2){ x, home.y });
                return;
            }
        }
    }
    fire_lantern_pickup_set(item, home);   /* no room: as it was */
}

/* The first row of real ground or lake ice (not a brick, a present or a terrace over it) going down the column `col`, or -1 (a pit all the way). */
static int ground_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType tile = tilemap_get(map, col, row);
        if (tile == TILE_GROUND || tile == TILE_ICE) {
            return row;
        }
    }
    return -1;
}

/*
 * The nearest bank to world x (outward in columns, either side, at most ITEM_PIT_REACH_COLS): floor with room for a pickup to stand on,
 * never a stone standing in a lake. False when nothing is in reach.
 */
static bool bank_spot_near(const Game *game, float x, Vec2 *spot)
{
    const int from = col_of(x);
    for (int step = 0; step <= ITEM_PIT_REACH_COLS; step++) {
        for (int side = 0; side < 2; side++) {
            if (step == 0 && side == 1) {
                continue;
            }
            const int col = from + (side == 0 ? step : -step);
            const float at = ((float)col + 0.5f) * (float)TILE_SIZE;
            const int row = ground_row(&game->map, col);
            if (!lava_in_column(&game->map, col) &&
                boomerang_spot_is_free(game, at, (float)(row * TILE_SIZE))) {
                *spot = (Vec2){ at, (float)(row * TILE_SIZE) };
                return true;
            }
        }
    }
    return false;
}

/*
 * What he held when he fell goes back on the nearest floor to where he fell (2026-12-10, the user: the rule for EVERY item): the
 * Fire Lantern, the golden boomerang, and a cane (the Icy Sword with its never-wearing wear, a candy cane with the hits it had). Nothing in reach: the
 * lantern and boomerang where they were taken from, a cane at the level's start.
 */
static void put_back_what_he_held(Game *game, float x)
{
    const Carry held = carry_of(game);
    Vec2 spot;
    const bool found = bank_spot_near(game, x, &spot);
    if (held.has_lantern) {
        FireLanternPickup *item = game_lantern_free(game);       /* never the place of the stage's own while that still lies there */
        item->cannon = held.lantern_is_cannon;      /* the one he lost is the one that stands again */
        item->yoyo = held.lantern_is_yoyo;
        item->bell = held.lantern_is_bell;
        item->bow = held.lantern_is_bow;
        item->torch = held.lantern_is_torch;
        item->harpoon = held.lantern_is_harpoon;
        item->shield = held.lantern_is_shield;
        item->reins = held.lantern_is_reins;
        item->watch = held.lantern_is_watch;
        item->fan = held.lantern_is_fan;
        item->mirror = held.lantern_is_mirror;
        if (found) {
            fire_lantern_pickup_set(item, spot);
        } else {
            return_lantern(game, item);
        }
    }
    if (held.has_boomerang) {
        if (found) {
            BoomerangPickup *item = &game->boomerang_item;
            boomerang_pickup_set(item, spot, item->flipped, item->tilt);
        } else {
            return_boomerang(game);
        }
    }
    if (held.sword_hits > 0) {
        (void)canes_plant(&game->canes, found ? spot : game->spawn, game->player.facing == FACING_LEFT, 0.0f, held.sword_hits, -1);
    }
}

static void begin_fall(Game *game, float x)
{
    game->clocktower.stop_left = minf(game->clocktower.stop_left, TICK_DT);        /* a fall lets time run again: nothing is left standing where he cannot see it */
    game->deaths++;
    fireball_clear(&game->fireball);
    put_back_what_he_held(game, x);
    game->respawn_feet = find_landing(game);
    game->respawn_ticks = RESPAWN_COUNTDOWN_SECONDS * TICKS_PER_SECOND;
    player_respawn(&game->player, (Vec2){ game->respawn_feet.x, -4.0f });
}

void game_begin_fall(Game *game)
{
    begin_fall(game, game_player_center_x(game));
}

void game_begin_lava_fall(Game *game, float x)
{
    begin_fall(game, x);
}
