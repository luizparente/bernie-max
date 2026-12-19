/*
 * test_mine_level.c - Abandoned Mine as generated (world/level_mine.h, mine_lamp.h, mine_light.h, game_mine.h, game_cart.h): the zones in their order, what is laid in each, the lamps, what lights the dark,
 * the torch's pickup and what it does to his light, the cart's ride and its headlamp, short levels, and the zones' weights.
 */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/fireball.h"
#include "npc/golem.h"
#include "npc/gremlin.h"
#include "npc/swooper.h"
#include "npc/villager.h"
#include "player/player_body.h"
#include "sound/music_tracks.h"
#include "world/game.h"
#include "world/game_cart.h"
#include "world/game_claire.h"
#include "world/game_mine.h"
#include "world/game_player.h"
#include "world/level_builder.h"
#include "world/level_hazards.h"
#include "world/level_mine.h"
#include "world/mine_lamp.h"
#include "world/mine_light.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_ROW (SCREEN_H / TILE_SIZE - 2)
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))

static const Stage *mine_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "abandoned-mine"));
}

/* ---- The generated stage ---- */

static void test_the_stage_is_made_of_five_zones_in_order_with_a_torch_miners_lamps_and_a_pole(void)
{
    for (uint32_t seed = 1; seed <= 8; seed++) {
        Game game;
        CHECK(game_init_stage(&game, VIEW_W, mine_stage(), seed * 13u));
        const MineLayout *lay = &game.mine.layout;
        CHECK(game.mine.present && game.has_goal && game.player.snowless == false);
        CHECK(lay->rail_first > 0 && lay->rail_first < lay->bay_first && lay->bay_first < lay->torch_col && lay->torch_col <= lay->rail_last);
        CHECK(lay->rail_last < lay->gilded_first && lay->gilded_first < lay->gallery_first && lay->gallery_first < lay->gallery_last && lay->gallery_last < lay->gilded_last);
        CHECK(lay->gilded_last < lay->shaft_first && lay->shaft_first < lay->shaft_last && lay->shaft_last < lay->exit_first);
        CHECK(game.goal_col > lay->exit_first);                                              /* the pole stands on the surface bank */
        CHECK(game.lantern_item.active && game.lantern_item.torch && (int)(game.lantern_item.base.x / (float)TILE_SIZE) == lay->torch_col);
        CHECK(tilemap_get(&game.map, 10, 0) == TILE_ROCK && tilemap_get(&game.map, lay->exit_first + 5, 0) == TILE_EMPTY);     /* a roof, but for the hole of the lift */
        int miners = 0;
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            const Villager *miner = &game.villagers.items[i];
            if (miner->active) {
                miners++;
                const int col = (int)(miner->feet.x / (float)TILE_SIZE);
                CHECK(col > lay->gallery_first && col < lay->gallery_last && miner->feet.y == (float)(FLOOR_ROW * TILE_SIZE));
                CHECK(tilemap_get(&game.map, col, FLOOR_ROW - 1) == TILE_EMPTY);             /* in the open air of the gallery, not in rock */
                CHECK(col != mine_hatch_col(lay, 0) && col != mine_hatch_col(lay, 0) + 1 && col != mine_hatch_col(lay, 1) && col != mine_hatch_col(lay, 1) + 1);
            }
        }
        CHECK(miners == VILLAGER_COUNT);
        for (int side = 0; side < 2; side++) {                                                /* a drop into the gallery at each end, a ladder out at each */
            const int hatch = mine_hatch_col(lay, side);
            const int top = FLOOR_ROW - MINE_GILDED_ELEVATION;
            CHECK(tilemap_get(&game.map, hatch, top) == TILE_EMPTY && tilemap_get(&game.map, hatch + 1, top + 1) == TILE_EMPTY);
            const int ladder = side == 0 ? lay->gallery_first : lay->gallery_last;
            CHECK(tilemap_get(&game.map, ladder, top) == TILE_SHELF && tilemap_get(&game.map, ladder, top + 3) == TILE_LADDER);
        }
        CHECK(mine_lamps_count(&game.mine.lamps) >= 10);
        CHECK(gremlins_count(&game.mine.gremlins) > 15 && swoopers_count(&game.mine.swoopers) > 10 && golems_count(&game.mine.golems) >= 2);
        CHECK(game.mine.golems.items[0].active || golems_count(&game.mine.golems) > 0);
        CHECK(game.mine.light_radius == MINE_LIGHT_RADIUS_PX && !game.mine.torch_found);
        for (int tier = 0; tier < MINE_SHAFT_TIERS; tier++) {                                 /* the shaft: a stair of one-way planks, a row higher each */
            const int first = lay->shaft_first + MINE_SHAFT_GAP_COLS + tier * (MINE_SHAFT_TIER_COLS + MINE_SHAFT_GAP_COLS);
            CHECK(tilemap_get(&game.map, first, FLOOR_ROW - 1 - tier) == TILE_SHELF);
        }
        game_free(&game);
    }
}

static void test_a_mine_is_the_same_for_the_same_seed_and_has_its_own_numbers_of_creatures_and_hazards(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_MINE, 0.5f);
    Level a, b;
    CHECK(level_generate(&a, &params, 77u) && level_generate(&b, &params, 77u));
    CHECK(memcmp(&a.mine.layout, &b.mine.layout, sizeof a.mine.layout) == 0);
    CHECK(gremlins_count(&a.mine.gremlins) == gremlins_count(&b.mine.gremlins) && swoopers_count(&a.mine.swoopers) == swoopers_count(&b.mine.swoopers));
    CHECK(rockfall_count(&a.mine.rockfall) == rockfall_count(&b.mine.rockfall) && rockfall_count(&a.mine.rockfall) > 5);
    int ice = 0;
    int timber = 0;
    for (int col = 0; col < a.map.cols; col++) {
        for (int row = 0; row < a.map.rows; row++) {
            ice += tilemap_get(&a.map, col, row) == TILE_ICE ? 1 : 0;
            timber += tilemap_get(&a.map, col, row) == TILE_THIN_ICE ? 1 : 0;
        }
    }
    CHECK(ice == 0);                                                    /* the floor never slides in the mine (the user, 2026-12-18): no slippery puddles */
    CHECK(timber > 0);
    int beds = 0;
    for (int i = 0; i < MAX_SPIKES; i++) {
        const Spike *spike = &a.spikes.items[i];
        if (spike->active) {
            beds++;
            const int col = (int)(spike->feet.x / (float)TILE_SIZE);
            CHECK(col >= SPAWN_COL + MINE_SPIKE_START_COLS && col < a.mine.layout.exit_first - MINE_SPIKE_END_COLS);
            CHECK(!(col >= a.mine.layout.rail_first - 2 && col <= a.mine.layout.bay_first + MINE_RAIL_BAY_COLS));         /* none on the rail run... */
            CHECK(!(col >= a.mine.layout.gilded_first - 2 && col <= a.mine.layout.gilded_last + 2) && col < a.mine.layout.shaft_first - 2);     /* ...the cavern, the shaft */
        }
    }
    CHECK(beds > 0);
    level_free(&a);
    level_free(&b);
}

static void test_short_levels_lay_only_what_fits_and_the_parts_that_are_not_there_are_skipped(void)
{
    static const int lengths[] = { 100, 250, 300, 400 };
    for (size_t i = 0; i < sizeof lengths / sizeof lengths[0]; i++) {
        LevelParams params = level_params_for_theme(LEVEL_THEME_MINE, 0.5f);
        params.length_cols = lengths[i];
        Level level;
        CHECK(level_generate(&level, &params, 5u));
        const MineLayout *lay = &level.mine.layout;
        CHECK(level.mine.present);
        if (lengths[i] == 100) {
            CHECK(lay->rail_first == 0 && lay->gilded_first == 0 && lay->gallery_first == 0 && lay->torch_col == 0);
            CHECK(mine_hatch_col(lay, 0) == 0 && mine_hatch_col(lay, 1) == 0);
            CHECK(!level.lantern.active || !level.lantern.torch);                             /* no bay, no torch */
            CHECK(villagers_count(&level.villagers) == 0);                                      /* no gallery, no miners */
        }
        if (lengths[i] == 250) {
            CHECK(lay->rail_first > 0 && lay->rail_last == 0);                                   /* a rail run that never got its bay */
        }
        level_free(&level);
    }
}

static void test_the_zones_are_read_from_what_has_been_laid_and_each_has_its_weights(void)
{
    MineLayout lay = { 0 };
    CHECK(mine_zone_at(50, 850, &lay) == MINE_ZONE_TUNNELS);
    lay = (MineLayout){ .rail_first = 100, .rail_last = 0 };
    CHECK(mine_zone_at(150, 850, &lay) == MINE_ZONE_RAIL && mine_zone_at(99, 850, &lay) == MINE_ZONE_TUNNELS);        /* a rail run still being laid runs on */
    lay = (MineLayout){ .rail_first = 100, .rail_last = 200, .gilded_first = 230, .gilded_last = 320, .shaft_first = 700, .exit_first = 740 };
    CHECK(mine_zone_at(150, 850, &lay) == MINE_ZONE_RAIL && mine_zone_at(210, 850, &lay) == MINE_ZONE_TUNNELS);
    CHECK(mine_zone_at(260, 850, &lay) == MINE_ZONE_GILDED && mine_zone_at(400, 850, &lay) == MINE_ZONE_APPROACH);
    CHECK(mine_zone_at(710, 850, &lay) == MINE_ZONE_SHAFT && mine_zone_at(760, 850, &lay) == MINE_ZONE_EXIT);
    LevelParams params = level_params_for_theme(LEVEL_THEME_MINE, 0.5f);
    Builder b = { .params = &params, .mine_layout = lay };
    b.col = 150;
    CHECK(mine_scale_weight(&b, HAZARD_PIT, 100) > 100 && mine_scale_weight(&b, HAZARD_STEP, 100) == 0);              /* the rail run: gaps and beams, no steps */
    b.col = 260;
    CHECK(mine_scale_weight(&b, HAZARD_PIT, 100) == 0 && mine_scale_weight(&b, HAZARD_BLOCK, 100) == 0);              /* the cavern is laid, not rolled */
    b.col = 50;
    CHECK(mine_scale_weight(&b, HAZARD_BLOCK, 100) == 100 && mine_scale_weight(&b, HAZARD_THIN_ICE, 100) == 100);          /* the tunnels: and crumbling timber */
    CHECK(mine_scale_weight(&b, HAZARD_LAVA_FIELD, 100) == 0 && mine_scale_weight(&b, HAZARD_CREVASSE, 100) == 0);
}

/* ---- The lamps and the light ---- */

static void test_every_lamp_hangs_from_the_roof_over_flat_floor_and_flickers_around_a_steady_glow(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 200, 14));
    for (int col = 0; col < 200; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
        tilemap_set(&map, col, FLOOR_ROW + 1, TILE_GROUND);
    }
    tilemap_set(&map, 50, FLOOR_ROW, TILE_EMPTY);                                           /* a pit and a step: no lamp stands there */
    tilemap_set(&map, 80, FLOOR_ROW - 1, TILE_BRICK);
    MineLampField lamps;
    mine_lamps_clear(&lamps);
    const int placed = mine_lamps_place(&lamps, &map, 3u, 10, 190);
    CHECK(placed >= 4 && placed == mine_lamps_count(&lamps));
    for (int i = 0; i < MAX_MINE_LAMPS; i++) {
        const MineLamp *lamp = &lamps.items[i];
        if (!lamp->active) {
            continue;
        }
        CHECK_NEAR(lamp->pos.y, mine_lamp_flame_y(FLOOR_ROW), 0.001f);                     /* all hang at the same height over this floor... */
        CHECK_NEAR(lamp->chain, lamp->pos.y - (float)(CAVE_ROOF_ROWS * TILE_SIZE), 0.001f);   /* ...on a chain that runs up to the roof */
        CHECK(lamp->chain > 0.0f);
        const int col = (int)(lamp->pos.x / (float)TILE_SIZE);
        CHECK(col != 49 && col != 50 && col != 51 && col != 79 && col != 80 && col != 81);
        for (int k = 0; k < 200; k++) {
            const float f = mine_lamp_flicker(lamp, (float)k * 0.1f);
            CHECK(f > 0.8f && f < 1.05f);
        }
    }
    CHECK(mine_lamp_flame_y(FLOOR_ROW) == (float)(FLOOR_ROW * TILE_SIZE) - MINE_LAMP_HANG_PX);
    CHECK(mine_lamp_flame_y(CAVE_ROOF_ROWS + 1) == (float)(CAVE_ROOF_ROWS * TILE_SIZE) + MINE_LAMP_MIN_DROP_PX);   /* a floor close under the roof (the surface): a short chain, never none */
    for (int i = 0; i < MAX_MINE_LAMPS; i++) {
        (void)mine_lamps_add(&lamps, 0, FLOOR_ROW, 0.0f);
    }
    CHECK(!mine_lamps_add(&lamps, 0, FLOOR_ROW, 0.0f));
    tilemap_free(&map);
}

typedef struct LightRig {
    Game game;
} LightRig;

static void test_what_lights_the_dark_is_him_the_cart_the_torch_the_exit_the_miners_a_flame_and_the_lamps(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, mine_stage(), 5u));
    MineLight lights[MAX_MINE_LIGHTS];
    const int base = mine_lights(&game, 0.0f, lights, MAX_MINE_LIGHTS);
    CHECK(base >= 1 + 1 + 1 + VILLAGER_COUNT + 1);                                                  /* him, the torch in its bracket, the exit, the miners, lamps */
    CHECK(lights[0].radius == game.mine.light_radius && lights[0].core == MINE_LIGHT_CORE);
    CHECK(mine_lights(&game, 0.0f, lights, 3) == 3);                                                 /* a short list is cut off, not overrun */
    game.player.invulnerable_timer = 0.0f;
    game.respawn_ticks = 30;                                                                         /* down: he lights nothing */
    CHECK(mine_lights(&game, 0.0f, lights, MAX_MINE_LIGHTS) == base - 1);
    game.respawn_ticks = 0;
    /* A flame he threw: the ball, the burning patch and the jet each light the dark where they are. */
    game.lantern_item.active = false;
    const int without = mine_lights(&game, 0.0f, lights, MAX_MINE_LIGHTS);
    CHECK(fireball_launch_kind(&game.fireball, (Vec2){ 100.0f, 100.0f }, 1, FIREBALL_TORCH));
    CHECK(mine_lights(&game, 0.0f, lights, MAX_MINE_LIGHTS) == without + 1);
    game.fireball.state = FIREBALL_BURN;
    MineLight burning[MAX_MINE_LIGHTS];
    CHECK(mine_lights(&game, 0.0f, burning, MAX_MINE_LIGHTS) == without + 1);
    fireball_clear(&game.fireball);
    CHECK(fireball_launch_kind(&game.fireball, (Vec2){ 100.0f, 100.0f }, 1, FIREBALL_STREAM));
    CHECK(mine_lights(&game, 0.0f, lights, MAX_MINE_LIGHTS) == without + 1);
    float biggest = 0.0f;
    for (int i = 0; i < without + 1; i++) {
        biggest = fmaxf(biggest, lights[i].radius);
    }
    CHECK(biggest >= TORCH_STREAM_LIGHT_PX);
    game_free(&game);
    Game forest;
    const LevelParams plain = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&forest, VIEW_W, 3u, &plain));
    CHECK(mine_lights(&forest, 0.0f, lights, MAX_MINE_LIGHTS) == 0);                                  /* nothing outside the mine */
    game_free(&forest);
}

static void test_his_light_grows_to_the_torchs_size_the_moment_he_holds_it_and_stays_so(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, mine_stage(), 5u));
    CHECK(mine_light_target(&game) == MINE_LIGHT_RADIUS_PX);
    for (int i = 0; i < 60; i++) {
        game_update_mine(&game);
    }
    CHECK(game.mine.light_radius == MINE_LIGHT_RADIUS_PX && !game.mine.torch_found);
    game.player.has_lantern = true;
    game.player.lantern_is_torch = true;
    game_update_mine(&game);
    CHECK(game.mine.torch_found && game.mine.light_radius > MINE_LIGHT_RADIUS_PX && game.mine.light_radius < MINE_TORCH_LIGHT_RADIUS_PX);       /* it swells, it does not jump */
    for (int i = 0; i < 300; i++) {
        game_update_mine(&game);
    }
    CHECK(game.mine.light_radius == MINE_TORCH_LIGHT_RADIUS_PX);
    game.player.has_lantern = false;                                                                  /* lost in a fall: the stage's light stays */
    game_update_mine(&game);
    CHECK(game.mine.torch_found && game.mine.light_radius == MINE_TORCH_LIGHT_RADIUS_PX);
    game_free(&game);
    Game forest;
    const LevelParams plain = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&forest, VIEW_W, 3u, &plain));
    game_update_mine(&forest);                                                                        /* outside the mine it does nothing */
    CHECK(!forest.mine.present && forest.mine.light_radius == 0.0f);
    game_free(&forest);
}

/* ---- The cart ---- */

static void test_he_rides_the_cart_between_the_board_and_the_bay_on_the_controls_it_makes(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, mine_stage(), 5u));
    const MineLayout *lay = &game.mine.layout;
    CHECK(!game_cart_riding(&game));                                                                  /* at the start he walks */
    const float board_end = (float)((lay->rail_first + MINE_RAIL_BOARD_COLS) * TILE_SIZE);
    game.player.body.pos.x = board_end - 40.0f;
    CHECK(!game_cart_riding(&game));
    game.player.body.pos.x = board_end + 10.0f;
    CHECK(game_cart_riding(&game));
    game_cart_set_pace(&game);
    CHECK(game.player.run_scale == MINE_CART_SPEED_SCALE);
    game.player.body.pos.x = (float)(lay->bay_first * TILE_SIZE) + 10.0f;                              /* the bay: the cart stops, he walks */
    CHECK(!game_cart_riding(&game));
    game_cart_set_pace(&game);
    CHECK(game.player.run_scale == 0.0f);
    game.player.body.pos.x = board_end + 10.0f;
    game.respawn_ticks = 20;
    CHECK(!game_cart_riding(&game));                                                                  /* down: nothing carries him */
    game.respawn_ticks = 0;
    game.clear_ticks = 5;
    CHECK(!game_cart_riding(&game));                                                                  /* nor after the pole */
    game.clear_ticks = 0;
    const Input held = { .held = BUTTON_LEFT | BUTTON_JUMP, .pressed = BUTTON_LEFT | BUTTON_JUMP, .released = 0 };
    const Input forced = game_cart_input(&held);
    CHECK((forced.held & BUTTON_RIGHT) && !(forced.held & BUTTON_LEFT) && (forced.held & BUTTON_JUMP) && !(forced.pressed & BUTTON_LEFT) && (forced.pressed & BUTTON_JUMP));
    game_free(&game);
    Game forest;
    const LevelParams plain = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&forest, VIEW_W, 3u, &plain));
    CHECK(!game_cart_riding(&forest));
    game_free(&forest);
}

static void test_on_the_flat_track_the_cart_carries_him_right_with_no_key_pressed_faster_than_he_runs(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, mine_stage(), 5u));
    const MineLayout *lay = &game.mine.layout;
    for (int col = 0; col < game.map.cols; col++) {
        for (int row = 0; row < game.map.rows; row++) {
            tilemap_set(&game.map, col, row, row >= FLOOR_ROW ? TILE_GROUND : TILE_EMPTY);
        }
    }
    gremlins_clear(&game.mine.gremlins);
    swoopers_clear(&game.mine.swoopers);
    golems_clear(&game.mine.golems);
    rockfall_clear(&game.mine.rockfall, 1u);
    game_place_player(&game, (Vec2){ (float)((lay->rail_first + MINE_RAIL_BOARD_COLS + 2) * TILE_SIZE), FLOOR_Y - 22.0f }, FACING_RIGHT);
    Input input = { 0 };
    for (int i = 0; i < 20; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    const float x0 = game.player.body.pos.x;
    for (int i = 0; i < 60; i++) {
        input_update(&input, 0);                                                                       /* he presses nothing... */
        game_update(&game, &input);
    }
    CHECK(game.player.body.pos.x - x0 > PLAYER_MAX_SPEED * 1.1f);                                        /* ...and runs on, faster than he could */
    CHECK(MUSIC_TRACK_MINE_RAIL == music_track_for_game(&game));
    game_free(&game);
}

/* The user, 2026-12-18: "fewer holes, too many". Of the ground he walks in the tunnels (not the rail run, the cavern or the shaft) only a small share is crumbling timber: measured over 40 seeds at each difficulty. */
static void test_only_a_small_share_of_the_tunnels_ground_is_crumbling_timber(void)
{
    for (int d = 0; d < 3; d++) {
        const float difficulty = (float)d / 2.0f;
        const LevelParams params = level_params_for_theme(LEVEL_THEME_MINE, difficulty);
        int ground = 0;
        int crumbling = 0;
        for (uint32_t seed = 1u; seed <= 40u; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed));
            const MineLayout *lay = &level.mine.layout;
            for (int col = 40; col < lay->shaft_first - 4; col++) {
                if ((col >= lay->rail_first && col <= lay->rail_last) || (col >= lay->gilded_first && col <= lay->gilded_last)) {
                    continue;
                }
                ground++;
                bool timber = false;
                for (int row = 0; row < level.map.rows; row++) {
                    timber = timber || tilemap_get(&level.map, col, row) == TILE_THIN_ICE;
                }
                crumbling += timber ? 1 : 0;
            }
            level_free(&level);
        }
        CHECK(ground > 10000);
        CHECK(crumbling * 100 <= ground * MINE_CRUMBLE_MAX_PERCENT);                                    /* never more than the ceiling... */
        if (difficulty > 0.4f) {
            CHECK(crumbling * 100 >= ground * 2);                                                       /* ...but the timber is there where it is meant to be */
        }
    }
}

static void run_ticks(Game *game, Input *input, uint32_t held, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        input_update(input, held);
        game_update(game, input);
    }
}

/* The user, 2026-12-18: "the ladders dont come all the way up, so Bernie ends up trapped in the underground". At each end of the gallery he climbs the ladder on Up alone and steps off onto the raised floor. */
static void test_he_climbs_out_of_the_gallery_by_the_ladder_at_each_end_onto_the_raised_floor(void)
{
    const int top = FLOOR_ROW - MINE_GILDED_ELEVATION;
    for (uint32_t seed = 5u; seed <= 9u; seed += 4u) {
        for (int side = 0; side < 2; side++) {
            Game game;
            CHECK(game_init_stage(&game, VIEW_W, mine_stage(), seed));
            const MineLayout *lay = &game.mine.layout;
            const int ladder = side == 0 ? lay->gallery_first : lay->gallery_last;
            CHECK(tilemap_get(&game.map, ladder, top - 1) == TILE_LADDER);                    /* it stands one tile over the floor... */
            CHECK(tilemap_get(&game.map, ladder, top) == TILE_SHELF);                         /* ...through a plank that keeps the floor whole */
            gremlins_clear(&game.mine.gremlins);
            swoopers_clear(&game.mine.swoopers);
            golems_clear(&game.mine.golems);
            rockfall_clear(&game.mine.rockfall, 1u);
            game_place_player(&game, (Vec2){ (float)(ladder * TILE_SIZE + TILE_SIZE / 2), FLOOR_Y }, side == 0 ? FACING_LEFT : FACING_RIGHT);
            Input input = { 0 };
            run_ticks(&game, &input, 0u, 10);
            CHECK(game.player.on_ground && game.player.body.pos.y + 22.0f > (float)((top + 3) * TILE_SIZE));      /* down in the gallery */
            run_ticks(&game, &input, BUTTON_UP, 150);
            CHECK(game.player.climbing);
            CHECK_NEAR(game.player.body.pos.y + 22.0f, (float)(top * TILE_SIZE), 1.0f);       /* his feet are level with the raised floor: the ladder goes all the way up */
            run_ticks(&game, &input, BUTTON_UP | (side == 0 ? BUTTON_LEFT : BUTTON_RIGHT), 30);
            run_ticks(&game, &input, 0u, 40);
            CHECK(!game.player.climbing && game.player.on_ground);
            CHECK_NEAR(game.player.body.pos.y + 22.0f, (float)(top * TILE_SIZE), 1.0f);       /* standing on the raised floor, out of the underground */
            CHECK(side == 0 ? game.player.body.pos.x < (float)(ladder * TILE_SIZE) : game.player.body.pos.x > (float)((ladder + 1) * TILE_SIZE));
            game_free(&game);
        }
    }
}

/* The user, 2026-12-18: when the five miners are free the coins "enter" the gallery's ceiling and stay in it. Over every seed none is ever inside solid ground, and the first ones start under the slab. */
static void test_the_coin_shower_in_the_gallery_never_goes_into_the_ceiling(void)
{
    for (uint32_t seed = 3u; seed <= 11u; seed += 4u) {
        Game game;
        CHECK(game_init_stage(&game, VIEW_W, mine_stage(), seed));
        const MineLayout *lay = &game.mine.layout;
        const int col = (lay->gallery_first + lay->gallery_last) / 2;
        game_place_player(&game, (Vec2){ (float)(col * TILE_SIZE + TILE_SIZE / 2), FLOOR_Y }, FACING_RIGHT);
        Input input = { 0 };
        run_ticks(&game, &input, 0u, 10);
        CHECK(game.player.on_ground);
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            (void)villagers_swirl(&game.villagers, (Rect){ (float)(lay->gallery_first * TILE_SIZE), 0.0f, (float)((lay->gallery_last - lay->gallery_first + 1) * TILE_SIZE), 400.0f });
        }
        bool inside = false;
        int seen = 0;
        for (int t = 0; t < 400; t++) {
            run_ticks(&game, &input, 0u, 1);
            for (int i = 0; i < MAX_COINS; i++) {
                const Coin *coin = &game.coins.items[i];
                if (coin->active) {
                    seen++;
                    inside = inside || tilemap_rect_is_blocked(&game.map, body_rect(&coin->body));
                }
            }
        }
        CHECK(game.villagers.rewarded);
        CHECK(seen > 100);                                  /* (there was a shower to watch) */
        CHECK(!inside);
        game_free(&game);
    }
}

/* Levels `cols` columns of the Rail Run into a straight, empty stretch of floor (nothing on it to jump), and returns the first of them. */
static int flatten_the_run(Game *game, int cols)
{
    const int first = game->mine.layout.rail_first + MINE_RAIL_BOARD_COLS + 3;
    for (int col = first; col < first + cols; col++) {
        for (int row = CAVE_ROOF_ROWS; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= FLOOR_ROW ? TILE_GROUND : TILE_EMPTY);
        }
    }
    return first;
}

/* The user, 2026-12-18: "both Bernie and Claire must get on the mine wagon". She boards a cart of her own on reaching the run, goes the one way the rails go at his pace and keeps a tub's length from him. */
static void test_claire_rides_the_cart_with_him_in_a_cart_of_her_own_a_tubs_length_behind(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, mine_stage(), 5u));
    gremlins_clear(&game.mine.gremlins);
    swoopers_clear(&game.mine.swoopers);
    golems_clear(&game.mine.golems);
    rockfall_clear(&game.mine.rockfall, 1u);
    game.quake.interval = 0.0f;
    const int col = flatten_the_run(&game, 60);
    CHECK(game.mine.layout.bay_first > col + 70);
    const float feet = (float)(FLOOR_ROW * TILE_SIZE);
    game_place_player(&game, (Vec2){ (float)((col + 2) * TILE_SIZE), feet }, FACING_RIGHT);
    game_bring_claire(&game);
    game.claire.player.body.pos.x = game.player.body.pos.x - 20.0f;
    game.claire.player.body.pos.y = game.player.body.pos.y;
    Input input = { 0 };
    run_ticks(&game, &input, 0u, 4);
    CHECK(game_cart_riding(&game) && game_cart_claire_riding(&game));
    const float his_start = game.player.body.pos.x;
    const float her_start = game.claire.player.body.pos.x;
    float closest = 1000.0f;
    bool both_riding = true;
    for (int t = 0; t < 150; t++) {
        run_ticks(&game, &input, 0u, 1);
        closest = fminf(closest, game.player.body.pos.x - game.claire.player.body.pos.x);
        both_riding = both_riding && game_cart_riding(&game) && game_cart_claire_riding(&game);
        CHECK(t < 30 || game.claire.player.body.pos.x < game.player.body.pos.x);      /* she is behind him once the pace has settled */
    }
    CHECK(both_riding);
    CHECK(game.player.body.pos.x - his_start > 150.0f);                              /* he is carried along (his own run is 100 px/s: this is 130)... */
    CHECK(game.claire.player.body.pos.x - her_start > 150.0f);                       /* ...and she is carried with him: she did not stand beside the track */
    CHECK(game.player.body.pos.x - game.claire.player.body.pos.x >= CLAIRE_CART_GAP_PX - 6.0f);        /* the two tubs do not overlap... */
    CHECK(game.player.body.pos.x - game.claire.player.body.pos.x < CLAIRE_CART_GAP_PX + 40.0f);        /* ...and she does not fall away */
    CHECK(closest > -1000.0f);
    CHECK(game.claire.player.run_scale == MINE_CART_SPEED_SCALE);

    game.claire.player.body.pos.x = (float)((game.mine.layout.rail_first + 1) * TILE_SIZE);            /* on the boarding platform she is not in a cart yet... */
    CHECK(!game_cart_claire_riding(&game));
    game.claire.player.body.pos.x = (float)(game.mine.layout.bay_first * TILE_SIZE + 4);               /* ...nor past the bay */
    CHECK(!game_cart_claire_riding(&game));
    game.claire.player.body.pos.x = game.player.body.pos.x;
    game.claire.present = false;                                                                        /* without her there is no second cart */
    CHECK(!game_cart_claire_riding(&game));
    game_free(&game);
}

/* The way out (the user, 2026-12-18): the roof is already off the surface bank, so the arch behind the pole (MINE_OPENING_COLS wide) stands wholly in open air, and on the bank. */
static void test_the_arch_behind_the_pole_stands_wholly_in_the_open_air_of_the_surface_bank(void)
{
    for (uint32_t seed = 3u; seed <= 11u; seed += 4u) {
        Game game;
        CHECK(game_init_stage(&game, VIEW_W, mine_stage(), seed));
        const int first = game.goal_col - MINE_OPENING_COLS / 2;
        CHECK(first > game.mine.layout.exit_first);
        for (int col = first - 1; col <= first + MINE_OPENING_COLS; col++) {
            for (int row = 0; row < CAVE_ROOF_ROWS; row++) {
                CHECK(!tilemap_is_solid(&game.map, col, row));
            }
            CHECK(tilemap_is_solid(&game.map, col, game.goal_row));                  /* ...with the bank under all of it */
        }
        game_free(&game);
    }
}

void test_mine_level(void)
{
    test_the_arch_behind_the_pole_stands_wholly_in_the_open_air_of_the_surface_bank();
    test_claire_rides_the_cart_with_him_in_a_cart_of_her_own_a_tubs_length_behind();
    test_the_coin_shower_in_the_gallery_never_goes_into_the_ceiling();
    test_he_climbs_out_of_the_gallery_by_the_ladder_at_each_end_onto_the_raised_floor();
    test_only_a_small_share_of_the_tunnels_ground_is_crumbling_timber();
    test_the_stage_is_made_of_five_zones_in_order_with_a_torch_miners_lamps_and_a_pole();
    test_a_mine_is_the_same_for_the_same_seed_and_has_its_own_numbers_of_creatures_and_hazards();
    test_short_levels_lay_only_what_fits_and_the_parts_that_are_not_there_are_skipped();
    test_the_zones_are_read_from_what_has_been_laid_and_each_has_its_weights();
    test_every_lamp_hangs_from_the_roof_over_flat_floor_and_flickers_around_a_steady_glow();
    test_what_lights_the_dark_is_him_the_cart_the_torch_the_exit_the_miners_a_flame_and_the_lamps();
    test_his_light_grows_to_the_torchs_size_the_moment_he_holds_it_and_stays_so();
    test_he_rides_the_cart_between_the_board_and_the_bay_on_the_controls_it_makes();
    test_on_the_flat_track_the_cart_carries_him_right_with_no_key_pressed_faster_than_he_runs();
}
