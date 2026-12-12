/*
 * warp.[ch] - The Elf Workshop's toy-chute warps: a pipe in the floor he stands on and presses Down at, which drops him out of another pipe farther along the level
 *   (a skip) in a spray of coins. Pipes come in pairs: an entry and an exit, 28 to 52 columns apart. Each pipe is two tiles wide and two tall, standing on the floor and
 *   written into the map as bricks (he can stand on it, and it is a wall to the creatures: they never stand in its way); the painter covers those bricks with a pipe.
 *   The hidden loft's chute is a SECRET one: its mouth is flush with the floor (the loft's ceiling is too low for a pipe) and only its exit stands up in the level.
 *   The rule is game_warps.h: the fade is the one transition (housewalk.h); this file is the data: no SDL.
 */
#ifndef BERNIE_WARP_H
#define BERNIE_WARP_H

#include <stdbool.h>
#include <stdint.h>

#include "core/geometry.h"
#include "core/tuning.h"
#include "world/tilemap.h"

enum {
    WARP_EVENT_ENTER = 1,       /* he has just dropped into the entry */
    WARP_EVENT_EXIT = 2         /* he has just come out of the exit */
};

typedef struct Warp {
    bool active;
    bool secret;        /* the entry is a flush mouth in the hidden loft's floor, not a pipe */
    Vec2 in;            /* the entry: x its middle, y the floor surface it stands on */
    Vec2 out;           /* the exit pipe likewise */
    float in_glow;      /* seconds the entry's mouth still glows after use (the painter) */
    float out_glow;
    uint8_t events;
} Warp;

typedef struct WarpField {
    Warp items[MAX_WARPS];
} WarpField;

void warps_clear(WarpField *warps);

/* Asks whether a pipe whose middle is at world `x` (px, half of its width plus a tile each side given as `half`) would stand clear of everything else the level holds. NULL = anywhere. */
typedef bool (*WarpFree)(const void *context, float x, float half);

/* Adds a pair. False when full. */
bool warps_add(WarpField *warps, Vec2 in, Vec2 out, bool secret);

/*
 * Pairs along the flat floor in columns `first_col`..`last_col` (the entry), the exit WARP_SKIP_MIN_COLS..WARP_SKIP_MAX_COLS on and never past `out_limit_col`;
 * from `seed` (a stream of its own), only where `free_span` says nothing else stands. Writes their bricks into `map`. Returns how many pairs.
 */
int warps_place(WarpField *warps, TileMap *map, uint32_t seed, int first_col, int last_col, int out_limit_col, WarpFree free_span, const void *context);

/* The column of the first flat spot for a pipe at or after `from_col` and not after `to_col`, or -1 (`row` receives its floor's tile row). */
int warps_find_spot(const TileMap *map, int from_col, int to_col, int *row, WarpFree free_span, const void *context);

/* Writes the bricks of one pipe standing at `at` (floor surface, x middle). */
void warp_stamp_pipe(TileMap *map, Vec2 at);

/* The top of the entry he stands on (a thin rect: the pipe's top, or the flush mouth) and the top of the exit. */
Rect warp_mouth_rect(const Warp *warp);
Rect warp_exit_rect(const Warp *warp);

/* The whole pipe boxes (for the painter): the entry's (a flush mouth has the height of the floor tile) and the exit's. */
Rect warp_in_box(const Warp *warp);
Rect warp_out_box(const Warp *warp);

/* The entry (index) whose mouth `body` stands on with its feet in the middle of it, or -1. */
int warps_standing_on(const WarpField *warps, Rect body);

/* Where his feet stand when he comes out of entry `index`'s exit: on top of the exit pipe. */
Vec2 warp_arrival(const Warp *warp);

/* One tick: the events are cleared and the glows die down. */
void warps_update(WarpField *warps);

int warps_count(const WarpField *warps);

#endif /* BERNIE_WARP_H */
