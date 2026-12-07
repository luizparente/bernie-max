#include "items/candycane.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/rng.h"

void canes_clear(CaneField *canes)
{
    memset(canes, 0, sizeof *canes);
}

int canes_plant(CaneField *canes, Vec2 base, bool hook_left, float tilt,
                int hits_left, int avoid)
{
    int slot = -1;
    for (int i = 0; i < MAX_CANES && slot < 0; i++) {
        slot = (!canes->items[i].active && i != avoid) ? i : -1;
    }
    if (slot < 0 && avoid >= 0 && avoid < MAX_CANES &&
        !canes->items[avoid].active) {
        slot = avoid;
    }
    if (slot < 0) {
        return -1;
    }
    const float limit = CANE_MAX_TILT_DEGREES;
    canes->items[slot] = (Cane){ true, base, hook_left,
                                 fminf(fmaxf(tilt, -limit), limit),
                                 hits_left > 0 ? hits_left : 0 };
    return slot;
}

bool canes_add_tilted(CaneField *canes, Vec2 base, bool hook_left, float tilt)
{
    return canes_plant(canes, base, hook_left, tilt, 0, -1) >= 0;
}

bool canes_add(CaneField *canes, Vec2 base, bool hook_left)
{
    return canes_add_tilted(canes, base, hook_left, 0.0f);
}

/* The first ground row of column `col`, or -1 if it has no snowy ground. */
static int snowy_surface_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return tilemap_is_snowy(map, col, row) ? row : -1;
        }
        if (tile_type_is_solid(tilemap_get(map, col, row))) {
            return -1;      /* a block or bar sits on top of the ground */
        }
    }
    return -1;
}

/* Rows of open air a cane needs above the snow, in the three columns. */
#define CANE_AIR_ROWS 3

/* Flat snowy ground three wide, and open air above it. Gives the surface row. */
bool cane_spot_is_good(const TileMap *map, int col, int *surface)
{
    const int row = snowy_surface_row(map, col);
    if (row < 0 || snowy_surface_row(map, col - 1) != row ||
        snowy_surface_row(map, col + 1) != row) {
        return false;
    }
    for (int dc = -1; dc <= 1; dc++) {
        for (int up = 1; up <= CANE_AIR_ROWS; up++) {
            if (row - up < 0 ||             /* the screen top is a ceiling */
                tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int canes_place(CaneField *canes, const TileMap *map, uint32_t seed,
                int first_col, int last_col)
{
    canes_clear(canes);

    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xCA4E5EEDu));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, CANE_GAP_MIN_COLS / 2);

    while (col <= last_col && placed < MAX_CANES) {
        int row;
        if (!cane_spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const float jitter = rng_float(&rng, -3.0f, 3.0f);
        const Vec2 base = { ((float)col + 0.5f) * (float)TILE_SIZE + jitter,
                            (float)(row * TILE_SIZE) };
        const bool hook_left = rng_percent(&rng, 50);
        const float tilt = rng_float(&rng, -CANE_MAX_TILT_DEGREES,
                                     CANE_MAX_TILT_DEGREES);
        if (canes_add_tilted(canes, base, hook_left, tilt)) {
            placed++;
        }
        col += rng_range(&rng, CANE_GAP_MIN_COLS, CANE_GAP_MAX_COLS);
    }
    return placed;
}

Rect cane_rect(const Cane *cane)
{
    return (Rect){ cane->base.x - CANE_GRAB_WIDTH / 2.0f,
                   cane->base.y - CANE_HEIGHT, CANE_GRAB_WIDTH, CANE_HEIGHT };
}

int canes_touching(const CaneField *canes, Rect body)
{
    int best = -1;
    float best_distance = 0.0f;
    for (int i = 0; i < MAX_CANES; i++) {
        const Cane *cane = &canes->items[i];
        if (!cane->active || !rect_overlaps(cane_rect(cane), body)) {
            continue;
        }
        const float distance = fabsf(cane->base.x - (body.x + body.w / 2.0f));
        if (best < 0 || distance < best_distance) {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}

void canes_take(CaneField *canes, int index)
{
    if (index >= 0 && index < MAX_CANES) {
        canes->items[index].active = false;
    }
}

int canes_count(const CaneField *canes)
{
    int count = 0;
    for (int i = 0; i < MAX_CANES; i++) {
        count += canes->items[i].active ? 1 : 0;
    }
    return count;
}
