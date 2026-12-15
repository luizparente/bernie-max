/*
 * pass_props.[ch] - What is scattered over Blizzard Pass (see pass_props.h).
 */
#include "world/pass_props.h"

#include <string.h>

#include "core/config.h"
#include "core/rng.h"
#include "npc/bone_ground.h"

void pass_props_clear(PassPropField *props)
{
    memset(props, 0, sizeof *props);
}

bool pass_props_add(PassPropField *props, PassPropKind kind, float x, float y, int variant)
{
    if (props->count >= MAX_PASS_PROPS) {
        return false;
    }
    props->items[props->count++] = (PassProp){ true, kind, x, y, variant };
    return true;
}

static bool needs_flat(PassPropKind kind)
{
    return kind == PROP_SHELTER_ROCK || kind == PROP_HEADSTONE || kind == PROP_LANTERN_POST || kind == PROP_DEAD_TREE;
}

int pass_props_scatter(PassPropField *props, const TileMap *map, uint32_t seed, PassPropKind kind, int first_col, int last_col, int gap_min, int gap_max, Wind *wind)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ (0x9A55F00Du + (uint32_t)kind * 7919u)));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, gap_max);
    while (col <= last_col) {
        int row;
        bool brick;
        const bool good = needs_flat(kind) ? bone_walk_spot(map, col, 1, &row) : (row = bone_top_row(map, col, &brick)) >= 0 && !brick;
        if (!good) {
            col++;
            continue;
        }
        const float x = ((float)col + 0.5f) * (float)TILE_SIZE;
        if (pass_props_add(props, kind, x, (float)(row * TILE_SIZE), rng_range(&rng, 0, PASS_PROP_VARIANTS - 1))) {
            placed++;
            if (wind != NULL && (kind == PROP_SHELTER_ROCK || kind == PROP_HEADSTONE)) {
                (void)wind_add_shelter(wind, x - (float)(WIND_SHELTER_LEE_COLS * TILE_SIZE), x + (float)TILE_SIZE / 2.0f);
            }
        }
        col += rng_range(&rng, gap_min, gap_max);
    }
    return placed;
}

int pass_props_count(const PassPropField *props, PassPropKind kind)
{
    int count = 0;
    for (int i = 0; i < props->count; i++) {
        count += props->items[i].kind == kind ? 1 : 0;
    }
    return count;
}
