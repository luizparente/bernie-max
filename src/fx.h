/*
 * fx.h - Purely visual effects: falling snow, dust puffs, sparkles, shooting
 * stars.
 *
 * This module only ever *reads* a Game. It owns its own random generator and
 * never feeds anything back, so the simulation (and its tests and replays)
 * behave exactly the same with or without it. It contains no SDL: the
 * renderer draws whatever is in here.
 *
 * Every effect is built from whole-pixel pieces on purpose; the renderer
 * draws them as square pixels, so the arcade look is kept.
 */
#ifndef BERNIE_FX_H
#define BERNIE_FX_H

#include <stdbool.h>
#include <stdint.h>

#include "bernie_anim.h"
#include "candycane.h"
#include "game.h"
#include "geometry.h"
#include "projectile.h"
#include "rng.h"
#include "tilestyle.h"

enum {
    FX_MAX_FLAKES = 192,
    FX_MAX_PARTICLES = 160,
    FX_FLAKE_LAYERS = 3     /* far, middle, near: slower and fainter when far */
};

typedef struct Flake {
    float x;        /* in the wrapping span [0, view_w) */
    float y;        /* in [0, SCREEN_H) */
    float phase;    /* sway offset, radians */
    int layer;      /* 0 far .. FX_FLAKE_LAYERS-1 near */
} Flake;

typedef enum ParticleKind {
    PARTICLE_PUFF,      /* a ball of snow dust that swells and fades */
    PARTICLE_BREATH,    /* a pale vapour puff in the cold air */
    PARTICLE_SPARKLE,   /* a twinkling cross, tinted by `tint` */
    PARTICLE_FLECK      /* a bit of snow thrown by a burst; falls */
} ParticleKind;

/* What colour a sparkle takes; the renderer owns the actual values. */
typedef enum Tint {
    TINT_SNOW,
    TINT_GOLD,
    TINT_RED,
    TINT_GREEN,
    TINT_ICE,
    TINT_COUNT
} Tint;

typedef struct Particle {
    bool active;
    ParticleKind kind;
    Tint tint;
    Vec2 pos;       /* world pixels */
    Vec2 vel;       /* px/s */
    float age;      /* seconds */
    float life;     /* seconds until it is gone */
} Particle;

typedef struct ShootingStar {
    bool active;
    Vec2 pos;       /* screen pixels */
    Vec2 vel;       /* px/s */
    float age;
} ShootingStar;

typedef struct Fx {
    BernieAnim bernie;                  /* his frame and his scarf */
    float time;                         /* seconds since the effects began */
    int view_w;
    Rng rng;
    Flake flakes[FX_MAX_FLAKES];
    int flake_count;
    Particle particles[FX_MAX_PARTICLES];
    int next_particle;                  /* ring cursor: oldest is replaced */
    ShootingStar shooting_star;
    float next_star_time;

    /* What was seen last tick, to tell when something just happened. */
    bool seen;                          /* false until the first update */
    bool was_on_ground;
    float last_vy;                      /* vertical speed before landing */
    float last_walk_distance;
    float breath_timer;
    int skid_ticks;
    bool was_somersault;                /* spinning last tick */
    int spin_ticks;
    float goal_timer;
    int last_deaths;
    int last_levels;
    ProjectileState last_projectile[MAX_PROJECTILES];
    bool cane_standing[MAX_CANES];      /* which canes stood last tick */
    int8_t enemy_state[MAX_ENEMIES];    /* each penguin's EnemyState last tick, -1 if none */
    uint8_t debris_look[MAX_DEBRIS];    /* wrapping a shattered present wore */
    int trail_ticks[MAX_PROJECTILES];
} Fx;

/* Starts the effects for a screen `view_w` pixels wide, from `seed`. */
void fx_init(Fx *fx, int view_w, uint32_t seed);

/* Observes the game after one simulation tick and advances every effect. */
void fx_update(Fx *fx, const Game *game);

int fx_particle_count(const Fx *fx);

/* The present variant (see tilestyle.h) debris piece `index` came from. */
int fx_debris_look(const Fx *fx, int index);

/* How far through its life a particle is, 0 (new) to 1 (about to vanish). */
float particle_progress(const Particle *particle);

/* Horizontal parallax of each snow layer, as a share of camera movement. */
float fx_flake_parallax(int layer);

#endif /* BERNIE_FX_H */
