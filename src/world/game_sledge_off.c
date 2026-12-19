/*
 * game_sledge_off.[ch] - They ride off on the wreck's sledge (see game_sledge_off.h).
 */
#include "world/game_sledge_off.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "world/game_stage_clear.h"

#define BERNIE_SEAT_DX   3.0f           /* where each sits, from the sledge's middle: the hips of render/draw_sledge.c... */
#define CLAIRE_SEAT_DX (-11.0f)
#define SEAT_UP_PX       6.0f           /* ...and how high above its runners */

static float mix(float a, float b, float share)
{
    return a + (b - a) * share;
}

/* Seconds since the finish (the finish tick itself is 0). */
static float seconds_since_finish(const Game *game)
{
    return (float)(game->clear_ticks - 1) * TICK_DT;
}

/* Seconds the sledge has been running (0 until the shove). */
static float seconds_running(const Game *game)
{
    return fmaxf(seconds_since_finish(game) - SLEDGE_OFF_BOARD_SECONDS - SLEDGE_OFF_SHOVE_SECONDS, 0.0f);
}

bool game_leaves_by_sledge(const Game *game)
{
    return game != NULL && game->single_stage && game->has_goal && !game->indoors && game->params.theme == LEVEL_THEME_WRECK;
}

bool game_sledge_departing(const Game *game)
{
    return game_leaves_by_sledge(game) && game_stage_cleared(game);
}

bool game_sledge_off_aboard(const Game *game)
{
    return game_sledge_departing(game) && seconds_since_finish(game) >= SLEDGE_OFF_BOARD_SECONDS;
}

/* True on the one tick whose seconds since the finish reach `at`. */
static bool reaches(const Game *game, float at)
{
    const float now = seconds_since_finish(game);
    return game_sledge_departing(game) && now >= at && now - TICK_DT < at;
}

bool game_sledge_off_just_landed(const Game *game)
{
    return reaches(game, SLEDGE_OFF_BOARD_SECONDS);
}

bool game_sledge_off_just_shoved(const Game *game)
{
    return reaches(game, SLEDGE_OFF_BOARD_SECONDS + SLEDGE_OFF_SHOVE_SECONDS);
}

float game_sledge_off_speed(const Game *game)
{
    return game_sledge_departing(game) ? SLEDGE_OFF_ACCEL * seconds_running(game) : 0.0f;
}

Vec2 game_sledge_off_pos(const Game *game)
{
    const float run = game_sledge_departing(game) ? seconds_running(game) : 0.0f;
    return (Vec2){ game_goal_x(game) + SLEDGE_OFF_PARKED_PX + 0.5f * SLEDGE_OFF_ACCEL * run * run, (float)(game->goal_row * TILE_SIZE) - 1.0f };
}

/* A hop from `from` (a body's top left) to the seat `dx` from the sledge's middle: `share` (0..1) of the way, on an arc over the straight line. */
static Vec2 hop_body(const Game *game, Vec2 from, const Body *body, float dx, float share)
{
    const Vec2 sledge = game_sledge_off_pos(game);
    const Vec2 seat = { sledge.x + dx - body->size.x / 2.0f, sledge.y - SEAT_UP_PX - body->size.y };
    return (Vec2){ mix(from.x, seat.x, share), mix(from.y, seat.y, share) - 4.0f * SLEDGE_OFF_HOP_PX * share * (1.0f - share) };
}

/* One of the two: still hopping on (the arc, with the speed it has, so he is seen rising, then falling in) or seated on the moving sledge. */
static void place_rider(Game *game, Player *rider, Vec2 from, float dx, float lag)
{
    const float t = seconds_since_finish(game);
    const float span = SLEDGE_OFF_BOARD_SECONDS - lag;
    const float share = clampf((t - lag) / span, 0.0f, 1.0f);
    const Vec2 here = hop_body(game, from, &rider->body, dx, share);
    rider->body.pos = here;
    rider->facing = FACING_RIGHT;
    if (share >= 1.0f) {
        rider->body.vel = (Vec2){ game_sledge_off_speed(game), 0.0f };
        rider->on_ground = true;
        return;
    }
    const Vec2 next = hop_body(game, from, &rider->body, dx, clampf(share + TICK_DT / span, 0.0f, 1.0f));
    rider->body.vel = (Vec2){ (next.x - here.x) / TICK_DT, (next.y - here.y) / TICK_DT };
    rider->on_ground = false;
}

void game_update_sledge_off(Game *game)
{
    if (!game_sledge_departing(game)) {
        return;
    }
    place_rider(game, &game->player, game->clear_pos, BERNIE_SEAT_DX, 0.0f);
    if (game->claire.present) {
        place_rider(game, &game->claire.player, game->clear_claire_pos, CLAIRE_SEAT_DX, SLEDGE_OFF_CLAIRE_LAG);
    }
}
