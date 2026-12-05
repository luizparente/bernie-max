/*
 * projectile.h - Bernie's bouncing snowballs, kept in a fixed-size pool.
 *
 * Like Mario's fireballs: a snowball arcs forward, bounces along the floor
 * and bursts when it hits a wall or ceiling, or after a few seconds.
 */
#ifndef BERNIE_PROJECTILE_H
#define BERNIE_PROJECTILE_H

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
 * bursts immediately.
 */
bool projectile_spawn(ProjectilePool *pool, const TileMap *map, Vec2 pos,
                      Facing dir);

/* Number of snowballs currently flying (bursting ones do not count). */
int projectile_pool_flying_count(const ProjectilePool *pool);

/* Advances every active projectile by one tick. */
void projectile_pool_update(ProjectilePool *pool, const TileMap *map);

/*
 * Removes every snowball lying wholly outside the world span [left, right].
 * In a scrolling level a ball can roll on far out of sight; this stops it
 * from holding one of the player's throws for good.
 */
void projectile_pool_cull(ProjectilePool *pool, float left, float right);

#endif /* BERNIE_PROJECTILE_H */
