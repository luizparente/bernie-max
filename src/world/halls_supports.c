/*
 * halls_supports.[ch] - What holds up the ledges of the halls (see halls_supports.h).
 */
#include "world/halls_supports.h"

#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"

/* A tile he stands on that could be left hanging. */
static bool is_ledge(TileType type)
{
    return type == TILE_BRICK || type == TILE_SHELF || type == TILE_THIN_ICE || type == TILE_PRESENT;
}

/* The row of what a column dropped from (col, row) would stand on, or -1 over a drop. Presents are stood on only when something stands under them. */
static int footing_row(const TileMap *map, int col, int row)
{
    for (int r = row + 1; r < map->rows; r++) {
        const TileType type = tilemap_get(map, col, r);
        if (type == TILE_GROUND || type == TILE_ICE || type == TILE_BRICK || type == TILE_SHELF || type == TILE_THIN_ICE) {
            return r;
        }
        if (type == TILE_PRESENT) {
            int under = r + 1;
            while (tilemap_get(map, col, under) == TILE_PRESENT) {
                under++;
            }
            if (under < map->rows && tilemap_get(map, col, under) != TILE_EMPTY) {
                return r;
            }
        }
    }
    return -1;
}

/* The row a chain over (col, row) would hang from the underside of; -1 for the top of the screen. */
static int ceiling_row(const TileMap *map, int col, int row)
{
    int r = row - 1;
    while (r >= 0 && !tilemap_is_solid(map, col, r)) {
        r--;
    }
    return r;
}

/* Does the run of ledge a..b on `row` rest on something somewhere, or hang by its own blocks from the top? Then it needs nothing more. */
static bool held(const TileMap *map, int a, int b, int row)
{
    for (int col = a; col <= b; col++) {
        if (footing_row(map, col, row) == row + 1) {
            return true;
        }
        int up = row - 1;
        while (up >= 0 && tilemap_is_solid(map, col, up)) {
            up--;
        }
        if (row > 0 && up < 0) {
            return true;
        }
    }
    return false;
}

/* The glasshouse's roof rides on the posts of its glass walls (draw_halls_glasshouse.c). */
static bool glasshouse_roof(const HallsLayout *layout, int a, int b, int row)
{
    for (int i = 0; i < layout->part_count; i++) {
        const HallsPart *part = &layout->parts[i];
        if (part->kind == HPART_CONSERVATORY && row == HALLS_LOFT_ROOF_ROW && a >= part->col + HALLS_GLASS_FROM_COL && b < part->col + HALLS_GLASS_TO_COL) {
            return true;
        }
    }
    return false;
}

/* One support near column `want` of the run a..b: never under a present (it is broken away from under nothing). */
static int support_run(const TileMap *map, int a, int b, int row, int want, HallsSupport *out, int count, int max)
{
    int col = -1;
    for (int step = 0; step <= b - a && col < 0; step++) {
        if (want + step <= b && tilemap_get(map, want + step, row) != TILE_PRESENT) {
            col = want + step;
        } else if (want - step >= a && tilemap_get(map, want - step, row) != TILE_PRESENT) {
            col = want - step;
        }
    }
    if (col < 0 || count >= max) {
        return count;
    }
    int x = col * TILE_SIZE + TILE_SIZE / 2;
    if (b - a == 1 && footing_row(map, a, row) == footing_row(map, b, row) && tilemap_get(map, a, row) != TILE_PRESENT && tilemap_get(map, b, row) != TILE_PRESENT) {
        x = b * TILE_SIZE;                                  /* a two-block ledge stands on one, in its middle */
    }
    const int under = footing_row(map, col, row);
    if (under >= 0) {
        out[count] = (HallsSupport){ x, (row + 1) * TILE_SIZE, under * TILE_SIZE, false };
    } else {
        out[count] = (HallsSupport){ x, (ceiling_row(map, col, row) + 1) * TILE_SIZE, row * TILE_SIZE, true };
    }
    return count + 1;
}

/* A tall glass whose middle stands over a drop: hung by its shoulders (the chains end behind its frame). */
static int hang_mirrors(const TileMap *map, const HallsPropField *props, int first_col, int last_col, HallsSupport *out, int count, int max)
{
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &props->items[i];
        const bool glass = p->kind == QPROP_MIRROR || p->kind == QPROP_MIRROR_DOOR || p->kind == QPROP_MIRROR_LEDGE;
        const int col = (int)p->x / TILE_SIZE, floor = (int)p->y / TILE_SIZE;
        if (!p->active || !glass || p->state == HALLS_MIRROR_BROKEN || col < first_col || col > last_col || footing_row(map, col, floor - 1) == floor) {
            continue;
        }
        for (int side = -1; side <= 1 && count < max; side += 2) {
            const int x = (int)p->x + side * HALLS_MIRROR_CHAIN_PX;
            const int hold = (int)(p->y - p->h) + HALLS_MIRROR_EYE_PX;
            out[count++] = (HallsSupport){ x, (ceiling_row(map, x / TILE_SIZE, hold / TILE_SIZE) + 1) * TILE_SIZE, hold, true };
        }
    }
    return count;
}

int halls_supports(const TileMap *map, const HallsLayout *layout, const HallsPropField *props, int first_col, int last_col, HallsSupport *out, int max)
{
    if (map == NULL || layout == NULL || props == NULL || out == NULL) {
        return 0;
    }
    first_col = first_col < 0 ? 0 : first_col;
    last_col = last_col >= map->cols ? map->cols - 1 : last_col;
    int count = 0;
    for (int row = 0; row < map->rows; row++) {
        for (int col = first_col; col <= last_col; col++) {
            if (!is_ledge(tilemap_get(map, col, row))) {
                continue;
            }
            int a = col, b = col;
            while (is_ledge(tilemap_get(map, a - 1, row))) {
                a--;
            }
            while (is_ledge(tilemap_get(map, b + 1, row))) {
                b++;
            }
            col = b;
            if (held(map, a, b, row) || glasshouse_roof(layout, a, b, row)) {
                continue;
            }
            const int spans = b - a <= 1 ? 0 : (b - a + HALLS_COLUMN_SPACING - 1) / HALLS_COLUMN_SPACING;
            for (int i = 0; i <= spans; i++) {
                count = support_run(map, a, b, row, spans == 0 ? a : a + (i * (b - a) + spans / 2) / spans, out, count, max);
            }
        }
    }
    return hang_mirrors(map, props, first_col, last_col, out, count, max);
}
