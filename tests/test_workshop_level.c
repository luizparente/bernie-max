/*
 * test_workshop_level.c - The Elf Workshop's level (world/level_workshop.h, the workshop branch of levelgen.h): its five parts and the final belt, the hall with its gallery, ladders, elves
 * and the Yo-Yo, the belts, the moving platforms, what stands where, and the numbers per level measured over many seeds.
 */
#include <math.h>
#include <stdio.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "world/game.h"
#include "world/level_builder.h"
#include "world/level_gauntlet.h"
#include "world/level_workshop.h"
#include "world/mover.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "test.h"

#define SEEDS 40

static const float k_difficulties[3] = { 0.0f, 0.5f, 1.0f };

static void test_the_workshop_stage_is_built_and_ends_with_a_belt_instead_of_a_pole(void)
{
    StageList list = stage_list();
    const Stage *stage = stage_at(&list, stage_find(&list, "elf-workshop"));
    CHECK(stage != NULL && stage->theme == LEVEL_THEME_WORKSHOP && !stage->coming_soon);
    Game game;
    CHECK(game_init_stage(&game, 480, stage, 5u));
    CHECK(game.params.theme == LEVEL_THEME_WORKSHOP && game.single_stage && game.has_goal);
    CHECK(game.workshop.layout.hall_first > 0 && game.workshop.layout.exit_first > game.workshop.layout.boiler_first);
    game_update(&game, &(Input){ 0 });
    CHECK(game.player.snowless);                                                      /* no snow is thrown in a factory */
    game_free(&game);
}

/* Climbs the ladder at `ladder_col` from the floor to its top and steps off toward `dir`: he must end standing on the shelf of the gallery, on the far side of it. */
static bool climbs_off_onto_the_shelf(Game *game, int ladder_col, int floor_row, int shelf_row, int dir)
{
    static Input input;
    game_place_player(game, (Vec2){ ((float)ladder_col + 0.5f) * (float)TILE_SIZE, (float)(floor_row * TILE_SIZE) }, dir > 0 ? FACING_RIGHT : FACING_LEFT);
    input_update(&input, 0u);
    game_update(game, &input);
    for (int i = 0; i < 300 && game->player.body.pos.y + game->player.body.size.y > (float)(shelf_row * TILE_SIZE) + 1.0f; i++) {     /* Up: all the way to the top of the ladder */
        input_update(&input, BUTTON_UP);
        game_update(game, &input);
    }
    for (int i = 0; i < 90; i++) {                                                    /* then toward the shelf, as the player does */
        input_update(&input, dir > 0 ? (BUTTON_UP | BUTTON_RIGHT) : (BUTTON_UP | BUTTON_LEFT));
        game_update(game, &input);
    }
    for (int i = 0; i < 30; i++) {
        input_update(&input, 0u);
        game_update(game, &input);
    }
    const float feet = game->player.body.pos.y + game->player.body.size.y;
    const float middle = game->player.body.pos.x + game->player.body.size.x / 2.0f;
    return game->player.on_ground && !game->player.climbing && fabsf(feet - (float)(shelf_row * TILE_SIZE)) < 0.6f &&
           (middle - ((float)ladder_col + 0.5f) * (float)TILE_SIZE) * (float)dir > (float)TILE_SIZE;
}

static void test_bernie_climbs_off_both_gallery_ladders_onto_the_shelf(void)
{
    StageList list = stage_list();
    const Stage *stage = stage_at(&list, stage_find(&list, "elf-workshop"));
    for (uint32_t seed = 1u; seed <= 6u; seed++) {
        Game game;
        CHECK(game_init_stage(&game, 480, stage, seed));
        const WorkshopLayout *lay = &game.workshop.layout;
        CHECK(lay->hall_first > 0);
        const int first = lay->hall_first + WORKSHOP_HALL_EDGE_COLS;
        const int last = lay->hall_last - WORKSHOP_HALL_EDGE_COLS;
        int shelf_row = -1;
        for (int row = 0; row < game.map.rows && shelf_row < 0; row++) {
            shelf_row = tilemap_get(&game.map, first, row) == TILE_SHELF ? row : -1;
        }
        CHECK(shelf_row > 0);
        const int floor_row = shelf_row + WORKSHOP_HALL_GALLERY_ROWS;
        CHECK(climbs_off_onto_the_shelf(&game, first - 1, floor_row, shelf_row, 1));          /* the left ladder: step off to the right */
        CHECK(climbs_off_onto_the_shelf(&game, last + 1, floor_row, shelf_row, -1));          /* the right ladder: step off to the left */
        game_free(&game);
    }
}

/* Holds `buttons` for `ticks` ticks. */
static void hold(Game *game, unsigned buttons, int ticks)
{
    static Input input;
    for (int i = 0; i < ticks; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

/* The Clockwork Yo-Yo stands in the loft, behind a hatch that only the fifth freed elf opens: with an elf still caged he climbs the ladder and goes no further, with all five free
 * he climbs through, walks to the box and takes it. */
static void test_the_yo_yo_waits_in_the_loft_until_every_elf_is_free(void)
{
    StageList list = stage_list();
    const Stage *stage = stage_at(&list, stage_find(&list, "elf-workshop"));
    for (uint32_t seed = 1u; seed <= 6u; seed++) {
        Game game;
        CHECK(game_init_stage(&game, 480, stage, seed));
        const Attic *loft = &game.workshop.attic;
        const WorkshopLayout *lay = &game.workshop.layout;
        CHECK(loft->present && game.lantern_item.active && game.lantern_item.yoyo);
        const int shelf_col = loft->hatch_col;
        int shelf_row = -1;
        for (int row = attic_floor_row() + 1; row < game.map.rows && shelf_row < 0; row++) {
            shelf_row = tilemap_get(&game.map, shelf_col, row) == TILE_SHELF ? row : -1;
        }
        CHECK(shelf_row > 0 && lay->hall_first > 0);
        const Vec2 on_the_shelf = { ((float)shelf_col + 0.5f) * (float)TILE_SIZE, (float)(shelf_row * TILE_SIZE) };
        /* One elf still in its cage: the hatch holds. */
        int freed = 0;
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            if (game.villagers.items[i].active && freed < villagers_count(&game.villagers) - 1) {
                game.villagers.items[i].state = VILLAGER_FREE;
                freed++;
            }
        }
        CHECK(!villagers_all_freed(&game.villagers));
        game_place_player(&game, on_the_shelf, FACING_RIGHT);
        hold(&game, 0u, 2);
        hold(&game, BUTTON_UP, 150);
        hold(&game, BUTTON_UP | BUTTON_RIGHT, 150);
        CHECK(!attic_is_open(&game.workshop.attic) && game.lantern_item.active && !game.player.lantern_is_yoyo);
        CHECK(game.player.body.pos.y > (float)(attic_floor_row() * TILE_SIZE));                      /* he never got into the loft */
        /* The last one free: the hatch swings open and he can get to it. */
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            if (game.villagers.items[i].active) {
                game.villagers.items[i].state = VILLAGER_FREE;
            }
        }
        hold(&game, 0u, (int)(ATTIC_OPEN_TIME * (float)TICKS_PER_SECOND) + 10);
        CHECK(attic_is_open(&game.workshop.attic) && game.lantern_item.active);
        game_place_player(&game, on_the_shelf, FACING_RIGHT);
        hold(&game, 0u, 2);
        for (int i = 0; i < 400 && game.player.body.pos.y + game.player.body.size.y > (float)(attic_floor_row() * TILE_SIZE) + 1.0f; i++) {
            hold(&game, BUTTON_UP, 1);
        }
        for (int i = 0; i < 120 && game.player.body.pos.x + game.player.body.size.x / 2.0f < game.lantern_item.base.x - 6.0f; i++) {          /* up through the hatch, then along the loft to the box */
            hold(&game, BUTTON_UP | BUTTON_RIGHT, 1);
        }
        hold(&game, 0u, 12);
        hold(&game, BUTTON_DOWN, 20);                                                                /* crouch in front of it, as he does to lift any item */
        CHECK(!game.lantern_item.active && game.player.lantern_is_yoyo);                             /* the Yo-Yo is his */
        CHECK(game.player.body.pos.y < (float)(attic_floor_row() * TILE_SIZE));                      /* and he is up in the loft */
        game_free(&game);
    }
}

/* Rides the lift to the moment its top is `gap` px under the shelf at the top of its travel, then walks off onto the shelf: he must stand on it, not drop through. */
static bool walks_off_the_lift_onto_the_shelf(Game *game, const Mover *lift_start, float gap)
{
    static Input input;
    const int index = (int)(lift_start - game->workshop.movers.items);
    const Mover *lift = &game->workshop.movers.items[index];
    const float shelf_top = lift->to.y;
    game_place_player(game, (Vec2){ lift->pos.x + lift->width / 2.0f - 6.0f, lift->pos.y }, FACING_RIGHT);
    for (int i = 0; i < 2000 && lift->pos.y - shelf_top > gap; i++) {                 /* idle: the lift carries him up */
        input_update(&input, 0u);
        game_update(game, &input);
    }
    if (lift->pos.y - shelf_top > gap) {
        return false;                                                                 /* the lift never came up there: the test is wrong, not the game */
    }
    const float x_before = game->player.body.pos.x;
    for (int i = 0; i < 50; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(game, &input);
    }
    for (int i = 0; i < 20; i++) {
        input_update(&input, 0u);
        game_update(game, &input);
    }
    const float feet = game->player.body.pos.y + game->player.body.size.y;
    return game->player.body.pos.x > x_before + lift->width / 2.0f && game->player.on_ground && fabsf(feet - shelf_top) < 0.6f;
}

/* The other way: from the shelf onto the lift, when its top is `gap` px under the shelf. He must stand on the lift, not drop to the floor. */
static bool walks_from_the_shelf_onto_the_lift(Game *game, const Mover *lift_start, float gap)
{
    static Input input;
    const int index = (int)(lift_start - game->workshop.movers.items);
    const Mover *lift = &game->workshop.movers.items[index];
    const float shelf_top = lift->to.y;
    game_place_player(game, (Vec2){ lift->pos.x + lift->width + 8.0f, shelf_top }, FACING_LEFT);
    for (int i = 0; i < 3; i++) {                                                     /* (he lands on the shelf first, whatever phase the lift began in) */
        input_update(&input, 0u);
        game_update(game, &input);
    }
    for (int i = 0; i < 2000 && lift->pos.y - shelf_top > gap; i++) {
        input_update(&input, 0u);
        game_update(game, &input);
    }
    if (lift->pos.y - shelf_top > gap || !game->player.on_ground) {
        return false;
    }
    for (int i = 0; i < 14; i++) {
        input_update(&input, BUTTON_LEFT);
        game_update(game, &input);
    }
    for (int i = 0; i < 10; i++) {
        input_update(&input, 0u);
        game_update(game, &input);
    }
    const float feet = game->player.body.pos.y + game->player.body.size.y;
    return game->player.on_ground && fabsf(feet - lift->pos.y) < 0.6f && game->player.body.pos.x < lift->pos.x + lift->width;
}

static void test_bernie_walks_off_a_lift_onto_the_shelf_wherever_the_lift_is_near_the_top(void)
{
    StageList list = stage_list();
    const Stage *stage = stage_at(&list, stage_find(&list, "elf-workshop"));
    const float k_gaps[5] = { 0.05f, 0.6f, 1.5f, 2.5f, 4.0f };
    int tested = 0;
    for (uint32_t seed = 1u; seed <= 3u; seed++) {
        for (int g = 0; g < 5; g++) {
            Game game;
            CHECK(game_init_stage(&game, 480, stage, seed));
            for (int i = 0; i < MAX_MOVERS; i++) {
                if (game.workshop.movers.items[i].active && game.workshop.movers.items[i].kind == MOVER_LIFT) {
                    CHECK(walks_off_the_lift_onto_the_shelf(&game, &game.workshop.movers.items[i], k_gaps[g]));
                    tested++;
                    Game again;
                    CHECK(game_init_stage(&again, 480, stage, seed));
                    CHECK(walks_from_the_shelf_onto_the_lift(&again, &again.workshop.movers.items[i], k_gaps[g]));
                    game_free(&again);
                    break;
                }
            }
            game_free(&game);
        }
    }
    CHECK(tested == 15);
}

static void test_the_zones_run_in_order_along_the_level(void)
{
    const int length = 850;
    WorkshopLayout layout = { 0 };
    WorkshopZone last = WORKSHOP_ZONE_DOCK;
    for (int col = 0; col < length; col++) {                                          /* before the hall is laid: no hall, no boiler */
        const WorkshopZone zone = workshop_zone_at(col, length, &layout);
        CHECK(zone >= last && zone < WORKSHOP_ZONE_COUNT && zone != WORKSHOP_ZONE_HALL && zone != WORKSHOP_ZONE_BOILER);
        last = zone;
    }
    layout.hall_first = 450;
    layout.hall_last = 487;
    layout.boiler_first = 488;
    last = WORKSHOP_ZONE_DOCK;
    for (int col = 0; col < length; col++) {
        const WorkshopZone zone = workshop_zone_at(col, length, &layout);
        CHECK(zone >= last && zone < WORKSHOP_ZONE_COUNT);
        last = zone;
    }
    CHECK(workshop_zone_at(0, length, &layout) == WORKSHOP_ZONE_DOCK);
    CHECK(workshop_zone_at((int)((float)length * WORKSHOP_ALLEY_FROM_SHARE) + 1, length, &layout) == WORKSHOP_ZONE_ALLEY);
    CHECK(workshop_zone_at((int)((float)length * WORKSHOP_LOFT_FROM_SHARE) + 1, length, &layout) == WORKSHOP_ZONE_LOFT);
    CHECK(workshop_zone_at(450, length, &layout) == WORKSHOP_ZONE_HALL && workshop_zone_at(487, length, &layout) == WORKSHOP_ZONE_HALL);
    CHECK(workshop_zone_at(488, length, &layout) == WORKSHOP_ZONE_BOILER);
    CHECK(workshop_zone_at(length - WORKSHOP_EXIT_COLS, length, &layout) == WORKSHOP_ZONE_EXIT && workshop_zone_at(length - 1, length, &layout) == WORKSHOP_ZONE_EXIT);
}

static void test_each_part_favours_other_hazards_and_the_hall_and_the_exit_are_flat(void)
{
    LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    Builder b = { 0 };
    b.params = &params;
    b.layout = (WorkshopLayout){ .hall_first = 450, .hall_last = 487, .boiler_first = 488 };
    const struct { int col; HazardKind kind; int expected_percent; } k_rows[] = {
        { 10, HAZARD_BLOCK, 160 }, { 150, HAZARD_PIT, 130 }, { 400, HAZARD_STEP, 320 }, { 460, HAZARD_PIT, 0 }, { 600, HAZARD_PIT, 220 }, { 840, HAZARD_BLOCK, 0 },
    };
    for (size_t i = 0; i < sizeof k_rows / sizeof k_rows[0]; i++) {
        b.col = k_rows[i].col;
        CHECK(workshop_scale_weight(&b, k_rows[i].kind, 100) == k_rows[i].expected_percent);
    }
}

static void test_the_hall_is_due_once_after_its_share_and_only_if_it_fits(void)
{
    LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    Builder b = { 0 };
    b.params = &params;
    WorkshopLayout layout = { 0 };
    const int due_col = (int)((float)params.length_cols * WORKSHOP_HALL_FROM_SHARE) + 1;
    const int limit = params.length_cols - WORKSHOP_EXIT_COLS;
    b.col = due_col - 20;
    CHECK(!workshop_hall_due(&b, &layout, limit));                                    /* too early */
    b.col = due_col;
    CHECK(workshop_hall_due(&b, &layout, limit));
    CHECK(!workshop_hall_due(&b, &layout, due_col + 2));                              /* no room for it before the limit */
    layout.hall_first = 100;
    CHECK(!workshop_hall_due(&b, &layout, limit));                                    /* already laid */
}

static void test_a_level_too_short_for_the_hall_has_none_and_still_works(void)
{
    LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    params.length_cols = WORKSHOP_EXIT_COLS + 40;
    Level level;
    CHECK(level_generate(&level, &params, 3u));
    CHECK(level.workshop.layout.hall_first == 0);
    CHECK(!level.lantern.active && level.goal_col > 0);                               /* no Yo-Yo without a hall */
    level_free(&level);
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

static void test_the_hall_has_its_gallery_ladders_elves_presents_and_the_yoyo(void)
{
    for (size_t d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 12; seed++) {
            const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, k_difficulties[d]);
            Level level;
            CHECK(level_generate(&level, &params, seed * 77u));
            const WorkshopLayout *lay = &level.workshop.layout;
            CHECK(0 < lay->alley_first && lay->alley_first < lay->loft_first && lay->loft_first < lay->hall_first);
            CHECK(lay->hall_last - lay->hall_first + 1 == WORKSHOP_HALL_COLS);
            CHECK(lay->boiler_first == lay->hall_last + 1 && lay->boiler_first < lay->exit_first);
            CHECK(level.goal_col > lay->exit_first && level.goal_col < params.length_cols);
            const TileMap *map = &level.map;
            const int floor = floor_row(map, lay->hall_first + 2);
            const int top = floor - WORKSHOP_HALL_GALLERY_ROWS;
            const int first = lay->hall_first + WORKSHOP_HALL_EDGE_COLS;
            const int last = lay->hall_last - WORKSHOP_HALL_EDGE_COLS;
            for (int col = lay->hall_first; col <= lay->hall_last; col++) {
                CHECK(floor_row(map, col) == floor);                                  /* the hall's floor is flat */
            }
            for (int col = first; col <= last; col++) {
                CHECK(tilemap_get(map, col, top) == TILE_SHELF);                      /* the gallery is whole */
            }
            for (int row = top - 1; row < floor; row++) {                             /* a ladder up at each end reaches it from the floor */
                CHECK(tilemap_get(map, first - 1, row) == TILE_LADDER && tilemap_get(map, last + 1, row) == TILE_LADDER);
            }
            CHECK(tilemap_is_solid(map, first - 1, floor) && tilemap_is_solid(map, last + 1, floor));
            int presents = 0;
            for (int col = first; col <= last; col++) {
                presents += tilemap_get(map, col, top - 1) == TILE_PRESENT ? 1 : 0;
            }
            CHECK(presents == WORKSHOP_GALLERY_PRESENTS);
            CHECK(level.lantern.active && level.lantern.yoyo && !level.lantern.cannon);        /* the Clockwork Yo-Yo, in its gift box in the hidden loft over the gallery */
            const Attic *loft = &level.workshop.attic;
            CHECK(loft->present && level.lantern.base.x > (float)((loft->left + 1) * TILE_SIZE) && level.lantern.base.x < (float)(loft->right * TILE_SIZE));
            CHECK_NEAR(level.lantern.base.y, (float)(attic_floor_row() * TILE_SIZE), 0.001);
            CHECK(tilemap_get(map, (int)(level.lantern.base.x / (float)TILE_SIZE), attic_floor_row() - 1) == TILE_EMPTY);          /* standing in the open: not inside a present */
            int floor_elves = 0;
            int gallery_elves = 0;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                if (level.villagers.items[i].active) {
                    const Vec2 f = level.villagers.items[i].feet;
                    CHECK(f.x > (float)(lay->hall_first * TILE_SIZE) && f.x < (float)((lay->hall_last + 1) * TILE_SIZE));
                    /* None of the five blocks him: nothing solid (a gift box, a block, the shelf's own tile) stands where a cage does, on the floor or the gallery. */
                    const Rect cage = villager_rect(&level.villagers.items[i]);
                    CHECK(!tilemap_rect_is_blocked(map, (Rect){ cage.x, cage.y, cage.w, cage.h - 1.0f }));
                    CHECK(!tilemap_rect_is_blocked(map, (Rect){ cage.x - 2.0f, cage.y, cage.w + 4.0f, cage.h - 1.0f }));
                    floor_elves += f.y == (float)(floor * TILE_SIZE) ? 1 : 0;
                    gallery_elves += f.y == (float)(top * TILE_SIZE) ? 1 : 0;
                }
            }
            CHECK(floor_elves == WORKSHOP_FLOOR_ELVES && gallery_elves == WORKSHOP_GALLERY_ELVES);
            level_free(&level);
        }
    }
}

static void test_the_last_belt_carries_him_out_to_the_end(void)
{
    for (size_t d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 12; seed++) {
            const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, k_difficulties[d]);
            Level level;
            CHECK(level_generate(&level, &params, seed * 131u));
            const int from = level.workshop.layout.exit_first + 3;
            const int row = floor_row(&level.map, from);
            for (int col = from; col <= level.goal_col + 2; col++) {
                CHECK(tilemap_get(&level.map, col, row) == TILE_BELT);
            }
            const int index = belts_at(&level.workshop.belts, from);
            CHECK(index >= 0 && belt_direction(&level.workshop.belts.items[index]) == -1);                  /* against him */
            CHECK_NEAR(belt_velocity(&level.workshop.belts.items[index]), -BELT_FINAL_SPEED, 0.001);
            CHECK(!level.workshop.belts.items[index].switching);
            level_free(&level);
        }
    }
}

/* The gauntlet is only laid where the last belt really is: with no exit zone, or no belt where the stretch begins, it places nobody. */
static int soldiers_standing(const Level *level)
{
    int count = 0;
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        count += level->workshop.trundlers.items[i].active ? 1 : 0;
    }
    return count;
}

static void test_the_gauntlet_is_not_laid_without_a_final_belt(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    Level level;
    CHECK(level_generate(&level, &params, 131u));
    const int before = soldiers_standing(&level);
    CHECK(before > 0);                                          /* (the real level has them, the parade included) */

    const int exit_first = level.workshop.layout.exit_first;
    level.workshop.layout.exit_first = 0;                       /* no exit zone was laid out */
    CHECK(level_gauntlet(&level, 1u) == 0);
    CHECK(soldiers_standing(&level) == before);

    level.workshop.layout.exit_first = level.map.cols;          /* ...or the stretch would begin past the map: no belt in that column */
    CHECK(level_gauntlet(&level, 1u) == 0);
    CHECK(soldiers_standing(&level) == before);

    level.workshop.layout.exit_first = exit_first;              /* and as it was, it lays them (a second time over, on the same seed) */
    CHECK(level_gauntlet(&level, 1u) > 0);
    CHECK(soldiers_standing(&level) > before);
    level_free(&level);
}

/* The last stretch is a gauntlet: WORKSHOP_GAUNTLET_SOLDIERS soldiers in every coat at random places on the belt that runs against him, each marching either way, and a train on its rail; it can
 * still be crossed (the belt is slower than he runs). */
static void test_the_final_belt_is_crowded_with_soldiers_in_every_coat_and_a_train(void)
{
    CHECK(BELT_FINAL_SPEED < PLAYER_MAX_SPEED && BELT_FINAL_SPEED > BELT_SPEED_FAST);          /* faster than any other belt, yet never faster than he runs */
    int every_coat[TRUNDLER_COATS] = { 0 };
    for (size_t d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 6; seed++) {
            const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, k_difficulties[d]);
            Level level;
            CHECK(level_generate(&level, &params, seed * 131u));
            const WorkshopLayout *lay = &level.workshop.layout;
            const float from = (float)((lay->exit_first + WORKSHOP_GAUNTLET_FROM_COLS) * TILE_SIZE);
            const float to = (float)((level.goal_col - WORKSHOP_GAUNTLET_POLE_COLS + 1) * TILE_SIZE);
            int on_the_belt = 0;
            int coats[TRUNDLER_COATS] = { 0 };
            int lefts = 0;
            int rights = 0;
            float lowest_x = 1e9f;
            float highest_x = -1e9f;
            for (int i = 0; i < MAX_TRUNDLERS; i++) {
                const Trundler *t = &level.workshop.trundlers.items[i];
                if (t->active && t->home_x >= from && t->home_x <= to) {
                    on_the_belt++;
                    coats[t->coat]++;
                    lefts += t->facing < 0 ? 1 : 0;
                    rights += t->facing > 0 ? 1 : 0;
                    lowest_x = fminf(lowest_x, t->home_x);
                    highest_x = fmaxf(highest_x, t->home_x);
                    CHECK(t->parade);
                    CHECK(t->state == TRUNDLER_WALKING && t->body.pos.y + t->body.size.y == (float)(floor_row(&level.map, lay->exit_first + 3) * TILE_SIZE));
                } else if (t->active) {
                    CHECK(!t->parade && t->coat < TRUNDLER_STREET_COATS);                                   /* the soldiers along the level keep to red and blue */
                }
            }
            CHECK(on_the_belt == WORKSHOP_GAUNTLET_SOLDIERS);
            for (int coat = 0; coat < TRUNDLER_COATS; coat++) {
                every_coat[coat] += coats[coat];
            }
            int trains = 0;
            for (int i = 0; i < MAX_CHUGGERS; i++) {
                const Chugger *c = &level.workshop.chuggers.items[i];
                trains += c->active && c->rail_left >= from && c->rail_right <= to ? 1 : 0;
            }
            CHECK(trains == 1);
            CHECK(lefts > 0 && rights > 0 && lefts + rights == WORKSHOP_GAUNTLET_SOLDIERS);        /* some march each way */
            CHECK(highest_x - lowest_x > (to - from) / 2.0f);                                       /* spread over the belt, not bunched */
            level_free(&level);
        }
    }
    for (int coat = 0; coat < TRUNDLER_COATS; coat++) {
        CHECK(every_coat[coat] > 0);                                                      /* over the 18 levels every coat turns up */
    }
}

/* The belt runs against him at 85 px/s, but a soldier of the parade is not dragged along by it: a minute later every one is still marching about the place it was put (the soldiers along
 * the level are still dragged by a belt, as before). */
static void test_the_parade_is_not_dragged_by_the_running_belt(void)
{
    StageList list = stage_list();
    const Stage *stage = stage_at(&list, stage_find(&list, "elf-workshop"));
    static Game game;
    CHECK(game_init_stage(&game, 480, stage, 5u));
    float home[MAX_TRUNDLERS];
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        home[i] = game.workshop.trundlers.items[i].home_x;
    }
    static Input input;
    for (int i = 0; i < 60 * 60; i++) {
        input_update(&input, 0u);
        game_update(&game, &input);
    }
    int parade = 0;
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        const Trundler *t = &game.workshop.trundlers.items[i];
        if (t->active && t->parade) {
            parade++;
            CHECK(t->home_x == home[i]);
            CHECK(fabsf(t->body.pos.x + t->body.size.x / 2.0f - t->home_x) <= TRUNDLER_PATROL_RADIUS_PX + 4.0f);
        }
    }
    CHECK(parade == WORKSHOP_GAUNTLET_SOLDIERS);
    game_free(&game);
}

static bool clear_of_cages(const Level *level, float x, float own_radius)
{
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (level->villagers.items[i].active && fabsf(level->villagers.items[i].feet.x - x) < WORKSHOP_CLEAR_PX + own_radius - 1.0f) {
            return false;
        }
    }
    return true;
}

/* A level has the hidden loft's secret chute: a warp that is flagged `secret`. */
static bool secret_here(const Workshop *w)
{
    for (int i = 0; i < MAX_WARPS; i++) {
        if (w->warps.items[i].active && w->warps.items[i].secret) {
            return true;
        }
    }
    return false;
}

/* Every count per level over 40 seeds x 3 difficulties: the numbers quoted in the report. */
static void test_what_stands_in_a_workshop_level_is_counted_and_nothing_stands_on_a_cage(void)
{
    int least[13] = { 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999, 9999 };
    int most[13] = { 0 };
    long total[13] = { 0 };
    int runs = 0;
    int secrets = 0;
    int levels_with_loft = 0;
    int levels_with_chute = 0;
    int pairs_hist[6] = { 0 };
    int levels_with_tinsel = 0;
    for (size_t d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= SEEDS; seed++) {
            const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, k_difficulties[d]);
            Level level;
            CHECK(level_generate(&level, &params, seed * 6007u + (uint32_t)d));
            const Workshop *w = &level.workshop;
            int gears = 0;
            for (int g = 0; g < MAX_MOVERS; g++) {
                gears += w->movers.items[g].active && w->movers.items[g].kind == MOVER_GEAR ? 1 : 0;
            }
            const int counts[13] = { belts_count(&w->belts), movers_count(&w->movers), steams_count(&w->steams), presses_count(&w->presses), valves_count(&w->valves),
                                     rollers_chutes(&w->rollers), trundlers_count(&w->trundlers), jumpers_count(&w->jumpers), chuggers_count(&w->chuggers),
                                     warps_count(&w->warps), cogs_count(&w->cogs), tinsels_count(&w->tinsels), gears };
            for (int k = 0; k < 13; k++) {
                least[k] = counts[k] < least[k] ? counts[k] : least[k];
                most[k] = counts[k] > most[k] ? counts[k] : most[k];
                total[k] += counts[k];
            }
            runs++;
            CHECK(counts[0] < MAX_BELTS && counts[1] < MAX_MOVERS && counts[2] < MAX_STEAMS && counts[3] <= MAX_PRESSES && counts[4] < MAX_VALVES);    /* no pool is full at the thickest seed */
            CHECK(counts[5] < MAX_CHUTES && counts[6] < MAX_TRUNDLERS && counts[7] < MAX_JUMPERS && counts[8] < MAX_CHUGGERS);
            for (int i = 0; i < MAX_STEAMS; i++) {
                if (w->steams.items[i].active) {
                    CHECK(clear_of_cages(&level, w->steams.items[i].base.x, STEAM_JET_WIDTH / 2.0f));
                    CHECK(w->steams.items[i].group >= -1 && w->steams.items[i].group < MAX_VALVES);
                }
            }
            for (int i = 0; i < MAX_PRESSES; i++) {
                if (w->presses.items[i].active) {
                    CHECK(clear_of_cages(&level, w->presses.items[i].base.x, PRESS_WIDTH / 2.0f));
                }
            }
            for (int i = 0; i < MAX_JUMPERS; i++) {
                if (w->jumpers.items[i].active) {
                    CHECK(clear_of_cages(&level, w->jumpers.items[i].feet.x, JUMPER_BOX_WIDTH / 2.0f));
                }
            }
            for (int i = 0; i < MAX_TRUNDLERS; i++) {
                if (w->trundlers.items[i].active) {
                    CHECK(clear_of_cages(&level, w->trundlers.items[i].home_x, WORKSHOP_CLEAR_PX / 2.0f));
                }
            }
            for (int i = 0; i < MAX_CHUGGERS; i++) {
                if (w->chuggers.items[i].active) {                                    /* a track's whole length keeps clear of every cage */
                    const Chugger *track = &w->chuggers.items[i];
                    CHECK(clear_of_cages(&level, (track->rail_left + track->rail_right + CHUGGER_WIDTH) / 2.0f, (float)(CHUGGER_RAIL_COLS * TILE_SIZE) / 2.0f));
                }
            }
            for (int i = 0; i < MAX_WARPS; i++) {                                 /* the toy-chute pipes */
                const Warp *warp = &w->warps.items[i];
                if (!warp->active) {
                    continue;
                }
                secrets += warp->secret ? 1 : 0;
                CHECK(warp->out.x > warp->in.x && clear_of_cages(&level, warp->out.x, (float)TILE_SIZE));
                const int out_col = (int)(warp->out.x / (float)TILE_SIZE) - 1;
                const int out_row = (int)(warp->out.y / (float)TILE_SIZE);
                CHECK(tilemap_get(&level.map, out_col, out_row - 1) == TILE_BRICK && tilemap_get(&level.map, out_col + 1, out_row - 2) == TILE_BRICK);
                if (!warp->secret) {
                    const int in_col = (int)(warp->in.x / (float)TILE_SIZE) - 1;
                    const int in_row = (int)(warp->in.y / (float)TILE_SIZE);
                    CHECK(tilemap_get(&level.map, in_col, in_row - 1) == TILE_BRICK && tilemap_get(&level.map, in_col + 1, in_row - 2) == TILE_BRICK && clear_of_cages(&level, warp->in.x, (float)TILE_SIZE));
                    CHECK((warp->out.x - warp->in.x) / (float)TILE_SIZE >= (float)WARP_SKIP_MIN_COLS - 1.0f);
                }
                for (int t = 0; t < MAX_TRUNDLERS; t++) {                           /* no soldier, box or engine stands on a pipe */
                    CHECK(!w->trundlers.items[t].active || (fabsf(w->trundlers.items[t].home_x - warp->out.x) > (float)TILE_SIZE && (warp->secret || fabsf(w->trundlers.items[t].home_x - warp->in.x) > (float)TILE_SIZE)));
                }
            }
            levels_with_tinsel += counts[11] > 0 ? 1 : 0;
            pairs_hist[counts[9] - (secret_here(w) ? 1 : 0) < 6 ? counts[9] - (secret_here(w) ? 1 : 0) : 5]++;
            if (w->attic.present) {                                                  /* the hidden loft over the gallery: ladder from the shelf, a flush chute in its floor */
                const int shelf_row = floor_row(&level.map, w->layout.hall_first + 2) - WORKSHOP_HALL_GALLERY_ROWS;
                CHECK(tilemap_get(&level.map, w->attic.hatch_col, shelf_row) == TILE_SHELF && tilemap_get(&level.map, w->attic.hatch_col, shelf_row - 1) == TILE_LADDER);
                CHECK(tilemap_get(&level.map, w->attic.hatch_col, attic_floor_row()) == TILE_BRICK && !attic_is_open(&w->attic));
                int boxes = 0;
                for (int col = w->layout.hall_first; col <= w->layout.hall_last; col++) {
                    boxes += tilemap_get(&level.map, col, shelf_row - 1) == TILE_PRESENT ? 1 : 0;
                }
                CHECK(boxes == WORKSHOP_GALLERY_PRESENTS);                              /* (the ladder never took a gift box's place) */
                levels_with_loft++;
                levels_with_chute += w->attic.present && secret_here(w) ? 1 : 0;
            }
            for (int i = 0; i < MAX_MOVERS; i++) {                                    /* a gear platform: its low swing a hop above the floor, its shelf a hop above its high swing */
                const Mover *gear = &w->movers.items[i];
                if (!gear->active || gear->kind != MOVER_GEAR) {
                    continue;
                }
                const float floor_top = gear->from.y + 3.5f * (float)TILE_SIZE;
                CHECK(floor_top - (gear->from.y + gear->radius) <= PLAYER_JUMP_HEIGHT - 20.0f);
                const int mid = (int)(gear->from.x / (float)TILE_SIZE);
                const int shelf_row = (int)(floor_top / (float)TILE_SIZE) - 7;
                CHECK(tilemap_get(&level.map, mid + 2, shelf_row) == TILE_SHELF);
                CHECK((float)(shelf_row * TILE_SIZE) <= gear->from.y - gear->radius && (gear->from.y - gear->radius) - (float)(shelf_row * TILE_SIZE) <= PLAYER_JUMP_HEIGHT - 20.0f);
            }
            for (int i = 0; i < MAX_COGS; i++) {                                      /* a wall gear sits on a wall face, a step two rows or more tall */
                const Cog *cog = &w->cogs.items[i];
                if (cog->active) {
                    const int col = (int)(cog->centre.x / (float)TILE_SIZE);
                    CHECK(tilemap_is_solid(&level.map, col, (int)(cog->centre.y / (float)TILE_SIZE)) && !tilemap_is_solid(&level.map, col - 1, (int)(cog->centre.y / (float)TILE_SIZE)));
                }
            }
            level_free(&level);
        }
    }
    printf("  workshop ordinary pipe pairs per level: 0:%d 1:%d 2:%d 3:%d 4:%d 5+:%d\n", pairs_hist[0], pairs_hist[1], pairs_hist[2], pairs_hist[3], pairs_hist[4], pairs_hist[5]);
    printf("  workshop levels with tinsel: %d of %d\n", levels_with_tinsel, runs);
    printf("  workshop levels with a hidden loft: %d of %d, with its chute: %d\n", levels_with_loft, runs, levels_with_chute);
    CHECK(levels_with_loft == runs && secrets >= levels_with_chute);
    static const char *const k_names[13] = { "belts", "movers", "vents", "presses", "valves", "chutes", "soldiers", "jack-in-the-boxes", "locomotives", "warps", "wall cogs", "tinsel curtains", "gear platforms" };
    for (int k = 0; k < 13; k++) {
        printf("  workshop %-18s per level: %d to %d (average %.1f)\n", k_names[k], least[k], most[k], (double)total[k] / (double)runs);
    }
    CHECK(least[0] >= 8 && least[1] >= 3 && least[2] >= 10 && least[3] >= 3 && least[4] >= 2);
    CHECK(least[5] >= 1 && least[6] >= 5 && least[7] >= 5 && least[8] >= 2);
    CHECK(least[9] >= 2);                                                                                      /* an ordinary pair of pipes and the loft's chute in every level */
    CHECK(levels_with_tinsel * 100 >= runs * 95);                                                              /* a curtain in nearly every level (a crowded one can have no clear run) */
    CHECK(total[10] > 0 && total[12] > 0);
}

static void test_a_lift_carries_him_to_a_shelf_of_presents_at_the_top_of_its_travel(void)
{
    int lifts = 0;
    int catwalks = 0;
    for (size_t d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 20; seed++) {
            const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, k_difficulties[d]);
            Level level;
            CHECK(level_generate(&level, &params, seed * 4001u));
            for (int i = 0; i < MAX_MOVERS; i++) {
                const Mover *m = &level.workshop.movers.items[i];
                if (!m->active) {
                    continue;
                }
                const int left = (int)(fminf(m->from.x, m->to.x) / (float)TILE_SIZE);
                if (m->kind == MOVER_LIFT) {
                    lifts++;
                    const int row_top = (int)(m->to.y / (float)TILE_SIZE);
                    CHECK(fabsf(m->from.y - m->to.y - ((float)(MOVER_LIFT_ROWS * TILE_SIZE) - MOVER_THICK)) < 0.001f);          /* (its slab rests ON the floor, never inside it: the user's rule, 2026-12-20) */
                    CHECK(tilemap_get(&level.map, left + MOVER_LIFT_COLS + 1, row_top) == TILE_SHELF);         /* the shelf is level with the top of its travel */
                    CHECK(tilemap_get(&level.map, left + MOVER_LIFT_COLS + 1, row_top - 1) == TILE_PRESENT);
                    CHECK(floor_row(&level.map, left) == (int)((m->from.y + MOVER_THICK) / (float)TILE_SIZE));    /* it stands on the floor at the bottom */
                } else if (m->kind == MOVER_CATWALK) {
                    catwalks++;
                    const int row = (int)(m->from.y / (float)TILE_SIZE);
                    CHECK(m->from.y == m->to.y);
                    CHECK(floor_row(&level.map, (int)(m->from.x / (float)TILE_SIZE) - 1) == row);             /* the bank beside each end is floor of the same height: the way is shared (and the platform itself stays inside the pit) */
                    CHECK(floor_row(&level.map, (int)((m->to.x + m->width) / (float)TILE_SIZE)) == row);
                }
            }
            level_free(&level);
        }
    }
    CHECK(lifts > 5 && catwalks > 20);
}

static void test_a_workshop_level_is_a_pure_function_of_its_seed(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    Level a;
    Level b;
    CHECK(level_generate(&a, &params, 99u) && level_generate(&b, &params, 99u));
    CHECK(a.map.cols == b.map.cols && a.goal_col == b.goal_col);
    bool same = true;
    for (int col = 0; col < a.map.cols; col++) {
        for (int row = 0; row < a.map.rows; row++) {
            same = same && tilemap_get(&a.map, col, row) == tilemap_get(&b.map, col, row);
        }
    }
    CHECK(same);
    CHECK(belts_count(&a.workshop.belts) == belts_count(&b.workshop.belts) && trundlers_count(&a.workshop.trundlers) == trundlers_count(&b.workshop.trundlers));
    level_free(&a);
    level_free(&b);
}

void test_workshop_level(void)
{
    test_the_workshop_stage_is_built_and_ends_with_a_belt_instead_of_a_pole();
    test_the_zones_run_in_order_along_the_level();
    test_bernie_climbs_off_both_gallery_ladders_onto_the_shelf();
    test_the_yo_yo_waits_in_the_loft_until_every_elf_is_free();
    test_bernie_walks_off_a_lift_onto_the_shelf_wherever_the_lift_is_near_the_top();
    test_each_part_favours_other_hazards_and_the_hall_and_the_exit_are_flat();
    test_the_hall_is_due_once_after_its_share_and_only_if_it_fits();
    test_a_level_too_short_for_the_hall_has_none_and_still_works();
    test_the_hall_has_its_gallery_ladders_elves_presents_and_the_yoyo();
    test_the_last_belt_carries_him_out_to_the_end();
    test_the_final_belt_is_crowded_with_soldiers_in_every_coat_and_a_train();
    test_the_gauntlet_is_not_laid_without_a_final_belt();
    test_the_parade_is_not_dragged_by_the_running_belt();
    test_what_stands_in_a_workshop_level_is_counted_and_nothing_stands_on_a_cage();
    test_a_lift_carries_him_to_a_shelf_of_presents_at_the_top_of_its_travel();
    test_a_workshop_level_is_a_pure_function_of_its_seed();
}
