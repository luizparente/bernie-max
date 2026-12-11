/*
 * sky_shots.h - The screenshots of Aurora Ridge for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_SKY_SHOTS_H
#define BERNIE_SKY_SHOTS_H

#include "render/draw_propeller.h"
#include "render/draw_util.h"
#include "render/sprite_biplane.h"

/* The sky stage on a game. */
static bool sky_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "aurora-ridge"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

#include "bird_shots.h"     /* (they use sky_scene) */
#include "witch_shots.h"

/* The nine tilts of the plane side by side on flat magenta, each in its own cell with a 4 px gap, to see them and to check that none touches its cell's edge. */
static bool shoot_biplane_tilts(const char *dir)
{
    const int cols = 5;
    const int gap = 4;
    const int width = cols * (BIPLANE_W + gap) + gap;
    const int height = 2 * (BIPLANE_H + gap) + gap;
    Canvas canvas;
    if (!canvas_create(&canvas, width < MIN_SCREEN_W ? MIN_SCREEN_W : width)) {
        return false;
    }
    SDL_SetRenderDrawColor(canvas.renderer, 255, 0, 255, 255);
    SDL_RenderClear(canvas.renderer);
    for (int i = 0; i < BIPLANE_FRAMES; i++) {
        const int x = gap + (i % cols) * (BIPLANE_W + gap);
        const int y = gap + (i / cols) * (BIPLANE_H + gap);
        const int step = i - PLANE_PITCH_STEPS;
        draw_sprite(canvas.renderer, &canvas.sheet, sprite_biplane(step), x, y, false);
        const Vec2 hub = plane_turn(step, BIPLANE_HUB_DX, BIPLANE_HUB_DY);          /* and the propeller, turned with it */
        draw_propeller(canvas.renderer, x + BIPLANE_MIDDLE_X + to_pixel(hub.x), y + BIPLANE_MIDDLE_Y + to_pixel(hub.y), 0.37f * (float)(i + 1), step);
    }
    SDL_RenderPresent(canvas.renderer);
    (void)height;
    const bool ok = write_scaled(canvas.target, dir, "127_biplane_tilts");
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_sky(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    bool ok = sky_scene(&scene, view.width, 5u);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    scene_ticks(&scene, 0, 90);                                     /* floating on its own */
    ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "120_sky_idle");
    scene_ticks(&scene, BUTTON_RIGHT, 90);                          /* full throttle: streaks, scarf back */
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "121_sky_forward");
    scene_ticks(&scene, BUTTON_RIGHT | BUTTON_UP, 40);              /* climbing: nose up */
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "122_sky_climb");
    scene_ticks(&scene, BUTTON_RIGHT | BUTTON_DOWN, 70);            /* diving: nose down */
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "123_sky_dive");
    scene_ticks(&scene, BUTTON_LEFT, 240);                           /* throttled back: the sprite slides to the left edge, the scene flows on slowly */
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "124_sky_throttled_back");
    game_free(&scene.game);

    /* The foreground clouds sweeping over the plane: the same flight shot every half second, a cloud crossing it in some of them. */
    ok = ok && sky_scene(&scene, view.width, 5u);
    for (int k = 0; k < 8; k++) {
        scene_ticks(&scene, BUTTON_RIGHT, 30);
        char name[40];
        snprintf(name, sizeof name, "128_sky_front_clouds_%d", k);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
    }
    game_free(&scene.game);

    /* The finish: the plane flying through the gate. */
    ok = ok && sky_scene(&scene, view.width, 5u);
    scene.game.plane.pos.x = (float)(scene.game.goal_col * TILE_SIZE) - 60.0f;
    scene.game.plane.scroll = scene.game.plane.pos.x - 150.0f;
    scene_ticks(&scene, BUTTON_RIGHT, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "125_sky_gate");
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "126_sky_cleared");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok && shoot_biplane_tilts(dir) && shoot_bird_sheet(dir) && shoot_witch_sheet(dir) && shoot_witch_face(dir) && shoot_sky_birds(dir);
}

#endif /* BERNIE_SKY_SHOTS_H */
