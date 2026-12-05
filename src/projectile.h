/*
 * projectile.h - Bernie's snowballs, kept in a fixed-size pool.
 *
 * A snowball flies forward, level at first and sinking gently, and bursts on
 * whatever it hits, the ground included, or after a few seconds. It does not
 * bounce. A ball that bursts against a present breaks it, like a punch does.
 */
#ifndef BERNIE_PROJECTILE_H
#define BERNIE_PROJECTILE_H

#include "debris.h"
#include "geometry.h"
#include "physics.h"
#include "tilemap.h"
#include "tuning.h"

typedef enum ProjectileState {
    PROJECTILE_INACTIVE = 0,    /* free pool slot */
    PROJECTILE_FLYING,
    PROJECTILE_BURST            /* short poof animation, harmless */
} ProjectileState;

typedef struct Projectile {
    ProjectileState state;
    Body body;
    float timer;    /* age while flying, time since impact while bursting */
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

/* True when a free slot is left for another snowball. */
bool projectile_pool_has_room(const ProjectilePool *pool);

/* Number of snowballs currently flying (bursting ones do not count). */
int projectile_pool_flying_count(const ProjectilePool *pool);

/* Advances every active projectile by one tick; presents they burst against
 * are removed from `map` and shatter into `debris`. */
void projectile_pool_update(ProjectilePool *pool, TileMap *map,
                            DebrisPool *debris);

/*
 * Removes every snowball lying wholly outside the world span [left, right].
 * In a scrolling level a ball can roll on far out of sight; this stops it
 * from holding one of the player's throws for good.
 */
void projectile_pool_cull(ProjectilePool *pool, float left, float right);

#endif /* BERNIE_PROJECTILE_H */
