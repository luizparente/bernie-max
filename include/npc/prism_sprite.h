/*
 * prism_sprite.h - The Prism Sprites of the Snow Queen's Halls: a floating cluster of crystal shards round a faceted core that throws rainbow light, with a pair of small fierce eyes.
 *
 * It orbits its place by the chandeliers and drifts along the ceiling. When he is below it within PRISM_SIGHT_PX it stops with a rising chime and a rose flash for PRISM_CHIME_TIME (the warning), then
 * fires a narrow beam in a straight line that sweeps a short arc (PRISM_SWEEP_RAD) over PRISM_FIRE_TIME and fades; a wall or floor stops it. The beam (or the sprite) shoves him. A blow flings it
 * (fling.h); the Icy Sword freezes it. No SDL.
 */
#ifndef BERNIE_PRISM_SPRITE_H
#define BERNIE_PRISM_SPRITE_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum PrismState {
    PRISM_ORBITING,
    PRISM_CHIMING,          /* the shards draw in and it flashes rose: the telegraph */
    PRISM_FIRING,
    PRISM_HURT,
    PRISM_FLUNG
} PrismState;

enum {
    PRISM_EVENT_TINKLE = 1,     /* its orbit comes round */
    PRISM_EVENT_CHIME = 2,
    PRISM_EVENT_FIRE = 4,
    PRISM_EVENT_STRUCK = 8,
    PRISM_EVENT_FROZEN = 16,
    PRISM_EVENT_THAWED = 32
};

/* The drawings, in the order of render/prism_sprite_art.c. */
enum {
    PRISM_FRAME_ORBIT = 0, PRISM_ORBIT_FRAMES = 6,
    PRISM_FRAME_CHIME = 6, PRISM_CHIME_FRAMES = 3,
    PRISM_FRAME_FIRE = 9, PRISM_FIRE_FRAMES = 4,
    PRISM_FRAME_HIT = 13, PRISM_HIT_FRAMES = 2,
    PRISM_FRAME_COUNT = 15
};

typedef struct PrismSprite {
    bool active;
    PrismState state;
    Body body;
    int facing;             /* -1 or +1 */
    float anim;             /* seconds alive: the orbit's phase */
    float timer;            /* seconds in the state, or flown (flung) */
    float beam_angle;       /* radians below level (+ down), while it fires */
    float frozen;           /* seconds of ice left (freeze.h) */
    Vec2 anchor;            /* the place it orbits */
    float aim;              /* the angle toward him when it chimed: the middle of the sweep */
    float rest;             /* seconds before it may fire again */
    uint8_t events;
} PrismSprite;

typedef struct PrismSpriteField {
    FlingScreen screen;
    PrismSprite items[MAX_PRISM_SPRITES];
} PrismSpriteField;

void prism_sprites_clear(PrismSpriteField *field);

/* Puts one with its core at `middle`. False when the field is full. */
bool prism_sprites_add(PrismSpriteField *field, Vec2 middle, Facing facing);

/* One tick. `him` is his box. */
void prism_sprites_update(PrismSpriteField *field, Rect him);

Rect prism_sprite_rect(const PrismSprite *sprite);

/* A blow on every sprite overlapping `area` flings it toward `dir`. How many. */
int prism_sprites_strike(PrismSpriteField *field, Rect area, int dir);
int prism_sprites_freeze(PrismSpriteField *field, Rect area);

/* Where the beam of one that is firing starts (its muzzle) and which way it goes. False when it is not firing. */
bool prism_sprite_beam(const PrismSprite *sprite, Vec2 *from, Vec2 *dir);

/* How far (px, at most PRISM_BEAM_LENGTH) a beam from (x, y) toward `dir` (a unit vector) runs before something solid. */
int prism_beam_reach(const TileMap *map, float x, float y, Vec2 dir);

/* The first sprite whose body or beam touches `body`, or -1; `push` (when not NULL) gets the way it shoves him. */
int prism_sprites_touching(const PrismSpriteField *field, const TileMap *map, Rect body, int *push);
int prism_sprites_count(const PrismSpriteField *field);

/* Which drawing it wears now (PRISM_FRAME_*). */
int prism_sprite_frame(const PrismSprite *sprite);

#endif /* BERNIE_PRISM_SPRITE_H */
