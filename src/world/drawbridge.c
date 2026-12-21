/*
 * drawbridge.[ch] - The Snow Fort's drawbridges (see drawbridge.h).
 */
#include "world/drawbridge.h"

#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"

void drawbridges_clear(DrawbridgeField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

bool drawbridges_add(DrawbridgeField *field, int first_col, int cols, int row)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_DRAWBRIDGES; i++) {
        Drawbridge *bridge = &field->items[i];
        if (!bridge->active) {
            *bridge = (Drawbridge){ .active = true, .state = BRIDGE_RAISED, .first_col = first_col, .cols = cols, .row = row };
            return true;
        }
    }
    return false;
}

static void lay_boards(Drawbridge *bridge, TileMap *map)
{
    for (int c = 0; c < bridge->cols; c++) {
        tilemap_set(map, bridge->first_col + c, bridge->row, TILE_SHELF);
    }
}

void drawbridges_update(DrawbridgeField *field, TileMap *map)
{
    if (field == NULL) {
        return;
    }
    for (int i = 0; i < MAX_DRAWBRIDGES; i++) {
        Drawbridge *bridge = &field->items[i];
        bridge->events = 0;
        if (!bridge->active || bridge->state != BRIDGE_LOWERING) {
            continue;
        }
        bridge->timer += TICK_DT;
        if (bridge->timer >= FORT_BRIDGE_LOWER_TIME) {
            bridge->state = BRIDGE_DOWN;
            bridge->events |= BRIDGE_EVENT_LANDED;
            lay_boards(bridge, map);
        }
    }
}

Rect drawbridge_lever_rect(const Drawbridge *bridge)
{
    const float x = (float)((bridge->first_col - FORT_LEVER_BEFORE_COLS) * TILE_SIZE) + ((float)TILE_SIZE - (float)FORT_LEVER_W) / 2.0f;
    return (Rect){ x, (float)(bridge->row * TILE_SIZE - FORT_LEVER_H), (float)FORT_LEVER_W, (float)FORT_LEVER_H };
}

int drawbridges_strike(DrawbridgeField *field, Rect box)
{
    int thrown = 0;
    if (field == NULL) {
        return 0;
    }
    for (int i = 0; i < MAX_DRAWBRIDGES; i++) {
        Drawbridge *bridge = &field->items[i];
        if (bridge->active && bridge->state == BRIDGE_RAISED && rect_overlaps(box, drawbridge_lever_rect(bridge))) {
            bridge->state = BRIDGE_LOWERING;
            bridge->timer = 0.0f;
            bridge->events |= BRIDGE_EVENT_LEVER;
            thrown++;
        }
    }
    return thrown;
}

float drawbridge_lowered(const Drawbridge *bridge)
{
    if (bridge->state == BRIDGE_DOWN) {
        return 1.0f;
    }
    return bridge->state == BRIDGE_RAISED ? 0.0f : clampf(bridge->timer / FORT_BRIDGE_LOWER_TIME, 0.0f, 1.0f);
}

int drawbridges_count(const DrawbridgeField *field)
{
    int n = 0;
    for (int i = 0; field != NULL && i < MAX_DRAWBRIDGES; i++) {
        n += field->items[i].active ? 1 : 0;
    }
    return n;
}

bool drawbridges_all_down(const DrawbridgeField *field)
{
    for (int i = 0; field != NULL && i < MAX_DRAWBRIDGES; i++) {
        if (field->items[i].active && field->items[i].state != BRIDGE_DOWN) {
            return false;
        }
    }
    return true;
}

void drawbridges_lower_all(DrawbridgeField *field, TileMap *map)
{
    for (int i = 0; field != NULL && i < MAX_DRAWBRIDGES; i++) {
        Drawbridge *bridge = &field->items[i];
        if (bridge->active && bridge->state != BRIDGE_DOWN) {
            bridge->state = BRIDGE_DOWN;
            bridge->timer = FORT_BRIDGE_LOWER_TIME;
            lay_boards(bridge, map);
        }
    }
}
