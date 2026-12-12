/*
 * steam.c - The Elf Workshop's steam vents (see steam.h).
 */
#include "world/steam.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define STEAM_STREAM 0x57EA3C11u

void steams_clear(SteamField *steams)
{
    memset(steams, 0, sizeof *steams);
}

bool steams_add(SteamField *steams, Vec2 base, float phase, bool clock)
{
    for (int i = 0; i < MAX_STEAMS; i++) {
        if (!steams->items[i].active) {
            steams->items[i] = (Steam){ .active = true, .base = base, .phase = phase, .group = -1, .clock = clock };
            return true;
        }
    }
    return false;
}

static int floor_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType tile = tilemap_get(map, col, row);
        if (tile == TILE_GROUND || tile == TILE_BELT) {
            return row;
        }
    }
    return -1;
}

static bool spot_is_good(const TileMap *map, int col, int *surface)
{
    const int row = floor_row(map, col);
    if (row < 0) {
        return false;
    }
    for (int dc = -1; dc <= 1; dc++) {
        if (floor_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= STEAM_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int steams_place(SteamField *steams, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ STEAM_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, STEAM_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_STEAMS) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const float phase = rng_float(&rng, 0.0f, STEAM_PERIOD);
        const bool clock = rng_percent(&rng, STEAM_CLOCK_PERCENT);
        if (steams_add(steams, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, phase, clock)) {
            placed++;
        }
        col += rng_range(&rng, STEAM_GAP_MIN_COLS, STEAM_GAP_MAX_COLS) * gap_percent / 100;
    }
    return placed;
}

/* Where in the cycle (0 .. STEAM_PERIOD): rest first, then the hiss, then the burst. */
static float rest_time(void)
{
    return STEAM_PERIOD - STEAM_HISS_TIME - STEAM_BURST_TIME;
}

SteamState steam_state(const Steam *steam)
{
    if (steam->shut > 0.0f) {
        return STEAM_SHUT;
    }
    const float at = steam->phase;
    if (at < rest_time()) {
        return STEAM_REST;
    }
    return at < rest_time() + STEAM_HISS_TIME ? STEAM_HISS : STEAM_BURST;
}

void steams_update(SteamField *steams)
{
    for (int i = 0; i < MAX_STEAMS; i++) {
        Steam *steam = &steams->items[i];
        steam->events = 0;
        if (!steam->active) {
            continue;
        }
        const SteamState before = steam_state(steam);
        steam->phase += TICK_DT;
        if (steam->phase >= STEAM_PERIOD) {
            steam->phase -= STEAM_PERIOD;
        }
        steam->shut = maxf(steam->shut - TICK_DT, 0.0f);
        const SteamState after = steam_state(steam);
        if (before != STEAM_HISS && after == STEAM_HISS) {
            steam->events |= STEAM_EVENT_HISS;
        }
        if (before != STEAM_BURST && after == STEAM_BURST) {
            steam->events |= STEAM_EVENT_BURST;
        }
        if (before == STEAM_BURST && after != STEAM_BURST) {
            steam->events |= STEAM_EVENT_END;
        }
    }
}

Rect steam_jet_rect(const Steam *steam)
{
    if (steam_state(steam) != STEAM_BURST) {
        return (Rect){ steam->base.x, steam->base.y, 0.0f, 0.0f };
    }
    const float height = (float)(STEAM_JET_ROWS * TILE_SIZE);
    return (Rect){ steam->base.x - STEAM_JET_WIDTH / 2.0f, steam->base.y - height, STEAM_JET_WIDTH, height };
}

int steams_touching(const SteamField *steams, Rect body)
{
    for (int i = 0; i < MAX_STEAMS; i++) {
        const Steam *steam = &steams->items[i];
        if (steam->active && steam_state(steam) == STEAM_BURST && rect_overlaps(steam_jet_rect(steam), body)) {
            return i;
        }
    }
    return -1;
}

int steams_shut(SteamField *steams, int group)
{
    int count = 0;
    for (int i = 0; i < MAX_STEAMS; i++) {
        Steam *steam = &steams->items[i];
        if (steam->active && steam->group == group && group >= 0) {
            steam->shut = VALVE_SHUT_TIME;
            count++;
        }
    }
    return count;
}

int steams_count(const SteamField *steams)
{
    int count = 0;
    for (int i = 0; i < MAX_STEAMS; i++) {
        count += steams->items[i].active ? 1 : 0;
    }
    return count;
}
