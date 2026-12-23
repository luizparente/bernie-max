/*
 * clock_panels.[ch] - The Escapement Room's brass panels. One bars the way in: any blow sends it sliding up out of sight. The other, inside, bars the hidden room: it slides up
 * on its own when the last clock-mouse is free. While shut a panel is solid (TILE_GATE cells that the tile painters leave to it). No SDL.
 */
#ifndef BERNIE_CLOCK_PANELS_H
#define BERNIE_CLOCK_PANELS_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

typedef enum ClockPanelState {
    CPANEL_SHUT,
    CPANEL_SLIDING,
    CPANEL_OPEN
} ClockPanelState;

enum {
    CPANEL_EVENT_SLIDE = 1,     /* it has begun to slide */
    CPANEL_EVENT_OPEN = 2       /* ...and is right up: the way is open */
};

typedef struct ClockPanel {
    bool active;
    int col, row;           /* its top left tile */
    bool for_mice;          /* the hidden room's: only the freed mice open it */
    ClockPanelState state;
    float timer;
    uint8_t events;
} ClockPanel;

typedef struct ClockPanelField {
    ClockPanel items[MAX_CLOCK_PANELS];
} ClockPanelField;

void clock_panels_clear(ClockPanelField *panels);

/* Shuts one over the CLOCK_PANEL_COLS x CLOCK_PANEL_ROWS tiles from (col, row). False when full. */
bool clock_panels_add(ClockPanelField *panels, TileMap *map, int col, int row, bool for_mice);

Rect clock_panel_rect(const ClockPanel *panel);

/* A blow over `area` starts every shut brass panel it reaches sliding (never the hidden room's). How many. */
int clock_panels_strike(ClockPanelField *panels, Rect area);

/* One tick: `mice_free` says the last mouse is out. */
void clock_panels_update(ClockPanelField *panels, TileMap *map, bool mice_free);

#endif /* BERNIE_CLOCK_PANELS_H */
