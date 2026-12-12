/*
 * warp.c - The Elf Workshop's toy-chute warps (see warp.h).
 */
#include "world/warp.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define WARP_STREAM 0x3A4B7011u

void warps_clear(WarpField *warps)
{
    memset(warps, 0, sizeof *warps);
}

bool warps_add(WarpField *warps, Vec2 in, Vec2 out, bool secret)
{
    for (int i = 0; i < MAX_WARPS; i++) {
        if (!warps->items[i].active) {
            warps->items[i] = (Warp){ .active = true, .secret = secret, .in = in, .out = out };
            return true;
        }
    }
    return false;
}

static int ground_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
        if (tilemap_get(map, col, row) != TILE_EMPTY) {
            return -1;                                          /* something else is in the way: bricks, a belt, a ladder */
        }
    }
    return -1;
}

/* A pipe's spot: the floor is plain ground and level for the tile each side of its two columns (`ground_row` already insists on open air all the way up), at least WARP_AIR_ROWS down from the top of the level. */
static bool spot_is_good(const TileMap *map, int col, int *surface, WarpFree free_span, const void *context)
{
    const int row = ground_row(map, col);
    if (row < WARP_AIR_ROWS || (free_span != NULL && !free_span(context, (float)(col + WARP_PIPE_COLS / 2) * (float)TILE_SIZE, (float)((WARP_PIPE_COLS / 2 + 1) * TILE_SIZE)))) {
        return false;
    }
    for (int dc = -1; dc <= WARP_PIPE_COLS; dc++) {
        if (ground_row(map, col + dc) != row) {
            return false;
        }
    }
    *surface = row;
    return true;
}

int warps_find_spot(const TileMap *map, int from_col, int to_col, int *row, WarpFree free_span, const void *context)
{
    for (int col = from_col; col <= to_col; col++) {
        if (spot_is_good(map, col, row, free_span, context)) {
            return col;
        }
    }
    return -1;
}

void warp_stamp_pipe(TileMap *map, Vec2 at)
{
    const int col = (int)(at.x / (float)TILE_SIZE) - WARP_PIPE_COLS / 2;
    const int row = (int)(at.y / (float)TILE_SIZE);
    for (int dc = 0; dc < WARP_PIPE_COLS; dc++) {
        for (int dr = 1; dr <= WARP_PIPE_ROWS; dr++) {
            tilemap_set(map, col + dc, row - dr, TILE_BRICK);
        }
    }
}

int warps_place(WarpField *warps, TileMap *map, uint32_t seed, int first_col, int last_col, int out_limit_col, WarpFree free_span, const void *context)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ WARP_STREAM));
    int placed = 0;
    int col = first_col;
    while (col <= last_col && placed < MAX_WARPS) {
        int row;
        const int in_col = warps_find_spot(map, col, last_col, &row, free_span, context);
        if (in_col < 0) {
            break;
        }
        const int skip = rng_range(&rng, WARP_SKIP_MIN_COLS, WARP_SKIP_MAX_COLS);
        int out_row;
        const int out_col = warps_find_spot(map, in_col + skip, out_limit_col, &out_row, free_span, context);
        if (out_col < 0) {
            col = in_col + WARP_GAP_MIN_COLS;
            continue;
        }
        const Vec2 in = { (float)(in_col + WARP_PIPE_COLS / 2) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        const Vec2 out = { (float)(out_col + WARP_PIPE_COLS / 2) * (float)TILE_SIZE, (float)(out_row * TILE_SIZE) };
        if (warps_add(warps, in, out, false)) {
            warp_stamp_pipe(map, in);
            warp_stamp_pipe(map, out);
            placed++;
        }
        col = out_col + WARP_GAP_MIN_COLS;
    }
    return placed;
}

static Rect top_of(Vec2 at, float lift)
{
    return (Rect){ at.x - (float)(WARP_PIPE_COLS * TILE_SIZE) / 2.0f, at.y - lift - 1.0f, (float)(WARP_PIPE_COLS * TILE_SIZE), 2.0f };
}

Rect warp_mouth_rect(const Warp *warp)
{
    return top_of(warp->in, warp->secret ? 0.0f : (float)(WARP_PIPE_ROWS * TILE_SIZE));
}

Rect warp_exit_rect(const Warp *warp)
{
    return top_of(warp->out, (float)(WARP_PIPE_ROWS * TILE_SIZE));
}

Rect warp_in_box(const Warp *warp)
{
    const float height = warp->secret ? (float)(TILE_SIZE / 2) : (float)(WARP_PIPE_ROWS * TILE_SIZE);
    return (Rect){ warp->in.x - (float)(WARP_PIPE_COLS * TILE_SIZE) / 2.0f, warp->in.y - height, (float)(WARP_PIPE_COLS * TILE_SIZE), height };
}

Rect warp_out_box(const Warp *warp)
{
    return (Rect){ warp->out.x - (float)(WARP_PIPE_COLS * TILE_SIZE) / 2.0f, warp->out.y - (float)(WARP_PIPE_ROWS * TILE_SIZE),
                   (float)(WARP_PIPE_COLS * TILE_SIZE), (float)(WARP_PIPE_ROWS * TILE_SIZE) };
}

int warps_standing_on(const WarpField *warps, Rect body)
{
    const float feet = body.y + body.h;
    const float middle = body.x + body.w / 2.0f;
    for (int i = 0; i < MAX_WARPS; i++) {
        const Warp *warp = &warps->items[i];
        if (!warp->active) {
            continue;
        }
        const Rect mouth = warp_mouth_rect(warp);
        const float top = mouth.y + 1.0f;
        if (feet >= top - 2.0f && feet <= top + 2.0f && middle >= mouth.x + WARP_MOUTH_SLACK_PX && middle <= mouth.x + mouth.w - WARP_MOUTH_SLACK_PX) {
            return i;
        }
    }
    return -1;
}

Vec2 warp_arrival(const Warp *warp)
{
    return (Vec2){ warp->out.x, warp->out.y - (float)(WARP_PIPE_ROWS * TILE_SIZE) };
}

void warps_update(WarpField *warps)
{
    for (int i = 0; i < MAX_WARPS; i++) {
        Warp *warp = &warps->items[i];
        warp->events = 0;
        warp->in_glow = maxf(warp->in_glow - TICK_DT, 0.0f);
        warp->out_glow = maxf(warp->out_glow - TICK_DT, 0.0f);
    }
}

int warps_count(const WarpField *warps)
{
    int count = 0;
    for (int i = 0; i < MAX_WARPS; i++) {
        count += warps->items[i].active ? 1 : 0;
    }
    return count;
}
