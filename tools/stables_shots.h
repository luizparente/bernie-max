/*
 * stables_shots.h - The screenshots of Reindeer Stables for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_STABLES_SHOTS_H
#define BERNIE_STABLES_SHOTS_H

#include "render/draw_brutes.h"
#include "render/backdrop_stables.h"
#include "render/draw_calves.h"
#include "render/draw_slide_stables_gate.h"
#include "render/draw_crows.h"
#include "render/draw_scarecrows.h"
#include "render/stables_tiles.h"

static bool stables_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "reindeer-stables"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

static void stables_stand_at(Scene *scene, int col)
{
    Game *game = &scene->game;
    float y = (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE);
    for (int row = 0; row < game->map.rows; row++) {
        if (tilemap_is_solid(&game->map, col, row)) {
            y = (float)(row * TILE_SIZE);
            break;
        }
    }
    game_place_player(game, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, y }, FACING_RIGHT);
    if (game->claire.present) {
        game_bring_claire(game);
    }
    scene_ticks(scene, 0, 4);
}

static void stables_floor(SDL_Renderer *r, int sy)
{
    SDL_SetRenderDrawColor(r, 120, 90, 60, 255);
    SDL_Rect floor = { 0, sy, 480, 3 };
    SDL_RenderFillRect(r, &floor);
    SDL_SetRenderDrawColor(r, 255, 120, 160, 255);
    SDL_Rect bernie = { 4, sy - 22, 2, 22 };
    SDL_RenderFillRect(r, &bernie);
}

/* The three creatures in every pose at game scale on a plain floor, beside a 22 px bar for Bernie's height. */
static bool shoot_stables_creatures(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W * 2)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 26, 34, 70, 255);
    SDL_RenderClear(r);
    for (int row = 0; row < 3; row++) {
        stables_floor(r, 64 + row * 74);
    }
    static const ScarecrowState k_scare[8] = { SCARECROW_SHUFFLING, SCARECROW_SHUFFLING, SCARECROW_SHUFFLING, SCARECROW_RAISING, SCARECROW_RAISING, SCARECROW_LUNGING, SCARECROW_RECOVERING, SCARECROW_SHUFFLING };
    for (int i = 0; i < 8; i++) {                                      /* the scarecrow: the shuffle, the fork cocked back with the tines flashing, the lunge, the recovery, the three looks, frozen */
        ScarecrowField field;
        scarecrows_clear(&field);
        (void)scarecrows_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT, (uint32_t)i);
        Scarecrow *s = &field.items[0];
        s->state = k_scare[i];
        s->variant = i % SCARECROW_VARIANTS;
        s->walk_distance = (float)i * SCARECROW_STEP_PX * 0.5f;
        s->timer = i == 3 ? 0.1f : (i == 4 ? 0.36f : (i == 6 ? 0.2f : 0.1f));
        s->frozen = i == 7 ? 3.0f : 0.0f;
        draw_scarecrow_at(r, s, 36 + i * 54, 64);
    }
    static const CrowState k_crow[8] = { CROW_PERCHED, CROW_PERCHED, CROW_RUFFLING, CROW_FLYING, CROW_FLYING, CROW_RETURNING, CROW_PERCHED, CROW_PERCHED };
    for (int i = 0; i < 8; i++) {                                      /* the crow: perched (two tilts), ruffled, flying (wings up, down), returning, with and without the shoe, frozen */
        CrowField field;
        crows_clear(&field);
        (void)crows_add(&field, (Vec2){ 0.0f, 0.0f }, FACING_RIGHT);
        Crow *c = &field.items[0];
        c->state = k_crow[i];
        c->timer = (float)i * 0.6f;
        c->flap = i == 3 ? 0.0f : (i == 4 ? 0.07f : 0.2f);
        c->carrying = i != 6;
        c->frozen = i == 7 ? 3.0f : 0.0f;
        draw_crow_at(r, c, 36 + i * 54, 138 - 8);
    }
    draw_crow_shoe(r, 450, 100, 0.0f);
    draw_crow_shoe(r, 466, 100, 1.0f);
    static const BruteState k_brute[8] = { BRUTE_PLODDING, BRUTE_PLODDING, BRUTE_WINDING_UP, BRUTE_WINDING_UP, BRUTE_SWINGING, BRUTE_SWINGING, BRUTE_RECOVERING, BRUTE_PLODDING };
    for (int i = 0; i < 8; i++) {                                      /* the brute: the plod, the whirl, the swing (over the top, down), the pause with the hook dragging, staggered, frozen */
        BruteField field;
        brutes_clear(&field);
        (void)brutes_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT);
        Brute *b = &field.items[0];
        b->state = k_brute[i];
        b->walk_distance = (float)i * BRUTE_STEP_PX * 0.5f;
        b->timer = i == 2 ? 0.1f : (i == 3 ? 0.3f : (i == 4 ? 0.05f : (i == 5 ? 0.28f : 0.2f)));
        b->hurt = i == 6 ? BRUTE_HURT_TIME : 0.0f;
        b->frozen = i == 7 ? 3.0f : 0.0f;
        draw_brute_at(r, b, 40 + i * 56, 212);
    }
    const bool ok = save_canvas(&canvas, dir, "410_stables_creatures");
    canvas_destroy(&canvas);
    return ok;
}

/* The calves: locked in (three coats), the gate cracking, the gate bursting, free and hopping; beside a 22 px bar for Bernie's height. */
static bool shoot_stables_calves(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W * 2)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 26, 34, 70, 255);
    SDL_RenderClear(r);
    stables_floor(r, 120);
    for (int i = 0; i < 7; i++) {
        VillagerField field;
        villagers_clear(&field);
        (void)villagers_add(&field, (Vec2){ 0.0f, 100.0f }, i % 3);
        Villager *v = &field.items[0];
        v->state = i < 3 ? VILLAGER_ICED : (i == 3 || i == 4 ? VILLAGER_CRACKING : VILLAGER_FREE);
        v->timer = i == 3 ? VILLAGER_CRACK_TIME * 0.4f : (i == 4 ? VILLAGER_CRACK_TIME * 0.9f : 0.35f + 0.1f * (float)i);
        draw_calf_at(r, v, 36 + i * 60, 120, 0.3f * (float)i);
    }
    const bool ok = save_canvas(&canvas, dir, "411_stables_calves");
    canvas_destroy(&canvas);
    return ok;
}

/* The way in, seen from the end of Glacier Slide: the stables' gate beside Bernie's height. */
static bool shoot_stables_gate(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 120, 160, 214, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawColor(r, 232, 242, 252, 255);
    SDL_Rect snow = { 0, 150, MIN_SCREEN_W, SCREEN_H - 150 };
    SDL_RenderFillRect(r, &snow);
    draw_stables_gate_at(r, 140, 150, 0.4f);
    SDL_SetRenderDrawColor(r, 255, 105, 180, 255);
    SDL_Rect bernie = { 60, 150 - 22, 12, 22 };
    SDL_RenderFillRect(r, &bernie);
    const bool ok = save_canvas(&canvas, dir, "412_slide_stables_gate");
    canvas_destroy(&canvas);
    return ok;
}

/* The backdrop alone at three places along it (the windmills, the silos, the barns, the firs, the lamp posts and the fence): 413_stables_backdrop. */
static bool shoot_stables_backdrop(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W)) {
        return false;
    }
    SDL_Surface *sheet_surface = SDL_CreateRGBSurfaceWithFormat(0, MIN_SCREEN_W, SCREEN_H * 3, 32, SDL_PIXELFORMAT_RGBA32);
    StablesBackdrop bd;
    bool ok = sheet_surface != NULL && backdrop_stables_create(&bd, canvas.renderer, MIN_SCREEN_W);
    if (ok) {
        static const int k_cameras[3] = { 900, 1700, 2900 };
        for (int i = 0; i < 3 && ok; i++) {
            SDL_SetRenderDrawColor(canvas.renderer, 0, 0, 0, 255);
            SDL_RenderClear(canvas.renderer);
            backdrop_stables_draw(canvas.renderer, &bd, &canvas.sheet.lighting, k_cameras[i], 1.0f);
            SDL_RenderReadPixels(canvas.renderer, NULL, SDL_PIXELFORMAT_RGBA32, (Uint8 *)sheet_surface->pixels + (size_t)i * (size_t)sheet_surface->pitch * SCREEN_H, sheet_surface->pitch);
        }
        char path[512];
        snprintf(path, sizeof path, "%s/413_stables_backdrop.bmp", dir);
        ok = ok && SDL_SaveBMP(sheet_surface, path) == 0;
        backdrop_stables_destroy(&bd);
    }
    if (sheet_surface != NULL) {
        SDL_FreeSurface(sheet_surface);
    }
    canvas_destroy(&canvas);
    return ok;
}

/* The stage along its way: the yard, the hall, the foot of the hayloft, its deck, the paddock, the last run. */
static bool shoot_stables_views(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W)) {
        return false;
    }
    Scene scene;
    if (!stables_scene(&scene, MIN_SCREEN_W, SHOT_SEED)) {
        canvas_destroy(&canvas);
        return false;
    }
    const StablesLayout *lay = &scene.game.stables.layout;
    const struct { const char *name; } k_views[] = {
        { "400_stables_yard" }, { "401_stables_hall" }, { "402_stables_loft_foot" }, { "403_stables_loft_deck" }, { "404_stables_paddock" }, { "405_stables_exit" },
    };
    const int cols[] = { 3, lay->hall_first - 6, lay->loft_first - 4, lay->loft_first + 12, lay->paddock_first + 30, scene.game.goal_col - 9 };
    bool ok = true;
    for (int i = 0; i < 6; i++) {
        stables_stand_at(&scene, cols[i]);
        scene_ticks(&scene, 0, 40);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_views[i].name);
    }
    int rotted = -1;                                                  /* the first rotted board of the hall: the mine's crumbling timber */
    for (int col = lay->hall_first; col < lay->paddock_first && rotted < 0; col++) {
        for (int row = 0; row < scene.game.map.rows; row++) {
            if (tilemap_get(&scene.game.map, col, row) == TILE_THIN_ICE) {
                rotted = col;
                break;
            }
        }
    }
    if (rotted >= 0) {
        stables_stand_at(&scene, rotted - 7);
        scene_ticks(&scene, 0, 40);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "414_stables_rotted_boards");
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The Golden Reins: on the peg at the loft's end, in his hand, the lasso on its way up to a paddock ring, and the swing. */
static bool shoot_stables_reins(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W)) {
        return false;
    }
    Scene scene;
    uint32_t seed = SHOT_SEED;
    bool found = false;
    for (; seed < SHOT_SEED + 12 && !found; seed++) {                     /* a seed whose paddock has a ring */
        found = stables_scene(&scene, MIN_SCREEN_W, seed) && scene.game.stables.rings.count > 0;
        if (!found) {
            game_free(&scene.game);
        }
    }
    if (!found) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    const StablesLayout *lay = &game->stables.layout;
    bool ok = true;
    game_place_player(game, (Vec2){ ((float)lay->reins_col - 4.0f) * (float)TILE_SIZE, (float)((SCREEN_H / TILE_SIZE - 2 - STABLES_LOFT_ROWS) * TILE_SIZE) }, FACING_RIGHT);
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "406_stables_reins_on_the_peg");
    const Ring ring = game->stables.rings.items[0];
    stables_stand_at(&scene, (int)(ring.post_x / (float)TILE_SIZE) - 1);
    game->player.has_lantern = true;
    game->player.lantern_is_reins = true;
    game->lantern_item.active = false;
    for (int i = 0; i < MAX_SCARECROWS; i++) {              /* a clear stage, so the picture is of the whip alone */
        game->stables.scarecrows.items[i].active = false;
    }
    for (int i = 0; i < MAX_CROWS; i++) {
        game->stables.crows.items[i].active = false;
    }
    for (int i = 0; i < MAX_BRUTES; i++) {
        game->stables.brutes.items[i].active = false;
    }
    scene_ticks(&scene, 0, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "407_stables_reins_in_hand_at_a_ring");
    (void)fireball_launch_kind(&game->fireball, player_lantern_origin(&game->player), (int)game->player.facing, FIREBALL_LASSO);
    scene_ticks(&scene, 0, 8);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "408_stables_lasso_in_flight");
    scene_ticks(&scene, 0, 50);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "409_stables_swinging");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_stables(const char *dir)
{
    return shoot_stables_creatures(dir) && shoot_stables_calves(dir) && shoot_stables_gate(dir) && shoot_stables_backdrop(dir) && shoot_stables_views(dir) && shoot_stables_reins(dir);
}

#endif /* BERNIE_STABLES_SHOTS_H */
