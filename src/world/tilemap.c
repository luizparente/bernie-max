#include "world/tilemap.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"

/* Overlaps thinner than this are ignored, absorbing float rounding noise. */
#define COLLISION_EPSILON 0.001f

typedef struct TileProps {
    bool solid;
    bool breakable;
    bool one_way;
} TileProps;

static const TileProps k_tile_props[TILE_TYPE_COUNT] = {
    [TILE_EMPTY]   = { false, false, false },
    [TILE_GROUND]  = { true,  false, false },
    [TILE_BRICK]   = { true,  false, false },
    [TILE_PRESENT] = { true,  true,  false },
    [TILE_LADDER]  = { false, false, false },
    [TILE_SHELF]   = { false, false, true  },
    [TILE_ROCK]    = { true,  false, false },
    [TILE_ICE]     = { true,  false, false },
    [TILE_THIN_ICE] = { true, false, false },
    [TILE_BELT]    = { true,  false, false },
    [TILE_FROST_WALL] = { true, false, false },
    [TILE_HARPOON_STEP] = { false, false, true },
    [TILE_CRACKED] = { true,  false, false },
    [TILE_GATE]    = { true,  false, false },
};

int tile_first_overlapped(float lo)
{
    return (int)floorf(lo / (float)TILE_SIZE);
}

int tile_last_overlapped(float hi)
{
    return (int)floorf((hi - COLLISION_EPSILON) / (float)TILE_SIZE);
}

bool tile_type_is_solid(TileType type)
{
    return type >= 0 && type < TILE_TYPE_COUNT && k_tile_props[type].solid;
}

bool tile_type_is_one_way(TileType type)
{
    return type >= 0 && type < TILE_TYPE_COUNT && k_tile_props[type].one_way;
}

bool tile_type_is_breakable(TileType type)
{
    return type >= 0 && type < TILE_TYPE_COUNT && k_tile_props[type].breakable;
}

bool tilemap_init(TileMap *map, int cols, int rows)
{
    map->cols = 0;
    map->rows = 0;
    map->tiles = NULL;

    if (cols <= 0 || rows <= 0 || (size_t)cols > SIZE_MAX / (size_t)rows) {
        return false;
    }
    map->tiles = calloc((size_t)cols * (size_t)rows, sizeof *map->tiles);
    if (map->tiles == NULL) {
        return false;
    }
    map->cols = cols;
    map->rows = rows;
    return true;
}

void tilemap_free(TileMap *map)
{
    free(map->tiles);
    map->tiles = NULL;
    map->cols = 0;
    map->rows = 0;
}

static bool tile_from_char(char ch, TileType *type)
{
    switch (ch) {
    case '.':
    case 'P':
        *type = TILE_EMPTY;
        return true;
    case '#':
        *type = TILE_GROUND;
        return true;
    case 'B':
        *type = TILE_BRICK;
        return true;
    case 'X':
        *type = TILE_PRESENT;
        return true;
    case 'H':
        *type = TILE_LADDER;
        return true;
    case '=':
        *type = TILE_SHELF;
        return true;
    default:
        return false;
    }
}

/* Fills the map from `rows`; returns false on a ragged row or unknown glyph. */
static bool fill_from_ascii(TileMap *map, const char *const *rows,
                            Vec2 *spawn, bool *spawn_found)
{
    for (int row = 0; row < map->rows; row++) {
        if (rows[row] == NULL || strlen(rows[row]) != (size_t)map->cols) {
            return false;
        }
        for (int col = 0; col < map->cols; col++) {
            TileType type;
            if (!tile_from_char(rows[row][col], &type)) {
                return false;
            }
            tilemap_set(map, col, row, type);
            if (rows[row][col] == 'P' && spawn != NULL) {
                spawn->x = ((float)col + 0.5f) * (float)TILE_SIZE;
                spawn->y = (float)(row + 1) * (float)TILE_SIZE;
                *spawn_found = true;
            }
        }
    }
    return true;
}

bool tilemap_load_ascii(TileMap *map, const char *const *rows, int row_count,
                        Vec2 *spawn)
{
    if (rows == NULL || row_count <= 0 || rows[0] == NULL) {
        return false;
    }
    const size_t width = strlen(rows[0]);
    if (width == 0 || width > (size_t)INT_MAX ||
        !tilemap_init(map, (int)width, row_count)) {
        return false;
    }

    bool spawn_found = false;
    if (!fill_from_ascii(map, rows, spawn, &spawn_found) ||
        (spawn != NULL && !spawn_found)) {
        tilemap_free(map);
        return false;
    }
    return true;
}

static bool in_bounds(const TileMap *map, int col, int row)
{
    return col >= 0 && col < map->cols && row >= 0 && row < map->rows;
}

TileType tilemap_get(const TileMap *map, int col, int row)
{
    if (!in_bounds(map, col, row)) {
        return TILE_EMPTY;
    }
    return map->tiles[row * map->cols + col];
}

void tilemap_set(TileMap *map, int col, int row, TileType type)
{
    if (in_bounds(map, col, row)) {
        map->tiles[row * map->cols + col] = type;
    }
}

bool tilemap_is_snowy(const TileMap *map, int col, int row)
{
    return tilemap_get(map, col, row) == TILE_GROUND &&
           tilemap_get(map, col, row - 1) != TILE_GROUND;
}

bool tilemap_is_solid(const TileMap *map, int col, int row)
{
    if (col < 0 || col >= map->cols) {
        return true;    /* side walls */
    }
    return tile_type_is_solid(tilemap_get(map, col, row));
}

bool tilemap_is_support(const TileMap *map, int col, int row)
{
    return tilemap_is_solid(map, col, row) || tile_type_is_one_way(tilemap_get(map, col, row));
}

bool tilemap_rect_has_support(const TileMap *map, Rect rect)
{
    const int col_lo = tile_first_overlapped(rect.x);
    const int col_hi = tile_last_overlapped(rect.x + rect.w);
    const int row_lo = tile_first_overlapped(rect.y);
    const int row_hi = tile_last_overlapped(rect.y + rect.h);

    for (int row = row_lo; row <= row_hi; row++) {
        for (int col = col_lo; col <= col_hi; col++) {
            const bool top_is_under_the_edge = (float)(row * TILE_SIZE) >= rect.y;
            if (tilemap_is_solid(map, col, row) ||
                (top_is_under_the_edge && tile_type_is_one_way(tilemap_get(map, col, row)))) {
                return true;
            }
        }
    }
    return false;
}

bool tilemap_rect_is_blocked(const TileMap *map, Rect rect)
{
    const int col_lo = tile_first_overlapped(rect.x);
    const int col_hi = tile_last_overlapped(rect.x + rect.w);
    const int row_lo = tile_first_overlapped(rect.y);
    const int row_hi = tile_last_overlapped(rect.y + rect.h);

    for (int row = row_lo; row <= row_hi; row++) {
        for (int col = col_lo; col <= col_hi; col++) {
            if (tilemap_is_solid(map, col, row)) {
                return true;
            }
        }
    }
    return false;
}

int tilemap_break_in_rect(TileMap *map, Rect rect, TileCell *broken,
                          int capacity)
{
    const int col_lo = tile_first_overlapped(rect.x);
    const int col_hi = tile_last_overlapped(rect.x + rect.w);
    const int row_lo = tile_first_overlapped(rect.y);
    const int row_hi = tile_last_overlapped(rect.y + rect.h);
    int count = 0;

    for (int row = row_lo; row <= row_hi; row++) {
        for (int col = col_lo; col <= col_hi; col++) {
            const TileType type = tilemap_get(map, col, row);
            if (!tile_type_is_breakable(type)) {
                continue;
            }
            if (broken != NULL && count < capacity) {
                broken[count] = (TileCell){ col, row, type };
            }
            tilemap_set(map, col, row, TILE_EMPTY);
            count++;
        }
    }
    return count;
}

int tilemap_smash_cracked_in_rect(TileMap *map, Rect rect, TileCell *broken, int capacity)
{
    const int col_lo = tile_first_overlapped(rect.x);
    const int col_hi = tile_last_overlapped(rect.x + rect.w);
    const int row_lo = tile_first_overlapped(rect.y);
    const int row_hi = tile_last_overlapped(rect.y + rect.h);
    int count = 0;
    for (int row = row_lo; row <= row_hi; row++) {
        for (int col = col_lo; col <= col_hi; col++) {
            if (tilemap_get(map, col, row) != TILE_CRACKED) {
                continue;
            }
            if (broken != NULL && count < capacity) {
                broken[count] = (TileCell){ col, row, TILE_CRACKED };
            }
            tilemap_set(map, col, row, TILE_EMPTY);
            count++;
        }
    }
    return count;
}

int tilemap_break_frost_in_rect(TileMap *map, Rect rect, TileCell *broken, int capacity)
{
    const int col_lo = tile_first_overlapped(rect.x);
    const int col_hi = tile_last_overlapped(rect.x + rect.w);
    const int row_lo = tile_first_overlapped(rect.y);
    const int row_hi = tile_last_overlapped(rect.y + rect.h);
    int count = 0;
    for (int row = row_lo; row <= row_hi; row++) {
        for (int col = col_lo; col <= col_hi; col++) {
            if (tilemap_get(map, col, row) != TILE_FROST_WALL) {
                continue;
            }
            int top = row;
            while (tilemap_get(map, col, top - 1) == TILE_FROST_WALL) {
                top--;
            }
            for (int r = top; tilemap_get(map, col, r) == TILE_FROST_WALL; r++) {
                if (broken != NULL && count < capacity) {
                    broken[count] = (TileCell){ col, r, TILE_FROST_WALL };
                }
                tilemap_set(map, col, r, TILE_EMPTY);
                count++;
            }
        }
    }
    return count;
}

float tilemap_pixel_height(const TileMap *map)
{
    return (float)(map->rows * TILE_SIZE);
}
