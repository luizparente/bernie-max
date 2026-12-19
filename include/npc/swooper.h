/*
 * swooper.h - The Gravebat Swoopers of Abandoned Mine.
 *
 * A grave-pale bat that hangs upside down from the roof, wings folded about it like a shroud, until he passes beneath (within SWOOPER_TRIGGER_PX across): then its eyes FLASH for SWOOPER_ALERT_TIME
 * (a squeak announces the dive), and it SWOOPS in a wide arc (SWOOPER_DIVE_SPAN_PX across, down towards where he stands, never through the floor) and climbs back to the roof on the far side, where it hangs
 * again and rests SWOOPER_REST_TIME. It hurts only while it flies: asleep on the roof it is no more than eyes. Every blow flings it away on the penguin's arc (fling.h); the Icy Sword freezes it
 * where it hangs or flies. `swooper_pose` is the one answer to how it looks. No SDL.
 */
#ifndef BERNIE_SWOOPER_H
#define BERNIE_SWOOPER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"
#include "world/tilemap.h"

typedef enum SwooperState {
    SWOOPER_HANGING,        /* asleep on the roof, upside down */
    SWOOPER_ALERT,          /* the eyes flash: it has seen him */
    SWOOPER_DIVING,         /* the arc */
    SWOOPER_FLUNG           /* struck: thrown at once and out of the screen */
} SwooperState;

enum {
    SWOOPER_EVENT_ALERT = 1,        /* it has woken (the squeak) */
    SWOOPER_EVENT_DIVE = 2,         /* it lets go of the roof */
    SWOOPER_EVENT_FLAP = 4,         /* a wingbeat */
    SWOOPER_EVENT_PERCH = 8,        /* it has caught hold of the roof again */
    SWOOPER_EVENT_STRUCK = 16,
    SWOOPER_EVENT_FROZEN = 32,
    SWOOPER_EVENT_THAWED = 64
};

typedef struct Swooper {
    bool active;
    SwooperState state;
    Body body;              /* hanging, it is the box of the folded bat (its top at the roof) */
    float hang_x;           /* the middle of where it hangs now */
    float hang_y;           /* the top of the box when it hangs */
    float start_x;          /* the dive's start... */
    float end_x;            /* ...and where it climbs back to */
    float depth;            /* how far down the arc goes, px */
    float timer;            /* seconds in the state */
    float rest;             /* hanging: seconds before it may wake again */
    int facing;             /* -1 or +1: the way it dives, and looks */
    float flap_phase;
    float frozen;
    uint8_t events;
} Swooper;

typedef struct SwooperField {
    FlingScreen screen;
    Swooper items[MAX_SWOOPERS];
} SwooperField;

typedef struct SwooperPose {
    float wings;            /* 0 folded about it .. 1 spread wide: a beat while it flies */
    float eyes;             /* 0 dark .. 1 flashing (the alert); a dive keeps them lit */
    float tilt;             /* radians-ish, -1..1: nose down in the dive, up in the climb */
    bool upside_down;       /* hanging */
    float frozen;
} SwooperPose;

void swoopers_clear(SwooperField *swoopers);

/* Hangs one from the roof with the top of its box at `roof_y`, its middle at `x`. False when full. */
bool swoopers_add(SwooperField *swoopers, float x, float roof_y, Facing facing);

/*
 * Hangs them from the roof along columns `first_col`..`last_col` wherever there is solid roof above open air (the roof is the solid tile on row CAVE_ROOF_ROWS - 1 with air below it), GAP_MIN..MAX
 * apart (times `gap_percent`/100) and closing up towards the end (enemy_ramp.h). Does not clear the field. Returns how many.
 */
int swoopers_place(SwooperField *swoopers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent, int level_first, int level_last);

/* One tick; `target` is where he is now (his middle), `target_ok` false while he is down (nothing wakes). */
void swoopers_update(SwooperField *swoopers, const TileMap *map, Vec2 target, bool target_ok);

Rect swooper_rect(const Swooper *swooper);

/* True while it can hurt (flying) or be hurt (flying or hanging with its eyes open: any state but flung). */
bool swooper_is_dangerous(const Swooper *swooper);

int swoopers_strike(SwooperField *swoopers, Rect area, int dir);
int swoopers_freeze(SwooperField *swoopers, Rect area);

/* The flying, unfrozen swooper touching `body` (the first), or -1. Asleep on the roof it touches no one. */
int swoopers_touching(const SwooperField *swoopers, Rect body);

int swoopers_count(const SwooperField *swoopers);

SwooperPose swooper_pose(const Swooper *swooper);

#endif /* BERNIE_SWOOPER_H */
