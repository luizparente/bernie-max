#include "projectile.h"

#include <string.h>

#include "config.h"
#include "mathutil.h"

void projectile_pool_clear(ProjectilePool *pool)
{
    memset(pool, 0, sizeof *pool);
}

static Projectile *find_free_slot(ProjectilePool *pool)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (pool->items[i].state == PROJECTILE_INACTIVE) {
            return &pool->items[i];
        }
    }
    return NULL;
}

bool projectile_spawn(ProjectilePool *pool, const TileMap *map, Vec2 pos,
                      Facing dir)
{
    Projectile *slot = find_free_slot(pool);
    if (slot == NULL) {
        return false;
    }

    memset(slot, 0, sizeof *slot);
    slot->state = PROJECTILE_FLYING;
    slot->body.pos = pos;
    slot->body.size = (Vec2){ SNOWBALL_SIZE, SNOWBALL_SIZE };
    slot->body.vel = (Vec2){ (float)dir * SNOWBALL_SPEED, SNOWBALL_START_VY };

    if (tilemap_rect_is_blocked(map, body_rect(&slot->body))) {
        slot->state = PROJECTILE_BURST;
        slot->body.vel = (Vec2){ 0.0f, 0.0f };
    }
    return true;
}

int projectile_pool_flying_count(const ProjectilePool *pool)
{
    int count = 0;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        count += pool->items[i].state == PROJECTILE_FLYING;
    }
    return count;
}

static void burst(Projectile *projectile)
{
    projectile->state = PROJECTILE_BURST;
    projectile->timer = 0.0f;
    projectile->body.vel = (Vec2){ 0.0f, 0.0f };
}

static void update_flying(Projectile *projectile, const TileMap *map)
{
    Body *body = &projectile->body;

    projectile->timer += TICK_DT;
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT,
                       SNOWBALL_MAX_FALL);

    const Contacts contacts = physics_move(map, body, TICK_DT);

    if (body->pos.y > tilemap_pixel_height(map)) {
        projectile->state = PROJECTILE_INACTIVE;    /* fell into a pit */
    } else if (contacts.left || contacts.right || contacts.top ||
               projectile->timer >= SNOWBALL_LIFETIME) {
        burst(projectile);
    } else if (contacts.bottom) {
        body->vel.y = -SNOWBALL_BOUNCE_SPEED;
    }
}

static void update_burst(Projectile *projectile)
{
    projectile->timer += TICK_DT;
    if (projectile->timer >= SNOWBALL_BURST_TIME) {
        projectile->state = PROJECTILE_INACTIVE;
    }
}

void projectile_pool_update(ProjectilePool *pool, const TileMap *map)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *projectile = &pool->items[i];
        if (projectile->state == PROJECTILE_FLYING) {
            update_flying(projectile, map);
        } else if (projectile->state == PROJECTILE_BURST) {
            update_burst(projectile);
        }
    }
}

void projectile_pool_cull(ProjectilePool *pool, float left, float right)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *projectile = &pool->items[i];
        const float x = projectile->body.pos.x;
        if (projectile->state != PROJECTILE_INACTIVE &&
            (x + projectile->body.size.x < left || x > right)) {
            projectile->state = PROJECTILE_INACTIVE;
        }
    }
}
