/*
 * test_tile_uniformity.c - The ground is drawn the same whatever stands on it (the user, 2026-12-19, angry, twice: "the ground went wrong after I broke some boxes... uniformity is key"). In every built stage
 * and several seeds: take every present (the breakable block) out of the map and not one ground, ice, rock or timber tile is drawn with a different picture than before it was gone.
 */
#include <stdlib.h>

#include "core/config.h"
#include "render/draw_tiles.h"
#include "sdl_check.h"
#include "world/game.h"
#include "world/stage.h"

void test_the_ground_is_drawn_the_same_before_and_after_the_blocks_on_it_are_broken(void)
{
    const StageList stages = stage_list();
    int stages_with_blocks = 0;
    for (int s = 0; s < stages.count; s++) {
        const Stage *stage = stage_at(&stages, s);
        if (stage->coming_soon) {
            continue;
        }
        int blocks = 0;
        int ground = 0;
        for (uint32_t seed = 1; seed <= 6; seed++) {
            Game game;
            CHECK(game_init_stage(&game, 480, stage, seed));
            TileMap *map = &game.map;
            SpriteId *before = (SpriteId *)malloc((size_t)(map->cols * map->rows) * sizeof *before);
            CHECK(before != NULL);
            for (int col = 0; col < map->cols; col++) {
                for (int row = 0; row < map->rows; row++) {
                    before[col * map->rows + row] = themed_tile_sprite(map, col, row, game.params.theme);
                }
            }
            for (int col = 0; col < map->cols; col++) {
                for (int row = 0; row < map->rows; row++) {
                    if (tilemap_get(map, col, row) == TILE_PRESENT) {
                        tilemap_set(map, col, row, TILE_EMPTY);
                        blocks++;
                    }
                }
            }
            for (int col = 0; col < map->cols; col++) {
                for (int row = 1; row < map->rows; row++) {
                    const TileType type = tilemap_get(map, col, row);
                    if (type == TILE_GROUND || type == TILE_ICE || type == TILE_THIN_ICE || type == TILE_ROCK) {
                        ground++;
                        CHECK(themed_tile_sprite(map, col, row, game.params.theme) == before[col * map->rows + row]);
                    }
                }
            }
            free(before);
            game_free(&game);
        }
        CHECK(blocks == 0 || ground > 1000);
        stages_with_blocks += blocks > 0 ? 1 : 0;
    }
    CHECK(stages_with_blocks >= 7);                                              /* (the sky stage has none) */
}
