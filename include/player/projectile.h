/*
 * projectile.h - Bernie's snowballs, kept in a fixed-size pool.
 *
 * A snowball flies forward, level at first and sinking gently, and bursts on
 * whatever it hits, the ground included, or after a few seconds. It does not
 * bounce. A ball that bursts against a present breaks it, like a punch does.
 *
 * A thrown candy cane flies the same way, but instead of poofing it shatters
 * into pieces on whatever it hits (breaking a present on the way, like a ball).
 */
#ifndef BERNIE_PROJECTILE_H
#define BERNIE_PROJECTILE_H

#include "world/debris.h"
#include "core/geometry.h"
#include "world/physics.h"
#include "world/tilemap.h"
#include "core/tuning.h"

typedef enum ProjectileState {
    PROJECTILE_INACTIVE = 0,    /* free pool slot */
    PROJECTILE_FLYING,
    PROJECTILE_BURST            /* short poof animation, harmless */
} ProjectileState;

typedef enum ProjectileKind {
    PROJECTILE_SNOWBALL,
    PROJECTILE_CANE,
    PROJECTILE_FOE_BALL         /* a snowman's: heavier, arcs, breaks no presents */
} ProjectileKind;

typedef struct Projectile {
    ProjectileState state;
    ProjectileKind kind;
    Body body;
    float timer;    /* age while flying, time since impact while bursting */
    PassBand pass;  /* tiles it flies through (a snowman's own platform) */
    bool held;      /* hung still in stopped time (the Clocktower's watch): it cannot hit him */
} Projectile;

typedef struct ProjectilePool {
    Projectile items[MAX_PROJECTILES];
} ProjectilePool;

void projectile_pool_clear(ProjectilePool *pool);

/*
 * Launches a snowball whose top-left corner is `pos`, travelling in `dir`.
 * Returns false when the pool is full. A snowball created inside a wall
 * bursts immediately, breaking any present it is inside (the fragments go to
 * `debris`).
 */
bool projectile_spawn(ProjectilePool *pool, TileMap *map, DebrisPool *debris,
                      Vec2 pos, Facing dir);

/*
 * Throws a candy cane whose top-left corner is `pos` (its hitbox is
 * CANE_THROWN_SIZE square), travelling in `dir`. It never poofs: when it hits
 * something it is gone at once and its pieces are in `debris`. False when the
 * pool is full.
 */
bool projectile_spawn_cane(ProjectilePool *pool, TileMap *map,
                           DebrisPool *debris, Vec2 pos, Facing dir);

/*
 * A snowman's ball, its top-left corner at `pos`, launched with velocity `vel`
 * (px/s). Gravity is its own (SNOWMAN_BALL_GRAVITY). It bursts on anything it
 * touches without breaking presents, except for the tiles in `pass`, which it
 * flies through: the platform its snowman stands on. False when the pool is full.
 */
bool projectile_spawn_foe_ball(ProjectilePool *pool, Vec2 pos, Vec2 vel,
                               PassBand pass);

/*
 * Flying projectiles of `a` and `b` that overlap burst each other (a cane
 * shatters into `debris`); returns how many pairs met.
 */
int projectile_clash(ProjectilePool *a, ProjectilePool *b, DebrisPool *debris);

/* True when a free slot is left for another snowball. */
bool projectile_pool_has_room(const ProjectilePool *pool);

/* Number of snowballs currently flying (bursting ones do not count). */
int projectile_pool_flying_count(const ProjectilePool *pool);

/* Advances every active projectile by one tick; presents they burst against
 * are removed from `map` and shatter into `debris`. */
void projectile_pool_update(ProjectilePool *pool, TileMap *map,
                            DebrisPool *debris);

/*
 * Lets one flying projectile that overlaps `target` hit it: a snowball bursts,
 * a cane shatters into `debris`. Returns true and the direction it was
 * travelling (-1 or +1) in `dir`, or false when none touches `target`.
 */
bool projectile_strike(ProjectilePool *pool, Rect target, DebrisPool *debris,
                       int *dir);

/*
 * Spends the flying projectile in slot `index` of `pool` on a hit it has already made (a snowball bursts, a cane shatters into `debris`): for the rules that
 * test what a projectile reaches themselves (the village's creatures). False when the slot holds no flying projectile.
 */
bool projectile_spend(ProjectilePool *pool, int index, DebrisPool *debris);

/*
 * Removes every snowball lying wholly outside the world span [left, right].
 * In a scrolling level a ball can roll on far out of sight; this stops it
 * from holding one of the player's throws for good.
 */
void projectile_pool_cull(ProjectilePool *pool, float left, float right);

#endif /* BERNIE_PROJECTILE_H */
