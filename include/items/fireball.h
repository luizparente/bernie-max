/*
 * fireball.h - The Fire Lantern's fireball.
 *
 * It leaves his fist and flies dead level at FIREBALL_SPEED, the size of a snowball. It burns open every present it
 * crosses (the fragments go to `debris`), passes through every enemy (game_fireball.h knocks each out), and goes on
 * until it leaves the screen or meets something that cannot be broken: then it flares for FIREBALL_BURST_TIME and is
 * gone. There is only ever one: `fireball_present` says whether one still exists (flying or flaring), and while it
 * does no other can be launched. The state is one struct, not a pool, because of that rule. No SDL.
 */
#ifndef BERNIE_FIREBALL_H
#define BERNIE_FIREBALL_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "world/debris.h"
#include "world/tilemap.h"

/* What is flying: the Fire Lantern's flame, or the Peppermint Pop Cannon's disc (ricochets once, burns nothing) or charged swirl (shatters candy blocks), or the Ghost Bow's arrow (level and fast, opens chests, goes through creatures, sticks in a wall). */
typedef enum FireballKind {
    FIREBALL_FLAME = 0,
    FIREBALL_DISC,
    FIREBALL_SWIRL,
    FIREBALL_ARROW          /* the Ghost Bow's ghost arrow: fast, long and thin, through every creature, stuck in the first wall (BOW_ARROW_*) */
} FireballKind;

typedef enum FireballState {
    FIREBALL_NONE = 0,      /* there is none */
    FIREBALL_FLYING,
    FIREBALL_FLARE          /* it has met a wall: a flash, harmless */
} FireballState;

/* What happened to it in the last tick (bits of Fireball.events); 0 at rest. */
enum {
    FIREBALL_EVENT_LAUNCHED = 1,    /* it has just left his fist */
    FIREBALL_EVENT_BURNED = 2,      /* it burned a present open */
    FIREBALL_EVENT_STRUCK = 4,      /* it knocked an enemy out (set by game_fireball.c) */
    FIREBALL_EVENT_FLARED = 8,      /* it met something that cannot be broken */
    FIREBALL_EVENT_GONE = 16,       /* it left the screen */
    FIREBALL_EVENT_BOUNCED = 32     /* the disc met a wall and came back */
};

typedef struct Fireball {
    FireballState state;
    int dir;                /* -1 or +1: the way it flies */
    Vec2 pos;               /* its top-left corner */
    float age;              /* seconds since it left his fist; while flaring, since the flare began */
    bool fresh;             /* launched this tick: the first update only shows it */
    uint8_t events;         /* FIREBALL_EVENT_* of the last update */
    FireballKind kind;      /* flame (the lantern's), disc or swirl (the cannon's) */
    int bounces;            /* walls the disc has bounced off so far */
} Fireball;

void fireball_clear(Fireball *fireball);

/* Does one exist, flying or flaring? (The one-at-a-time rule.) */
bool fireball_present(const Fireball *fireball);

/* Is it flying (it can still hurt something)? */
bool fireball_flying(const Fireball *fireball);

/* Casts it from `origin` (its top-left corner) toward `dir` (-1 or +1). False, and nothing changes, when one exists. */
bool fireball_launch(Fireball *fireball, Vec2 origin, int dir);

/* The same for a flame, a disc or a swirl; `origin` is the top-left corner of a fireball-sized box, the swirl grows around its middle. */
bool fireball_launch_kind(Fireball *fireball, Vec2 origin, int dir, FireballKind kind);

/*
 * Advances it one tick. `screen_left` .. `screen_right` is the stretch of the world on screen: once it is wholly
 * outside it (by FIREBALL_EXIT_MARGIN_PX) it is gone. Presents it overlaps are burned open; an unbreakable solid tile
 * ends the flight. (The tick it was launched in it only shows the launch, in `events`.)
 */
void fireball_update(Fireball *fireball, TileMap *map, DebrisPool *debris, float screen_left, float screen_right);

/* The box it hits things with (the swirl's is larger). */
Rect fireball_rect(const Fireball *fireball);

#endif /* BERNIE_FIREBALL_H */
