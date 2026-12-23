#include "player/projectile.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"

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

/* Most tiles one snowball can touch at once: a 6px ball spans at most two. */
#define MAX_BROKEN_PER_BALL 4

/* Breaks the presents inside `area` and sprays their fragments. */
static void break_presents(TileMap *map, DebrisPool *debris, Rect area)
{
    TileCell broken[MAX_BROKEN_PER_BALL];
    const int count = tilemap_break_in_rect(map, area, broken,
                                            MAX_BROKEN_PER_BALL);
    for (int i = 0; i < count && i < MAX_BROKEN_PER_BALL; i++) {
        debris_burst_tile(debris, broken[i].col, broken[i].row,
                          broken[i].type);
    }
}

static void shatter_cane(Projectile *projectile, DebrisPool *debris)
{
    const Body *body = &projectile->body;
    (void)debris_burst_cane(debris,
                            (Vec2){ body->pos.x + body->size.x / 2.0f,
                                    body->pos.y + body->size.y / 2.0f });
    projectile->state = PROJECTILE_INACTIVE;
}

static bool spawn_kind(ProjectilePool *pool, TileMap *map, DebrisPool *debris,
                       Vec2 pos, Facing dir, ProjectileKind kind)
{
    Projectile *slot = find_free_slot(pool);
    if (slot == NULL) {
        return false;
    }

    const float size = kind == PROJECTILE_CANE ? CANE_THROWN_SIZE
                                               : SNOWBALL_SIZE;
    memset(slot, 0, sizeof *slot);
    slot->kind = kind;
    slot->state = PROJECTILE_FLYING;
    slot->body.pos = pos;
    slot->body.size = (Vec2){ size, size };
    slot->body.vel = (Vec2){ (float)dir * SNOWBALL_SPEED,
                             -SNOWBALL_SPEED * SNOWBALL_LAUNCH_SLOPE };

    if (tilemap_rect_is_blocked(map, body_rect(&slot->body))) {
        slot->body.vel = (Vec2){ 0.0f, 0.0f };
        break_presents(map, debris, body_rect(&slot->body));
        if (kind == PROJECTILE_CANE) {
            shatter_cane(slot, debris);
        } else {
            slot->state = PROJECTILE_BURST;
        }
    }
    return true;
}

bool projectile_spawn(ProjectilePool *pool, TileMap *map, DebrisPool *debris,
                      Vec2 pos, Facing dir)
{
    return spawn_kind(pool, map, debris, pos, dir, PROJECTILE_SNOWBALL);
}

bool projectile_spawn_foe_ball(ProjectilePool *pool, Vec2 pos, Vec2 vel,
                               PassBand pass)
{
    Projectile *slot = find_free_slot(pool);
    if (slot == NULL) {
        return false;
    }
    memset(slot, 0, sizeof *slot);
    slot->kind = PROJECTILE_FOE_BALL;
    slot->state = PROJECTILE_FLYING;
    slot->body.pos = pos;
    slot->body.size = (Vec2){ SNOWMAN_BALL_SIZE, SNOWMAN_BALL_SIZE };
    slot->body.vel = vel;
    slot->pass = pass;
    return true;
}

bool projectile_spawn_cane(ProjectilePool *pool, TileMap *map,
                           DebrisPool *debris, Vec2 pos, Facing dir)
{
    return spawn_kind(pool, map, debris, pos, dir, PROJECTILE_CANE);
}

bool projectile_pool_has_room(const ProjectilePool *pool)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (pool->items[i].state == PROJECTILE_INACTIVE) {
            return true;
        }
    }
    return false;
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

/* Breaks the presents on the side(s) of the ball that just hit something. */
static void break_presents_hit(TileMap *map, DebrisPool *debris,
                               const Body *body, Contacts contacts)
{
    const Vec2 p = body->pos;
    const Vec2 s = body->size;
    if (contacts.left) {
        break_presents(map, debris, (Rect){ p.x - 1.0f, p.y, 1.0f, s.y });
    }
    if (contacts.right) {
        break_presents(map, debris, (Rect){ p.x + s.x, p.y, 1.0f, s.y });
    }
    if (contacts.top) {
        break_presents(map, debris, (Rect){ p.x, p.y - 1.0f, s.x, 1.0f });
    }
    if (contacts.bottom) {
        break_presents(map, debris, (Rect){ p.x, p.y + s.y, s.x, 1.0f });
    }
}

static void update_flying(Projectile *projectile, TileMap *map,
                          DebrisPool *debris)
{
    Body *body = &projectile->body;

    const bool foe = projectile->kind == PROJECTILE_FOE_BALL;
    projectile->timer += TICK_DT;
    body->vel.y = foe ? minf(body->vel.y + SNOWMAN_BALL_GRAVITY * TICK_DT,
                             SNOWMAN_BALL_MAX_FALL)
                      : minf(body->vel.y + SNOWBALL_GRAVITY * TICK_DT,
                             SNOWBALL_MAX_FALL);

    const Contacts contacts = physics_move_through(map, body, TICK_DT,
                                                   projectile->pass);

    if (body->pos.y > tilemap_pixel_height(map)) {
        projectile->state = PROJECTILE_INACTIVE;    /* fell into a pit */
    } else if (contacts.left || contacts.right || contacts.top ||
               contacts.bottom || projectile->timer >= SNOWBALL_LIFETIME) {
        if (!foe) {
            break_presents_hit(map, debris, body, contacts);
        }
        if (projectile->kind == PROJECTILE_CANE) {
            shatter_cane(projectile, debris);   /* a cane breaks apart */
        } else {
            burst(projectile);  /* a snowball splats; it does not bounce */
        }
    }
}

static void update_burst(Projectile *projectile)
{
    projectile->timer += TICK_DT;
    if (projectile->timer >= SNOWBALL_BURST_TIME) {
        projectile->state = PROJECTILE_INACTIVE;
    }
}

void projectile_pool_update(ProjectilePool *pool, TileMap *map,
                            DebrisPool *debris)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *projectile = &pool->items[i];
        if (projectile->state == PROJECTILE_FLYING) {
            update_flying(projectile, map, debris);
        } else if (projectile->state == PROJECTILE_BURST) {
            update_burst(projectile);
        }
    }
}

bool projectile_strike(ProjectilePool *pool, Rect target, DebrisPool *debris,
                       int *dir)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *projectile = &pool->items[i];
        if (projectile->state != PROJECTILE_FLYING || projectile->held ||
            !rect_overlaps(body_rect(&projectile->body), target)) {
            continue;
        }
        *dir = projectile->body.vel.x < 0.0f ? -1 : 1;
        (void)projectile_spend(pool, i, debris);
        return true;
    }
    return false;
}

bool projectile_spend(ProjectilePool *pool, int index, DebrisPool *debris)
{
    if (index < 0 || index >= MAX_PROJECTILES || pool->items[index].state != PROJECTILE_FLYING) {
        return false;
    }
    Projectile *projectile = &pool->items[index];
    if (projectile->kind == PROJECTILE_CANE) {
        shatter_cane(projectile, debris);
    } else {
        burst(projectile);
    }
    return true;
}

int projectile_clash(ProjectilePool *a, ProjectilePool *b, DebrisPool *debris)
{
    int met = 0;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *pa = &a->items[i];
        if (pa->state != PROJECTILE_FLYING) {
            continue;
        }
        for (int j = 0; j < MAX_PROJECTILES; j++) {
            Projectile *pb = &b->items[j];
            if (pb->state != PROJECTILE_FLYING ||
                !rect_overlaps(body_rect(&pa->body), body_rect(&pb->body))) {
                continue;
            }
            Projectile *both[2] = { pa, pb };
            for (int k = 0; k < 2; k++) {
                if (both[k]->kind == PROJECTILE_CANE) {
                    shatter_cane(both[k], debris);
                } else {
                    burst(both[k]);
                }
            }
            met++;
            break;
        }
    }
    return met;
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
