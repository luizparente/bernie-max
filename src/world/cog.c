/*
 * cog.c - The Elf Workshop's wall gear teeth (see cog.h).
 */
#include "world/cog.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/rng.h"

#define COG_STREAM 0xC06C06C1u
#define TAU_F 6.2831853f

void cogs_clear(CogField *cogs)
{
    memset(cogs, 0, sizeof *cogs);
}

bool cogs_add(CogField *cogs, Vec2 centre)
{
    for (int i = 0; i < MAX_COGS; i++) {
        if (!cogs->items[i].active) {
            cogs->items[i] = (Cog){ .active = true, .centre = centre, .angle = centre.x * 0.013f };
            return true;
        }
    }
    return false;
}

static int floor_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
        if (tilemap_get(map, col, row) != TILE_EMPTY) {
            return -1;
        }
    }
    return -1;
}

int cogs_place(CogField *cogs, const TileMap *map, uint32_t seed, int first_col, int last_col, int percent)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ COG_STREAM));
    int placed = 0;
    for (int col = first_col + COG_FLAT_BEFORE_COLS; col < last_col; col++) {
        const int low = floor_row(map, col);
        const int high = floor_row(map, col + 1);
        if (low < 0 || high < 0 || low - high < COG_STEP_MIN_ROWS) {
            continue;
        }
        bool flat = true;
        for (int dc = 1; dc <= COG_FLAT_BEFORE_COLS && flat; dc++) {
            flat = floor_row(map, col - dc + 1) == low;
            for (int up = 1; up <= 3 && flat; up++) {
                flat = tilemap_get(map, col - dc + 1, low - up) == TILE_EMPTY;
            }
        }
        if (flat && rng_percent(&rng, percent) && cogs_add(cogs, (Vec2){ (float)((col + 1) * TILE_SIZE), (float)(low * TILE_SIZE) - COG_RADIUS_PX })) {
            placed++;
        }
    }
    return placed;
}

void cogs_update(CogField *cogs)
{
    for (int i = 0; i < MAX_COGS; i++) {
        Cog *cog = &cogs->items[i];
        cog->events = 0;
        if (!cog->active) {
            continue;
        }
        const float before = cog->angle;
        cog->angle = fmodf(cog->angle + COG_SPIN * TICK_DT, TAU_F);
        const float step = TAU_F / (float)COG_TEETH;
        if ((int)(before / step) != (int)(cog->angle / step)) {
            cog->events |= COG_EVENT_TOOTH;
        }
    }
}

Rect cog_tooth_rect(const Cog *cog, int k)
{
    const float a = cog->angle + (float)k * TAU_F / (float)COG_TEETH;
    const float reach = COG_RADIUS_PX - COG_TOOTH_SIZE / 2.0f;
    return (Rect){ cog->centre.x + cosf(a) * reach - COG_TOOTH_SIZE / 2.0f, cog->centre.y + sinf(a) * reach - COG_TOOTH_SIZE / 2.0f, COG_TOOTH_SIZE, COG_TOOTH_SIZE };
}

int cogs_touching(const CogField *cogs, Rect body)
{
    for (int i = 0; i < MAX_COGS; i++) {
        const Cog *cog = &cogs->items[i];
        if (!cog->active) {
            continue;
        }
        for (int k = 0; k < COG_TEETH; k++) {
            const Rect tooth = cog_tooth_rect(cog, k);
            if (rect_overlaps(tooth, body) && tooth.x + tooth.w / 2.0f < cog->centre.x + 0.0f) {      /* (the half in the wall touches nothing) */
                return i;
            }
        }
    }
    return -1;
}

int cogs_count(const CogField *cogs)
{
    int count = 0;
    for (int i = 0; i < MAX_COGS; i++) {
        count += cogs->items[i].active ? 1 : 0;
    }
    return count;
}
