/*
 * render_shots.c - Renders scripted scenes to BMP files without a display.
 *
 * Handy for reviewing the pixel art and poses, and as a visual smoke test:
 *   make shots      (writes BMP files into build/shots)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "core/config.h"
#include "presentation/fx.h"
#include "world/game.h"
#include "world/game_stage_clear.h"
#include "player/player_body.h"
#include "world/levels.h"
#include "core/input.h"
#include "render/draw_rock_shards.h"
#include "render/draw_transition.h"
#include "render/render.h"
#include "render/render_menu.h"
#include "render/room_art.h"
#include "world/house.h"
#include "render/render_worldmap.h"
#include "ui/worldmap.h"
#include "ui/menu.h"
#include "ui/pause.h"
#include "world/game_lava.h"
#include "world/stage.h"
#include "world/worlds.h"
#include "render/sprites.h"
#include "core/view.h"

#define SHOT_SCALE 4
#define SHOT_SEED 3u     /* the level, and the effects, the shots use */

typedef struct Scene {
    Game game;
    Fx fx;
    Input input;
    int view_w;     /* the screen's logical width, in pixels */
} Scene;

static void scene_tick(Scene *scene, uint32_t buttons)
{
    input_update(&scene->input, buttons);
    game_update(&scene->game, &scene->input);
    fx_update(&scene->fx, &scene->game);
}

static void scene_ticks(Scene *scene, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        scene_tick(scene, buttons);
    }
}

static bool scene_init(Scene *scene)
{
    scene->input = (Input){ 0, 0, 0 };
    fx_init(&scene->fx, scene->view_w, SHOT_SEED);
    if (!game_init_test_room(&scene->game, scene->view_w)) {
        return false;
    }
    scene_ticks(scene, 0, 5);
    return true;
}

/* Renders the scene scaled up by SHOT_SCALE with nearest-neighbour. */
static bool write_scaled(SDL_Surface *target, const char *dir, const char *name);

static bool save_shot(SDL_Renderer *renderer, SDL_Surface *target,
                      const SpriteSheet *sheet, const Scene *scene, bool debug,
                      const char *dir, const char *name)
{
    render_game(renderer, sheet, &scene->game, &scene->fx, debug);
    SDL_RenderPresent(renderer);
    return write_scaled(target, dir, name);
}

/* Writes what is on the target, scaled up by SHOT_SCALE. */
static bool write_scaled(SDL_Surface *target, const char *dir, const char *name)
{
    SDL_Surface *scaled = SDL_CreateRGBSurfaceWithFormat(
        0, target->w * SHOT_SCALE, target->h * SHOT_SCALE, 32,
        SDL_PIXELFORMAT_RGBA32);
    if (scaled == NULL ||
        SDL_BlitScaled(target, NULL, scaled, NULL) != 0) {
        fprintf(stderr, "scaling failed: %s\n", SDL_GetError());
        SDL_FreeSurface(scaled);
        return false;
    }

    char path[512];
    snprintf(path, sizeof path, "%s/%s.bmp", dir, name);
    const bool ok = SDL_SaveBMP(scaled, path) == 0;
    if (ok) {
        printf("wrote %s\n", path);
    } else {
        fprintf(stderr, "could not write %s: %s\n", path, SDL_GetError());
    }
    SDL_FreeSurface(scaled);
    return ok;
}

/* Draws the sprite atlas at native size on a grey backdrop. */
static bool save_atlas(SDL_Renderer *renderer, SDL_Surface *target,
                       const SpriteSheet *sheet, const char *dir)
{
    SDL_SetRenderDrawColor(renderer, 96, 96, 112, 255);
    SDL_RenderClear(renderer);
    SDL_Rect dst = { 0, 0, 0, 0 };
    SDL_QueryTexture(sheet->atlas, NULL, NULL, &dst.w, &dst.h);
    SDL_RenderCopy(renderer, sheet->atlas, NULL, &dst);
    SDL_RenderPresent(renderer);

    SDL_Surface *scaled = SDL_CreateRGBSurfaceWithFormat(
        0, target->w * SHOT_SCALE, target->h * SHOT_SCALE, 32,
        SDL_PIXELFORMAT_RGBA32);
    if (scaled == NULL || SDL_BlitScaled(target, NULL, scaled, NULL) != 0) {
        SDL_FreeSurface(scaled);
        return false;
    }
    char path[512];
    snprintf(path, sizeof path, "%s/atlas.bmp", dir);
    const bool ok = SDL_SaveBMP(scaled, path) == 0;
    printf(ok ? "wrote %s\n" : "could not write %s\n", path);
    SDL_FreeSurface(scaled);
    return ok;
}

/*
 * Every penguin sprite on a grey backdrop at native size: one row per size
 * (shortest at the top), the four frames along it, and Bernie at the left of
 * each row for scale. Two columns of rows, so it fits a screen.
 */
static bool save_penguin_sheet(SDL_Renderer *renderer, SDL_Surface *target,
                               const SpriteSheet *sheet, const char *dir)
{
    SDL_SetRenderDrawColor(renderer, 96, 96, 112, 255);
    SDL_RenderClear(renderer);
    int row_y[2] = { 4, 4 };
    for (int size = 0; size < PENGUIN_SIZES; size++) {
        const int column = size < 4 ? 0 : 1;
        const int x0 = 2 + column * 128;
        const int feet = row_y[column] + 36;
        const SDL_Rect bernie = sheet->rects[PF_IDLE_0];
        SDL_Rect to = { x0, feet - bernie.h, bernie.w, bernie.h };
        SDL_RenderCopy(renderer, sheet->atlas, &bernie, &to);
        for (int frame = 0; frame < PENGUIN_FRAMES; frame++) {
            const SDL_Rect from = sheet->rects[sprite_penguin(size, (PenguinFrame)frame)];
            to = (SDL_Rect){ x0 + 24 + frame * 26, feet - from.h + 1, from.w, from.h };
            SDL_RenderCopy(renderer, sheet->atlas, &from, &to);
        }
        row_y[column] += 42;
    }
    SDL_RenderPresent(renderer);

    SDL_Surface *scaled = SDL_CreateRGBSurfaceWithFormat(
        0, target->w * SHOT_SCALE, target->h * SHOT_SCALE, 32,
        SDL_PIXELFORMAT_RGBA32);
    if (scaled == NULL || SDL_BlitScaled(target, NULL, scaled, NULL) != 0) {
        SDL_FreeSurface(scaled);
        return false;
    }
    char path[512];
    snprintf(path, sizeof path, "%s/55_penguin_sheet.bmp", dir);
    const bool ok = SDL_SaveBMP(scaled, path) == 0;
    printf(ok ? "wrote %s\n" : "could not write %s\n", path);
    SDL_FreeSurface(scaled);
    return ok;
}

/* A software-rendered screen of a given logical width, plus its art. */
typedef struct Canvas {
    SDL_Surface *target;
    SDL_Renderer *renderer;
    SpriteSheet sheet;
} Canvas;

static bool canvas_create(Canvas *canvas, int width)
{
    memset(canvas, 0, sizeof *canvas);
    canvas->target = SDL_CreateRGBSurfaceWithFormat(
        0, width, SCREEN_H, 32, SDL_PIXELFORMAT_RGBA32);
    if (canvas->target != NULL) {
        canvas->renderer = SDL_CreateSoftwareRenderer(canvas->target);
    }
    if (canvas->renderer != NULL &&
        sprites_create(&canvas->sheet, canvas->renderer, width)) {
        return true;
    }
    SDL_DestroyRenderer(canvas->renderer);
    SDL_FreeSurface(canvas->target);
    return false;
}

static void canvas_destroy(Canvas *canvas)
{
    sprites_destroy(&canvas->sheet);
    SDL_DestroyRenderer(canvas->renderer);
    SDL_FreeSurface(canvas->target);
}

/* ---- Motion strips: one animation, sampled, side by side ------------------ */

#define STRIP_CELL_W 56
#define STRIP_CELL_H 52
#define STRIP_SCALE 3

typedef struct Strip {
    SDL_Surface *surface;
    int cells;
    int used;
} Strip;

static bool strip_create(Strip *strip, int cells)
{
    strip->cells = cells;
    strip->used = 0;
    strip->surface = SDL_CreateRGBSurfaceWithFormat(
        0, STRIP_CELL_W * cells, STRIP_CELL_H, 32, SDL_PIXELFORMAT_RGBA32);
    return strip->surface != NULL;
}

/* Renders the scene and keeps the patch of screen around Bernie. */
static void strip_sample(Strip *strip, const Canvas *canvas, const Scene *scene)
{
    if (strip->used >= strip->cells) {
        return;
    }
    render_game(canvas->renderer, &canvas->sheet, &scene->game, &scene->fx,
                false);
    SDL_RenderPresent(canvas->renderer);

    const Body *body = &scene->game.player.body;
    const int cx = (int)(body->pos.x + body->size.x / 2.0f -
                         scene->game.camera.x + 0.5f);
    const int feet = (int)(body->pos.y + body->size.y + 0.5f);
    SDL_Rect from = { cx - STRIP_CELL_W / 2, feet - STRIP_CELL_H + 6,
                      STRIP_CELL_W, STRIP_CELL_H };
    SDL_Rect to = { strip->used * STRIP_CELL_W, 0, STRIP_CELL_W,
                    STRIP_CELL_H };
    SDL_BlitSurface(canvas->target, &from, strip->surface, &to);
    strip->used++;
}

static bool strip_save(Strip *strip, const char *dir, const char *name)
{
    SDL_Surface *scaled = SDL_CreateRGBSurfaceWithFormat(
        0, strip->surface->w * STRIP_SCALE, strip->surface->h * STRIP_SCALE,
        32, SDL_PIXELFORMAT_RGBA32);
    char path[512];
    snprintf(path, sizeof path, "%s/%s.bmp", dir, name);
    const bool ok = scaled != NULL &&
                    SDL_BlitScaled(strip->surface, NULL, scaled, NULL) == 0 &&
                    SDL_SaveBMP(scaled, path) == 0;
    printf(ok ? "wrote %s\n" : "could not write %s\n", path);
    SDL_FreeSurface(scaled);
    SDL_FreeSurface(strip->surface);
    return ok;
}

/* Holds `buttons` for `ticks`, sampling every `every` ticks. */
static void strip_run(Strip *strip, const Canvas *canvas, Scene *scene,
                      uint32_t buttons, int ticks, int every)
{
    for (int i = 0; i < ticks; i++) {
        scene_tick(scene, buttons);
        if (i % every == every - 1) {
            strip_sample(strip, canvas, scene);
        }
    }
}

/* How Bernie moves: starting a run, a jump, a hard stop, a skid, standing. */
static bool shoot_motion_strips(const Canvas *canvas, const char *dir)
{
    Scene scene = { .view_w = canvas->target->w };
    Strip strip;
    bool ok = true;

    /* Standing for a few seconds: breathing, a blink, then tapping a foot. */
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    for (int i = 0; ok && i < 16; i++) {
        scene_ticks(&scene, 0, 30);
        strip_sample(&strip, canvas, &scene);
    }
    ok = ok && strip_save(&strip, dir, "40_motion_idle");
    game_free(&scene.game);

    /* Setting off and running: every 3 ticks. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    strip_run(&strip, canvas, &scene, BUTTON_RIGHT, 48, 3);
    ok = ok && strip_save(&strip, dir, "41_motion_run");
    game_free(&scene.game);

    /* A standing jump, up and down and the landing: every 3 ticks. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    strip_run(&strip, canvas, &scene, BUTTON_JUMP, 24, 3);
    strip_run(&strip, canvas, &scene, 0, 39, 3);
    ok = ok && strip_save(&strip, dir, "42_motion_jump");
    game_free(&scene.game);

    /* Run, then turn hard: the skid and the turn. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    scene_ticks(&scene, BUTTON_RIGHT, 40);
    strip_run(&strip, canvas, &scene, BUTTON_LEFT, 32, 2);
    ok = ok && strip_save(&strip, dir, "43_motion_skid");
    game_free(&scene.game);

    /* A somersault dropped onto the stack of two presents: both are smashed. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    {
        const int pad = (scene.game.map.cols - 16) / 2;
        scene.game.player.body.pos = (Vec2){
            (float)((pad + 12) * TILE_SIZE) + 2.0f,
            12.0f * TILE_SIZE - PLAYER_HEIGHT - 88.0f };
        scene.game.player.on_ground = false;
        scene_ticks(&scene, 0, 4);
        strip_sample(&strip, canvas, &scene);
        scene_tick(&scene, BUTTON_JUMP);        /* the second press */
        strip_sample(&strip, canvas, &scene);
        strip_run(&strip, canvas, &scene, 0, 56, 4);
    }
    ok = ok && strip_save(&strip, dir, "45_motion_somersault_smash");
    game_free(&scene.game);

    /* Shift in front of a cane: bend, grab, wind up, throw, and it shatters. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    scene.game.player.body.pos.x = scene.game.canes.items[0].base.x - 6.0f;
    scene_ticks(&scene, 0, 4);
    strip_run(&strip, canvas, &scene, BUTTON_SNOW, 64, 4);
    ok = ok && strip_save(&strip, dir, "46_motion_cane_throw");
    game_free(&scene.game);

    /* One sword strike, a cell per tick, on a present in reach. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    {
        scene.game.player.body.pos.x = scene.game.canes.items[0].base.x - 6.0f;
        const int pad = (scene.game.map.cols - 16) / 2;
        scene_ticks(&scene, 0, 4);
        scene_ticks(&scene, BUTTON_DOWN, 4);
        scene_ticks(&scene, 0, 12);
        tilemap_set(&scene.game.map, pad + 4, 11, TILE_PRESENT);
        strip_run(&strip, canvas, &scene, BUTTON_PUNCH, 1, 1);
        strip_run(&strip, canvas, &scene, 0, 15, 1);
    }
    ok = ok && strip_save(&strip, dir, "54_motion_sword_strike");
    game_free(&scene.game);

    /* A sword in hand, thrown with Shift: wind-up, release, the cane shatters. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    {
        scene.game.player.body.pos.x = scene.game.canes.items[0].base.x - 6.0f;
        const int pad = (scene.game.map.cols - 16) / 2;
        tilemap_set(&scene.game.map, pad + 4, 11, TILE_PRESENT);
        scene_ticks(&scene, 0, 4);
        strip_run(&strip, canvas, &scene, BUTTON_DOWN, 6, 6);
        strip_run(&strip, canvas, &scene, 0, 12, 12);
        strip_run(&strip, canvas, &scene, BUTTON_SNOW, 60, 4);
    }
    ok = ok && strip_save(&strip, dir, "49_motion_sword_throw");
    game_free(&scene.game);

    /* Ducking in front of a cane: it becomes a sword; two swings at presents. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    {
        const float x = scene.game.canes.items[0].base.x - 6.0f;
        scene.game.player.body.pos.x = x;
        const int pad = (scene.game.map.cols - 16) / 2;
        tilemap_set(&scene.game.map, pad + 4, 11, TILE_PRESENT);
        scene_ticks(&scene, 0, 4);
        strip_run(&strip, canvas, &scene, BUTTON_DOWN, 8, 4);
        strip_run(&strip, canvas, &scene, 0, 12, 4);
        strip_run(&strip, canvas, &scene, BUTTON_PUNCH, 1, 1);
        strip_run(&strip, canvas, &scene, 0, 40, 4);
        tilemap_set(&scene.game.map, pad + 4, 11, TILE_PRESENT);
        strip_run(&strip, canvas, &scene, BUTTON_PUNCH, 1, 1);
    }
    ok = ok && strip_save(&strip, dir, "47_motion_cane_sword");
    game_free(&scene.game);

    /* The fifth hit: the sword smashes the present and breaks with it. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    {
        const int pad = (scene.game.map.cols - 16) / 2;
        scene.game.player.body.pos.x = scene.game.canes.items[0].base.x - 6.0f;
        canes_take(&scene.game.canes, 0);       /* the one in his hand */
        scene.game.player.sword_hits = 1;
        tilemap_set(&scene.game.map, pad + 4, 11, TILE_PRESENT);
        scene_ticks(&scene, 0, 4);
        strip_sample(&strip, canvas, &scene);
        scene_tick(&scene, BUTTON_PUNCH);
        strip_run(&strip, canvas, &scene, 0, 60, 4);
    }
    ok = ok && strip_save(&strip, dir, "48_motion_cane_breaks");
    game_free(&scene.game);

    /* The golden boomerang: duck in front of it, then the throw, a cell every
     * other tick: coil, wind-up, the snap, the follow-through, and on. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    {
        scene.game.player.body.pos.x = scene.game.boomerang_item.base.x - 6.0f;
        scene_ticks(&scene, 0, 4);
        strip_run(&strip, canvas, &scene, BUTTON_DOWN, 4, 4);
        scene_ticks(&scene, 0, 10);
        strip_run(&strip, canvas, &scene, BUTTON_SNOW, 1, 1);
        strip_run(&strip, canvas, &scene, 0, 29, 2);
    }
    ok = ok && strip_save(&strip, dir, "56_motion_boomerang_throw");
    game_free(&scene.game);

    /* The throws in mid-air: a jump, then Shift at the height of it. */
    for (int what = 0; what < 2; what++) {
        scene = (Scene){ .view_w = canvas->target->w };
        ok = ok && scene_init(&scene) && strip_create(&strip, 16);
        if (what == 0) {
            scene.game.player.has_boomerang = true;
        } else {
            scene.game.player.sword_hits = PLAYER_SWORD_HITS;
        }
        scene.game.player.body.pos.x = 2.0f * (float)TILE_SIZE;
        scene_ticks(&scene, 0, 4);
        strip_run(&strip, canvas, &scene, BUTTON_JUMP | BUTTON_RIGHT, 14, 2);
        strip_run(&strip, canvas, &scene, BUTTON_JUMP | BUTTON_RIGHT | BUTTON_SNOW, 1, 1);
        strip_run(&strip, canvas, &scene, BUTTON_RIGHT, 29, 2);
        ok = ok && strip_save(&strip, dir, what == 0 ? "57_motion_air_boomerang"
                                                      : "58_motion_air_cane");
        game_free(&scene.game);
    }

    /* Swapping: a cane in hand, ducking at the boomerang, and back. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    {
        scene.game.player.sword_hits = PLAYER_SWORD_HITS;
        canes_clear(&scene.game.canes);
        scene.game.player.body.pos.x = scene.game.boomerang_item.base.x - 6.0f;
        scene_ticks(&scene, 0, 4);
        strip_run(&strip, canvas, &scene, 0, 4, 2);
        strip_run(&strip, canvas, &scene, BUTTON_DOWN, 12, 2);
        strip_run(&strip, canvas, &scene, 0, 16, 4);
        strip_run(&strip, canvas, &scene, BUTTON_DOWN, 12, 2);
        strip_run(&strip, canvas, &scene, 0, 8, 4);
    }
    ok = ok && strip_save(&strip, dir, "59_motion_swap_items");
    game_free(&scene.game);

    /* Run, then let go: easing into standing. */
    scene = (Scene){ .view_w = canvas->target->w };
    ok = ok && scene_init(&scene) && strip_create(&strip, 16);
    scene_ticks(&scene, BUTTON_RIGHT, 40);
    strip_run(&strip, canvas, &scene, 0, 48, 3);
    ok = ok && strip_save(&strip, dir, "44_motion_stop");
    game_free(&scene.game);
    return ok;
}

/* The original 256-wide screen: every mechanic, one scene at a time. */
static bool shoot_standard_scenes(const Canvas *canvas, const char *dir)
{
    SDL_Renderer *renderer = canvas->renderer;
    SDL_Surface *target = canvas->target;
    const SpriteSheet sheet = canvas->sheet;
    Scene scene = { .view_w = canvas->target->w };
    bool ok = save_atlas(renderer, target, &sheet, dir);
    ok = ok && save_penguin_sheet(renderer, target, &sheet, dir);

    /* 1. Standing at the spawn point. */
    ok = ok && scene_init(&scene);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "01_idle");

    /* 2. Mid-run: a few frames of the walk cycle. */
    scene_ticks(&scene, BUTTON_RIGHT, 14);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "02_run_a");
    scene_ticks(&scene, BUTTON_RIGHT, 3);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "03_run_b");
    game_free(&scene.game);

    /* 3. Jumping, with hitboxes. */
    ok = ok && scene_init(&scene);
    scene_ticks(&scene, BUTTON_JUMP | BUTTON_RIGHT, 20);
    ok = ok && save_shot(renderer, target, &sheet, &scene, true, dir,
                         "04_jump_debug");
    game_free(&scene.game);

    /* 4. Ducking. */
    ok = ok && scene_init(&scene);
    scene_ticks(&scene, BUTTON_DOWN, 4);
    ok = ok && save_shot(renderer, target, &sheet, &scene, true, dir,
                         "05_duck_debug");
    game_free(&scene.game);

    /* 5. Punching presents: stand next to the stack and punch. */
    ok = ok && scene_init(&scene);
    scene.game.player.body.pos.x = 12.0f * TILE_SIZE - 12.0f;
    scene_ticks(&scene, 0, 3);
    scene_tick(&scene, BUTTON_PUNCH);
    scene_ticks(&scene, 0, 8);
    ok = ok && save_shot(renderer, target, &sheet, &scene, true, dir,
                         "06_punch_debug");
    scene_ticks(&scene, 0, 20);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "07_after_punch");
    game_free(&scene.game);

    /* 5b. The punch shatters a present just like a head bump does. */
    ok = ok && scene_init(&scene);
    scene.game.player.body.pos.x = 12.0f * TILE_SIZE - 12.0f;
    scene_ticks(&scene, 0, 3);
    scene_tick(&scene, BUTTON_PUNCH);
    for (int i = 0; i < 30 &&
         debris_pool_active_count(&scene.game.debris) == 0; i++) {
        scene_tick(&scene, 0);
    }
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "17_punch_shatter_a");
    scene_ticks(&scene, 0, 5);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "18_punch_shatter_b");
    scene_ticks(&scene, 0, 8);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "19_punch_shatter_c");
    game_free(&scene.game);

    /* 6. Throwing: hold Shift, and the ball is in flight. */
    ok = ok && scene_init(&scene);
    scene_ticks(&scene, BUTTON_SNOW, 36);
    ok = ok && save_shot(renderer, target, &sheet, &scene, true, dir,
                         "08_throw_debug");
    game_free(&scene.game);

    /* 6b. Holding Shift: bend, scoop, wind-up, swing, release. Each shot is
     * the tick at the middle of its phase, with a snowball in flight last. */
    ok = ok && scene_init(&scene);
    scene.game.player.body.pos.x = 6.5f * TILE_SIZE;   /* clear of the bars */
    scene_ticks(&scene, 0, 3);
    static const struct { int ticks; const char *name; } k_snow_shots[] = {
        { 3, "26_snow_bend" }, { 7, "27_snow_scoop" },
        { 8, "28_snow_wind" }, { 5, "29_snow_swing" },
        { 6, "30_snow_throw" },
    };
    for (size_t i = 0; i < sizeof k_snow_shots / sizeof k_snow_shots[0]; i++) {
        scene_ticks(&scene, BUTTON_SNOW, k_snow_shots[i].ticks);
        ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                             k_snow_shots[i].name);
    }
    game_free(&scene.game);

    /* 6b. A candy cane planted in the snow: Bernie walks behind it, and in
     * front of it Shift throws the cane instead of snow. */
    ok = ok && scene_init(&scene);
    {
        const Cane *cane = &scene.game.canes.items[0];
        scene.game.player.body.pos.x = cane->base.x - 14.0f;
        scene_ticks(&scene, 0, 3);
        scene_ticks(&scene, BUTTON_RIGHT, 6);       /* walking into it... */
        ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                             "50_cane_behind");
        scene_ticks(&scene, 0, 30);
        ok = ok && save_shot(renderer, target, &sheet, &scene, true, dir,
                             "51_cane_debug");
        scene_ticks(&scene, BUTTON_SNOW, 30);       /* ...in hand, winding up */
        ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                             "52_cane_wind");
        scene_ticks(&scene, BUTTON_SNOW, 8);
        ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                             "53_cane_swing");
    }
    game_free(&scene.game);

    /* 6c. The golden boomerang: stuck in the snow, taken, thrown, and its
     * flight: out, the turn, back and into his hand. */
    ok = ok && scene_init(&scene);
    {
        scene.game.player.body.pos.x = scene.game.boomerang_item.base.x - 40.0f;
        scene_ticks(&scene, 0, 3);
        ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                             "60_boomerang_item");
        /* An open stretch of snow for the flight: the room's blocks are cleared. */
        const int ground = (int)(scene.game.spawn.y / (float)TILE_SIZE);
        for (int col = 0; col < scene.game.map.cols; col++) {
            for (int row = 0; row < ground; row++) {
                tilemap_set(&scene.game.map, col, row, TILE_EMPTY);
            }
        }
        scene.game.player.body.pos.x = scene.game.boomerang_item.base.x - 6.0f;
        scene_ticks(&scene, 0, 3);
        ok = ok && save_shot(renderer, target, &sheet, &scene, true, dir,
                             "61_boomerang_item_debug");
        scene_ticks(&scene, BUTTON_DOWN, 3);
        scene_ticks(&scene, 0, 12);
        ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                             "62_boomerang_carried");
        scene.game.player.body.pos.x = 1.5f * (float)TILE_SIZE; /* room to fly */
        scene_ticks(&scene, 0, 4);
        scene_ticks(&scene, BUTTON_SNOW, 1);
        scene_ticks(&scene, 0, 8);
        ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                             "63_boomerang_windup");
        scene_ticks(&scene, 0, 9);
        ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                             "64_boomerang_release");
        static const struct { int ticks; const char *name; } k_flight[] = {
            { 22, "65_boomerang_out" }, { 21, "66_boomerang_far" },
            { 11, "67_boomerang_turning" }, { 11, "68_boomerang_back" },
            { 21, "69_boomerang_home" }, { 17, "70_boomerang_home_in" },
        };
        for (size_t i = 0; i < sizeof k_flight / sizeof k_flight[0]; i++) {
            scene_ticks(&scene, 0, k_flight[i].ticks);
            ok = ok && save_shot(renderer, target, &sheet, &scene, i == 2, dir,
                                 k_flight[i].name);
        }
    }
    game_free(&scene.game);

    /* 7. Facing left on top of the floating platform. */
    ok = ok && scene_init(&scene);
    scene.game.player.body.pos = (Vec2){ 9.0f * TILE_SIZE,
                                         9.0f * TILE_SIZE - 22.0f };
    scene_ticks(&scene, BUTTON_LEFT, 6);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "09_left_on_platform");
    game_free(&scene.game);

    /* 8. Uppercutting the floating present from underneath: the rise,
     * the hit and the shatter. */
    ok = ok && scene_init(&scene);
    scene.game.player.body.pos.x = 11.0f * TILE_SIZE + 2.0f;
    scene_ticks(&scene, 0, 3);
    for (int i = 0; i < 60 && scene.game.player.body.pos.y >
                              9.0f * TILE_SIZE + 6.0f; i++) {
        scene_tick(&scene, BUTTON_JUMP);
    }
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "10_uppercut_rise");
    for (int i = 0; i < 60 &&
         debris_pool_active_count(&scene.game.debris) == 0; i++) {
        scene_tick(&scene, BUTTON_JUMP);
    }
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "11_bump_a");
    scene_ticks(&scene, BUTTON_JUMP, 5);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "12_bump_b");
    scene_ticks(&scene, 0, 8);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "13_bump_c");
    scene_ticks(&scene, 0, 14);
    ok = ok && save_shot(renderer, target, &sheet, &scene, false, dir,
                         "14_bump_d");
    game_free(&scene.game);

    return ok;
}

/*
 * Widescreen: the logical width follows the display, so the room is centred
 * with the floor running on, and any leftover pixels show the world's wall.
 * Display sizes are real ones: 1366x768 (455 wide, wall slivers at the
 * sides) and 1920x1080 (480 wide, an exact fit).
 */
static bool shoot_wide_scene(const char *dir, int display_w, int display_h,
                             const char *name, bool debug)
{
    const ViewSize view = view_fit(display_w, display_h);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }

    Scene scene = { .view_w = view.width };
    bool ok = scene_init(&scene);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                         debug, dir, name);
    if (ok) {
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}


/* ---- The rooms of the house ------------------------------------------------ */

static bool save_canvas(Canvas *canvas, const char *dir, const char *name);

/* Bernie standing with his feet at (x, y), still. */
static void put_bernie(Game *game, float x, float y)
{
    Player *player = &game->player;
    player->body.pos = (Vec2){ x - player->body.size.x / 2.0f, y - player->body.size.y };
    player->body.vel = (Vec2){ 0.0f, 0.0f };
}

/* One shot of a room: its file name, the camera's x, where Bernie stands (his feet), and the ticks run before it (blinking lights move). */
typedef struct RoomView {
    const char *name;
    float camera;
    float x;
    float y;
    int ticks;
} RoomView;

#include "room_views_living_room.h"
#include "room_views_staircase.h"
#include "room_views_upper_staircase.h"
#include "room_views_bedroom.h"
#include "room_views_playroom.h"
#include "room_views_kitchen.h"

/* What is shot of each room: its key (`render-shots DIR room KEY`), its pano's name, its views. */
typedef struct RoomShots {
    HouseRoom room;
    const char *pano;
    const RoomView *views;
    size_t view_count;
} RoomShots;

#define VIEWS(array) array, sizeof (array) / sizeof (array)[0]
static const RoomShots k_room_shots[HOUSE_ROOM_COUNT] = {
    { HOUSE_LIVING_ROOM, "35_room_pano", VIEWS(k_views_living_room) },
    { HOUSE_STAIRCASE, "36_staircase_pano", VIEWS(k_views_staircase) },
    { HOUSE_UPPER_STAIRCASE, "37_upper_staircase_pano", VIEWS(k_views_upper_staircase) },
    { HOUSE_BEDROOM, "38_bedroom_pano", VIEWS(k_views_bedroom) },
    { HOUSE_PLAYROOM, "39_playroom_pano", VIEWS(k_views_playroom) },
    { HOUSE_KITCHEN, "40_kitchen_pano", VIEWS(k_views_kitchen) },
};

/* The whole room as one picture, 2x: how it is painted, before anyone walks in it. */
static bool shoot_room_pano(const char *dir, const RoomShots *shots)
{
    RoomLights lights;
    SDL_Surface *room = room_art_paint(shots->room, &lights);
    if (room == NULL) {
        return false;
    }
    SDL_Surface *scaled = SDL_CreateRGBSurfaceWithFormat(0, room->w * 2, room->h * 2, 32, SDL_PIXELFORMAT_RGBA32);
    char path[512];
    snprintf(path, sizeof path, "%s/%s.bmp", dir, shots->pano);
    const bool ok = scaled != NULL && SDL_BlitScaled(room, NULL, scaled, NULL) == 0 &&
                    SDL_SaveBMP(scaled, path) == 0;
    printf(ok ? "wrote %s\n" : "could not write %s\n", path);
    SDL_FreeSurface(scaled);
    SDL_FreeSurface(room);
    return ok;
}

/* A room played at 1920x1080 (480 wide): its pano, then its views along it, Bernie on each of its steps. */
static bool shoot_house_room(const char *dir, const RoomShots *shots)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!shoot_room_pano(dir, shots) || !canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene = { .view_w = view.width };
    scene.input = (Input){ 0, 0, 0 };
    fx_init(&scene.fx, scene.view_w, SHOT_SEED);
    bool ok = game_init_room(&scene.game, scene.view_w, shots->room);
    if (ok) {
        scene_ticks(&scene, 0, 40);
        for (size_t i = 0; ok && i < shots->view_count; i++) {
            const RoomView *at = &shots->views[i];
            put_bernie(&scene.game, at->x, at->y);
            scene.game.camera.x = at->camera;
            scene_ticks(&scene, 0, at->ticks);
            scene.game.camera.x = at->camera;
            render_game(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, false);
            ok = save_canvas(&canvas, dir, at->name);
        }
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

/* The fade between two rooms: the staircase, a quarter, half and three quarters of the way to black. */
static bool shoot_transition(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene = { .view_w = view.width };
    scene.input = (Input){ 0, 0, 0 };
    fx_init(&scene.fx, scene.view_w, SHOT_SEED);
    bool ok = game_init_room(&scene.game, scene.view_w, HOUSE_STAIRCASE);
    if (ok) {
        scene_ticks(&scene, 0, 40);
        const char *const names[] = { "41_transition_2", "41_transition_4", "41_transition_6" };
        for (int i = 0; ok && i < 3; i++) {
            render_game(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, false);
            draw_transition(canvas.renderer, view.width, (float)(2 * (i + 1)) / (float)TRANSITION_STEPS);
            ok = save_canvas(&canvas, dir, names[i]);
        }
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

/* The rooms of the house: all of them, or just the one with this key (NULL: all). False when the key is not a room's. */
static bool shoot_rooms(const char *dir, const char *key)
{
    HouseRoom only = HOUSE_LIVING_ROOM;
    if (key != NULL && !house_room_find(key, &only)) {
        fprintf(stderr, "no such room: %s\n", key);
        return false;
    }
    bool ok = true;
    for (int i = 0; ok && i < HOUSE_ROOM_COUNT; i++) {
        ok = (key != NULL && k_room_shots[i].room != only) || shoot_house_room(dir, &k_room_shots[i]);
    }
    return ok && (key != NULL || shoot_transition(dir));
}

/* ---- Generated levels ---------------------------------------------------- */

static int surface_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
    }
    return -1;
}

/* A bar leaves one tile clear above the ground, with bricks over that. */
static bool is_bar_column(const TileMap *map, int col)
{
    const int top = surface_row(map, col);
    return top >= 2 && tilemap_get(map, col, top - 1) == TILE_EMPTY &&
           tilemap_get(map, col, top - 2) == TILE_BRICK;
}

static bool is_block_column(const TileMap *map, int col)
{
    const int top = surface_row(map, col);
    return top >= 1 && tilemap_get(map, col, top - 1) != TILE_EMPTY;
}

static bool is_pit_column(const TileMap *map, int col)
{
    return surface_row(map, col) < 0;
}

static bool is_step_up(const TileMap *map, int col)
{
    return col > 0 && surface_row(map, col) >= 0 &&
           surface_row(map, col - 1) > surface_row(map, col);
}

typedef bool (*ColumnTest)(const TileMap *map, int col);

/* First column at or after `from` that passes `test`; -1 if there is none. */
static int find_column(const TileMap *map, int from, ColumnTest test)
{
    for (int col = from; col < map->cols; col++) {
        if (test(map, col)) {
            return col;
        }
    }
    return -1;
}

/* Stands Bernie `back` tiles before `col`, on the ground, and lets the camera
 * settle. */
static void stand_before(Scene *scene, int col, int back)
{
    const TileMap *map = &scene->game.map;
    const int at = col - back;
    const int row = surface_row(map, at);

    scene->game.player.body.pos = (Vec2){
        (float)(at * TILE_SIZE),
        (float)(row * TILE_SIZE) - scene->game.player.body.size.y };
    scene_ticks(scene, 0, 4);
}

static bool shoot_level_scene(Canvas *canvas, Scene *scene, const char *dir,
                              const char *name, ColumnTest test, int back,
                              bool debug)
{
    const int col = find_column(&scene->game.map, 40, test);
    if (col < 0) {
        fprintf(stderr, "no column found for %s\n", name);
        return false;
    }
    stand_before(scene, col, back);
    return save_shot(canvas->renderer, canvas->target, &canvas->sheet, scene,
                     debug, dir, name);
}

/* The real game at 1920x1080: the start, then each kind of hazard, then the
 * goal. */
/* Where penguin `index`'s feet are. */
static Vec2 penguin_feet(const Penguin *penguin)
{
    return (Vec2){ penguin->body.pos.x + penguin->body.size.x / 2.0f,
                   penguin->body.pos.y + penguin->body.size.y };
}

/* Bernie, feet on the ground, with his middle `x` pixels left of `feet`. */
static void put_bernie_left_of(Scene *scene, Vec2 feet, float gap)
{
    Player *player = &scene->game.player;
    player->body.pos = (Vec2){ feet.x - gap - player->body.size.x / 2.0f,
                               feet.y - player->body.size.y };
    player->body.vel = (Vec2){ 0.0f, 0.0f };
    scene_ticks(scene, 0, 3);
}

/* Writes the canvas as it is, scaled up like every other shot. */
static bool save_canvas(Canvas *canvas, const char *dir, const char *name)
{
    SDL_RenderPresent(canvas->renderer);
    SDL_Surface *scaled = SDL_CreateRGBSurfaceWithFormat(
        0, canvas->target->w * SHOT_SCALE, canvas->target->h * SHOT_SCALE, 32,
        SDL_PIXELFORMAT_RGBA32);
    if (scaled == NULL || SDL_BlitScaled(canvas->target, NULL, scaled, NULL) != 0) {
        SDL_FreeSurface(scaled);
        return false;
    }
    char path[512];
    snprintf(path, sizeof path, "%s/%s.bmp", dir, name);
    const bool ok = SDL_SaveBMP(scaled, path) == 0;
    printf(ok ? "wrote %s\n" : "could not write %s\n", path);
    SDL_FreeSurface(scaled);
    return ok;
}

/* Pines: every size and snow pattern beside Bernie, then in the level. */
static bool shoot_tree_scenes(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    bool ok = true;

    /* The sheet: sizes in three rows, the three snow patterns side by side. */
    SDL_SetRenderDrawColor(r, 52, 62, 98, 255);
    SDL_RenderClear(r);
    static const int k_first[3] = { 0, 3, 6 };
    static const int k_last[3] = { 2, 5, 7 };
    static const int k_base[3] = { 54, 128, 214 };
    for (int row = 0; row < 3; row++) {
        int x = 4;
        if (row == 0) {
            const SDL_Rect bernie = canvas.sheet.rects[PF_IDLE_0];
            const SDL_Rect to = { x, k_base[0] - bernie.h, bernie.w, bernie.h };
            SDL_RenderCopy(r, canvas.sheet.atlas, &bernie, &to);
            x += bernie.w + 6;
        }
        for (int size = k_first[row]; size <= k_last[row]; size++) {
            for (int look = 0; look < TREE_LOOKS; look++) {
                const SDL_Rect from = canvas.sheet.rects[sprite_tree(size, look)];
                const SDL_Rect to = { x, k_base[row] - (from.h - TREE_PAD_BELOW),
                                      from.w, from.h };
                SDL_RenderCopy(r, canvas.sheet.atlas, &from, &to);
                x += from.w;
            }
            x += 4;
        }
        SDL_SetRenderDrawColor(r, 235, 240, 255, 255);          /* the snow line */
        SDL_RenderDrawLine(r, 0, k_base[row], view.width, k_base[row]);
    }
    ok = ok && save_canvas(&canvas, dir, "75_tree_sheet");

    /* In the level: the first stretch with a few trees in view. */
    const LevelParams params = level_params_for_difficulty(0.3f);
    Scene scene = { .view_w = view.width };
    scene.input = (Input){ 0, 0, 0 };
    fx_init(&scene.fx, view.width, SHOT_SEED);
    ok = ok && game_init(&scene.game, view.width, SHOT_SEED, &params);
    if (ok) {
        Game *game = &scene.game;
        penguins_clear(&game->penguins);
        int best_col = -1;
        int best = 0;
        const int span = view.width / TILE_SIZE;
        for (int col = 0; col + span < game->map.cols; col += 4) {
            int here = 0;
            for (int i = 0; i < MAX_TREES; i++) {
                const Tree *t = &game->trees.items[i];
                const int c = (int)(t->base.x / (float)TILE_SIZE);
                here += (t->active && c >= col && c < col + span) ? 1 : 0;
            }
            if (here > best) {
                best = here;
                best_col = col;
            }
        }
        printf("trees: %d in the level, %d on the busiest screen\n",
               trees_count(&game->trees), best);
        ok = ok && best_col >= 0;
        if (ok) {
            stand_before(&scene, best_col + span / 2, 0);
            scene_ticks(&scene, 0, 30);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                                 &scene, false, dir, "76_trees_in_level");
        }
    }
    game_free(&scene.game);

    /* Walking in front of one tree and behind another. */
    ok = ok && game_init(&scene.game, view.width,SHOT_SEED, &params);
    fx_init(&scene.fx, view.width, SHOT_SEED);
    if (ok) {
        Game *game = &scene.game;
        penguins_clear(&game->penguins);
        trees_clear(&game->trees);
        const float y = game->spawn.y;
        const float x = game->player.body.pos.x;
        trees_add(&game->trees, (Vec2){ x - 34.0f, y }, 6, 1, false, false);
        trees_add(&game->trees, (Vec2){ x + 4.0f, y }, 4, 0, true, true);
        trees_add(&game->trees, (Vec2){ x + 52.0f, y }, 7, 2, false, false);
        trees_add(&game->trees, (Vec2){ x + 96.0f, y }, 2, 1, true, true);
        scene_ticks(&scene, 0, 20);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "77_tree_depth_a");
        scene.game.player.body.pos.x = x + 52.0f - 6.0f;     /* in front of the tall one */
        scene_ticks(&scene, 0, 10);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "78_tree_depth_b");
        scene.game.player.body.pos.x = x + 96.0f - 6.0f;     /* behind the little one */
        scene_ticks(&scene, 0, 10);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "79_tree_depth_c");

        /* Carrying a cane (and swinging it) behind a tree in front: all hidden together. */
        scene.game.player.sword_hits = PLAYER_SWORD_HITS;
        scene.game.player.body.pos.x = x + 96.0f - 14.0f;   /* half out from behind it */
        scene_ticks(&scene, 0, 10);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "80_tree_hides_cane");

        /* Walking past a cane in the snow with one in his hand: the planted one is in front. */
        trees_clear(&game->trees);
        canes_clear(&game->canes);
        canes_add(&game->canes, (Vec2){ x + 150.0f, y }, true);
        scene.game.player.body.pos.x = x + 150.0f - 8.0f;
        scene_ticks(&scene, 0, 10);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "81_cane_in_front_of_cane");

        /* Standing at the edge of a tree in front: his shadow fades out under it. */
        canes_clear(&game->canes);
        trees_clear(&game->trees);
        trees_add(&game->trees, (Vec2){ x + 200.0f, y }, 5, 1, false, true);
        trees_add(&game->trees, (Vec2){ x + 290.0f, y }, 2, 0, true, true);
        scene.game.player.sword_hits = 0;
        for (int step = 0; step < 4; step++) {
            static const float k_at[4] = { -14.0f, -8.0f, 6.0f, 80.0f };
            scene.game.player.body.pos.x = x + (step < 3 ? 200.0f : 290.0f) + k_at[step] - 6.0f;
            scene_ticks(&scene, 0, 8);
            static const char *const k_names[4] = { "82_tree_shadow_a",
                "83_tree_shadow_b", "84_tree_shadow_c", "85_tree_shadow_d" };
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                                 &scene, false, dir, k_names[step]);
        }
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* Where in `map` the lowest tile of the first ladder at or after `from` is. */
static bool find_ladder_base(const TileMap *map, int from, int *col, int *row)
{
    for (int c = from; c < map->cols; c++) {
        for (int r = map->rows - 1; r >= 0; r--) {
            if (tilemap_get(map, c, r) == TILE_LADDER &&
                tilemap_get(map, c, r + 1) != TILE_LADDER) {
                *col = c;
                *row = r;
                return true;
            }
        }
    }
    return false;
}

/* The four frames of the climb, each on a stretch of ladder, then the ladder
 * stretches on their own: the look of the rungs, the rail tops, the snow. */
static bool shoot_climb_sheet(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 52, 62, 98, 255);
    SDL_RenderClear(r);
    for (int i = 0; i < 4; i++) {
        const int x = 12 + i * 34;
        for (int row = 0; row < 5; row++) {
            const SpriteId id = row == 0 ? SPRITE_TILE_LADDER_TOP
                                         : SPRITE_TILE_LADDER_0 + (i + row) % LADDER_VARIANTS;
            const SDL_Rect from = canvas.sheet.rects[id];
            const SDL_Rect to = { x, 8 + row * TILE_SIZE, from.w, from.h };
            SDL_RenderCopy(r, canvas.sheet.atlas, &from, &to);
        }
        const SDL_Rect from = canvas.sheet.rects[PF_CLIMB_0 + i];
        const SDL_Rect to = { x + LADDER_SPRITE_W / 2 - SPRITE_PLAYER_SIZE / 2, 28 + (i % 2), from.w, from.h };
        SDL_RenderCopy(r, canvas.sheet.atlas, &from, &to);
    }
    /* The same four, not on a ladder, for a clear look at the drawing. */
    for (int i = 0; i < 4; i++) {
        const SDL_Rect from = canvas.sheet.rects[PF_CLIMB_0 + i];
        const SDL_Rect to = { 12 + i * 34, 110, from.w, from.h };
        SDL_RenderCopy(r, canvas.sheet.atlas, &from, &to);
    }
    const bool ok = save_canvas(&canvas, dir, "96_climb_sheet");
    canvas_destroy(&canvas);
    return ok;
}

/* Every frame of Bernie, ten to a row on the night-blue of the scene, with the
 * ground line under his feet, for a close look at the drawing. */
/* Every frame of the spinning coin, on a night-blue ground, next to Bernie's size. */
static bool shoot_coin_sheet(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 52, 62, 98, 255);
    SDL_RenderClear(r);
    for (int i = 0; i < COIN_SPIN_FRAMES; i++) {
        const SDL_Rect from = canvas.sheet.rects[SPRITE_COIN_0 + i];
        const SDL_Rect to = { 6 + i * 14, 6, from.w, from.h };
        SDL_RenderCopy(r, canvas.sheet.atlas, &from, &to);
    }
    const bool ok = save_canvas(&canvas, dir, "76_coin_sheet");
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_bernie_sheet(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 52, 62, 98, 255);
    SDL_RenderClear(r);
    for (int i = 0; i < PF_COUNT; i++) {
        const int col = i % 12;
        const int row = i / 12;
        const SDL_Rect from = canvas.sheet.rects[i];
        const SDL_Rect to = { 4 + col * 28, 4 + row * 28, from.w, from.h };
        SDL_SetRenderDrawColor(r, 232, 240, 255, 255);
        SDL_RenderDrawLine(r, to.x - 2, to.y + 24, to.x + 25, to.y + 24);
        SDL_RenderCopy(r, canvas.sheet.atlas, &from, &to);
    }
    const bool ok = save_canvas(&canvas, dir, "100_bernie_sheet");
    canvas_destroy(&canvas);
    return ok;
}

/*
 * Bernie climbing, close up: a strip of crops around him, one every few ticks
 * of a climb, in the real scene (ladder, scarf and all). Each crop is 40x44
 * game pixels, shown 6 times larger.
 */
static bool shoot_climb_zoom(const char *dir)
{
    enum { CROP_W = 40, CROP_H = 44, ZOOM = 6, FRAMES = 8, EVERY = 5 };
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    const LevelParams params = level_params_for_difficulty(0.3f);
    Scene scene = { .view_w = view.width };
    scene.input = (Input){ 0, 0, 0 };
    fx_init(&scene.fx, view.width, 3u);
    bool ok = game_init(&scene.game, view.width, 3u, &params);
    Game *game = &scene.game;
    int col = 0;
    int row = 0;
    ok = ok && find_ladder_base(&game->map, 12, &col, &row);
    SDL_Surface *strip = SDL_CreateRGBSurfaceWithFormat(
        0, CROP_W * ZOOM * FRAMES, CROP_H * ZOOM, 32, SDL_PIXELFORMAT_RGBA32);
    if (ok && strip != NULL) {
        penguins_clear(&game->penguins);
        game->player.body.pos = (Vec2){ (float)(col * TILE_SIZE + 2),
            (float)((row + 1) * TILE_SIZE) - game->player.body.size.y - 40.0f };
        scene_ticks(&scene, 0, 4);
        for (int i = 0; i < FRAMES; i++) {
            scene_ticks(&scene, BUTTON_UP | BUTTON_JUMP, EVERY);
            render_game(canvas.renderer, &canvas.sheet, game, &scene.fx, false);
            SDL_RenderPresent(canvas.renderer);
            const Player *pl = &game->player;
            const int cx = (int)floorf(pl->body.pos.x + pl->body.size.x / 2.0f -
                                       game->camera.x);
            const int fy = (int)floorf(pl->body.pos.y + pl->body.size.y);
            SDL_Rect from = { cx - CROP_W / 2, fy - CROP_H + 6, CROP_W, CROP_H };
            SDL_Rect to = { i * CROP_W * ZOOM, 0, CROP_W * ZOOM, CROP_H * ZOOM };
            SDL_BlitScaled(canvas.target, &from, strip, &to);
        }
        char path[512];
        snprintf(path, sizeof path, "%s/97_climb_zoom.bmp", dir);
        ok = SDL_SaveBMP(strip, path) == 0;
        printf(ok ? "wrote %s\n" : "could not write %s\n", path);
    }
    SDL_FreeSurface(strip);
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/*
 * Snowmen: every moment of the animation, from the real renderer. A snowman in
 * a real level is put into each phase at a chosen point of it (the game is not
 * run, so it stays there) and cropped, 4x: a sheet of 24 frames from friendly
 * through waking, scooping, winding up, throwing and recovering; then
 * a strip of one whole throw in the level, a frame every 3 ticks.
 */
typedef struct SnowShot {
    SnowmanPhase phase;
    float u;            /* how far through the phase */
    float eyes;
} SnowShot;

static float snow_phase_length(SnowmanPhase phase)
{
    switch (phase) {
    case SNOWMAN_WAKE:    return SNOWMAN_WAKE_TIME;
    case SNOWMAN_GLARE:   return 0.4f;
    case SNOWMAN_SCOOP:   return SNOWMAN_SCOOP_TIME;
    case SNOWMAN_WINDUP:  return SNOWMAN_WINDUP_TIME;
    case SNOWMAN_THROW:   return SNOWMAN_THROW_TIME;
    case SNOWMAN_RECOVER: return SNOWMAN_RECOVER_TIME;
    default:              return 1.0f;
    }
}

static bool shoot_snowmen(const char *dir)
{
    enum { CROP_W = 72, CROP_H = 84, ZOOM = 4, COLS = 6 };
    static const SnowShot k_frames[24] = {
        { SNOWMAN_CALM, 0.0f, 0.0f },
        { SNOWMAN_WAKE, 0.08f, 0.0f }, { SNOWMAN_WAKE, 0.22f, 0.55f },
        { SNOWMAN_WAKE, 0.35f, 0.85f }, { SNOWMAN_WAKE, 0.5f, 1.0f },
        { SNOWMAN_WAKE, 0.7f, 1.0f }, { SNOWMAN_WAKE, 0.9f, 1.0f },
        { SNOWMAN_GLARE, 0.5f, 1.0f },
        { SNOWMAN_SCOOP, 0.12f, 1.0f }, { SNOWMAN_SCOOP, 0.25f, 1.0f },
        { SNOWMAN_SCOOP, 0.45f, 1.0f }, { SNOWMAN_SCOOP, 0.6f, 1.0f },
        { SNOWMAN_SCOOP, 0.8f, 1.0f }, { SNOWMAN_SCOOP, 0.95f, 1.0f },
        { SNOWMAN_WINDUP, 0.5f, 1.0f }, { SNOWMAN_WINDUP, 1.0f, 1.0f },
        { SNOWMAN_THROW, 0.15f, 1.0f }, { SNOWMAN_THROW, 0.4f, 1.0f },
        { SNOWMAN_THROW, 0.55f, 1.0f }, { SNOWMAN_THROW, 0.8f, 1.0f },
        { SNOWMAN_RECOVER, 0.5f, 1.0f },
        { SNOWMAN_RECOVER, 0.15f, 1.0f }, { SNOWMAN_RECOVER, 0.85f, 1.0f },
        { SNOWMAN_GLARE, 0.1f, 1.0f } };
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    const LevelParams params = level_params_for_difficulty(0.3f);
    Scene scene = { .view_w = view.width };
    scene.input = (Input){ 0, 0, 0 };
    fx_init(&scene.fx, view.width, 3u);
    bool ok = game_init(&scene.game, view.width, 3u, &params);
    Game *game = &scene.game;
    Snowman *sm = NULL;
    for (int i = 0; ok && i < MAX_SNOWMEN && sm == NULL; i++) {
        sm = game->snowmen.items[i].active ? &game->snowmen.items[i] : NULL;
    }
    SDL_Surface *sheet = SDL_CreateRGBSurfaceWithFormat(
        0, CROP_W * ZOOM * COLS, CROP_H * ZOOM * 4, 32, SDL_PIXELFORMAT_RGBA32);
    if (ok && sm != NULL && sheet != NULL) {
        penguins_clear(&game->penguins);
        game->player.body.pos = (Vec2){ sm->base.x - 4000.0f, 0.0f };
        game->camera.x = sm->base.x - (float)view.width / 2.0f;
        for (int f = 0; f < 24; f++) {
            const SnowShot *shot = &k_frames[f];
            sm->phase = shot->phase;
            sm->time = shot->u * snow_phase_length(shot->phase);
            sm->rest = 0.4f;
            sm->eyes = shot->eyes;
            sm->released = shot->phase == SNOWMAN_THROW && shot->u >= SNOWMAN_RELEASE_AT;
            fx_update(&scene.fx, game);
            fx_update(&scene.fx, game);
            render_game(canvas.renderer, &canvas.sheet, game, &scene.fx, false);
            SDL_RenderPresent(canvas.renderer);
            const int sx = (int)floorf(sm->base.x - game->camera.x);
            SDL_Rect from = { sx - CROP_W / 2, (int)sm->base.y - CROP_H + 10,
                              CROP_W, CROP_H };
            SDL_Rect to = { (f % COLS) * CROP_W * ZOOM, (f / COLS) * CROP_H * ZOOM,
                            CROP_W * ZOOM, CROP_H * ZOOM };
            SDL_BlitScaled(canvas.target, &from, sheet, &to);
        }
        char path[512];
        snprintf(path, sizeof path, "%s/98_snowman_sheet.bmp", dir);
        ok = SDL_SaveBMP(sheet, path) == 0;
        printf(ok ? "wrote %s\n" : "could not write %s\n", path);
    }
    SDL_FreeSurface(sheet);

    /* A real encounter: Bernie stands 9 tiles off while it scoops, winds up and
     * throws; 9 frames, one every 12 ticks from just before the wind-up. */
    enum { E_W = 240, E_H = 150, E_ZOOM = 2, E_COLS = 3, E_FRAMES = 9 };
    SDL_Surface *strip = SDL_CreateRGBSurfaceWithFormat(
        0, E_W * E_ZOOM * E_COLS, E_H * E_ZOOM * 3, 32, SDL_PIXELFORMAT_RGBA32);
    if (ok && strip != NULL) {
        game_free(&scene.game);
        ok = game_init(&scene.game, view.width, 3u, &params);
        game = &scene.game;
        sm = NULL;
        for (int i = 0; ok && i < MAX_SNOWMEN && sm == NULL; i++) {
            sm = game->snowmen.items[i].active ? &game->snowmen.items[i] : NULL;
        }
        penguins_clear(&game->penguins);
        sm->awakens = true;                             /* this one must wake */
        sm->wake_range = SNOWMAN_WAKE_RANGE;
        const int col = (int)floorf(sm->base.x / (float)TILE_SIZE);
        const int stand = col + (sm->mirrored ? -9 : 9);
        int row = (int)floorf(sm->base.y / (float)TILE_SIZE) + 1;
        while (row < game->map.rows - 1 && !tilemap_is_solid(&game->map, stand, row)) {
            row++;
        }
        game->player.body.pos = (Vec2){ (float)(stand * TILE_SIZE) + 2.0f,
            (float)(row * TILE_SIZE) - game->player.body.size.y };
        game->camera.x = (sm->base.x + game->player.body.pos.x) / 2.0f -
                         (float)view.width / 2.0f;
        int frame = 0, since = 0;
        bool armed = false;
        for (int t = 0; t < 60 * 12 && frame < E_FRAMES; t++) {
            scene_tick(&scene, 0);
            armed = armed || (sm->phase == SNOWMAN_SCOOP && sm->time > 0.6f);
            if (!armed || since++ % 12 != 0) {
                continue;
            }
            render_game(canvas.renderer, &canvas.sheet, game, &scene.fx, false);
            SDL_RenderPresent(canvas.renderer);
            const int mid = (int)floorf((sm->base.x + game->player.body.pos.x) / 2.0f -
                                        game->camera.x);
            SDL_Rect from = { mid - E_W / 2, (int)sm->base.y - 70, E_W, E_H };
            SDL_Rect to = { (frame % E_COLS) * E_W * E_ZOOM,
                            (frame / E_COLS) * E_H * E_ZOOM, E_W * E_ZOOM,
                            E_H * E_ZOOM };
            SDL_BlitScaled(canvas.target, &from, strip, &to);
            frame++;
        }
        char path[512];
        snprintf(path, sizeof path, "%s/99_snowman_encounter.bmp", dir);
        ok = SDL_SaveBMP(strip, path) == 0;
        printf(ok ? "wrote %s\n" : "could not write %s\n", path);
    }
    SDL_FreeSurface(strip);
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* Terraces: a ledge over the path, a wooden ladder up to it, and the climb. */
static bool shoot_ladder_scenes(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    const LevelParams params = level_params_for_difficulty(0.3f);
    Scene scene = { .view_w = view.width };
    scene.input = (Input){ 0, 0, 0 };
    fx_init(&scene.fx, view.width, 3u);
    bool ok = game_init(&scene.game, view.width, 3u, &params);
    Game *game = &scene.game;
    int col = 0;
    int row = 0;
    ok = ok && find_ladder_base(&game->map, 12, &col, &row);
    if (ok) {
        penguins_clear(&game->penguins);
        /* Bernie below the ladder, then up it a step at a time. */
        game->player.body.pos = (Vec2){ (float)((col - 3) * TILE_SIZE),
                                        (float)((row + 1) * TILE_SIZE) -
                                        game->player.body.size.y };
        scene_ticks(&scene, 0, 30);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                             false, dir, "86_ladder_scene");
        game->player.body.pos.x = (float)(col * TILE_SIZE + 2);
        scene_ticks(&scene, BUTTON_UP | BUTTON_JUMP, 4);
        static const int k_ticks[5] = { 14, 30, 30, 40, 40 };
        static const char *const k_names[5] = { "87_climb_a", "88_climb_b",
            "89_climb_c", "90_climb_d", "91_climb_top" };
        for (int i = 0; i < 5; i++) {
            scene_ticks(&scene, BUTTON_UP | BUTTON_JUMP, k_ticks[i]);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                                 &scene, i == 0 ? true : false, dir, k_names[i]);
        }
        scene_ticks(&scene, BUTTON_RIGHT, 40);
        scene_ticks(&scene, BUTTON_LEFT, 40);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "92_on_the_ledge");
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The first stones of a second level: a row of them 7 or more tiles over the
 * path. Gives the column of the first one found and its row. */
static bool find_second_tier(const TileMap *map, int *col, int *row)
{
    for (int c = 12; c < map->cols; c++) {
        int ground = map->rows - 1;
        while (ground > 0 && tilemap_get(map, c, ground - 1) == TILE_GROUND) {
            ground--;
        }
        for (int r = 0; r <= ground - 7; r++) {
            const TileType t = tilemap_get(map, c, r);
            if (t == TILE_BRICK || t == TILE_PRESENT) {
                *col = c;
                *row = r;
                return true;
            }
        }
    }
    return false;
}

/* Two levels of stones, over a few seeds. */
static bool shoot_terrace_levels(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    bool ok = true;
    static const char *const k_names[3] = { "93_two_levels_a", "94_two_levels_b",
                                            "95_two_levels_c" };
    int shot = 0;
    for (uint32_t seed = 1; seed < 80 && shot < 3 && ok; seed++) {
        const LevelParams params = level_params_for_difficulty(0.3f);
        Scene scene = { .view_w = view.width };
        scene.input = (Input){ 0, 0, 0 };
        fx_init(&scene.fx, view.width, seed);
        ok = game_init(&scene.game, view.width, seed, &params);
        int col = 0;
        int row = 0;
        if (ok && find_second_tier(&scene.game.map, &col, &row)) {
            penguins_clear(&scene.game.penguins);
            scene.game.player.body.pos = (Vec2){ (float)((col - 12) * TILE_SIZE),
                                                 (float)TILE_SIZE };
            scene_ticks(&scene, 0, 120);
            ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                           false, dir, k_names[shot]);
            shot++;
        }
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

/* Floating presents: the hover, the glow and smoke, the dip under a weight. */
static bool shoot_floating_presents(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    const LevelParams gentle = level_params_for_difficulty(0.0f);
    Scene scene = { .view_w = view.width };
    scene.input = (Input){ 0, 0, 0 };
    fx_init(&scene.fx, view.width, SHOT_SEED);
    bool ok = game_init(&scene.game, view.width, SHOT_SEED, &gentle);
    Game *game = &scene.game;
    penguins_clear(&game->penguins);

    int col = -1;
    int row = -1;
    for (int c = 0; c < game->map.cols && col < 0; c++) {
        for (int r = 0; r < game->map.rows && col < 0; r++) {
            if (fx_present_floats(&game->map, c, r) &&
                fx_present_floats(&game->map, c + 1, r)) {
                col = c;
                row = r;
            }
        }
    }
    ok = ok && col >= 0;
    if (ok) {
        /* Bernie waits on the ground a little way off; let the smoke build. */
        Player *player = &game->player;
        player->body.pos = (Vec2){ (float)((col - 6) * TILE_SIZE),
                                   (float)(surface_row(&game->map, col - 6) * TILE_SIZE) -
                                   player->body.size.y };
        scene_ticks(&scene, 0, 240);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                             false, dir, "73_floating_presents");

        /* The hover over a few seconds: the same box, a frame every 0.3 s. */
        /* Then onto it: the weight sinks it. */
        player->body.pos = (Vec2){ (float)(col * TILE_SIZE + 2),
                                   (float)(row * TILE_SIZE) - player->body.size.y - 6.0f };
        scene_ticks(&scene, 0, 40);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                             false, dir, "74_present_weight");
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* Evil penguins: the sizes, patrolling, chasing, being struck and thrown. */
static bool shoot_penguin_scenes(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    const LevelParams params = level_params_for_difficulty(0.5f);
    const LevelParams gentle = level_params_for_difficulty(0.0f);   /* a long flat run */
    Scene scene = { .view_w = view.width };
    scene.input = (Input){ 0, 0, 0 };
    fx_init(&scene.fx, view.width, SHOT_SEED);
    bool ok = game_init(&scene.game, view.width, SHOT_SEED, &gentle);

    /* All the sizes in a row next to Bernie, in the level's first flat run. */
    {
        scene_ticks(&scene, 0, 3);
        Game *game = &scene.game;
        penguins_clear(&game->penguins);
        const float base = game->player.body.pos.x + 70.0f;
        const float floor_y = game->spawn.y;
        for (int size = 0; size < PENGUIN_SIZES; size++) {
            penguins_add(&game->penguins,
                        (Vec2){ base + (float)size * 28.0f, floor_y }, size,
                        FACING_LEFT);
        }
        penguins_set_screen(&game->penguins, game->camera.x,
                           game->camera.x + (float)game->view_w);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "56_penguin_sizes");
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, true, dir, "57_penguin_sizes_debug");
        /* The same row with one dazed and one tumbling through the air. */
        game->penguins.items[1].state = PENGUIN_DAZED;
        game->penguins.items[1].timer = 0.45f;
        game->penguins.items[4].state = PENGUIN_FLYING;
        game->penguins.items[4].timer = 0.17f;
        game->penguins.items[4].thrown_dir = 1;
        game->penguins.items[4].body.pos.y -= 26.0f;
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "66_penguin_states");
    }
    game_free(&scene.game);

    /* The first penguin of a real level: unaware, then chasing. */
    ok = ok && game_init(&scene.game, view.width, SHOT_SEED, &params);
    fx_init(&scene.fx, view.width, SHOT_SEED);
    int first = -1;
    for (int i = 0; i < MAX_PENGUINS && first < 0; i++) {
        first = scene.game.penguins.items[i].active ? i : -1;
    }
    ok = ok && first >= 0;
    if (ok) {
        Penguin *penguin = &scene.game.penguins.items[first];
        penguin->facing = FACING_LEFT;
        put_bernie_left_of(&scene, penguin_feet(penguin), 230.0f);
        scene_ticks(&scene, 0, 40);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "58_penguin_patrol");
        scene.game.player.invulnerable_timer = 0.0f;
        put_bernie_left_of(&scene, penguin_feet(penguin), 110.0f);
        scene_ticks(&scene, 0, 30);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                             &scene, false, dir, "59_penguin_chase");
    }
    game_free(&scene.game);

    /* A punch: the blow and the arc over the screen; then, a penguin that is
     * still dazed, struck again, which sends it off for good. */
    for (int round = 0; round < 2; round++) {
        ok = ok && game_init(&scene.game, view.width, SHOT_SEED, &params);
        fx_init(&scene.fx, view.width, SHOT_SEED);
        if (!ok) {
            break;
        }
        penguins_clear(&scene.game.penguins);
        const Vec2 feet = { scene.game.player.body.pos.x + 60.0f, scene.game.spawn.y };
        penguins_add(&scene.game.penguins, feet, PENGUIN_SIZES - 2, FACING_LEFT);
        penguins_set_screen(&scene.game.penguins, scene.game.camera.x,
                           scene.game.camera.x + (float)scene.game.view_w);
        put_bernie_left_of(&scene, feet, 14.0f);
        scene.game.player.invulnerable_timer = 5.0f;    /* no shove: this is the blow */
        if (round == 1) {
            scene.game.penguins.items[0].state = PENGUIN_DAZED;    /* already hit once */
            scene.game.penguins.items[0].timer = 1.5f;
        }
        static const int k_after[6] = { 6, 7, 9, 12, 14, 18 };
        static const char *const k_names[2][6] = {
            { "60_throw_a", "61_throw_b", "62_throw_c", "63_throw_d",
              "64_throw_e", "65_throw_f" },
            { "67_banish_a", "68_banish_b", "69_banish_c", "70_banish_d",
              "71_banish_e", "72_banish_f" } };
        scene_ticks(&scene, BUTTON_PUNCH, 1);
        int ticks = 1;
        for (int i = 0; i < 6; i++) {
            const int target = i < 2 ? k_after[i] : k_after[i] * 3;
            scene_ticks(&scene, 0, target - ticks);
            ticks = target;
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet,
                                 &scene, false, dir, k_names[round][i]);
        }
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

/* The golden boomerang in real levels: beside a snowman, on its platform. */
static bool shoot_boomerang_levels(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    bool ok = true;
    static const uint32_t k_seeds[3] = { 3u, 11u, 29u };
    for (int i = 0; ok && i < 3; i++) {
        const LevelParams params = level_params_for_difficulty(0.5f);
        Scene scene = { .view_w = view.width };
        ok = game_init(&scene.game, view.width, k_seeds[i], &params);
        fx_init(&scene.fx, view.width, SHOT_SEED);
        if (!ok) {
            break;
        }
        const BoomerangPickup *item = &scene.game.boomerang_item;
        scene.game.player.body.pos = (Vec2){ item->base.x - 70.0f,
                                             item->base.y - PLAYER_HEIGHT };
        scene.game.player.body.vel = (Vec2){ 0.0f, 0.0f };
        scene.game.camera.x = item->base.x - (float)view.width / 2.0f;
        scene_ticks(&scene, 0, 30);
        char name[64];
        snprintf(name, sizeof name, "71_boomerang_level_%d", i);
        ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                       false, dir, name);
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

/* A present broken: the coins burst out, bounce, lie spinning, and are taken. */
static bool shoot_coins(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene = { .view_w = view.width };
    bool ok = scene_init(&scene);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    /* Bernie beside a present at his fist's height; a fixed pool seed that gives five. */
    const int pad = (scene.game.map.cols - TEST_ROOM_COLS) / 2;
    scene.game.player.body.pos.x = (float)((pad + 12) * TILE_SIZE) - 15.0f;
    scene.game.canes.items[0].active = false;
    for (uint32_t seed = 1; seed < 400; seed++) {
        CoinPool probe;
        coins_pool_clear(&probe);
        probe.rng.state = seed;
        if (coins_burst(&probe, (Vec2){ 0.0f, 0.0f }) == 5) {
            scene.game.coins.rng.state = seed;
            break;
        }
    }
    scene_ticks(&scene, 0, 6);
    scene_ticks(&scene, BUTTON_PUNCH, 3);
    static const struct { int wait; const char *name; } k_shots[] = {
        { 2, "76_coins_burst_a" }, { 5, "76_coins_burst_b" }, { 8, "76_coins_burst_c" },
        { 12, "76_coins_burst_d" }, { 20, "76_coins_burst_e" }, { 90, "76_coins_resting" }
    };
    for (size_t i = 0; ok && i < sizeof k_shots / sizeof k_shots[0]; i++) {
        scene_ticks(&scene, 0, k_shots[i].wait);
        ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false,
                       dir, k_shots[i].name);
    }
    /* Walking past them: they fly up to the counter. */
    for (int i = 0; ok && i < 3; i++) {
        scene_ticks(&scene, BUTTON_RIGHT, i == 0 ? 20 : 7);
        char name[48];
        snprintf(name, sizeof name, "77_coins_taken_%d", i);
        ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false,
                       dir, name);
    }
    printf("money %d shown %d coins %d\n", scene.game.money, scene.fx.money_shown,
           coins_pool_active_count(&scene.game.coins));
    game_free(&scene.game);

    /* The same again, to catch the first of them on its way to the counter. */
    scene = (Scene){ .view_w = view.width };
    ok = ok && scene_init(&scene);
    scene.game.player.body.pos.x = (float)((pad + 12) * TILE_SIZE) - 15.0f;
    scene.game.canes.items[0].active = false;
    scene.game.coins.rng.state = scene.game.coins.rng.state;
    for (uint32_t seed = 1; seed < 400; seed++) {
        CoinPool probe;
        coins_pool_clear(&probe);
        probe.rng.state = seed;
        if (coins_burst(&probe, (Vec2){ 0.0f, 0.0f }) == 5) {
            scene.game.coins.rng.state = seed;
            break;
        }
    }
    scene_ticks(&scene, 0, 6);
    scene_ticks(&scene, BUTTON_PUNCH, 3);
    for (int guard = 0; guard < 300 && scene.game.money == 0; guard++) {
        scene_ticks(&scene, 0, 1);
    }
    static const char *const k_flight[] = { "77_flight_a", "77_flight_b", "77_flight_c",
                                            "77_flight_d" };
    for (int i = 0; ok && i < 4; i++) {
        scene_ticks(&scene, 0, i == 0 ? 3 : 6);
        ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false,
                       dir, k_flight[i]);
    }
    for (int guard = 0; guard < 200 && scene.fx.money_pop < 0.95f; guard++) {
        scene_ticks(&scene, 0, 1);
    }
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false,
                         dir, "77_counter_swell");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* After a fall: the countdown in the middle of the screen, then the drop in. */
static bool shoot_respawn(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    const LevelParams params = level_params_for_difficulty(0.5f);
    Scene scene = { .view_w = view.width };
    bool ok = game_init(&scene.game, view.width, 21u, &params);
    fx_init(&scene.fx, view.width, SHOT_SEED);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    int pit = 0;
    while (tilemap_get(&scene.game.map, pit, SCREEN_H / TILE_SIZE - 1) != TILE_EMPTY) {
        pit++;
    }
    int row = 0;
    while (!tilemap_is_solid(&scene.game.map, pit - 2, row)) {
        row++;
    }
    scene.game.player.body.pos = (Vec2){ (float)((pit - 2) * TILE_SIZE) + 2.0f,
                                         (float)(row * TILE_SIZE) - PLAYER_HEIGHT };
    scene_ticks(&scene, 0, 6);
    scene.game.player.body.pos = (Vec2){ (float)(pit * TILE_SIZE) + 2.0f, 160.0f };
    scene_ticks(&scene, 0, 70);                     /* in the hole, and gone */
    static const char *const k_names[] = { "72_respawn_countdown_5", "73_respawn_countdown_3" };
    ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir,
                   k_names[0]);
    scene_ticks(&scene, 0, 2 * TICKS_PER_SECOND);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false,
                         dir, k_names[1]);
    /* (He flashes, so wait for a frame in which he is drawn.) */
    static const char *const k_drop[] = { "74_respawn_dropping_in", "75_respawn_landing" };
    for (int shot = 0; shot < 2; shot++) {
        for (int guard = 0; guard < 900; guard++) {
            scene_ticks(&scene, 0, 1);
            const Player *player = &scene.game.player;
            const bool shown = ((int)(player->invulnerable_timer * 16.0f) & 1) == 0;
            const bool there = shot == 0 ? player->body.pos.y > 60.0f &&
                                           !game_player_down(&scene.game)
                                         : player->on_ground && !game_player_down(&scene.game);
            if (shown && there) {
                break;
            }
        }
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                             false, dir, k_drop[shot]);
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The cave stage on a game: Bernie `ahead` columns before its first lake of lava (or at the start). */
static bool cave_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "ember-caverns"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

static int first_lake(const TileMap *map)
{
    int col = 0;
    while (col < map->cols && !lava_in_column(map, col)) {
        col++;
    }
    return col;
}

/* The cave: its rock and roof, a lake of lava with its smoke, and Bernie sinking into it (the lava in front of him). */
/* Plays `count` ticks drawing every one (nothing saved): the beats of the lava's bubbles and a flame's flicker come round. */
static void draw_ticks(Canvas *canvas, Scene *scene, int count)
{
    for (int i = 0; i < count; i++) {
        scene_ticks(scene, 0, 1);
        render_game(canvas->renderer, &canvas->sheet, &scene->game, &scene->fx, false);
    }
}

static bool shoot_cave(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    bool ok = cave_scene(&scene, view.width, 21u);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    scene_ticks(&scene, 0, 30);
    ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "80_cave_start");

    /* The end of the cave: the arch of day outside, past the goal pole (the next stage's own sky, mountains and pines in it). */
    game_place_player(&scene.game, (Vec2){ (float)((scene.game.goal_col - 14) * TILE_SIZE),
                                           (float)(scene.game.goal_row * TILE_SIZE) - scene.game.player.body.size.y }, FACING_RIGHT);
    scene_ticks(&scene, 0, 40);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "80b_cave_end_opening");

    /* Standing at the edge of the first lake. */
    const int lake = first_lake(&scene.game.map);
    game_place_player(&scene.game, (Vec2){ (float)(lake * TILE_SIZE) - 10.0f, (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                      FACING_RIGHT);
    scene_ticks(&scene, 0, 90);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "81_cave_lava_edge");
    draw_ticks(&canvas, &scene, 240);              /* the bubbles swell and burst, each on a beat of its own */
    /* ...and every lake of the level, at a few moments, so every stage of every bubble is drawn. */
    const float lake_view_x = scene.game.camera.x;
    for (int moment = 0; moment < 4; moment++) {
        for (float x = 0.0f; x < (float)(scene.game.map.cols * TILE_SIZE); x += 160.0f) {
            scene.game.camera.x = x;
            render_game(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, false);
        }
        scene_ticks(&scene, 0, 17);
    }
    scene.game.camera.x = lake_view_x;

    /* Going in: his head just above, then under the surface. */
    game_place_player(&scene.game, (Vec2){ (float)(lake * TILE_SIZE) + 8.0f, (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) - 6.0f },
                      FACING_RIGHT);
    scene.game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    static const char *const k_sink[] = { "82_cave_lava_falling", "83_cave_lava_sinking" };
    for (int shot = 0; shot < 2; shot++) {
        for (int guard = 0; guard < 200; guard++) {
            scene_ticks(&scene, 0, 1);
            const float head = scene.game.player.body.pos.y;
            if (head > LAVA_SURFACE_Y - (shot == 0 ? 14.0f : 0.0f)) {
                break;
            }
        }
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_sink[shot]);
    }

    /* The Fire Lantern: on its stone, taken (ducking in front of it), cast, flying, and flaring against a wall. */
    scene.game.lava_spits.percent = 0;             /* (no spit shoves him off the lantern while he takes it) */
    scene_ticks(&scene, 0, 420);                   /* the fall is over (the countdown too): he is back on firm ground */
    const Vec2 lantern = scene.game.lantern_item.base;
    game_place_player(&scene.game, (Vec2){ lantern.x - 40.0f, lantern.y }, FACING_RIGHT);
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "84_cave_ring_on_floor");
    game_place_player(&scene.game, (Vec2){ lantern.x, lantern.y }, FACING_RIGHT);
    scene_ticks(&scene, BUTTON_DOWN, 6);
    scene_ticks(&scene, 0, 40);          /* (a shove that came before has worn off) */
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "85_cave_ring_held");
    scene_ticks(&scene, BUTTON_SNOW | BUTTON_FIRE, 1);
    draw_ticks(&canvas, &scene, 2);                /* drawn while the cast is on: the lantern thrusts out with its flame flaring */
    scene_ticks(&scene, 0, 12);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "86_cave_fireball_cast");
    scene_ticks(&scene, 0, 4);                     /* (a wall of the level may stand close in front of him: this is while it is still in the air) */
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "87_cave_fireball_flying");
    /* The flame flickers between round and pointed: a ball sent the other way, which is clear whatever the level has in front of him. */
    scene.game.fireball = (Fireball){ .state = FIREBALL_FLYING, .dir = -1, .pos = { scene.game.player.body.pos.x - 14.0f, scene.game.player.body.pos.y + 8.0f } };
    draw_ticks(&canvas, &scene, 6);
    scene.game.fireball = (Fireball){ .state = FIREBALL_FLARE, .dir = 1, .pos = scene.game.fireball.pos, .age = 0.07f, .events = FIREBALL_EVENT_FLARED };
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "88_cave_fireball_flare");
    /* The worms of the cave: crawling toward him, thrown, and dazed. */
    int worm = 0;
    while (worm < MAX_PENGUINS - 1 && !scene.game.penguins.items[worm].active) {
        worm++;
    }
    Penguin *w = &scene.game.penguins.items[worm];
    game_place_player(&scene.game, (Vec2){ w->body.pos.x - 90.0f, w->body.pos.y + w->body.size.y }, FACING_RIGHT);
    scene_ticks(&scene, 0, 50);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "89_cave_worm_crawl_a");
    scene_ticks(&scene, 0, 9);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "90_cave_worm_crawl_b");
    w->state = PENGUIN_DAZED;
    w->timer = 1.0f;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "91_cave_worm_dazed");
    w->state = PENGUIN_FLYING;
    w->timer = 0.15f;
    w->thrown_dir = 1;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "92_cave_worm_thrown");
    {
        /* One worm of every colour in a row, walking. */
        const Penguin proto = *w;
        penguins_clear(&scene.game.penguins);
        for (int i = 0; i < WORM_COLOUR_COUNT; i++) {
            Penguin *each = &scene.game.penguins.items[i];
            *each = proto;
            each->state = PENGUIN_WALKING;
            each->chasing = false;
            each->colour = (WormColour)i;
            each->body.vel = (Vec2){ 0.0f, 0.0f };
            each->body.pos.x = proto.home_x + (float)i * 36.0f;
            each->home_x = each->body.pos.x;
            each->facing = i % 2 == 0 ? FACING_RIGHT : FACING_LEFT;
            each->walk_distance = (float)i * 4.0f;
        }
        scene.game.camera.x = proto.home_x - 20.0f;
        scene.game.player.invulnerable_timer = 9.0f;
        game_place_player(&scene.game, (Vec2){ proto.home_x - 60.0f, proto.body.pos.y + proto.body.size.y }, FACING_RIGHT);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "92b_cave_worm_colours");
    }

    /* A bat: asleep on the roof, waking, fluttering, diving at him, and knocked out. */
    int b = 0;
    while (b < MAX_BATS - 1 && !scene.game.bats.items[b].active) {
        b++;
    }
    Bat *bat = &scene.game.bats.items[b];
    *bat = (Bat){ .active = true, .perch = bat->perch, .pos = bat->perch, .facing = bat->facing,
                  .rng = bat->rng, .waker = { .range = 0.2f, .awakens = true } };    /* asleep again, and light: it wakes at ~96 px */
    game_place_player(&scene.game, (Vec2){ bat->perch.x - 150.0f, (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                      FACING_RIGHT);
    scene.game.camera.x = bat->perch.x - 200.0f;
    scene_ticks(&scene, 0, 2);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "93_cave_bat_asleep");
    static const char *const k_bat[] = { "93b_cave_bat_eyes_lit", "94_cave_bat_waking", "95_cave_bat_flutter",
                                         "96_cave_bat_dive", "97_cave_bat_climb" };
    static const BatPhase k_phase[] = { BAT_WAKE, BAT_WAKE, BAT_FLUTTER, BAT_DIVE, BAT_CLIMB };
    static const float k_into[] = { 0.12f, 0.55f, 0.25f, 0.30f, 0.30f };
    game_place_player(&scene.game, (Vec2){ bat->perch.x - 40.0f, (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                      FACING_RIGHT);
    for (int shot = 0; shot < 5; shot++) {
        for (int guard = 0; guard < 1200 && bat->phase != k_phase[shot]; guard++) {
            scene.game.player.invulnerable_timer = 9.0f;
            scene_ticks(&scene, 0, 1);
        }
        while (bat->time < k_into[shot] - 0.02f && bat->phase == k_phase[shot]) {
            scene_ticks(&scene, 0, 1);
        }
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_bat[shot]);
    }
    (void)bats_strike(&scene.game.bats, bat_rect(bat), 1);
    scene_ticks(&scene, 0, 8);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "98_cave_bat_struck");

    /* The bat's whole range in one row, posed by hand: asleep (and an ear flicking), waking at four moments, a
     * flutter with the wings up and then level, the dive's tuck and its pull-out, the climb, a knocked-out spin. */
    {
        static const struct { BatPhase phase; float time; float clock; float tilt_facing; } k_row[] = {
            { BAT_ASLEEP, 0.0f, 0.0f, 1.0f }, { BAT_ASLEEP, 0.0f, 0.0f, 1.0f },
            { BAT_WAKE, 0.10f, 0.1f, 1.0f }, { BAT_WAKE, 0.55f, 0.3f, 1.0f }, { BAT_WAKE, 0.75f, 0.0278f, 1.0f },
            { BAT_WAKE, 0.95f, 0.0833f, 1.0f }, { BAT_FLUTTER, 0.2f, 0.0833f, 1.0f }, { BAT_FLUTTER, 0.2f, 0.0f, 1.0f },
            { BAT_DIVE, 0.2f, 0.4f, 1.0f }, { BAT_DIVE, 0.8f, 0.0278f, -1.0f }, { BAT_CLIMB, 0.3f, 0.0278f, 1.0f },
            { BAT_STRUCK, 0.1f, 0.0f, 1.0f } };
        const int count = (int)(sizeof k_row / sizeof k_row[0]);
        bats_clear(&scene.game.bats);
        const float base = scene.game.camera.x + 16.0f;
        for (int i = 0; i < count; i++) {
            const float x = base + (float)i * 38.0f;
            const bool flicking = i == 1;
            /* A perch whose hang is the one that makes the ear flick: clock + perch.x * 0.37 is in the flick's window. */
            ok = ok && bats_add(&scene.game.bats, (Vec2){ x, 32.0f }, 5u);
            Bat *row = &scene.game.bats.items[i];
            row->phase = k_row[i].phase;
            row->time = k_row[i].time;
            row->clock = flicking ? 3.7f - fmodf(x * 0.37f, 3.7f) + 0.05f : k_row[i].clock;
            row->facing = (int)k_row[i].tilt_facing;
            row->eyes = row->phase == BAT_ASLEEP ? 0.0f : (row->phase == BAT_WAKE ? fminf(1.0f, row->time / BAT_WAKE_TIME * 3.0f) : 1.0f);
            row->spin = 60.0f;
            const float u = row->phase == BAT_WAKE ? row->time / BAT_WAKE_TIME : 0.0f;
            const float emerge = u < BAT_WAKE_EMERGE_SHARE ? 0.0f : (u - BAT_WAKE_EMERGE_SHARE) / (1.0f - BAT_WAKE_EMERGE_SHARE);
            const float asleep_y = 32.0f - BAT_ROOST_INSET_PX;
            row->pos = (Vec2){ x, row->phase == BAT_ASLEEP || row->phase == BAT_WAKE
                                      ? asleep_y + (32.0f + BAT_DROP_PX - asleep_y) * emerge : 80.0f };
        }
        scene.game.camera.x = base - 16.0f;
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "98b_cave_bat_sheet");
    }

    /* A worm in the floor: the soil trembling, bursting out, and snapping at him. */
    int bw = 0;
    while (bw < MAX_BURROWERS - 1 && !scene.game.burrowers.items[bw].active) {
        bw++;
    }
    Burrower *hole = &scene.game.burrowers.items[bw];
    game_place_player(&scene.game, (Vec2){ hole->spot.x - 40.0f, hole->spot.y }, FACING_RIGHT);
    scene.game.camera.x = hole->spot.x - 200.0f;
    scene_ticks(&scene, 0, 3);
    static const char *const k_hole[] = { "99_cave_worm_tremble", "100_cave_worm_burst", "101_cave_worm_grab",
                                          "102_cave_worm_retreat" };
    static const BurrowerPhase k_hphase[] = { BURROWER_TREMBLE, BURROWER_RISE, BURROWER_GRAB, BURROWER_RETREAT };
    static const float k_hinto[] = { 0.3f, 0.16f, 0.12f, 0.15f };
    hole->facing = -1;
    hole->in_reach = true;
    for (int shot = 0; shot < 4; shot++) {
        hole->phase = k_hphase[shot];
        hole->time = k_hinto[shot];
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_hole[shot]);
    }

    /* The first wide lava field: stepping stones and presents over it, and the fire the lake throws up. */
    {
        const TileMap *map = &scene.game.map;
        int field = 0;
        int width = 0;
        for (int col = 0; col < map->cols && width <= level_limit_pit_cols(); col++) {
            field = col;
            for (width = 0; lava_in_column(map, col + width); width++) {
            }
        }
        scene.game.lava_spits.percent = 0;                    /* only the ones thrown by hand below */
        scene.game.player.invulnerable_timer = 9.0f;
        scene.game.camera.x = (float)(field * TILE_SIZE) - 120.0f;
        game_place_player(&scene.game, (Vec2){ (float)(field * TILE_SIZE) - 40.0f, (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE) },
                          FACING_RIGHT);
        scene_ticks(&scene, 0, 2);
        scene.game.camera.x = (float)(field * TILE_SIZE) - 120.0f;
        for (int i = 0; i < 6; i++) {
            ok = ok && lava_spits_launch(&scene.game.lava_spits, (float)((field + 1 + i * 2) * TILE_SIZE) + 8.0f,
                                         (float)i / 5.0f, (float)(i % 3 - 1));
            for (int t = 0; t < 7; t++) {                    /* each at a different height of its flight */
                lava_spits_update(&scene.game.lava_spits);
            }
        }
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "103_cave_lava_field_spits");
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_level_scenes(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }

    const LevelParams params = level_params_for_difficulty(0.7f);
    Scene scene = { .view_w = view.width };
    scene.input = (Input){ 0, 0, 0 };
    fx_init(&scene.fx, view.width, SHOT_SEED);
    bool ok = game_init(&scene.game, view.width, SHOT_SEED, &params);

    scene_ticks(&scene, 0, 5);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                         false, dir, "20_level_start");
    ok = ok && shoot_level_scene(&canvas, &scene, dir, "21_level_pit",
                                 is_pit_column, 8, false);
    ok = ok && shoot_level_scene(&canvas, &scene, dir, "22_level_bar",
                                 is_bar_column, 8, false);
    ok = ok && shoot_level_scene(&canvas, &scene, dir, "23_level_block",
                                 is_block_column, 8, false);
    ok = ok && shoot_level_scene(&canvas, &scene, dir, "24_level_step",
                                 is_step_up, 8, false);

    stand_before(&scene, scene.game.goal_col, 10);
    scene_ticks(&scene, BUTTON_RIGHT, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                         false, dir, "25_level_goal");
    if (ok || scene.game.map.tiles != NULL) {
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

/* ---- The start menu ------------------------------------------------------------ */

typedef struct MenuScene {
    Menu menu;
    Fx fx;
    Input input;
    MenuArt art;
} MenuScene;

static void menu_scene_ticks(MenuScene *scene, uint32_t buttons, bool escape, int count)
{
    for (int i = 0; i < count; i++) {
        input_update(&scene->input, buttons);
        menu_update(&scene->menu, &scene->input, escape);
        fx_update(&scene->fx, &scene->menu.world);
    }
}

static bool save_menu(const Canvas *canvas, MenuScene *scene, const char *dir,
                      const char *name)
{
    render_menu(canvas->renderer, &canvas->sheet, &scene->menu, &scene->fx, &scene->art);
    SDL_RenderPresent(canvas->renderer);
    return write_scaled(canvas->target, dir, name);
}

static bool shoot_menu_at(int display_w, int display_h, const char *tag, const char *dir)
{
    const ViewSize view = view_fit(display_w, display_h);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    MenuScene scene;
    memset(&scene, 0, sizeof scene);
    bool ok = menu_init(&scene.menu, view.width, SHOT_SEED);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    fx_init(&scene.fx, view.width, SHOT_SEED);
    if (!menu_art_create(&scene.art, canvas.renderer, view.width)) {
        menu_free(&scene.menu);
        canvas_destroy(&canvas);
        return false;
    }
    char name[64];

    /* The title dropping in, then Bernie climbing the staircase, then settled. */
    menu_scene_ticks(&scene, 0, false, 14);
    snprintf(name, sizeof name, "90_menu_%s_a0_drop", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    menu_scene_ticks(&scene, 0, false, 12);
    snprintf(name, sizeof name, "90_menu_%s_a_intro", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    menu_scene_ticks(&scene, 0, false, 70);
    snprintf(name, sizeof name, "90_menu_%s_b_climbing", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    menu_scene_ticks(&scene, 0, false, 400);
    snprintf(name, sizeof name, "90_menu_%s_c_start", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);

    /* Down to the next entries, mid-hop and settled. */
    menu_scene_ticks(&scene, BUTTON_DOWN, false, 1);
    menu_scene_ticks(&scene, 0, false, 22);
    snprintf(name, sizeof name, "90_menu_%s_d_hop", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    menu_scene_ticks(&scene, 0, false, 200);
    snprintf(name, sizeof name, "90_menu_%s_e0_options", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    menu_scene_ticks(&scene, BUTTON_DOWN, false, 1);
    menu_scene_ticks(&scene, 0, false, 200);
    snprintf(name, sizeof name, "90_menu_%s_e_how_to", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);

    menu_scene_ticks(&scene, BUTTON_DOWN, false, 1);
    menu_scene_ticks(&scene, 0, false, 200);
    snprintf(name, sizeof name, "90_menu_%s_f_quit", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);

    /* The controls page. */
    menu_scene_ticks(&scene, BUTTON_UP, false, 1);
    menu_scene_ticks(&scene, 0, false, 200);
    menu_scene_ticks(&scene, BUTTON_CONFIRM, false, 1);
    menu_scene_ticks(&scene, 0, false, 30);
    snprintf(name, sizeof name, "90_menu_%s_g_controls", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);

    menu_art_destroy(&scene.art);
    menu_free(&scene.menu);
    canvas_destroy(&canvas);
    return ok;
}

/* The pause menu over the game, on each entry. */
static bool shoot_pause(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene = { .view_w = view.width };
    bool ok = scene_init(&scene);
    if (ok) {
        scene_ticks(&scene, BUTTON_RIGHT, 40);
        Pause pause;
        pause_open(&pause);
        Input input = { 0, 0, 0 };
        for (int i = 0; i < 30; i++) {
            input_update(&input, 0);
            pause_update(&pause, &input, false);
        }
        render_game(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, false);
        render_pause(canvas.renderer, &canvas.sheet, &pause);
        SDL_RenderPresent(canvas.renderer);
        ok = write_scaled(canvas.target, dir, "91_pause_continue");
        input_update(&input, BUTTON_UP);
        pause_update(&pause, &input, false);
        render_game(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, false);
        render_pause(canvas.renderer, &canvas.sheet, &pause);
        SDL_RenderPresent(canvas.renderer);
        ok = ok && write_scaled(canvas.target, dir, "91_pause_main_menu");
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_menus(const char *dir)
{
    return shoot_menu_at(1920, 1080, "1920", dir) &&
           shoot_menu_at(MIN_SCREEN_W * 4, SCREEN_H * 4, "256", dir) &&
           shoot_pause(dir);
}

/* ---- The world map ------------------------------------------------------------- */

/*
 * The map as shipped (twenty stages, only the first built) in several states of
 * play: just begun, walking, a long way in, and everything cleared.
 */
typedef struct MapScene {
    WorldMap map;
    Fx fx;
    Input input;
    WorldMapArt art;
} MapScene;

static void map_scene_ticks(MapScene *scene, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        input_update(&scene->input, buttons);
        worldmap_update(&scene->map, &scene->input, false);
        fx_update(&scene->fx, &scene->map.world);
    }
}

static bool save_map(const Canvas *canvas, MapScene *scene, const char *dir, const char *name)
{
    render_worldmap(canvas->renderer, &canvas->sheet, &scene->map, &scene->fx, &scene->art);
    SDL_RenderPresent(canvas->renderer);
    return write_scaled(canvas->target, dir, name);
}

/* Opens the map with the first `cleared` stages done and Bernie on `stage` (-1: where he starts). */
static bool open_map(MapScene *scene, const StageList *stages, int cleared, int stage, int view_w)
{
    Progress progress;
    progress_init(&progress);
    for (int i = 0; i < cleared; i++) {
        progress_clear_stage(&progress, i);
    }
    progress.last_stage = stage;
    if (!worldmap_init(&scene->map, world_get(0), stages, &progress, view_w)) {
        return false;
    }
    fx_init(&scene->fx, view_w, SHOT_SEED);
    worldmap_set_money(&scene->map, 1250);              /* the counter in the corner, as in a stage */
    scene->fx.money_shown = 1250;
    memset(&scene->input, 0, sizeof scene->input);
    map_scene_ticks(scene, 0, 30);
    return true;
}

static bool shoot_map_at(int display_w, int display_h, const char *tag, const char *dir)
{
    const ViewSize view = view_fit(display_w, display_h);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    const StageList stages = stage_list();
    MapScene scene;
    memset(&scene, 0, sizeof scene);
    char name[64];
    bool ok = worldmap_art_create(&scene.art, canvas.renderer, world_get(0), view.width);

    /* Just begun: Bernie on the forest, the first road not yet there. */
    ok = ok && open_map(&scene, &stages, 0, -1, view.width);
    snprintf(name, sizeof name, "92_map_%s_a_start", tag);
    ok = ok && save_map(&canvas, &scene, dir, name);
    map_scene_ticks(&scene, BUTTON_CONFIRM, 1);                 /* the hop for joy */
    map_scene_ticks(&scene, 0, 7);
    snprintf(name, sizeof name, "92_map_%s_b_hop", tag);
    ok = ok && save_map(&canvas, &scene, dir, name);
    worldmap_free(&scene.map);

    /* The first stage done: walking east along the south coast. */
    ok = ok && open_map(&scene, &stages, 1, 0, view.width);
    map_scene_ticks(&scene, BUTTON_RIGHT, 12);
    snprintf(name, sizeof name, "92_map_%s_c_walking", tag);
    ok = ok && save_map(&canvas, &scene, dir, name);
    worldmap_free(&scene.map);

    /* Eight done, on the fork: the way over the top is a pair of bends. */
    ok = ok && open_map(&scene, &stages, 8, 3, view.width);
    map_scene_ticks(&scene, BUTTON_UP, 40);                     /* up through the bend */
    snprintf(name, sizeof name, "92_map_%s_d_fork", tag);
    ok = ok && save_map(&canvas, &scene, dir, name);
    worldmap_free(&scene.map);

    /* Fourteen done, climbing the east coast. */
    ok = ok && open_map(&scene, &stages, 14, 10, view.width);
    map_scene_ticks(&scene, BUTTON_UP, 22);
    snprintf(name, sizeof name, "92_map_%s_e_east", tag);
    ok = ok && save_map(&canvas, &scene, dir, name);
    worldmap_free(&scene.map);

    /* Coming back from clearing a stage: the new road draws itself in. */
    ok = ok && open_map(&scene, &stages, 0, -1, view.width);
    scene.map.chosen = 0;
    worldmap_stage_cleared(&scene.map, 0);
    map_scene_ticks(&scene, 0, 55);
    snprintf(name, sizeof name, "92_map_%s_f_reveal_a", tag);
    ok = ok && save_map(&canvas, &scene, dir, name);
    map_scene_ticks(&scene, 0, 20);
    snprintf(name, sizeof name, "92_map_%s_g_reveal_b", tag);
    ok = ok && save_map(&canvas, &scene, dir, name);
    worldmap_free(&scene.map);

    /* Everything cleared, on Santa's Cell. */
    ok = ok && open_map(&scene, &stages, 20, 19, view.width);
    snprintf(name, sizeof name, "92_map_%s_h_all", tag);
    ok = ok && save_map(&canvas, &scene, dir, name);
    worldmap_free(&scene.map);

    /* A while later, the clock running: the sea's whales and floes, the gulls, a shooting star, the elves on the road. */
    ok = ok && open_map(&scene, &stages, 1, 0, view.width);
    for (int later = 0; later < 3; later++) {
        map_scene_ticks(&scene, 0, 270);
        snprintf(name, sizeof name, "92_map_%s_%c_later", tag, 'i' + later);
        ok = ok && save_map(&canvas, &scene, dir, name);
    }
    worldmap_free(&scene.map);

    worldmap_art_destroy(&scene.art);
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_maps(const char *dir)
{
    return shoot_map_at(1920, 1080, "1920", dir) &&
           shoot_map_at(MIN_SCREEN_W * 4, SCREEN_H * 4, "256", dir);
}

#include "lake_shots.h"
#include "village_shots.h"
#include "workshop_shots.h"
#include "pass_shots.h"
#include "wreck_shots.h"
#include "falls_shots.h"
#include "hotsprings_shots.h"
#include "render/courtier_art.h"
#include "render/draw_glass_sentinels.h"
#include "render/draw_halls_chandeliers.h"
#include "render/draw_halls_fairies.h"
#include "render/draw_halls_peek.h"
#include "render/draw_halls_props.h"
#include "render/draw_halls_shardfall.h"
#include "render/draw_prism_sprites.h"
#include "render/draw_sunlight_mirror.h"
#include "render/prism_sprite_art.h"
#include "render/sentinel_art.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/text.h"
#include "halls_shots.h"
#include "stables_shots.h"
#include "mine_shots.h"
#include "sky_shots.h"
#include "slide_shots.h"
#include "fort_shots.h"
#include "clocktower_shots.h"
#include "finale_shots.h"
#include "barney_shots.h"

#include "wardrobe_shots.h"
#include "items_shots.h"

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "build/shots";
    const bool only_room = argc > 2 && strcmp(argv[2], "room") == 0;     /* just the rooms (or just one: `room KEY`): quick */
    const bool only_cave = argc > 2 && strcmp(argv[2], "cave") == 0;     /* just the cave: quick */
    const bool only_lake = argc > 2 && strcmp(argv[2], "lake") == 0;     /* just Glimmer Lake: quick */
    const bool only_sky = argc > 2 && strcmp(argv[2], "sky") == 0;       /* just Aurora Ridge: quick */
    const bool only_village = argc > 2 && strcmp(argv[2], "village") == 0;   /* just Gingerbread Village: quick */
    const bool only_workshop = argc > 2 && strcmp(argv[2], "workshop") == 0; /* just the Elf Workshop: quick */
    const bool only_pass = argc > 2 && strcmp(argv[2], "pass") == 0;         /* just Blizzard Pass: quick */
    const bool only_slide = argc > 2 && strcmp(argv[2], "slide") == 0;       /* just Glacier Slide: quick */
    const bool only_wreck = argc > 2 && strcmp(argv[2], "wreck") == 0;       /* just the Icebound Wreck: quick */
    const bool only_falls = argc > 2 && strcmp(argv[2], "falls") == 0;       /* just Arctic Falls: quick */
    const bool only_hotsprings = argc > 2 && strcmp(argv[2], "hotsprings") == 0; /* just the Hot Springs' art: quick */
    const bool only_halls = argc > 2 && strcmp(argv[2], "halls") == 0;       /* just the Snow Queen's Halls: quick */
    const bool only_stables = argc > 2 && strcmp(argv[2], "stables") == 0;   /* just Reindeer Stables: quick */
    const bool only_mine = argc > 2 && strcmp(argv[2], "mine") == 0;         /* just Abandoned Mine: quick */
    const bool only_fort = argc > 2 && strcmp(argv[2], "fort") == 0;         /* just the Snow Fort: quick */
    const bool only_clocktower = argc > 2 && strcmp(argv[2], "clocktower") == 0;   /* just the Clocktower: quick */
    const bool only_wardrobe = argc > 2 && strcmp(argv[2], "wardrobe") == 0; /* just the options menu and its wardrobe: quick */
    const bool only_items = argc > 2 && strcmp(argv[2], "items") == 0;       /* just the options menu's items: quick */
    const bool only_menus = argc > 2 && strcmp(argv[2], "menus") == 0;       /* just the start and pause menus and the map: quick */
    const bool only_barney = argc > 2 && strcmp(argv[2], "barney") == 0;     /* just his dog: quick */
    const bool only_finale = argc > 2 && strcmp(argv[2], "finale") == 0;     /* just the ending: quick */
    mkdir("build", 0777);
    mkdir(dir, 0777);

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }

    if (only_room) {
        const bool done = shoot_rooms(dir, argc > 3 ? argv[3] : NULL);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_items) {
        const bool done = shoot_items(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_wardrobe || only_menus) {
        const bool done = only_wardrobe ? shoot_wardrobe(dir) : shoot_menus(dir) && shoot_maps(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_barney) {
        const bool done = shoot_barney(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_finale) {
        const bool done = shoot_finale(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_lake) {
        const bool done = shoot_lake(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_workshop) {
        const bool done = shoot_workshop(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_slide) {
        const bool done = shoot_slide(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_stables) {
        const bool done = shoot_stables(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_hotsprings) {
        const bool done = shoot_hotsprings(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_halls) {
        const bool done = shoot_halls(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_falls) {
        const bool done = shoot_falls(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_clocktower) {
        const bool done = shoot_clocktower(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_wreck) {
        const bool done = shoot_wreck(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_fort) {
        const bool done = shoot_fort(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_mine) {
        const bool done = shoot_mine(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_pass) {
        const bool done = shoot_pass(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_village) {
        const bool done = shoot_village(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_sky) {
        const bool done = shoot_sky(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (only_cave) {
        const bool done = shoot_cave(dir);
        SDL_Quit();
        return done ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    Canvas canvas;
    bool ok = canvas_create(&canvas, MIN_SCREEN_W);
    if (ok) {
        ok = shoot_standard_scenes(&canvas, dir) &&
             shoot_motion_strips(&canvas, dir);
        canvas_destroy(&canvas);
    }
    ok = ok && shoot_wide_scene(dir, 1366, 768, "15_wide_1366x768_debug", true);
    ok = ok && shoot_wide_scene(dir, 1920, 1080, "16_wide_1920x1080", false);
    ok = ok && shoot_level_scenes(dir);
    ok = ok && shoot_penguin_scenes(dir);
    ok = ok && shoot_floating_presents(dir);
    ok = ok && shoot_ladder_scenes(dir);
    ok = ok && shoot_climb_sheet(dir);
    ok = ok && shoot_climb_zoom(dir);
    ok = ok && shoot_bernie_sheet(dir);
    ok = ok && shoot_snowmen(dir);
    ok = ok && shoot_boomerang_levels(dir);
    ok = ok && shoot_respawn(dir);
    ok = ok && shoot_cave(dir);
    ok = ok && shoot_lake(dir);
    ok = ok && shoot_sky(dir);
    ok = ok && shoot_village(dir);
    ok = ok && shoot_workshop(dir);
    ok = ok && shoot_pass(dir);
    ok = ok && shoot_slide(dir);
    ok = ok && shoot_wreck(dir);
    ok = ok && shoot_fort(dir);
    ok = ok && shoot_falls(dir);
    ok = ok && shoot_clocktower(dir);
    ok = ok && shoot_hotsprings(dir);
    ok = ok && shoot_halls(dir);
    ok = ok && shoot_barney(dir) && shoot_finale(dir);
    ok = ok && shoot_stables(dir);
    ok = ok && shoot_mine(dir);
    ok = ok && shoot_coins(dir);
    ok = ok && shoot_coin_sheet(dir);
    ok = ok && shoot_terrace_levels(dir);
    ok = ok && shoot_tree_scenes(dir);
    ok = ok && shoot_menus(dir);
    ok = ok && shoot_wardrobe(dir) && shoot_items(dir);
    ok = ok && shoot_maps(dir);
    ok = ok && shoot_rooms(dir, NULL);

    SDL_Quit();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
