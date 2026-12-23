/*
 * hotsprings_shots.h - The Hot Springs' art, composed for approval, for render_shots.c (included there: it needs its Canvas and Scene). Three screens laid out by hand in three areas of the
 * stage, drawn by the game's own render path, and a strip of every creature frame.
 *   build/render-shots DIR hotsprings
 */
#ifndef BERNIE_HOTSPRINGS_SHOTS_H
#define BERNIE_HOTSPRINGS_SHOTS_H

#include "core/mathutil.h"
#include "render/draw_fan.h"
#include "render/draw_hot_geysers.h"
#include "render/draw_hot_vents.h"
#include "render/draw_geyser_toads.h"
#include "render/draw_kettle_wisps.h"
#include "render/draw_hotsprings_peek.h"
#include "render/fan_art.h"
#include "render/geyser_toad_art.h"
#include "render/snow_monkey_art.h"
#include "render/shape_canvas.h"
#include "render/kettle_wisp_art.h"
#include "render/steam_macaque_art.h"

#define HOT_MAP_COLS 64
#define HOT_MAP_ROWS 14
#define HOT_AT       16          /* the map column the screen's left edge stands on (past the snowy quarter of the map) */

static float hot_x(float col)
{
    return ((float)HOT_AT + col) * (float)TILE_SIZE;
}

static float hot_y(int row)
{
    return (float)(row * TILE_SIZE);
}

/* Ground from `row` down to the foot, over screen columns first..last. */
static void hot_ground(TileMap *map, int first, int last, int row, TileType top)
{
    for (int col = first; col <= last; col++) {
        for (int r = row; r < HOT_MAP_ROWS; r++) {
            tilemap_set(map, HOT_AT + col, r, r == row ? top : TILE_GROUND);
        }
    }
}

static void hot_tiles(TileMap *map, int first, int last, int row, TileType type)
{
    for (int col = first; col <= last; col++) {
        tilemap_set(map, HOT_AT + col, row, type);
    }
}

static void hot_prop(Game *g, HotPropKind kind, float col, float floor_y, int variant)
{
    (void)hot_props_add(&g->hotsprings.props, kind, hot_x(col), floor_y, variant);
}

static void hot_pool(Game *g, float first_col, float cols, float surface_y)
{
    (void)hot_pools_add(&g->hotsprings.pools, (Rect){ hot_x(first_col), surface_y, cols * (float)TILE_SIZE, (float)SCREEN_H - surface_y });
}

static bool hot_scene(Scene *scene, int view_w, TileMap *map)
{
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    game_init_blank(&scene->game, view_w, map, (Vec2){ hot_x(2.5f), hot_y(11) });
    scene->game.params.theme = LEVEL_THEME_HOTSPRINGS;
    scene->game.hotsprings.present = true;
    return true;
}

/* Lets the snow and the camera settle, then stands him where the picture wants him. */
static void hot_settle(Scene *scene, float col, float floor_y, Facing facing)
{
    Game *g = &scene->game;
    game_place_player(g, (Vec2){ hot_x(col), floor_y }, facing);
    scene_ticks(scene, 0, 40);
    game_place_player(g, (Vec2){ hot_x(col), floor_y }, facing);
    g->player.on_ground = true;
    g->player.invulnerable_timer = 0.0f;
    g->camera.x = (float)(HOT_AT * TILE_SIZE);
}

static SteamMacaque *hot_macaque(Game *g, float col, float feet_y, int facing, int variant, SteamMacaqueState state)
{
    for (int i = 0; i < MAX_MACAQUES; i++) {
        if (!g->hotsprings.macaques.items[i].active) {
            (void)steam_macaques_add(&g->hotsprings.macaques, (Vec2){ hot_x(col), feet_y }, facing, (uint32_t)variant);
            SteamMacaque *m = &g->hotsprings.macaques.items[i];
            m->variant = variant;
            m->state = state;
            return m;
        }
    }
    return &g->hotsprings.macaques.items[0];
}

static GeyserToad *hot_toad(Game *g, float col, float water_y, int facing, GeyserToadState state, float timer)
{
    (void)geyser_toads_add(&g->hotsprings.toads, (Vec2){ hot_x(col), water_y }, facing, 0u);
    GeyserToad *toad = &g->hotsprings.toads.items[0];
    toad->state = state;
    toad->timer = timer;
    return toad;
}

static void hot_wisp(Game *g, float col, float feet_y, int facing, KettleWispState state, float timer)
{
    for (int i = 0; i < MAX_WISPS; i++) {
        if (!g->hotsprings.wisps.items[i].active) {
            (void)kettle_wisps_add(&g->hotsprings.wisps, (Vec2){ hot_x(col), feet_y }, facing, (uint32_t)i);
            g->hotsprings.wisps.items[i].state = state;
            g->hotsprings.wisps.items[i].timer = timer;
            return;
        }
    }
}

/* 1: the Bathhouse Terraces: stepped pools, decks on red posts, the old bathhouse, and the fan lying on its rock at the far end. */
static bool hot_terraces(Canvas *canvas, int view_w, const char *dir)
{
    TileMap map;
    if (!tilemap_init(&map, HOT_MAP_COLS, HOT_MAP_ROWS)) {
        return false;
    }
    hot_ground(&map, -16, 3, 11, TILE_GROUND);
    hot_ground(&map, 4, 9, 13, TILE_GROUND);
    hot_ground(&map, 10, 18, 11, TILE_GROUND);
    hot_ground(&map, 19, 20, 13, TILE_GROUND);
    hot_ground(&map, 21, 40, 11, TILE_GROUND);
    hot_tiles(&map, 4, 8, 7, TILE_SHELF);
    hot_tiles(&map, 19, 21, 7, TILE_SHELF);
    Scene scene;
    (void)hot_scene(&scene, view_w, &map);
    Game *g = &scene.game;
    hot_pool(g, 4.0f, 6.0f, hot_y(11) + 5.0f);
    hot_pool(g, 19.0f, 2.0f, hot_y(11) + 3.0f);
    hot_prop(g, HPROP_PINE, -0.1f, hot_y(11), 0);
    hot_prop(g, HPROP_SIGN, 27.6f, hot_y(11), 0);
    hot_prop(g, HPROP_BATHHOUSE, 14.4f, hot_y(11), 0);
    hot_prop(g, HPROP_BAMBOO, 18.0f, hot_y(11), 0);
    hot_prop(g, HPROP_BUCKET, 10.4f, hot_y(11), 0);
    hot_prop(g, HPROP_TOWELS, 11.8f, hot_y(11), 0);
    hot_prop(g, HPROP_FOOTPRINTS, 2.0f, hot_y(11), 0);
    hot_prop(g, HPROP_LANTERN, 29.1f, hot_y(11), 0);
    hot_prop(g, HPROP_CAIRN, 24.3f, hot_y(11), 0);
    hot_prop(g, HPROP_LADLE, 8.0f, hot_y(7), 0);
    hot_prop(g, HPROP_FLAG, 4.9f, hot_y(7), 0);
    for (int k = 0; k < 4; k++) {
        hot_prop(g, HPROP_BUN, 10.6f + (float)k * 1.25f, 58.0f - (float)((k == 1 || k == 2) ? 9 : 0), 0);
    }
    g->lantern_item = (FireLanternPickup){ .active = true, .fan = true, .base = { hot_x(22.9f), hot_y(11) } };
    hot_settle(&scene, 2.8f, hot_y(11), FACING_RIGHT);
    hot_macaque(g, 20.2f, hot_y(7), -1, 1, MACAQUE_ADJUSTING)->timer = 0.45f;
    SteamMacaque *runner = hot_macaque(g, 12.9f, hot_y(11), -1, 0, MACAQUE_SCAMPERING);
    runner->walk_distance = 11.0f;
    hot_toad(g, 6.6f, hot_y(11) + 5.0f, -1, TOAD_SPITTING, 0.25f);
    g->hotsprings.toads.globs[0] = (ToadGlob){ true, { hot_x(4.2f), 121.0f }, { -90.0f, -25.0f }, 190.0f };
    const bool ok = save_shot(canvas->renderer, canvas->target, &canvas->sheet, &scene, false, dir, "hot-springs-scene-1");
    game_free(g);
    return ok;
}

/* 4: the Snowy Trail the level opens on: the path stepping down under laden pines, the first steam curling up between them, and the macaques already on guard. */
static bool hot_trail(Canvas *canvas, int view_w, const char *dir)
{
    TileMap map;
    if (!tilemap_init(&map, 200, HOT_MAP_ROWS)) {                        /* a long map, so this screen lies in its snowy quarter */
        return false;
    }
    hot_ground(&map, -16, 7, 8, TILE_GROUND);
    hot_ground(&map, 8, 14, 9, TILE_GROUND);
    hot_ground(&map, 15, 21, 11, TILE_GROUND);
    hot_ground(&map, 22, 40, 12, TILE_GROUND);
    Scene scene;
    (void)hot_scene(&scene, view_w, &map);
    Game *g = &scene.game;
    hot_prop(g, HPROP_PINE, 0.6f, hot_y(8), 0);
    hot_prop(g, HPROP_PINE, 6.2f, hot_y(8), 0);
    hot_prop(g, HPROP_SIGN, 4.4f, hot_y(8), 0);
    hot_prop(g, HPROP_PINE, 12.8f, hot_y(9), 0);
    hot_prop(g, HPROP_CAIRN, 9.0f, hot_y(9), 0);
    hot_prop(g, HPROP_BAMBOO, 17.0f, hot_y(11), 0);
    hot_prop(g, HPROP_PINE, 20.4f, hot_y(11), 0);
    hot_prop(g, HPROP_FLAG, 22.7f, hot_y(12), 0);
    hot_prop(g, HPROP_PINE, 28.4f, hot_y(12), 0);
    hot_prop(g, HPROP_LANTERN, 26.2f, hot_y(12), 0);
    for (int k = 0; k < 3; k++) {
        hot_prop(g, HPROP_BUN, 15.4f + (float)k * 1.3f, 112.0f - (float)(k == 1 ? 9 : 0), 0);
    }
    (void)steams_add(&g->hotsprings.vents, (Vec2){ hot_x(19.0f), hot_y(11) }, 0.2f, false);
    (void)steams_add(&g->hotsprings.vents, (Vec2){ hot_x(24.8f), hot_y(12) }, 0.5f, false);
    hot_settle(&scene, 3.0f, hot_y(8), FACING_RIGHT);
    SteamMacaque *runner = hot_macaque(g, 11.0f, hot_y(9), -1, 2, MACAQUE_SCAMPERING);
    runner->walk_distance = 5.0f;
    (void)hot_macaque(g, 24.0f, hot_y(12), -1, 0, MACAQUE_ADJUSTING);
    hot_wisp(g, 21.6f, 100.0f, -1, WISP_DRIFTING, 0.2f);
    for (int i = 0; i < 2; i++) {                                        /* run each vent on to the height of its burst */
        for (int tick = 0; tick < 2000 && steam_state(&g->hotsprings.vents.items[i]) != STEAM_BURST; tick++) {
            g->hotsprings.vents.items[i].phase += TICK_DT;
        }
        g->hotsprings.vents.items[i].phase += 0.2f;
    }
    (void)hot_fogs_add(&g->hotsprings.pools, (Rect){ hot_x(12.0f), 150.0f, 6.0f * (float)TILE_SIZE, 16.0f });
    const bool ok = save_shot(canvas->renderer, canvas->target, &canvas->sheet, &scene, false, dir, "hot-springs-scene-4");
    game_free(g);
    return ok;
}

/* 2: the Geyser Field: vents and timed jets, stepping stones over hot water, and at its end the glowing mouth of the cave spring with the caged baby monkeys. */
static bool hot_geyser_field(Canvas *canvas, int view_w, const char *dir)
{
    TileMap map;
    if (!tilemap_init(&map, HOT_MAP_COLS, HOT_MAP_ROWS)) {
        return false;
    }
    hot_ground(&map, -16, 3, 11, TILE_GROUND);
    hot_ground(&map, 4, 10, 12, TILE_GROUND);
    hot_ground(&map, 11, 16, 13, TILE_GROUND);
    hot_ground(&map, 12, 12, 12, TILE_ICE);
    hot_ground(&map, 15, 15, 11, TILE_ICE);
    hot_ground(&map, 17, 40, 11, TILE_GROUND);
    hot_tiles(&map, 0, 2, 7, TILE_SHELF);
    Scene scene;
    (void)hot_scene(&scene, view_w, &map);
    Game *g = &scene.game;
    hot_pool(g, 11.0f, 6.0f, hot_y(12) + 4.0f);
    hot_prop(g, HPROP_PIPE, 1.1f, hot_y(11), 0);
    hot_prop(g, HPROP_CAVE, 20.9f, hot_y(11), 0);
    hot_prop(g, HPROP_BAMBOO, 24.2f, hot_y(11), 0);
    hot_prop(g, HPROP_LEVER, 17.6f, hot_y(11), 0);
    hot_prop(g, HPROP_CAIRN, 3.3f, hot_y(11), 0);
    hot_prop(g, HPROP_FLAG, 0.9f, hot_y(7), 0);
    hot_prop(g, HPROP_CHARM, 3.9f, 132.0f, 0);
    for (int k = 0; k < 3; k++) {
        hot_prop(g, HPROP_BUN, 12.2f + (float)k * 1.4f, 90.0f - (float)(k == 1 ? 10 : 0), 0);
    }
    (void)movers_add(&g->hotsprings.movers, MOVER_LIFT, (Vec2){ hot_x(13.0f), hot_y(12) - 1.0f }, (Vec2){ hot_x(13.0f), hot_y(12) }, 30.0f, 0.0f);
    (void)geysers_add(&g->hotsprings.geysers, hot_x(6.6f), hot_y(12), 0.0f);
    (void)geysers_add(&g->hotsprings.geysers, hot_x(9.6f), hot_y(12), 0.0f);
    (void)spikes_add(&g->hotsprings.spikes, (Vec2){ hot_x(4.0f), hot_y(12) }, 1, 0);
    (void)steams_add(&g->hotsprings.vents, (Vec2){ hot_x(18.6f), hot_y(11) }, STEAM_PERIOD - STEAM_BURST_TIME - 0.3f, false);
    (void)villagers_add(&g->villagers, (Vec2){ hot_x(20.0f), hot_y(11) }, 0);
    (void)villagers_add(&g->villagers, (Vec2){ hot_x(22.2f), hot_y(11) }, 1);
    (void)hot_fogs_add(&g->hotsprings.pools, (Rect){ hot_x(9.0f), 198.0f, 10.0f * (float)TILE_SIZE, 18.0f });
    hot_settle(&scene, 2.6f, hot_y(11), FACING_RIGHT);
    g->hotsprings.geysers.items[0].state = GEYSER_ERUPTING;
    g->hotsprings.geysers.items[0].timer = 0.4f;
    g->hotsprings.geysers.items[1].state = GEYSER_BUBBLING;
    g->hotsprings.geysers.items[1].timer = 0.9f;
    hot_wisp(g, 13.6f, 150.0f, -1, WISP_BURSTING, 0.3f);
    SteamMacaque *hopper = hot_macaque(g, 15.5f, hot_y(11), -1, 2, MACAQUE_CROUCHING);
    (void)hopper;
    /* He glides over the erupting geyser, the fan open over his head. */
    Player *him = &g->player;
    him->has_lantern = true;
    him->lantern_is_fan = true;
    game_place_player(g, (Vec2){ hot_x(6.3f), 92.0f }, FACING_RIGHT);
    him->on_ground = false;
    him->uppercut_timer = 0.3f;
    him->body.vel = (Vec2){ 40.0f, 30.0f };
    g->camera.x = (float)(HOT_AT * TILE_SIZE);
    fx_update(&scene.fx, g);                         /* his pose, from where he now is */
    const bool ok = save_shot(canvas->renderer, canvas->target, &canvas->sheet, &scene, false, dir, "hot-springs-scene-2");
    game_free(g);
    return ok;
}

/* 3: the Misty Cliffs Run: ledges, a bamboo bridge, rotten planks and a floating deck half lost in fog, and the fan's charged gust tearing it open. */
static bool hot_cliffs(Canvas *canvas, int view_w, const char *dir)
{
    TileMap map;
    if (!tilemap_init(&map, HOT_MAP_COLS, HOT_MAP_ROWS)) {
        return false;
    }
    hot_ground(&map, -16, 2, 12, TILE_GROUND);
    hot_ground(&map, 3, 7, 10, TILE_GROUND);
    hot_tiles(&map, 8, 11, 9, TILE_SHELF);
    hot_ground(&map, 12, 15, 8, TILE_GROUND);
    hot_tiles(&map, 16, 18, 8, TILE_THIN_ICE);
    hot_ground(&map, 22, 40, 7, TILE_GROUND);
    hot_ground(&map, 8, 11, 13, TILE_GROUND);
    hot_ground(&map, 16, 21, 13, TILE_GROUND);
    hot_ground(&map, -16, 1, 0, TILE_GROUND);                           /* the cliff at the screen's left, and its overhang the snowmelt drips from */
    for (int col = 2; col <= 5; col++) {
        for (int row = 0; row < (col < 4 ? 3 : 2); row++) {
            tilemap_set(&map, HOT_AT + col, row, TILE_GROUND);
        }
    }
    hot_tiles(&map, 2, 3, 7, TILE_SHELF);
    for (int row = 7; row < 12; row++) {
        tilemap_set(&map, HOT_AT + 2, row, TILE_LADDER);
    }
    Scene scene;
    (void)hot_scene(&scene, view_w, &map);
    Game *g = &scene.game;
    hot_pool(g, 8.0f, 4.0f, hot_y(12) + 6.0f);
    hot_pool(g, 16.0f, 6.0f, hot_y(12) + 6.0f);
    hot_prop(g, HPROP_PINE, 13.0f, hot_y(8), 0);
    hot_prop(g, HPROP_LANTERN, 22.6f, hot_y(7), 0);
    hot_prop(g, HPROP_SPOUT, 3.4f, hot_y(10), 0);
    hot_prop(g, HPROP_FOOTPRINTS, 6.0f, hot_y(10), 0);
    hot_prop(g, HPROP_SIGN, 24.0f, hot_y(7), 0);
    for (int k = 0; k < 3; k++) {
        hot_prop(g, HPROP_BUN, 16.5f + (float)k, 108.0f, 0);
    }
    (void)spikes_add(&g->hotsprings.spikes, (Vec2){ hot_x(14.0f), hot_y(8) }, 2, 1);
    (void)movers_add(&g->hotsprings.movers, MOVER_PISTON, (Vec2){ hot_x(19.2f), hot_y(9) }, (Vec2){ hot_x(19.2f), hot_y(12) }, 40.0f, 0.0f);
    (void)movers_add(&g->hotsprings.movers, MOVER_CATWALK, (Vec2){ hot_x(8.4f), hot_y(12) + 1.0f }, (Vec2){ hot_x(9.4f), hot_y(12) + 1.0f }, 40.0f, 0.0f);
    (void)icicles_add(&g->hotsprings.drips, hot_x(3.0f), hot_y(3), true, 0);
    (void)icicles_add(&g->hotsprings.drips, hot_x(5.0f), hot_y(2), true, 1);
    (void)hot_fogs_add(&g->hotsprings.pools, (Rect){ hot_x(20.8f), 62.0f, 10.0f * (float)TILE_SIZE, 120.0f });
    hot_settle(&scene, 5.2f, hot_y(10), FACING_RIGHT);
    hot_macaque(g, 13.4f, hot_y(8), -1, 0, MACAQUE_SCAMPERING)->walk_distance = 22.0f;
    SteamMacaque *leaper = hot_macaque(g, 9.8f, hot_y(7) + 6.0f, -1, 1, MACAQUE_HOPPING);
    leaper->body.vel = (Vec2){ -60.0f, -10.0f };
    hot_wisp(g, 20.6f, 92.0f, -1, WISP_WHISTLING, 0.35f);
    Player *him = &g->player;
    him->has_lantern = true;
    him->lantern_is_fan = true;
    him->lantern_cast = true;
    him->punch_timer = PLAYER_PUNCH_DURATION * 0.35f;
    const Vec2 hand = player_lantern_hand(him);
    g->hotsprings.gust = (FanGust){ true, true, { hand.x + 16.0f, hand.y - 6.0f }, 1, FAN_CHARGED_TIME * 0.5f, false };
    fx_update(&scene.fx, g);
    const bool ok = save_shot(canvas->renderer, canvas->target, &canvas->sheet, &scene, false, dir, "hot-springs-scene-3");
    game_free(g);
    return ok;
}

/* ---- the item's and the captives' frames, and the glimpse the Clocktower shows ------------------- */

/* Paints onto the canvas with `paint` and writes its top left w x h at `scale`. */
static bool hot_sheet(const char *dir, const char *name, int w, int h, int scale, void (*paint)(SDL_Renderer *renderer, const SpriteSheet *sheet), Canvas *canvas)
{
    SDL_SetRenderDrawColor(canvas->renderer, 0x5a, 0x6c, 0x94, 255);
    SDL_RenderClear(canvas->renderer);
    paint(canvas->renderer, &canvas->sheet);
    SDL_RenderPresent(canvas->renderer);
    const SDL_Rect part = { 0, 0, w, h };
    SDL_Surface *scaled = SDL_CreateRGBSurfaceWithFormat(0, w * scale, h * scale, 32, SDL_PIXELFORMAT_RGBA32);
    char path[512];
    snprintf(path, sizeof path, "%s/%s.bmp", dir, name);
    const bool ok = scaled != NULL && SDL_BlitScaled(canvas->target, &part, scaled, NULL) == 0 && SDL_SaveBMP(scaled, path) == 0;
    if (ok) {
        printf("wrote %s\n", path);
    }
    SDL_FreeSurface(scaled);
    return ok;
}

static void hot_item_frames(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    /* Row 1: the fan folded, opening (2), flicked forward, held overhead, open, its rock, its icon. */
    static const HotArt *const k_fan[8] = { &art_fan_closed, &art_fan_sliver, &art_fan_half, &art_fan_swung, &art_fan_canopy, &art_fan_open, &art_fan_rock, &art_fan_icon };
    static const int k_x[8] = { 16, 52, 96, 136, 190, 244, 292, 334 };
    for (int i = 0; i < 8; i++) {
        hot_art_draw(renderer, k_fan[i], k_fan_keys, k_x[i], 36, false, 0x0e1622);
    }
    /* Row 2: the one on its rock, as it is met; then the captives: caged (2), the cage giving way (2), free (2). */
    const FireLanternPickup item = { .active = true, .fan = true, .base = { 36.0f, 96.0f } };
    draw_fan_item(renderer, sheet, &item, 0, 398, 0.4f);
    static const HotArt *const k_pup[6] = { &art_snow_monkey_caged0, &art_snow_monkey_caged1, &art_snow_monkey_crack0, &art_snow_monkey_crack1, &art_snow_monkey_free0, &art_snow_monkey_free1 };
    for (int i = 0; i < 6; i++) {
        hot_art_draw(renderer, k_pup[i], k_snow_monkey_keys, 100 + i * 34, 95, false, 0x0e1622);
    }
    /* Row 3: the gust's five frames. Row 4: the charged sweep, early, middle and late. */
    static Game game;
    memset(&game, 0, sizeof game);
    for (int k = 0; k < 5; k++) {
        game.hotsprings.gust = (FanGust){ true, false, { 4.0f + (float)k * 79.0f, 126.0f }, 1, FAN_GUST_TIME * ((float)k + 0.5f) / 5.0f, false };
        const SDL_Rect cell = { k * 79, 102, 79, 48 };
        SDL_RenderSetClipRect(renderer, &cell);
        draw_fan_gust(renderer, &game, 0, 0.0f);
    }
    for (int k = 0; k < 3; k++) {
        game.hotsprings.gust = (FanGust){ true, true, { 4.0f + (float)k * 132.0f, 188.0f }, 1, FAN_CHARGED_TIME * ((float)k * 1.5f + 0.5f) / 5.0f, false };
        const SDL_Rect cell = { k * 132, 152, 130, 72 };
        SDL_RenderSetClipRect(renderer, &cell);
        draw_fan_gust(renderer, &game, 0, 0.0f);
    }
    SDL_RenderSetClipRect(renderer, NULL);
}

/* The attacks: the kettle's cone early, full and thinning; the toad's arc leaving its mouth and its splash, early and late. */
static void hot_attacks(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    (void)sheet;
    static Game game;
    static const float k_burst[3] = { 0.14f, 0.45f, 0.82f };
    for (int k = 0; k < 3; k++) {
        memset(&game, 0, sizeof game);
        (void)kettle_wisps_add(&game.hotsprings.wisps, (Vec2){ 28.0f + (float)k * 128.0f, 56.0f }, 1, 0u);
        KettleWisp *wisp = &game.hotsprings.wisps.items[0];
        wisp->state = WISP_BURSTING;
        wisp->timer = WISP_BURST_TIME * k_burst[k];
        const SDL_Rect cell = { k * 128, 0, 128, 82 };
        SDL_RenderSetClipRect(renderer, &cell);
        draw_kettle_wisps(renderer, sheet, &game, 0, 400);
        draw_kettle_wisp_steam(renderer, &game, 0, 400, 0.37f);
    }
    SDL_RenderSetClipRect(renderer, NULL);
    for (int x = 0; x < 400; x++) {
        fill_square(renderer, 0x6cd0b4, x, 184, 1);
    }
    memset(&game, 0, sizeof game);
    (void)geyser_toads_add(&game.hotsprings.toads, (Vec2){ 60.0f, 184.0f }, 1, 0u);
    game.hotsprings.toads.items[0].state = TOAD_SPITTING;
    game.hotsprings.toads.items[0].timer = 0.25f;
    game.hotsprings.toads.globs[0] = (ToadGlob){ true, { 160.0f, 114.0f }, { 110.0f, -10.0f }, 184.0f };
    game.hotsprings.toads.splashes[0] = (ToadSplash){ true, { 262.0f, 184.0f }, TOAD_SPLASH_TIME * 0.2f };
    game.hotsprings.toads.splashes[1] = (ToadSplash){ true, { 348.0f, 184.0f }, TOAD_SPLASH_TIME * 0.65f };
    draw_geyser_toads(renderer, sheet, &game, 0, 400);
    draw_geyser_toad_water(renderer, &game, 0, 400, 0.4f);
}

/* The geyser at rest, bubbling, leaping, standing and sinking; under them the vent grate at rest, hissing and bursting. */
static void hot_hazards(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    (void)sheet;
    static Game game;
    static const struct { GeyserState state; float timer; } k_geyser[5] = {
        { GEYSER_RESTING, 0.3f }, { GEYSER_BUBBLING, 0.9f }, { GEYSER_ERUPTING, 0.07f }, { GEYSER_ERUPTING, 0.45f }, { GEYSER_ERUPTING, 0.82f } };
    for (int y = 120; y < 126; y++) {
        fill_row(renderer, 0, y, 380, y < 121 ? 0xf2f0fc : 0x524870);
        fill_row(renderer, 0, y + 100, 380, y < 121 ? 0xf2f0fc : 0x524870);
    }
    memset(&game, 0, sizeof game);
    for (int i = 0; i < 5; i++) {
        game.hotsprings.geysers.items[i] = (Geyser){ .active = true, .state = k_geyser[i].state, .x = 38.0f + (float)i * 76.0f, .floor_y = 120.0f, .timer = k_geyser[i].timer };
    }
    draw_hot_geysers(renderer, &game, 0, 400, 0.3f);
    static const float k_phase[4] = { 0.3f, 0.0f, 0.0f, 0.0f };
    for (int i = 0; i < 4; i++) {
        float phase = k_phase[i];
        (void)steams_add(&game.hotsprings.vents, (Vec2){ 48.0f + (float)i * 92.0f, 220.0f }, phase, false);
        for (int tick = 0; i > 0 && tick < 2000; tick++) {                /* run it on until it is at the wanted beat of its cycle */
            const SteamState state = steam_state(&game.hotsprings.vents.items[i]);
            if ((i == 1 && state == STEAM_HISS) || (i > 1 && state == STEAM_BURST)) {
                break;
            }
            game.hotsprings.vents.items[i].phase += TICK_DT;
        }
        game.hotsprings.vents.items[i].phase += i > 0 ? (i == 3 ? 0.4f : 0.15f) : 0.0f;
    }
    draw_hot_vents(renderer, &game, 0, 400);
    draw_hot_vent_steam(renderer, &game, 0, 400, 0.3f);
}

/* The glimpse, on a strip of floor with a finish-pole's worth of room to its left. */
static void hot_peek(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    for (int y = 120; y < 140; y++) {
        fill_row(renderer, 0, y, 120, y < 122 ? 0xf2f0fc : 0x524870);
    }
    draw_hotsprings_peek(renderer, sheet, 20, 120, 0.6f);
}

/* ---- every frame of every creature ---------------------------------------------------------- */

typedef struct HotStrip {
    const HotFrame *frames;
    const WreckKey *keys;
    int count, cell_w, cell_h, radius, per_row;
} HotStrip;

static bool hot_poses(const char *dir)
{
    const HotStrip strips[] = {
        { k_steam_macaque_frames[0], k_steam_macaque_keys, MACAQUE_FRAMES, 46, 46, 26, 8 },
        { k_kettle_wisp_frames[0], k_kettle_wisp_keys, WISP_FRAMES, 54, 50, 30, 8 },
        { k_geyser_toad_frames[0], k_geyser_toad_keys, TOAD_FRAMES, 76, 68, 42, 7 },
    };
    int width = 0, height = 0;
    for (int s = 0; s < 3; s++) {
        const int w = strips[s].per_row * strips[s].cell_w;
        width = w > width ? w : width;
        height += (strips[s].count + strips[s].per_row - 1) / strips[s].per_row * strips[s].cell_h + 8;
    }
    SDL_Surface *target = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = target != NULL ? SDL_CreateSoftwareRenderer(target) : NULL;
    if (renderer == NULL) {
        SDL_FreeSurface(target);
        return false;
    }
    SDL_SetRenderDrawColor(renderer, 0x5a, 0x6c, 0x94, 255);
    SDL_RenderClear(renderer);
    int top = 0;
    for (int s = 0; s < 3; s++) {
        const HotStrip *strip = &strips[s];
        for (int f = 0; f < strip->count; f++) {
            const int cx = (f % strip->per_row) * strip->cell_w + strip->cell_w / 2;
            const int foot = top + (f / strip->per_row) * strip->cell_h + strip->cell_h - 4;
            SDL_SetRenderDrawColor(renderer, 0x9c, 0xa8, 0xc8, 255);
            SDL_RenderDrawLine(renderer, cx - strip->cell_w / 2 + 3, foot, cx + strip->cell_w / 2 - 3, foot);
            const HotFrame *frame = &strip->frames[f];
            const int mid_up = frame->up - frame->up / 2;
            shape_begin(strip->radius);
            hot_frame_stamp(frame, strip->keys, mid_up, 0, 0);
            shape_end(renderer, cx, foot - mid_up, 0x0e1622, 0xfff0e8);
        }
        top += (strip->count + strip->per_row - 1) / strip->per_row * strip->cell_h + 8;
    }
    SDL_RenderPresent(renderer);
    SDL_Surface *scaled = SDL_CreateRGBSurfaceWithFormat(0, width * 3, height * 3, 32, SDL_PIXELFORMAT_RGBA32);
    char path[512];
    snprintf(path, sizeof path, "%s/hot-springs-poses.bmp", dir);
    const bool ok = scaled != NULL && SDL_BlitScaled(target, NULL, scaled, NULL) == 0 && SDL_SaveBMP(scaled, path) == 0;
    if (ok) {
        printf("wrote %s\n", path);
    }
    SDL_FreeSurface(scaled);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(target);
    return ok;
}

/* The real level, played: a picture at each of its parts (the columns come from its own layout), after the world has run a little. */
static bool hot_play(Canvas *canvas, int view_w, const char *dir)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HOTSPRINGS, 0.5f);
    static const char *const k_names[] = { "hot-springs-play-1-trail", "hot-springs-play-2-terraces", "hot-springs-play-3-fan", "hot-springs-play-4-geysers",
                                           "hot-springs-play-5-curtain", "hot-springs-play-6-cave", "hot-springs-play-7-room", "hot-springs-play-8-cliffs", "hot-springs-play-9-lookout" };
    bool ok = true;
    for (int k = 0; k < 9 && ok; k++) {
        Scene scene = { .view_w = view_w };
        fx_init(&scene.fx, view_w, SHOT_SEED);
        if (!game_init(&scene.game, view_w, SHOT_SEED, &params)) {
            return false;
        }
        Game *g = &scene.game;
        const HotLayout *lay = &g->hotsprings.layout;
        const int fan_col = (int)(g->lantern_item.base.x / (float)TILE_SIZE);
        const int at[9] = { 14, lay->terraces_first + 6, fan_col - 5, lay->geysers_first + 24, lay->cave_door_col - 7, lay->cave_first + 6, lay->room_first + 3, lay->cliffs_first + 40, g->goal_col - 8 };
        int col = at[k], row = 2;
        while (!tilemap_is_solid(&g->map, col, SCREEN_H / TILE_SIZE - 2) && col < g->map.cols - 1) {
            col++;                                                          /* (never over water) */
        }
        while (row < g->map.rows - 1 && !tilemap_is_support(&g->map, col, row)) {
            row++;
        }
        if (k == 5 || k == 6) {
            row = SCREEN_H / TILE_SIZE - 2;
        }
        if (k == 5) {
            g->hotsprings.curtain.open = true;
            g->hotsprings.curtain.time = HOT_CURTAIN_PART_TIME;
        }
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        game_place_player(g, feet, FACING_RIGHT);
        scene_ticks(&scene, 0, 70);
        game_place_player(g, feet, FACING_RIGHT);
        g->player.on_ground = true;
        g->player.invulnerable_timer = 0.0f;
        g->camera.x = clampf(feet.x - (float)view_w / 2.0f, 0.0f, (float)(g->map.cols * TILE_SIZE - view_w));
        if (k == 8) {
            g->clear_ticks = 40;                                             /* (the pole touched: the ending) */
        }
        ok = save_shot(canvas->renderer, canvas->target, &canvas->sheet, &scene, false, dir, k_names[k]);
        game_free(g);
    }
    if (ok) {                                                               /* the fan at work: the curtain half parted, the gate half up, a bank half gone, and he glides */
        Scene scene = { .view_w = view_w };
        fx_init(&scene.fx, view_w, SHOT_SEED);
        if (!game_init(&scene.game, view_w, SHOT_SEED, &params)) {
            return false;
        }
        Game *g = &scene.game;
        const HotLayout *lay = &g->hotsprings.layout;
        const Vec2 feet = { (float)((lay->cave_door_col - 2) * TILE_SIZE), 9.0f * (float)TILE_SIZE };
        game_place_player(g, feet, FACING_RIGHT);
        g->camera.x = clampf(feet.x - (float)view_w / 3.0f, 0.0f, (float)(g->map.cols * TILE_SIZE - view_w));
        g->player.has_lantern = true;
        g->player.lantern_is_fan = true;
        g->player.gliding = true;
        g->player.on_ground = false;
        g->hotsprings.curtain.open = true;
        g->hotsprings.curtain.time = HOT_CURTAIN_PART_TIME / 2.0f;
        g->hotsprings.gate.open = true;
        g->hotsprings.gate.time = HOT_GATE_TIME / 2.0f;
        (void)hot_fogs_add(&g->hotsprings.pools, (Rect){ g->camera.x + 20.0f, 120.0f, 90.0f, 50.0f });
        for (int i = MAX_HOT_FOGS - 1; i >= 0; i--) {
            if (g->hotsprings.pools.fogs[i].w > 0.0f) {
                g->hotsprings.fog_clear[i] = 0.5f;
                break;
            }
        }
        g->hotsprings.fog_clear[0] = FAN_FOG_CLEAR_TIME;
        ok = save_shot(canvas->renderer, canvas->target, &canvas->sheet, &scene, false, dir, "hot-springs-play-10-fan-work");
        game_free(g);
    }
    return ok;
}

static bool shoot_hotsprings(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    const bool ok = hot_play(&canvas, view.width, dir) && hot_terraces(&canvas, view.width, dir) && hot_trail(&canvas, view.width, dir) && hot_geyser_field(&canvas, view.width, dir) && hot_cliffs(&canvas, view.width, dir) && hot_poses(dir) &&
                    hot_sheet(dir, "hot-springs-item", 398, 224, 4, hot_item_frames, &canvas) && hot_sheet(dir, "hot-springs-peek", 120, 140, 6, hot_peek, &canvas) &&
                    hot_sheet(dir, "hot-springs-attacks", 392, 196, 4, hot_attacks, &canvas) &&
                    hot_sheet(dir, "hot-springs-hazards", 380, 228, 4, hot_hazards, &canvas);
    canvas_destroy(&canvas);
    return ok;
}

#endif /* BERNIE_HOTSPRINGS_SHOTS_H */
