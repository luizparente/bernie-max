/*
 * draw_clock_machines.[ch] - The tower's moving works (see draw_clock_machines.h).
 */
#include "render/draw_clock_machines.h"

#include "core/config.h"
#include "render/clock_paint.h"
#include "render/draw_clock_gear.h"
#include "render/draw_clock_hand.h"
#include "render/draw_clock_lift.h"
#include "render/draw_clock_pawl.h"
#include "render/draw_clock_pendulum.h"
#include "render/draw_clock_rack.h"
#include "render/draw_clock_rail.h"
#include "render/draw_clock_spikes.h"
#include "render/draw_clock_weight.h"
#include "render/draw_util.h"

#define REACH          160          /* the widest a machine reaches either side of its place */
#define LIFT_CHAIN_PX  96           /* from a lift's pulleys down to where its deck turns (draw_clock_lift.c) */

typedef void (*Painter)(SDL_Renderer *renderer, const ClockMachine *machine, int origin_x);

void draw_clock_machines(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    static const Painter k_painters[CMACH_KIND_COUNT] = {
        [CMACH_GEAR] = draw_clock_gear,   [CMACH_PENDULUM] = draw_clock_pendulum, [CMACH_RAIL] = draw_clock_rail,
        [CMACH_LIFT] = draw_clock_lift,   [CMACH_RACK] = draw_clock_rack,         [CMACH_HAND] = draw_clock_hand,
        [CMACH_PAWL] = draw_clock_pawl,   [CMACH_WEIGHT] = draw_clock_weight,     [CMACH_SPIKES] = draw_clock_spikes,
    };
    (void)sheet;
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        const ClockMachine *machine = &game->clocktower.machines.items[i];
        const int sx = origin_x + to_pixel(machine->x);
        if (machine->active && sx > -REACH && sx < view_w + REACH) {
            k_painters[machine->kind](renderer, machine, origin_x);
        }
    }
}

/* The planks of the tower hang on iron rods from the works overhead, one at each end of a run. */
static void hang_planks(SDL_Renderer *renderer, const TileMap *map, int origin_x, int view_w)
{
    const int first = -origin_x / TILE_SIZE - 1;
    for (int col = first; col <= first + view_w / TILE_SIZE + 2; col++) {
        for (int row = 1; row < map->rows; row++) {
            if (tilemap_get(map, col, row) != TILE_SHELF) {
                continue;
            }
            const bool left = tilemap_get(map, col - 1, row) != TILE_SHELF;
            const bool right = tilemap_get(map, col + 1, row) != TILE_SHELF;
            if (left || right) {
                clock_post(renderer, origin_x + col * TILE_SIZE + (left ? 3 : TILE_SIZE - 4), 0, row * TILE_SIZE);
            }
        }
    }
}

void draw_clock_supports(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w)
{
    const bool hung = game->clocktower.hung;
    if (hung) {
        hang_planks(renderer, &game->map, origin_x, view_w);
    }
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        const ClockMachine *machine = &game->clocktower.machines.items[i];
        const int sx = origin_x + to_pixel(machine->x);
        const int y = to_pixel(machine->y);
        if (!machine->active || sx <= -REACH || sx >= view_w + REACH) {
            continue;
        }
        if (machine->kind == CMACH_GEAR) {                       /* a low wheel stands on its axle post, a high one hangs from the works overhead */
            const bool low = y > SCREEN_H / 2;
            clock_post(renderer, sx, low ? y : 0, low ? SCREEN_H : y);
        } else if (machine->kind == CMACH_RAIL) {
            const int reach = (int)(machine->size / 2.0f + CLOCK_RAIL_RUN);
            clock_post(renderer, sx - reach, y + 14, SCREEN_H);
            clock_post(renderer, sx + reach, y + 14, SCREEN_H);
        } else if (machine->kind == CMACH_RACK) {
            clock_post(renderer, sx + (int)(machine->size / 2.0f), y + 8, SCREEN_H);
        } else if (hung && machine->kind == CMACH_LIFT) {                 /* the pulley beam hangs from the works overhead */
            clock_post(renderer, sx, 0, y - LIFT_CHAIN_PX - 2);
        } else if (hung && machine->kind == CMACH_HAND) {                 /* the arbor stands on the floor */
            clock_post(renderer, sx, y, SCREEN_H);
        } else if (hung && (machine->kind == CMACH_PENDULUM || machine->kind == CMACH_WEIGHT)) {
            clock_post(renderer, sx, 0, y - 4);
        }
    }
}
