/*
 * clocktower_shots.h - The screenshots of the Clocktower for render_shots.c (included there: it needs its Canvas and Scene): three composed screens, one per area of the level flow, the glimpse
 * past Arctic Falls' pole, a strip of every creature pose and one of the tower's works.
 *   build/render-shots DIR clocktower
 * There is no level generator yet: each screen's tile map is laid by hand here.
 */
#ifndef BERNIE_CLOCKTOWER_SHOTS_H
#define BERNIE_CLOCKTOWER_SHOTS_H

#include "render/clock_beetle_art.h"
#include "render/draw_chrono_watch.h"
#include "render/text.h"
#include "render/clock_cuckoo_art.h"
#include "render/clock_door_art.h"
#include "render/clock_gargoyle_art.h"
#include "render/clock_mouse_art.h"
#include "render/clock_watch_art.h"
#include "render/draw_chime_ring.h"
#include "render/draw_clock_doors.h"
#include "render/draw_clock_gear.h"
#include "render/draw_clock_hand.h"
#include "render/draw_clock_machines.h"
#include "render/draw_clock_pawl.h"
#include "render/draw_watch_pulse.h"
#include "render/shape_canvas.h"

#define CLOCK_FLOOR_ROW 12
#define CLOCK_SHOT_FLOOR_ROW 12
#define CLOCK_COLS      440

static float s_clock_at;        /* the camera of the screen being laid: everything is placed from its left edge */

static float clock_x(int col)
{
    return s_clock_at + ((float)col + 0.5f) * (float)TILE_SIZE;
}

static void clock_tiles(Game *game, int col0, int col1, int row0, int row1, TileType type)
{
    const int at = (int)s_clock_at / TILE_SIZE;
    for (int col = at + col0; col <= at + col1; col++) {
        for (int row = row0; row <= row1; row++) {
            tilemap_set(&game->map, col, row, type);
        }
    }
}

/* An empty tower room with its floor, Bernie at column `col`. */
static bool clock_scene(Scene *scene, int view_w, int col)
{
    TileMap map;
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    if (!tilemap_init(&map, CLOCK_COLS, SCREEN_H / TILE_SIZE)) {
        return false;
    }
    Game *game = &scene->game;
    game_init_blank(game, view_w, &map, (Vec2){ clock_x(col), (float)(CLOCK_FLOOR_ROW * TILE_SIZE) });
    game->params.theme = LEVEL_THEME_CLOCKTOWER;
    game->clocktower.present = true;
    clock_tiles(game, -2, 40, CLOCK_FLOOR_ROW, game->map.rows - 1, TILE_GROUND);
    player_init(&game->player, (Vec2){ clock_x(col), (float)(CLOCK_FLOOR_ROW * TILE_SIZE) });
    game_place_player(game, (Vec2){ clock_x(col), (float)(CLOCK_FLOOR_ROW * TILE_SIZE) }, FACING_RIGHT);
    game->camera.x = s_clock_at;
    scene->fx.time = 3.3f;
    return true;
}

static void clock_machine(Game *game, ClockMachineKind kind, float x, float y, float size, int dir, float phase)
{
    (void)clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = kind, .x = s_clock_at + x, .y = y, .size = size, .dir = dir, .phase = phase, .clock = 3.3f });
}

static void clock_prop(Game *game, ClockPropKind kind, float x, int row, int state)
{
    (void)clock_props_add(&game->clocktower.props, kind, s_clock_at + x, (float)(row * TILE_SIZE), state);
}

static CogBeetle *clock_beetle(Game *game, float x, float y, Facing facing, CogBeetleState state, int variant)
{
    CogBeetleField *field = &game->clocktower.beetles;
    (void)cog_beetles_add(field, (Vec2){ s_clock_at + x, y }, facing, variant);
    for (int i = MAX_COG_BEETLES - 1; i >= 0; i--) {
        if (field->items[i].active) {
            field->items[i].state = state;
            field->items[i].timer = 0.3f;
            field->items[i].walk_distance = x;
            return &field->items[i];
        }
    }
    return NULL;
}

static void clock_cuckoo(Game *game, Vec2 door, Vec2 at, Facing facing, CuckooState state, float timer)
{
    CuckooField *field = &game->clocktower.cuckoos;
    (void)cuckoos_add(field, (Vec2){ s_clock_at + door.x, door.y }, facing);
    for (int i = MAX_CUCKOOS - 1; i >= 0; i--) {
        if (field->items[i].active) {
            Cuckoo *bird = &field->items[i];
            bird->state = state;
            bird->timer = timer;
            bird->body.pos = (Vec2){ s_clock_at + at.x - bird->body.size.x / 2.0f, at.y - bird->body.size.y };
            return;
        }
    }
}

static Gargoyle *clock_gargoyle(Game *game, float x, float y, Facing facing, GargoyleState state, float timer)
{
    GargoyleField *field = &game->clocktower.gargoyles;
    (void)gargoyles_add(field, (Vec2){ s_clock_at + x, y }, facing);
    for (int i = MAX_GARGOYLES - 1; i >= 0; i--) {
        if (field->items[i].active) {
            field->items[i].state = state;
            field->items[i].timer = timer;
            return &field->items[i];
        }
    }
    return NULL;
}

static bool clock_save(Canvas *canvas, const Scene *scene, const char *dir, const char *name)
{
    return save_shot(canvas->renderer, canvas->target, &canvas->sheet, scene, false, dir, name);
}

/* 1: the Clock Gate Foyer: the great pendulums, the first sentries. */
static bool clock_foyer(Canvas *canvas, int view_w, const char *dir)
{
    Scene scene;
    s_clock_at = 3664.0f;
    if (!clock_scene(&scene, view_w, 3)) {
        return false;
    }
    Game *game = &scene.game;
    clock_tiles(game, 6, 9, 8, 8, TILE_SHELF);
    clock_tiles(game, 7, 7, 8, 11, TILE_LADDER);
    clock_tiles(game, 23, 25, 8, 8, TILE_BRICK);
    clock_tiles(game, 24, 24, 8, 8, TILE_PRESENT);
    clock_tiles(game, 28, 29, 11, 11, TILE_BRICK);
    clock_tiles(game, 29, 29, 10, 10, TILE_BRICK);
    clock_machine(game, CMACH_PENDULUM, 214.0f, 4.0f, 158.0f, 0, 0.93f);
    clock_machine(game, CMACH_PENDULUM, 330.0f, 4.0f, 92.0f, 1, 0.40f);
    clock_prop(game, CPROP_PANEL, 24.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_COGS, 64.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_OILCAN, 150.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_VALVE, 250.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_SPARE_HAND, 442.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_WRENCH, 300.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_SPRING, 336.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_LEVER, 404.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_COIN, 104.0f, 8, 0);
    clock_prop(game, CPROP_COIN, 136.0f, 8, 0);
    clock_prop(game, CPROP_COIN, 152.0f, 8, 0);
    clock_beetle(game, 112.0f, 192.0f, FACING_LEFT, BEETLE_CRAWLING, 0);
    clock_beetle(game, 208.0f, 192.0f, FACING_LEFT, BEETLE_REARING, 1)->timer = 0.5f;
    clock_beetle(game, 122.0f, 128.0f, FACING_RIGHT, BEETLE_IDLING, 2);
    clock_cuckoo(game, (Vec2){ 440.0f, 96.0f }, (Vec2){ 292.0f, 140.0f }, FACING_LEFT, CUCKOO_DIVING, 0.15f);
    const bool ok = clock_save(canvas, &scene, dir, "500_clock_foyer");
    game_free(game);
    return ok;
}

/* 2: the Gear Hall: wheels turning against each other over the pits, a rail platform, the watch on its hub at the far end, the clock-mice. */
static bool clock_hall(Canvas *canvas, int view_w, const char *dir)
{
    Scene scene;
    s_clock_at = 1440.0f;
    if (!clock_scene(&scene, view_w, 2)) {
        return false;
    }
    Game *game = &scene.game;
    clock_tiles(game, 5, 8, CLOCK_FLOOR_ROW, 13, TILE_EMPTY);
    clock_tiles(game, 12, 16, CLOCK_FLOOR_ROW, 13, TILE_EMPTY);
    clock_tiles(game, 0, 2, 7, 7, TILE_SHELF);
    clock_tiles(game, 17, 20, 7, 7, TILE_BRICK);
    clock_machine(game, CMACH_GEAR, 112.0f, 196.0f, 30.0f, 1, 0.0f);
    clock_machine(game, CMACH_GEAR, 154.0f, 122.0f, 22.0f, -1, 0.1f);
    clock_machine(game, CMACH_GEAR, 190.0f, 104.0f, 16.0f, 1, 0.0f);
    clock_machine(game, CMACH_RAIL, 232.0f, 162.0f, 44.0f, 1, 0.3f);
    clock_machine(game, CMACH_SPIKES, 232.0f, 223.0f, 60.0f, 0, 0.0f);
    clock_machine(game, CMACH_WEIGHT, 52.0f, 6.0f, 80.0f, 0, 0.2f);
    clock_machine(game, CMACH_PAWL, 160.0f, 192.0f, 16.0f, 0, 0.0f);
    clock_machine(game, CMACH_RACK, 398.0f, 128.0f, 48.0f, 1, 0.0f);
    clock_prop(game, CPROP_SPROCKET, 48.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_SCREWS, 176.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_TUBE, 16.0f, 7, 0);
    clock_prop(game, CPROP_HAMMER, 290.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_WINDKEY, 432.0f, CLOCK_FLOOR_ROW, 1);                /* (wound: it turns) */
    (void)villagers_add(&game->villagers, (Vec2){ s_clock_at + 312.0f, 192.0f }, 0);
    (void)villagers_add(&game->villagers, (Vec2){ s_clock_at + 338.0f, 192.0f }, 2);
    (void)villagers_add(&game->villagers, (Vec2){ s_clock_at + 42.0f, 112.0f }, 1);
    game->villagers.items[2].state = VILLAGER_FREE;
    game->villagers.items[2].timer = 0.12f;
    game->lantern_item = (FireLanternPickup){ .active = true, .watch = true, .base = { s_clock_at + 380.0f, 192.0f } };
    clock_beetle(game, 112.0f, 160.0f, FACING_RIGHT, BEETLE_RIDING, 0);
    clock_beetle(game, 268.0f, 192.0f, FACING_LEFT, BEETLE_CRAWLING, 2);
    clock_gargoyle(game, 300.0f, 112.0f, FACING_LEFT, GARGOYLE_PERCHED, 0.2f);
    game_place_player(game, (Vec2){ s_clock_at + 66.0f, 192.0f }, FACING_RIGHT);
    game->camera.x = s_clock_at;
    const bool ok = clock_save(canvas, &scene, dir, "501_clock_gear_hall");
    game_free(game);
    return ok;
}

/* 3: the Bell Chamber: the back of the face, the hands sweeping as platforms, the great bell, the gargoyle's chime, the watch's pulse. */
static bool clock_belfry(Canvas *canvas, int view_w, const char *dir)
{
    Scene scene;
    s_clock_at = 5312.0f;
    if (!clock_scene(&scene, view_w, 5)) {
        return false;
    }
    Game *game = &scene.game;
    clock_tiles(game, 0, 1, 8, 11, TILE_ROCK);
    clock_tiles(game, 2, 3, 10, 11, TILE_BRICK);
    clock_machine(game, CMACH_HAND, 240.0f, 92.0f, 92.0f, 0, 0.19f - 3.3f * 0.35f / 6.2831853f);
    clock_machine(game, CMACH_HAND, 240.0f, 92.0f, 62.0f, 1, 0.77f - 3.3f * 0.35f / 3.0f / 6.2831853f);
    clock_machine(game, CMACH_LIFT, 46.0f, 100.0f, 34.0f, 0, 0.2f);
    clock_prop(game, CPROP_BELL, 372.0f, CLOCK_FLOOR_ROW, 1);
    clock_prop(game, CPROP_COGS, 456.0f, CLOCK_FLOOR_ROW, 0);
    clock_prop(game, CPROP_COIN, 38.0f, 6, 0);
    clock_prop(game, CPROP_COIN, 54.0f, 6, 0);
    Gargoyle *gargoyle = clock_gargoyle(game, 266.0f, 192.0f, FACING_LEFT, GARGOYLE_SLAMMING, 0.3f);
    if (gargoyle != NULL) {
        gargoyle->ring = 50.0f;
        gargoyle->ring_at = (Vec2){ gargoyle->body.pos.x + gargoyle->body.size.x / 2.0f, gargoyle->body.pos.y + gargoyle->body.size.y };
    }
    clock_beetle(game, 434.0f, 192.0f, FACING_LEFT, BEETLE_NIPPING, 0);
    clock_cuckoo(game, (Vec2){ 440.0f, 86.0f }, (Vec2){ 440.0f, 76.0f }, FACING_LEFT, CUCKOO_PERCHED, 0.5f);
    Player *him = &game->player;
    game_place_player(game, (Vec2){ s_clock_at + 96.0f, 192.0f }, FACING_RIGHT);
    game->camera.x = s_clock_at;
    him->has_lantern = true;
    him->lantern_is_watch = true;
    game->clocktower.pulse = WATCH_PULSE_FRAME_TIME * 2.5f;
    game->clocktower.pulse_at = (Vec2){ him->body.pos.x + him->body.size.x / 2.0f, him->body.pos.y + him->body.size.y / 2.0f };
    const bool ok = clock_save(canvas, &scene, dir, "502_clock_bell_chamber");
    game_free(game);
    return ok;
}

/* The glimpse past Arctic Falls' pole. */
static bool clock_peek(Canvas *canvas, int view_w, const char *dir)
{
    s_clock_at = 0.0f;
    Scene scene;
    if (!falls_scene(&scene, view_w, 21u)) {
        return false;
    }
    Game *game = &scene.game;
    falls_stand_at(&scene, game->goal_col - 6, game->goal_row);
    const bool ok = clock_save(canvas, &scene, dir, "503_clock_peek");
    game_free(game);
    return ok;
}

/* ---- Strips: drawn straight onto their own surfaces, one pixel a pixel. ----------------------------------------- */

typedef struct ClockSheet {
    SDL_Surface *target;
    SDL_Renderer *renderer;
} ClockSheet;

static bool clock_sheet_begin(ClockSheet *sheet, int w, int h)
{
    sheet->target = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    sheet->renderer = sheet->target != NULL ? SDL_CreateSoftwareRenderer(sheet->target) : NULL;
    if (sheet->renderer == NULL) {
        SDL_FreeSurface(sheet->target);
        return false;
    }
    SDL_SetRenderDrawColor(sheet->renderer, 58, 62, 92, 255);
    SDL_RenderClear(sheet->renderer);
    return true;
}

static bool clock_sheet_end(ClockSheet *sheet, const char *dir, const char *name)
{
    char path[512];
    snprintf(path, sizeof path, "%s/%s.bmp", dir, name);
    SDL_RenderPresent(sheet->renderer);
    const bool ok = SDL_SaveBMP(sheet->target, path) == 0;
    printf("wrote %s\n", path);
    SDL_DestroyRenderer(sheet->renderer);
    SDL_FreeSurface(sheet->target);
    return ok;
}

static void clock_label(SDL_Renderer *renderer, const char *text, int x, int y)
{
    const TextStyle style = text_style_plain(0x101020, 0xffffff, 0xffffff);
    text_draw(renderer, text, x, y, 1, &style);
}

/* A row of frames standing on `floor_y`, `step` apart. */
static void clock_row(SDL_Renderer *renderer, const ClockFrame *const *frames, int count, const WreckKey *keys, int mid, int up, int mid_up, int radius, int x, int floor_y, int step)
{
    for (int i = 0; i < count; i++) {
        shape_begin(radius);
        clock_art_stamp(frames[i], keys, mid, up, mid_up, 1);
        shape_end(renderer, x + i * step, floor_y - mid_up, CLOCK_INK, CLOCK_RIM);
    }
}

static bool clock_poses(const char *dir)
{
    ClockSheet sheet;
    if (!clock_sheet_begin(&sheet, 640, 904)) {
        return false;
    }
    SDL_Renderer *r = sheet.renderer;
    const ClockFrame *beetle[18];
    for (int i = 0; i < 6; i++) {
        beetle[i] = &art_beetle_crawl[i];
    }
    for (int i = 0; i < 4; i++) {
        beetle[6 + i] = &art_beetle_ride[i];
    }
    for (int i = 0; i < 3; i++) {
        beetle[10 + i] = &art_beetle_idle[i];
    }
    beetle[13] = &art_beetle_rear[0];
    beetle[14] = &art_beetle_rear[1];
    beetle[15] = &art_beetle_nip;
    beetle[16] = &art_beetle_hit[0];
    beetle[17] = &art_beetle_hit[1];
    clock_label(r, "COG BEETLE: crawl 6, ride 4 / idle 3, rear 2, nip, hit 2 / verdigris and bronze shells", 4, 3);
    clock_row(r, beetle, 10, k_beetle_keys_0, BEETLE_ART_MID, BEETLE_ART_UP, BEETLE_MID_UP, BEETLE_RADIUS, 30, 40, 60);
    clock_row(r, beetle + 10, 8, k_beetle_keys_0, BEETLE_ART_MID, BEETLE_ART_UP, BEETLE_MID_UP, BEETLE_RADIUS, 30, 70, 60);
    clock_row(r, beetle, 1, k_beetle_keys_1, BEETLE_ART_MID, BEETLE_ART_UP, BEETLE_MID_UP, BEETLE_RADIUS, 530, 70, 60);
    clock_row(r, beetle, 1, k_beetle_keys_2, BEETLE_ART_MID, BEETLE_ART_UP, BEETLE_MID_UP, BEETLE_RADIUS, 590, 70, 60);
    const ClockFrame *bird[15];
    for (int i = 0; i < 6; i++) {
        bird[i] = &art_cuckoo_dive[i];
    }
    bird[6] = &art_cuckoo_flap;
    bird[7] = &art_cuckoo_launch;
    bird[8] = &art_cuckoo_home[0];
    bird[9] = &art_cuckoo_home[1];
    bird[10] = &art_cuckoo_perch[0];
    bird[11] = &art_cuckoo_perch[1];
    bird[12] = &art_cuckoo_hit[0];
    bird[13] = &art_cuckoo_hit[1];
    clock_label(r, "CUCKOO SENTRY: dive 6, calling / launch, home 2, perch 2, hit 2 / its door shut, calling, open", 4, 80);
    clock_row(r, bird, 7, k_cuckoo_keys, CUCKOO_ART_MID, CUCKOO_ART_UP, CUCKOO_MID_UP, CUCKOO_RADIUS, 34, 140, 62);
    clock_row(r, bird + 7, 7, k_cuckoo_keys, CUCKOO_ART_MID, CUCKOO_ART_UP, CUCKOO_MID_UP, CUCKOO_RADIUS, 34, 196, 62);
    for (int i = 0; i < 3; i++) {
        draw_clock_door_at(r, i, 490 + i * 50, 192);
    }
    const ClockFrame *gar[16];
    for (int i = 0; i < 3; i++) {
        gar[i] = &art_gargoyle_idle[i];
    }
    for (int i = 0; i < 4; i++) {
        gar[3 + i] = &art_gargoyle_rear[i];
    }
    for (int i = 0; i < 5; i++) {
        gar[7 + i] = &art_gargoyle_slam[i];
    }
    gar[12] = &art_gargoyle_recover[0];
    gar[13] = &art_gargoyle_recover[1];
    gar[14] = &art_gargoyle_hit[0];
    gar[15] = &art_gargoyle_hit[1];
    clock_label(r, "CHIME GARGOYLE: idle 3, rear 4 / slam 5, recover 2, hit 2 / the sound ring as it runs", 4, 206);
    for (int i = 0; i < 16; i++) {
        clock_row(r, gar + i, 1, k_gargoyle_keys, GARGOYLE_ART_MID, GARGOYLE_ART_UP, GARGOYLE_MID_UP, GARGOYLE_RADIUS, 48 + (i % 6) * 104, 296 + (i / 6) * 88, 0);
    }
    for (int i = 0; i < 2; i++) {
        draw_chime_ring_at(r, 470 + i * 110, 470, 18.0f + (float)i * 40.0f);
    }
    clock_label(r, "CLOCK-MICE: trapped 3, cracking, free 3 / CHRONO WATCH: icon, hanging, in hand shut, ajar, open", 4, 490);
    Villager mouse = { .active = true };
    for (int i = 0; i < 7; i++) {
        const ClockFrame *frame = i < 3 ? &art_mouse_case[i] : (i == 3 ? &art_mouse_crack : &art_mouse_free[i - 4]);
        clock_art_draw(r, frame, i % 2 == 0 ? k_mouse_keys_0 : k_mouse_keys_1, MOUSE_ART_MID, MOUSE_ART_UP, 24 + i * 40, 550);
    }
    (void)mouse;
    clock_art_draw(r, &art_watch_icon, k_watch_keys, 8, 16, 320, 550);
    for (int i = 0; i < 3; i++) {
        clock_art_draw(r, &art_watch_hang[i], k_watch_keys, WATCH_HANG_MID, WATCH_HANG_H, 360 + i * 38, 550);
        draw_held_chrono_watch_at(r, 500 + i * 36, 524, 1, i);
    }
    clock_label(r, "THE TIME PULSE: five frames, and below them the charged one", 4, 560);
    for (int i = 0; i < 5; i++) {
        draw_watch_pulse_at(r, 66 + i * 127, 636, i, false);
    }
    for (int i = 0; i < 4; i++) {
        draw_watch_pulse_at(r, 66 + i * 160, 802, i, true);
    }
    return clock_sheet_end(&sheet, dir, "504_clock_poses");
}

static bool clock_works(const char *dir, int view_w)
{
    s_clock_at = 0.0f;
    Canvas canvas;
    if (!canvas_create(&canvas, view_w)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 58, 62, 92, 255);
    SDL_RenderClear(r);
    Game game;
    memset(&game, 0, sizeof game);
    game.clocktower.present = true;
    clock_machine(&game, CMACH_GEAR, 36.0f, 40.0f, 30.0f, 1, 0.0f);
    clock_machine(&game, CMACH_GEAR, 92.0f, 40.0f, 18.0f, -1, 0.0f);
    clock_machine(&game, CMACH_PENDULUM, 150.0f, 6.0f, 80.0f, 0, 0.0f);
    clock_machine(&game, CMACH_PENDULUM, 200.0f, 6.0f, 80.0f, 1, 0.0f);
    clock_machine(&game, CMACH_RAIL, 250.0f, 30.0f, 44.0f, 1, 0.5f);
    clock_machine(&game, CMACH_LIFT, 310.0f, 56.0f, 40.0f, 0, 0.0f);
    clock_machine(&game, CMACH_RACK, 340.0f, 90.0f, 48.0f, 1, 0.0f);
    clock_machine(&game, CMACH_HAND, 70.0f, 150.0f, 60.0f, 0, 0.2f);
    clock_machine(&game, CMACH_HAND, 70.0f, 150.0f, 40.0f, 1, 0.8f);
    clock_machine(&game, CMACH_WEIGHT, 170.0f, 108.0f, 60.0f, 0, 0.0f);
    clock_machine(&game, CMACH_SPIKES, 230.0f, 210.0f, 60.0f, 0, 0.0f);
    draw_clock_supports(r, &game, 0, view_w);
    draw_clock_machines(r, &canvas.sheet, &game, 0, view_w);
    draw_clock_pawl_at(r, 290, 160, 0);
    draw_clock_pawl_at(r, 330, 160, 1);
    draw_clock_pawl_at(r, 370, 160, 2);
    SDL_RenderPresent(r);
    const bool ok = write_scaled(canvas.target, dir, "505_clock_works");
    canvas_destroy(&canvas);
    return ok;
}

/* The real level, as it is played: one screen at each of its set pieces (seed 7). */
static bool clock_level(const char *dir, int view_w)
{
    Canvas canvas;
    if (!canvas_create(&canvas, view_w)) {
        return false;
    }
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "clocktower"));
    Scene scene = { .view_w = view_w };
    fx_init(&scene.fx, view_w, SHOT_SEED);
    if (!game_init_stage(&scene.game, view_w, stage, 7u)) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    bool ok = true;
    int shot = 0;
    const int columns = game->map.cols - view_w / TILE_SIZE;
    for (int left = 0; ok && left < columns; left += view_w / TILE_SIZE - 1) {
        game->camera.x = (float)(left * TILE_SIZE);
        const int col = left + 3;
        for (int row = CLOCK_SHOT_FLOOR_ROW; row > 1; row--) {       /* stand him somewhere sensible at the left of the screen */
            if (!tilemap_is_solid(&game->map, col, row - 1) && tilemap_is_solid(&game->map, col, row)) {
                game_place_player(game, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, FACING_RIGHT);
                break;
            }
        }
        game->camera.x = (float)(left * TILE_SIZE);
        char name[32];
        snprintf(name, sizeof name, "%d_clock_level", 520 + shot++);
        ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* What only happens now and then: the brass panel half drawn up and gone, the watch's ring lingering and blinking, midnight. */
static bool clock_states(const char *dir, int view_w)
{
    Canvas canvas;
    if (!canvas_create(&canvas, view_w)) {
        return false;
    }
    Scene scene;
    s_clock_at = 0.0f;
    if (!clock_scene(&scene, view_w, 3)) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    game->clocktower.hung = true;
    clock_tiles(game, 8, 20, CLOCK_FLOOR_ROW - 4, CLOCK_FLOOR_ROW - 4, TILE_BRICK);
    clock_tiles(game, 24, 27, CLOCK_FLOOR_ROW - 4, CLOCK_FLOOR_ROW - 4, TILE_SHELF);
    (void)clock_panels_add(&game->clocktower.panels, &game->map, 8, CLOCK_FLOOR_ROW - 3, false);
    (void)clock_panels_add(&game->clocktower.panels, &game->map, 16, CLOCK_FLOOR_ROW - 3, false);
    (void)clock_props_add(&game->clocktower.props, CPROP_PANEL, 9.0f * (float)TILE_SIZE, (float)(CLOCK_FLOOR_ROW * TILE_SIZE), 0);
    (void)clock_props_add(&game->clocktower.props, CPROP_PANEL, 17.0f * (float)TILE_SIZE, (float)(CLOCK_FLOOR_ROW * TILE_SIZE), 0);
    game->clocktower.panels.items[0].state = CPANEL_SLIDING;
    game->clocktower.panels.items[0].timer = CLOCK_PANEL_SLIDE_TIME * 0.5f;
    game->clocktower.panels.items[1].state = CPANEL_OPEN;
    (void)clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = CMACH_PENDULUM, .x = 22.0f * (float)TILE_SIZE, .y = 24.0f, .size = 70.0f, .dir = 1 });
    (void)clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = CMACH_HAND, .x = 7.0f * (float)TILE_SIZE, .y = 60.0f, .size = 40.0f });
    game->clocktower.pulse = 1.0f;
    game->clocktower.pulse_at = (Vec2){ 5.0f * (float)TILE_SIZE, 180.0f };
    game->clocktower.stop_left = 2.0f;
    bool ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "550_clock_states");
    game->clocktower.stop_left = 0.55f;                                     /* blinking out, in the shudder of midnight */
    game->clocktower.finale = 0.3f;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "551_clock_midnight");
    game_free(game);
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_clocktower(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    bool ok = clock_foyer(&canvas, view.width, dir);
    ok = ok && clock_hall(&canvas, view.width, dir);
    ok = ok && clock_belfry(&canvas, view.width, dir);
    ok = ok && clock_peek(&canvas, view.width, dir);
    canvas_destroy(&canvas);
    return ok && clock_poses(dir) && clock_works(dir, view.width) && clock_level(dir, view.width) && clock_states(dir, view.width);
}

#endif /* BERNIE_CLOCKTOWER_SHOTS_H */
