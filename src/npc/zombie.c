/*
 * zombie.c - See zombie.h.
 */
#include "npc/zombie.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/freeze.h"

#define HAUL_PHASE_PER_PX 0.42f     /* radians of the crawl for each pixel hauled */
#define REACHED_PX 6.0f             /* this close to him it stops */

void zombies_clear(ZombieField *zombies)
{
    memset(zombies, 0, sizeof *zombies);
}

bool zombies_add(ZombieField *zombies, Vec2 feet, Facing facing)
{
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &zombies->items[i];
        if (z->active) {
            continue;
        }
        *z = (Zombie){ .active = true, .state = ZOMBIE_RISING, .facing = (int)facing, .next_groan = 0.4f, .events = ZOMBIE_EVENT_RISE };
        z->body.size = (Vec2){ ZOMBIE_WIDTH, ZOMBIE_HEIGHT };
        z->body.pos = (Vec2){ feet.x - ZOMBIE_WIDTH / 2.0f, feet.y - ZOMBIE_HEIGHT };
        return true;
    }
    return false;
}

Rect zombie_rect(const Zombie *zombie)
{
    const float shows = maxf(zombie->rise, 0.2f) * zombie->body.size.y;
    return (Rect){ zombie->body.pos.x, zombie->body.pos.y + zombie->body.size.y - shows, zombie->body.size.x, shows };
}

/* Is there floor, and no wall, where its front would be after a step? */
static bool can_haul(const Zombie *z, const TileMap *map, float dx)
{
    const float front = z->body.pos.x + (dx > 0.0f ? z->body.size.x : 0.0f) + dx;
    const float feet = z->body.pos.y + z->body.size.y;
    const int col = (int)floorf(front / (float)TILE_SIZE);
    return tilemap_is_support(map, col, (int)floorf((feet + 1.0f) / (float)TILE_SIZE)) && !tilemap_is_solid(map, col, (int)floorf((feet - 2.0f) / (float)TILE_SIZE));
}

static void crawl(Zombie *z, const TileMap *map, Vec2 him)
{
    const float away = him.x - (z->body.pos.x + z->body.size.x / 2.0f);
    if (fabsf(away) <= REACHED_PX) {
        return;
    }
    z->facing = away < 0.0f ? -1 : 1;
    const float dx = (float)z->facing * ZOMBIE_SPEED * TICK_DT;
    if (!can_haul(z, map, dx)) {
        return;
    }
    const float before = z->crawl;
    z->body.pos.x += dx;
    z->crawl += fabsf(dx) * HAUL_PHASE_PER_PX;
    if (floorf(before / 3.14159265f) != floorf(z->crawl / 3.14159265f)) {
        z->events |= ZOMBIE_EVENT_HAUL;
    }
}

void zombies_update(ZombieField *zombies, const TileMap *map, Vec2 him)
{
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &zombies->items[i];
        if (!z->active) {
            continue;
        }
        const uint8_t began = z->clock == 0.0f ? (z->events & ZOMBIE_EVENT_RISE) : 0;       /* (its first tick still tells of the earth heaving) */
        z->events = began;
        if (z->state == ZOMBIE_FLUNG) {
            z->clock += TICK_DT;
            z->active = fling_step(&z->body, &z->timer, zombies->screen);
            continue;
        }
        bool thawed = false;
        if (freeze_tick(&z->frozen, &thawed)) {
            continue;
        }
        z->events |= thawed ? ZOMBIE_EVENT_THAWED : 0;
        z->clock += TICK_DT;
        if (z->state == ZOMBIE_SINKING) {
            z->rise -= TICK_DT / ZOMBIE_SINK_TIME;
            z->active = z->rise > 0.0f;
            continue;
        }
        z->next_groan -= TICK_DT;
        if (z->next_groan <= 0.0f) {
            z->next_groan = ZOMBIE_GROAN_GAP;
            z->events |= ZOMBIE_EVENT_GROAN;
        }
        if (z->state == ZOMBIE_RISING) {
            z->rise += TICK_DT / ZOMBIE_RISE_TIME;
            z->facing = him.x < z->body.pos.x + z->body.size.x / 2.0f ? -1 : 1;
            if (z->rise >= 1.0f) {
                z->rise = 1.0f;
                z->state = ZOMBIE_CRAWLING;
            }
            continue;
        }
        crawl(z, map, him);
    }
}

static bool strikable(const Zombie *z)
{
    return z->active && z->state != ZOMBIE_FLUNG && z->rise >= ZOMBIE_STRIKABLE_RISE;
}

int zombies_strike(ZombieField *zombies, Rect area, int dir)
{
    int struck = 0;
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &zombies->items[i];
        if (!strikable(z) || !rect_overlaps(area, zombie_rect(z))) {
            continue;
        }
        z->state = ZOMBIE_FLUNG;
        z->frozen = 0.0f;
        z->rise = 1.0f;                     /* torn out of the earth */
        z->timer = 0.0f;
        z->facing = -dir;
        z->body.vel = fling_launch(z->body.pos.x + z->body.size.x / 2.0f, dir, zombies->screen);
        z->events |= ZOMBIE_EVENT_STRUCK;
        struck++;
    }
    return struck;
}

int zombies_freeze(ZombieField *zombies, Rect area)
{
    int frozen = 0;
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &zombies->items[i];
        if (strikable(z) && rect_overlaps(area, zombie_rect(z)) && freeze_start(&z->frozen)) {
            z->events |= ZOMBIE_EVENT_FROZEN;
            frozen++;
        }
    }
    return frozen;
}

int zombies_touching(const ZombieField *zombies, Rect body)
{
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        const Zombie *z = &zombies->items[i];
        if (strikable(z) && z->state != ZOMBIE_SINKING && z->frozen <= 0.0f && z->rise >= ZOMBIE_HARMFUL_RISE && rect_overlaps(body, zombie_rect(z))) {
            return i;
        }
    }
    return -1;
}

void zombies_sink(ZombieField *zombies)
{
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        Zombie *z = &zombies->items[i];
        if (z->active && z->state != ZOMBIE_FLUNG && z->state != ZOMBIE_SINKING) {
            z->state = ZOMBIE_SINKING;
            z->frozen = 0.0f;
            z->events |= ZOMBIE_EVENT_SINK;
        }
    }
}

int zombies_count(const ZombieField *zombies)
{
    int count = 0;
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        count += zombies->items[i].active ? 1 : 0;
    }
    return count;
}
