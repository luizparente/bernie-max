/*
 * halls_props.h - The furniture of the Snow Queen's Halls: its mirrors (true and false), chandeliers, platforms, sockets, levers, sculptures, the captive snow-fairies' lanterns and the litter on its floor.
 *
 * ART ROUND (2026-12-21): a kind, a place and the few facts a painter needs; no rules yet. `x` is the thing's middle; `y` is its foot (standing things), its top (what he stands on: platforms,
 * lifts, bridges, chandeliers) or its foot on the wall (mirrors). No SDL.
 */
#ifndef BERNIE_HALLS_PROPS_H
#define BERNIE_HALLS_PROPS_H

#include <stdbool.h>

#include "core/geometry.h"
#include "core/tuning.h"

#define HALLS_MIRROR_BROKEN 9       /* a tall mirror's `state` once the finale has shattered it */

typedef enum HallsPropKind {
    /* on the wall (behind everything) */
    QPROP_MIRROR,               /* a tall true mirror, w x h: it shows what stands before it, sharp; `state` 9: shattered (the finale) */
    QPROP_MIRROR_DOOR,          /* a false one: a doorway that is not there, dimmer, its edge shimmering */
    QPROP_MIRROR_LEDGE,         /* a false one with a ledge that is not there */
    QPROP_SLIDING_PANEL,        /* a mirror panel on a rail: `state` 0 still, 1 the warning flash, 2 slid aside */
    QPROP_WARP_FRAME,           /* an ornate oval mirror on claw feet: the way into a coin room */
    QPROP_THRONE_DOORS,         /* the throne room's double doors */
    /* standing on the floor */
    QPROP_CANDELABRA,           /* silver, three blue flames */
    QPROP_SPIKES,               /* a cluster of crystal spikes (a hazard) */
    QPROP_PETALS,               /* frozen rose petals */
    QPROP_SHARDS,               /* scattered crystal */
    QPROP_MASK,                 /* a dropped mask... */
    QPROP_FAN,                  /* ...fan... */
    QPROP_GLOVE,                /* ...and glove */
    QPROP_SWAN,                 /* ice sculptures (they hide coins)... */
    QPROP_ANGEL,
    QPROP_ROSES,                /* ...and frozen roses in a silver urn */
    QPROP_LEVER,                /* a lever box: `state` 0 / 1 */
    QPROP_SOCKET,               /* a prism socket on its pedestal: `state` 0 dark, 1 lit, 2..5 the rainbow burst */
    QPROP_FAIRY,                /* a captive snow-fairy in a prism lantern: `variant` her gown */
    QPROP_COIN,                 /* the silver crystal coin */
    QPROP_BALUSTRADE,           /* a staircase's balustrade from its left end: w its run, h its rise, `variant` the way it climbs (render/draw_halls_balustrade.h) */
    /* machines */
    QPROP_CHANDELIER,           /* a great chandelier on its chain; w is its deck; `state` the swing drawing 0..7 */
    QPROP_ICICLES,              /* an icicle chandelier hung from the vault */
    QPROP_PLATFORM,             /* a floating crystal platform, w wide */
    QPROP_LIFT,                 /* a glass lift on chains, w wide */
    QPROP_BRIDGE,               /* a prism-lit bridge, w wide: `state` 0 dark (not there), 1 lit */
    QPROP_KIND_COUNT
} HallsPropKind;

/* The way a balustrade climbs (QPROP_BALUSTRADE's `variant`). */
typedef enum HallsRun {
    BALUSTRADE_RUN_UP,          /* the stair climbs to the right */
    BALUSTRADE_RUN_DOWN,        /* ...to the left */
    BALUSTRADE_RUN_LEVEL        /* a landing */
} HallsRun;

typedef struct HallsProp {
    bool active;
    HallsPropKind kind;
    float x, y;
    float w, h;                 /* mirrors, platforms, bridges */
    int state;
    int variant;
    float anchor;               /* a chandelier that swings in play: the x its chain hangs from (0: it stands at the drawing `state` of its swing) */
    float age;                  /* seconds in its state: the socket's burst, a mirror's shattering */
} HallsProp;

typedef struct HallsPropField {
    HallsProp items[MAX_HALLS_PROPS];
} HallsPropField;

void halls_props_clear(HallsPropField *field);

/* Puts one at (x, y) with the size its kind has (change the fields after for another). NULL when the field is full or the kind is unknown. */
HallsProp *halls_props_add(HallsPropField *field, HallsPropKind kind, float x, float y);

#endif /* BERNIE_HALLS_PROPS_H */
