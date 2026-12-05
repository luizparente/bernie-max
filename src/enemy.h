/*
 * enemy.h - Evil penguins.
 *
 * A penguin waddles about near where it stands and, once Bernie is in sight,
 * comes after him (slower than he runs). Anything that strikes one (see
 * enemies_strike()) throws it out of the screen in a long tumbling arc. It
 * does not die: it lands out of sight, is dazed for a moment, then walks back.
 * But struck again while it is still dazed it is banished: it is sent off the
 * screen in the same arc, ignoring walls, and is gone for good (it is only
 * back if the level is rebuilt).
 *
 * Every penguin has its own random size, within a threshold around Bernie's
 * (ENEMY_MIN_SCALE .. ENEMY_MAX_SCALE of his height), so some stand shorter
 * than him and some taller. The size is one of ENEMY_SIZES steps, which is
 * also what the renderer paints: whole-pixel sprites, never scaled.
 *
 * The level generator scatters them over flat open ground; where they go and
 * how big they are depend only on the level's seed. No SDL in here.
 */
#ifndef BERNIE_ENEMY_H
#define BERNIE_ENEMY_H

#include <stdbool.h>
#include <stdint.h>

#include "geometry.h"
#include "physics.h"
#include "tilemap.h"
#include "tuning.h"

typedef enum EnemyState {
    ENEMY_WALKING,      /* patrolling, or chasing Bernie */
    ENEMY_FLYING,       /* thrown: tumbling through the air, harmless */
    ENEMY_DAZED         /* landed after a throw: harmless for a moment */
} EnemyState;

typedef struct Enemy {
    bool active;
    EnemyState state;
    Body body;
    int size;               /* 0 (shortest) .. ENEMY_SIZES - 1 (tallest) */
    Facing facing;
    bool chasing;           /* it has seen Bernie */
    float timer;            /* flying: seconds in the air; dazed: seconds left */
    float walk_distance;    /* pixels walked, drives the waddle */
    float home_x;           /* the middle of its patrol */
    Vec2 safe;              /* where its feet last stood: where a fall puts it back */
    int thrown_dir;         /* which way it was last thrown (-1 or +1) */
    bool banished;          /* flying for good: it leaves and does not come back */
} Enemy;

typedef struct EnemyField {
    Enemy items[MAX_ENEMIES];
    float screen_left;      /* the world span on screen, to throw penguins */
    float screen_right;     /* ...out of it (equal: none is set) */
} EnemyField;

void enemies_clear(EnemyField *enemies);

/*
 * Tells the field which stretch of the world is on screen, [left, right]. A
 * struck penguin is thrown past the edge of it in the direction of the blow
 * (by ENEMY_THROW_MARGIN, at least ENEMY_MIN_RANGE), so it is out of sight
 * wherever the camera is, over flat ground. Without a screen it flies
 * ENEMY_DEFAULT_RANGE.
 */
void enemies_set_screen(EnemyField *enemies, float left, float right);

/* Box sizes for a size step (clamped to 0 .. ENEMY_SIZES - 1). */
float enemy_height(int size);
float enemy_width(int size);

/*
 * Scatters penguins over `map` between columns `first_col` and `last_col`,
 * from `seed`: flat open ground five tiles wide, ENEMY_GAP_MIN_COLS to
 * ENEMY_GAP_MAX_COLS apart, each a random size. Returns how many were placed.
 */
int enemies_place(EnemyField *enemies, const TileMap *map, uint32_t seed,
                  int first_col, int last_col);

/*
 * Puts one penguin of size step `size` with its feet at `feet` (bottom
 * middle of its box). Returns its index, or -1 when the field is full.
 */
int enemies_add(EnemyField *enemies, Vec2 feet, int size, Facing facing);

Rect enemy_rect(const Enemy *enemy);

/*
 * Advances every penguin one tick. `target` is Bernie's feet (bottom middle):
 * penguins that see him chase him, the others patrol. Penguins far from him
 * wait where they are, except those in the air.
 */
void enemies_update(EnemyField *enemies, const TileMap *map, Vec2 target);

/*
 * Throws every penguin whose box overlaps `area` (that is not already in the
 * air) out of the screen, toward `dir` (-1 or +1). One that was dazed is
 * banished instead. Returns how many.
 */
int enemies_strike(EnemyField *enemies, Rect area, int dir);

/* Throws penguin `index` toward `dir` (-1 or +1) if it can be struck now;
 * banishing it if it is dazed. */
bool enemies_throw(EnemyField *enemies, int index, int dir);

/* True when a penguin can be struck now: it is not already flying. */
bool enemy_can_be_struck(const Enemy *enemy);

/*
 * The walking penguin that touches `body` (the closest in x if several), or
 * -1. Flying and dazed ones are harmless, and a hit needs a little overlap
 * (ENEMY_BODY_INSET), not just a brush.
 */
int enemies_touching(const EnemyField *enemies, Rect body);

int enemies_count(const EnemyField *enemies);

#endif /* BERNIE_ENEMY_H */
