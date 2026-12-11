/*
 * bird_shots.h - The screenshots of Aurora Ridge's evil birds, and of the plane knocked out of the sky, for render_shots.c (included there: it needs its
 * Canvas and Scene).
 */
#ifndef BERNIE_BIRD_SHOTS_H
#define BERNIE_BIRD_SHOTS_H

#include "npc/bird.h"
#include "render/draw_birds.h"
#include "render/shape_canvas.h"

/* A bird in the state a shot wants: its own traits except those given. */
static Bird *place_bird(BirdField *field, int palette, float size, BirdPhase phase, float beat_share, int facing)
{
    const int slot = birds_count(field);
    (void)birds_add(field, (Vec2){ 100.0f, 100.0f }, 9u + (uint32_t)palette);
    Bird *bird = &field->items[slot];
    bird->entered = true;
    bird->palette = palette;
    bird->size = size;
    bird->phase = phase;
    bird->facing = facing;
    bird->dir = facing;
    bird->clock = beat_share * bird_flap_seconds(bird);
    bird->bob_phase = 0.0f;
    bird->time = phase == BIRD_WARN ? 0.4f : 0.2f;
    bird->vel = phase == BIRD_LUNGE ? (Vec2){ (float)facing * 150.0f, 150.0f } : (Vec2){ (float)facing * 40.0f, 0.0f };
    return bird;
}

/* The only bird of an emptied field. */
static Bird *shot_bird(BirdField *field, int palette, float size, BirdPhase phase, float beat_share, int facing)
{
    birds_clear(field);
    return place_bird(field, palette, size, phase, beat_share, facing);
}

/* Every plumage and several sizes and poses on flat sky blue: rows are the eight plumages, columns a sparrow with its wings up, a bird mid-beat with them down, a middling one gliding, an eagle with them up, the warning, the strike. */
static bool shoot_bird_sheet(const char *dir)
{
    const int cell_w = 100;
    const int cell_h = 90;
    const int cols = 6;
    const int width = cols * cell_w;
    const int height = BIRD_PALETTES * cell_h;
    SDL_Surface *target = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *renderer = target != NULL ? SDL_CreateSoftwareRenderer(target) : NULL;
    if (renderer == NULL) {
        SDL_FreeSurface(target);
        return false;
    }
    SDL_SetRenderDrawColor(renderer, 0x6f, 0xb4, 0xe8, 255);
    SDL_RenderClear(renderer);
    static BirdField field;
    for (int row = 0; row < BIRD_PALETTES; row++) {
        const struct { float size; BirdPhase phase; float beat; int facing; } k_cells[6] = {
            { 0.8f, BIRD_CRUISE, 0.25f, 1 }, { 1.0f, BIRD_CRUISE, 0.75f, 1 }, { 1.25f, BIRD_CRUISE, 0.0f, -1 },
            { 1.5f, BIRD_CRUISE, 0.25f, 1 }, { 1.2f, BIRD_WARN, 0.25f, -1 }, { 1.2f, BIRD_LUNGE, 0.0f, -1 }
        };
        for (int col = 0; col < cols; col++) {
            const Bird *bird = shot_bird(&field, row, k_cells[col].size, k_cells[col].phase, k_cells[col].beat, k_cells[col].facing);
            draw_bird_at(renderer, bird, col * cell_w + cell_w / 2, row * cell_h + cell_h / 2);
        }
    }
    SDL_RenderPresent(renderer);
    const bool ok = write_scaled(target, dir, "130_birds_sheet");
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(target);
    return ok;
}


/* Puts a bird into the sky of a scene at world (x, y), already in view, in the state asked for. */
static Bird *scene_bird(Scene *scene, float x, float y, int palette, float size, BirdPhase phase, int facing)
{
    Bird *bird = place_bird(&scene->game.birds, palette, size, phase, 0.3f, facing);
    bird->pos = (Vec2){ x, y };
    bird->station.x = x;
    return bird;
}

/* The birds in the sky and the plane thrown out of it: a flock on the screen, one coming down on the plane, and the frames of the knock (hit, tumbling, thrown off, back and blinking). */
static bool shoot_sky_birds(const char *dir)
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
    scene_ticks(&scene, BUTTON_RIGHT, 60);
    birds_clear(&scene.game.birds);
    const float x = scene.game.camera.x;
    (void)scene_bird(&scene, x + 300.0f, 60.0f, 0, 0.85f, BIRD_CRUISE, -1);
    (void)scene_bird(&scene, x + 190.0f, 150.0f, 1, 1.2f, BIRD_CRUISE, -1);
    (void)scene_bird(&scene, x + 100.0f, 40.0f, 3, 1.5f, BIRD_CRUISE, 1);
    (void)scene_bird(&scene, x + 230.0f, 100.0f, 5, 1.0f, BIRD_CRUISE, 1);
    ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "132_sky_birds");
    /* One that has noticed the plane and is about to strike, close in front of it. */
    birds_clear(&scene.game.birds);
    Bird *striker = scene_bird(&scene, scene.game.plane.pos.x + 70.0f, scene.game.plane.pos.y - 34.0f, 1, 1.3f, BIRD_LUNGE, -1);
    striker->vel = (Vec2){ -150.0f, 120.0f };
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "133_sky_bird_strike");
    /* The hit, and what follows it. */
    birds_clear(&scene.game.birds);
    Bird *hitter = scene_bird(&scene, scene.game.plane.pos.x + 20.0f, scene.game.plane.pos.y - 6.0f, 0, 1.2f, BIRD_LUNGE, -1);
    hitter->vel = (Vec2){ -150.0f, 60.0f };
    static const int k_frames[8] = { 2, 8, 12, 14, 22, 70, 20, 60 };
    for (int k = 0; k < 8; k++) {
        scene_ticks(&scene, BUTTON_RIGHT, k_frames[k]);
        char name[40];
        snprintf(name, sizeof name, "134_sky_knock_%d", k);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

#endif /* BERNIE_BIRD_SHOTS_H */
