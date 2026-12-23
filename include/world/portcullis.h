/*
 * portcullis.[ch] - The Snow Fort's portcullises: iron-shod gates of frozen timber across the maze's corridors.
 *
 * A portcullis fills FORT_PORTCULLIS rows of one column with bars (TILE_GATE, solid) while it is SHUT and with nothing while it is OPEN. It runs on a rhythm: up for
 * PORTCULLIS_OPEN_TIME, a PORTCULLIS_WARN_TIME shudder (its chain rattles, the bars sink a little in the picture, still open), down for PORTCULLIS_SHUT_TIME. It never drops on
 * him: if he is within PORTCULLIS_CLEAR_PX of its bars when it would come down, it waits up a moment. A lever box beside it (struck by any blow) holds it up for good. No SDL.
 */
#ifndef BERNIE_PORTCULLIS_H
#define BERNIE_PORTCULLIS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum PortcullisState {
    PORTCULLIS_OPEN,
    PORTCULLIS_WARNING,
    PORTCULLIS_SHUT
} PortcullisState;

enum {
    PORTCULLIS_EVENT_RISE = 1,      /* the bars have gone up */
    PORTCULLIS_EVENT_WARN = 2,      /* the chain starts to rattle */
    PORTCULLIS_EVENT_SLAM = 4,      /* the bars have dropped */
    PORTCULLIS_EVENT_LEVER = 8      /* the lever was struck: it stays up */
};

typedef struct Portcullis {
    bool active;
    PortcullisState state;
    int col;
    int top_row;                    /* its first row of bars */
    int rows;                       /* how many rows of bars */
    int cols;                       /* how many columns, from `col` on (0: one; the Snow Queen's sliding mirror panels are two) */
    float timer;                    /* seconds in the state */
    float rise;                     /* seconds left of the slide up into the roof after it was shut (0: all the way up) */
    bool held;                      /* the lever has been thrown: it stays up */
    uint8_t events;
} Portcullis;

typedef struct PortcullisField {
    Portcullis items[MAX_PORTCULLISES];
} PortcullisField;

void portcullises_clear(PortcullisField *field);

/* Adds one open, `phase` seconds into its rhythm. False when full. */
bool portcullises_add(PortcullisField *field, int col, int top_row, int rows, float phase);

/* One tick; `body` is where he is (nothing drops on him). Lays or lifts the bars in `map`. */
void portcullises_update(PortcullisField *field, TileMap *map, Rect body);

/* Strikes every unheld lever `box` touches (a shut gate lifts at once); how many were thrown. */
int portcullises_strike(PortcullisField *field, TileMap *map, Rect box);

/* The lever box: it stands two columns before the bars, on the floor under them. */
Rect portcullis_lever_rect(const Portcullis *gate);

/* How far down the bars are in the picture: 0 up .. 1 shut (a warning sinks them a little; after it opens they slide up over PORTCULLIS_RISE_TIME, eased, never a jump). */
float portcullis_drop(const Portcullis *gate);

int portcullises_count(const PortcullisField *field);

#endif /* BERNIE_PORTCULLIS_H */
