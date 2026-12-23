/*
 * portcullis.[ch] - The Snow Fort's portcullises (see portcullis.h).
 */
#include "world/portcullis.h"

#include <stddef.h>
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"

#define WARN_SINK 0.18f         /* how far the bars sink in the picture while it warns */

void portcullises_clear(PortcullisField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

bool portcullises_add(PortcullisField *field, int col, int top_row, int rows, float phase)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_PORTCULLISES; i++) {
        Portcullis *gate = &field->items[i];
        if (!gate->active) {
            *gate = (Portcullis){ .active = true, .state = PORTCULLIS_OPEN, .col = col, .top_row = top_row, .rows = rows, .timer = phase };
            return true;
        }
    }
    return false;
}

static void set_bars(const Portcullis *gate, TileMap *map, TileType tile)
{
    for (int c = 0; c < (gate->cols > 1 ? gate->cols : 1); c++) {
        for (int r = 0; r < gate->rows; r++) {
            tilemap_set(map, gate->col + c, gate->top_row + r, tile);
        }
    }
}

static Rect bars_rect(const Portcullis *gate)
{
    return (Rect){ (float)(gate->col * TILE_SIZE) - PORTCULLIS_CLEAR_PX, (float)(gate->top_row * TILE_SIZE), (float)((gate->cols > 1 ? gate->cols : 1) * TILE_SIZE) + 2.0f * PORTCULLIS_CLEAR_PX, (float)(gate->rows * TILE_SIZE) };
}

void portcullises_update(PortcullisField *field, TileMap *map, Rect body)
{
    if (field == NULL) {
        return;
    }
    for (int i = 0; i < MAX_PORTCULLISES; i++) {
        Portcullis *gate = &field->items[i];
        gate->events = 0;
        if (gate->active && gate->rise > 0.0f) {
            gate->rise = fmaxf(0.0f, gate->rise - TICK_DT);
        }
        if (!gate->active || gate->held) {
            continue;
        }
        gate->timer += TICK_DT;
        if (gate->state == PORTCULLIS_OPEN && gate->timer >= PORTCULLIS_OPEN_TIME) {
            gate->state = PORTCULLIS_WARNING;
            gate->timer = 0.0f;
            gate->events |= PORTCULLIS_EVENT_WARN;
        } else if (gate->state == PORTCULLIS_WARNING && gate->timer >= PORTCULLIS_WARN_TIME && !rect_overlaps(body, bars_rect(gate))) {
            gate->state = PORTCULLIS_SHUT;
            gate->timer = 0.0f;
            gate->events |= PORTCULLIS_EVENT_SLAM;
            set_bars(gate, map, TILE_GATE);
        } else if (gate->state == PORTCULLIS_SHUT && gate->timer >= PORTCULLIS_SHUT_TIME) {
            gate->state = PORTCULLIS_OPEN;
            gate->timer = 0.0f;
            gate->events |= PORTCULLIS_EVENT_RISE;
            gate->rise = PORTCULLIS_RISE_TIME;
            set_bars(gate, map, TILE_EMPTY);
        }
    }
}

Rect portcullis_lever_rect(const Portcullis *gate)
{
    const float x = (float)((gate->col - 2) * TILE_SIZE) + ((float)TILE_SIZE - (float)FORT_LEVER_W) / 2.0f;
    return (Rect){ x, (float)((gate->top_row + gate->rows) * TILE_SIZE - FORT_LEVER_H), (float)FORT_LEVER_W, (float)FORT_LEVER_H };
}

int portcullises_strike(PortcullisField *field, TileMap *map, Rect box)
{
    int thrown = 0;
    if (field == NULL) {
        return 0;
    }
    for (int i = 0; i < MAX_PORTCULLISES; i++) {
        Portcullis *gate = &field->items[i];
        if (gate->active && !gate->held && rect_overlaps(box, portcullis_lever_rect(gate))) {
            gate->held = true;
            if (gate->state == PORTCULLIS_SHUT) {
                set_bars(gate, map, TILE_EMPTY);
                gate->rise = PORTCULLIS_RISE_TIME;
            }
            gate->state = PORTCULLIS_OPEN;
            gate->events |= PORTCULLIS_EVENT_LEVER;
            thrown++;
        }
    }
    return thrown;
}

float portcullis_drop(const Portcullis *gate)
{
    if (gate->state == PORTCULLIS_SHUT) {
        return 1.0f;
    }
    if (gate->state == PORTCULLIS_WARNING) {
        return WARN_SINK * clampf(gate->timer / PORTCULLIS_WARN_TIME, 0.0f, 1.0f);
    }
    const float left = clampf(gate->rise / PORTCULLIS_RISE_TIME, 0.0f, 1.0f);
    return left * left * (3.0f - 2.0f * left);                  /* smoothstep: eases off the floor and into the roof */
}

int portcullises_count(const PortcullisField *field)
{
    int n = 0;
    for (int i = 0; field != NULL && i < MAX_PORTCULLISES; i++) {
        n += field->items[i].active ? 1 : 0;
    }
    return n;
}
