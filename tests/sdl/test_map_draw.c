/*
 * test_map_draw.c - The world map drawn in every state the real world seldom shows: Bernie
 * walking in each direction, a road opening towards either end, a road of no length.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "core/input.h"
#include "platform/platform.h"
#include "presentation/fx.h"
#include "render/render_worldmap.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "sdl_harness.h"
#include "ui/worldmap.h"
#include "world/progress.h"
#include "world/stage.h"
#include "world/worlds.h"

/* A cross of four stages round a fifth, and a sixth standing on the fourth (a road of no length).
 * The roads are written in both orders so that a road can grow towards either end. */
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

static uint32_t screen_hash(SDL_Renderer *renderer)
{
    int w = 0;
    int h = 0;
    SDL_GetRendererOutputSize(renderer, &w, &h);
    Uint32 *pixels = malloc((size_t)w * (size_t)h * sizeof *pixels);
    if (pixels == NULL) {
        return 0;
    }
    SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ARGB8888, pixels, w * 4);
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < (size_t)w * (size_t)h; i++) {
        hash = (hash ^ pixels[i]) * 16777619u;
    }
    free(pixels);
    return hash;
}

typedef struct Scene {
    Platform platform;
    SpriteSheet sheet;
    WorldMapArt art;
    WorldMap map;
    Fx fx;
    Input input;
    uint32_t last_hash;
    int distinct;
} Scene;

static void tick_and_draw(Scene *scene, uint32_t buttons, bool draw)
{
    input_update(&scene->input, buttons);
    worldmap_update(&scene->map, &scene->input, false);
    fx_update(&scene->fx, &scene->map.world);
    if (draw) {
        render_worldmap(scene->platform.renderer, &scene->sheet, &scene->map, &scene->fx,
                        &scene->art);
        const uint32_t hash = screen_hash(scene->platform.renderer);
        scene->distinct += hash != scene->last_hash;
        scene->last_hash = hash;
    }
}

/* Holds `button` until he stands on a node again, drawing as he goes. */
static void walk(Scene *scene, uint32_t button)
{
    for (int t = 0; t < 400; t++) {
        tick_and_draw(scene, button, t % 5 == 0);
        if (t > 8 && worldmap_standing(&scene->map)) {
            break;
        }
    }
    for (int t = 0; t < 4; t++) {
        tick_and_draw(scene, 0, false);
    }
}

void test_the_map_drawn_in_every_state(void)
{
    Scene scene;
    memset(&scene, 0, sizeof scene);
    fault_reset();
    script_set(NULL, 0, 0);
    CHECK(platform_init(&scene.platform));
    const int view_w = scene.platform.view.width;
    CHECK(sprites_create(&scene.sheet, scene.platform.renderer, view_w));
    CHECK(world_valid(&k_world, NULL));
    CHECK(worldmap_art_create(&scene.art, scene.platform.renderer, &k_world, view_w));
    const StageList stages = stage_list();
    Progress progress;
    progress_init(&progress);
    CHECK(worldmap_init(&scene.map, &k_world, &stages, &progress, view_w));
    fx_init(&scene.fx, view_w, 9);
    for (int t = 0; t < 120; t++) {                 /* its own opening */
        tick_and_draw(&scene, 0, t % 10 == 0);
    }

    /* He walks off in every direction, and back: the four faces and their steps. */
    worldmap_stage_cleared(&scene.map, 0);          /* the middle is done: the roads open */
    for (int t = 0; t < 30; t++) {                  /* ...and draw themselves in, towards each end */
        tick_and_draw(&scene, 0, true);
    }
    for (int t = 0; t < 120; t++) {
        tick_and_draw(&scene, 0, t % 6 == 0);
    }
    walk(&scene, BUTTON_LEFT);
    walk(&scene, BUTTON_RIGHT);
    walk(&scene, BUTTON_RIGHT);
    walk(&scene, BUTTON_LEFT);
    walk(&scene, BUTTON_UP);
    walk(&scene, BUTTON_DOWN);
    walk(&scene, BUTTON_DOWN);
    walk(&scene, BUTTON_UP);
    CHECK(scene.distinct > 8);                      /* it moves: the frames are not all the same */

    worldmap_free(&scene.map);
    worldmap_art_destroy(&scene.art);
    sprites_destroy(&scene.sheet);
    platform_shutdown(&scene.platform);
}
