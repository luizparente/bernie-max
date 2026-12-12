/*
 * test_village_sky.c - The village's sky platforms (world/level_village_sky.h; the user, 2026-12-11: platforms up high that the springs reach, presents to break for coins on
 * them, the Pop Cannon on one instead of on the ground, and then "I was expecting to see more platforms at the top"): every level has plenty, each stands over a spring that
 * really throws him onto it (a green one a low ledge, a red one a high ledge), they carry presents, and the box with the cannon is on one.
 */
#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/coins.h"
#include "npc/villager.h"
#include "world/game.h"
#include "world/level_builder.h"
#include "world/level_village_sky.h"
#include "world/levelgen.h"
#include "world/spring.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480

/* The row of the street under a spring, and the column. */
static int spring_col(const Spring *spring)
{
    return (int)(spring->feet.x / (float)TILE_SIZE);
}

static int spring_street(const Spring *spring)
{
    return (int)(spring->feet.y / (float)TILE_SIZE);
}

/* Is the whole ledge there over this spring: the shelf, seven tiles of it? */
static bool has_ledge(const TileMap *map, const Spring *spring)
{
    const int row = spring_street(spring) - SKY_PLATFORM_ROWS_UP;
    for (int dc = -SKY_PLATFORM_HALF_COLS; dc <= SKY_PLATFORM_HALF_COLS; dc++) {
        if (tilemap_get(map, spring_col(spring) + dc, row) != TILE_SHELF) {
            return false;
        }
    }
    return true;
}

static int ledges_in(const Level *level)
{
    int count = 0;
    for (int i = 0; i < MAX_SPRINGS; i++) {
        count += level->springs.items[i].active && has_ledge(&level->map, &level->springs.items[i]);
    }
    return count;
}

static int presents_in(const TileMap *map)
{
    int count = 0;
    for (int col = 0; col < map->cols; col++) {
        for (int row = 0; row < SKY_PLATFORM_CLEAR_ROWS; row++) {
            count += tilemap_get(map, col, row) == TILE_PRESENT;
        }
    }
    return count;
}

static void test_every_village_has_plenty_of_sky_platforms_with_presents_over_red_springs(void)
{
    int total = 0;
    for (int d = 0; d < 3; d++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_VILLAGE, (float)d * 0.5f);
        for (uint32_t seed = 1; seed <= 20; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed * 17u));
            const int ledges = ledges_in(&level);
            CHECK(ledges >= 8);                                                       /* more than a screenful's worth apart: they are everywhere */
            CHECK(presents_in(&level.map) >= ledges);                                  /* and carry their presents */
            for (int i = 0; i < MAX_SPRINGS; i++) {
                const Spring *spring = &level.springs.items[i];
                if (!spring->active || !has_ledge(&level.map, spring)) {
                    continue;
                }
                CHECK(spring->tall);                                                   /* only a red spring throws him up to it */
                total++;
                const int col = spring_col(spring);
                const int row = spring_street(spring) - SKY_PLATFORM_ROWS_UP;
                for (int dc = -1; dc <= 1; dc++) {
                    CHECK(tilemap_get(&level.map, col + dc, row - 1) == TILE_EMPTY);   /* the middle is open to land in */
                }
                for (int up = 1; up < SKY_PLATFORM_ROWS_UP; up++) {
                    CHECK(tilemap_get(&level.map, col, spring_street(spring) - up) == TILE_EMPTY);       /* the spring's way up is clear */
                }
            }
            level_free(&level);
        }
    }
    CHECK(total > 60 * 12);
}

static void test_a_red_spring_really_throws_him_onto_its_ledge_and_a_green_one_does_not(void)
{
    StageList list = stage_list();
    const Stage *village = stage_at(&list, stage_find(&list, "gingerbread-village"));
    int landed = 0;
    for (uint32_t seed = 1; seed <= 6; seed++) {
        Game game;
        CHECK(game_init_stage(&game, VIEW_W, village, seed * 5u));
        int tried = 0;
        for (int i = 0; i < MAX_SPRINGS && tried < 3; i++) {
            const Spring *spring = &game.springs.items[i];
            if (!spring->active || !has_ledge(&game.map, spring)) {
                continue;
            }
            tried++;
            /* Drop him onto the spring from a little above. */
            const float row_y = (float)((spring_street(spring) - SKY_PLATFORM_ROWS_UP) * TILE_SIZE);
            game.player.body.pos = (Vec2){ spring->feet.x - game.player.body.size.x / 2.0f, spring->feet.y - 60.0f };
            game.player.body.vel = (Vec2){ 0.0f, 0.0f };
            game.player.on_ground = false;
            game.player.invulnerable_timer = 1000.0f;
            Input in = { 0, 0, 0 };
            bool on_ledge = false;
            for (int t = 0; t < 240 && !on_ledge; t++) {
                input_update(&in, 0);
                game_update(&game, &in);
                on_ledge = game.player.on_ground && fabsf(game.player.body.pos.y + game.player.body.size.y - row_y) < 1.0f;
            }
            CHECK(on_ledge);
            landed += on_ledge;
        }
        game_free(&game);
    }
    CHECK(landed >= 18);
    /* The red throw clears the ledge by a margin, and the green one falls short of it. */
    const float green = PLAYER_JUMP_SPEED * (float)SPRING_LOW_BOOST_PERCENT / 100.0f;
    const float red = PLAYER_JUMP_SPEED * (float)SPRING_HIGH_BOOST_PERCENT / 100.0f;
    const float green_apex = green * green / (2.0f * GRAVITY) - SPRING_HEIGHT;
    const float red_apex = red * red / (2.0f * GRAVITY) - SPRING_HEIGHT;
    CHECK(green_apex < (float)(SKY_PLATFORM_ROWS_UP * TILE_SIZE));
    CHECK(red_apex > (float)(SKY_PLATFORM_ROWS_UP * TILE_SIZE) + 8.0f);
}

static void test_the_cannon_stands_on_a_ledge_and_springs_with_ledges_are_added_in_the_gaps(void)
{
    for (int d = 0; d < 3; d++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_VILLAGE, (float)d * 0.5f);
        for (uint32_t seed = 1; seed <= 12; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed * 13u));
            const int box_col = (int)(level.lantern.base.x / (float)TILE_SIZE);
            const int box_row = (int)(level.lantern.base.y / (float)TILE_SIZE);
            bool on_one = false;
            for (int i = 0; i < MAX_SPRINGS; i++) {
                const Spring *spring = &level.springs.items[i];
                on_one = on_one || (spring->active && has_ledge(&level.map, spring) && box_row == spring_street(spring) - SKY_PLATFORM_ROWS_UP &&
                                    abs(box_col - spring_col(spring)) <= SKY_PLATFORM_HALF_COLS);
            }
            CHECK(level.lantern.active && level.lantern.cannon && on_one);
            level_free(&level);
        }
    }
    const LevelParams params = level_params_for_theme(LEVEL_THEME_VILLAGE, 0.5f);
    Level level;
    CHECK(level_generate(&level, &params, 29u));
    /* No spring at all: springs and ledges are added all along the street (the gaps are what the fill is for) and the box moves onto one. */
    springs_clear(&level.springs);
    const int bump = level.village.tunnel_last + 2;                 /* a one-tile bump in the street: no spring or ledge stands over uneven ground */
    int bump_row = 0;
    while (tilemap_get(&level.map, bump, bump_row) != TILE_GROUND) {
        bump_row++;
    }
    tilemap_set(&level.map, bump, bump_row - 1, TILE_GROUND);
    const int added = carve_village_sky(&level, 31u);
    CHECK(added >= 8 && springs_count(&level.springs) == added && ledges_in(&level) >= added - 1);
    int near_bump = 0;
    for (int i = 0; i < MAX_SPRINGS; i++) {
        near_bump += level.springs.items[i].active && abs(spring_col(&level.springs.items[i]) - bump) <= 1;
    }
    CHECK(near_bump == 0);
    CHECK(level.lantern.active && level.lantern.cannon);
    level_free(&level);

    /* A frozen villager standing where a spring would go keeps it away. */
    Level plain, guarded;
    CHECK(level_generate(&plain, &params, 29u));
    CHECK(level_generate(&guarded, &params, 29u));
    springs_clear(&plain.springs);
    springs_clear(&guarded.springs);
    (void)carve_village_sky(&plain, 31u);
    const Spring *first = NULL;
    for (int i = 0; i < MAX_SPRINGS && first == NULL; i++) {
        first = plain.springs.items[i].active ? &plain.springs.items[i] : NULL;
    }
    CHECK(first != NULL);
    guarded.villagers.items[0] = (Villager){ .active = true, .feet = { first->feet.x, first->feet.y } };
    (void)carve_village_sky(&guarded, 31u);
    bool at_first = false;
    for (int i = 0; i < MAX_SPRINGS; i++) {
        at_first = at_first || (guarded.springs.items[i].active && fabsf(guarded.springs.items[i].feet.x - first->feet.x) < VILLAGER_CLEAR_PX);
    }
    CHECK(!at_first);
    level_free(&plain);
    level_free(&guarded);

    /* With the whole street roofed over there is no room anywhere: nothing is added, and nothing is placed. */
    Level roofed;
    CHECK(level_generate(&roofed, &params, 29u));
    springs_clear(&roofed.springs);
    for (int c = 0; c < roofed.map.cols; c++) {
        tilemap_set(&roofed.map, c, 0, TILE_BRICK);
    }
    roofed.lantern.active = false;
    CHECK(carve_village_sky(&roofed, 31u) == 0 && !roofed.lantern.active && springs_count(&roofed.springs) == 0);
    level_free(&roofed);
}

void test_village_sky(void)
{
    test_every_village_has_plenty_of_sky_platforms_with_presents_over_red_springs();
    test_a_red_spring_really_throws_him_onto_its_ledge_and_a_green_one_does_not();
    test_the_cannon_stands_on_a_ledge_and_springs_with_ledges_are_added_in_the_gaps();
}
