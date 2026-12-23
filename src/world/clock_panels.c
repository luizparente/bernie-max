/*
 * clock_panels.c - See clock_panels.h.
 */
#include "world/clock_panels.h"

#include <stddef.h>
#include <string.h>

#include "core/config.h"

void clock_panels_clear(ClockPanelField *panels)
{
    if (panels != NULL) {
        memset(panels, 0, sizeof *panels);
    }
}

static void set_tiles(TileMap *map, const ClockPanel *panel, TileType tile)
{
    for (int c = 0; c < CLOCK_PANEL_COLS; c++) {
        for (int r = 0; r < CLOCK_PANEL_ROWS; r++) {
            tilemap_set(map, panel->col + c, panel->row + r, tile);
        }
    }
}

bool clock_panels_add(ClockPanelField *panels, TileMap *map, int col, int row, bool for_mice)
{
    if (panels == NULL || map == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_CLOCK_PANELS; i++) {
        ClockPanel *panel = &panels->items[i];
        if (!panel->active) {
            *panel = (ClockPanel){ .active = true, .col = col, .row = row, .for_mice = for_mice, .state = CPANEL_SHUT };
            set_tiles(map, panel, TILE_GATE);
            return true;
        }
    }
    return false;
}

Rect clock_panel_rect(const ClockPanel *panel)
{
    return (Rect){ (float)(panel->col * TILE_SIZE), (float)(panel->row * TILE_SIZE), (float)(CLOCK_PANEL_COLS * TILE_SIZE), (float)(CLOCK_PANEL_ROWS * TILE_SIZE) };
}

static void start(ClockPanel *panel)
{
    panel->state = CPANEL_SLIDING;
    panel->timer = 0.0f;
    panel->events |= CPANEL_EVENT_SLIDE;
}

int clock_panels_strike(ClockPanelField *panels, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_CLOCK_PANELS; i++) {
        ClockPanel *panel = &panels->items[i];
        if (panel->active && !panel->for_mice && panel->state == CPANEL_SHUT && rect_overlaps(clock_panel_rect(panel), area)) {
            start(panel);
            count++;
        }
    }
    return count;
}

void clock_panels_update(ClockPanelField *panels, TileMap *map, bool mice_free)
{
    for (int i = 0; i < MAX_CLOCK_PANELS; i++) {
        ClockPanel *panel = &panels->items[i];
        if (!panel->active) {
            continue;
        }
        panel->events = 0;                                  /* (a blow lands after this, so its event lasts just the one tick) */
        if (panel->state == CPANEL_SHUT && panel->for_mice && mice_free) {
            start(panel);
        } else if (panel->state == CPANEL_SLIDING) {
            panel->timer += TICK_DT;
            if (panel->timer >= CLOCK_PANEL_SLIDE_TIME) {
                panel->state = CPANEL_OPEN;
                set_tiles(map, panel, TILE_EMPTY);
                panel->events = CPANEL_EVENT_OPEN;
            }
        }
    }
}
