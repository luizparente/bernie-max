/*
 * test_every_state_draw.c - Every creature in every one of its states, whole and in the ice, on the screen and off it: it is painted where it is seen and nothing is painted where it
 * is not. Then the states of the hazards, items and pieces no other scene shows.
 */
#include <SDL.h>
#include <string.h>

#include "sdl_check.h"

#include "core/config.h"
#include "render/draw_archers.h"
#include "render/draw_avalanche.h"
#include "render/draw_barrels.h"
#include "render/draw_bell_ring.h"
#include "render/draw_bow.h"
#include "render/draw_catapults.h"
#include "render/draw_chime_ring.h"
#include "render/draw_clock_doors.h"
#include "render/draw_clock_mice.h"
#include "render/draw_debris.h"
#include "render/draw_drawbridges.h"
#include "render/draw_falls_floes.h"
#include "render/draw_falls_props.h"
#include "render/draw_fireball.h"
#include "render/draw_fort_movers.h"
#include "render/draw_halls_balustrade.h"
#include "render/draw_halls_beams.h"
#include "render/draw_halls_fairies.h"
#include "render/draw_halls_mirrors.h"
#include "render/draw_halls_props.h"
#include "render/draw_harpoon.h"
#include "render/draw_harpoon_steps.h"
#include "render/draw_hot_drips.h"
#include "render/draw_hot_fog.h"
#include "render/draw_hot_props.h"
#include "render/draw_hot_rocks.h"
#include "render/draw_hotsprings_peek.h"
#include "render/draw_ledge_cracks.h"
#include "render/draw_map_caption.h"
#include "render/draw_mine_cart.h"
#include "render/draw_mine_exit.h"
#include "render/draw_miner_torch.h"
#include "render/draw_miners.h"
#include "render/draw_movers.h"
#include "render/draw_portcullises.h"
#include "render/draw_reins.h"
#include "render/draw_rollers.h"
#include "render/draw_seals.h"
#include "render/draw_sleds.h"
#include "render/draw_snow_monkeys.h"
#include "render/draw_sunlight_mirror.h"
#include "render/draw_swordsmen.h"
#include "render/draw_tiles.h"
#include "render/draw_travelers.h"
#include "render/draw_whip_lash.h"
#include "render/draw_wreck_mine_exit.h"
#include "render/draw_wreck_props.h"
#include "render/hot_frame.h"
#include "render/clock_art.h"
#include "render/backdrop_clocktower.h"
#include "render/backdrop_falls.h"
#include "render/backdrop_halls.h"
#include "render/backdrop_hotsprings.h"
#include "render/backdrop_mine.h"
#include "render/backdrop_pass.h"
#include "render/backdrop_stables.h"
#include "render/backdrop_wreck.h"
#include "render/draw_wanderers.h"
#include "render/draw_fan.h"
#include "render/skeleton_parts.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/sprites.h"
#include "render/draw_brutes.h"
#include "render/draw_cannoneers.h"
#include "render/draw_cog_beetles.h"
#include "render/draw_courtiers.h"
#include "render/draw_crows.h"
#include "render/draw_cuckoos.h"
#include "render/draw_gargoyles.h"
#include "render/draw_geyser_toads.h"
#include "render/draw_glass_sentinels.h"
#include "render/draw_golems.h"
#include "render/draw_gremlins.h"
#include "render/draw_ice_knights.h"
#include "render/draw_kettle_wisps.h"
#include "render/draw_kite_scouts.h"
#include "render/draw_parrots.h"
#include "render/draw_piranhas.h"
#include "render/draw_prism_sprites.h"
#include "render/draw_scarecrows.h"
#include "render/draw_scuttlers.h"
#include "render/draw_swoopers.h"
#include "render/draw_troopers.h"
#include "render/draw_walruses.h"
#include "render/draw_steam_macaques.h"
#include "ui/worldmap.h"
#include "world/game.h"

#define VIEW_W 398
#define VIEW_H SCREEN_H
#define FLOOR  (12 * TILE_SIZE)

static SDL_Surface *surface;
static SDL_Renderer *r;
static SpriteSheet sheet;
static Game g;

static void clear(void)
{
    SDL_SetRenderDrawColor(r, 14, 22, 54, 255);
    SDL_RenderClear(r);
}

/* Pixels that are not the empty sky. */
static int ink(void)
{
    SDL_RenderFlush(r);
    int n = 0;
    for (int i = 0; i < VIEW_W * VIEW_H; i++) {
        n += (((const Uint32 *)surface->pixels)[i] & 0xffffffu) != 0x0e1636u ? 1 : 0;
    }
    return n;
}

/* A bare stage with every place switched on, so whatever is put on it is drawn. */
static void fresh(void)
{
    tilemap_free(&g.map);
    memset(&g, 0, sizeof g);
    CHECK(tilemap_init(&g.map, 80, 14));
    for (int col = 0; col < g.map.cols; col++) {
        tilemap_set(&g.map, col, 12, TILE_GROUND);
    }
    g.pass.present = g.mine.present = g.fort.present = g.falls.present = g.wreck.present = true;
    g.clocktower.present = g.hotsprings.present = g.halls.present = g.stables.present = true;
}

/* One creature, stood at x = 200, through all its states at several moments, then in the ice, then far off the screen. */
#define EVERY_STATE(one, last, iced, draw)                                                            \
    do {                                                                                          \
        fresh();                                                                                  \
        (one).active = true;                                                                      \
        (one).body.size = (Vec2){ 16.0f, 20.0f };                                                 \
        (one).body.pos = (Vec2){ 200.0f, (float)FLOOR - 20.0f };                                  \
        (one).facing = -1;                                                                        \
        int seen_ = 0;                                                                            \
        for (int state_ = 0; state_ <= (int)(last); state_++) {                                    \
            (one).state = state_;                                                                 \
            for (int moment_ = 0; moment_ < 12; moment_++) {                                       \
                (one).timer = 0.11f * (float)moment_;                                             \
                clear();                                                                          \
                draw;                                                                             \
                seen_ += ink() > 0 ? 1 : 0;                                                       \
            }                                                                                     \
        }                                                                                         \
        CHECK(seen_ > 0);                                                                         \
        (one).state = (iced);                                                                     \
        (one).frozen = 2.0f;                                                                      \
        clear();                                                                                  \
        draw;                                                                                     \
        CHECK(ink() > 0);                                                                         \
        (one).frozen = 0.0f;                                                                      \
        (one).body.pos.x = 3000.0f;                                                               \
        clear();                                                                                  \
        draw;                                                                                     \
        CHECK(ink() == 0);                                                                        \
    } while (0)

static void test_every_creature_in_every_state(void)
{
    EVERY_STATE(g.stables.brutes.items[0], BRUTE_FLUNG, 0, draw_brutes(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.wreck.cannoneers.items[0], CANNONEER_FLUNG, 0, draw_cannoneers(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.clocktower.beetles.items[0], BEETLE_FLUNG, 0, draw_cog_beetles(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.halls.courtiers.items[0], COURTIER_FLUNG, 0, draw_courtiers(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.stables.crows.items[0], CROW_FLUNG, 0, draw_crows(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.clocktower.cuckoos.items[0], CUCKOO_FLUNG, CUCKOO_FLUNG - 1, draw_cuckoos(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.clocktower.gargoyles.items[0], GARGOYLE_FLUNG, 0, draw_gargoyles(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.hotsprings.toads.items[0], TOAD_FLUNG, 0, draw_geyser_toads(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.halls.sentinels.items[0], SENTINEL_FLUNG, 0, draw_glass_sentinels(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.mine.golems.items[0], GOLEM_FLUNG, 0, draw_golems(r, &sheet, &g, 0, VIEW_W, 0.3f));
    EVERY_STATE(g.mine.gremlins.items[0], GREMLIN_FLUNG, 0, draw_gremlins(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.fort.knights.items[0], KNIGHT_FLUNG, 0, draw_ice_knights(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.hotsprings.wisps.items[0], WISP_FLUNG, 0, draw_kettle_wisps(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.fort.kites.items[0], KITE_FLUNG, 0, draw_kite_scouts(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.wreck.parrots.items[0], PARROT_FLUNG, 0, draw_parrots(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.falls.piranhas.items[0], PIRANHA_FLUNG, PIRANHA_LEAPING, draw_piranhas(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.halls.prisms.items[0], PRISM_FLUNG, 0, draw_prism_sprites(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.stables.scarecrows.items[0], SCARECROW_FLUNG, 0, draw_scarecrows(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.wreck.scuttlers.items[0], SCUTTLER_FLUNG, 0, draw_scuttlers(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.mine.swoopers.items[0], SWOOPER_FLUNG, 0, draw_swoopers(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.falls.troopers.items[0], TROOPER_FLUNG, 0, draw_troopers(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.falls.walruses.items[0], WALRUS_FLUNG, 0, draw_walruses(r, &sheet, &g, 0, VIEW_W));
    EVERY_STATE(g.hotsprings.macaques.items[0], MACAQUE_FLUNG, 0, draw_steam_macaques(r, &sheet, &g, 0, VIEW_W));
}

/* `draw` at moments across `seconds`: `n` counts those that painted anything. */
#define SEEN(seconds, n, draw)                                           \
    do {                                                                 \
        for (float time = 0.0f; time < (seconds); time += 0.05f) {       \
            clear();                                                     \
            draw;                                                        \
            (n) += ink() > 0 ? 1 : 0;                                    \
        }                                                                \
    } while (0)
#define BLANK(draw) do { clear(); draw; CHECK(ink() == 0); } while (0)
#define PAINTS(draw) do { clear(); draw; CHECK(ink() > 0); } while (0)

/* The captives of every kind: caged (or in ice), cracking and free, every colouring. */
static void test_every_captive_in_every_state(void)
{
    fresh();
    Villager *v = &g.villagers.items[0];
    for (int variant = 0; variant < VILLAGER_VARIANTS; variant++) {
        for (int state = VILLAGER_ICED; state <= VILLAGER_FREE; state++) {
            for (float timer = 0.0f; timer < 8.0f; timer += 0.031f) {
                *v = (Villager){ .active = true, .state = (VillagerState)state, .feet = { 200.0f, (float)FLOOR }, .variant = variant, .timer = timer };
                clear();
                draw_seals(r, &sheet, &g, 0, VIEW_W, timer);
                CHECK(ink() > 0);
                draw_travelers(r, &sheet, &g, 0, VIEW_W, timer);
                draw_miners(r, &sheet, &g, 0, VIEW_W, timer);
                draw_snow_monkeys(r, &sheet, &g, 0, VIEW_W, timer);
                draw_clock_mice(r, &sheet, &g, 0, VIEW_W, timer);
                draw_miner_at(r, &sheet, v, 200, FLOOR, timer);
            }
        }
    }
}

/* What a stage's painter does when the stage is not this one, and what is off the screen: nothing. */
static void test_nothing_is_painted_for_another_stage(void)
{
    fresh();
    g.wreck.present = g.fort.present = g.falls.present = g.mine.present = false;
    BLANK(draw_barrels(r, &sheet, &g, 0, VIEW_W, 0.0f));
    BLANK(draw_catapults(r, &sheet, &g, 0, VIEW_W, 0.0f));
    BLANK(draw_drawbridges(r, &sheet, &g, 0, VIEW_W, 0.0f));
    BLANK(draw_falls_floes(r, &sheet, &g, 0, VIEW_W, 0.0f));
    BLANK(draw_fort_movers(r, &sheet, &g, 0, VIEW_W, 0.0f));
    BLANK(draw_portcullises(r, &sheet, &g, 0, VIEW_W, 0.0f));
    BLANK(draw_mine_daylight(r, &g, 0, VIEW_W, 0.0f));
    BLANK(draw_mine_cart_back(r, &g, (MineRider){ 0 }, 0, 0.0f));
    fresh();
    g.wreck.barrels.items[0] = (Barrel){ .active = true, .state = BARREL_ROLLING };
    g.wreck.barrels.items[0].body.pos = (Vec2){ 3000.0f, 100.0f };
    BLANK(draw_barrels(r, &sheet, &g, 0, VIEW_W, 0.0f));
    g.pass.avalanche.items[0] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .pos = { 3000.0f, 100.0f } };
    BLANK(draw_avalanche(r, &sheet, &g, 0, VIEW_W));
    g.halls.props.items[0] = (HallsProp){ .active = true, .kind = QPROP_COIN, .x = 3000.0f, .y = 100.0f, .w = 8.0f, .h = 8.0f };
    BLANK(draw_halls_fairies(r, &sheet, &g, 0, VIEW_W, 0.0f));
    g.hotsprings.spikes.items[0] = (Spike){ .active = true, .feet = { 3000.0f, (float)FLOOR }, .tiles = 2 };
    BLANK(draw_hot_rocks(r, &g, 0, VIEW_W));
    BLANK(draw_chime_ring_at(r, 100, FLOOR, 0.0f));
    BLANK(draw_halls_balustrade(r, 10, FLOOR, TILE_SIZE - 1, 0, BALUSTRADE_LEVEL));
    BLANK(draw_whip_lash(r, 10, 10, 10, 10, 1.0f, 0.0f, false));
    BLANK(draw_hotsprings_peek(NULL, NULL, 0, FLOOR, 0.0f));
    BLANK(hot_art_draw(r, NULL, NULL, 10, 10, false, 0u));
    BLANK(hot_frame_stamp(NULL, NULL, 0, 0, 0));
    BLANK(clock_art_stamp(NULL, NULL, 0, 0, 0, 1));
    BLANK(draw_sun_beam(r, &sheet, NULL, 0, false, 0.0f));
}

static void test_a_backdrop_is_not_built_for_a_screen_too_narrow(void)
{
    const int narrow = MIN_SCREEN_W - 1;
    static ClockBackdrop clocktower; static FallsBackdrop falls; static HallsBackdrop halls; static HotspringsBackdrop springs;
    static MineBackdrop mine; static PassBackdrop pass; static StablesBackdrop stables; static WreckBackdrop wreck;
    CHECK(!backdrop_clocktower_create(&clocktower, r, narrow) && !backdrop_falls_create(&falls, r, narrow) && !backdrop_halls_create(&halls, r, narrow));
    CHECK(!backdrop_hotsprings_create(&springs, r, narrow) && !backdrop_mine_create(&mine, r, narrow) && !backdrop_pass_create(&pass, r, narrow));
    CHECK(!backdrop_stables_create(&stables, r, narrow) && !backdrop_wreck_create(&wreck, r, narrow));
}

static void test_the_hazards_in_their_states(void)
{
    static Fx fx;
    fx_init(&fx, VIEW_W, 3u);
    fresh();
    for (int i = 0; i < 2; i++) {
        g.pass.archers.arrows[i] = (Arrow){ .active = true, .pos = { 150.0f + 20.0f * (float)i, 100.0f }, .vel = { 90.0f, 10.0f } };
    }
    PAINTS(draw_archers(r, &sheet, &g, 0, VIEW_W));
    ArcherField *archers = &g.pass.archers;
    CHECK(archers_add(archers, (Vec2){ 200.0f, (float)FLOOR }, FACING_LEFT, 1u));
    PAINTS(draw_archers(r, &sheet, &g, 0, VIEW_W));
    g.pass.avalanche.items[0] = (Snowball){ .active = true, .state = SNOWBALL_WARNING, .timer = SNOWBALL_WARN_TIME, .pos = { 300.0f, 100.0f } };
    PAINTS(draw_avalanche_warning(r, &g, VIEW_W));
    g.pass.avalanche.sled_count = 1;
    g.pass.avalanche.sleds[0].col = 10;
    g.pass.avalanche.sleds[0].cols = 3;
    tilemap_set(&g.map, 10, 8, TILE_ROCK);
    PAINTS(draw_sleds(r, &sheet, &g, 0, VIEW_W));
    g.thin_ice.count = 1;
    tilemap_set(&g.map, 12, 10, TILE_THIN_ICE);
    g.thin_ice.items[0] = (ThinPatch){ .col = 12, .cols = 3, .clock = 0.9f, .seconds = 1.0f, .origin_col = 12 };
    PAINTS(draw_ledge_cracks(r, &g, 0, VIEW_W, 0.0f));
    g.thin_ice.items[0].col = 40;                                   /* no ice in that column: nothing to crack */
    BLANK(draw_ledge_cracks(r, &g, 0, VIEW_W * 2, 0.0f));
    g.wreck.cannoneers.balls[0] = (Cannonball){ .active = true, .pos = { 200.0f, 100.0f } };
    PAINTS(draw_cannoneers(r, &sheet, &g, 0, VIEW_W));
    g.halls.beam_count = 1;
    g.halls.beams[0] = (HallsBeam){ .x = 100.0f, .y = 100.0f, .length = 64, .pulsing = true };
    int lit = 0;
    for (float at = 0.0f; at < HALLS_BEAM_ON_TIME + HALLS_BEAM_OFF_TIME; at += 0.05f) {
        g.halls.clock = at;
        SEEN(0.3f, lit, draw_halls_beams(r, &sheet, &g, 0, VIEW_W, time));
    }
    g.harpoon_steps.items[0] = (HarpoonStep){ .active = true, .age = HARPOON_STEP_TIME - 0.3f, .col = 10, .row = 8 };
    int stepped = 0;
    SEEN(0.5f, stepped, draw_harpoon_steps(r, &sheet, &g, 0, VIEW_W, time));
    CHECK(lit > 0 && stepped > 0);
    for (float timer = 0.0f; timer < 4.0f; timer += 0.02f) {
        g.hotsprings.drips.items[0] = (Icicle){ .active = true, .state = ICICLE_SHATTERED, .x = 200.0f, .top = 20.0f, .timer = timer };
        draw_hot_drips(r, &g, 0, VIEW_W, timer);
        g.hotsprings.drips.items[0].state = ICICLE_HANGING;
        draw_hot_drips(r, &g, 0, VIEW_W, timer);
    }
    g.stables.brutes.items[0] = (Brute){ .active = true, .state = BRUTE_PLODDING };
    g.stables.brutes.items[0].body = (Body){ .pos = { 200.0f, 150.0f }, .size = { 16.0f, 20.0f } };
    for (int state = BRUTE_PLODDING; state <= BRUTE_FLUNG; state++) {
        g.stables.brutes.items[0].state = (BruteState)state;
        for (float timer = 0.0f; timer < 3.0f; timer += 0.02f) {
            g.stables.brutes.items[0].timer = timer;
            draw_brutes(r, &sheet, &g, 0, VIEW_W);
        }
    }
    for (int kind = 0; kind < 3; kind++) {
        g.workshop.rollers.items[0] = (Roller){ .active = true, .kind = kind, .spin = 0.4f };
        g.workshop.rollers.items[0].body = (Body){ .pos = { 200.0f, 100.0f }, .size = { 14.0f, 14.0f } };
        PAINTS(draw_rollers(r, &sheet, &g, 0, VIEW_W, 0.0f));
    }
    for (int kind = 0; kind < MOVER_KIND_COUNT; kind++) {
        g.workshop.movers.items[0] = (Mover){ .active = true, .kind = (MoverKind)kind, .pos = { 200.0f, 100.0f }, .width = 48.0f, .from = { 200.0f, 100.0f }, .to = { 240.0f, 100.0f } };
        PAINTS(draw_movers(r, &sheet, &g, 0, VIEW_W, 0.3f));
    }
}

static void test_every_still_piece(void)
{
    fresh();
    for (int kind = 0; kind < QPROP_KIND_COUNT; kind++) {
        g.halls.props.items[0] = (HallsProp){ .active = true, .kind = (HallsPropKind)kind, .x = 200.0f, .y = 150.0f, .w = 40.0f, .h = 40.0f };
        clear();
        draw_halls_props(r, &sheet, &g, 0, VIEW_W, 0.3f);
        draw_halls_mirrors(r, &sheet, &g, 0, VIEW_W, 0.3f);
    }
    for (int kind = 0; kind < WPROP_KIND_COUNT; kind++) {
        const WreckProp prop = { .kind = (WreckPropKind)kind, .x = 200.0f, .y = 150.0f };
        clear();
        draw_wreck_prop_at(r, &sheet, &prop, 200, 150, 0.3f);
    }
    const HotProp odd = { .kind = HPROP_KIND_COUNT };
    BLANK(draw_hotsprings_prop_at(r, &sheet, &odd, 200, 150, 0.3f));
    for (int kind = 0; kind < FPROP_KIND_COUNT; kind++) {
        g.falls.props.items[0] = (FallsProp){ .active = true, .kind = (FallsPropKind)kind, .x = 200.0f, .floor_y = 150.0f };
        clear();
        draw_falls_props(r, &sheet, &g, 0, VIEW_W, 0.3f);
    }
    for (int col = 0; col < g.map.cols; col++) {                   /* a column under tiles so the painters have a floor to find */
        tilemap_set(&g.map, col, 12, TILE_EMPTY);
    }
    g.has_goal = true;
    g.wreck.present = true;
    PAINTS(draw_wreck_mine_exit(r, &sheet, &g, 0, VIEW_W, 0.0f));
}

/* Every block of every stage, standing and in pieces. */
static void test_every_tile_of_every_stage(void)
{
    static Fx fx;
    static DebrisPool pool;
    fx_init(&fx, VIEW_W, 3u);
    fresh();
    for (int type = TILE_EMPTY + 1; type < TILE_TYPE_COUNT; type++) {
        tilemap_set(&g.map, type, 6, (TileType)type);
        tilemap_set(&g.map, type, 9, (TileType)type);
        tilemap_set(&g.map, type, 10, (TileType)type);
        pool.items[type] = (Debris){ .active = true, .tile = (TileType)type, .pos = { 16.0f * (float)type, 100.0f } };
    }
    for (int theme = 0; theme <= (int)LEVEL_THEME_CATACOMBS; theme++) {
        PAINTS(draw_tiles(r, &sheet, &fx, &g.map, 0, VIEW_W, 0.0f, (LevelTheme)theme));
        PAINTS(draw_debris(r, &sheet, &pool, &fx, 0, (LevelTheme)theme));
    }
}

static void test_what_he_holds_and_casts(void)
{
    static Fx fx;
    fx_init(&fx, VIEW_W, 3u);
    fresh();
    Player *p = &g.player;
    p->body = (Body){ .pos = { 100.0f, 150.0f }, .size = { 12.0f, 22.0f } };
    p->facing = FACING_RIGHT;
    p->has_lantern = true;
    p->lantern_is_harpoon = true;
    p->cannon_charging = true;
    p->cannon_charge = 100.0f;
    PAINTS(draw_held_harpoon(r, &sheet, &g, 0, 0.3f));
    p->lantern_is_harpoon = false;
    p->lantern_is_torch = true;
    p->lantern_cast = true;
    PAINTS(draw_held_torch(r, &sheet, p, 0, 0.3f));
    int flames = 0;
    SEEN(0.3f, flames, paint_torch_flame(r, 100, 100, 1, 12, time, 0.0f));
    CHECK(flames > 0);
    g.fireball = (Fireball){ .kind = FIREBALL_LASSO, .state = FIREBALL_FLARE, .dir = 1, .pos = { 100.0f + REINS_LASSO_RANGE_PX, 150.0f } };
    PAINTS(draw_lasso(r, &sheet, &g, 0, 0.3f));
    g.fireball.state = FIREBALL_FLYING;
    PAINTS(draw_lasso(r, &sheet, &g, 0, 0.3f));
    g.fireball = (Fireball){ .kind = FIREBALL_SUNBEAM, .state = FIREBALL_FLYING, .dir = 1, .pos = { 160.0f, 150.0f } };
    g.fireball.sun.count = 3;
    for (int i = 0; i < 3; i++) {
        g.fireball.sun.point[i] = (Vec2){ 100.0f + 50.0f * (float)i, 150.0f - 20.0f * (float)(i % 2) };
    }
    PAINTS(draw_fireball(r, &sheet, &g, &fx, 0, 0.3f));
    g.fireball = (Fireball){ .kind = FIREBALL_ARROW, .state = FIREBALL_FLYING, .dir = 1, .pos = { 100.0f, 150.0f } };
    for (int tick = 0; tick < 12; tick++) {
        g.fireball.pos.x += 7.0f;
        fx_update(&fx, &g);
    }
    PAINTS(draw_bow_arrow(r, &sheet, &g, &fx, 0, 0.3f));
}

static const MapNode k_nodes[] = {
    { 0, 128, 110 },    /* 0: the middle */
    { 1, 60, 110 },     /* 1: left */
    { 2, 196, 110 },    /* 2: right */
    { 3, 128, 70 },     /* 3: up */
    { 4, 128, 150 },    /* 4: down */
    { 5, 128, 150 },    /* 5: the same spot as 4 */
};
static const MapPath k_paths[] = { { 1, 0 }, { 0, 2 }, { 3, 0 }, { 0, 4 }, { 4, 5 } };
static const WorldDef k_world = { "cross", "CROSS", k_nodes, 6, k_paths, 5, 0, NULL, 0 };

static void test_a_stage_not_built_says_so_on_the_map(void)
{
    static Stage stages[64];
    const StageList real = stage_list();
    for (int i = 0; i < real.count && i < 64; i++) {
        stages[i] = real.stages[i];
        stages[i].coming_soon = true;
    }
    const StageList soon = { stages, real.count };
    static WorldMap map;
    Progress progress;
    progress_init(&progress);
    CHECK(worldmap_init(&map, &k_world, &soon, &progress, VIEW_W));
    PAINTS(draw_map_caption(r, &map, 0.0f));
    worldmap_free(&map);
}

/* The corners: the last few states and places nothing else puts on the screen. */
static void test_the_corners(void)
{
    static Fx fx;
    fx_init(&fx, VIEW_W, 3u);
    fresh();
    g.pass.archers.stuck[0] = (StuckArrow){ .active = true, .pos = { 100.0f, 150.0f }, .angle = 1.0f };
    PAINTS(draw_archers(r, &sheet, &g, 0, VIEW_W));
    CHECK(archers_add(&g.pass.archers, (Vec2){ 200.0f, (float)FLOOR }, FACING_LEFT, 1u));
    CHECK(swordsmen_add(&g.pass.swordsmen, (Vec2){ 250.0f, (float)FLOOR }, FACING_LEFT));
    CHECK(wanderers_add(&g.pass.wanderers, (Vec2){ 150.0f, (float)FLOOR }, FACING_RIGHT, false));
    CHECK(swoopers_add(&g.mine.swoopers, 300.0f, 32.0f, FACING_LEFT));
    for (int state = 0; state < 8; state++) {
        for (float t = 0.0f; t < 2.0f; t += 0.03f) {
            g.pass.archers.items[0].state = (ArcherState)(state % (ARCHER_DRAWING + 1));
            g.pass.archers.items[0].timer = t;
            g.pass.swordsmen.items[0].state = (SwordsmanState)(state % (SWORDSMAN_COLLAPSED + 1));
            g.pass.swordsmen.items[0].timer = t;
            g.pass.swordsmen.items[0].walk_distance = 40.0f * t;
            g.pass.wanderers.items[0].state = (WandererState)(state % (WANDERER_COLLAPSED + 1));
            g.pass.wanderers.items[0].timer = t;
            g.pass.wanderers.items[0].chasing = state > 3;
            g.pass.wanderers.items[0].walk_distance = 40.0f * t;
            g.mine.swoopers.items[0].state = (SwooperState)(state % (SWOOPER_FLUNG + 1));
            g.mine.swoopers.items[0].timer = t;
            clear();
            draw_archers(r, &sheet, &g, 0, VIEW_W);
            draw_swordsmen(r, &sheet, &g, 0, VIEW_W);
            draw_wanderers(r, &sheet, &g, 0, VIEW_W);
            draw_swoopers(r, &sheet, &g, 0, VIEW_W);
        }
    }
    CatapultField *machines = &g.fort.catapults;
    CHECK(catapults_add(machines, 200.0f, (float)FLOOR, 1u));
    for (int state = CATAPULT_IDLE; state <= CATAPULT_FLINGING; state++) {
        machines->items[0].state = (CatapultState)state;
        PAINTS(draw_catapults(r, &sheet, &g, 0, VIEW_W, 0.3f));
    }
    CHECK(cuckoos_add(&g.clocktower.cuckoos, (Vec2){ 200.0f, 80.0f }, FACING_LEFT));
    g.clocktower.cuckoos.items[0].state = CUCKOO_CALLING;
    PAINTS(draw_clock_doors(r, &sheet, &g, 0, VIEW_W));
    for (float radius = 0.5f; radius < 30.0f; radius += 1.5f) {
        g.wreck.present = true;
        g.stables.present = true;
        g.pass.wind.calm_left = 0.0f;
        BellRing ring = { .active = true, .radius = radius, .range = 40.0f, .dir = 1, .origin = { 100.0f, 100.0f } };
        g.bell_ring = ring;
        clear();
        draw_bell_ring(r, &sheet, &g, 0, 0.1f);
    }
    PAINTS(draw_halls_prop_at(r, &sheet, QPROP_BALUSTRADE, 0, 200, 150, 0.3f));
    g.halls.props.items[0] = (HallsProp){ .active = true, .kind = QPROP_FAIRY, .x = 3000.0f, .y = 100.0f, .w = 8.0f, .h = 8.0f };
    BLANK(draw_halls_fairies(r, &sheet, &g, 0, VIEW_W, 0.0f));
    const WreckProp unknown = { .kind = WPROP_KIND_COUNT };
    BLANK(draw_wreck_prop_at(r, &sheet, &unknown, 200, 150, 0.3f));
    SDL_Texture *const capture = sheet.halls_capture;
    sheet.halls_capture = NULL;
    g.halls.props.items[0] = (HallsProp){ .active = true, .kind = QPROP_MIRROR, .x = 200.0f, .y = 150.0f, .w = 64.0f, .h = 96.0f };
    PAINTS(draw_halls_mirrors(r, &sheet, &g, 0, VIEW_W, 0.3f));
    sheet.halls_capture = capture;
    g.thin_ice.count = 1;
    tilemap_set(&g.map, 12, 10, TILE_THIN_ICE);
    g.thin_ice.items[0] = (ThinPatch){ .col = 12, .cols = 3, .clock = 0.1f, .seconds = 1.0f, .origin_col = -1 };
    clear();
    draw_ledge_cracks(r, &g, 0, VIEW_W, 0.0f);
    g.mine.layout.rail_first = 0;
    BLANK(draw_mine_rails(r, &g, 0, VIEW_W));
    g.mine.layout.rail_first = 1;
    g.mine.layout.bay_first = 20;
    for (int row = 0; row < g.map.rows; row++) {
        tilemap_set(&g.map, 5, row, TILE_EMPTY);                  /* a pit: the track is broken there */
    }
    PAINTS(draw_mine_rails(r, &g, 0, VIEW_W));
    Player *p = &g.player;
    p->body = (Body){ .pos = { 100.0f, 150.0f }, .size = { 12.0f, 22.0f } };
    p->has_lantern = true;
    p->lantern_is_torch = true;
    p->cannon_charging = true;
    p->cannon_charge = TORCH_CHARGE_TIME / 2.0f;
    PAINTS(draw_held_torch(r, &sheet, p, 0, 0.3f));
    clear();
    paint_torch_flame(r, 100, 100, 0, 1, 0.3f, 0.0f);
    g.hotsprings.pools.fogs[0] = (Rect){ 40.0f, 100.0f, 200.0f, 48.0f };
    g.hotsprings.spikes.items[0] = (Spike){ .active = true, .feet = { 100.0f, 140.0f }, .tiles = 3 };
    for (int charged = 0; charged < 2; charged++) {
        for (float age = 0.0f; age < 1.0f; age += 0.04f) {
            for (int dir = -1; dir <= 1; dir += 2) {
                g.hotsprings.gust = (FanGust){ .active = true, .charged = charged != 0, .pos = { 120.0f, 130.0f }, .dir = dir, .age = age };
                clear();
                draw_hot_fog(r, &g, 0, VIEW_W, age);
                draw_fan_gust(r, &g, 0, age);
            }
        }
    }
    g.hotsprings.fog_clear[0] = 2.0f;                             /* blown away: not there to draw */
    g.hotsprings.gust.active = false;
    BLANK(draw_hot_fog(r, &g, 0, VIEW_W, 0.0f));
    const FireLanternPickup item = { .active = true, .base = { 200.0f, (float)FLOOR }, .fan = true };
    PAINTS(draw_fan_item(r, &sheet, &item, 0, VIEW_W, 0.3f));
}

static void test_the_last_corners(void)
{
    fresh();
    CHECK(brutes_add(&g.stables.brutes, (Vec2){ 200.0f, (float)FLOOR }, FACING_LEFT));
    for (float walked = 0.0f; walked < 40.0f; walked += 1.0f) {                 /* both halves of the plod */
        g.stables.brutes.items[0].walk_distance = walked;
        PAINTS(draw_brutes(r, &sheet, &g, 0, VIEW_W));
    }
    PAINTS(draw_catapult_at(r, &sheet, 200, FLOOR, 0.0f, true, false));
    g.wreck.cannoneers.balls[0] = (Cannonball){ .active = true, .pos = { 3000.0f, 100.0f } };
    BLANK(draw_cannoneers(r, &sheet, &g, 0, VIEW_W));
    g.falls.present = false;
    BLANK(draw_falls_props(r, &sheet, &g, 0, VIEW_W, 0.0f));

    /* The mirrors with nothing to catch a reflection in, and with a picture that cannot be painted into. */
    SDL_Texture *const capture = sheet.halls_capture;
    sheet.halls_capture = NULL;
    CHECK(!halls_capture_begin(r, &sheet));
    BLANK(draw_halls_floor_reflection(r, &sheet, &g, 0, VIEW_W, 0.0f));
    SDL_Texture *const fixed = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 8, 8);
    CHECK(fixed != NULL);
    sheet.halls_capture = fixed;
    CHECK(!halls_capture_begin(r, &sheet));
    sheet.halls_capture = capture;
    SDL_DestroyTexture(fixed);

    g.hotsprings.pools.fogs[0] = (Rect){ -60.0f, 100.0f, (float)VIEW_W + 120.0f, 48.0f };      /* a bank wider than the screen */
    PAINTS(draw_hot_fog(r, &g, 0, VIEW_W, 0.0f));
    g.fireball = (Fireball){ .kind = FIREBALL_STREAM, .state = FIREBALL_FLYING, .dir = 1, .pos = { 100.0f, 100.0f }, .age = TORCH_STREAM_TIME - 0.001f };
    clear();
    static Fx fx;
    fx_init(&fx, VIEW_W, 3u);
    draw_fireball(r, &sheet, &g, &fx, 0, 0.3f);                                       /* the jet as it dies: thinned away to nothing */

    const Skeleton bare = { 0 };                                    /* no glow in the sockets: the dark of them */
    int bone = 0;
    for (float x = -12.0f; x < 12.0f; x += 0.1f) {
        for (float up = 0.0f; up < 48.0f; up += 0.1f) {
            int depth = 0;
            int group = 0;
            bone += skeleton_bone_at(&bare, x, up, 0, &depth, &group) != SHAPE_NO_COLOUR ? 1 : 0;
        }
    }
    CHECK(bone > 0);
}

void test_every_state_drawn(void)
{
    surface = SDL_CreateRGBSurfaceWithFormat(0, VIEW_W, VIEW_H, 32, SDL_PIXELFORMAT_ARGB8888);
    r = surface != NULL ? SDL_CreateSoftwareRenderer(surface) : NULL;
    CHECK(r != NULL && sprites_create(&sheet, r, VIEW_W));
    test_every_creature_in_every_state();
    test_the_corners();
    test_the_last_corners();
    test_every_captive_in_every_state();
    test_nothing_is_painted_for_another_stage();
    test_a_backdrop_is_not_built_for_a_screen_too_narrow();
    test_the_hazards_in_their_states();
    test_every_still_piece();
    test_every_tile_of_every_stage();
    test_what_he_holds_and_casts();
    test_a_stage_not_built_says_so_on_the_map();
    tilemap_free(&g.map);
    sprites_destroy(&sheet);
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(surface);
}
