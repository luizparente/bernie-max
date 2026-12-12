/*
 * test_workshop_new.c - The Elf Workshop's second round (the user's brief, 2026-12-12): the toy-chute warps (world/warp.h, game_warps.h and the fade in housewalk.h), the wall gears
 * (cog.h), the tangled tinsel (tinsel.h), the hidden loft (attic.h), the gear platforms (mover.h MOVER_GEAR), and the machinery winding down (presentation/wind_down.h), with the
 * particles and sounds that answer each.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "npc/penguin.h"
#include "npc/villager.h"
#include "presentation/fx.h"
#include "presentation/wind_down.h"
#include "sound/sfx.h"
#include "world/attic.h"
#include "world/cog.h"
#include "world/game.h"
#include "world/game_player.h"
#include "world/game_warps.h"
#include "world/game_workshop.h"
#include "world/housewalk.h"
#include "world/levelgen.h"
#include "world/mover.h"
#include "world/tilemap.h"
#include "world/tinsel.h"
#include "world/warp.h"
#include "test.h"

#define VIEW_W 480
#define COLS 400
#define FLOOR_Y (12.0f * (float)TILE_SIZE)

/* A flat street: floor on rows 12 and 13, open air above. */
static void flat_map(TileMap *map, int cols)
{
    CHECK(tilemap_init(map, cols, 14));
    for (int col = 0; col < cols; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

static bool refuse_all(const void *context, float x, float half)
{
    (void)context;
    (void)x;
    (void)half;
    return false;
}

static bool only_past_1000(const void *context, float x, float half)
{
    (void)context;
    return x - half > 1000.0f;
}

/* ---- warps ---- */

static void test_a_pipe_spot_is_flat_open_floor_the_callback_allows(void)
{
    TileMap map;
    flat_map(&map, COLS);
    int row = -1;
    CHECK(warps_find_spot(&map, 10, 50, &row, NULL, NULL) == 10 && row == 12);
    CHECK(warps_find_spot(&map, 10, 50, &row, refuse_all, NULL) == -1);
    CHECK(warps_find_spot(&map, 10, 200, &row, only_past_1000, NULL) > 60);
    tilemap_set(&map, 20, 12, TILE_EMPTY);                            /* a pit: a pipe cannot stand over its edge */
    tilemap_set(&map, 20, 13, TILE_EMPTY);
    CHECK(warps_find_spot(&map, 18, 40, &row, NULL, NULL) >= 22);
    tilemap_set(&map, 40, 10, TILE_SHELF);                             /* something low over the floor: no room for a pipe and a jump */
    CHECK(warps_find_spot(&map, 38, 39, &row, NULL, NULL) == -1);
    tilemap_set(&map, 70, 12, TILE_BELT);                              /* a belt is not plain ground */
    CHECK(warps_find_spot(&map, 69, 69, &row, NULL, NULL) == -1);
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 60, 14));                                  /* a floor too near the top of the level: no room over a pipe */
    for (int col = 0; col < 60; col++) {
        tilemap_set(&map, col, 3, TILE_GROUND);
    }
    CHECK(warps_find_spot(&map, 5, 50, &row, NULL, NULL) == -1);
    tilemap_free(&map);
}

static void test_pairs_of_pipes_are_placed_apart_stamped_and_counted(void)
{
    TileMap map;
    flat_map(&map, 1000);
    WarpField warps;
    warps_clear(&warps);
    CHECK(warps_count(&warps) == 0);
    const int placed = warps_place(&warps, &map, 77u, 10, 960, 990, NULL, NULL);
    CHECK(placed == MAX_WARPS && warps_count(&warps) == MAX_WARPS);   /* a long street fills the pool */
    for (int i = 0; i < MAX_WARPS; i++) {
        const Warp *warp = &warps.items[i];
        const float skip = (warp->out.x - warp->in.x) / (float)TILE_SIZE;
        CHECK(!warp->secret && skip >= (float)WARP_SKIP_MIN_COLS - 1.0f && skip <= (float)WARP_SKIP_MAX_COLS + 1.0f);
        CHECK(warp->in.y == FLOOR_Y && warp->out.y == FLOOR_Y);
        const int in_col = (int)(warp->in.x / (float)TILE_SIZE) - 1;
        CHECK(tilemap_get(&map, in_col, 11) == TILE_BRICK && tilemap_get(&map, in_col + 1, 10) == TILE_BRICK && tilemap_get(&map, in_col + 2, 11) == TILE_EMPTY);
        if (i > 0) {
            CHECK(warp->in.x - warps.items[i - 1].out.x >= (float)(WARP_GAP_MIN_COLS * TILE_SIZE) - 1.0f);   /* the next entry waits */
        }
    }
    CHECK(!warps_add(&warps, (Vec2){ 0.0f, 0.0f }, (Vec2){ 0.0f, 0.0f }, false));    /* a full pool */
    tilemap_free(&map);

    flat_map(&map, 400);
    warps_clear(&warps);
    CHECK(warps_place(&warps, &map, 5u, 10, 300, 390, only_past_1000, NULL) > 0);    /* nothing may stand before x = 1000 px: the first pair is past it */
    CHECK(warps.items[0].in.x > 1000.0f);
    warps_clear(&warps);
    CHECK(warps_place(&warps, &map, 5u, 10, 300, 390, refuse_all, NULL) == 0);
    warps_clear(&warps);
    CHECK(warps_place(&warps, &map, 5u, 10, 12, 20, NULL, NULL) == 0);                 /* no room for an exit: no pair at all */
    CHECK(warps_count(&warps) == 0);
    tilemap_free(&map);
}

static void test_he_stands_on_the_mouth_of_a_pipe_to_use_it(void)
{
    Warp warp = { .active = true, .in = { 160.0f, FLOOR_Y }, .out = { 800.0f, FLOOR_Y } };
    WarpField warps;
    warps_clear(&warps);
    warps.items[3] = warp;
    const float top = FLOOR_Y - (float)(WARP_PIPE_ROWS * TILE_SIZE);
    const Rect on = { 154.0f, top - 22.0f, 12.0f, 22.0f };                              /* feet on the pipe's top, in the middle */
    CHECK(warps_standing_on(&warps, on) == 3);
    CHECK(warps_standing_on(&warps, (Rect){ 120.0f, top - 22.0f, 12.0f, 22.0f }) == -1);   /* beside it */
    CHECK(warps_standing_on(&warps, (Rect){ 135.0f, top - 22.0f, 12.0f, 22.0f }) == -1);   /* over the edge */
    CHECK(warps_standing_on(&warps, (Rect){ 154.0f, top - 40.0f, 12.0f, 22.0f }) == -1);   /* in the air over it */
    warps.items[3].active = false;
    CHECK(warps_standing_on(&warps, on) == -1);
    warps.items[3].active = true;
    warps.items[3].secret = true;                                                         /* the loft's: flush with the floor */
    CHECK(warps_standing_on(&warps, (Rect){ 154.0f, FLOOR_Y - 22.0f, 12.0f, 22.0f }) == 3);
    CHECK(warps_standing_on(&warps, on) == -1);
    const Rect mouth = warp_mouth_rect(&warps.items[3]);
    CHECK_NEAR(mouth.y, FLOOR_Y - 1.0f, 1e-3);
    CHECK_NEAR(warp_in_box(&warps.items[3]).h, (double)(TILE_SIZE / 2), 1e-3);
    CHECK_NEAR(warp_in_box(&warp).h, (double)(WARP_PIPE_ROWS * TILE_SIZE), 1e-3);
    CHECK_NEAR(warp_out_box(&warp).y, top, 1e-3);
    CHECK_NEAR(warp_exit_rect(&warp).y, top - 1.0f, 1e-3);
    const Vec2 arrival = warp_arrival(&warp);
    CHECK_NEAR(arrival.x, 800.0, 1e-3);
    CHECK_NEAR(arrival.y, top, 1e-3);
}

static void test_a_pipe_glows_a_while_after_use(void)
{
    WarpField warps;
    warps_clear(&warps);
    CHECK(warps_add(&warps, (Vec2){ 100.0f, FLOOR_Y }, (Vec2){ 500.0f, FLOOR_Y }, false));
    warps.items[0].in_glow = WARP_GLOW_TIME;
    warps.items[0].out_glow = 0.01f;
    warps.items[0].events = WARP_EVENT_ENTER | WARP_EVENT_EXIT;
    warps_update(&warps);
    CHECK(warps.items[0].events == 0);
    CHECK(warps.items[0].in_glow < WARP_GLOW_TIME && warps.items[0].in_glow > 0.0f);
    CHECK_NEAR(warps.items[0].out_glow, 0.0, 1e-6);
    for (int i = 0; i < 60; i++) {
        warps_update(&warps);
    }
    CHECK_NEAR(warps.items[0].in_glow, 0.0, 1e-6);
}

/* ---- wall cogs ---- */

static void test_a_cog_is_bolted_to_a_step_up_with_flat_floor_before_it(void)
{
    TileMap map;
    flat_map(&map, 100);
    for (int col = 40; col < 100; col++) {                                               /* a step of three rows up at column 40 */
        for (int row = 9; row < 12; row++) {
            tilemap_set(&map, col, row, TILE_GROUND);
        }
    }
    CogField cogs;
    cogs_clear(&cogs);
    CHECK(cogs_place(&cogs, &map, 3u, 5, 90, 0) == 0);
    CHECK(cogs_count(&cogs) == 0);
    CHECK(cogs_place(&cogs, &map, 3u, 5, 90, 100) == 1);
    CHECK(cogs_count(&cogs) == 1);
    const Cog *cog = &cogs.items[0];
    CHECK_NEAR(cog->centre.x, 40.0 * (double)TILE_SIZE, 1e-3);
    CHECK_NEAR(cog->centre.y, (double)(FLOOR_Y - COG_RADIUS_PX), 1e-3);
    cogs_clear(&cogs);
    tilemap_set(&map, 38, 11, TILE_SHELF);                                               /* something in the flat floor's air: no cog */
    CHECK(cogs_place(&cogs, &map, 3u, 5, 90, 100) == 0);
    tilemap_set(&map, 38, 11, TILE_EMPTY);
    tilemap_set(&map, 38, 12, TILE_EMPTY);                                                /* a pit before the wall: not flat */
    tilemap_set(&map, 38, 13, TILE_EMPTY);
    CHECK(cogs_place(&cogs, &map, 3u, 5, 90, 100) == 0);
    cogs_clear(&cogs);
    for (int i = 0; i < MAX_COGS; i++) {
        CHECK(cogs_add(&cogs, (Vec2){ 100.0f + 100.0f * (float)i, 100.0f }));
    }
    CHECK(!cogs_add(&cogs, (Vec2){ 0.0f, 0.0f }));
    tilemap_free(&map);
}

static void test_a_cog_turns_and_clacks_and_only_its_open_teeth_shove(void)
{
    CogField cogs;
    cogs_clear(&cogs);
    CHECK(cogs_add(&cogs, (Vec2){ 320.0f, 170.0f }));
    Cog *cog = &cogs.items[0];
    int clacks = 0;
    for (int i = 0; i < 60; i++) {
        cogs_update(&cogs);
        clacks += (cog->events & COG_EVENT_TOOTH) ? 1 : 0;
    }
    CHECK(clacks >= 2 && clacks <= 4);                                                    /* six teeth, 2.6 rad/s: a tooth about every 0.4 s */
    cog->angle = 3.14159265f;                                                             /* tooth 0 straight out to the left */
    const Rect left = cog_tooth_rect(cog, 0);
    CHECK_NEAR(left.x + left.w / 2.0f, 320.0 - (double)(COG_RADIUS_PX - COG_TOOTH_SIZE / 2.0f), 1e-2);
    CHECK(cogs_touching(&cogs, left) == 0);
    CHECK(cogs_touching(&cogs, (Rect){ 100.0f, 100.0f, 12.0f, 22.0f }) == -1);
    cog->angle = 0.0f;
    CHECK(cogs_touching(&cogs, cog_tooth_rect(cog, 0)) == -1);                            /* the half in the wall touches nothing */
    cog->active = false;
    cog->angle = 3.14159265f;
    CHECK(cogs_touching(&cogs, left) == -1);
    cogs_update(&cogs);                                                                    /* (an empty slot is not turned) */
    CHECK(cog->events == 0);
}

/* ---- tinsel ---- */

static void test_tinsel_hangs_over_plain_floor_only(void)
{
    TileMap map;
    flat_map(&map, COLS);
    TinselField tinsels;
    tinsels_clear(&tinsels);
    const int placed = tinsels_place(&tinsels, &map, 11u, 10, COLS - 10, 100);
    CHECK(placed >= 6 && tinsels_count(&tinsels) == placed);
    int last_end = -1000;
    for (int i = 0; i < MAX_TINSELS; i++) {
        const Tinsel *tinsel = &tinsels.items[i];
        if (!tinsel->active) {
            continue;
        }
        CHECK(tinsel->cols >= TINSEL_COLS_MIN && tinsel->cols <= TINSEL_COLS_MAX);
        CHECK(tinsel->first_col >= last_end + TINSEL_GAP_MIN_COLS - 1);
        last_end = tinsel->first_col + tinsel->cols;
        const Rect box = tinsel_rect(tinsel);
        CHECK_NEAR(box.y, 0.0, 1e-6);
        CHECK_NEAR(box.h, (double)(TINSEL_ROWS * TILE_SIZE), 1e-6);
        CHECK_NEAR(box.w, (double)(tinsel->cols * TILE_SIZE), 1e-6);
    }
    tinsels_clear(&tinsels);
    for (int col = 100; col < 140; col++) {                                               /* a pit, a ladder, a shelf: none of them under a curtain */
        tilemap_set(&map, col, 12, col < 120 ? TILE_EMPTY : TILE_GROUND);
    }
    tilemap_set(&map, 125, 3, TILE_SHELF);
    tilemap_set(&map, 130, 8, TILE_LADDER);
    const int again = tinsels_place(&tinsels, &map, 11u, 100, 160, 100);
    for (int i = 0; i < MAX_TINSELS; i++) {
        if (tinsels.items[i].active) {
            for (int dc = 0; dc < tinsels.items[i].cols; dc++) {
                const int col = tinsels.items[i].first_col + dc;
                CHECK(col >= 120 && col != 125 && col != 130);
            }
        }
    }
    CHECK(again == tinsels_count(&tinsels));
    tinsels_clear(&tinsels);
    CHECK(tinsels_place(&tinsels, &map, 11u, 10, 12, 100) == 0);                          /* a run too short for one */
    for (int i = 0; i < MAX_TINSELS; i++) {
        CHECK(tinsels_add(&tinsels, 10 + 10 * i, 3));
    }
    CHECK(!tinsels_add(&tinsels, 500, 3));
    tilemap_free(&map);
}

static void test_a_high_jump_tangles_him_once_and_the_curtain_sways(void)
{
    TinselField tinsels;
    tinsels_clear(&tinsels);
    CHECK(tinsels_add(&tinsels, 20, 4));
    const Rect high = { 21.0f * (float)TILE_SIZE, 100.0f, 12.0f, 22.0f };                   /* his head in the lower strands */
    const Rect walking = { 21.0f * (float)TILE_SIZE, 170.0f, 12.0f, 22.0f };
    CHECK(!tinsels_update(&tinsels, walking));
    CHECK(tinsels.items[0].events == 0 && !tinsels.items[0].tangled);
    CHECK(tinsels_update(&tinsels, high));
    CHECK(tinsels.items[0].events & TINSEL_EVENT_TANGLE);
    CHECK(tinsels.items[0].tangled && tinsels.items[0].sway == 0.0f);
    CHECK(tinsels_update(&tinsels, high));                                                  /* still in it: not a new event */
    CHECK(tinsels.items[0].events == 0);
    CHECK(!tinsels_update(&tinsels, walking));
    CHECK(!tinsels.items[0].tangled && tinsels.items[0].sway > 0.0f);
    tinsels.items[0].active = false;
    CHECK(!tinsels_update(&tinsels, high));
    CHECK(tinsels.items[0].events == 0);
}

/* ---- the loft ---- */

static void test_the_loft_is_built_over_the_gallery_and_opens_for_the_freed_elves(void)
{
    TileMap map;
    flat_map(&map, 100);
    Attic attic = attic_build(&map, 40);
    const int floor = attic_floor_row();
    CHECK(attic.present && attic.hatch_col == 40 && attic.hatch_row == floor && attic.state == ATTIC_SHUT);
    CHECK(attic.right - attic.left + 1 == ATTIC_COLS && attic.left == 39);
    CHECK(tilemap_get(&map, 45, 0) == TILE_BRICK && tilemap_get(&map, 45, floor) == TILE_BRICK && tilemap_get(&map, attic.left, 1) == TILE_BRICK && tilemap_get(&map, attic.right, 2) == TILE_BRICK);
    CHECK(tilemap_get(&map, 45, 1) == TILE_EMPTY && tilemap_get(&map, 45, 2) == TILE_EMPTY);              /* the room: two tiles tall */
    CHECK(tilemap_get(&map, 40, floor) == TILE_BRICK);                                                      /* the hatch is wall while it is shut */
    CHECK(tilemap_get(&map, 40, floor - 1) == TILE_LADDER && tilemap_get(&map, 40, floor + 1) == TILE_LADDER && tilemap_get(&map, 40, floor + 2) == TILE_LADDER);
    int presents = 0;
    for (int col = attic.left; col <= attic.right; col++) {
        presents += tilemap_get(&map, col, floor - 1) == TILE_PRESENT ? 1 : 0;
    }
    CHECK(presents == ATTIC_PRESENTS);
    CHECK(attic_chute_x(&attic) < (float)(attic.right * TILE_SIZE) && attic_chute_x(&attic) > (float)(attic.hatch_col * TILE_SIZE));
    CHECK(!attic_is_open(&attic));

    attic_update(&attic, &map, false);
    CHECK(attic.state == ATTIC_SHUT && attic.events == 0);
    attic_update(&attic, &map, true);
    CHECK(attic.state == ATTIC_OPENING && (attic.events & ATTIC_EVENT_OPEN));
    int ticks = 0;
    while (attic.state == ATTIC_OPENING && ticks < 200) {
        attic_update(&attic, &map, true);
        CHECK(!(attic.events & ATTIC_EVENT_OPEN));
        ticks++;
    }
    CHECK(ticks >= (int)(ATTIC_OPEN_TIME / TICK_DT) - 2 && ticks <= (int)(ATTIC_OPEN_TIME / TICK_DT) + 2);
    CHECK(attic_is_open(&attic) && (attic.events & ATTIC_EVENT_OPENED));
    CHECK(tilemap_get(&map, 40, floor) == TILE_LADDER);                                                     /* the ladder goes through */
    attic_update(&attic, &map, true);
    CHECK(attic.events == 0 && attic_is_open(&attic));

    Attic none = { 0 };
    attic_update(&none, &map, true);                                                                        /* a level with no loft */
    CHECK(none.state == ATTIC_SHUT && none.events == 0);
    tilemap_free(&map);
}

/* ---- gear platforms ---- */

static void test_a_gear_plank_circles_its_wheel_and_clicks_on_its_notches(void)
{
    MoverField movers;
    movers_clear(&movers);
    const Vec2 centre = { 400.0f, 120.0f };
    CHECK(movers_add_gear(&movers, centre, MOVER_GEAR_RADIUS_PX, (float)(MOVER_GEAR_COLS * TILE_SIZE), 0.0f));
    const Mover *gear = &movers.items[0];
    CHECK(gear->kind == MOVER_GEAR);
    CHECK_NEAR(gear->pos.y, (double)(centre.y - MOVER_GEAR_RADIUS_PX), 1e-2);                                 /* phase 0: the top of the turn */
    CHECK_NEAR(gear->pos.x + gear->width / 2.0f, (double)centre.x, 1e-2);
    int clicks = 0;
    float lowest = 0.0f;
    float highest = 9999.0f;
    float widest = 0.0f;
    for (int i = 0; i < (int)(MOVER_GEAR_PERIOD / TICK_DT) + 2; i++) {
        movers_update(&movers);
        clicks += (gear->events & MOVER_EVENT_CLICK) ? 1 : 0;
        lowest = fmaxf(lowest, gear->pos.y);
        highest = fminf(highest, gear->pos.y);
        widest = fmaxf(widest, fabsf(gear->pos.x + gear->width / 2.0f - centre.x));
        CHECK(!(gear->events & MOVER_EVENT_REVERSE));
    }
    CHECK(clicks >= MOVER_GEAR_TICKS_PER_TURN && clicks <= MOVER_GEAR_TICKS_PER_TURN + 1);
    CHECK_NEAR(lowest, (double)(centre.y + MOVER_GEAR_RADIUS_PX), 0.5);
    CHECK_NEAR(highest, (double)(centre.y - MOVER_GEAR_RADIUS_PX), 0.5);
    CHECK_NEAR(widest, (double)MOVER_GEAR_RADIUS_PX, 0.5);
    CHECK(gear->delta.x != 0.0f || gear->delta.y != 0.0f);
    for (int i = 1; i < MAX_MOVERS; i++) {
        CHECK(movers_add_gear(&movers, centre, MOVER_GEAR_RADIUS_PX, 48.0f, (float)i));
    }
    CHECK(!movers_add_gear(&movers, centre, MOVER_GEAR_RADIUS_PX, 48.0f, 0.0f));
}

static void test_a_movers_reach_includes_a_gears_whole_circle(void)
{
    MoverField movers;
    movers_clear(&movers);
    CHECK(!movers_reach_x(&movers, 0.0f, 10000.0f));
    CHECK(movers_add_gear(&movers, (Vec2){ 400.0f, 120.0f }, MOVER_GEAR_RADIUS_PX, 48.0f, 0.0f));
    CHECK(movers_reach_x(&movers, 450.0f, 460.0f));                                                         /* the plank's far swing */
    CHECK(!movers_reach_x(&movers, 500.0f, 600.0f) && !movers_reach_x(&movers, 100.0f, 330.0f));
    CHECK(movers_add(&movers, MOVER_CATWALK, (Vec2){ 800.0f, 100.0f }, (Vec2){ 900.0f, 100.0f }, 48.0f, 0.0f));
    CHECK(movers_reach_x(&movers, 850.0f, 860.0f) && movers_reach_x(&movers, 940.0f, 960.0f));            /* the rail plus the plank's width */
    CHECK(!movers_reach_x(&movers, 960.0f, 1000.0f));
}

/* ---- the rules ---- */

static void flat_workshop(Game *game)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    CHECK(game_init(game, VIEW_W, 21u, &params));
    penguins_clear(&game->penguins);
    Workshop *w = &game->workshop;
    belts_clear(&w->belts);
    movers_clear(&w->movers);
    steams_clear(&w->steams);
    presses_clear(&w->presses);
    valves_clear(&w->valves);
    rollers_clear(&w->rollers);
    trundlers_clear(&w->trundlers);
    jumpers_clear(&w->jumpers);
    chuggers_clear(&w->chuggers);
    warps_clear(&w->warps);
    cogs_clear(&w->cogs);
    tinsels_clear(&w->tinsels);
    memset(&w->attic, 0, sizeof w->attic);
    memset(&game->villagers, 0, sizeof game->villagers);
    game->lantern_item.active = false;
    for (int col = 0; col < 200; col++) {
        for (int row = 0; row < 12; row++) {
            tilemap_set(&game->map, col, row, TILE_EMPTY);
        }
        tilemap_set(&game->map, col, 12, TILE_GROUND);
        tilemap_set(&game->map, col, 13, TILE_GROUND);
    }
}

static void run_ticks(Game *game, uint32_t buttons, int ticks)
{
    Input input = { 0 };
    for (int i = 0; i < ticks; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

static void put_a_pair(Game *game, float in_x, float out_x)
{
    const Vec2 in = { in_x, FLOOR_Y };
    const Vec2 out = { out_x, FLOOR_Y };
    CHECK(warps_add(&game->workshop.warps, in, out, false));
    warp_stamp_pipe(&game->map, in);
    warp_stamp_pipe(&game->map, out);
}

static void test_ducking_on_a_pipe_drops_him_into_it_and_the_fade_lands_him_on_the_other(void)
{
    Game game;
    flat_workshop(&game);
    put_a_pair(&game, 640.0f, 1280.0f);
    const float top = FLOOR_Y - (float)(WARP_PIPE_ROWS * TILE_SIZE);
    game_place_player(&game, (Vec2){ 640.0f, top }, FACING_RIGHT);
    run_ticks(&game, 0, 3);
    CHECK(game.player.on_ground && !game.warp_requested);                                         /* standing on it is not enough */
    run_ticks(&game, BUTTON_JUMP, 1);
    CHECK(!game.warp_requested);
    game_place_player(&game, (Vec2){ 640.0f, top }, FACING_RIGHT);
    run_ticks(&game, BUTTON_DOWN, 1);
    run_ticks(&game, BUTTON_DOWN, 4);
    CHECK(game.warp_requested && game.warp_index == 0);
    CHECK(game.workshop.warps.items[0].in_glow > 0.0f);
    const Vec2 spawn = game.spawn;
    const int entries = game.room_entries;
    CHECK(game_warp_arrive(&game));
    CHECK(!game.warp_requested && game.warp_landed && game.room_entries == entries + 1);
    CHECK_NEAR(game_player_center_x(&game), 1280.0, 1.0);
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, (double)top, 1.0);
    CHECK(game.spawn.x == spawn.x && game.spawn.y == spawn.y);                                     /* where the level began is where it began */
    CHECK(coins_pool_active_count(&game.coins) >= 1);
    run_ticks(&game, 0, 1);
    CHECK(!game.warp_landed && game.workshop.warps.items[0].out_glow > 0.0f);
    CHECK(!game_warp_arrive(&game));                                                              /* nothing was asked */
    game_free(&game);
}

static void test_the_fade_carries_a_warp_in_the_same_stage(void)
{
    Game game;
    flat_workshop(&game);
    put_a_pair(&game, 640.0f, 1280.0f);
    game_place_player(&game, (Vec2){ 640.0f, FLOOR_Y - (float)(WARP_PIPE_ROWS * TILE_SIZE) }, FACING_RIGHT);
    run_ticks(&game, 0, 2);
    HouseWalk walk;
    housewalk_init(&walk, 5u);
    Input input = { 0 };
    float darkest = 0.0f;
    bool landed = false;
    for (int i = 0; i < 400; i++) {
        input_update(&input, i < 20 ? BUTTON_DOWN : 0);
        const bool swapped = housewalk_update(&walk, &game, &input);
        landed = landed || swapped;
        darkest = fmaxf(darkest, housewalk_darkness(&walk));
        if (!housewalk_frozen(&walk)) {
            game_update(&game, &input);
        }
    }
    CHECK(landed && darkest > 0.99f);                                                              /* the one dithered fade, in the dark he is moved */
    CHECK_NEAR(game_player_center_x(&game), 1280.0, 20.0);
    CHECK(!game.warp_requested && !game.indoors && game.params.theme == LEVEL_THEME_WORKSHOP);
    CHECK_NEAR(housewalk_darkness(&walk), 0.0, 1e-6);
    game_free(&game);
}

static void test_a_cogs_tooth_shoves_him_away_and_the_curtain_slows_him(void)
{
    Game game;
    flat_workshop(&game);
    CHECK(cogs_add(&game.workshop.cogs, (Vec2){ 800.0f, FLOOR_Y - COG_RADIUS_PX }));
    game.workshop.cogs.items[0].angle = 3.14159265f;
    const Rect tooth = cog_tooth_rect(&game.workshop.cogs.items[0], 0);
    game_place_player(&game, (Vec2){ tooth.x + tooth.w / 2.0f, tooth.y + tooth.h + 2.0f }, FACING_RIGHT);
    game.player.body.pos.y = tooth.y - 2.0f;
    game_shove_player_from_workshop(&game);
    CHECK(game.player.invulnerable_timer > 0.0f && game.player.body.vel.x < 0.0f);                 /* left of the middle: thrown left */
    game_place_player(&game, (Vec2){ 100.0f, FLOOR_Y }, FACING_RIGHT);
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_workshop(&game);
    CHECK(game.player.invulnerable_timer == 0.0f);                                                  /* nowhere near it */
    run_ticks(&game, 0, 30);
    CHECK(game.workshop.cogs.items[0].angle != 3.14159265f);                                        /* it turns while he stands about */

    CHECK(tinsels_add(&game.workshop.tinsels, 20, 4));
    game_place_player(&game, (Vec2){ 22.0f * (float)TILE_SIZE, 140.0f }, FACING_RIGHT);
    game.player.body.pos.y = 100.0f;
    CHECK(game.player.sticky_timer == 0.0f);
    run_ticks(&game, 0, 1);
    CHECK(game.player.sticky_timer >= TINSEL_TANGLE_TIME - 0.05f);
    game_free(&game);
}

static void test_the_hatch_opens_when_every_elf_is_free(void)
{
    Game game;
    flat_workshop(&game);
    game.workshop.attic = attic_build(&game.map, 40);
    CHECK(villagers_add(&game.villagers, (Vec2){ 800.0f, FLOOR_Y }, 0));
    run_ticks(&game, 0, 3);
    CHECK(game.workshop.attic.state == ATTIC_SHUT);
    game.villagers.items[0].state = VILLAGER_CRACKING;                                               /* the last swirl has hit */
    run_ticks(&game, 0, 1);
    CHECK(game.workshop.attic.state == ATTIC_OPENING);
    run_ticks(&game, 0, 70);
    CHECK(attic_is_open(&game.workshop.attic) && tilemap_get(&game.map, 40, attic_floor_row()) == TILE_LADDER);
    game_free(&game);
}

/* ---- winding down ---- */

static void test_the_machinery_slows_to_a_standstill_after_the_stage_is_won(void)
{
    Game game;
    flat_workshop(&game);
    CHECK_NEAR(workshop_wind(&game), 1.0, 1e-6);
    CHECK_NEAR(workshop_motion_time(&game, 10.0f), 10.0, 1e-6);
    float last_wind = 1.0f;
    float last_time = 10.0f;
    for (int tick = 1; tick <= (int)(WORKSHOP_WIND_DOWN_SECONDS / TICK_DT) + 60; tick++) {
        game.clear_ticks = tick;
        const float wind = workshop_wind(&game);
        const float time = workshop_motion_time(&game, 10.0f + (float)tick * TICK_DT);
        CHECK(wind <= last_wind && wind >= 0.0f && isfinite(wind));
        CHECK(time >= last_time - 1e-4f && isfinite(time));                                           /* it never runs backwards */
        CHECK(time - last_time <= TICK_DT + 1e-4f);                                                    /* ...nor faster than before */
        if (tick > (int)(WORKSHOP_WIND_DOWN_SECONDS / TICK_DT) + 1) {
            CHECK_NEAR(time - last_time, 0.0, 1e-3);                                                    /* ...and once it has run down it stands still */
        }
        last_wind = wind;
        last_time = time;
    }
    CHECK_NEAR(last_wind, 0.0, 1e-6);
    game.clear_ticks = 0;
    CHECK_NEAR(workshop_wind(&game), 1.0, 1e-6);
    game_free(&game);

    const LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&game, VIEW_W, 3u, &forest));
    game.clear_ticks = 500;                                                                           /* (only the workshop's machinery winds down) */
    CHECK_NEAR(workshop_wind(&game), 1.0, 1e-6);
    CHECK_NEAR(workshop_motion_time(&game, 7.0f), 7.0, 1e-6);
    game_free(&game);
}

/* ---- what is seen and heard ---- */

static int live(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active;
    }
    return count;
}

static int made(Fx *fx, const Game *game)
{
    memset(fx->particles, 0, sizeof fx->particles);
    fx_update(fx, game);
    return live(fx);
}

static int heard(Sfx *sfx, const Game *game, SoundId sound)
{
    sfx->count = 0;
    sfx_update(sfx, game);
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

static void test_each_new_event_has_its_particles_and_its_own_sound(void)
{
    Game game;
    flat_workshop(&game);
    game.camera.x = 0.0f;
    put_a_pair(&game, 100.0f, 160.0f);
    CHECK(cogs_add(&game.workshop.cogs, (Vec2){ 200.0f, 150.0f }));
    CHECK(tinsels_add(&game.workshop.tinsels, 6, 3));
    CHECK(movers_add_gear(&game.workshop.movers, (Vec2){ 60.0f, 100.0f }, MOVER_GEAR_RADIUS_PX, 48.0f, 0.0f));
    game.workshop.attic = attic_build(&game.map, 3);
    game_place_player(&game, (Vec2){ 30.0f, FLOOR_Y }, FACING_RIGHT);
    Fx fx;
    Sfx sfx;
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(made(&fx, &game) == 0);                                                                       /* nothing happened: nothing is made */
    sfx.count = 0;
    sfx_update(&sfx, &game);
    CHECK(sfx.count == 0);

    game.workshop.warps.items[0].events = WARP_EVENT_ENTER;
    CHECK(made(&fx, &game) > 0 && heard(&sfx, &game, SOUND_WARP_ENTER) == 1);
    game.workshop.warps.items[0].events = WARP_EVENT_EXIT;
    CHECK(made(&fx, &game) > 0 && heard(&sfx, &game, SOUND_WARP_EXIT) == 1);
    game.workshop.warps.items[0].events = 0;
    game.workshop.warps.items[0].secret = true;                                                         /* the loft's mouth puffs from the floor */
    game.workshop.warps.items[0].events = WARP_EVENT_ENTER;
    CHECK(made(&fx, &game) > 0);
    game.workshop.warps.items[0].events = 0;

    game.workshop.cogs.items[0].events = COG_EVENT_TOOTH;
    CHECK(made(&fx, &game) > 0 && heard(&sfx, &game, SOUND_COG_CLACK) == 1);
    game.workshop.cogs.items[0].events = 0;

    game.workshop.tinsels.items[0].events = TINSEL_EVENT_TANGLE;
    CHECK(made(&fx, &game) > 0 && heard(&sfx, &game, SOUND_TINSEL_JINGLE) == 1);
    game.workshop.tinsels.items[0].events = 0;

    game.workshop.movers.items[0].events = MOVER_EVENT_CLICK;
    CHECK(heard(&sfx, &game, SOUND_GEAR_TICK) == 1 && heard(&sfx, &game, SOUND_MOVER_CLUNK) == 0);
    game.workshop.movers.items[0].events = 0;

    game.workshop.attic.events = ATTIC_EVENT_OPEN;
    CHECK(made(&fx, &game) > 0 && heard(&sfx, &game, SOUND_ATTIC_OPEN) == 1);
    game.workshop.attic.present = false;                                                                /* (no loft, no rumble) */
    CHECK(made(&fx, &game) == 0 && heard(&sfx, &game, SOUND_ATTIC_OPEN) == 0);
    game_free(&game);
}

void test_workshop_new(void)
{
    test_a_pipe_spot_is_flat_open_floor_the_callback_allows();
    test_pairs_of_pipes_are_placed_apart_stamped_and_counted();
    test_he_stands_on_the_mouth_of_a_pipe_to_use_it();
    test_a_pipe_glows_a_while_after_use();
    test_a_cog_is_bolted_to_a_step_up_with_flat_floor_before_it();
    test_a_cog_turns_and_clacks_and_only_its_open_teeth_shove();
    test_tinsel_hangs_over_plain_floor_only();
    test_a_high_jump_tangles_him_once_and_the_curtain_sways();
    test_the_loft_is_built_over_the_gallery_and_opens_for_the_freed_elves();
    test_a_gear_plank_circles_its_wheel_and_clicks_on_its_notches();
    test_a_movers_reach_includes_a_gears_whole_circle();
    test_ducking_on_a_pipe_drops_him_into_it_and_the_fade_lands_him_on_the_other();
    test_the_fade_carries_a_warp_in_the_same_stage();
    test_a_cogs_tooth_shoves_him_away_and_the_curtain_slows_him();
    test_the_hatch_opens_when_every_elf_is_free();
    test_the_machinery_slows_to_a_standstill_after_the_stage_is_won();
    test_each_new_event_has_its_particles_and_its_own_sound();
}
