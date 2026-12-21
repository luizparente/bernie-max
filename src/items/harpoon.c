/*
 * harpoon.[ch] - The Narwhal Harpoon's flight (see harpoon.h).
 */
#include "items/harpoon.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "player/player_punch.h"

#define TIP_DEPTH_PX 2.0f       /* the point is this far into the wall it bit */
#define SHAFT_DROP_PX 2.0f      /* the shaft lies this far under the top of its cell (the step is that cell's top) */

static float tip_x(const Fireball *fireball)
{
    return fireball->dir > 0 ? fireball->pos.x + HARPOON_W : fireball->pos.x;
}

void harpoon_step_cell(const Fireball *fireball, int *col, int *row)
{
    *col = (int)floorf((tip_x(fireball) - (float)fireball->dir) / (float)TILE_SIZE) - fireball->dir;
    *row = (int)floorf((fireball->pos.y + HARPOON_H / 2.0f) / (float)TILE_SIZE);
}

/* The solid tile its box has met, nearest its point first. */
static bool tile_met(const TileMap *map, Rect box, int dir, int *col, int *row)
{
    const int c0 = tile_first_overlapped(box.x);
    const int c1 = tile_last_overlapped(box.x + box.w);
    const int r0 = tile_first_overlapped(box.y);
    const int r1 = tile_last_overlapped(box.y + box.h);
    for (int c = dir > 0 ? c1 : c0; c >= c0 && c <= c1; c -= dir) {
        for (int r = r0; r <= r1; r++) {
            if (tilemap_is_solid(map, c, r)) {
                *col = c;
                *row = r;
                return true;
            }
        }
    }
    return false;
}

/* The whole cracked door goes, not just the tile it struck: every cracked tile above and below it in its column (the cave's door is two rows tall and he walks it upright). */
static void break_cracked_wall(TileMap *map, int col, int row)
{
    int top = row;
    while (tilemap_get(map, col, top - 1) == TILE_FROST_WALL) {
        top--;
    }
    for (int r = top; tilemap_get(map, col, r) == TILE_FROST_WALL; r++) {
        tilemap_set(map, col, r, TILE_EMPTY);
    }
}

/* It has met a wall it cannot hold in (no room for a step) or has spent its range: a thud and a flash where it struck, then it is gone. */
static void thud(Fireball *fireball)
{
    fireball->state = FIREBALL_FLARE;
    fireball->age = 0.0f;
    fireball->events |= FIREBALL_EVENT_FLARED;
}

void harpoon_fly(Fireball *fireball, TileMap *map, DebrisPool *debris, float screen_left, float screen_right)
{
    const bool charged = fireball->kind == FIREBALL_HARPOON_LONG;
    const bool spent = fabsf(fireball->pos.x - fireball->start_x) > (charged ? HARPOON_LONG_RANGE_PX : HARPOON_RANGE_PX);      /* it has flown its range: it falls now, and bites nothing */
    fireball->pos.x += (float)fireball->dir * (charged ? HARPOON_LONG_SPEED : HARPOON_SPEED) * TICK_DT;
    if (!charged || spent) {
        fireball->vy += HARPOON_GRAVITY * TICK_DT;
        fireball->pos.y += fireball->vy * TICK_DT;
    }
    fireball->age += TICK_DT;
    if (player_break_tiles(map, fireball_rect(fireball), debris) > 0) {
        fireball->events |= FIREBALL_EVENT_BURNED;
    }
    int col = 0;
    int row = 0;
    if (tile_met(map, fireball_rect(fireball), fireball->dir, &col, &row)) {
        if (tilemap_get(map, col, row) == TILE_FROST_WALL) {
            break_cracked_wall(map, col, row);                           /* the cracked wall gives way, all of it: the way in (a tap breaks it and stops in the gap, a charged one flies on) */
            fireball->events |= FIREBALL_EVENT_PIERCED;
            if (!charged) {
                thud(fireball);
            }
            return;
        }
        fireball->pos.x = fireball->dir > 0 ? (float)(col * TILE_SIZE) + TIP_DEPTH_PX - HARPOON_W : (float)((col + 1) * TILE_SIZE) - TIP_DEPTH_PX;
        fireball->pos.y = (float)(row * TILE_SIZE) + SHAFT_DROP_PX;
        int cell_col = 0;
        int cell_row = 0;
        harpoon_step_cell(fireball, &cell_col, &cell_row);
        if (!spent && tilemap_get(map, cell_col, cell_row) == TILE_EMPTY) {
            fireball->state = FIREBALL_STUCK;
            fireball->events |= FIREBALL_EVENT_STUCK;
        } else {
            thud(fireball);                                                /* nowhere for a step, or too spent to bite: it falls where it struck */
        }
        return;
    }
    if (fireball->pos.y > (float)SCREEN_H || fireball->pos.x + HARPOON_W < screen_left - FIREBALL_EXIT_MARGIN_PX || fireball->pos.x > screen_right + FIREBALL_EXIT_MARGIN_PX) {
        fireball_clear(fireball);
        fireball->events = FIREBALL_EVENT_GONE;
    }
}
