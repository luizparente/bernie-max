#include "fx.h"

#include <math.h>
#include <string.h>

#include "config.h"
#include "debris.h"
#include "hud.h"
#include "tuning.h"

/* ---- Ambient snow -------------------------------------------------------- */

#define FLAKES_PER_256_PX   96      /* density, per 256 px of screen width */
#define FLAKE_WIND_PX_S     7.0f    /* steady drift, left to right */
#define FLAKE_SWAY_PX_S     9.0f    /* peak sideways speed of the lazy wobble */
#define FLAKE_SWAY_RATE     1.1f    /* radians per second */

static const float k_flake_fall[FX_FLAKE_LAYERS] = { 13.0f, 24.0f, 40.0f };
static const float k_flake_parallax[FX_FLAKE_LAYERS] = { 0.10f, 0.35f, 0.80f };

float fx_flake_parallax(int layer)
{
    return k_flake_parallax[layer];
}

/* Far flakes are the most numerous, near ones the fewest. */
static int flake_layer_for(int index)
{
    const int slot = index % 6;
    return slot < 3 ? 0 : (slot < 5 ? 1 : 2);
}

/* ---- Particles ----------------------------------------------------------- */

#define FOOTSTEP_PX             12.0f   /* walked distance per dust puff */
#define FOOTSTEP_MIN_SPEED      20.0f
#define LANDING_MIN_SPEED       70.0f   /* gentle hops raise no dust */
#define BREATH_PERIOD_S         2.6f
#define BREATH_STILL_SPEED      5.0f
#define TRAIL_EVERY_TICKS       3
#define GOAL_SPARKLE_PERIOD_S   0.32f
#define NEW_DEBRIS_AGE          (1.5f * TICK_DT)

static void emit(Fx *fx, ParticleKind kind, Tint tint, Vec2 pos, Vec2 vel,
                 float life)
{
    Particle *p = &fx->particles[fx->next_particle];
    fx->next_particle = (fx->next_particle + 1) % FX_MAX_PARTICLES;
    *p = (Particle){ true, kind, tint, pos, vel, 0.0f, life };
}

static Vec2 vec2(float x, float y)
{
    return (Vec2){ x, y };
}

float particle_progress(const Particle *particle)
{
    const float t = particle->age / particle->life;
    return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}

int fx_particle_count(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active ? 1 : 0;
    }
    return count;
}

/* A fan of snow dust rolling away from `feet` along the ground. */
static void emit_dust(Fx *fx, Vec2 feet, int count, float spread, float lift)
{
    for (int i = 0; i < count; i++) {
        const float side = (i % 2 == 0) ? -1.0f : 1.0f;
        emit(fx, PARTICLE_PUFF, TINT_SNOW,
             vec2(feet.x + side * rng_float(&fx->rng, 0.0f, 4.0f),
                  feet.y - rng_float(&fx->rng, 0.5f, 2.0f)),
             vec2(side * rng_float(&fx->rng, 0.4f, 1.0f) * spread,
                  -rng_float(&fx->rng, 0.3f, 1.0f) * lift),
             rng_float(&fx->rng, 0.28f, 0.42f));
    }
}

/* A radial burst of `count` pieces at `at`. */
static void emit_burst(Fx *fx, ParticleKind kind, const Tint *tints,
                       int tint_count, Vec2 at, int count, float speed,
                       float life)
{
    for (int i = 0; i < count; i++) {
        const float angle = rng_float(&fx->rng, 0.0f, 6.2831853f);
        const float v = rng_float(&fx->rng, 0.45f, 1.0f) * speed;
        emit(fx, kind, tints[i % tint_count],
             vec2(at.x + rng_float(&fx->rng, -3.0f, 3.0f),
                  at.y + rng_float(&fx->rng, -3.0f, 3.0f)),
             vec2(cosf(angle) * v, sinf(angle) * v - speed * 0.35f),
             life * rng_float(&fx->rng, 0.7f, 1.0f));
    }
}

static Vec2 player_feet(const Player *player)
{
    return vec2(player->body.pos.x + player->body.size.x / 2.0f,
                player->body.pos.y + player->body.size.y);
}

static void observe_player(Fx *fx, const Game *game)
{
    const Player *player = &game->player;
    const Vec2 feet = player_feet(player);
    const float speed = fabsf(player->body.vel.x);

    if (fx->was_on_ground && !player->on_ground && player->body.vel.y < 0.0f) {
        emit_dust(fx, feet, 2, 26.0f, 10.0f);               /* take-off */
    }
    if (!fx->was_on_ground && player->on_ground &&
        fx->last_vy > LANDING_MIN_SPEED) {
        const float hard = fminf(fx->last_vy / 160.0f, 1.0f);
        emit_dust(fx, feet, 2 + (int)(hard * 4.0f), 30.0f + 20.0f * hard,
                  14.0f);
    }

    if (player->on_ground && player->on_snow && speed > FOOTSTEP_MIN_SPEED) {
        const int step = (int)(player->walk_distance / FOOTSTEP_PX);
        const int last = (int)(fx->last_walk_distance / FOOTSTEP_PX);
        if (step != last) {
            const float behind = player->body.vel.x > 0.0f ? -1.0f : 1.0f;
            emit(fx, PARTICLE_PUFF, TINT_SNOW,
                 vec2(feet.x + behind * 4.0f, feet.y - 1.0f),
                 vec2(behind * rng_float(&fx->rng, 8.0f, 18.0f),
                      -rng_float(&fx->rng, 4.0f, 10.0f)),
                 rng_float(&fx->rng, 0.25f, 0.36f));
        }
    }

    /* Braking hard against his momentum throws up snow from his heels. */
    if (fx->bernie.frame == PF_SKID && player->on_snow &&
        fx->skid_ticks++ % 3 == 0) {
        const float ahead = player->body.vel.x > 0.0f ? 1.0f : -1.0f;
        emit(fx, PARTICLE_PUFF, TINT_SNOW,
             vec2(feet.x - ahead * 3.0f, feet.y - 1.0f),
             vec2(ahead * rng_float(&fx->rng, 6.0f, 20.0f),
                  -rng_float(&fx->rng, 6.0f, 14.0f)),
             rng_float(&fx->rng, 0.22f, 0.34f));
    } else if (fx->bernie.frame != PF_SKID) {
        fx->skid_ticks = 0;
    }

    /* The somersault: a ring of glints as it starts, a faint trail while it
     * lasts. */
    if (player->somersaulting) {
        static const Tint glints[2] = { TINT_SNOW, TINT_ICE };
        const Vec2 centre = vec2(feet.x, feet.y - (float)SOMERSAULT_PIVOT_Y);
        if (!fx->was_somersault) {
            fx->spin_ticks = 0;
            emit_burst(fx, PARTICLE_SPARKLE, glints, 2, centre, 5, 42.0f,
                       0.32f);
        } else if (++fx->spin_ticks % 4 == 0) {
            emit(fx, PARTICLE_SPARKLE, glints[(fx->spin_ticks / 4) % 2],
                 vec2(centre.x + rng_float(&fx->rng, -4.0f, 4.0f),
                      centre.y + rng_float(&fx->rng, -4.0f, 4.0f)),
                 vec2(0.0f, 0.0f), 0.26f);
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
            emit(fx, PARTICLE_BREATH, TINT_SNOW,
                 vec2(player->body.pos.x + player->body.size.x / 2.0f +
                          face * 8.0f,
                      player->body.pos.y + mouth),
                 vec2(face * 9.0f, -7.0f), 1.15f);
        }
        fx->breath_timer = rng_float(&fx->rng, 0.0f, 0.6f);
    }

    if (!player->on_ground) {
        fx->last_vy = player->body.vel.y;
    }
    fx->was_on_ground = player->on_ground;
    fx->last_walk_distance = player->walk_distance;
}

/* Trails and bursts of the balls in one pool; `slot0` offsets its bookkeeping. */
static void observe_pool(Fx *fx, const ProjectilePool *pool, int slot0)
{
    static const Tint snow_only[1] = { TINT_SNOW };
    static const Tint embers[2] = { TINT_RED, TINT_GOLD };

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &pool->items[i];
        const int slot = slot0 + i;
        const Vec2 centre = vec2(p->body.pos.x + p->body.size.x / 2.0f,
                                 p->body.pos.y + p->body.size.y / 2.0f);

        if (p->state == PROJECTILE_FLYING && p->kind == PROJECTILE_CANE) {
            /* A thrown cane sheds red and white glints. */
            if (++fx->trail_ticks[slot] % TRAIL_EVERY_TICKS == 0) {
                emit(fx, PARTICLE_SPARKLE,
                     (fx->trail_ticks[slot] / TRAIL_EVERY_TICKS) % 2 ? TINT_RED
                                                                    : TINT_SNOW,
                     centre, vec2(rng_float(&fx->rng, -8.0f, 8.0f),
                                  rng_float(&fx->rng, -8.0f, 4.0f)),
                     rng_float(&fx->rng, 0.2f, 0.3f));
            }
        } else if (p->state == PROJECTILE_FLYING && p->kind == PROJECTILE_FOE_BALL) {
            /* A snowman's ball sheds snow and the odd red ember. */
            const int n = ++fx->trail_ticks[slot];
            if (n % 2 == 0) {
                emit(fx, PARTICLE_FLECK, TINT_SNOW, centre,
                     vec2(rng_float(&fx->rng, -10.0f, 10.0f) - p->body.vel.x * 0.08f,
                          rng_float(&fx->rng, -10.0f, 6.0f)),
                     rng_float(&fx->rng, 0.2f, 0.34f));
            }
            if (n % 5 == 0) {
                emit(fx, PARTICLE_SPARKLE, TINT_RED, centre,
                     vec2(rng_float(&fx->rng, -12.0f, 12.0f),
                          rng_float(&fx->rng, -12.0f, 2.0f)),
                     rng_float(&fx->rng, 0.2f, 0.34f));
            }
        } else if (p->state == PROJECTILE_FLYING) {
            if (++fx->trail_ticks[slot] % TRAIL_EVERY_TICKS == 0) {
                emit(fx, PARTICLE_FLECK, TINT_SNOW, centre,
                     vec2(rng_float(&fx->rng, -6.0f, 6.0f),
                          rng_float(&fx->rng, -8.0f, 4.0f)),
                     rng_float(&fx->rng, 0.2f, 0.32f));
            }
        } else {
            fx->trail_ticks[slot] = 0;
        }

        if (fx->last_projectile[slot] == PROJECTILE_FLYING &&
            p->state == PROJECTILE_BURST) {
            const bool foe = p->kind == PROJECTILE_FOE_BALL;
            emit_burst(fx, PARTICLE_FLECK, snow_only, 1, centre, foe ? 12 : 8,
                       foe ? 105.0f : 85.0f, 0.55f);
            emit_dust(fx, vec2(centre.x, centre.y + 3.0f), foe ? 3 : 2, 24.0f, 12.0f);
            if (foe) {
                emit_burst(fx, PARTICLE_SPARKLE, embers, 2, centre, 4, 60.0f, 0.4f);
            }
        }
        fx->last_projectile[slot] = p->state;
    }
}

static void observe_projectiles(Fx *fx, const Game *game)
{
    observe_pool(fx, &game->projectiles, 0);
    observe_pool(fx, &game->foe_balls, MAX_PROJECTILES);
}

int fx_debris_look(const Fx *fx, int index)
{
    return fx->debris_look[index];
}

/*
 * Every shattered block makes exactly one piece at grid cell (0, 0), so those
 * pieces, caught in the tick they appear, say where and what just broke.
 */
static void observe_debris(Fx *fx, const Game *game)
{
    static const Tint present[4] = { TINT_GOLD, TINT_RED, TINT_GREEN,
                                     TINT_SNOW };
    static const Tint ice[2] = { TINT_ICE, TINT_SNOW };
    const float half = (float)TILE_SIZE / 2.0f;

    for (int i = 0; i < MAX_DEBRIS; i++) {
        const Debris *d = &game->debris.items[i];
        if (!d->active || d->age > NEW_DEBRIS_AGE) {
            continue;
        }
        /* A piece in its first tick is still inside the block it came from,
         * which says which wrapping it wore. */
        fx->debris_look[i] = (uint8_t)tile_variant(
            (int)floorf(d->pos.x / (float)TILE_SIZE),
            (int)floorf(d->pos.y / (float)TILE_SIZE), PRESENT_VARIANTS);
        if (d->piece_col != 0 || d->piece_row != 0) {
            continue;
        }
        if (d->source == DEBRIS_FROM_CANE) {
            /* A broken cane: red and white glints round the middle of it. */
            static const Tint candy[3] = { TINT_RED, TINT_SNOW, TINT_RED };
            const Vec2 middle = vec2(d->pos.x + 2.0f, d->pos.y + 10.0f);
            emit_burst(fx, PARTICLE_SPARKLE, candy, 3, middle, 9, 90.0f, 0.75f);
            emit_dust(fx, vec2(middle.x, middle.y + 8.0f), 2, 26.0f, 12.0f);
            continue;
        }
        const Vec2 centre = vec2(d->pos.x + half - 2.0f, d->pos.y + half - 2.0f);
        if (d->tile == TILE_PRESENT) {
            emit_burst(fx, PARTICLE_SPARKLE, present, 4, centre, 11, 95.0f,
                       0.85f);
        } else {
            emit_burst(fx, PARTICLE_SPARKLE, ice, 2, centre, 6, 75.0f, 0.6f);
        }
        emit_dust(fx, vec2(centre.x, centre.y + 4.0f), 2, 26.0f, 12.0f);
    }
}

/* Taking a cane lets off a few glints where it stood. */
static void observe_canes(Fx *fx, const Game *game)
{
    static const Tint candy[2] = { TINT_RED, TINT_SNOW };
    for (int i = 0; i < MAX_CANES; i++) {
        const Cane *cane = &game->canes.items[i];
        if (fx->cane_standing[i] && !cane->active) {
            emit_burst(fx, PARTICLE_SPARKLE, candy, 2,
                       vec2(cane->base.x, cane->base.y - CANE_HEIGHT / 2.0f),
                       6, 55.0f, 0.5f);
        }
        fx->cane_standing[i] = cane->active;
    }
}

bool fx_boomerang_trail(const Fx *fx, int age, Vec2 *at)
{
    if (age < 0 || age >= fx->boom_trail_len) {
        return false;
    }
    *at = fx->boom_trail[age];
    return true;
}

/*
 * The golden boomerang. Taking it lets off a shower of gold. While he winds up
 * for the throw sparks gather at the cocked hand, more of them the closer he is
 * to letting go; the release is a burst of gold and a kick of snow dust at his
 * feet; in the air it leaves a streak (kept here, the renderer draws it) and
 * sheds glints; it flashes at the far end of its flight and where it strikes a
 * wall, and bursts into sparks as it lands in his hand.
 */
static void observe_boomerang(Fx *fx, const Game *game)
{
    static const Tint gold[3] = { TINT_GOLD, TINT_SNOW, TINT_GOLD };
    const Player *player = &game->player;
    const Boomerang *boom = &player->boomerang;

    const BoomerangPickup *item = &game->boomerang_item;
    if (fx->boom_item_standing && !item->active) {
        emit_burst(fx, PARTICLE_SPARKLE, gold, 3,
                   vec2(item->base.x, item->base.y - BOOMERANG_HEIGHT / 2.0f),
                   12, 70.0f, 0.65f);
    }
    fx->boom_item_standing = item->active;

    /* Winding up: sparks drawn in toward the fist. */
    const Vec2 hand = player_boomerang_hand(player);
    const bool throwing = player->boom_active &&
                          player->boom_time < PLAYER_BOOM_RELEASE;
    if (throwing) {
        const float charge = player->boom_time / PLAYER_BOOM_RELEASE;
        const Vec2 fist = vec2(
            player->body.pos.x + player->body.size.x / 2.0f -
                (float)player->facing * 9.0f,
            player->body.pos.y + player->body.size.y - 17.0f);
        if (player->boom_time >= PLAYER_BOOM_COIL_END &&
            rng_float(&fx->rng, 0.0f, 1.0f) < 0.35f + 0.5f * charge) {
            const float angle = rng_float(&fx->rng, 0.0f, 6.2831853f);
            const float reach = rng_float(&fx->rng, 8.0f, 14.0f);
            emit(fx, PARTICLE_SPARKLE, TINT_GOLD,
                 vec2(fist.x + cosf(angle) * reach, fist.y + sinf(angle) * reach),
                 vec2(-cosf(angle) * reach * 3.0f, -sinf(angle) * reach * 3.0f),
                 0.2f);
        }
        if (!fx->boom_was_throwing && player->on_ground) {
            /* Bracing: the snow kicks up under his feet (not in the air). */
            emit_dust(fx, player_feet(player), 2, 22.0f, 10.0f);
        }
    }
    fx->boom_was_throwing = throwing;

    if (boom->events & BOOMERANG_EVENT_LAUNCHED) {
        const float dir = (float)boom->dir;
        for (int i = 0; i < 10; i++) {
            const float spread = rng_float(&fx->rng, -0.9f, 0.9f);
            const float speed = rng_float(&fx->rng, 60.0f, 170.0f);
            emit(fx, PARTICLE_SPARKLE, i % 3 == 1 ? TINT_SNOW : TINT_GOLD,
                 vec2(boom->origin.x, boom->origin.y),
                 vec2(dir * cosf(spread) * speed,
                      sinf(spread) * speed - 18.0f),
                 rng_float(&fx->rng, 0.25f, 0.5f));
        }
        /* The lunge kicks up a fan of snow, thrown backwards (not in the air). */
        if (player->on_ground) {
            emit_dust(fx, player_feet(player), 4, 38.0f, 14.0f);
        }
        fx->boom_ticks = 0;
        fx->boom_trail_len = 0;
    }

    if (boom->flying) {
        fx->boom_ticks++;
        for (int i = FX_BOOM_TRAIL - 1; i > 0; i--) {
            fx->boom_trail[i] = fx->boom_trail[i - 1];
        }
        fx->boom_trail[0] = boom->pos;
        if (fx->boom_trail_len < FX_BOOM_TRAIL) {
            fx->boom_trail_len++;
        }
        if (fx->boom_ticks % 2 == 0) {
            emit(fx, PARTICLE_SPARKLE, fx->boom_ticks % 6 == 0 ? TINT_SNOW : TINT_GOLD,
                 vec2(boom->pos.x + rng_float(&fx->rng, -5.0f, 5.0f),
                      boom->pos.y + rng_float(&fx->rng, -5.0f, 5.0f)),
                 vec2(rng_float(&fx->rng, -14.0f, 14.0f),
                      rng_float(&fx->rng, -14.0f, 10.0f)),
                 rng_float(&fx->rng, 0.25f, 0.42f));
        }
        if (boom->events & (BOOMERANG_EVENT_TURNED | BOOMERANG_EVENT_CLINK)) {
            emit_burst(fx, PARTICLE_SPARKLE, gold, 3, boom->pos,
                       (boom->events & BOOMERANG_EVENT_CLINK) ? 9 : 7, 70.0f, 0.45f);
        }
        if (boom->events & BOOMERANG_EVENT_HIT) {
            emit_burst(fx, PARTICLE_SPARKLE, gold, 3, boom->pos, 8, 90.0f, 0.4f);
        }
    } else {
        fx->boom_trail_len = 0;
    }

    if (boom->events & BOOMERANG_EVENT_CAUGHT) {
        emit_burst(fx, PARTICLE_SPARKLE, gold, 3, hand, 10, 80.0f, 0.5f);
    }
}

static int8_t enemy_state_of(const Enemy *enemy)
{
    return enemy->active ? (int8_t)enemy->state : (int8_t)-1;
}

/*
 * A penguin that has just been struck bursts into sparkles, one in the air
 * throws off snow and glints as it goes, and one that lands puffs up dust.
 */
static void observe_enemies(Fx *fx, const Game *game)
{
    static const Tint hit[3] = { TINT_GOLD, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &game->enemies.items[i];
        const int8_t now = enemy_state_of(enemy);
        const int8_t before = fx->enemy_state[i];
        const Vec2 middle = vec2(enemy->body.pos.x + enemy->body.size.x / 2.0f,
                                 enemy->body.pos.y + enemy->body.size.y / 2.0f);
        const Vec2 feet = vec2(middle.x, enemy->body.pos.y + enemy->body.size.y);

        if (now == ENEMY_FLYING && before != ENEMY_FLYING && before >= 0) {
            /* A finishing blow (it was dazed) is a bigger burst. */
            const int pieces = before == ENEMY_DAZED ? 16 : 9;
            emit_burst(fx, PARTICLE_SPARKLE, hit, 3, middle, pieces, 120.0f, 0.55f);
            emit_burst(fx, PARTICLE_FLECK, hit + 1, 1, middle, 5, 70.0f, 0.6f);
        } else if (now == ENEMY_FLYING) {
            if (((int)(enemy->timer / TICK_DT) & 1) == 0) {
                emit(fx, PARTICLE_FLECK, TINT_SNOW,
                     vec2(middle.x - (float)enemy->thrown_dir * 4.0f,
                          middle.y + rng_float(&fx->rng, -4.0f, 4.0f)),
                     vec2(-(float)enemy->thrown_dir * rng_float(&fx->rng, 10.0f, 40.0f),
                          rng_float(&fx->rng, -10.0f, 20.0f)),
                     rng_float(&fx->rng, 0.25f, 0.45f));
            }
            if (((int)(enemy->timer / TICK_DT) % 6) == 0) {
                emit(fx, PARTICLE_SPARKLE, TINT_ICE, middle, vec2(0.0f, -6.0f), 0.35f);
            }
        } else if (before == ENEMY_FLYING && now == ENEMY_DAZED) {
            emit_dust(fx, feet, 6, 55.0f, 45.0f);
        }
        fx->enemy_state[i] = now;
    }
}

/* ---- Floating presents --------------------------------------------------- */

#define HOVER_AMPLITUDE_PX   1.4f
#define HOVER_PERIOD_S       3.4f
#define DIP_WEIGHT_PX        2.0f    /* Bernie's weight pushes a present down this far */
#define DIP_LANDING_KICK     16.0f   /* px/s given as someone steps on */
#define DIP_STIFFNESS        300.0f  /* a little under-damped: it settles with a nudge */
#define DIP_DAMPING          15.0f
#define DIP_CALM_PER_S       4.0f
#define SMOKE_PERIOD_S       0.7f
#define SMOKE_RISE_PX_S      10.0f

bool fx_present_floats(const TileMap *map, int col, int row)
{
    return tilemap_get(map, col, row) == TILE_PRESENT &&
           !tile_type_is_solid(tilemap_get(map, col, row + 1));
}

static uint32_t cell_hash(int col, int row, uint32_t salt)
{
    return rng_hash((uint32_t)col * 7919u + (uint32_t)row * 104729u + salt);
}

/* Each present hovers on its own beat, a touch faster or slower than the next. */
static float hover_phase(int col, int row)
{
    return (float)(cell_hash(col, row, 0x40e4u) & 1023u) / 1024.0f;
}

static float hover_period(int col, int row)
{
    const float spread = (float)(cell_hash(col, row, 0x9e3u) & 255u) / 255.0f;
    return HOVER_PERIOD_S * (0.85f + 0.3f * spread);
}

static const PresentDip *find_dip(const Fx *fx, int col, int row)
{
    for (int i = 0; i < FX_MAX_DIPS; i++) {
        if (fx->dips[i].active && fx->dips[i].col == col &&
            fx->dips[i].row == row) {
            return &fx->dips[i];
        }
    }
    return NULL;
}

float fx_present_lift(const Fx *fx, int col, int row)
{
    const float turns = fx->time / hover_period(col, row) + hover_phase(col, row);
    float hover = HOVER_AMPLITUDE_PX * sinf(turns * 6.2831853f);
    float depth = 0.0f;
    const PresentDip *dip = find_dip(fx, col, row);
    if (dip != NULL) {
        hover *= 1.0f - dip->calm;      /* the weight steadies it */
        depth = dip->depth;
    }
    return hover + depth;
}

/* The floating presents `body` stands on: columns [*first, *last] of `*row`. */
static bool underfoot(const Fx *fx, const TileMap *map, Rect body, int *first,
                      int *last, int *row)
{
    (void)fx;
    const float feet = body.y + body.h;
    const int r = (int)floorf((feet + 0.5f) / (float)TILE_SIZE);
    if (fabsf(feet - (float)(r * TILE_SIZE)) > 1.0f) {
        return false;                   /* not resting on a tile's top */
    }
    *row = r;
    *first = (int)floorf(body.x / (float)TILE_SIZE);
    *last = (int)floorf((body.x + body.w - 0.01f) / (float)TILE_SIZE);
    return *last >= *first && map != NULL;
}

float fx_support_lift(const Fx *fx, const TileMap *map, Rect body)
{
    int first, last, row;
    if (!underfoot(fx, map, body, &first, &last, &row)) {
        return 0.0f;
    }
    bool found = false;
    float lift = 0.0f;
    for (int col = first; col <= last; col++) {
        if (fx_present_floats(map, col, row)) {
            const float here = fx_present_lift(fx, col, row);
            lift = found && lift > here ? lift : here;
            found = true;
        }
    }
    return lift;
}

static PresentDip *dip_for(Fx *fx, int col, int row)
{
    PresentDip *free_slot = NULL;
    for (int i = 0; i < FX_MAX_DIPS; i++) {
        PresentDip *dip = &fx->dips[i];
        if (dip->active && dip->col == col && dip->row == row) {
            return dip;
        }
        if (!dip->active && free_slot == NULL) {
            free_slot = dip;
        }
    }
    if (free_slot != NULL) {
        *free_slot = (PresentDip){ .active = true, .col = col, .row = row };
    }
    return free_slot;
}

/* Puts `weight` px of load on every floating present `body` stands on. */
static void load_presents(Fx *fx, const Game *game, Rect body, float weight)
{
    int first, last, row;
    if (!underfoot(fx, &game->map, body, &first, &last, &row)) {
        return;
    }
    for (int col = first; col <= last; col++) {
        if (!fx_present_floats(&game->map, col, row)) {
            continue;
        }
        PresentDip *dip = dip_for(fx, col, row);
        if (dip == NULL) {
            continue;
        }
        if (!dip->loaded && !dip->was_loaded) {
            dip->vel += DIP_LANDING_KICK;   /* stepping on is a little push */
        }
        dip->loaded = true;
        dip->target = dip->target > weight ? dip->target : weight;
    }
}

/*
 * Floating presents hover, give off a faint wisp of smoke in their colour
 * (from just above the box, rising), and sink a little under Bernie's weight
 * or a penguin's (heavier if taller), springing back when it steps off.
 */
static void observe_presents(Fx *fx, const Game *game)
{
    for (int i = 0; i < FX_MAX_DIPS; i++) {
        fx->dips[i].was_loaded = fx->dips[i].loaded;
        fx->dips[i].loaded = false;
        fx->dips[i].target = 0.0f;
    }
    const Player *player = &game->player;
    if (player->on_ground) {
        load_presents(fx, game, body_rect(&player->body), DIP_WEIGHT_PX);
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &game->enemies.items[i];
        if (enemy->active && enemy->state != ENEMY_FLYING) {
            load_presents(fx, game, body_rect(&enemy->body),
                          DIP_WEIGHT_PX * enemy->body.size.y / PLAYER_HEIGHT);
        }
    }
    for (int i = 0; i < FX_MAX_DIPS; i++) {
        PresentDip *dip = &fx->dips[i];
        if (!dip->active) {
            continue;
        }
        const float accel = DIP_STIFFNESS * (dip->target - dip->depth) -
                            DIP_DAMPING * dip->vel;
        dip->vel += accel * TICK_DT;
        dip->depth += dip->vel * TICK_DT;
        dip->calm += (dip->loaded ? DIP_CALM_PER_S : -DIP_CALM_PER_S) * TICK_DT;
        dip->calm = dip->calm < 0.0f ? 0.0f : (dip->calm > 1.0f ? 1.0f : dip->calm);
        const bool broken = tilemap_get(&game->map, dip->col, dip->row) != TILE_PRESENT;
        if (broken || (!dip->loaded && dip->calm <= 0.0f &&
                       fabsf(dip->depth) < 0.03f && fabsf(dip->vel) < 0.5f)) {
            dip->active = false;
        }
    }

    /* Smoke: each floating present on screen lets a wisp go now and then. */
    const int first = (int)floorf((game->camera.x - 16.0f) / (float)TILE_SIZE);
    const int last = (int)floorf((game->camera.x + (float)game->view_w + 16.0f) /
                                 (float)TILE_SIZE);
    for (int col = first < 0 ? 0 : first; col <= last && col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            if (!fx_present_floats(&game->map, col, row)) {
                continue;
            }
            const float period = SMOKE_PERIOD_S * hover_period(col, row) / HOVER_PERIOD_S;
            const float offset = hover_phase(col, row);
            const float then = (fx->time - TICK_DT) / period + offset;
            const float now = fx->time / period + offset;
            if ((int)floorf(then) == (int)floorf(now)) {
                continue;
            }
            const int variant = tile_variant(col, row, PRESENT_VARIANTS);
            emit(fx, PARTICLE_SMOKE, (Tint)(TINT_BOX_0 + variant),
                 vec2((float)(col * TILE_SIZE + TILE_SIZE / 2) +
                          rng_float(&fx->rng, -3.0f, 3.0f),
                      (float)(row * TILE_SIZE) + fx_present_lift(fx, col, row)),
                 vec2(rng_float(&fx->rng, -2.0f, 2.0f),
                      -SMOKE_RISE_PX_S * rng_float(&fx->rng, 0.8f, 1.2f)),
                 rng_float(&fx->rng, 1.6f, 2.2f));
        }
    }
}

/* The goal's star throws off a gold twinkle now and then. */
static void observe_goal(Fx *fx, const Game *game)
{
    if (!game->has_goal) {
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
        const float top = (float)((game->goal_row - LEVEL_GOAL_POLE_ROWS) *
                                  TILE_SIZE);
        emit(fx, PARTICLE_SPARKLE, TINT_GOLD,
             vec2(x + rng_float(&fx->rng, -9.0f, 9.0f),
                  top + rng_float(&fx->rng, 0.0f, 9.0f)),
             vec2(0.0f, -6.0f), rng_float(&fx->rng, 0.5f, 0.8f));
    }
}

/* ---- Sky ----------------------------------------------------------------- */

#define SHOOTING_STAR_LIFE_S    0.75f

static void update_shooting_star(Fx *fx)
{
    ShootingStar *s = &fx->shooting_star;

    if (s->active) {
        s->age += TICK_DT;
        s->pos.x += s->vel.x * TICK_DT;
        s->pos.y += s->vel.y * TICK_DT;
        s->active = s->age < SHOOTING_STAR_LIFE_S;
    } else if (fx->time >= fx->next_star_time) {
        s->active = true;
        s->age = 0.0f;
        s->pos = vec2(rng_float(&fx->rng, 0.35f, 0.95f) * (float)fx->view_w,
                      rng_float(&fx->rng, 6.0f, 50.0f));
        s->vel = vec2(-rng_float(&fx->rng, 150.0f, 210.0f),
                      rng_float(&fx->rng, 35.0f, 70.0f));
        fx->next_star_time = fx->time + rng_float(&fx->rng, 9.0f, 24.0f);
    }
}

/* ---- Public API ---------------------------------------------------------- */

static void update_flakes(Fx *fx)
{
    const float width = (float)fx->view_w;

    for (int i = 0; i < fx->flake_count; i++) {
        Flake *f = &fx->flakes[i];
        const float sway = sinf(fx->time * FLAKE_SWAY_RATE + f->phase);
        f->x += (FLAKE_WIND_PX_S + sway * FLAKE_SWAY_PX_S) * TICK_DT *
                (0.5f + 0.25f * (float)f->layer);
        f->y += k_flake_fall[f->layer] * TICK_DT;
        if (f->y >= (float)SCREEN_H) {
            f->y -= (float)SCREEN_H;
            f->x = rng_float(&fx->rng, 0.0f, width);
        }
        if (f->x >= width) {
            f->x -= width;
        } else if (f->x < 0.0f) {
            f->x += width;
        }
    }
}

static void update_particles(Fx *fx)
{
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        Particle *p = &fx->particles[i];
        if (!p->active) {
            continue;
        }
        p->age += TICK_DT;
        if (p->age >= p->life) {
            p->active = false;
            continue;
        }
        switch (p->kind) {
        case PARTICLE_PUFF:
            p->vel.x *= 0.93f;
            p->vel.y = p->vel.y * 0.93f - 14.0f * TICK_DT;  /* drifts up */
            break;
        case PARTICLE_BREATH:
            p->vel.x *= 0.985f;
            p->vel.y *= 0.99f;
            break;
        case PARTICLE_SPARKLE:
            p->vel.x *= 0.94f;
            p->vel.y = p->vel.y * 0.94f + 60.0f * TICK_DT;
            break;
        case PARTICLE_FLECK:
            p->vel.x *= 0.98f;
            p->vel.y += 260.0f * TICK_DT;
            break;
        case PARTICLE_SMOKE:
            p->vel.x = p->vel.x * 0.99f +
                       sinf(p->age * 3.1f + p->pos.y) * 2.5f * TICK_DT;
            p->vel.y *= 0.995f;
            break;
        }
        p->pos.x += p->vel.x * TICK_DT;
        p->pos.y += p->vel.y * TICK_DT;
    }
}

void fx_init(Fx *fx, int view_w, uint32_t seed)
{
    memset(fx, 0, sizeof *fx);
    fx->view_w = view_w < MIN_SCREEN_W ? MIN_SCREEN_W : view_w;
    rng_seed(&fx->rng, seed ^ 0xf10c5eedu);

    int count = FLAKES_PER_256_PX * fx->view_w / MIN_SCREEN_W;
    count = count > FX_MAX_FLAKES ? FX_MAX_FLAKES : count;
    fx->flake_count = count;
    for (int i = 0; i < count; i++) {
        fx->flakes[i] = (Flake){
            rng_float(&fx->rng, 0.0f, (float)fx->view_w),
            rng_float(&fx->rng, 0.0f, (float)SCREEN_H),
            rng_float(&fx->rng, 0.0f, 6.2831853f),
            flake_layer_for(i) };
    }
    fx->next_star_time = rng_float(&fx->rng, 3.0f, 8.0f);
    bernie_anim_init(&fx->bernie, seed);
}

float fx_wind(const Fx *fx, int index)
{
    const float phase = (float)index * 2.399f;      /* each in a phase of its own */
    return SNOWMAN_WIND_MEAN +
           SNOWMAN_WIND_GUST * (0.6f * sinf(fx->time * 1.1f + phase) +
                                0.4f * sinf(fx->time * 2.9f + phase * 1.7f));
}

/* Blows every snowman's scarf on one tick. */
static void update_snowman_scarves(Fx *fx, const Game *game)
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

/*
 * What a snowman's moments look like: red sparks and a puff as it wakes, dust
 * as it lands, flying chips of snow where its hand digs, glints when the ball is
 * packed, a burst of snow as it lets go, wisps of red smoke as its eyes die. An
 * angry one snorts steam and sheds the odd ember.
 */
static void observe_snowmen(Fx *fx, const Game *game)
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
        const Vec2 eyes = vec2(head.x + dir * 1.0f, head.y - 1.0f);

        if (sm->events & SNOWMAN_EVENT_WAKE) {
            emit_burst(fx, PARTICLE_SPARKLE, sparks, 2, eyes, 12, 100.0f, 0.65f);
            emit_dust(fx, feet, 3, 30.0f, 12.0f);
        }
        if (sm->events & SNOWMAN_EVENT_LAND) {
            emit_dust(fx, feet, 4, 46.0f, 14.0f);
            emit_burst(fx, PARTICLE_FLECK, snow_only, 1, vec2(feet.x, feet.y - 2.0f),
                       6, 80.0f, 0.5f);
        }
        if (sm->events & SNOWMAN_EVENT_SCOOP) {
            for (int k = 0; k < 3; k++) {
                emit(fx, PARTICLE_FLECK, TINT_SNOW,
                     vec2(hand.x + rng_float(&fx->rng, -2.0f, 2.0f), hand.y),
                     vec2(dir * rng_float(&fx->rng, 10.0f, 55.0f),
                          -rng_float(&fx->rng, 45.0f, 115.0f)),
                     rng_float(&fx->rng, 0.3f, 0.5f));
            }
            emit(fx, PARTICLE_PUFF, TINT_SNOW, vec2(hand.x, hand.y - 1.0f),
                 vec2(dir * rng_float(&fx->rng, 6.0f, 18.0f),
                      -rng_float(&fx->rng, 4.0f, 12.0f)),
                 rng_float(&fx->rng, 0.22f, 0.32f));
        }
        if (sm->events & SNOWMAN_EVENT_PACKED) {
            emit_burst(fx, PARTICLE_SPARKLE, glints, 2, ball, 6, 60.0f, 0.5f);
        }
        if (sm->events & SNOWMAN_EVENT_THROW) {
            for (int k = 0; k < 4; k++) {
                emit(fx, PARTICLE_PUFF, TINT_SNOW, ball,
                     vec2(dir * rng_float(&fx->rng, 40.0f, 110.0f),
                          rng_float(&fx->rng, -30.0f, 20.0f)),
                     rng_float(&fx->rng, 0.2f, 0.34f));
            }
            emit_dust(fx, feet, 2, 30.0f, 10.0f);
        }
        /* Seething: snorts of steam from the nose, an ember now and then. */
        if (sm->eyes > 0.8f) {
            const int tick = (int)(fx->time * 60.0f) + i * 11;
            if (tick % 41 == 0) {
                emit(fx, PARTICLE_BREATH, TINT_SNOW,
                     vec2(head.x + dir * 9.0f, head.y + 2.0f),
                     vec2(dir * rng_float(&fx->rng, 10.0f, 22.0f),
                          -rng_float(&fx->rng, 2.0f, 8.0f)),
                     rng_float(&fx->rng, 0.5f, 0.8f));
            }
            if (tick % 47 == 0) {
                emit(fx, PARTICLE_SPARKLE, TINT_RED,
                     vec2(eyes.x + dir * (tick % 2 ? 4.0f : -3.0f), eyes.y - 1.0f),
                     vec2(rng_float(&fx->rng, -8.0f, 8.0f),
                          -rng_float(&fx->rng, 10.0f, 24.0f)),
                     rng_float(&fx->rng, 0.3f, 0.5f));
            }
        }
    }
}

/*
 * ---- Gold coins ---------------------------------------------------------------
 * A coin leaves the present in a flash of gold glitter, trails sparkles while it
 * is in the air, kicks up a glint and a puff at each bounce, and goes with a
 * little pop of sparkles when its time is up. One Bernie takes bursts into
 * sparkles and then flies, spinning, up to the money counter in the corner
 * (with the glints trailing it), where it lands with a flash: only then does the
 * counter count it (money_shown), swelling a little as it does.
 */
#define COIN_FLY_SECONDS       0.62f
#define COIN_FLY_STAGGER       0.07f    /* between coins taken in the same tick */
#define MONEY_POP_FADE         3.6f     /* per second: the counter swells for ~0.28 s */
#define COIN_TRAIL_SPEED       70.0f

/* Where the flight of a coin has got to, and which way it is going. */
bool fx_flyer_position(const Fx *fx, const MoneyFlyer *flyer, Vec2 *out)
{
    if (!flyer->active || flyer->age < 0.0f) {
        return false;
    }
    const float t = fminf(flyer->age / flyer->life, 1.0f);
    const HudMoney hud = hud_money_layout(fx->view_w, fx->money_shown, HUD_SCALE);
    const Vec2 to = vec2((float)hud.dollar_cx, (float)hud.dollar_cy);
    /* It hangs a moment, then whips in: slow out of the gate, quick at the end. */
    const float e = powf(t, 2.3f);
    /* The path swings out to one side and arches up, closing on the counter. */
    const float arch = sinf(3.14159265f * t) * (1.0f - t * 0.4f);
    out->x = flyer->from.x + (to.x - flyer->from.x) * e +
             flyer->bend * arch * 26.0f;
    out->y = flyer->from.y + (to.y - flyer->from.y) * e - arch * 34.0f;
    return true;
}

static void observe_coins(Fx *fx, const Game *game)
{
    static const Tint gold[3] = { TINT_GOLD, TINT_SNOW, TINT_GOLD };
    int taken_now = 0;

    for (int i = 0; i < MAX_COINS; i++) {
        const Coin *coin = &game->coins.items[i];
        if (!coin->active) {
            /* Gone without being taken: its time was up. */
            if (fx->coin_was_active[i] && !fx->coin_was_taken[i]) {
                emit_burst(fx, PARTICLE_SPARKLE, gold, 3, fx->coin_last[i], 5, 55.0f,
                           0.5f);
            }
            fx->coin_was_active[i] = false;
            fx->coin_was_taken[i] = false;
            continue;
        }
        const Vec2 mid = vec2(coin->body.pos.x + coin->body.size.x / 2.0f,
                              coin->body.pos.y + coin->body.size.y / 2.0f);
        const Vec2 feet = vec2(mid.x, coin->body.pos.y + coin->body.size.y);

        if (coin->age <= 1.5f * TICK_DT) {          /* out of the present just now */
            fx->coin_bounces[i] = 0;
            fx->coin_trail[i] = 0;
            fx->coin_was_taken[i] = false;
            emit_burst(fx, PARTICLE_SPARKLE, gold, 3, mid, 5, 120.0f, 0.55f);
            emit_burst(fx, PARTICLE_FLECK, gold, 3, mid, 3, 90.0f, 0.5f);
        }
        if (coin->taken && !fx->coin_was_taken[i]) {
            emit_burst(fx, PARTICLE_SPARKLE, gold, 3, mid, 8, 130.0f, 0.5f);
            for (int k = 0; k < FX_MAX_FLYERS; k++) {
                if (!fx->flyers[k].active) {
                    fx->flyers[k] = (MoneyFlyer){
                        true,
                        vec2(mid.x - game->camera.x, mid.y),
                        COIN_FLY_STAGGER * (float)taken_now,
                        0.0f,
                        COIN_FLY_SECONDS * rng_float(&fx->rng, 0.9f, 1.1f),
                        rng_float(&fx->rng, 0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f };
                    fx->flyers[k].age = -fx->flyers[k].delay;
                    taken_now++;
                    break;
                }
            }
            /* (Every flyer busy: update_money lets the counter catch up.) */
        }
        if (coin->bounces > fx->coin_bounces[i] && !coin->taken) {
            const float strength = fx->coin_bounces[i] == 0 ? 1.0f : 0.6f;
            fx->coin_bounces[i] = (uint8_t)coin->bounces;
            emit_burst(fx, PARTICLE_SPARKLE, gold, 3, feet, 2 + (int)(2.0f * strength),
                       70.0f * strength, 0.38f);
            emit_dust(fx, feet, strength > 0.9f ? 2 : 1, 22.0f * strength,
                      10.0f * strength);
        }
        /* In the air a coin leaves a twinkling trail. */
        const float speed = sqrtf(coin->body.vel.x * coin->body.vel.x +
                                  coin->body.vel.y * coin->body.vel.y);
        if (!coin->resting && !coin->taken && speed > COIN_TRAIL_SPEED &&
            fx->coin_trail[i]++ % 2 == 0) {
            emit(fx, PARTICLE_SPARKLE, TINT_GOLD,
                 vec2(mid.x + rng_float(&fx->rng, -2.0f, 2.0f),
                      mid.y + rng_float(&fx->rng, -2.0f, 2.0f)),
                 vec2(rng_float(&fx->rng, -10.0f, 10.0f),
                      rng_float(&fx->rng, -12.0f, 4.0f)),
                 rng_float(&fx->rng, 0.2f, 0.32f));
        }
        fx->coin_was_active[i] = true;
        fx->coin_was_taken[i] = coin->taken;
        fx->coin_last[i] = mid;
    }
}

/* The counter lags the coins: each lands, and only then is it counted. */
static void update_money(Fx *fx, const Game *game)
{
    bool any = false;
    for (int i = 0; i < FX_MAX_FLYERS; i++) {
        MoneyFlyer *flyer = &fx->flyers[i];
        if (!flyer->active) {
            continue;
        }
        any = true;
        flyer->age += TICK_DT;
        if (flyer->age >= flyer->life) {
            flyer->active = false;
            if (fx->money_shown < game->money) {
                fx->money_shown += COIN_VALUE;
            }
            fx->money_pop = 1.0f;
        }
    }
    fx->money_pop = fmaxf(fx->money_pop - MONEY_POP_FADE * TICK_DT, 0.0f);
    /* Nothing in the air: the counter must read the truth (a new game, a flyer
     * lost to a full table), and it never reads more than he has. */
    if ((!any && fx->money_shown != game->money) || fx->money_shown > game->money) {
        if (fx->money_shown < game->money) {
            fx->money_pop = 1.0f;
        }
        fx->money_shown = game->money;
    }
}

void fx_update(Fx *fx, const Game *game)
{
    fx->time += TICK_DT;

    /* A death or a new level is a cut: leave nothing hanging in mid-air. */
    if (!fx->seen || game->deaths != fx->last_deaths ||
        game->levels_completed != fx->last_levels) {
        memset(fx->particles, 0, sizeof fx->particles);
        memset(fx->last_projectile, 0, sizeof fx->last_projectile);
        memset(fx->trail_ticks, 0, sizeof fx->trail_ticks);
        memset(fx->dips, 0, sizeof fx->dips);
        fx->boom_trail_len = 0;
        fx->boom_ticks = 0;
        fx->boom_item_standing = game->boomerang_item.active;
        fx->boom_was_throwing = false;
        memset(fx->snow_scarves, 0, sizeof fx->snow_scarves);
        for (int i = 0; i < MAX_CANES; i++) {
            fx->cane_standing[i] = game->canes.items[i].active;
        }
        for (int i = 0; i < MAX_ENEMIES; i++) {
            fx->enemy_state[i] = enemy_state_of(&game->enemies.items[i]);
        }
        fx->was_on_ground = game->player.on_ground;
        fx->last_vy = 0.0f;
        fx->last_walk_distance = game->player.walk_distance;
        fx->last_deaths = game->deaths;
        fx->last_levels = game->levels_completed;
        fx->seen = true;
    }

    fx->bernie.wind = fx_wind(fx, 1000) * BERNIE_WIND_SHARE;
    fx->bernie.ripple = BERNIE_BREEZE_RIPPLE;
    bernie_anim_update(&fx->bernie, &game->player);
    update_snowman_scarves(fx, game);
    update_flakes(fx);
    update_shooting_star(fx);
    update_particles(fx);
    observe_player(fx, game);
    observe_projectiles(fx, game);
    observe_debris(fx, game);
    observe_canes(fx, game);
    observe_boomerang(fx, game);
    observe_enemies(fx, game);
    observe_presents(fx, game);
    observe_goal(fx, game);
    observe_snowmen(fx, game);
    observe_coins(fx, game);
    update_money(fx, game);
}
