/*
 * fx_player.[ch] - Bernie: footstep dust, landing dust, his breath in the
 *   cold.
 */
#include "presentation/fx_player.h"

#include <math.h>

#include "core/config.h"
#include "presentation/fx_emit.h"

#define FOOTSTEP_PX             12.0f   /* walked distance per dust puff */

#define FOOTSTEP_MIN_SPEED      20.0f

#define LANDING_MIN_SPEED       70.0f   /* gentle hops raise no dust */

#define BREATH_PERIOD_S         2.6f

#define BREATH_STILL_SPEED      5.0f

void fx_observe_player(Fx *fx, const Game *game)
{
    const Player *player = &game->player;
    const Vec2 feet = fx_player_feet(player);
    const float speed = fabsf(player->body.vel.x);

    if (fx->was_on_ground && !player->on_ground && player->body.vel.y < 0.0f) {
        fx_emit_dust(fx, feet, 2, 26.0f, 10.0f);               /* take-off */
    }
    if (!fx->was_on_ground && player->on_ground &&
        fx->last_vy > LANDING_MIN_SPEED) {
        const float hard = fminf(fx->last_vy / 160.0f, 1.0f);
        fx_emit_dust(fx, feet, 2 + (int)(hard * 4.0f), 30.0f + 20.0f * hard,
                  14.0f);
    }

    if (player->on_ground && player->on_snow && speed > FOOTSTEP_MIN_SPEED) {
        const int step = (int)(player->walk_distance / FOOTSTEP_PX);
        const int last = (int)(fx->last_walk_distance / FOOTSTEP_PX);
        if (step != last) {
            const float behind = player->body.vel.x > 0.0f ? -1.0f : 1.0f;
            fx_emit(fx, PARTICLE_PUFF, TINT_SNOW,
                 fx_vec2(feet.x + behind * 4.0f, feet.y - 1.0f),
                 fx_vec2(behind * rng_float(&fx->rng, 8.0f, 18.0f),
                      -rng_float(&fx->rng, 4.0f, 10.0f)),
                 rng_float(&fx->rng, 0.25f, 0.36f));
        }
    }

    /* Braking hard against his momentum throws up snow from his heels. */
    if (fx->bernie.frame == PF_SKID && player->on_snow &&
        fx->skid_ticks++ % 3 == 0) {
        const float ahead = player->body.vel.x > 0.0f ? 1.0f : -1.0f;
        fx_emit(fx, PARTICLE_PUFF, TINT_SNOW,
             fx_vec2(feet.x - ahead * 3.0f, feet.y - 1.0f),
             fx_vec2(ahead * rng_float(&fx->rng, 6.0f, 20.0f),
                  -rng_float(&fx->rng, 6.0f, 14.0f)),
             rng_float(&fx->rng, 0.22f, 0.34f));
    } else if (fx->bernie.frame != PF_SKID) {
        fx->skid_ticks = 0;
    }

    /* The somersault: a ring of glints as it starts, a faint trail while it
     * lasts. */
    if (player->somersaulting) {
        static const Tint glints[2] = { TINT_SNOW, TINT_ICE };
        const Vec2 centre = fx_vec2(feet.x, feet.y - (float)SOMERSAULT_PIVOT_Y);
        if (!fx->was_somersault) {
            fx->spin_ticks = 0;
            fx_emit_burst(fx, PARTICLE_SPARKLE, glints, 2, centre, 5, 42.0f,
                       0.32f);
        } else if (++fx->spin_ticks % 4 == 0) {
            fx_emit(fx, PARTICLE_SPARKLE, glints[(fx->spin_ticks / 4) % 2],
                 fx_vec2(centre.x + rng_float(&fx->rng, -4.0f, 4.0f),
                      centre.y + rng_float(&fx->rng, -4.0f, 4.0f)),
                 fx_vec2(0.0f, 0.0f), 0.26f);
        }
    }
    fx->was_somersault = player->somersaulting;

    /* Breath hangs in the cold air whenever he is standing about. */
    fx->breath_timer += TICK_DT;
    const bool still = player->on_ground && speed < BREATH_STILL_SPEED &&
                       !player->snow_active;
    if (fx->breath_timer >= BREATH_PERIOD_S) {
        if (still) {
            const float face = (float)player->facing;
            const float mouth = player->ducking ? 10.0f : 8.0f;
            fx_emit(fx, PARTICLE_BREATH, TINT_SNOW,
                 fx_vec2(player->body.pos.x + player->body.size.x / 2.0f +
                          face * 8.0f,
                      player->body.pos.y + mouth),
                 fx_vec2(face * 9.0f, -7.0f), 1.15f);
        }
        fx->breath_timer = rng_float(&fx->rng, 0.0f, 0.6f);
    }

    if (!player->on_ground) {
        fx->last_vy = player->body.vel.y;
    }
    fx->was_on_ground = player->on_ground;
    fx->last_walk_distance = player->walk_distance;
}
