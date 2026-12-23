/*
 * game_watch.[ch] - See game_watch.h.
 */
#include "world/game_watch.h"

#include "core/config.h"
#include "world/game_breaks.h"
#include "world/game_player.h"

float game_watch_stop_radius(const Game *game)
{
    const Clocktower *tower = &game->clocktower;
    return tower->stop_left > 0.0f ? (tower->pulse_wide ? WATCH_RADIUS_WIDE_PX : WATCH_RADIUS_PX) : 0.0f;
}

/* A snowman's ball the ring touches hangs in the air, harmless: the step it has just taken is taken back, speed and all, so it flies on unchanged when time runs again. */
static void stop_snowballs(Game *game, float radius)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *ball = &game->foe_balls.items[i];
        ball->held = ball->state == PROJECTILE_FLYING && clock_in_ring(body_rect(&ball->body), game->clocktower.pulse_at, radius);
        if (ball->held) {
            ball->body.pos.x -= ball->body.vel.x * TICK_DT;
            ball->body.pos.y -= ball->body.vel.y * TICK_DT;
            ball->body.vel.y -= SNOWMAN_BALL_GRAVITY * TICK_DT;
        }
    }
}

void game_update_watch(Game *game)
{
    Clocktower *tower = &game->clocktower;
    tower->events &= (uint8_t)~(CLOCK_EVENT_PULSE | CLOCK_EVENT_PULSE_WIDE | CLOCK_EVENT_TIME_RUNS);
    if (tower->pulse > 0.0f) {
        tower->pulse += TICK_DT;
    }
    if (tower->stop_left > 0.0f) {
        tower->stop_left -= TICK_DT;
        if (tower->stop_left <= 0.0f) {
            tower->stop_left = 0.0f;
            tower->events |= CLOCK_EVENT_TIME_RUNS;
        }
    }
    if (game->player.watch_pulse != 0) {
        tower->pulse_wide = game->player.watch_pulse > 1;
        game->player.watch_pulse = 0;
        tower->pulse = TICK_DT;
        tower->pulse_at = (Vec2){ game_player_center_x(game), game_player_center_y(game) };
        tower->stop_left = tower->pulse_wide ? WATCH_STOP_WIDE_SECONDS : WATCH_STOP_SECONDS;
        tower->events |= tower->pulse_wide ? CLOCK_EVENT_PULSE_WIDE : CLOCK_EVENT_PULSE;
        game_breaks_ring(game, tower->pulse_at, game_watch_stop_radius(game));       /* the ring is the watch's blow on walls, blocks and cages */
    }
    stop_snowballs(game, game_watch_stop_radius(game));
}
