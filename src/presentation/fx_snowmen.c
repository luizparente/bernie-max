/*
 * fx_snowmen.[ch] - Snowmen: their scarves in the wind, and the puffs of their
 *   snowballs.
 */
#include "presentation/fx_snowmen.h"

#include <math.h>

#include "presentation/fx_emit.h"

void update_snowman_scarves(Fx *fx, const Game *game)
{
    for (int i = 0; i < MAX_SNOWMEN; i++) {
        const Snowman *snowman = &game->snowmen.items[i];
        SnowmanScarf *scarf = &fx->snow_scarves[i];
        if (!snowman->active) {
            scarf->ready = false;
            continue;
        }
        SnowmanPose pose;
        snowman_pose(snowman, 0.0f, &pose);
        const Vec2 neck = snowman_neck(snowman, &pose);
        if (!scarf->ready) {
            scarf_hang(scarf->nodes, SNOWMAN_SCARF_NODES, neck);
            scarf->ready = true;
        }
        /* A snowman in a rage whips its scarf about a little more. */
        const float rage = snowman_is_awake(snowman) ? 0.04f * snowman->eyes : 0.0f;
        scarf_step(scarf->nodes, SNOWMAN_SCARF_NODES, neck,
                   SNOWMAN_FLUTTER + rage, fx->time + (float)i, fx_wind(fx, i));
    }
}

void fx_observe_snowmen(Fx *fx, const Game *game)
{
    static const Tint sparks[2] = { TINT_RED, TINT_GOLD };
    static const Tint glints[2] = { TINT_ICE, TINT_SNOW };
    static const Tint snow_only[1] = { TINT_SNOW };
    const float centre_x = game->camera.x + (float)fx->view_w / 2.0f;

    for (int i = 0; i < MAX_SNOWMEN; i++) {
        const Snowman *sm = &game->snowmen.items[i];
        if (!sm->active || fabsf(sm->base.x - centre_x) > (float)fx->view_w) {
            continue;
        }
        const float dir = sm->mirrored ? -1.0f : 1.0f;
        SnowmanPose pose;
        snowman_pose(sm, 0.0f, &pose);
        const Vec2 feet = sm->base;
        const Vec2 head = snowman_world(sm, pose.head);
        const Vec2 hand = snowman_world(sm, pose.hand[0]);
        const Vec2 ball = snowman_world(sm, pose.ball);
        const Vec2 eyes = fx_vec2(head.x + dir * 1.0f, head.y - 1.0f);

        if (sm->events & SNOWMAN_EVENT_WAKE) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, sparks, 2, eyes, 12, 100.0f, 0.65f);
            fx_emit_dust(fx, feet, 3, 30.0f, 12.0f);
        }
        if (sm->events & SNOWMAN_EVENT_LAND) {
            fx_emit_dust(fx, feet, 4, 46.0f, 14.0f);
            fx_emit_burst(fx, PARTICLE_FLECK, snow_only, 1, fx_vec2(feet.x, feet.y - 2.0f),
                       6, 80.0f, 0.5f);
        }
        if (sm->events & SNOWMAN_EVENT_SCOOP) {
            for (int k = 0; k < 3; k++) {
                fx_emit(fx, PARTICLE_FLECK, TINT_SNOW,
                     fx_vec2(hand.x + rng_float(&fx->rng, -2.0f, 2.0f), hand.y),
                     fx_vec2(dir * rng_float(&fx->rng, 10.0f, 55.0f),
                          -rng_float(&fx->rng, 45.0f, 115.0f)),
                     rng_float(&fx->rng, 0.3f, 0.5f));
            }
            fx_emit(fx, PARTICLE_PUFF, TINT_SNOW, fx_vec2(hand.x, hand.y - 1.0f),
                 fx_vec2(dir * rng_float(&fx->rng, 6.0f, 18.0f),
                      -rng_float(&fx->rng, 4.0f, 12.0f)),
                 rng_float(&fx->rng, 0.22f, 0.32f));
        }
        if (sm->events & SNOWMAN_EVENT_PACKED) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, glints, 2, ball, 6, 60.0f, 0.5f);
        }
        if (sm->events & SNOWMAN_EVENT_THROW) {
            for (int k = 0; k < 4; k++) {
                fx_emit(fx, PARTICLE_PUFF, TINT_SNOW, ball,
                     fx_vec2(dir * rng_float(&fx->rng, 40.0f, 110.0f),
                          rng_float(&fx->rng, -30.0f, 20.0f)),
                     rng_float(&fx->rng, 0.2f, 0.34f));
            }
            fx_emit_dust(fx, feet, 2, 30.0f, 10.0f);
        }
        /* Seething: snorts of steam from the nose, an ember now and then. */
        if (sm->eyes > 0.8f) {
            const int tick = (int)(fx->time * 60.0f) + i * 11;
            if (tick % 41 == 0) {
                fx_emit(fx, PARTICLE_BREATH, TINT_SNOW,
                     fx_vec2(head.x + dir * 9.0f, head.y + 2.0f),
                     fx_vec2(dir * rng_float(&fx->rng, 10.0f, 22.0f),
                          -rng_float(&fx->rng, 2.0f, 8.0f)),
                     rng_float(&fx->rng, 0.5f, 0.8f));
            }
            if (tick % 47 == 0) {
                fx_emit(fx, PARTICLE_SPARKLE, TINT_RED,
                     fx_vec2(eyes.x + dir * (tick % 2 ? 4.0f : -3.0f), eyes.y - 1.0f),
                     fx_vec2(rng_float(&fx->rng, -8.0f, 8.0f),
                          -rng_float(&fx->rng, 10.0f, 24.0f)),
                     rng_float(&fx->rng, 0.3f, 0.5f));
            }
        }
    }
}
