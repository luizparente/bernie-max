/*
 * test_hotsprings.c - The Hot Springs: the generated stage as a whole (its parts in order, nothing wider than a jump), the three creatures (Steam Macaque, Kettle Wisp, Geyser Toad), the Silver Crane
 * Fan (gust, charged gale, glide), the curtain, gate, levers, coins, warps and hazards, what is carried on and kept, and the stage's sounds, puffs and soundtracks.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/geyser_toad.h"
#include "npc/kettle_wisp.h"
#include "npc/steam_macaque.h"
#include "player/player_glide.h"
#include "player/player_hands.h"
#include "presentation/fx.h"
#include "sound/music_tracks.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_fan.h"
#include "world/game_hot_scenery.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "test.h"

#define FLOOR_Y (12.0f * (float)TILE_SIZE)
#define VIEW 480

static const Stage *springs_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "hot-springs"));
}

static void flat_map(TileMap *map)
{
    CHECK(tilemap_init(map, 120, 14));
    for (int col = 0; col < 120; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

/* A flat floor in the springs with nothing on it; he stands at x 400, facing right, the camera at 200. */
static void arena(Game *game)
{
    TileMap map;
    flat_map(&map);
    game_init_blank(game, VIEW, &map, (Vec2){ 400.0f, FLOOR_Y });
    game->params.theme = LEVEL_THEME_HOTSPRINGS;
    game->hotsprings.present = true;
    game->camera.x = 200.0f;
    game->player.facing = FACING_RIGHT;
}

static void give_fan(Game *game)
{
    game->player.has_lantern = true;
    game->player.lantern_is_fan = true;
}

static void press(Game *game, Input *input, unsigned buttons, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        input_update(input, buttons);
        game_update(game, input);
    }
}

static int ticks_of(float seconds)
{
    return (int)(seconds * (float)TICKS_PER_SECOND) + 2;
}

/* Runs the observers over this tick; is `sound` among what is heard? */
static bool heard(const Game *game, SoundId sound)
{
    Sfx sfx;
    sfx_init(&sfx, 1u);
    sfx_update(&sfx, game);
    for (int i = 0; i < sfx.count; i++) {
        if (sfx.events[i].sound == sound) {
            return true;
        }
    }
    return false;
}

static int puffs(const Game *game)
{
    static Fx fx;
    fx_init(&fx, VIEW, 1u);
    int before = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        before += fx.particles[i].active;
    }
    fx_update(&fx, game);
    int after = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        after += fx.particles[i].active;
    }
    return after - before;
}

/* ---- the stage ---- */

static void test_the_stage_is_laid_in_the_order_of_the_level_flow_and_is_fair(void)
{
    CHECK(springs_stage() != NULL && !springs_stage()->coming_soon);
    for (uint32_t seed = 1; seed <= 40; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_HOTSPRINGS, (float)(seed % 3) * 0.5f);
        Game game;
        CHECK(game_init(&game, VIEW, seed, &params));
        const Hotsprings *hot = &game.hotsprings;
        const HotLayout *lay = &hot->layout;
        CHECK(hot->present);
        CHECK(lay->terraces_first > 0 && lay->terraces_first < lay->geysers_first && lay->geysers_first < lay->cave_door_col && lay->cave_door_col < lay->cave_first);
        CHECK(lay->cave_last < lay->room_first && lay->room_last < lay->cliffs_first && lay->cliffs_first < lay->exit_first && lay->exit_first < game.goal_col);
        CHECK(game.lantern_item.active && game.lantern_item.fan);
        CHECK(game.lantern_item.base.x < (float)(lay->geysers_first * TILE_SIZE) && game.lantern_item.base.x > (float)(lay->terraces_first * TILE_SIZE));
        CHECK((game.map.cols - game.goal_col) * TILE_SIZE >= 96);                 /* flat ground past the pole for the next stage's glimpse */
        for (int col = game.goal_col; col < game.map.cols; col++) {
            CHECK(tilemap_is_solid(&game.map, col, game.goal_row) && !tilemap_is_solid(&game.map, col, game.goal_row - 1));
        }
        const float past = (float)((game.goal_col + 1) * TILE_SIZE);              /* ...with nothing standing or hanging there */
        for (int i = 0; i < MAX_HOT_PROPS; i++) {
            CHECK(!hot->props.items[i].active || hot->props.items[i].x < past);
        }
        for (int i = 0; i < MAX_HOT_FOGS; i++) {
            CHECK(hot->pools.fogs[i].w <= 0.0f || hot->pools.fogs[i].x + hot->pools.fogs[i].w <= past);
        }
        for (int i = 0; i < MAX_MACAQUES; i++) {
            CHECK(!hot->macaques.items[i].active || hot->macaques.items[i].body.pos.x < past - 96.0f);
        }
        int captives = 0;
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            captives += game.villagers.items[i].active;
        }
        CHECK(captives == 5);
        CHECK(hot->curtain.present && hot->gate.present && tilemap_get(&game.map, hot->curtain.col, hot->curtain.bottom_row) == TILE_GATE);
        int warps = 0;
        for (int i = 0; i < MAX_WARPS; i++) {
            warps += game.workshop.warps.items[i].active;
        }
        CHECK(warps == 2);
        CHECK(steam_macaques_count(&hot->macaques) > 10 && kettle_wisps_count(&hot->wisps) > 5 && geyser_toads_count(&hot->toads) >= 3);
        /* no stretch of nothing to stand on is wider than a jump (only a toad's pool is wider than the others) */
        int run = 0, widest = 0;
        for (int col = 0; col < game.map.cols; col++) {
            bool any = false;
            for (int row = 0; row < game.map.rows; row++) {
                any = any || tilemap_get(&game.map, col, row) != TILE_EMPTY;
            }
            run = any ? 0 : run + 1;
            widest = run > widest ? run : widest;
        }
        CHECK(widest <= HOT_TOAD_POOL_COLS);
        game_free(&game);
    }
}

/* Whether a toad's whole painting, its middle at `x`, is over open water: none of its pool's width is rock, at the lip or anywhere. */
static bool clear_of_rock(const TileMap *map, float x)
{
    for (int col = (int)(x - TOAD_ART_HALF_PX) / TILE_SIZE; col <= (int)(x + TOAD_ART_HALF_PX - 1.0f) / TILE_SIZE; col++) {
        for (int row = 0; row < map->rows; row++) {
            if (tilemap_get(map, col, row) != TILE_EMPTY) {
                return false;
            }
        }
    }
    return true;
}

static void test_a_toad_sits_and_hops_only_where_its_whole_body_fits(void)
{
    for (uint32_t seed = 1; seed <= 24; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_HOTSPRINGS, (float)(seed % 3) * 0.5f);
        Game game;
        CHECK(game_init(&game, VIEW, seed, &params));
        GeyserToadField *toads = &game.hotsprings.toads;
        for (int i = 0; i < MAX_TOADS; i++) {
            GeyserToad *toad = &toads->items[i];
            if (!toad->active) {
                continue;
            }
            for (int k = 0; k < 2; k++) {
                CHECK(clear_of_rock(&game.map, toad->spot_x[k]));
                const int left = (int)(toad->spot_x[k] - TOAD_ART_HALF_PX) / TILE_SIZE - 1, right = (int)(toad->spot_x[k] + TOAD_ART_HALF_PX) / TILE_SIZE;
                CHECK(tilemap_is_solid(&game.map, left, BASE_SURFACE_ROW) && !tilemap_is_solid(&game.map, left, BASE_SURFACE_ROW - 1));     /* the valley floor's lip both sides */
                CHECK(tilemap_is_solid(&game.map, right, BASE_SURFACE_ROW) && !tilemap_is_solid(&game.map, right, BASE_SURFACE_ROW - 1));
            }
            /* hopping, it goes across only while it is clear of the lip */
            const Rect him = { (toad->spot_x[0] + toad->spot_x[1]) / 2.0f, 0.0f, 12.0f, 22.0f };
            int hopping = 0;
            for (int tick = 0; tick < 60 * 30 && hopping < 200; tick++) {
                geyser_toads_update(toads, &game.map, him);
                if (toad->state == TOAD_HOPPING) {
                    hopping++;
                }
                const float x = toad->body.pos.x + toad->body.size.x / 2.0f;
                if (toad->body.pos.y + toad->body.size.y > (float)(BASE_SURFACE_ROW * TILE_SIZE)) {
                    CHECK(fabsf(x - toad->spot_x[0]) < 0.5f || fabsf(x - toad->spot_x[1]) < 0.5f);
                }
            }
            CHECK(hopping > 0);
        }
        game_free(&game);
    }
}

static void test_nothing_of_the_springs_hangs_in_open_air(void)
{
    for (uint32_t seed = 1; seed <= 24; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_HOTSPRINGS, (float)(seed % 3) * 0.5f);
        Game game;
        CHECK(game_init(&game, VIEW, seed, &params));
        const HotLayout *lay = &game.hotsprings.layout;
        int loose = 0;
        for (int col = 0; col < game.map.cols; col++) {
            if (col >= lay->cave_door_col && col <= lay->room_last) {
                continue;                                             /* the cave's roof is the rock's own mass, walled at both ends */
            }
            for (int row = 0; row < game.map.rows - 1; row++) {
                const TileType tile = tilemap_get(&game.map, col, row);
                /* planks, decks and ladders are built things (the decks on painted posts); anything else stands on what is under it */
                if (tile != TILE_EMPTY && tile != TILE_SHELF && tile != TILE_LADDER && tile != TILE_THIN_ICE) {
                    loose += !tilemap_is_solid(&game.map, col, row + 1);
                }
            }
        }
        CHECK(loose == 0);
        for (int i = 0; i < MAX_ICICLES; i++) {
            const Icicle *drip = &game.hotsprings.drips.items[i];
            if (drip->active) {
                CHECK(tilemap_get(&game.map, (int)drip->x / TILE_SIZE, (int)(drip->top - HOT_DECK_THICK_PX) / TILE_SIZE) == TILE_SHELF);
            }
        }
        game_free(&game);
    }
}

static void test_the_same_seed_lays_the_same_springs(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HOTSPRINGS, 0.5f);
    Game a, b;
    CHECK(game_init(&a, VIEW, 9u, &params) && game_init(&b, VIEW, 9u, &params));
    CHECK(a.map.cols == b.map.cols && memcmp(a.map.tiles, b.map.tiles, (size_t)a.map.cols * (size_t)a.map.rows * sizeof *a.map.tiles) == 0);
    CHECK(memcmp(&a.hotsprings.layout, &b.hotsprings.layout, sizeof a.hotsprings.layout) == 0);
    game_free(&a);
    game_free(&b);
}

/* ---- the Steam Macaque ---- */

static void test_a_macaque_scampers_turns_at_edges_and_walls_hops_and_pushes_its_towel_up(void)
{
    TileMap map;
    flat_map(&map);
    for (int col = 60; col < 120; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    tilemap_set(&map, 40, 11, TILE_GROUND);
    static SteamMacaqueField field;
    steam_macaques_clear(&field);
    CHECK(steam_macaques_add(&field, (Vec2){ 44.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 3u));
    SteamMacaque *m = &field.items[0];
    int steps = 0, hops = 0, lands = 0, adjusts = 0, turns = 0;
    int facing = m->facing;
    for (int i = 0; i < 60 * 40; i++) {
        steam_macaques_update(&field, &map);
        steps += (m->events & MACAQUE_EVENT_STEP) != 0;
        hops += (m->events & MACAQUE_EVENT_HOP) != 0;
        lands += (m->events & MACAQUE_EVENT_LAND) != 0;
        adjusts += (m->events & MACAQUE_EVENT_ADJUST) != 0;
        turns += m->facing != facing;
        facing = m->facing;
        CHECK(m->body.pos.x > 40.0f * TILE_SIZE && m->body.pos.x + m->body.size.x <= 60.0f * TILE_SIZE + 1.0f);
    }
    CHECK(steps > 10 && hops >= 3 && lands == hops && adjusts >= 1 && turns >= 2);
    tilemap_free(&map);
}

static void test_a_macaque_is_frozen_thawed_struck_and_flung_and_the_field_has_its_limits(void)
{
    TileMap map;
    flat_map(&map);
    static SteamMacaqueField field;
    steam_macaques_clear(NULL);
    steam_macaques_clear(&field);
    CHECK(!steam_macaques_add(NULL, (Vec2){ 0.0f, 0.0f }, FACING_LEFT, 1u));
    for (int i = 0; i < MAX_MACAQUES; i++) {
        CHECK(steam_macaques_add(&field, (Vec2){ 100.0f + (float)i * 30.0f, FLOOR_Y }, FACING_LEFT, 1u));
    }
    CHECK(!steam_macaques_add(&field, (Vec2){ 0.0f, FLOOR_Y }, FACING_LEFT, 1u) && steam_macaques_count(&field) == MAX_MACAQUES);
    steam_macaques_clear(&field);
    CHECK(steam_macaques_add(&field, (Vec2){ 200.0f, FLOOR_Y }, FACING_LEFT, 1u));
    const Rect on_it = steam_macaque_rect(&field.items[0]);
    CHECK(steam_macaques_touching(&field, on_it) == 0);
    CHECK(steam_macaques_freeze(&field, on_it) == 1 && (field.items[0].events & MACAQUE_EVENT_FROZEN));
    CHECK(steam_macaques_touching(&field, on_it) < 0);                               /* a block of ice does not shove */
    bool thawed = false;
    for (int i = 0; i < ticks_of(FREEZE_SECONDS) + 60 && !thawed; i++) {
        steam_macaques_update(&field, &map);
        thawed = (field.items[0].events & MACAQUE_EVENT_THAWED) != 0;
    }
    CHECK(thawed);
    field.screen = (FlingScreen){ 0.0f, 480.0f, 224.0f };
    CHECK(steam_macaques_strike(&field, steam_macaque_rect(&field.items[0]), -1) == 1 && field.items[0].state == MACAQUE_FLUNG && (field.items[0].events & MACAQUE_EVENT_STRUCK));
    CHECK(steam_macaques_strike(&field, steam_macaque_rect(&field.items[0]), 1) == 0);
    for (int i = 0; i < 600 && field.items[0].active; i++) {
        steam_macaques_update(&field, &map);
    }
    CHECK(!field.items[0].active);
    CHECK(steam_macaques_place(&field, &map, 5u, 4, 110, 100) > 1);
    tilemap_free(&map);
}

/* ---- the Kettle Wisp ---- */

static void test_a_wisp_drifts_whistles_at_him_blows_a_cone_and_drifts_on(void)
{
    static KettleWispField field;
    kettle_wisps_clear(NULL);
    kettle_wisps_clear(&field);
    CHECK(!kettle_wisps_add(NULL, (Vec2){ 0.0f, 0.0f }, FACING_LEFT, 1u));
    CHECK(kettle_wisps_add(&field, (Vec2){ 200.0f, 150.0f }, FACING_RIGHT, 1u));
    KettleWisp *wisp = &field.items[0];
    const Rect away = { 2000.0f, 150.0f, 12.0f, 22.0f };
    int turns = 0, facing = wisp->facing;
    for (int i = 0; i < 60 * 12; i++) {
        kettle_wisps_update(&field, away);
        turns += wisp->facing != facing;
        facing = wisp->facing;
    }
    CHECK(turns >= 2 && wisp->state == WISP_DRIFTING);
    CHECK(kettle_wisp_cone(wisp).w <= 0.0f);
    const Rect near = { wisp->body.pos.x - 40.0f, wisp->body.pos.y, 12.0f, 22.0f };
    kettle_wisps_update(&field, near);
    CHECK(wisp->state == WISP_WHISTLING && (wisp->events & WISP_EVENT_WHISTLE) && wisp->facing == -1);
    for (int i = 0; i < ticks_of(WISP_WHISTLE_TIME) && wisp->state != WISP_BURSTING; i++) {
        kettle_wisps_update(&field, near);
    }
    CHECK(wisp->state == WISP_BURSTING && (wisp->events & WISP_EVENT_BURST));
    const Rect cone = kettle_wisp_cone(wisp);
    CHECK(cone.w > 0.0f && cone.x + cone.w < wisp->body.pos.x + wisp->body.size.x / 2.0f);
    wisp->facing = 1;
    CHECK(kettle_wisp_cone(wisp).x > wisp->body.pos.x + wisp->body.size.x / 2.0f);
    for (int i = 0; i < ticks_of(WISP_BURST_TIME) && wisp->state != WISP_DRIFTING; i++) {
        kettle_wisps_update(&field, near);
    }
    CHECK(wisp->state == WISP_DRIFTING && wisp->cooldown > 0.0f);
}

static void test_a_wisp_is_frozen_thawed_struck_and_flung_and_placed(void)
{
    TileMap map;
    flat_map(&map);
    static KettleWispField field;
    kettle_wisps_clear(&field);
    for (int i = 0; i < MAX_WISPS; i++) {
        CHECK(kettle_wisps_add(&field, (Vec2){ 100.0f + (float)i * 40.0f, 150.0f }, FACING_LEFT, 1u));
    }
    CHECK(!kettle_wisps_add(&field, (Vec2){ 0.0f, 0.0f }, FACING_LEFT, 1u) && kettle_wisps_count(&field) == MAX_WISPS);
    kettle_wisps_clear(&field);
    CHECK(kettle_wisps_add(&field, (Vec2){ 200.0f, 150.0f }, FACING_LEFT, 1u));
    const Rect on_it = kettle_wisp_rect(&field.items[0]);
    const Rect away = { 2000.0f, 150.0f, 12.0f, 22.0f };
    CHECK(kettle_wisps_touching(&field, on_it) == 0);
    CHECK(kettle_wisps_freeze(&field, on_it) == 1 && (field.items[0].events & WISP_EVENT_FROZEN) && kettle_wisps_touching(&field, on_it) < 0);
    field.items[0].state = WISP_BURSTING;
    CHECK(kettle_wisp_cone(&field.items[0]).w <= 0.0f);
    field.items[0].state = WISP_DRIFTING;
    bool thawed = false;
    for (int i = 0; i < ticks_of(FREEZE_SECONDS) + 60 && !thawed; i++) {
        kettle_wisps_update(&field, away);
        thawed = (field.items[0].events & WISP_EVENT_THAWED) != 0;
    }
    CHECK(thawed);
    field.screen = (FlingScreen){ 0.0f, 480.0f, 224.0f };
    CHECK(kettle_wisps_strike(&field, kettle_wisp_rect(&field.items[0]), 1) == 1 && field.items[0].state == WISP_FLUNG && (field.items[0].events & WISP_EVENT_STRUCK));
    for (int i = 0; i < 600 && field.items[0].active; i++) {
        kettle_wisps_update(&field, away);
    }
    CHECK(!field.items[0].active);
    CHECK(kettle_wisps_place(&field, &map, 5u, 4, 110, 100) > 0);
    tilemap_free(&map);
}

/* ---- the Geyser Toad ---- */

static void test_a_toad_swells_spits_an_arc_that_scalds_and_hops_to_its_other_pool(void)
{
    TileMap map;
    flat_map(&map);
    static GeyserToadField field;
    geyser_toads_clear(NULL);
    geyser_toads_clear(&field);
    CHECK(!geyser_toads_add(NULL, (Vec2){ 0.0f, 0.0f }, FACING_LEFT, 1u));
    CHECK(geyser_toads_add(&field, (Vec2){ 200.0f, FLOOR_Y }, FACING_LEFT, 1u));
    GeyserToad *toad = &field.items[0];
    toad->spot_x[1] = 260.0f;
    const Rect him = { 290.0f, FLOOR_Y - 22.0f, 12.0f, 22.0f };
    int gurgles = 0, spits = 0, hops = 0, lands = 0, scalds = 0, splashes = 0;
    bool splashed = false;
    for (int i = 0; i < 60 * 14; i++) {
        geyser_toads_update(&field, &map, him);
        gurgles += (toad->events & TOAD_EVENT_GURGLE) != 0;
        spits += (toad->events & TOAD_EVENT_SPIT) != 0;
        hops += (toad->events & TOAD_EVENT_HOP) != 0;
        lands += (toad->events & TOAD_EVENT_LAND) != 0;
        float from_x = 0.0f;
        scalds += geyser_toads_scalding(&field, him, &from_x);
        bool any = false;
        for (int k = 0; k < MAX_TOAD_GLOBS; k++) {
            any = any || field.splashes[k].active;
        }
        splashes += any && !splashed;
        splashed = any;
    }
    CHECK(gurgles >= 3 && spits >= 3 && hops >= 1 && lands >= 1 && scalds > 0 && splashes >= 2);
    /* out of its sight it only sits */
    const Rect away = { 4000.0f, 0.0f, 12.0f, 22.0f };
    for (int i = 0; i < 600; i++) {
        geyser_toads_update(&field, &map, away);
    }
    CHECK(toad->state == TOAD_SITTING);
    /* a glob that meets a wall splashes there */
    field.globs[0] = (ToadGlob){ true, { 100.0f, FLOOR_Y - 2.0f }, { 0.0f, 100.0f }, 1000.0f };
    for (int i = 0; i < 10; i++) {
        geyser_toads_update(&field, &map, away);
    }
    CHECK(!field.globs[0].active);
    tilemap_free(&map);
}

static void test_a_toad_takes_two_blows_unless_it_is_frozen(void)
{
    TileMap map;
    flat_map(&map);
    static GeyserToadField field;
    geyser_toads_clear(&field);
    for (int i = 0; i < MAX_TOADS; i++) {
        CHECK(geyser_toads_add(&field, (Vec2){ 100.0f + (float)i * 60.0f, FLOOR_Y }, FACING_LEFT, 1u));
    }
    CHECK(!geyser_toads_add(&field, (Vec2){ 0.0f, 0.0f }, FACING_LEFT, 1u) && geyser_toads_count(&field) == MAX_TOADS);
    geyser_toads_clear(&field);
    CHECK(geyser_toads_add(&field, (Vec2){ 200.0f, FLOOR_Y }, FACING_LEFT, 1u));
    GeyserToad *toad = &field.items[0];
    const Rect on_it = geyser_toad_rect(toad);
    const Rect away = { 4000.0f, 0.0f, 12.0f, 22.0f };
    CHECK(geyser_toads_touching(&field, on_it) == 0);
    field.screen = (FlingScreen){ 0.0f, 480.0f, 224.0f };
    CHECK(geyser_toads_strike(&field, on_it, 1) == 1 && toad->state == TOAD_STRUCK && (toad->events & TOAD_EVENT_HURT));
    CHECK(geyser_toads_strike(&field, on_it, 1) == 0);                              /* the same swing is not two blows */
    for (int i = 0; i < ticks_of(TOAD_STRUCK_TIME); i++) {
        geyser_toads_update(&field, &map, away);
    }
    CHECK(toad->state == TOAD_SITTING);
    CHECK(geyser_toads_strike(&field, on_it, -1) == 1 && toad->state == TOAD_FLUNG && (toad->events & TOAD_EVENT_STRUCK));
    for (int i = 0; i < 600 && toad->active; i++) {
        geyser_toads_update(&field, &map, away);
    }
    CHECK(!toad->active);
    CHECK(geyser_toads_add(&field, (Vec2){ 200.0f, FLOOR_Y }, FACING_LEFT, 1u));
    CHECK(geyser_toads_freeze(&field, on_it) == 1 && (toad->events & TOAD_EVENT_FROZEN) && geyser_toads_touching(&field, on_it) < 0);
    bool thawed = false;
    for (int i = 0; i < ticks_of(FREEZE_SECONDS) + 60 && !thawed; i++) {
        geyser_toads_update(&field, &map, away);
        thawed = (toad->events & TOAD_EVENT_THAWED) != 0;
    }
    CHECK(thawed);
    CHECK(geyser_toads_freeze(&field, on_it) == 1);
    CHECK(geyser_toads_strike(&field, on_it, 1) == 1 && toad->state == TOAD_FLUNG);    /* ice shatters it at a stroke */
    tilemap_free(&map);
}

/* ---- the rules: shoves and thrown things ---- */

static bool shoved_by(Game *game)
{
    game->player.invulnerable_timer = 0.0f;
    game->player.stagger_timer = 0.0f;
    game_update(game, &(Input){ 0 });
    return game->player.invulnerable_timer > 0.0f;
}

static void test_everything_that_hurts_in_the_springs_shoves_him(void)
{
    for (int kind = 0; kind < 9; kind++) {
        Game game;
        arena(&game);
        Hotsprings *hot = &game.hotsprings;
        for (int i = 0; i < 30; i++) {
            game_update(&game, &(Input){ 0 });
        }
        const float x = game.player.body.pos.x + 4.0f;
        if (kind == 0) {
            CHECK(steam_macaques_add(&hot->macaques, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u));
        } else if (kind == 1) {
            CHECK(kettle_wisps_add(&hot->wisps, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u));
        } else if (kind == 2) {
            CHECK(kettle_wisps_add(&hot->wisps, (Vec2){ x + 50.0f, FLOOR_Y - 4.0f }, FACING_LEFT, 1u));
            hot->wisps.items[0].state = WISP_BURSTING;
            hot->wisps.items[0].timer = WISP_BURST_TIME * 0.6f;
        } else if (kind == 3) {
            CHECK(geyser_toads_add(&hot->toads, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u));
        } else if (kind == 4) {
            hot->toads.splashes[0] = (ToadSplash){ true, { x, FLOOR_Y }, 0.05f };
        } else if (kind == 5) {
            CHECK(geysers_add(&hot->geysers, x, FLOOR_Y, 0.0f));
        } else if (kind == 6) {
            CHECK(steams_add(&hot->vents, (Vec2){ x, FLOOR_Y }, 0.0f, false));
        } else if (kind == 7) {
            CHECK(spikes_add(&hot->spikes, (Vec2){ x, FLOOR_Y }, 1, 0));
        } else {
            CHECK(icicles_add(&hot->drips, x, FLOOR_Y - 60.0f, true, 0));
        }
        bool shoved = false;
        for (int i = 0; i < 60 * 8 && !shoved; i++) {
            if (kind == 5 || kind == 6 || kind == 8) {
                game.player.body.pos.x = x - 4.0f;
                game.player.body.vel.x = 0.0f;
            }
            game_update(&game, &(Input){ 0 });
            shoved = game.player.invulnerable_timer > 0.0f;
        }
        CHECK(shoved);
        game_free(&game);
    }
    Game game;
    arena(&game);
    game.hotsprings.present = false;
    CHECK(steam_macaques_add(&game.hotsprings.macaques, (Vec2){ game.player.body.pos.x + 4.0f, FLOOR_Y }, FACING_LEFT, 1u));
    CHECK(!shoved_by(&game));                                                        /* not the springs: none of its rules run */
    game_free(&game);
}

static void test_thrown_canes_and_snowballs_strike_the_springs_creatures(void)
{
    for (int kind = 0; kind < 3; kind++) {
        Game game;
        arena(&game);
        Hotsprings *hot = &game.hotsprings;
        const float x = 460.0f;
        if (kind == 0) {
            CHECK(steam_macaques_add(&hot->macaques, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u));
        } else if (kind == 1) {
            CHECK(kettle_wisps_add(&hot->wisps, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u));
        } else {
            CHECK(geyser_toads_add(&hot->toads, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u));
        }
        CHECK(projectile_spawn(&game.projectiles, &game.map, &game.debris, (Vec2){ x - 6.0f, FLOOR_Y - 14.0f }, FACING_RIGHT));
        game_update(&game, &(Input){ 0 });
        CHECK(kind == 0 ? hot->macaques.items[0].state == MACAQUE_FLUNG : kind == 1 ? hot->wisps.items[0].state == WISP_FLUNG : hot->toads.items[0].state == TOAD_STRUCK);
        game_free(&game);
    }
}

/* ---- the Silver Crane Fan ---- */

static void test_he_takes_the_fan_from_its_rock_and_hears_it(void)
{
    Game game;
    arena(&game);
    fire_lantern_pickup_set(&game.lantern_item, (Vec2){ game.player.body.pos.x + 6.0f, FLOOR_Y });
    game.lantern_item.fan = true;
    Input input = { 0, 0, 0 };
    Sfx sfx;
    sfx_init(&sfx, 1u);
    sfx_update(&sfx, &game);
    bool chimed = false;
    for (int i = 0; i < 60 && !game.player.has_lantern; i++) {
        press(&game, &input, BUTTON_DOWN, 1);
        sfx.count = 0;
        sfx_update(&sfx, &game);
        for (int k = 0; k < sfx.count; k++) {
            chimed = chimed || sfx.events[k].sound == SOUND_FAN_PICKUP;
        }
    }
    CHECK(game.player.has_lantern && game.player.lantern_is_fan && chimed);
    /* picking up a cane puts the fan in his bag: nothing is left on the ground */
    press(&game, &input, 0, 10);
    CHECK(canes_add(&game.canes, (Vec2){ game.player.body.pos.x + 6.0f, FLOOR_Y }, false));
    for (int i = 0; i < 60 && game.player.has_lantern; i++) {
        press(&game, &input, BUTTON_DOWN, 1);
    }
    CHECK(!game.player.has_lantern && !game.player.lantern_is_fan && !game.lantern_item.active);
    CHECK(player_has_sword(&game.player) && game.items_found == 1u << STAGE_ITEM_FAN);
    game_free(&game);
}

static void test_a_tap_blows_a_short_gust_and_a_hold_a_gale_across_the_screen(void)
{
    Game game;
    arena(&game);
    give_fan(&game);
    Hotsprings *hot = &game.hotsprings;
    CHECK(hot_fogs_add(&hot->pools, (Rect){ 420.0f, FLOOR_Y - 40.0f, 60.0f, 40.0f }));
    CHECK(hot_fogs_add(&hot->pools, (Rect){ 620.0f, FLOOR_Y - 40.0f, 40.0f, 40.0f }));
    CHECK(steams_add(&hot->vents, (Vec2){ 440.0f, FLOOR_Y }, 0.0f, false));
    CHECK(steam_macaques_add(&hot->macaques, (Vec2){ 450.0f, FLOOR_Y }, FACING_LEFT, 1u));
    Input input = { 0, 0, 0 };
    Rect box;
    int dir = 0;
    CHECK(!game_fan_blow(&game, &box, &dir));
    press(&game, &input, BUTTON_FIRE, 2);
    bool gusted = false, struck = false, sounded = false;
    for (int i = 0; i < 20; i++) {
        press(&game, &input, 0, 1);
        gusted = gusted || hot->gust.active;
        sounded = sounded || heard(&game, SOUND_FAN_GUST);
        struck = struck || hot->macaques.items[0].state == MACAQUE_FLUNG;
    }
    CHECK(gusted && struck && sounded && !hot->gust.charged);
    CHECK(hot->fog_clear[0] > 0.0f && hot->fog_clear[1] <= 0.0f);                    /* the near bank only */
    CHECK(hot->vents.items[0].shut > 0.0f);
    press(&game, &input, 0, ticks_of(1.0f));
    press(&game, &input, BUTTON_FIRE, ticks_of(FAN_CHARGE_TIME) + 8);
    bool gale = false;
    sounded = false;
    for (int i = 0; i < 20; i++) {
        press(&game, &input, 0, 1);
        gale = gale || (hot->gust.active && hot->gust.charged);
        sounded = sounded || heard(&game, SOUND_FAN_GALE);
    }
    CHECK(gale && sounded && hot->fog_clear[1] > 0.0f);
    game_free(&game);
}

static void test_the_gust_blows_balls_globs_logs_and_the_curtain(void)
{
    Game game;
    arena(&game);
    give_fan(&game);
    Hotsprings *hot = &game.hotsprings;
    hot->curtain = (HotBarrier){ .present = true, .col = 29, .top_row = 8, .bottom_row = 11 };
    for (int row = 8; row < 12; row++) {
        tilemap_set(&game.map, 29, row, TILE_GATE);
    }
    CHECK(movers_add(&hot->movers, MOVER_CATWALK, (Vec2){ 430.0f, FLOOR_Y - 16.0f }, (Vec2){ 480.0f, FLOOR_Y - 16.0f }, 30.0f, 0.0f));
    Input input = { 0, 0, 0 };
    press(&game, &input, BUTTON_FIRE, 2);
    press(&game, &input, 0, 1);
    CHECK(projectile_spawn_foe_ball(&game.foe_balls, (Vec2){ 440.0f, FLOOR_Y - 18.0f }, (Vec2){ -60.0f, 0.0f }, (PassBand){ 0 }));
    hot->toads.globs[0] = (ToadGlob){ true, { 444.0f, FLOOR_Y - 16.0f }, { -60.0f, 0.0f }, FLOOR_Y };
    bool blown_back = false, curtain = false, sounded = false;
    for (int i = 0; i < ticks_of(HOT_CURTAIN_PART_TIME) + 20; i++) {
        press(&game, &input, 0, 1);
        blown_back = blown_back || (hot->toads.globs[0].active && hot->toads.globs[0].vel.x > 0.0f);
        curtain = curtain || hot->curtain.open;
        sounded = sounded || heard(&game, SOUND_CURTAIN_PART);
    }
    CHECK(blown_back && curtain && sounded);
    CHECK(tilemap_get(&game.map, 29, 11) == TILE_EMPTY);                             /* the way is open once it has parted */
    /* a gust the other way, the log drifting against it */
    press(&game, &input, BUTTON_LEFT, 2);
    hot->movers.items[0].phase = 0.01f;
    press(&game, &input, 0, ticks_of(1.0f));
    game.player.body.pos.x = 520.0f;
    press(&game, &input, BUTTON_FIRE, 2);
    press(&game, &input, 0, 30);
    CHECK(hot->movers.items[0].phase >= 0.0f);
    game_free(&game);
}

static void test_jump_held_in_the_air_opens_the_fan_and_he_glides(void)
{
    Game game;
    arena(&game);
    Input input = { 0, 0, 0 };
    press(&game, &input, 0, 30);
    give_fan(&game);
    press(&game, &input, BUTTON_JUMP, 1);
    float fastest = 0.0f;
    bool glided = false, sounded = false;
    for (int i = 0; i < 120; i++) {
        press(&game, &input, BUTTON_JUMP, 1);
        glided = glided || game.player.gliding;
        sounded = sounded || heard(&game, SOUND_FAN_GLIDE);
        if (game.player.gliding) {
            fastest = game.player.body.vel.y > fastest ? game.player.body.vel.y : fastest;
        }
    }
    CHECK(glided && sounded && fastest <= FAN_GLIDE_FALL_SPEED + GRAVITY * TICK_DT);
    /* without the fan he falls as ever */
    game.player.lantern_is_fan = false;
    game.player.has_lantern = false;
    input_update(&input, BUTTON_JUMP);
    game.player.on_ground = false;
    game.player.body.vel.y = 200.0f;
    player_glide(&game.player, &input);
    CHECK(!game.player.gliding && game.player.body.vel.y > FAN_GLIDE_FALL_SPEED);
    game_free(&game);
}

static void test_the_fan_is_carried_on_and_kept_when_he_falls(void)
{
    Game game;
    arena(&game);
    give_fan(&game);
    const Carry carry = carry_of(&game);
    CHECK(carry.items.held == STAGE_ITEM_FAN);
    Game next;
    arena(&next);
    carry_apply(&next, &carry);
    CHECK(next.player.has_lantern && next.player.lantern_is_fan);
    game_free(&next);
    game_free(&game);
    /* a fall into the water leaves it in his hand */
    CHECK(game_init_stage(&game, VIEW, springs_stage(), 3u));
    const Vec2 rock = game.lantern_item.base;
    Input input = { 0, 0, 0 };
    game_place_player(&game, (Vec2){ rock.x, rock.y }, FACING_RIGHT);
    for (int i = 0; i < 90 && !game.player.has_lantern; i++) {
        press(&game, &input, BUTTON_DOWN, 1);
    }
    CHECK(game.player.has_lantern && game.player.lantern_is_fan && !game.lantern_item.active);
    steam_macaques_clear(&game.hotsprings.macaques);
    const int falls = game.water_falls;
    bool scalded = false;
    game.player.body.pos.y = WATER_SURFACE_Y + 6.0f;
    game.player.body.pos.x = game.hotsprings.pools.pools[0].x + 8.0f;
    for (int i = 0; i < 400 && game.water_falls == falls; i++) {
        press(&game, &input, 0, 1);
    }
    scalded = game.water_falls > falls && heard(&game, SOUND_SCALD_SPLASH);
    CHECK(scalded);
    press(&game, &input, 0, 240);
    CHECK(game.player.has_lantern && game.player.lantern_is_fan && !game.lantern_item.active);
    game_free(&game);
}

/* ---- the scenery ---- */

static void strike_at(Game *game, float x)
{
    game->player.body.pos.x = x - 18.0f;
    game->player.body.vel = (Vec2){ 0.0f, 0.0f };
    game->player.facing = FACING_RIGHT;
    game->player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game_update(game, &(Input){ 0 });
}

/* The stage as it is built, with nothing but his fists: the steam parts, all five monkeys are freed, and the lever inside draws the bamboo gate up. */
static void test_the_monkeys_are_freed_without_the_fan(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HOTSPRINGS, 0.5f);
    for (uint32_t seed = 1; seed <= 3; seed++) {
        static Game game;
        CHECK(game_init(&game, VIEW, seed * 977u, &params));
        game.claire.present = false;
        const int door = game.hotsprings.layout.cave_door_col;
        const int row = game.hotsprings.curtain.bottom_row;
        const int col = tilemap_is_solid(&game.map, door - 1, row) ? door - 2 : door - 1;
        game.player.body.pos = (Vec2){ (float)((col + 1) * TILE_SIZE) - game.player.body.size.x - 1.0f, (float)((row + 1) * TILE_SIZE) - game.player.body.size.y };
        Input input = { 0, 0, 0 };
        press(&game, &input, BUTTON_RIGHT, 20);
        CHECK(!game.hotsprings.curtain.open);                                        /* walking into it is not enough */
        for (int i = 0; i < 20 * TICKS_PER_SECOND && !game.hotsprings.gate.open; i++) {
            press(&game, &input, BUTTON_RIGHT | (i % 24 < 2 ? BUTTON_PUNCH : 0u), 1);
        }
        CHECK(game.hotsprings.curtain.open && villagers_freed(&game.villagers) == 5 && game.hotsprings.gate.open);
        game_free(&game);
    }
}

static void test_a_lever_draws_the_gate_up_and_another_calms_the_vents(void)
{
    Game game;
    arena(&game);
    Hotsprings *hot = &game.hotsprings;
    for (int row = 8; row < 12; row++) {
        tilemap_set(&game.map, 40, row, TILE_GATE);
    }
    hot->gate = (HotBarrier){ .present = true, .col = 40, .top_row = 8, .bottom_row = 11 };
    CHECK(valves_add(&hot->levers, (Vec2){ 420.0f, FLOOR_Y - 10.0f }, HOT_GATE_GROUP, true));
    CHECK(valves_add(&hot->levers, (Vec2){ 560.0f, FLOOR_Y - 10.0f }, HOT_VENT_GROUP, true));
    CHECK(hot_props_add(&hot->props, HPROP_LEVER, 420.0f, FLOOR_Y, 0));
    CHECK(steams_add(&hot->vents, (Vec2){ 700.0f, FLOOR_Y }, 0.0f, false));
    hot->vents.items[0].group = HOT_VENT_GROUP;
    for (int i = 0; i < 30; i++) {
        game_update(&game, &(Input){ 0 });
    }
    strike_at(&game, 420.0f);
    CHECK(hot->gate.open && hot->props.items[0].variant == 1);
    CHECK((hot->events & HOT_EVENT_GATE) && heard(&game, SOUND_BAMBOO_GATE) && heard(&game, SOUND_SPRING_LEVER) && puffs(&game) > 0);
    for (int i = 0; i < ticks_of(HOT_GATE_TIME); i++) {
        game_update(&game, &(Input){ 0 });
    }
    CHECK(tilemap_get(&game.map, 40, 11) == TILE_EMPTY);
    hot_barrier_open(hot, &hot->gate);                                               /* opening it twice, or what is not there, does nothing */
    hot_barrier_open(hot, &hot->curtain);
    CHECK(!hot->curtain.open);
    strike_at(&game, 560.0f);
    CHECK(hot->vents.items[0].shut > 0.0f);
    game_free(&game);
}

static void test_buns_and_charms_are_money_and_the_fog_lifts_at_the_lookout(void)
{
    Game game;
    arena(&game);
    Hotsprings *hot = &game.hotsprings;
    CHECK(hot_props_add(&hot->props, HPROP_BUN, 406.0f, FLOOR_Y - 8.0f, 0));
    const int money = game.money;
    game_update(&game, &(Input){ 0 });
    CHECK(game.money == money + COIN_VALUE * HOT_BUN_DOLLARS && !hot->props.items[0].active);
    CHECK(heard(&game, SOUND_BUN_COIN) && puffs(&game) > 0);
    CHECK(hot_props_add(&hot->props, HPROP_CHARM, game.player.body.pos.x + 6.0f, FLOOR_Y - 8.0f, 0));
    game_update(&game, &(Input){ 0 });
    CHECK(game.money == money + COIN_VALUE * (HOT_BUN_DOLLARS + HOT_CHARM_DOLLARS) && heard(&game, SOUND_SPRING_CHARM));
    CHECK(hot_fogs_add(&hot->pools, (Rect){ 420.0f, FLOOR_Y - 40.0f, 60.0f, 40.0f }));
    game.clear_ticks = 1;
    game_update_hot_scenery(&game);
    CHECK(hot->fog_clear[0] > 0.0f);
    game_free(&game);
}

static void test_the_pools_and_fogs_and_furniture_have_limits(void)
{
    static HotPoolField pools;
    static HotPropField props;
    hot_pools_clear(&pools);
    hot_props_clear(&props);
    hot_pools_clear(NULL);
    hot_props_clear(NULL);
    const Rect box = { 0.0f, 0.0f, 16.0f, 16.0f };
    CHECK(!hot_pools_add(NULL, box) && !hot_fogs_add(NULL, box) && !hot_props_add(NULL, HPROP_BUN, 0.0f, 0.0f, 0));
    for (int i = 0; i < MAX_HOT_POOLS; i++) {
        CHECK(hot_pools_add(&pools, box));
    }
    for (int i = 0; i < MAX_HOT_FOGS; i++) {
        CHECK(hot_fogs_add(&pools, box));
    }
    for (int i = 0; i < MAX_HOT_PROPS; i++) {
        CHECK(hot_props_add(&props, HPROP_BUN, 0.0f, 0.0f, 0));
    }
    CHECK(!hot_pools_add(&pools, box) && !hot_fogs_add(&pools, box) && !hot_props_add(&props, HPROP_BUN, 0.0f, 0.0f, 0));
}

/* ---- heard and seen ---- */

static void test_every_creature_and_hazard_of_the_springs_has_its_sound_and_its_puff(void)
{
    static const struct { int who; unsigned event; SoundId sound; } k_cues[] = {
        { 0, MACAQUE_EVENT_STEP, SOUND_MACAQUE_STEP }, { 0, MACAQUE_EVENT_HOP, SOUND_MACAQUE_HOP }, { 0, MACAQUE_EVENT_LAND, SOUND_MACAQUE_LAND },
        { 0, MACAQUE_EVENT_ADJUST, SOUND_MACAQUE_ADJUST }, { 0, MACAQUE_EVENT_STRUCK, SOUND_MACAQUE_HIT }, { 0, MACAQUE_EVENT_FROZEN, SOUND_ICE_FREEZE }, { 0, MACAQUE_EVENT_THAWED, SOUND_ICE_THAW },
        { 1, WISP_EVENT_WHISTLE, SOUND_WISP_WHISTLE }, { 1, WISP_EVENT_BURST, SOUND_WISP_BURST }, { 1, WISP_EVENT_STRUCK, SOUND_WISP_HIT }, { 1, WISP_EVENT_FROZEN, SOUND_ICE_FREEZE },
        { 2, TOAD_EVENT_GURGLE, SOUND_TOAD_GURGLE }, { 2, TOAD_EVENT_SPIT, SOUND_TOAD_SPIT }, { 2, TOAD_EVENT_HOP, SOUND_TOAD_HOP }, { 2, TOAD_EVENT_LAND, SOUND_TOAD_LAND },
        { 2, TOAD_EVENT_HURT, SOUND_TOAD_HURT }, { 2, TOAD_EVENT_STRUCK, SOUND_TOAD_HIT }, { 2, TOAD_EVENT_THAWED, SOUND_ICE_THAW },
        { 3, GEYSER_EVENT_BUBBLE, SOUND_SPRING_BUBBLE }, { 3, GEYSER_EVENT_ERUPT, SOUND_SPRING_ERUPT }, { 4, STEAM_EVENT_HISS, SOUND_VENT_HISS }, { 4, STEAM_EVENT_BURST, SOUND_VENT_PUFF },
        { 5, ICICLE_EVENT_SHAKE, SOUND_DRIP_SHAKE }, { 5, ICICLE_EVENT_SHATTER, SOUND_DRIP_SHATTER }, { 6, SPIKE_EVENT_HIT, SOUND_ROCK_SPIKE },
    };
    for (size_t c = 0; c < sizeof k_cues / sizeof k_cues[0]; c++) {
        Game game;
        arena(&game);
        Hotsprings *hot = &game.hotsprings;
        const float x = 420.0f;
        const unsigned e = k_cues[c].event;
        switch (k_cues[c].who) {
        case 0: CHECK(steam_macaques_add(&hot->macaques, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u)); hot->macaques.items[0].events = (uint8_t)e; break;
        case 1: CHECK(kettle_wisps_add(&hot->wisps, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u)); hot->wisps.items[0].events = (uint8_t)e; break;
        case 2: CHECK(geyser_toads_add(&hot->toads, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 1u)); hot->toads.items[0].events = (uint16_t)e; break;
        case 3: CHECK(geysers_add(&hot->geysers, x, FLOOR_Y, 0.0f)); hot->geysers.items[0].events = (uint8_t)e; break;
        case 4: CHECK(steams_add(&hot->vents, (Vec2){ x, FLOOR_Y }, 0.0f, false)); hot->vents.items[0].events = (uint8_t)e; break;
        case 5: CHECK(icicles_add(&hot->drips, x, FLOOR_Y - 60.0f, true, 0)); hot->drips.items[0].events = (uint8_t)e; break;
        default: CHECK(spikes_add(&hot->spikes, (Vec2){ x, FLOOR_Y }, 1, 0)); hot->spikes.items[0].events = (uint8_t)e; break;
        }
        CHECK(heard(&game, k_cues[c].sound));
        const bool shows = (k_cues[c].who == 0 && (e == MACAQUE_EVENT_STRUCK || e == MACAQUE_EVENT_LAND)) || (k_cues[c].who == 1 && (e == WISP_EVENT_BURST || e == WISP_EVENT_STRUCK)) ||
                           (k_cues[c].who == 2 && (e == TOAD_EVENT_HURT || e == TOAD_EVENT_STRUCK || e == TOAD_EVENT_HOP || e == TOAD_EVENT_LAND)) || (k_cues[c].who == 5 && e == ICICLE_EVENT_SHATTER);
        if (shows) {
            CHECK(puffs(&game) > 0);
        }
        game_free(&game);
    }
    Game game;
    arena(&game);
    game.hotsprings.toads.splashes[0] = (ToadSplash){ true, { 420.0f, FLOOR_Y }, 0.0f };
    CHECK(heard(&game, SOUND_TOAD_SPLASH) && puffs(&game) > 0);
    game.hotsprings.toads.splashes[0].active = false;
    game.hotsprings.curtain = (HotBarrier){ .present = true, .col = 27, .top_row = 8, .bottom_row = 11 };
    game.hotsprings.events = HOT_EVENT_CURTAIN;
    CHECK(puffs(&game) > 0);
    game_free(&game);
}

static void test_the_planks_and_the_monkeys_sound_like_bamboo_and_monkeys(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW, springs_stage(), 4u));
    CHECK(game.thin_ice.count > 0);
    game_place_player(&game, (Vec2){ (float)(game.hotsprings.layout.cave_first * TILE_SIZE), 12.0f * TILE_SIZE }, FACING_RIGHT);
    game.camera.x = game.player.body.pos.x - 200.0f;
    ThinPatch *patch = &game.thin_ice.items[0];
    game.camera.x = (float)(patch->col * TILE_SIZE) - 200.0f;
    game.player.body.pos.x = (float)(patch->col * TILE_SIZE);
    patch->events = THIN_ICE_EVENT_CRACK;
    CHECK(heard(&game, SOUND_PLANK_CREAK) && puffs(&game) > 0);
    patch->events = THIN_ICE_EVENT_BREAK;
    CHECK(heard(&game, SOUND_PLANK_BREAK));
    patch->events = 0;
    Villager *monkey = &game.villagers.items[0];
    game.player.body.pos.x = monkey->feet.x;
    game.camera.x = monkey->feet.x - 200.0f;
    monkey->events = VILLAGER_EVENT_CRACK;
    CHECK(heard(&game, SOUND_MONKEY_CRACK) && puffs(&game) > 0);
    monkey->events = VILLAGER_EVENT_FREED;
    CHECK(heard(&game, SOUND_MONKEY_FREED));
    monkey->events = VILLAGER_EVENT_CHEER;
    CHECK(heard(&game, SOUND_MONKEY_CHEER));
    monkey->events = 0;
    game.villagers.reward_event = true;
    CHECK(heard(&game, SOUND_MONKEYS_FREED));
    game_free(&game);
}

static void test_the_marimba_boils_over_in_the_geyser_field_and_on_the_cliffs(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW, springs_stage(), 4u));
    const HotLayout *lay = &game.hotsprings.layout;
    const struct { int col; MusicTrack track; } k_places[] = {
        { 6, MUSIC_TRACK_HOTSPRINGS }, { lay->terraces_first + 4, MUSIC_TRACK_HOTSPRINGS }, { lay->geysers_first + 4, MUSIC_TRACK_HOTSPRINGS_BOIL },
        { lay->cave_first + 2, MUSIC_TRACK_HOTSPRINGS }, { lay->cliffs_first + 4, MUSIC_TRACK_HOTSPRINGS_BOIL }, { lay->exit_first + 4, MUSIC_TRACK_HOTSPRINGS },
    };
    for (size_t i = 0; i < sizeof k_places / sizeof k_places[0]; i++) {
        game.player.body.pos.x = (float)(k_places[i].col * TILE_SIZE);
        CHECK(music_track_for_game(&game) == k_places[i].track);
    }
    game_free(&game);
}

/* Every part of a real level run with him in it: the rules of the springs go round. */
static void test_the_rules_run_all_along_a_real_level(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW, springs_stage(), 6u));
    for (int col = 8; col < game.goal_col - 20; col += 12) {
        int row = 2;
        while (row < game.map.rows - 1 && !tilemap_is_support(&game.map, col, row)) {
            row++;
        }
        game_place_player(&game, (Vec2){ (float)(col * TILE_SIZE) + 8.0f, (float)(row * TILE_SIZE) }, FACING_RIGHT);
        for (int i = 0; i < 90; i++) {
            game_update(&game, &(Input){ 0 });
        }
    }
    CHECK(game.hotsprings.present);
    game_free(&game);
}

void test_hotsprings(void)
{
    test_the_stage_is_laid_in_the_order_of_the_level_flow_and_is_fair();
    test_a_toad_sits_and_hops_only_where_its_whole_body_fits();
    test_nothing_of_the_springs_hangs_in_open_air();
    test_the_same_seed_lays_the_same_springs();
    test_a_macaque_scampers_turns_at_edges_and_walls_hops_and_pushes_its_towel_up();
    test_a_macaque_is_frozen_thawed_struck_and_flung_and_the_field_has_its_limits();
    test_a_wisp_drifts_whistles_at_him_blows_a_cone_and_drifts_on();
    test_a_wisp_is_frozen_thawed_struck_and_flung_and_placed();
    test_a_toad_swells_spits_an_arc_that_scalds_and_hops_to_its_other_pool();
    test_a_toad_takes_two_blows_unless_it_is_frozen();
    test_everything_that_hurts_in_the_springs_shoves_him();
    test_thrown_canes_and_snowballs_strike_the_springs_creatures();
    test_he_takes_the_fan_from_its_rock_and_hears_it();
    test_a_tap_blows_a_short_gust_and_a_hold_a_gale_across_the_screen();
    test_the_gust_blows_balls_globs_logs_and_the_curtain();
    test_jump_held_in_the_air_opens_the_fan_and_he_glides();
    test_the_fan_is_carried_on_and_kept_when_he_falls();
    test_the_monkeys_are_freed_without_the_fan();
    test_a_lever_draws_the_gate_up_and_another_calms_the_vents();
    test_buns_and_charms_are_money_and_the_fog_lifts_at_the_lookout();
    test_the_pools_and_fogs_and_furniture_have_limits();
    test_every_creature_and_hazard_of_the_springs_has_its_sound_and_its_puff();
    test_the_planks_and_the_monkeys_sound_like_bamboo_and_monkeys();
    test_the_marimba_boils_over_in_the_geyser_field_and_on_the_cliffs();
    test_the_rules_run_all_along_a_real_level();
}
