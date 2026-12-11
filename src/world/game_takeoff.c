/*
 * game_takeoff.[ch] - The lake's plane takes off with him (see game_takeoff.h).
 */
#include "world/game_takeoff.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "world/game_flight.h"
#include "world/game_stage_clear.h"
#include "world/plane.h"

static float mix(float a, float b, float share)
{
    return a + (b - a) * share;
}

/* Seconds since the finish (the finish tick itself is 0). */
static float seconds_since_finish(const Game *game)
{
    return (float)(game->clear_ticks - 1) * TICK_DT;
}

/* Seconds the wheels have been rolling (0 while he is still climbing in). */
static float seconds_rolling(const Game *game)
{
    return fmaxf(seconds_since_finish(game) - TAKEOFF_BOARD_SECONDS, 0.0f);
}

bool game_taking_off(const Game *game)
{
    return game != NULL && game->single_stage && game->has_goal && !game->indoors &&
           game->params.theme == LEVEL_THEME_LAKE && game_stage_cleared(game);
}

bool game_takeoff_aboard(const Game *game)
{
    return game_taking_off(game) && seconds_since_finish(game) >= TAKEOFF_BOARD_SECONDS;
}

bool game_takeoff_ready(const Game *game)
{
    return game_taking_off(game) && seconds_since_finish(game) >= TAKEOFF_LEAVE_SECONDS;
}

/* Where the plane is, from the parked place: along the ice, and up once the wheels have left it. */
static void place_plane(Game *game)
{
    const float roll = seconds_rolling(game);
    const float air = fmaxf(roll - TAKEOFF_LIFT_SECONDS, 0.0f);
    const Vec2 parked = plane_parked_middle(game->goal_col, game->goal_row);
    Plane *plane = &game->plane;
    plane->pos = (Vec2){ parked.x + 0.5f * TAKEOFF_ROLL_ACCEL * roll * roll, parked.y - 0.5f * TAKEOFF_CLIMB_ACCEL * air * air };
    plane->speed = PLANE_FORWARD_SPEED;                 /* full throttle: the engine's note and the wind are the full-throttle ones */
    plane->age += TICK_DT;
    plane->pitch = (float)TAKEOFF_NOSE_STEPS * clampf(air / TAKEOFF_NOSE_SECONDS, 0.0f, 1.0f);
}

/* The hop into the cockpit: where his body is `share` (0..1) of the way, on an arc over the straight line. */
static Vec2 hop_body(const Game *game, float share)
{
    const Vec2 from = game->clear_pos;
    const Vec2 neck = plane_neck(&game->plane);
    const Body *body = &game->player.body;
    const Vec2 seat = { neck.x - 1.0f - body->size.x / 2.0f, neck.y + 12.0f - body->size.y };      /* (game_flight_seat_player's) */
    return (Vec2){ mix(from.x, seat.x, share), mix(from.y, seat.y, share) - 4.0f * TAKEOFF_HOP_PX * share * (1.0f - share) };
}

void game_update_takeoff(Game *game)
{
    if (!game_taking_off(game)) {
        return;
    }
    place_plane(game);
    Player *player = &game->player;
    if (game_takeoff_aboard(game)) {
        game_flight_seat_player(game);
        return;
    }
    /* Climbing in: the arc, with the speed it has (so he is seen rising, then falling in). */
    const float share = seconds_since_finish(game) / TAKEOFF_BOARD_SECONDS;
    const Vec2 here = hop_body(game, share);
    const Vec2 next = hop_body(game, share + TICK_DT / TAKEOFF_BOARD_SECONDS);
    player->body.pos = here;
    player->body.vel = (Vec2){ (next.x - here.x) / TICK_DT, (next.y - here.y) / TICK_DT };
    player->on_ground = false;
    player->facing = FACING_RIGHT;
}
