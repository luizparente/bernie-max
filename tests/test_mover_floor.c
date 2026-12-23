/*
 * test_mover_floor.c - The user's class rule (2026-12-20, Arctic Falls: "moving platforms should never overlap with the floor, EVER in this game"): over its whole travel no moving platform
 * (a catwalk, a lift, a piston, a gear's plank, the falls' floes) puts any part of its slab inside a tile of the level: not the ground, not a block, not a one-way plank. Every theme that lays one,
 * every difficulty, a dozen seeds each.
 */
#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "world/levelgen.h"
#include "world/mover.h"
#include "test.h"

/* The box the slab sweeps: both ends of its travel (a gear: the circle its plank turns on). */
static Rect swept(const Mover *mover)
{
    if (mover->kind == MOVER_GEAR) {
        return (Rect){ mover->from.x - mover->radius, mover->from.y - mover->radius, 2.0f * mover->radius + mover->width, 2.0f * mover->radius + MOVER_THICK };
    }
    const float x0 = mover->from.x < mover->to.x ? mover->from.x : mover->to.x;
    const float x1 = (mover->from.x > mover->to.x ? mover->from.x : mover->to.x) + mover->width;
    const float y0 = mover->from.y < mover->to.y ? mover->from.y : mover->to.y;
    const float y1 = (mover->from.y > mover->to.y ? mover->from.y : mover->to.y) + MOVER_THICK;
    return (Rect){ x0, y0, x1 - x0, y1 - y0 };
}

static int tiles_inside(const TileMap *map, Rect box)
{
    int inside = 0;
    for (int row = tile_first_overlapped(box.y); row <= tile_last_overlapped(box.y + box.h); row++) {
        for (int col = tile_first_overlapped(box.x); col <= tile_last_overlapped(box.x + box.w); col++) {
            const TileType tile = tilemap_get(map, col, row);
            inside += (tile != TILE_EMPTY && tile != TILE_LADDER) ? 1 : 0;
        }
    }
    return inside;
}

static void test_no_moving_platform_of_any_level_overlaps_a_tile(void)
{
    int movers = 0;
    int bad = 0;
    for (int theme = 0; theme <= LEVEL_THEME_HALLS; theme++) {
        if (theme == LEVEL_THEME_SKY || theme == LEVEL_THEME_SLIDE) {
            continue;
        }
        int theme_bad = 0;
        for (int d = 0; d < 3; d++) {
            for (uint32_t seed = 1; seed <= 12; seed++) {
                LevelParams params = level_params_for_theme((LevelTheme)theme, (float)d * 0.5f);
                Level level;
                CHECK(level_generate(&level, &params, seed * 7919u));
                for (int i = 0; i < MAX_MOVERS; i++) {
                    const Mover *mover = theme == LEVEL_THEME_HOTSPRINGS ? &level.hotsprings.movers.items[i] : &level.workshop.movers.items[i];    /* (the springs keep their own) */
                    if (!mover->active) {
                        continue;
                    }
                    movers++;
                    const int inside = tiles_inside(&level.map, swept(mover));
                    theme_bad += inside > 0 ? 1 : 0;
                }
                level_free(&level);
            }
        }
        bad += theme_bad;
        CHECK(theme_bad == 0);                                        /* (a theme that fails is the one whose count shows in the report) */
    }
    CHECK(movers > 0);
    CHECK(bad == 0);
}

static void test_the_last_word_clears_whatever_a_later_feature_laid_in_a_platforms_path(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    for (int col = 0; col < 40; col++) {
        tilemap_set(&map, col, 12, TILE_ICE);
    }
    MoverField movers;
    movers_clear(&movers);
    CHECK(movers_add(&movers, MOVER_LIFT, (Vec2){ 10.0f * TILE_SIZE, 11.0f * TILE_SIZE }, (Vec2){ 10.0f * TILE_SIZE, 6.0f * TILE_SIZE }, (float)(2 * TILE_SIZE), 0.0f));
    CHECK(movers_add_gear(&movers, (Vec2){ 25.0f * TILE_SIZE, 8.0f * TILE_SIZE }, 24.0f, 32.0f, 0.0f));
    tilemap_set(&map, 10, 8, TILE_BRICK);
    tilemap_set(&map, 11, 7, TILE_PRESENT);
    tilemap_set(&map, 12, 7, TILE_BRICK);                                        /* beside the lift: stays */
    tilemap_set(&map, 10, 9, TILE_LADDER);                                       /* a ladder is not in its way */
    tilemap_set(&map, 25, 8, TILE_BRICK);                                        /* in the gear's circle */
    CHECK(movers_clear_paths(&movers, &map) == 3);
    CHECK(tilemap_get(&map, 10, 8) == TILE_EMPTY && tilemap_get(&map, 11, 7) == TILE_EMPTY && tilemap_get(&map, 25, 8) == TILE_EMPTY);
    CHECK(tilemap_get(&map, 12, 7) == TILE_BRICK && tilemap_get(&map, 10, 9) == TILE_LADDER);
    movers_clear(&movers);
    CHECK(movers_clear_paths(&movers, &map) == 0);
    tilemap_free(&map);
}

void test_mover_floor(void)
{
    test_the_last_word_clears_whatever_a_later_feature_laid_in_a_platforms_path();
    test_no_moving_platform_of_any_level_overlaps_a_tile();
}
