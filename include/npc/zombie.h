/*
 * zombie.h - The Grave Crawlers of the Cold Cemetery: "zombies that only have the upper half appear crawling out of the ground as Bernie and Claire walk around" (the user, 2026-12-22).
 *
 * One comes up where it is put: the earth heaves, a hand, then the trunk (RISING, ZOMBIE_RISE_TIME), and then it hauls itself along the ground toward him (CRAWLING), never over a pit or through a
 * wall. It can be struck once it shows (ZOMBIE_STRIKABLE_RISE) and hurts him once it is mostly out (ZOMBIE_HARMFUL_RISE). One blow of any kind throws it off the screen (fling.h); the Icy
 * Sword freezes it. When the Witch is beaten those she raised sink back into the earth (SINKING): nothing just disappears. No SDL.
 */
#ifndef BERNIE_ZOMBIE_H
#define BERNIE_ZOMBIE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

#define MAX_ZOMBIES 12

typedef enum ZombieState {
    ZOMBIE_RISING,
    ZOMBIE_CRAWLING,
    ZOMBIE_SINKING,
    ZOMBIE_FLUNG
} ZombieState;

enum {
    ZOMBIE_EVENT_RISE = 1,      /* the earth has just begun to heave */
    ZOMBIE_EVENT_GROAN = 2,
    ZOMBIE_EVENT_HAUL = 4,      /* a drag along the ground */
    ZOMBIE_EVENT_STRUCK = 8,
    ZOMBIE_EVENT_FROZEN = 16,
    ZOMBIE_EVENT_THAWED = 32,
    ZOMBIE_EVENT_SINK = 64
};

typedef struct Zombie {
    bool active;
    ZombieState state;
    Body body;              /* its foot on the ground line: body.pos.y + body.size.y */
    int facing;             /* -1 or +1 */
    float rise;             /* 0 under the earth .. 1 wholly out */
    float crawl;            /* the haul's phase, radians */
    float clock;
    float next_groan;
    float timer;            /* seconds flown */
    float frozen;
    uint8_t events;
} Zombie;

typedef struct ZombieField {
    FlingScreen screen;
    Zombie items[MAX_ZOMBIES];
} ZombieField;

void zombies_clear(ZombieField *zombies);

/* Puts one coming up with its foot at `feet`, turned `facing`. False when the field is full. */
bool zombies_add(ZombieField *zombies, Vec2 feet, Facing facing);

/* One tick; `him` is the feet of who it crawls after. */
void zombies_update(ZombieField *zombies, const TileMap *map, Vec2 him);

/* What of it is above the ground. */
Rect zombie_rect(const Zombie *zombie);

/* Throws every one whose box overlaps `area`, toward `dir`; how many. */
int zombies_strike(ZombieField *zombies, Rect area, int dir);

int zombies_freeze(ZombieField *zombies, Rect area);

/* The one that can hurt him now and touches `body`, or -1. */
int zombies_touching(const ZombieField *zombies, Rect body);

/* Every one still on its way or crawling goes back under. */
void zombies_sink(ZombieField *zombies);

int zombies_count(const ZombieField *zombies);

#endif /* BERNIE_ZOMBIE_H */
