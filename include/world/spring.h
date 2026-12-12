/*
 * spring.h - The gumdrop springs of Gingerbread Village.
 *
 * A candy coil under a gumdrop cap, standing on the street: landing on its cap from above (falling, or a somersault) flings him up again, much higher than a jump: the
 * GREEN one SPRING_LOW_BOOST_PERCENT of a jump's take-off speed (about 6.5 tiles), the RED one SPRING_HIGH_BOOST_PERCENT (about 11): the way up to a high roof. He walks
 * through one from the side without a thing happening. A spring squashes flat as it throws him and springs back over SPRING_SQUASH_TIME. Springs stand only where there
 * is SPRING_AIR_ROWS of open air over them (never in the tunnel), SPRING_GAP_MIN_COLS to SPRING_GAP_MAX_COLS apart, from a stream of their own. No SDL.
 */
#ifndef BERNIE_SPRING_H
#define BERNIE_SPRING_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

enum {
    SPRING_EVENT_BOUNCE = 1     /* it has just thrown him */
};

typedef struct Spring {
    bool active;
    bool tall;              /* the red one */
    Vec2 feet;              /* bottom middle */
    float squash;           /* seconds since it threw him; SPRING_SQUASH_TIME at rest */
    uint8_t events;
} Spring;

typedef struct SpringField {
    Spring items[MAX_SPRINGS];
} SpringField;

void springs_clear(SpringField *springs);

bool springs_add(SpringField *springs, Vec2 feet, bool tall);

/* On flat street three wide with SPRING_AIR_ROWS of open air, in columns `first_col`..`last_col`; from `seed`. Returns how many. */
int springs_place(SpringField *springs, const TileMap *map, uint32_t seed, int first_col, int last_col);

void springs_update(SpringField *springs);

/* The box of the cap: the top of the spring, what he lands on. */
Rect spring_cap(const Spring *spring);

/*
 * If `feet` (the bottom strip of his body) lands on a cap while he is falling (`vel_y` > 0), that spring squashes and the take-off speed it gives is returned (positive,
 * up); else 0.
 */
float springs_bounce(SpringField *springs, Rect feet, float vel_y);

int springs_count(const SpringField *springs);

/* 0 (sprung back, at its full height) .. 1 (squashed flat): how it looks now. */
float spring_squash(const Spring *spring);

#endif /* BERNIE_SPRING_H */
