/*
 * thin_ice.[ch] - The lake's thin ice (see thin_ice.h).
 */
#include "world/thin_ice.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"

int thin_ice_scan(ThinIceField *field, const TileMap *map)
{
    memset(field, 0, sizeof *field);
    int start = -1;
    for (int col = 0; col <= map->cols; col++) {
        const bool thin = col < map->cols && tilemap_get(map, col, map->rows - 1) == TILE_THIN_ICE;
        if (thin && start < 0) {
            start = col;
        } else if (!thin && start >= 0) {
            if (field->count < MAX_THIN_PATCHES) {
                field->items[field->count++] = (ThinPatch){ start, col - start, -1.0f, -1, 0, false, 0 };
            }
            start = -1;
        }
    }
    return field->count;
}

int thin_ice_at(const ThinIceField *field, int col)
{
    for (int i = 0; i < field->count; i++) {
        if (col >= field->items[i].col && col < field->items[i].col + field->items[i].cols) {
            return i;
        }
    }
    return -1;
}

bool thin_ice_step(ThinIceField *field, int col)
{
    const int at = thin_ice_at(field, col);
    if (at < 0) {
        return false;
    }
    ThinPatch *patch = &field->items[at];
    if (patch->clock >= 0.0f || patch->broken) {
        return false;
    }
    patch->clock = 0.0f;
    patch->origin_col = col;
    patch->events |= THIN_ICE_EVENT_STEP;
    return true;
}

static void open_hole(ThinPatch *patch, TileMap *map)
{
    patch->broken = true;
    patch->cracks = THIN_ICE_CRACK_STAGES;
    patch->events |= THIN_ICE_EVENT_BREAK;
    for (int col = patch->col; col < patch->col + patch->cols; col++) {
        for (int row = 0; row < map->rows; row++) {
            if (tilemap_get(map, col, row) == TILE_THIN_ICE) {
                tilemap_set(map, col, row, TILE_EMPTY);
            }
        }
    }
}

bool thin_ice_shatter(ThinIceField *field, TileMap *map, int col)
{
    const int at = thin_ice_at(field, col);
    if (at < 0 || field->items[at].broken) {
        return false;
    }
    open_hole(&field->items[at], map);
    field->items[at].events |= THIN_ICE_EVENT_SHATTER;
    return true;
}

float thin_ice_progress(const ThinPatch *patch)
{
    if (patch->broken) {
        return 1.0f;
    }
    return patch->clock < 0.0f ? 0.0f : clampf(patch->clock / THIN_ICE_BREAK_SECONDS, 0.0f, 1.0f);
}

void thin_ice_begin_tick(ThinIceField *field)
{
    for (int i = 0; i < field->count; i++) {
        field->items[i].events = 0;
    }
}

void thin_ice_update(ThinIceField *field, TileMap *map)
{
    for (int i = 0; i < field->count; i++) {
        ThinPatch *patch = &field->items[i];
        if (patch->broken || patch->clock < 0.0f) {
            continue;
        }
        patch->clock += TICK_DT;
        const int cracks = (int)(thin_ice_progress(patch) * (float)THIN_ICE_CRACK_STAGES);
        if (cracks > patch->cracks) {
            patch->cracks = cracks;
            patch->events |= THIN_ICE_EVENT_CRACK;
        }
        if (patch->clock >= THIN_ICE_BREAK_SECONDS) {
            open_hole(patch, map);
        }
    }
}
