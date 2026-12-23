/*
 * clock_machines.[ch] - The tower's moving works: gear trains, the great pendulums, rail platforms, chain lifts, sliding racks, the sweeping clock hands, spring pawls, falling
 * counterweights and spike drums. Each is a kind, a place (its pivot or middle), a size and a phase that sets where in its beat it starts, and a clock of its own: the Chrono Pocket
 * Watch stops the clocks its ring touches, a lever stops them, and a winding key starts them. Where everything is comes from here and nowhere else: the painters ask the same
 * questions the rules do. The parts he can stand on are one-way footholds in the game's movers (MOVER_DRIVEN), so they carry him as the workshop's platforms do. No SDL.
 */
#ifndef BERNIE_CLOCK_MACHINES_H
#define BERNIE_CLOCK_MACHINES_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/mover.h"

typedef enum ClockMachineKind {
    CMACH_GEAR,             /* (x, y) its axle, `size` its radius; `dir` which way it turns; a level ledge rides its rim (unless `bare`: then its teeth are all it is) */
    CMACH_PENDULUM,         /* (x, y) its pivot, `size` the rod's length; `dir` != 0: its bob has a flat top to ride, else it is a wall to dodge */
    CMACH_RAIL,             /* a platform on a brass rail: (x, y) its top middle, `size` its width */
    CMACH_LIFT,             /* a platform on chains: (x, y) its top middle, `size` its width */
    CMACH_RACK,             /* a sliding gear rack: (x, y) its top left, `size` its width */
    CMACH_HAND,             /* a clock hand: (x, y) the arbor, `size` its length, `dir` 0 the minute hand, 1 the hour hand */
    CMACH_PAWL,             /* a spring pawl: (x, y) the middle of its base */
    CMACH_WEIGHT,           /* a counterweight on a chain: (x, y) the pulley, `size` the drop */
    CMACH_SPIKES,           /* a spiked drum on brackets: (x, y) the middle of its base, `size` its width */
    CMACH_KIND_COUNT
} ClockMachineKind;

/* What happened to a machine in the last tick (bits), for the sounds and the effects. */
enum {
    CMACH_EVENT_TICK = 1,       /* a pendulum has passed the bottom of its swing */
    CMACH_EVENT_WARN = 2,       /* a pawl has clicked: the warning */
    CMACH_EVENT_SNAP = 4,       /* ...and snapped */
    CMACH_EVENT_DROP = 8,       /* a counterweight has been let go */
    CMACH_EVENT_THUD = 16       /* ...and has reached the bottom */
};

typedef struct ClockMachine {
    bool active;
    ClockMachineKind kind;
    float x, y, size;
    int dir;
    float phase;            /* 0 .. 1 */
    bool bare;              /* a gear with no ledge */
    bool rocks;             /* a gear in a pit rocks its ledge about the crown instead of going right round */
    bool harmless;          /* a little wheel high on the chamber wall: it turns, and nothing of it reaches anybody */
    bool halted;            /* stopped: by a lever, not yet wound, or jammed until midnight */
    bool stopped;               /* time stands still for it: the watch's ring is on it (set each tick; it cannot hurt him) */
    int train;              /* the lever or key it answers to (0: none) */
    float clock;            /* its own seconds */
    int mover;              /* its first foothold among the movers... */
    int footholds;          /* ...and how many (0: nothing to stand on) */
    uint8_t events;
} ClockMachine;

typedef struct ClockMachineField {
    ClockMachine items[MAX_CLOCK_MACHINES];
} ClockMachineField;

void clock_machines_clear(ClockMachineField *machines);

/* One machine. False when full or `kind` is not a kind. */
bool clock_machines_add(ClockMachineField *machines, ClockMachine machine);

/* Gives every machine that can be stood on its footholds in `movers` (call once, after they are all added). */
void clock_machines_attach(ClockMachineField *machines, MoverField *movers);

/*
 * One tick: every machine's clock runs (not a halted one; one the ring of `stop_radius` about `stop_at` touches stands still; no ring: radius 0), its events are set and its
 * footholds are moved.
 */
void clock_machines_update(ClockMachineField *machines, MoverField *movers, Vec2 stop_at, float stop_radius);

/* True when the watch's ring (radius 0: none) touches `box`: what it touches stands still. */
bool clock_in_ring(Rect box, Vec2 centre, float radius);

/* Where things are now. */
float clock_gear_turn(const ClockMachine *gear);                                /* radians the wheel stands turned (0: the ledge at the crown) */
float clock_pendulum_angle(const ClockMachine *pendulum, float back);           /* from straight down, `back` seconds ago */
Vec2 clock_pendulum_bob(const ClockMachine *pendulum);
float clock_hand_angle(const ClockMachine *hand);                               /* clockwise from twelve */
int clock_pawl_state(const ClockMachine *pawl);                                 /* 0 cocked, 1 warning, 2 snapped */
float clock_weight_drop(const ClockMachine *weight);                            /* 0 hauled up .. 1 right down */
Vec2 clock_deck(const ClockMachine *platform);                                  /* a rail, lift or rack: the top left of its deck */

/* The footholds of `machine` now (one-way tops); how many, at most CLOCK_HAND_STEPS. */
int clock_machine_footholds(const ClockMachine *machine, Rect out[CLOCK_HAND_STEPS]);

/* Does `body` touch what hurts on it (a wall pendulum's bob, a gear's teeth, a snapped pawl, a weight, a spike drum)? A halted gear hurts nobody, nor does anything stopped in time (a drum of spikes never is). */
bool clock_machine_hurts(const ClockMachine *machine, Rect body);

#endif /* BERNIE_CLOCK_MACHINES_H */
