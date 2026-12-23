/*
 * ghost.h - The ghosts of the Cold Cemetery.
 *
 * One drifts about its haunt, through everything (DRIFT). When he comes within GHOST_NOTICE_PX it draws itself up and moans (WARN, GHOST_WARN_TIME: the warning), flings itself at where he stands
 * (LUNGE), and glides back home (RETURN), then rests GHOST_COOLDOWN. Touching it shoves him. One blow of any kind throws it off the screen (fling.h); the Icy Sword freezes it. No SDL.
 */
#ifndef BERNIE_GHOST_H
#define BERNIE_GHOST_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "npc/fling.h"
#include "world/physics.h"

#define MAX_GHOSTS 8

typedef enum GhostState {
    GHOST_DRIFT,
    GHOST_WARN,
    GHOST_LUNGE,
    GHOST_RETURN,
    GHOST_FLUNG
} GhostState;

enum {
    GHOST_EVENT_MOAN = 1,
    GHOST_EVENT_LUNGE = 2,
    GHOST_EVENT_STRUCK = 4,
    GHOST_EVENT_FROZEN = 8,
    GHOST_EVENT_THAWED = 16
};

typedef struct Ghost {
    bool active;
    GhostState state;
    Body body;
    Vec2 home;              /* the middle of its haunt */
    int facing;
    float timer;            /* seconds in the state */
    float clock;
    float rest;             /* seconds before it may rise at him again */
    float frozen;
    uint8_t events;
} Ghost;

typedef struct GhostField {
    FlingScreen screen;
    Ghost items[MAX_GHOSTS];
} GhostField;

void ghosts_clear(GhostField *ghosts);

/* Puts one whose haunt is about `home`. False when the field is full. */
bool ghosts_add(GhostField *ghosts, Vec2 home);

/* One tick; `him` is his body. */
void ghosts_update(GhostField *ghosts, Rect him);

Rect ghost_rect(const Ghost *ghost);

/* 0 drifting .. 1 flung at him (for the picture). */
float ghost_lunge_amount(const Ghost *ghost);

int ghosts_strike(GhostField *ghosts, Rect area, int dir);
int ghosts_freeze(GhostField *ghosts, Rect area);

/* The one touching `body` (not thrown, not frozen), or -1. */
int ghosts_touching(const GhostField *ghosts, Rect body);

int ghosts_count(const GhostField *ghosts);

#endif /* BERNIE_GHOST_H */
