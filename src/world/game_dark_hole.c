/*
 * game_dark_hole.c - See game_dark_hole.h.
 */
#include "world/game_dark_hole.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "world/game_stage_clear.h"

#define BERNIE_STANDS_PX 52.0f      /* from the hole's left edge to each one's middle when it gives */
#define CLAIRE_STANDS_PX 26.0f

bool game_ends_in_dark_hole(const Game *game)
{
    return game->single_stage && game->params.theme == LEVEL_THEME_HALLS && game->has_goal;
}

float game_dark_hole_time(const Game *game)
{
    if (!game_ends_in_dark_hole(game) || !game_stage_cleared(game)) {
        return -1.0f;
    }
    return (float)(game->clear_ticks - 1) * TICK_DT;
}

void game_dark_hole_span(const Game *game, float *x, float *w)
{
    *x = (float)((game->goal_col + 1) * TILE_SIZE);
    *w = (float)(DARK_HOLE_COLS * TILE_SIZE);
}

static bool reaches(const Game *game, float at)
{
    const float now = game_dark_hole_time(game);
    return now >= at && now - TICK_DT < at;
}

bool game_dark_hole_just_cracked(const Game *game)
{
    return reaches(game, DARK_HOLE_CRACK_TIME);
}

bool game_dark_hole_just_broke(const Game *game)
{
    return reaches(game, DARK_HOLE_BREAK_TIME);
}

/* One of the two: walking to his or her spot, then dropping with the floor. */
static void take(Game *game, Player *who, Vec2 from, float spot_x, float t)
{
    const float floor_y = (float)(game->goal_row * TILE_SIZE);
    const float to_x = spot_x - who->body.size.x / 2.0f;
    const float walk = clampf(t / DARK_HOLE_GATHER_TIME, 0.0f, 1.0f);
    const float x = from.x + (to_x - from.x) * walk;
    float y = minf(from.y + 0.5f * GRAVITY * t * t, floor_y - who->body.size.y);     /* one still in the air lands first */
    const bool walking = walk < 1.0f;
    who->facing = x < who->body.pos.x ? FACING_LEFT : FACING_RIGHT;
    who->walk_distance += walking ? (x > who->body.pos.x ? x - who->body.pos.x : who->body.pos.x - x) : 0.0f;
    who->body.vel = (Vec2){ walking ? (to_x - from.x) / DARK_HOLE_GATHER_TIME : 0.0f, 0.0f };
    who->on_ground = true;
    if (t >= DARK_HOLE_BREAK_TIME) {
        const float fall = t - DARK_HOLE_BREAK_TIME;
        y = floor_y - who->body.size.y + 0.5f * DARK_HOLE_GRAVITY * fall * fall;
        who->body.vel.y = DARK_HOLE_GRAVITY * fall;
        who->on_ground = false;
    }
    who->body.pos = (Vec2){ x, y };
}

void game_update_dark_hole(Game *game)
{
    const float t = game_dark_hole_time(game);
    if (t < 0.0f) {
        return;
    }
    float left, width;
    game_dark_hole_span(game, &left, &width);
    if (game_dark_hole_just_broke(game)) {
        for (int col = (int)left / TILE_SIZE; col < (int)(left + width) / TILE_SIZE; col++) {
            for (int row = game->goal_row; row < game->map.rows; row++) {
                tilemap_set(&game->map, col, row, TILE_EMPTY);
            }
        }
    }
    take(game, &game->player, game->clear_pos, left + BERNIE_STANDS_PX, t);
    if (game->claire.present) {
        take(game, &game->claire.player, game->clear_claire_pos, left + CLAIRE_STANDS_PX, t);
    }
}
