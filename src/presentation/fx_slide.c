/*
 * fx_slide.[ch] - Glacier Slide's effects (see fx_slide.h).
 */
#include "presentation/fx_slide.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "presentation/fx_coins.h"
#include "presentation/fx_emit.h"
#include "world/game_slide.h"

static const Tint k_snow[3] = { TINT_SNOW, TINT_ICE, TINT_SNOW };
static const Tint k_gold[3] = { TINT_GOLD, TINT_SNOW, TINT_GOLD };
static const Tint k_ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
static const Tint k_stone[3] = { TINT_SOOT, TINT_SNOW, TINT_DIRT };

/* Where the snow leaves the runners: behind and under the sledge, along the slope. */
static Vec2 rear_of(const Sledge *sledge)
{
    const float a = sledge->tilt;
    return fx_vec2(sledge->pos.x - cosf(a) * 14.0f, sledge->pos.y - sinf(a) * 14.0f);
}

static void spray(Fx *fx, const Game *game)
{
    const Slide *slide = &game->slide;
    const Sledge *sledge = &slide->sledge;
    if (sledge->mode != SLEDGE_GROUND || sledge->speed < 4.0f) {
        return;
    }
    const int ticks = (int)(slide->time * 60.0f);
    const Vec2 rear = rear_of(sledge);
    const SlideSurface surface = slide_ground_surface(slide->course, sledge->pos.x);
    const int level = sledge->speed < 10.0f ? 0 : sledge->speed < 16.0f ? 1 : 2;
    if (ticks % (3 - level) == 0) {
        fx_emit_dust(fx, rear, 1 + level + (surface == SURFACE_POWDER ? 2 : 0), 16.0f + sledge->speed * 1.4f, 8.0f + 6.0f * (float)level);
    }
    if (level == 2 && ticks % 2 == 0) {                         /* the rooster tail: flecks thrown up and back */
        fx_emit(fx, PARTICLE_FLECK, TINT_SNOW, rear, fx_vec2(-sledge->speed * 5.0f + rng_float(&fx->rng, -20.0f, 20.0f), rng_float(&fx->rng, -80.0f, -30.0f)),
                rng_float(&fx->rng, 0.3f, 0.6f));
    }
    if ((surface == SURFACE_ICE || surface == SURFACE_CHUTE) && ticks % 3 == 0) {
        fx_emit(fx, PARTICLE_SPARKLE, TINT_ICE, rear, fx_vec2(rng_float(&fx->rng, -40.0f, 0.0f), rng_float(&fx->rng, -30.0f, -6.0f)), 0.4f);
    }
}

static void flight_trail(Fx *fx, const Game *game)
{
    const Sledge *sledge = &game->slide.sledge;
    if (sledge->mode == SLEDGE_FLIGHT && (int)(game->slide.time * 60.0f) % 2 == 0) {
        fx_emit(fx, PARTICLE_SPARKLE, (int)(game->slide.time * 20.0f) % 2 ? TINT_GOLD : TINT_SNOW, rear_of(sledge),
                fx_vec2(rng_float(&fx->rng, -14.0f, 6.0f), rng_float(&fx->rng, -10.0f, 14.0f)), rng_float(&fx->rng, 0.35f, 0.6f));
    }
}

static void avalanche_dust(Fx *fx, const Game *game)
{
    const Slide *slide = &game->slide;
    if (!slide->avalanche_on) {
        return;
    }
    if ((int)(slide->time * 60.0f) % 2 == 0) {
        const float x = slide->avalanche_front + rng_float(&fx->rng, -12.0f, 6.0f);
        fx_emit(fx, PARTICLE_PUFF, TINT_SNOW, fx_vec2(x, slide_ground_y(slide->course, x) - rng_float(&fx->rng, 0.0f, 90.0f)),
                fx_vec2(rng_float(&fx->rng, 20.0f, 120.0f), rng_float(&fx->rng, -30.0f, 10.0f)), rng_float(&fx->rng, 0.5f, 0.9f));
    }
}

static void on_event(Fx *fx, const Game *game, const SlideEvent *event, int *coin_count)
{
    const Slide *slide = &game->slide;
    const Vec2 at = event->at;
    switch ((SlideEventKind)event->kind) {
    case SLIDE_EVENT_HOP:
    case SLIDE_EVENT_LAUNCH:
        fx_emit_burst(fx, PARTICLE_PUFF, k_snow, 3, at, 5, 50.0f, 0.5f);
        if (event->kind == SLIDE_EVENT_LAUNCH) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, k_gold, 3, at, 10, 90.0f, 0.6f);
        }
        break;
    case SLIDE_EVENT_LAND_SOFT:
        fx_emit_burst(fx, PARTICLE_PUFF, k_snow, 3, at, 4, 60.0f, 0.5f);
        break;
    case SLIDE_EVENT_LAND_CLEAN:                                /* the reward: snow flung out to both sides and gold sparks */
        fx_emit_burst(fx, PARTICLE_PUFF, k_snow, 3, at, 12, 120.0f, 0.8f);
        fx_emit_burst(fx, PARTICLE_FLECK, k_snow, 3, at, 36, 190.0f, 0.9f);
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_gold, 3, at, 16, 150.0f, 0.8f);
        break;
    case SLIDE_EVENT_LAND_ROUGH:
    case SLIDE_EVENT_LAND_HARD:
        fx_emit_burst(fx, PARTICLE_PUFF, k_snow, 3, at, 12, 130.0f, 0.8f);
        fx_emit_burst(fx, PARTICLE_FLECK, k_stone, 3, at, 18, 150.0f, 0.7f);
        break;
    case SLIDE_EVENT_HIT_STONE:
    case SLIDE_EVENT_HIT_ROCK:
        fx_emit_burst(fx, PARTICLE_FLECK, k_stone, 3, at, 14, 130.0f, 0.7f);
        fx_emit_burst(fx, PARTICLE_PUFF, k_snow, 3, at, 6, 80.0f, 0.6f);
        break;
    case SLIDE_EVENT_ICE_SHATTER:
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_ice, 3, at, 12, 120.0f, 0.7f);
        break;
    case SLIDE_EVENT_SNOWMAN_BURST:
    case SLIDE_EVENT_SNOWMAN_POPPED:
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_snow, 3, at, 8, 100.0f, 0.6f);
        break;
    case SLIDE_EVENT_THROW:
        fx_emit_burst(fx, PARTICLE_PUFF, k_snow, 3, fx_vec2(at.x + 12.0f, at.y - 12.0f), 2, 30.0f, 0.4f);
        break;
    case SLIDE_EVENT_BALL_SPLAT:
        fx_emit_burst(fx, PARTICLE_PUFF, k_snow, 3, at, 3, 40.0f, 0.4f);
        break;
    case SLIDE_EVENT_COIN:
    case SLIDE_EVENT_GIFT:
        fx_emit_burst(fx, PARTICLE_SPARKLE, k_gold, 3, at, event->kind == SLIDE_EVENT_GIFT ? 14 : 6, 110.0f, 0.5f);
        for (int i = 0; i < (event->kind == SLIDE_EVENT_GIFT ? 3 : 1); i++) {
            (void)fx_launch_flyer(fx, fx_vec2(at.x - slide->camera.x, at.y - slide->camera.y), (*coin_count)++);
        }
        break;
    case SLIDE_EVENT_CRASH:                                     /* the wall hits the ramp: a cloud that fills the gap */
        fx_emit_burst(fx, PARTICLE_PUFF, k_snow, 3, at, 30, 220.0f, 1.2f);
        fx_emit_burst(fx, PARTICLE_FLECK, k_snow, 3, at, 60, 260.0f, 1.2f);
        break;
    case SLIDE_EVENT_SURFACE:
    case SLIDE_EVENT_BANNER:
    case SLIDE_EVENT_RUMBLE:
    case SLIDE_EVENT_FINISH:
    case SLIDE_EVENT_KIND_COUNT:
    default:
        break;
    }
}

void fx_observe_slide(Fx *fx, const Game *game)
{
    if (!game_sliding(game)) {
        return;
    }
    int coins = 0;
    for (int i = 0; i < game->slide.event_count; i++) {
        on_event(fx, game, &game->slide.events[i], &coins);
    }
    spray(fx, game);
    flight_trail(fx, game);
    avalanche_dust(fx, game);
}
