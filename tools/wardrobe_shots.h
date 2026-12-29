/*
 * wardrobe_shots.h - The options menu and its wardrobe (ui/options.h), from both menus that open it, and
 * Bernie dressed from it wherever he is drawn: his frames, the sledge, the plane, the map. Included by render_shots.c
 * (`render-shots DIR wardrobe` makes just these).
 */
#ifndef BERNIE_WARDROBE_SHOTS_H
#define BERNIE_WARDROBE_SHOTS_H

#include "render/paint.h"

/* One press of a button in the start menu, and time for the page to settle. */
static void wardrobe_press(MenuScene *scene, uint32_t button, int settle)
{
    menu_scene_ticks(scene, button, false, 1);
    menu_scene_ticks(scene, 0, false, settle);
}

static bool shoot_wardrobe_menu(const char *dir, int display_w, int display_h, const char *tag)
{
    const ViewSize view = view_fit(display_w, display_h);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    MenuScene scene;
    memset(&scene, 0, sizeof scene);
    bool ok = menu_init(&scene.menu, view.width, SHOT_SEED) && menu_art_create(&scene.art, canvas.renderer, view.width);
    fx_init(&scene.fx, view.width, SHOT_SEED);
    char name[64];
    menu_scene_ticks(&scene, 0, false, 480);
    wardrobe_press(&scene, BUTTON_DOWN, 200);
    wardrobe_press(&scene, BUTTON_CONFIRM, 8);
    snprintf(name, sizeof name, "93_options_%s_a_list", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    wardrobe_press(&scene, BUTTON_CONFIRM, 8);
    snprintf(name, sizeof name, "93_options_%s_b_wardrobe", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);

    /* A blue shirt, then down to the pants (the list on its way), denim, and a scarf from the last row. */
    wardrobe_press(&scene, BUTTON_RIGHT, 2);
    wardrobe_press(&scene, BUTTON_RIGHT, 2);
    wardrobe_press(&scene, BUTTON_CONFIRM, 2);
    ok = ok && sprites_dress(&canvas.sheet, canvas.renderer, &scene.menu.options.outfit);
    wardrobe_press(&scene, BUTTON_DOWN, 2);
    wardrobe_press(&scene, BUTTON_DOWN, 2);
    snprintf(name, sizeof name, "93_options_%s_c_scrolling", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    wardrobe_press(&scene, BUTTON_LEFT, 2);
    wardrobe_press(&scene, BUTTON_CONFIRM, 40);
    ok = ok && sprites_dress(&canvas.sheet, canvas.renderer, &scene.menu.options.outfit);
    snprintf(name, sizeof name, "93_options_%s_d_pants", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    wardrobe_press(&scene, BUTTON_DOWN, 2);
    wardrobe_press(&scene, BUTTON_DOWN, 2);
    wardrobe_press(&scene, BUTTON_RIGHT, 2);
    wardrobe_press(&scene, BUTTON_RIGHT, 2);
    wardrobe_press(&scene, BUTTON_CONFIRM, 2);
    wardrobe_press(&scene, BUTTON_DOWN, 60);
    ok = ok && sprites_dress(&canvas.sheet, canvas.renderer, &scene.menu.options.outfit);
    snprintf(name, sizeof name, "93_options_%s_e_scarves", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);

    /* Out again: he stands on the slab in what he chose. */
    menu_scene_ticks(&scene, 0, true, 1);
    menu_scene_ticks(&scene, 0, true, 1);
    menu_scene_ticks(&scene, 0, false, 30);
    snprintf(name, sizeof name, "93_options_%s_f_dressed", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    menu_art_destroy(&scene.art);
    menu_free(&scene.menu);
    canvas_destroy(&canvas);
    return ok;
}

/* The pause menu's way to the same pages, over a stage. */
static bool shoot_wardrobe_pause(const char *dir)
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
        Input input = { 0, 0, 0 };
        pause_open_with_map(&pause);
        const uint32_t presses[] = { BUTTON_DOWN, BUTTON_DOWN, BUTTON_CONFIRM, BUTTON_CONFIRM };
        static const char *const k_names[] = { NULL, "94_pause_options_a_entry", "94_pause_options_b_list", "94_pause_options_c_wardrobe" };
        for (int i = 0; i < 4; i++) {
            input_update(&input, presses[i]);
            pause_update(&pause, &input, false);
            for (int t = 0; t < 10; t++) {
                input_update(&input, 0);
                pause_update(&pause, &input, false);
            }
            if (k_names[i] != NULL) {
                render_game(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, false);
                render_pause(canvas.renderer, &canvas.sheet, &pause);
                SDL_RenderPresent(canvas.renderer);
                ok = ok && write_scaled(canvas.target, dir, k_names[i]);
            }
        }
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

/* Every garment on him, a few of his frames each (a row for each number on the lists), 3x: and the riders, whose Claire must not change. */
static bool shoot_wardrobe_sheet(const char *dir)
{
    enum { ROWS = 10, FRAMES = 12, SIDE = 46 };
    static const int k_frames[FRAMES - 2] = { PF_IDLE_0, PF_WALK_2, PF_WALK_6, PF_JUMP_RISE_0, PF_UPPERCUT, PF_CLIMB_0,
                                              PF_DUCK, PF_PUNCH, PF_SNOW_WIND, PF_SOMERSAULT_1 };
    Canvas canvas;
    if (!canvas_create(&canvas, FRAMES * SIDE)) {
        return false;
    }
    SDL_Surface *out = paint_surface(FRAMES * SIDE, ROWS * SIDE);
    bool ok = out != NULL;
    for (int row = 0; ok && row < ROWS; row++) {
        const Outfit outfit = { { row, row, row } };
        ok = sprites_dress(&canvas.sheet, canvas.renderer, &outfit);
        const SDL_Rect band = { 0, row * SIDE, FRAMES * SIDE, SIDE };
        SDL_FillRect(out, &band, SDL_MapRGBA(out->format, 0x6f, 0x8f, 0xc8, 255));
        for (int f = 0; f < FRAMES; f++) {
            const int id = f < FRAMES - 2 ? k_frames[f] : (int)sprite_seated(f == FRAMES - 2 ? SEATED_BERNIE : SEATED_CLAIRE, SEAT_RIDE, 0.3f);
            const SDL_Rect from = canvas.sheet.rects[id];
            SDL_Rect to = { f * SIDE + (SIDE - from.w) / 2, row * SIDE + SIDE - from.h - 1, from.w, from.h };
            SDL_BlitSurface(canvas.sheet.atlas_art, &from, out, &to);
        }
    }
    ok = ok && write_scaled(out, dir, "95_wardrobe_sheet");
    SDL_FreeSurface(out);
    canvas_destroy(&canvas);
    return ok;
}

/* Dressed on the world map, and in the stage behind it. */
static bool shoot_wardrobe_places(const char *dir)
{
    const Outfit outfit = { { 3, 1, 4 } };
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    const StageList stages = stage_list();
    MapScene map;
    memset(&map, 0, sizeof map);
    bool ok = sprites_dress(&canvas.sheet, canvas.renderer, &outfit) &&
              worldmap_art_create(&map.art, canvas.renderer, world_get(0), view.width) &&
              worldmap_art_dress(&map.art, canvas.renderer, &outfit) && open_map(&map, &stages, 1, 0, view.width);
    ok = ok && save_map(&canvas, &map, dir, "96_wardrobe_map");
    worldmap_free(&map.map);
    worldmap_art_destroy(&map.art);

    Scene scene = { .view_w = view.width };
    if (ok && scene_init(&scene)) {
        scene_ticks(&scene, BUTTON_RIGHT, 75);
        render_game(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, false);
        SDL_RenderPresent(canvas.renderer);
        ok = write_scaled(canvas.target, dir, "96_wardrobe_stage");
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_wardrobe(const char *dir)
{
    return shoot_wardrobe_menu(dir, 1920, 1080, "1920") &&
           shoot_wardrobe_menu(dir, MIN_SCREEN_W * 4, SCREEN_H * 4, "256") &&
           shoot_wardrobe_pause(dir) && shoot_wardrobe_sheet(dir) && shoot_wardrobe_places(dir);
}

#endif /* BERNIE_WARDROBE_SHOTS_H */
