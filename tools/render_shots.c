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

#include "config.h"
#include "game.h"
#include "input.h"
#include "render.h"
#include "sprites.h"
#include "view.h"

#define SHOT_SCALE 4

typedef struct Scene {
    Game game;
    Input input;
    int cols;       /* room width in tiles: the screen's logical width / 16 */
} Scene;

static void scene_tick(Scene *scene, uint32_t buttons)
{
    input_update(&scene->input, buttons);
    game_update(&scene->game, &scene->input);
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
    if (!game_init(&scene->game, scene->cols)) {
        return false;
    }
    scene_ticks(scene, 0, 5);
    return true;
}

/* Renders the scene scaled up by SHOT_SCALE with nearest-neighbour. */
static bool save_shot(SDL_Renderer *renderer, SDL_Surface *target,
                      const SpriteSheet *sheet, const Scene *scene, bool debug,
                      const char *dir, const char *name)
{
    render_game(renderer, sheet, &scene->game, debug);
    SDL_RenderPresent(renderer);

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

/* The original 256-wide screen: every mechanic, one scene at a time. */
static bool shoot_standard_scenes(const Canvas *canvas, const char *dir)
{
    SDL_Renderer *renderer = canvas->renderer;
    SDL_Surface *target = canvas->target;
    const SpriteSheet sheet = canvas->sheet;
    Scene scene = { .cols = canvas->target->w / TILE_SIZE };
    bool ok = save_atlas(renderer, target, &sheet, dir);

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

    /* 6. Throwing: two snowballs in the air. */
    ok = ok && scene_init(&scene);
    scene_tick(&scene, BUTTON_THROW);
    scene_ticks(&scene, 0, 13);
    scene_tick(&scene, BUTTON_THROW);
    scene_ticks(&scene, 0, 4);
    ok = ok && save_shot(renderer, target, &sheet, &scene, true, dir,
                         "08_throw_debug");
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

    Scene scene = { .cols = view.width / TILE_SIZE };
    bool ok = scene_init(&scene);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene,
                         debug, dir, name);
    if (ok) {
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "build/shots";
    mkdir("build", 0777);
    mkdir(dir, 0777);

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }

    Canvas canvas;
    bool ok = canvas_create(&canvas, MIN_SCREEN_W);
    if (ok) {
        ok = shoot_standard_scenes(&canvas, dir);
        canvas_destroy(&canvas);
    }
    ok = ok && shoot_wide_scene(dir, 1366, 768, "15_wide_1366x768_debug", true);
    ok = ok && shoot_wide_scene(dir, 1920, 1080, "16_wide_1920x1080", false);

    SDL_Quit();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
