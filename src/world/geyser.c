/*
 * geyser.c - The freezing geysers of Arctic Falls (see geyser.h).
 */
#include "world/geyser.h"

#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"

#define GEYSER_STREAM 0x6E75E2A1u
#define GEYSER_GAP_MIN_COLS 12
#define GEYSER_GAP_MAX_COLS 22
#define CYCLE (GEYSER_REST_TIME + GEYSER_BUBBLE_TIME + GEYSER_ERUPT_TIME)

void geysers_clear(GeyserField *geysers)
{
    memset(geysers, 0, sizeof *geysers);
}

/* Puts it in the state `phase` seconds into the cycle says. */
static void seat(Geyser *geyser, float phase)
{
    if (phase < GEYSER_REST_TIME) {
        geyser->state = GEYSER_RESTING;
        geyser->timer = phase;
    } else if (phase < GEYSER_REST_TIME + GEYSER_BUBBLE_TIME) {
        geyser->state = GEYSER_BUBBLING;
        geyser->timer = phase - GEYSER_REST_TIME;
    } else {
        geyser->state = GEYSER_ERUPTING;
        geyser->timer = phase - GEYSER_REST_TIME - GEYSER_BUBBLE_TIME;
    }
}

bool geysers_add(GeyserField *geysers, float x, float floor_y, float phase)
{
    for (int i = 0; i < MAX_GEYSERS; i++) {
        Geyser *geyser = &geysers->items[i];
        if (geyser->active) {
            continue;
        }
        memset(geyser, 0, sizeof *geyser);
        geyser->active = true;
        geyser->x = x;
        geyser->floor_y = floor_y;
        seat(geyser, phase);
        return true;
    }
    return false;
}

int geysers_place(GeyserField *geysers, const TileMap *map, uint32_t seed, int first_col, int last_col)
{
    geysers_clear(geysers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ GEYSER_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, GEYSER_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_GEYSERS) {
        int row;
        if (!bone_walk_spot(map, col, GEYSER_HEIGHT_ROWS, &row)) {
            col++;
            continue;
        }
        if (geysers_add(geysers, ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE), rng_float(&rng, 0.0f, CYCLE))) {
            placed++;
        }
        col += rng_range(&rng, GEYSER_GAP_MIN_COLS, GEYSER_GAP_MAX_COLS);
    }
    return placed;
}

void geysers_update(GeyserField *geysers)
{
    for (int i = 0; i < MAX_GEYSERS; i++) {
        Geyser *geyser = &geysers->items[i];
        if (!geyser->active) {
            continue;
        }
        geyser->events = 0;
        geyser->timer += TICK_DT;
        if (geyser->state == GEYSER_RESTING && geyser->timer >= GEYSER_REST_TIME) {
            geyser->state = GEYSER_BUBBLING;
            geyser->timer = 0.0f;
            geyser->events |= GEYSER_EVENT_BUBBLE;
        } else if (geyser->state == GEYSER_BUBBLING && geyser->timer >= GEYSER_BUBBLE_TIME) {
            geyser->state = GEYSER_ERUPTING;
            geyser->timer = 0.0f;
            geyser->events |= GEYSER_EVENT_ERUPT;
        } else if (geyser->state == GEYSER_ERUPTING && geyser->timer >= GEYSER_ERUPT_TIME) {
            geyser->state = GEYSER_RESTING;
            geyser->timer = 0.0f;
            geyser->events |= GEYSER_EVENT_SUBSIDE;
        }
    }
}

Rect geyser_rect(const Geyser *geyser)
{
    if (!geyser->active || geyser->state != GEYSER_ERUPTING) {
        return (Rect){ geyser->x, geyser->floor_y, 0.0f, 0.0f };
    }
    const float height = (float)(GEYSER_HEIGHT_ROWS * TILE_SIZE);
    return (Rect){ geyser->x - GEYSER_WIDTH / 2.0f, geyser->floor_y - height, GEYSER_WIDTH, height };
}

int geysers_touching(const GeyserField *geysers, Rect body)
{
    for (int i = 0; i < MAX_GEYSERS; i++) {
        const Geyser *geyser = &geysers->items[i];
        if (geyser->active && geyser->state == GEYSER_ERUPTING && rect_overlaps(geyser_rect(geyser), body)) {
            return i;
        }
    }
    return -1;
}

int geysers_count(const GeyserField *geysers)
{
    int count = 0;
    for (int i = 0; i < MAX_GEYSERS; i++) {
        count += geysers->items[i].active ? 1 : 0;
    }
    return count;
}

float geyser_energy(const Geyser *geyser)
{
    if (geyser->state == GEYSER_ERUPTING) {
        return 1.0f;
    }
    return geyser->state == GEYSER_BUBBLING ? clampf(geyser->timer / GEYSER_BUBBLE_TIME, 0.0f, 1.0f) : 0.0f;
}
