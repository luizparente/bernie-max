#include "game.h"

#include <math.h>
#include <string.h>

#include "config.h"
#include "levels.h"
#include "tuning.h"

/* How far below the map Bernie may fall before it counts as a death. */
#define DEATH_MARGIN_PX 64.0f

/* Snowballs this far beyond the view are still kept; further out they go. */
#define PROJECTILE_CULL_MARGIN_PX 64.0f

static float player_center_x(const Game *game)
{
    return game->player.body.pos.x + game->player.body.size.x / 2.0f;
}

/* Penguins are thrown out of whatever the camera shows. */
static void show_screen_to_penguins(Game *game)
{
    enemies_set_screen(&game->enemies, game->camera.x,
                       game->camera.x + (float)game->view_w);
}

/* Puts Bernie back at the start of the current map with a clean slate. */
static void reset_run(Game *game)
{
    player_init(&game->player, game->spawn);
    projectile_pool_clear(&game->projectiles);
    projectile_pool_clear(&game->foe_balls);
    debris_pool_clear(&game->debris);
    coins_pool_clear(&game->coins);
    game->level_ticks = 0;
    game->respawn_ticks = 0;
    game->safe_feet = game->spawn;
    game->safe_row = (int)floorf((game->spawn.y + 0.5f) / (float)TILE_SIZE);
    camera_snap(&game->camera, player_center_x(game), game->view_w,
                game->map.cols * TILE_SIZE);
    show_screen_to_penguins(game);
}

/*
 * Builds the level for game->seed and swaps it in, so a failed attempt leaves
 * the map being played untouched.
 */
static bool load_generated_level(Game *game)
{
    Level level;
    if (!level_generate(&level, &game->params, game->seed)) {
        return false;
    }
    tilemap_free(&game->map);
    game->map = level.map;
    game->canes = level.canes;
    game->boomerang_item = level.boomerang;
    game->enemies = level.enemies;
    game->trees = level.trees;
    game->snowmen = level.snowmen;
    game->spawn = level.spawn;
    game->goal_col = level.goal_col;
    game->goal_row = level.goal_row;
    game->has_goal = true;
    return true;
}

bool game_init(Game *game, int view_w, uint32_t seed, const LevelParams *params)
{
    memset(game, 0, sizeof *game);
    game->view_w = view_w;
    game->generated = true;
    game->params = *params;
    level_params_sanitize(&game->params);
    game->seed = seed;

    if (!load_generated_level(game)) {
        return false;
    }
    reset_run(game);
    return true;
}

bool game_init_test_room(Game *game, int view_w)
{
    memset(game, 0, sizeof *game);
    game->view_w = view_w;

    if (!levels_load_test_room(&game->map, &game->spawn, view_w / TILE_SIZE)) {
        return false;
    }
    /* One cane between the spawn and the low bar, for Bernie to walk behind. */
    const int pad = (game->map.cols - TEST_ROOM_COLS) / 2;
    enemies_clear(&game->enemies);          /* none: the room is for testing moves */
    canes_clear(&game->canes);
    /* The golden boomerang, a little further on, for trying out the throw. */
    boomerang_pickup_set(&game->boomerang_item,
                         (Vec2){ ((float)(pad + 9) + 0.5f) * (float)TILE_SIZE,
                                 (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                         false, 0.0f);
    (void)canes_add(&game->canes,
                    (Vec2){ ((float)(pad + 3) + 0.5f) * (float)TILE_SIZE,
                            (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                    false);
    reset_run(game);
    return true;
}

bool game_init_blank(Game *game, int view_w, TileMap *map, Vec2 spawn)
{
    if (map->tiles == NULL) {
        return false;
    }
    memset(game, 0, sizeof *game);
    game->view_w = view_w;
    game->map = *map;
    map->tiles = NULL;
    map->cols = 0;
    map->rows = 0;
    game->spawn = spawn;
    enemies_clear(&game->enemies);
    canes_clear(&game->canes);
    snowmen_clear(&game->snowmen);
    trees_clear(&game->trees);
    reset_run(game);
    return true;
}

void game_free(Game *game)
{
    tilemap_free(&game->map);
}

float game_goal_x(const Game *game)
{
    return ((float)game->goal_col + 0.5f) * (float)TILE_SIZE;
}

bool game_player_down(const Game *game)
{
    return game->respawn_ticks > 0;
}

int game_respawn_seconds(const Game *game)
{
    return (game->respawn_ticks + TICKS_PER_SECOND - 1) / TICKS_PER_SECOND;
}

/* ---- Falling into a pit and coming back --------------------------------- */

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
            if (tilemap_is_solid(map, col, r)) {
                return false;
            }
        }
    }
    return true;
}

/* The first solid row going down the column of x, or -1 (a pit all the way). */
static int first_solid_row(const TileMap *map, float x)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_is_solid(map, col_of(x), row)) {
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

/* Remembers where he stands while that is firm ground all under his feet. */
static void note_safe_ground(Game *game)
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
    return true;
}

/*
 * He has lost the boomerang in the fall: it stands again where it was taken
 * from (the item keeps its place when it is taken). If a cane has been stuck
 * there since (swapped for it), the boomerang goes on the nearest free stone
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

static void begin_fall(Game *game)
{
    game->deaths++;
    if (game->player.has_boomerang) {
        return_boomerang(game);
    }
    game->respawn_feet = find_landing(game);
    game->respawn_ticks = RESPAWN_COUNTDOWN_SECONDS * TICKS_PER_SECOND;
    player_respawn(&game->player, (Vec2){ game->respawn_feet.x, -4.0f });
}

static void handle_goal(Game *game)
{
    const uint32_t current = game->seed;

    game->levels_completed++;
    game->seed = level_next_seed(current);
    if (!load_generated_level(game)) {
        game->seed = current;               /* replay this level instead */
        (void)load_generated_level(game);
    }
    reset_run(game);
}

/* Snowballs and thrown canes that reach a penguin throw it out of the screen. */
static void strike_penguins_with_projectiles(Game *game)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &game->enemies.items[i];
        int dir;
        if (enemy_can_be_struck(enemy) &&
            projectile_strike(&game->projectiles, enemy_rect(enemy),
                              &game->debris, &dir)) {
            enemies_throw(&game->enemies, i, dir);
        }
    }
}

/* A snowman's ball the boomerang meets bursts on it. */
static void burst_snowballs_with_boomerang(Game *game)
{
    if (!game->player.boomerang.flying) {
        return;
    }
    int dir;
    while (projectile_strike(&game->foe_balls,
                             boomerang_rect(&game->player.boomerang),
                             &game->debris, &dir)) {
    }
}

/* A walking penguin that touches Bernie shoves him away from it. */
static void shove_player_from_penguins(Game *game)
{
    const int hit = enemies_touching(&game->enemies, body_rect(&game->player.body));
    if (hit < 0) {
        return;
    }
    const Enemy *enemy = &game->enemies.items[hit];
    const float away = player_center_x(game) -
                       (enemy->body.pos.x + enemy->body.size.x / 2.0f);
    (void)player_bump(&game->player,
                      away < 0.0f ? -1 : (away > 0.0f ? 1 : -(int)enemy->facing));
}

/* A snowman's ball that reaches Bernie bursts on him and knocks him back. */
static void hit_player_with_snowballs(Game *game)
{
    int dir;
    if (projectile_strike(&game->foe_balls, body_rect(&game->player.body),
                          &game->debris, &dir)) {
        (void)player_bump(&game->player, dir);
    }
}

/* Every present that broke this tick throws out its coins. */
static void drop_coins_from_presents(Game *game)
{
    Vec2 broken[DEBRIS_PRESENT_LOG];
    const int count = debris_take_present_breaks(&game->debris, broken,
                                                 DEBRIS_PRESENT_LOG);
    for (int i = 0; i < count; i++) {
        (void)coins_burst(&game->coins, broken[i]);
    }
}

void game_update(Game *game, const Input *input)
{
    const bool down = game_player_down(game);
    show_screen_to_penguins(game);
    if (!down) {
        player_update(&game->player, input, &game->map, &game->canes,
                      &game->boomerang_item, &game->enemies, &game->projectiles,
                      &game->debris);
        player_update_boomerang(&game->player, &game->map, &game->enemies,
                                &game->debris);
        note_safe_ground(game);
    }
    const Body *body = &game->player.body;
    /* While he is down the others look at the place where he will land. */
    const Vec2 feet = down ? game->respawn_feet
                           : (Vec2){ player_center_x(game), body->pos.y + body->size.y };
    const Vec2 middle = down ? (Vec2){ feet.x, feet.y - body->size.y / 2.0f }
                             : (Vec2){ feet.x, body->pos.y + body->size.y / 2.0f };
    enemies_update(&game->enemies, &game->map, feet);
    snowmen_update(&game->snowmen, &game->map, &game->foe_balls, middle,
                   body->size, body->vel, (float)game->view_w);
    projectile_pool_update(&game->projectiles, &game->map, &game->debris);
    projectile_pool_update(&game->foe_balls, &game->map, &game->debris);
    (void)projectile_clash(&game->projectiles, &game->foe_balls, &game->debris);
    if (!down) {
        burst_snowballs_with_boomerang(game);
        hit_player_with_snowballs(game);
    }
    strike_penguins_with_projectiles(game);
    if (!down) {
        shove_player_from_penguins(game);
    }
    debris_pool_update(&game->debris);
    drop_coins_from_presents(game);
    coins_pool_update(&game->coins, &game->map);
    if (!down) {
        game->money += COIN_VALUE *
                       coins_collect(&game->coins, body_rect(&game->player.body));
    }
    game->level_ticks++;

    camera_follow(&game->camera, feet.x, game->view_w,
                  game->map.cols * TILE_SIZE);
    projectile_pool_cull(&game->projectiles,
                         game->camera.x - PROJECTILE_CULL_MARGIN_PX,
                         game->camera.x + (float)game->view_w +
                             PROJECTILE_CULL_MARGIN_PX);
    projectile_pool_cull(&game->foe_balls,
                         game->camera.x - PROJECTILE_CULL_MARGIN_PX,
                         game->camera.x + (float)game->view_w +
                             PROJECTILE_CULL_MARGIN_PX);

    if (down) {
        game->respawn_ticks--;      /* at zero he is let go, and falls in */
    } else if (game->player.body.pos.y >
               tilemap_pixel_height(&game->map) + DEATH_MARGIN_PX) {
        begin_fall(game);
    } else if (game->has_goal && player_center_x(game) >= game_goal_x(game)) {
        handle_goal(game);
    }
}
