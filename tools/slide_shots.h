/*
 * slide_shots.h - The screenshots of Glacier Slide for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_SLIDE_SHOTS_H
#define BERNIE_SLIDE_SHOTS_H

#include "world/game_slide.h"
#include "render/draw_sledge.h"
#include "render/sprite_claire.h"
#include "render/sprite_seated.h"

/* The slide stage on a game. */
static bool slide_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "glacier-slide"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

/* Puts the sledge on the run at world x going `speed` m/s and lets the camera settle there. */
static void slide_put(Scene *scene, float x, float speed)
{
    Sledge *sledge = &scene->game.slide.sledge;
    const SlideCourse *course = scene->game.slide.course;
    sledge->pos = (Vec2){ x, slide_ground_y(course, x) };
    sledge->speed = speed;
    sledge->vel = (Vec2){ speed * SLIDE_PX_PER_M * cosf(slide_ground_angle(course, x)), speed * SLIDE_PX_PER_M * sinf(slide_ground_angle(course, x)) };
    sledge->mode = SLEDGE_GROUND;
    sledge->height = 0.0f;
    sledge->tilt = slide_ground_angle(course, x);
    scene->game.slide.camera.x = x - scene->game.slide.lead;
    scene->game.slide.camera.y = sledge->pos.y - (float)SCREEN_H * 0.34f;
}

static bool slide_shot(Canvas *canvas, Scene *scene, const char *dir, const char *name)
{
    return save_shot(canvas->renderer, canvas->target, &canvas->sheet, scene, false, dir, name);
}

/* The sledge's poses side by side on flat magenta, one cell each (and a check that none touches the picture's edge). */
static bool shoot_sledge_poses(const char *dir)
{
    enum { COLS = 4, ROWS = 2 };
    const int cell = SLEDGE_PICTURE_RADIUS * 2 + 4;
    Canvas canvas;
    if (!canvas_create(&canvas, cell * COLS < MIN_SCREEN_W ? MIN_SCREEN_W : cell * COLS)) {
        return false;
    }
    Scene scene;
    bool ok = slide_scene(&scene, canvas.sheet.view_w, 4u);
    SDL_SetRenderDrawColor(canvas.renderer, 255, 0, 255, 255);
    SDL_RenderClear(canvas.renderer);
    static const char *k_names[COLS * ROWS] = { "glide", "fast", "hop", "air", "land", "throw", "hit", "steep" };
    for (int i = 0; ok && i < COLS * ROWS; i++) {
        Sledge *s = &scene.game.slide.sledge;
        slide_put(&scene, scene.game.slide.course->start_x + 200.0f, i == 1 || i == 7 ? 19.0f : 10.0f);
        s->squash = i == 4 ? 0.2f : 0.0f;
        s->throw_time = i == 5 ? 0.2f : 0.0f;
        s->hit_time = i == 6 ? 0.3f : 0.0f;
        s->mode = i == 2 ? SLEDGE_HOP : i == 3 ? SLEDGE_FLIGHT : SLEDGE_GROUND;
        s->tilt = i == 7 ? 0.55f : i == 3 ? -0.3f : 0.2f;
        const SlideView view = { .ox = 0, .oy = 0, .w = canvas.sheet.view_w };
        SlideView at = view;
        at.ox = (i % COLS) * cell + cell / 2 - (int)s->pos.x;
        at.oy = (i / ROWS % ROWS) * 0 + (i / COLS) * (cell + 8) + cell / 2 - (int)s->pos.y;
        draw_sledge(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, &at, 0.1f * (float)i + 0.3f);
        printf("pose %s touched edge: %d\n", k_names[i], draw_sledge_touched_edge() ? 1 : 0);
    }
    SDL_RenderPresent(canvas.renderer);
    ok = ok && write_scaled(canvas.target, dir, "201_sledge_poses");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The riders against the standing ones: row 1 is each of them as they have always stood (the idle frame), then the six looks at the flat, a gentle and a steep slope. */
static bool shoot_seated_sheet(const char *dir)
{
    const int cell = SEATED_GRID + 4;
    Canvas canvas;
    if (!canvas_create(&canvas, cell * 8 < MIN_SCREEN_W ? MIN_SCREEN_W : cell * 8)) {
        return false;
    }
    SDL_SetRenderDrawColor(canvas.renderer, 120, 160, 210, 255);
    SDL_RenderClear(canvas.renderer);
    for (int rider = 0; rider < 2; rider++) {
        const int top = rider * (cell * 3 + 30) + 26;
        draw_sprite(canvas.renderer, &canvas.sheet, rider == 0 ? PF_IDLE_0 : claire_sprite_for(PF_IDLE_0), 4, top - 20, false);
        for (int row = 0; row < 3; row++) {
            for (int look = 0; look < SEATED_LOOKS; look++) {
                const float tilt = row == 0 ? 0.0f : row == 1 ? 0.35f : 0.62f;
                draw_sprite(canvas.renderer, &canvas.sheet, sprite_seated(rider == 0 ? SEATED_BERNIE : SEATED_CLAIRE, (SeatedLook)look, tilt),
                            30 + look * cell, top + row * cell - 20, false);
            }
        }
    }
    SDL_RenderPresent(canvas.renderer);
    const bool ok = write_scaled(canvas.target, dir, "202_seated_sheet");
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_slide(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    bool ok = slide_scene(&scene, view.width, 5u);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    const SlideCourse *course = scene.game.slide.course;
    scene_ticks(&scene, 0, 30);
    ok = slide_shot(&canvas, &scene, dir, "200_slide_start");
    static const struct { const char *name; float fraction; float speed; } k_places[] = {
        { "202_slide_summit", 0.06f, 15.0f }, { "203_slide_pine_ridge", 0.20f, 17.0f }, { "204_slide_icefall", 0.33f, 18.0f },
        { "205_slide_alley", 0.50f, 18.0f }, { "206_slide_boulders", 0.72f, 19.5f }, { "207_slide_avalanche_run", 0.85f, 19.0f },
    };
    for (size_t i = 0; ok && i < sizeof k_places / sizeof k_places[0]; i++) {
        game_free(&scene.game);
        ok = slide_scene(&scene, view.width, 5u);
        course = scene.game.slide.course;
        slide_put(&scene, course->start_x + (course->finish_x - course->start_x) * k_places[i].fraction, k_places[i].speed);
        scene_ticks(&scene, 0, 4);
        ok = ok && slide_shot(&canvas, &scene, dir, k_places[i].name);
    }
    game_free(&scene.game);

    /* A ramp: the banner, the lip, the flight, the landing. */
    ok = ok && slide_scene(&scene, view.width, 5u);
    course = scene.game.slide.course;
    const SlideRamp *ramp = &course->ramps[0];
    slide_put(&scene, ramp->banner_x + 20.0f, 17.0f);
    scene_ticks(&scene, 0, 3);
    ok = ok && slide_shot(&canvas, &scene, dir, "210_slide_ramp_banner");
    slide_put(&scene, ramp->lip_x - 120.0f, ramp->v_design);
    for (int i = 0; i < 400 && scene.game.slide.sledge.mode != SLEDGE_FLIGHT; i++) {
        scene_tick(&scene, 0);
    }
    scene_ticks(&scene, 0, 12);
    ok = ok && slide_shot(&canvas, &scene, dir, "211_slide_flight_rise");
    scene_ticks(&scene, 0, 22);
    ok = ok && slide_shot(&canvas, &scene, dir, "212_slide_flight_apex");
    for (int i = 0; i < 400 && scene.game.slide.sledge.mode == SLEDGE_FLIGHT; i++) {
        scene_tick(&scene, 0);
    }
    ok = ok && slide_shot(&canvas, &scene, dir, "213_slide_landing");
    scene_ticks(&scene, 0, 10);
    ok = ok && slide_shot(&canvas, &scene, dir, "214_slide_landing_after");
    game_free(&scene.game);

    /* The snowman's burst and an ice block's shatter, frame by frame. */
    ok = ok && slide_scene(&scene, view.width, 5u);
    course = scene.game.slide.course;
    int snow = -1;
    for (int i = 0; i < course->obstacle_count && snow < 0; i++) {
        if (course->obstacles[i].kind == OBSTACLE_SNOWMAN && course->obstacles[i].hat == 2) {
            snow = i;
        }
    }
    if (snow >= 0) {
        SlideObstacle *ob = &scene.game.slide.course->obstacles[snow];
        slide_put(&scene, ob->x - 90.0f, 8.0f);
        scene_ticks(&scene, 0, 2);
        ok = ok && slide_shot(&canvas, &scene, dir, "220_slide_snowman");
        static const float k_ages[] = { 0.05f, 0.2f, 0.45f, 0.8f };
        for (int k = 0; k < 4; k++) {
            ob->state = OBSTACLE_BROKEN;
            ob->age = k_ages[k];
            char name[48];
            snprintf(name, sizeof name, "22%d_slide_burst_%d", k + 1, k);
            ok = ok && slide_shot(&canvas, &scene, dir, name);
        }
    }
    game_free(&scene.game);

    /* The avalanche: the rumble, the wall behind him, and its crash into the last ramp. */
    ok = ok && slide_scene(&scene, view.width, 5u);
    course = scene.game.slide.course;
    slide_put(&scene, course->avalanche_x + 400.0f, 18.5f);
    scene_ticks(&scene, 0, 80);
    ok = ok && slide_shot(&canvas, &scene, dir, "230_slide_avalanche_rumble");
    const SlideRamp *last = &course->ramps[course->ramp_count - 1];
    for (int i = 0; i < course->ramp_count; i++) {
        if (course->ramps[i].finale) {
            last = &course->ramps[i];
        }
    }
    slide_put(&scene, last->lip_x - 200.0f, 19.0f);
    scene_ticks(&scene, 0, 30);
    ok = ok && slide_shot(&canvas, &scene, dir, "231_slide_avalanche_near_ramp");
    for (int i = 0; i < 600 && !scene.game.slide.crashed; i++) {
        scene_tick(&scene, 0);
    }
    scene_ticks(&scene, 0, 8);
    ok = ok && slide_shot(&canvas, &scene, dir, "232_slide_avalanche_crash");
    game_free(&scene.game);

    /* The finish: through the pole, the camera holds, the wall thunders past. */
    ok = ok && slide_scene(&scene, view.width, 5u);
    course = scene.game.slide.course;
    slide_put(&scene, course->finish_x - 160.0f, 24.0f);
    for (int i = 0; i < 400 && !game_stage_cleared(&scene.game); i++) {
        scene_tick(&scene, 0);
    }
    scene_ticks(&scene, 0, 30);
    ok = ok && slide_shot(&canvas, &scene, dir, "240_slide_finish_a");
    scene_ticks(&scene, 0, 60);
    ok = ok && slide_shot(&canvas, &scene, dir, "241_slide_finish_b");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok && shoot_sledge_poses(dir) && shoot_seated_sheet(dir);
}

#endif /* BERNIE_SLIDE_SHOTS_H */
