/*
 * wardrobe_shots.h - The options menu and its wardrobe (ui/options.h), from both menus that open it, and
 * Bernie dressed from it wherever he is drawn: his frames, the sledge, the plane, the map. Included by render_shots.c
 * (`render-shots DIR wardrobe` makes just these).
 */
#ifndef BERNIE_WARDROBE_SHOTS_H
#define BERNIE_WARDROBE_SHOTS_H

#include "render/draw_hat.h"
#include "render/map_armor.h"
#include "render/map_hat.h"
#include "render/outfit_dye.h"
#include "render/paint.h"
#include "render/render_wardrobe.h"
#include "render/sprite_seated.h"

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

    /* The bobble hat, then down to the scarves (the list on its way), the green one, and a yellow shirt. */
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
    snprintf(name, sizeof name, "93_options_%s_d_scarves", tag);
    ok = ok && save_menu(&canvas, &scene, dir, name);
    wardrobe_press(&scene, BUTTON_DOWN, 2);
    wardrobe_press(&scene, BUTTON_DOWN, 2);
    wardrobe_press(&scene, BUTTON_RIGHT, 2);
    wardrobe_press(&scene, BUTTON_RIGHT, 2);
    wardrobe_press(&scene, BUTTON_CONFIRM, 2);
    wardrobe_press(&scene, BUTTON_DOWN, 60);
    ok = ok && sprites_dress(&canvas.sheet, canvas.renderer, &scene.menu.options.outfit);
    snprintf(name, sizeof name, "93_options_%s_e_shirts", tag);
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
        const Outfit outfit = { { [OUTFIT_SCARF] = row, [OUTFIT_SHIRT] = row, [OUTFIT_PANTS] = row, [OUTFIT_SHOES] = row } };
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
    const Outfit outfit = { { [OUTFIT_SHIRT] = 3, [OUTFIT_PANTS] = 1, [OUTFIT_SCARF] = 4 } };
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

/* A page for each hat: on every frame of his, facing right (the upper half) and then left; the last of each half is the hat on his head alone (the plane's pilot). */
static bool shoot_hats(const char *dir)
{
    enum { COLS = 21, PITCH_X = 32, PITCH_Y = 37 };
    Canvas canvas;
    if (!canvas_create(&canvas, COLS * PITCH_X)) {
        return false;
    }
    bool ok = true;
    for (int hat = HAT_SANTA; hat < HAT_COUNT; hat++) {
        SDL_SetRenderDrawColor(canvas.renderer, 40, 62, 118, 255);
        SDL_RenderClear(canvas.renderer);
        for (int i = 0; i < 2 * (PF_COUNT + 1); i++) {
            const int x = i % COLS * PITCH_X + 4, y = i / COLS * PITCH_Y + 12;
            const int frame = i % (PF_COUNT + 1);
            const bool flip = i > PF_COUNT;
            if (frame == PF_COUNT) {
                draw_sprite(canvas.renderer, &canvas.sheet, SPRITE_BERNIE_HEAD, x + 6, y, false);
                draw_hat_on(canvas.renderer, &canvas.sheet, (Hat)hat, HAT_SIDE, x + 6, y);
            } else {
                draw_sprite(canvas.renderer, &canvas.sheet, (SpriteId)frame, x, y, flip);
                draw_hat(canvas.renderer, &canvas.sheet, (Hat)hat, (PlayerFrame)frame, flip, x, y);
            }
        }
        SDL_RenderPresent(canvas.renderer);
        char name[64];
        snprintf(name, sizeof name, "97_hats_%d", hat);
        ok = write_scaled(canvas.target, dir, name) && ok;
    }
    canvas_destroy(&canvas);
    return ok;
}

/* In a hat where it is not simply on his head: the wardrobe's squares, the little Bernie of the map (a strip of all of them, front, back, side and cheering), the ending's
 * sleigh, the plane thrown out, and the sledge down a slope with an arm up. */
static bool shoot_hat_places(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    SquareCursor wardrobe = { .section = OUTFIT_HAT, .index = HAT_VIKING };
    const Outfit in_santa = { { [OUTFIT_SHIRT] = 2, [OUTFIT_PANTS] = 1, [OUTFIT_SCARF] = 3, [OUTFIT_HAT] = HAT_SANTA } };
    bool ok = sprites_dress(&canvas.sheet, canvas.renderer, &in_santa);
    render_wardrobe(canvas.renderer, &canvas.sheet, &wardrobe, &in_santa, false, 0.0f);
    SDL_RenderPresent(canvas.renderer);
    ok = ok && write_scaled(canvas.target, dir, "98_hats_wardrobe");

    const StageList stages = stage_list();
    MapScene map;
    memset(&map, 0, sizeof map);
    ok = ok && worldmap_art_create(&map.art, canvas.renderer, world_get(0), view.width) && open_map(&map, &stages, 1, 0, view.width);
    SDL_Surface *strip = paint_surface(HAT_COUNT * 24, MINI_FRAMES * 24);
    for (int hat = 0; ok && strip != NULL && hat < HAT_COUNT; hat++) {
        const Outfit outfit = { { [OUTFIT_HAT] = hat } };
        SDL_FillRect(strip, &(SDL_Rect){ hat * 24, 0, 24, MINI_FRAMES * 24 }, SDL_MapRGBA(strip->format, 205, 218, 240, 255));
        for (int f = 0; f < MINI_FRAMES; f++) {
            ok = mini_bernie_paint(strip, hat * 24 + 6, f * 24 + 10, (MiniFrame)f) && ok;
            mini_hat_paint(strip, hat * 24 + 6, f * 24 + 10, (Hat)hat, (MiniFrame)f);
        }
        ok = ok && worldmap_art_dress(&map.art, canvas.renderer, &outfit);
    }
    ok = ok && strip != NULL && write_scaled(strip, dir, "98_hats_mini") && save_map(&canvas, &map, dir, "98_hats_map");
    SDL_FreeSurface(strip);
    worldmap_free(&map.map);
    worldmap_art_destroy(&map.art);

    /* The sledge, at every tilt of the slope, riding and with the arm up; the pilot's head, turned as the thrown plane turns it. */
    for (int hat = HAT_SANTA; ok && hat < HAT_COUNT; hat += 5) {
        SDL_SetRenderDrawColor(canvas.renderer, 90, 120, 170, 255);
        SDL_RenderClear(canvas.renderer);
        for (int i = 0; i < 9; i++) {
            const float tilt = (float)(i - 4) * 0.17f;
            const int x = 30 + i * 50;
            for (int row = 0; row < 2; row++) {
                const SeatedLook look = row == 0 ? SEAT_RIDE : SEAT_UP;
                draw_sprite(canvas.renderer, &canvas.sheet, sprite_seated(SEATED_BERNIE, look, tilt), x - SEATED_HIP_X, 60 + row * 65 - SEATED_HIP_Y, false);
                draw_hat_seated(canvas.renderer, &canvas.sheet, (Hat)hat, look, tilt, x, 60 + row * 65);
            }
            draw_sprite_turned(canvas.renderer, &canvas.sheet, SPRITE_BERNIE_HEAD, x, 180, (float)i * 40.0f);
            draw_hat_on_turned(canvas.renderer, &canvas.sheet, (Hat)hat, x, 180, (float)i * 40.0f);
        }
        SDL_RenderPresent(canvas.renderer);
        char name[64];
        snprintf(name, sizeof name, "98_hats_turned_%d", hat);
        ok = write_scaled(canvas.target, dir, name);
    }
    canvas_destroy(&canvas);
    return ok;
}

/* The knight armor: every frame of his facing right and then left, him on the sledge in every look, and the wardrobe's costumes before the game is beaten and after. */
static bool shoot_armor(const char *dir)
{
    enum { COLS = 21, PITCH_X = 32, PITCH_Y = 37 };
    const Outfit armor = { { [OUTFIT_COSTUME] = COSTUME_KNIGHT, [OUTFIT_SCARF] = 2 } };
    Canvas canvas;
    if (!canvas_create(&canvas, COLS * PITCH_X)) {
        return false;
    }
    bool ok = sprites_dress(&canvas.sheet, canvas.renderer, &armor);
    SDL_SetRenderDrawColor(canvas.renderer, 40, 62, 118, 255);
    SDL_RenderClear(canvas.renderer);
    for (int i = 0; i < 2 * PF_COUNT; i++) {
        const int x = i % COLS * PITCH_X + 4, y = i / COLS * PITCH_Y + 12;
        draw_sprite(canvas.renderer, &canvas.sheet, (SpriteId)(i % PF_COUNT), x, y, i >= PF_COUNT);
        draw_hat(canvas.renderer, &canvas.sheet, HAT_KNIGHT, (PlayerFrame)(i % PF_COUNT), i >= PF_COUNT, x, y);
    }
    SDL_RenderPresent(canvas.renderer);
    ok = ok && write_scaled(canvas.target, dir, "99_armor_frames");
    SDL_RenderClear(canvas.renderer);
    for (int i = 0; i < SEATED_LOOKS * 4; i++) {
        const int x = 30 + i / 4 * 60, y = 45 + i % 4 * 50;
        const float tilt = (float)(i % 4 - 1) * 0.3f;
        draw_sprite(canvas.renderer, &canvas.sheet, sprite_seated(SEATED_BERNIE, (SeatedLook)(i / 4), tilt), x - SEATED_HIP_X, y - SEATED_HIP_Y, false);
        draw_hat_seated(canvas.renderer, &canvas.sheet, HAT_KNIGHT, (SeatedLook)(i / 4), tilt, x, y);
    }
    SDL_RenderPresent(canvas.renderer);
    ok = ok && write_scaled(canvas.target, dir, "99_armor_seated");
    const Outfit own = outfit_default();
    for (int beaten = 0; beaten < 2; beaten++) {
        const Outfit *worn = beaten == 1 ? &armor : &own;
        SquareCursor cursor;
        squares_open(&k_wardrobe_grid, &cursor, OUTFIT_COSTUME, COSTUME_KNIGHT);
        ok = ok && sprites_dress(&canvas.sheet, canvas.renderer, worn);
        SDL_RenderClear(canvas.renderer);
        render_wardrobe(canvas.renderer, &canvas.sheet, &cursor, worn, beaten == 1, 0.0f);
        SDL_RenderPresent(canvas.renderer);
        ok = ok && write_scaled(canvas.target, dir, beaten == 1 ? "99_armor_wardrobe_beaten" : "99_armor_wardrobe_locked");
    }
    const StageList stages = stage_list();
    MapScene map;
    memset(&map, 0, sizeof map);
    ok = ok && worldmap_art_create(&map.art, canvas.renderer, world_get(0), COLS * PITCH_X) && worldmap_art_dress(&map.art, canvas.renderer, &armor) &&
         open_map(&map, &stages, 1, 0, COLS * PITCH_X) && save_map(&canvas, &map, dir, "99_armor_map");
    SDL_Surface *strip = paint_surface(MINI_FRAMES * 24, 24);
    if (ok && strip != NULL) {
        SDL_FillRect(strip, NULL, SDL_MapRGBA(strip->format, 205, 218, 240, 255));
        for (int f = 0; f < MINI_FRAMES; f++) {
            ok = mini_bernie_paint(strip, f * 24 + 6, 10, (MiniFrame)f) && ok;
            mini_armor_paint(strip, f * 24 + 6, 10, (MiniFrame)f);
            mini_hat_paint(strip, f * 24 + 6, 10, HAT_KNIGHT, (MiniFrame)f);
        }
        ok = write_scaled(strip, dir, "99_armor_mini") && ok;
    }
    SDL_FreeSurface(strip);
    worldmap_free(&map.map);
    worldmap_art_destroy(&map.art);
    canvas_destroy(&canvas);
    return ok;
}

/* The shoes: their section of the wardrobe, and each pair on every frame of his (a page a pair) and on the map's little Bernie. */
static bool shoot_shoes(const char *dir)
{
    enum { COLS = 21, PITCH = 26 };
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, COLS * PITCH > view.width ? COLS * PITCH : view.width)) {
        return false;
    }
    const int pairs = outfit_count(OUTFIT_SHOES);
    SDL_Surface *out = paint_surface(COLS * PITCH, 4 * PITCH + 30), *minis = paint_surface(MINI_FRAMES * 24, pairs * 24);
    bool ok = out != NULL && minis != NULL;
    for (int pair = 0; ok && pair < pairs; pair++) {
        const Outfit outfit = { { [OUTFIT_SHOES] = pair } };
        ok = sprites_dress(&canvas.sheet, canvas.renderer, &outfit);
        SDL_FillRect(out, NULL, SDL_MapRGBA(out->format, 0x6f, 0x8f, 0xc8, 255));
        for (int i = 0; i < PF_COUNT; i++) {
            SDL_Rect to = { i % COLS * PITCH + 1, i / COLS * PITCH + 1, 0, 0 };
            SDL_BlitSurface(canvas.sheet.atlas_art, &canvas.sheet.rects[i], out, &to);
        }
        char name[64];
        snprintf(name, sizeof name, "100_shoes_%d", pair);
        ok = ok && write_scaled(out, dir, name);
        SDL_FillRect(minis, &(SDL_Rect){ 0, pair * 24, MINI_FRAMES * 24, 24 }, SDL_MapRGBA(minis->format, 205, 218, 240, 255));
        for (int f = 0; f < MINI_FRAMES; f++) {
            SDL_Surface *mini = paint_surface(MINI_W, MINI_H);
            const SDL_Rect all = { 0, 0, MINI_W, MINI_H };
            ok = ok && mini != NULL && mini_bernie_paint(mini, 0, 0, (MiniFrame)f);
            if (ok) {
                outfit_dye(mini, all, &outfit);
                SDL_BlitSurface(mini, NULL, minis, &(SDL_Rect){ f * 24 + 6, pair * 24 + 6, 0, 0 });
            }
            SDL_FreeSurface(mini);
        }
    }
    ok = ok && write_scaled(minis, dir, "100_shoes_mini");
    SDL_FreeSurface(out);
    SDL_FreeSurface(minis);
    const Outfit red = { { [OUTFIT_SHOES] = 2 } };
    SquareCursor cursor;
    squares_open(&k_wardrobe_grid, &cursor, OUTFIT_SHOES, 2);
    ok = ok && sprites_dress(&canvas.sheet, canvas.renderer, &red);
    SDL_SetRenderDrawColor(canvas.renderer, 40, 62, 118, 255);
    SDL_RenderClear(canvas.renderer);
    render_wardrobe(canvas.renderer, &canvas.sheet, &cursor, &red, false, 0.0f);
    SDL_RenderPresent(canvas.renderer);
    ok = ok && write_scaled(canvas.target, dir, "100_shoes_wardrobe");
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_wardrobe(const char *dir)
{
    return shoot_wardrobe_menu(dir, 1920, 1080, "1920") &&
           shoot_wardrobe_menu(dir, MIN_SCREEN_W * 4, SCREEN_H * 4, "256") &&
           shoot_wardrobe_pause(dir) && shoot_wardrobe_sheet(dir) && shoot_wardrobe_places(dir) && shoot_hats(dir) && shoot_hat_places(dir) && shoot_armor(dir) && shoot_shoes(dir);
}

#endif /* BERNIE_WARDROBE_SHOTS_H */
