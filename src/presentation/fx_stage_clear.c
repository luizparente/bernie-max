/*
 * fx_stage_clear.[ch] - Fireworks when a stage is won.
 */
#include "presentation/fx_stage_clear.h"

#include "core/config.h"
#include "presentation/fx_emit.h"

#define FIREWORK_PERIOD_TICKS   16      /* between one burst and the next */
#define FIREWORK_FIRST_TICKS    1       /* the first goes off with the fanfare */
#define FIREWORK_COUNT          9       /* sparkles in a burst */
#define FIREWORK_SPEED          62.0f   /* px/s they leave at */
#define FIREWORK_LIFE           0.85f   /* seconds each twinkles */
#define FIREWORK_SPREAD_X       46.0f   /* how far to either side of him a burst may be */
#define FIREWORK_HEIGHT_MIN     26.0f   /* ...and how high above his feet */
#define FIREWORK_HEIGHT_MAX     78.0f

void fx_observe_stage_clear(Fx *fx, const Game *game)
{
    const int since = game->clear_ticks - FIREWORK_FIRST_TICKS;
    if (since < 0 || since % FIREWORK_PERIOD_TICKS != 0) {
        return;
    }
    static const Tint sets[3][3] = {
        { TINT_GOLD, TINT_SNOW, TINT_GOLD },
        { TINT_RED, TINT_SNOW, TINT_GOLD },
        { TINT_GREEN, TINT_ICE, TINT_SNOW },
    };
    const Vec2 feet = fx_player_feet(&game->player);
    const Vec2 at = fx_vec2(feet.x + rng_float(&fx->rng, -FIREWORK_SPREAD_X, FIREWORK_SPREAD_X),
                            feet.y - rng_float(&fx->rng, FIREWORK_HEIGHT_MIN, FIREWORK_HEIGHT_MAX));
    fx_emit_burst(fx, PARTICLE_SPARKLE, sets[(since / FIREWORK_PERIOD_TICKS) % 3], 3, at,
                  FIREWORK_COUNT, FIREWORK_SPEED, FIREWORK_LIFE);
}
