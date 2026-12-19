/*
 * wreck_props.c - What is scattered over the Icebound Wreck (see wreck_props.h).
 */
#include "world/wreck_props.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"

void wreck_props_clear(WreckPropField *props)
{
    memset(props, 0, sizeof *props);
}

bool wreck_props_add(WreckPropField *props, WreckPropKind kind, float x, float y, int variant)
{
    if (props->count >= MAX_WRECK_PROPS) {
        return false;
    }
    props->items[props->count++] = (WreckProp){ .active = true, .kind = kind, .x = x, .y = y, .variant = variant, .armed = kind == WPROP_BELL };
    return true;
}

static bool needs_flat(WreckPropKind kind)
{
    return kind == WPROP_LANTERN || kind == WPROP_FLAG || kind == WPROP_BELL || kind == WPROP_CANNON || kind == WPROP_WHEEL;
}

int wreck_props_scatter(WreckPropField *props, const TileMap *map, uint32_t seed, WreckPropKind kind, int first_col, int last_col, int gap_min, int gap_max)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ (0x3AEC57C1u + (uint32_t)kind * 7919u)));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, gap_max);
    while (col <= last_col) {
        int row;
        bool brick;
        const bool good = needs_flat(kind) ? bone_walk_spot(map, col, 3, &row) : (row = bone_top_row(map, col, &brick)) >= 0 && !brick;
        if (!good) {
            col++;
            continue;
        }
        const float x = ((float)col + 0.5f) * (float)TILE_SIZE;
        if (wreck_props_add(props, kind, x, (float)(row * TILE_SIZE), rng_range(&rng, 0, WRECK_PROP_VARIANTS - 1))) {
            placed++;
        }
        col += rng_range(&rng, gap_min, gap_max);
    }
    return placed;
}

void wreck_props_update(WreckPropField *props, float target_x, float target_y)
{
    props->events = 0;
    for (int i = 0; i < props->count; i++) {
        WreckProp *prop = &props->items[i];
        if (prop->kind != WPROP_BELL) {
            continue;
        }
        if (prop->ring > 0.0f) {
            prop->ring += TICK_DT;
            if (prop->ring >= WRECK_BELL_RANG_TIME) {
                prop->ring = 0.0f;
            }
        }
        const bool near = fabsf(target_x - prop->x) <= WRECK_BELL_RANGE_PX && fabsf(target_y - prop->y) <= (float)(3 * TILE_SIZE);
        if (near && prop->armed) {
            prop->armed = false;
            prop->ring = TICK_DT;
            props->events |= WRECK_PROP_EVENT_BELL;
        } else if (!near && fabsf(target_x - prop->x) > WRECK_BELL_RANGE_PX * 2.0f) {
            prop->armed = true;                                         /* gone away: it will ring again */
        }
    }
}

float wreck_bell_swing(const WreckProp *prop)
{
    if (prop->ring <= 0.0f) {
        return 0.0f;
    }
    return clampf(1.0f - prop->ring / WRECK_BELL_RANG_TIME, 0.0f, 1.0f);
}

int wreck_props_count(const WreckPropField *props, WreckPropKind kind)
{
    int count = 0;
    for (int i = 0; i < props->count; i++) {
        count += props->items[i].kind == kind ? 1 : 0;
    }
    return count;
}
