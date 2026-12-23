/*
 * mover.[ch] - The Elf Workshop's moving platforms (the type is called a Mover: Platform is the SDL layer's).
 *
 * Four kinds. Three share one motion: a CATWALK shuttles along a rail over a gap, a LIFT crate rises and falls on a pulley, a PISTON rises and falls two rows in a short rhythm.
 * Each is a one-way slab (MOVER_THICK px thick) that goes between two points on a sine, so it slows at the ends and he can step on or off there. He can jump up through it
 * and stand on it, and it carries him (game_movers.h); they are an extra way, never the only one: the floor under a catwalk is a pit he could also jump, and a lift
 * only reaches a shelf of presents. The map does not hold them: their positions are floats, so that what rides them is carried smoothly. No SDL.
 */
#ifndef BERNIE_MOVER_H
#define BERNIE_MOVER_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum MoverKind {
    MOVER_CATWALK,
    MOVER_LIFT,
    MOVER_PISTON,
    MOVER_GEAR,         /* a plank hanging off the rim of a brass gear: it circles the gear's middle (movers_add_gear) */
    MOVER_DRIVEN,       /* a foothold somebody else moves (the Clocktower's works, clock_machines.h): movers_update leaves it where it was put; `from` and `to` bound its travel */
    MOVER_KIND_COUNT
} MoverKind;

enum {
    MOVER_EVENT_REVERSE = 1, /* it has just turned round at an end of its travel */
    MOVER_EVENT_CLICK = 2    /* a gear has just turned one more tooth */
};

typedef struct Mover {
    bool active;
    MoverKind kind;
    Vec2 from;          /* top-left at one end of the travel */
    Vec2 to;            /* ...and at the other */
    float width;        /* px */
    float radius;       /* a gear's: how far its plank circles from its middle (`from` is that middle); 0 for the rest */
    float period;       /* seconds for a there-and-back */
    float phase;        /* seconds into the period */
    Vec2 pos;           /* top-left now */
    Vec2 delta;         /* how far it moved in the last tick (what it carries him by) */
    uint8_t events;
} Mover;

typedef struct MoverField {
    Vec2 stop_at;           /* the watch's ring of stopped time (world/game_time_stop.h; radius 0: none): a platform in it stands where it is */
    float stop_radius;
    Mover items[MAX_MOVERS];
} MoverField;

void movers_clear(MoverField *movers);

/* Adds one that travels between top-left corners `from` and `to`, `phase` seconds in. False when full. */
bool movers_add(MoverField *movers, MoverKind kind, Vec2 from, Vec2 to, float width, float phase);

/* Adds a gear platform: a plank `width` wide circling `centre` at `radius`, `phase` seconds into a turn (0 = at the top). False when full. */
bool movers_add_gear(MoverField *movers, Vec2 centre, float radius, float width, float phase);

/* One tick. */
void movers_update(MoverField *movers);

Rect mover_rect(const Mover *mover);

/*
 * The mover `body` has just come down onto, or -1: over its width, with its bottom above the mover's top a tick ago (`prev_bottom` is where the body's bottom was then,
 * before this tick's move) and at or just under it now. Standing still on one counts (it moves under him as much as he falls), so that a lift going down does not lose him.
 */
int movers_landed_on(const MoverField *movers, Rect body, float prev_bottom);

int movers_count(const MoverField *movers);

/*
 * Takes every tile (a ladder is not one) out of the way of every mover's whole travel: a moving platform never overlaps the floor or a block (the user's rule, 2026-12-20). The generators lay their
 * movers on clear ground; this is the last word, after every later feature (cargo, chests, props) has been laid. How many tiles it cleared.
 */
int movers_clear_paths(const MoverField *movers, TileMap *map);

/* True when any mover's travel (a catwalk's rail, a lift's shaft, a gear's circle, plank included) reaches into x from `x0` to `x1` (px). */
bool movers_reach_x(const MoverField *movers, float x0, float x1);

#endif /* BERNIE_MOVER_H */
