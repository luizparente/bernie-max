/*
 * pass_shots.h - The screenshots of Blizzard Pass for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_PASS_SHOTS_H
#define BERNIE_PASS_SHOTS_H

#include "player/player_body.h"
#include "render/draw_archers.h"
#include "render/draw_swordsmen.h"
#include "render/draw_util.h"
#include "render/draw_pass_props.h"
#include "render/draw_wanderers.h"

static bool pass_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "blizzard-pass"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

/* Puts Bernie (and the camera) at world column `col`, standing on the floor that is there. */
static void pass_stand_at(Scene *scene, int col)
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

/* Draws Bernie's height as a bar at `sx` to judge the size of a creature by. */
static void pass_bar(SDL_Renderer *r, int sx, int sy)
{
    SDL_SetRenderDrawColor(r, 255, 120, 160, 255);
    SDL_Rect bernie = { sx, sy - 22, 2, 22 };
    SDL_RenderFillRect(r, &bernie);
}

static void pass_floor(SDL_Renderer *r, int sy)
{
    SDL_SetRenderDrawColor(r, 150, 170, 220, 255);
    SDL_Rect floor = { 0, sy, 480, 3 };
    SDL_RenderFillRect(r, &floor);
}

/* The three skeleton kinds in every state, side by side on a plain snow floor at game scale (a 22 px bar is Bernie's height). */
static bool shoot_pass_creatures(Canvas *canvas, const char *dir)
{
    SDL_Renderer *r = canvas->renderer;
    SDL_SetRenderDrawColor(r, 14, 22, 54, 255);
    SDL_RenderClear(r);
    /* Row 1: the wanderers: a heap, rising (two), walking (both feet), chasing, frozen (the fall to pieces is its own shot, 311). */
    static const struct { WandererState state; float timer; float walk; bool chasing; float frozen; int facing; } k_w[] = {
        { WANDERER_PILE, 0.0f, 0.0f, false, 0.0f, 1 }, { WANDERER_RISING, 0.3f, 0.0f, false, 0.0f, 1 }, { WANDERER_RISING, 0.6f, 0.0f, false, 0.0f, 1 },
        { WANDERER_WALKING, 0.0f, 0.0f, false, 0.0f, 1 }, { WANDERER_WALKING, 0.0f, 4.0f, false, 0.0f, 1 }, { WANDERER_WALKING, 0.0f, 12.0f, true, 0.0f, -1 },
        { WANDERER_WALKING, 0.0f, 0.0f, false, FREEZE_SECONDS, -1 } };
    pass_floor(r, 52);
    pass_bar(r, 4, 52);
    for (int i = 0; i < (int)(sizeof k_w / sizeof k_w[0]); i++) {
        WandererField field;
        wanderers_clear(&field);
        (void)wanderers_add(&field, (Vec2){ 0.0f, 100.0f }, k_w[i].facing > 0 ? FACING_RIGHT : FACING_LEFT, k_w[i].state == WANDERER_PILE);
        Wanderer *w = &field.items[0];
        w->state = k_w[i].state;
        w->timer = k_w[i].timer;
        w->walk_distance = k_w[i].walk;
        w->chasing = k_w[i].chasing;
        w->frozen = k_w[i].frozen;
        draw_wanderer_at(r, w, 40 + i * 52, 52);
    }
    /* Row 2: the swordsmen: marching (both feet), raising (a third, two thirds, full: the outline pulses), the lunge, the recovery, wind from each side, frozen. */
    static const struct { SwordsmanState state; float timer; float walk; float push; float frozen; int facing; } k_s[] = {
        { SWORDSMAN_ADVANCING, 0.0f, 0.0f, 0.0f, 0.0f, 1 }, { SWORDSMAN_ADVANCING, 0.0f, 4.0f, 0.0f, 0.0f, 1 }, { SWORDSMAN_TELEGRAPH, 0.15f, 0.0f, 0.0f, 0.0f, 1 },
        { SWORDSMAN_TELEGRAPH, 0.4f, 0.0f, 0.0f, 0.0f, 1 }, { SWORDSMAN_LUNGE, 0.1f, 0.0f, 0.0f, 0.0f, 1 }, { SWORDSMAN_RECOVER, 0.3f, 0.0f, 0.0f, 0.0f, 1 },
        { SWORDSMAN_ADVANCING, 0.0f, 0.0f, -60.0f, 0.0f, 1 }, { SWORDSMAN_ADVANCING, 0.0f, 0.0f, 0.0f, FREEZE_SECONDS, -1 } };
    pass_floor(r, 126);
    pass_bar(r, 4, 126);
    for (int i = 0; i < (int)(sizeof k_s / sizeof k_s[0]); i++) {
        SwordsmanField field;
        swordsmen_clear(&field);
        (void)swordsmen_add(&field, (Vec2){ 0.0f, 100.0f }, k_s[i].facing > 0 ? FACING_RIGHT : FACING_LEFT);
        Swordsman *s = &field.items[0];
        s->state = k_s[i].state;
        s->timer = k_s[i].timer;
        s->walk_distance = k_s[i].walk;
        s->push = k_s[i].push;
        s->frozen = k_s[i].frozen;
        draw_swordsman_at(r, s, 40 + i * 52, 126);
    }
    /* Row 3: the archers: watching, drawing (a third, two thirds, full: the sockets glow), the shot's recoil, arrows (flying, flying down, stuck), frozen. */
    static const struct { ArcherState state; float timer; float recoil; float frozen; int facing; } k_a[] = {
        { ARCHER_WATCHING, 0.0f, 9.0f, 0.0f, 1 }, { ARCHER_DRAWING, 0.12f, 9.0f, 0.0f, 1 }, { ARCHER_DRAWING, 0.3f, 9.0f, 0.0f, 1 },
        { ARCHER_DRAWING, 0.5f, 9.0f, 0.0f, 1 }, { ARCHER_WATCHING, 0.0f, 0.0f, 0.0f, 1 }, { ARCHER_WATCHING, 0.0f, 9.0f, 0.0f, -1 },
        { ARCHER_WATCHING, 0.0f, 9.0f, FREEZE_SECONDS, 1 } };
    pass_floor(r, 212);
    pass_bar(r, 4, 212);
    for (int i = 0; i < (int)(sizeof k_a / sizeof k_a[0]); i++) {
        ArcherField field;
        archers_clear(&field);
        (void)archers_add(&field, (Vec2){ 0.0f, 100.0f }, k_a[i].facing > 0 ? FACING_RIGHT : FACING_LEFT, 3u + (uint32_t)i);
        Archer *a = &field.items[0];
        a->state = k_a[i].state;
        a->timer = k_a[i].timer;
        a->recoil = k_a[i].recoil;
        a->frozen = k_a[i].frozen;
        draw_archer_at(r, a, 40 + i * 52, 212);
    }
    draw_arrow_at(r, 440, 190, 100.0f, 0.0f);
    draw_arrow_at(r, 440, 205, 80.0f, 60.0f);
    draw_arrow_at(r, 400, 215, 10.0f, 90.0f);
    return save_canvas(canvas, dir, "310_pass_creatures");
}

/* A struck skeleton of each kind breaking, falling, lying and getting up again (seconds after the blow: 0, .12, .2, .3, .42, .6, 1, 1.6, 2.3, 2.55, 2.8, 2.95). */
static bool shoot_pass_collapse(Canvas *canvas, const char *dir)
{
    SDL_Renderer *r = canvas->renderer;
    SDL_SetRenderDrawColor(r, 14, 22, 54, 255);
    SDL_RenderClear(r);
    static const float k_t[] = { 0.0f, 0.12f, 0.2f, 0.3f, 0.42f, 0.6f, 1.0f, 1.6f, 2.3f, 2.55f, 2.8f, 2.95f };
    for (int row = 0; row < 3; row++) {
        const int sy = 60 + row * 74;
        pass_floor(r, sy);
        pass_bar(r, 4, sy);
        for (int i = 0; i < (int)(sizeof k_t / sizeof k_t[0]); i++) {
            if (row == 0) {
                WandererField field;
                wanderers_clear(&field);
                (void)wanderers_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT, false);
                field.items[0].state = WANDERER_COLLAPSED;
                field.items[0].timer = k_t[i];
                draw_wanderer_at(r, &field.items[0], 34 + i * 40, sy);
            } else if (row == 1) {
                SwordsmanField field;
                swordsmen_clear(&field);
                (void)swordsmen_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT);
                field.items[0].state = SWORDSMAN_COLLAPSED;
                field.items[0].timer = k_t[i];
                draw_swordsman_at(r, &field.items[0], 34 + i * 40, sy);
            } else {
                ArcherField field;
                archers_clear(&field);
                (void)archers_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT, 3u);
                field.items[0].state = ARCHER_COLLAPSED;
                field.items[0].timer = k_t[i];
                draw_archer_at(r, &field.items[0], 34 + i * 40, sy);
            }
        }
    }
    return save_canvas(canvas, dir, "311_pass_collapse");
}

/* Every scenery prop of the pass, every variant, on the snow at game scale beside Bernie's 22 px bar (the shelter rock and the banners are the ones the user asked to see again). */
static bool shoot_pass_props(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, 512)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 20, 30, 70, 255);
    SDL_RenderClear(r);
    for (int row = 0; row < 3; row++) {
        pass_floor(r, 70 + row * 70);
        pass_bar(r, 4, 70 + row * 70);
    }
    for (int variant = 0; variant < PASS_PROP_VARIANTS; variant++) {
        draw_pass_prop_at(r, &canvas.sheet, PROP_SHELTER_ROCK, variant, 50 + variant * 50, 70, 0.0f, 0.0f);
        draw_pass_prop_at(r, &canvas.sheet, PROP_BANNER, variant, 240 + variant * 50, 70, 1.0f + (float)variant, (float)variant * 0.5f);
        draw_pass_prop_at(r, &canvas.sheet, PROP_HEADSTONE, variant, 50 + variant * 40, 140, 0.0f, 0.0f);
        draw_pass_prop_at(r, &canvas.sheet, PROP_GRAVE_MARKER, variant, 190 + variant * 40, 140, 0.0f, 0.0f);
        draw_pass_prop_at(r, &canvas.sheet, PROP_LANTERN_POST, variant, 330 + variant * 40, 140, 1.0f, 0.0f);
        draw_pass_prop_at(r, &canvas.sheet, PROP_DEAD_TREE, variant, 50 + variant * 60, 210, 0.0f, 0.0f);
        draw_pass_prop_at(r, &canvas.sheet, PROP_WRECK, variant, 240 + variant * 50, 210, 0.0f, 0.0f);
    }
    const bool ok = save_canvas(&canvas, dir, "312_pass_props");
    canvas_destroy(&canvas);
    return ok;
}

/* The stage in its five parts and its ending, at the screen's width. */
static bool shoot_pass_views(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!pass_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    const PassLayout *lay = &scene.game.pass.layout;
    const struct { int col; const char *name; } k_views[] = {
        { 3, "300_pass_start" },
        { 0, "301_pass_staff" },
        { 0, "302_pass_ravine" },
        { 0, "303_pass_slope_top" },
        { 0, "304_pass_valley" },
        { 0, "305_pass_graveyard" },
        { 0, "306_pass_summit" },
        { 0, "307_pass_exit" },
    };
    const int cols[] = { 3, lay->staff_col - 8, lay->ravine_first + 20, lay->slope_first + 3, (lay->slope_first + lay->slope_last) / 2,
                         lay->graveyard_first + 12, lay->summit_first + 30, scene.game.goal_col - 18 };
    bool ok = true;
    for (int i = 0; i < 8; i++) {
        pass_stand_at(&scene, cols[i]);
        scene_ticks(&scene, 0, 40);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_views[i].name);
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The way on past the pole: the mouth of the Abandoned Mine, at the screen's width (a scene of its own, a moment after he stands there: nothing is near to hurt him). */
static bool shoot_pass_mine_mouth(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!pass_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    pass_stand_at(&scene, scene.game.goal_col - 9);
    const bool ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "308_pass_mine_mouth");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The things that move, mid-action, at the screen's width: balls (one with bones, one bursting), the warning, a gust, the bell in his hand and its ring, the calm bubble, a falling icicle. */
static bool shoot_pass_action(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!pass_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    const PassLayout *lay = &game->pass.layout;
    pass_stand_at(&scene, lay->slope_first + 30);
    const float px = game->player.body.pos.x + 6.0f;
    const float py = player_feet_y(&game->player);
    game->pass.avalanche.zone_count = 0;                                              /* only the balls placed here */
    for (int k = 0; k < 3; k++) {
        Snowball *ball = &game->pass.avalanche.items[k];
        *ball = (Snowball){ .active = true, .state = k == 2 ? SNOWBALL_BURSTING : SNOWBALL_ROLLING, .pos = { px + 90.0f + 70.0f * (float)k, py - SNOWBALL_RADIUS_PX },
                            .vel = { -AVALANCHE_SPEED, 0.0f }, .bones = k != 1, .variant = k, .roll = 1.0f + (float)k, .timer = 0.2f, .last_sled = -1 };
    }
    game->player.has_lantern = true;
    game->player.lantern_is_bell = true;
    game->player.cannon_charging = true;
    game->player.cannon_charge = BELL_CHARGE_TIME;
    (void)bell_ring_launch(&game->bell_ring, (Vec2){ px, py - 12.0f }, 1, true);
    game->bell_ring.radius = 60.0f;
    wind_calm(&game->pass.wind, px, py - 11.0f, 2.0f);
    (void)icicles_add(&game->pass.icicles, px - 60.0f, py - 70.0f, true, 1);
    for (int i = 0; i < MAX_ICICLES; i++) {
        if (game->pass.icicles.items[i].active && game->pass.icicles.items[i].x == px - 60.0f) {
            game->pass.icicles.items[i].state = ICICLE_SHAKING;
        }
    }
    bool ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "320_pass_action");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_pass(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W * 2)) {
        return false;
    }
    const bool ok = shoot_pass_creatures(&canvas, dir) && shoot_pass_collapse(&canvas, dir);
    canvas_destroy(&canvas);
    return ok && shoot_pass_props(dir) && shoot_pass_views(dir) && shoot_pass_mine_mouth(dir) && shoot_pass_action(dir);
}

#endif /* BERNIE_PASS_SHOTS_H */
