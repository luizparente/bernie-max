/*
 * fx_goal.[ch] - Sparkles around the goal pole.
 */
#include "presentation/fx_goal.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

#define GOAL_SPARKLE_PERIOD_S   0.32f

void fx_observe_goal(Fx *fx, const Game *game)
{
    if (!game->has_goal || game->params.theme == LEVEL_THEME_LAKE) {         /* (the lake ends at a plane, not under a star) */
        return;
    }
    const float x = game_goal_x(game);
    if (x < game->camera.x - 32.0f ||
        x > game->camera.x + (float)game->view_w + 32.0f) {
        return;
    }
    fx->goal_timer += TICK_DT;
    if (fx->goal_timer >= GOAL_SPARKLE_PERIOD_S) {
        fx->goal_timer = 0.0f;
        const bool gate = game->params.theme == LEVEL_THEME_SKY;     /* the sky's gate is a column of light the height of the screen */
        const float top = gate ? 0.0f : (float)((game->goal_row - LEVEL_GOAL_POLE_ROWS) * TILE_SIZE);
        fx_emit(fx, PARTICLE_SPARKLE, TINT_GOLD,
             fx_vec2(x + rng_float(&fx->rng, -9.0f, 9.0f),
                  top + rng_float(&fx->rng, 0.0f, gate ? (float)SCREEN_H : 9.0f)),
             fx_vec2(0.0f, -6.0f), rng_float(&fx->rng, 0.5f, 0.8f));
    }
}
