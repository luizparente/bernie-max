/*
 * workshop_shots.h - The screenshots of the Elf Workshop for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_WORKSHOP_SHOTS_H
#define BERNIE_WORKSHOP_SHOTS_H

#include "render/draw_chuggers.h"
#include "render/draw_elves.h"
#include "render/draw_jumpers.h"
#include "render/draw_trundlers.h"
#include "render/draw_util.h"
#include "render/sprite_claire.h"
#include "world/game_claire.h"
#include "world/game_meeting.h"
#include "world/game_warps.h"

/* The workshop stage on a game. */
static bool workshop_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "elf-workshop"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

/* Puts Bernie (and the camera) at world column `col`, standing on whatever floor is there. */
static void workshop_stand_at(Scene *scene, int col)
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
        game_bring_claire(game);                /* (as a door does: she stands beside him) */
    }
    scene_ticks(scene, 0, 4);
}

/* Draws Bernie's height as a bar at `sx` to judge the size of a creature by. */
static void bar_for_scale(SDL_Renderer *r, int sx, int sy)
{
    SDL_SetRenderDrawColor(r, 255, 120, 160, 255);
    SDL_Rect bernie = { sx, sy - 22, 2, 22 };
    SDL_RenderFillRect(r, &bernie);
}

static void sheet_floor(SDL_Renderer *r, int sy)
{
    SDL_SetRenderDrawColor(r, 92, 62, 70, 255);
    SDL_Rect floor = { 0, sy, 480, 3 };
    SDL_RenderFillRect(r, &floor);
}

/* The toy soldiers, the jack-in-the-boxes and the locomotives in every state, side by side on a plain floor at game scale (a 22 px bar is Bernie's height). */
static bool shoot_workshop_creatures(Canvas *canvas, const char *dir)
{
    SDL_Renderer *r = canvas->renderer;
    SDL_SetRenderDrawColor(r, 44, 30, 56, 255);
    SDL_RenderClear(r);
    /* Row 1: the soldiers: marching (both feet, both coats), tipping over, on their back, flung, frozen. */
    static const struct { TrundlerState state; int coat; float walk; float timer; float frozen; int facing; } k_t[] = {
        { TRUNDLER_WALKING, 0, 0.0f, 0.0f, 0.0f, 1 }, { TRUNDLER_WALKING, 0, 3.5f, 0.0f, 0.0f, 1 }, { TRUNDLER_WALKING, 1, 7.0f, 0.0f, 0.0f, 1 },
        { TRUNDLER_WALKING, 1, 10.5f, 0.0f, 0.0f, -1 }, { TRUNDLER_FLUNG, 0, 0.0f, 0.1f, 0.0f, 1 }, { TRUNDLER_FLUNG, 1, 0.0f, 0.4f, 0.0f, 1 },
        { TRUNDLER_FLUNG, 0, 0.0f, 0.2f, 0.0f, 1 }, { TRUNDLER_WALKING, 0, 0.0f, 0.0f, FREEZE_SECONDS, 1 } };
    sheet_floor(r, 52);
    bar_for_scale(r, 4, 52);
    for (int i = 0; i < (int)(sizeof k_t / sizeof k_t[0]); i++) {
        TrundlerField field;
        trundlers_clear(&field);
        (void)trundlers_add(&field, (Vec2){ 0.0f, 100.0f }, k_t[i].facing > 0 ? FACING_RIGHT : FACING_LEFT, 5u + (uint32_t)i);
        Trundler *t = &field.items[0];
        t->coat = k_t[i].coat;
        t->state = k_t[i].state;
        t->walk_distance = k_t[i].walk;
        t->timer = k_t[i].timer;
        t->frozen = k_t[i].frozen;
        draw_trundler_at(r, t, 40 + i * 52, 52);
    }
    /* Row 2: the locomotives: idle, whistling, charging (two wheel phases), stunned, tipping, down, frozen. */
    static const struct { ChuggerState state; float timer; float travelled; float frozen; int facing; } k_c[] = {
        { CHUGGER_IDLE, 0.0f, 0.0f, 0.0f, 1 }, { CHUGGER_WHISTLING, 0.3f, 0.0f, 0.0f, 1 }, { CHUGGER_CHARGING, 0.2f, 12.0f, 0.0f, 1 },
        { CHUGGER_CHARGING, 0.4f, 31.0f, 0.0f, -1 }, { CHUGGER_STUNNED, 0.4f, 0.0f, 0.0f, 1 }, { CHUGGER_DOWN, 0.3f, 0.0f, 0.0f, 1 },
        { CHUGGER_DOWN, 0.8f, 0.0f, 0.0f, 1 }, { CHUGGER_IDLE, 0.0f, 0.0f, FREEZE_SECONDS, 1 } };
    sheet_floor(r, 126);
    bar_for_scale(r, 4, 126);
    for (int i = 0; i < (int)(sizeof k_c / sizeof k_c[0]); i++) {
        ChuggerField field;
        chuggers_clear(&field);
        (void)chuggers_add(&field, 0.0f, 100.0f, k_c[i].facing > 0 ? FACING_RIGHT : FACING_LEFT, 9u + (uint32_t)i);
        Chugger *c = &field.items[0];
        c->state = k_c[i].state;
        c->timer = k_c[i].timer;
        c->travelled = k_c[i].travelled;
        c->frozen = k_c[i].frozen;
        draw_chugger_at(r, c, 46 + i * 56, 126);
    }
    /* Row 3: the jack-in-the-boxes: shut, rattling, rising (three heights), held, knocked, frozen, one of each colour. */
    static const struct { JumperState state; float timer; float frozen; } k_j[] = {
        { JUMPER_RESTING, 0.0f, 0.0f }, { JUMPER_RATTLING, 0.2f, 0.0f }, { JUMPER_RISING, 0.07f, 0.0f }, { JUMPER_RISING, 0.15f, 0.0f },
        { JUMPER_HOLDING, 0.2f, 0.0f }, { JUMPER_FALLING, 0.2f, 0.0f }, { JUMPER_KNOCKED, 0.3f, 0.0f }, { JUMPER_HOLDING, 0.2f, FREEZE_SECONDS } };
    sheet_floor(r, 212);
    bar_for_scale(r, 4, 212);
    for (int i = 0; i < (int)(sizeof k_j / sizeof k_j[0]); i++) {
        JumperField field;
        jumpers_clear(&field);
        (void)jumpers_add(&field, (Vec2){ 0.0f, 100.0f }, 3u + (uint32_t)i);
        Jumper *j = &field.items[0];
        j->colour = i % JUMPER_COLOURS;
        j->state = k_j[i].state;
        j->timer = k_j[i].timer;
        j->frozen = k_j[i].frozen;
        draw_jumper_at(r, j, 40 + i * 56, 212);
    }
    return save_canvas(canvas, dir, "186_workshop_creatures");
}

/* The caged elves, cracking, and free (hopping), side by side at game scale. */
static bool shoot_workshop_elves(Canvas *canvas, const char *dir)
{
    SDL_Renderer *r = canvas->renderer;
    SDL_SetRenderDrawColor(r, 44, 30, 56, 255);
    SDL_RenderClear(r);
    sheet_floor(r, 60);
    bar_for_scale(r, 4, 60);
    static const struct { VillagerState state; float timer; int variant; } k_e[] = {
        { VILLAGER_ICED, 0.0f, 0 }, { VILLAGER_ICED, 0.0f, 1 }, { VILLAGER_CRACKING, 0.15f, 2 }, { VILLAGER_CRACKING, 0.4f, 3 },
        { VILLAGER_CRACKING, 0.6f, 0 }, { VILLAGER_FREE, 5.0f, 1 }, { VILLAGER_FREE, 0.1f, 2 }, { VILLAGER_FREE, 0.2f, 3 } };
    for (int i = 0; i < (int)(sizeof k_e / sizeof k_e[0]); i++) {
        Villager e = { .active = true, .state = k_e[i].state, .feet = { 0.0f, 0.0f }, .variant = k_e[i].variant, .timer = k_e[i].timer };
        draw_elf_at(r, &e, 40 + i * 52, 60, 0.3f + (float)i * 0.01f);
    }
    return save_canvas(canvas, dir, "187_workshop_elves");
}

/* The machinery of the second round: the toy-chute warps, a wall gear, the tinsel, a gear platform, the hidden loft shut and open, and the machinery winding down. */
static bool shoot_workshop_machinery(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    bool ok = false;
    for (uint32_t seed = 21u; seed < 80u && !ok; seed++) {                           /* a seed that has all of them */
        if (!workshop_scene(&scene, view.width, seed)) {
            break;
        }
        const Workshop *w = &scene.game.workshop;
        int gear = -1;
        for (int i = 0; i < MAX_MOVERS; i++) {
            gear = w->movers.items[i].active && w->movers.items[i].kind == MOVER_GEAR && gear < 0 ? i : gear;
        }
        ok = warps_count(&w->warps) > 1 && cogs_count(&w->cogs) > 0 && tinsels_count(&w->tinsels) > 0 && gear >= 0;
        if (!ok) {
            game_free(&scene.game);
        }
    }
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    const Workshop *w = &game->workshop;
    int warp = -1;
    for (int i = 0; i < MAX_WARPS; i++) {
        warp = w->warps.items[i].active && !w->warps.items[i].secret && warp < 0 ? i : warp;
    }
    workshop_stand_at(&scene, (int)(w->warps.items[warp].in.x / (float)TILE_SIZE) - 6);
    scene_ticks(&scene, 0, 20);
    ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "193_workshop_warp_in");
    workshop_stand_at(&scene, (int)(w->warps.items[warp].in.x / (float)TILE_SIZE) - 1);
    game->player.ducking = true;
    game->player.body.pos.x = w->warps.items[warp].in.x - game->player.body.size.x / 2.0f;
    scene_ticks(&scene, BUTTON_DOWN, 3);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "194_workshop_warp_dropping");
    game_warp_arrive(game);
    scene_ticks(&scene, 0, 12);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "195_workshop_warp_out");
    for (int i = 0; i < MAX_COGS; i++) {
        if (w->cogs.items[i].active) {
            workshop_stand_at(&scene, (int)(w->cogs.items[i].centre.x / (float)TILE_SIZE) - 4);
            scene_ticks(&scene, 0, 17);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "196_workshop_wall_cog");
            break;
        }
    }
    for (int i = 0; i < MAX_TINSELS; i++) {
        if (w->tinsels.items[i].active) {
            workshop_stand_at(&scene, w->tinsels.items[i].first_col - 2);
            scene_ticks(&scene, BUTTON_RIGHT, 40);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "197_workshop_tinsel");
            break;
        }
    }
    for (int i = 0; i < MAX_MOVERS; i++) {
        if (w->movers.items[i].active && w->movers.items[i].kind == MOVER_GEAR) {
            workshop_stand_at(&scene, (int)(w->movers.items[i].from.x / (float)TILE_SIZE) - 5);
            scene_ticks(&scene, 0, 60);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "198_workshop_gear_platform");
            break;
        }
    }
    workshop_stand_at(&scene, w->attic.hatch_col - 6);
    scene_ticks(&scene, 0, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "199_workshop_attic_shut");
    scene_ticks(&scene, 0, 1);
    game->workshop.attic.state = ATTIC_OPENING;
    game->workshop.attic.timer = ATTIC_OPEN_TIME / 2.0f;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "200_workshop_attic_opening");
    attic_update(&game->workshop.attic, &game->map, true);
    for (int i = 0; i < 80; i++) {
        attic_update(&game->workshop.attic, &game->map, true);
    }
    scene_ticks(&scene, 0, 6);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "201_workshop_attic_open");
    workshop_stand_at(&scene, w->attic.hatch_col + 8);
    scene_ticks(&scene, 0, 10);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "202_workshop_loft_inside");
    workshop_stand_at(&scene, game->goal_col - 14);
    game->clear_ticks = 40;
    scene_ticks(&scene, 0, 1);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "203_workshop_winding_down");
    canvas_destroy(&canvas);
    return ok;
}

/* The older machines in the states the plain views never show: a valve being turned (a wheel and a lever), a vent under its red cap, toys rolling and popped, a piston, a charging locomotive. */
static bool shoot_workshop_parts(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!workshop_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    Workshop *w = &game->workshop;
    bool ok = true;
    for (int i = 0; i < MAX_VALVES; i++) {
        Valve *valve = &w->valves.items[i];
        if (valve->active) {
            workshop_stand_at(&scene, (int)(valve->pos.x / (float)TILE_SIZE) - 3);
            valve->spin = 0.6f;
            scene_ticks(&scene, 0, 1);
            valve->spin = 0.6f;
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "204_workshop_valve_wheel");
            valve->lever = true;
            valve->spin = 0.6f;
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "205_workshop_valve_lever");
            valve->spin = 0.0f;
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "205b_workshop_valve_lever_rest");
            break;
        }
    }
    for (int i = 0; i < MAX_STEAMS; i++) {
        Steam *steam = &w->steams.items[i];
        if (steam->active) {
            workshop_stand_at(&scene, (int)(steam->base.x / (float)TILE_SIZE) - 3);
            steam->shut = 3.0f;
            scene_ticks(&scene, 0, 1);
            steam->shut = 3.0f;
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "206_workshop_vent_capped");
            break;
        }
    }
    for (int i = 0; i < MAX_CHUTES; i++) {
        const Chute *chute = &w->rollers.chutes[i];
        if (chute->active) {
            workshop_stand_at(&scene, (int)(chute->mouth.x / (float)TILE_SIZE) - 4);
            for (uint32_t kind = 0; kind < 6u; kind++) {                      /* toys of every kind, a few ticks apart */
                (void)rollers_drop(&w->rollers, i, kind * 7u + 1u);
                scene_ticks(&scene, 0, 14);
            }
            int shown = 0;
            for (int r = 0; r < MAX_ROLLERS; r++) {
                if (w->rollers.items[r].active) {
                    w->rollers.items[r].kind = shown++ % ROLLER_KINDS;         /* a marble, a ball and a wheel for sure */
                }
            }
            w->rollers.chutes[i].timer = 0.05f;                                  /* its mouth is dark: a toy is coming out */
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "207_workshop_toys");
            for (int r = 0; r < MAX_ROLLERS; r++) {
                if (w->rollers.items[r].active) {
                    w->rollers.items[r].popped = 0.12f;
                }
            }
            w->rollers.items[MAX_ROLLERS - 1].active = true;                     /* ...and one far off the screen is not painted */
            w->rollers.items[MAX_ROLLERS - 1].body.pos.x = -600.0f;
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "207b_workshop_toys_popped");
            break;
        }
    }
    workshop_stand_at(&scene, w->layout.alley_first + 30);
    const float px = game->player.body.pos.x;
    (void)movers_add(&w->movers, MOVER_PISTON, (Vec2){ px + 40.0f, 6.0f * (float)TILE_SIZE }, (Vec2){ px + 40.0f, 8.0f * (float)TILE_SIZE }, 3.0f * (float)TILE_SIZE, 1.0f);
    scene_ticks(&scene, 0, 4);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "208_workshop_piston");
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        const Chugger *chugger = &w->chuggers.items[i];
        if (chugger->active) {
            workshop_stand_at(&scene, (int)(chugger->body.pos.x / (float)TILE_SIZE) - 6);
            scene_ticks(&scene, 0, 4);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "209_workshop_locomotive");
            break;
        }
    }
    for (int i = 0; i < MAX_STEAMS; i++) {                                         /* a burst at the middle of its climb, and a soldier flung through the air */
        Steam *steam = &w->steams.items[i];
        if (steam->active) {
            workshop_stand_at(&scene, (int)(steam->base.x / (float)TILE_SIZE) - 4);
            steam->shut = 0.0f;                                                        /* (it was capped for the shot before) */
            steam->phase = STEAM_PERIOD - STEAM_BURST_TIME * 0.5f;
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "210_workshop_steam_burst");
            steam->phase = STEAM_PERIOD - STEAM_BURST_TIME * 0.9f;
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "210b_workshop_steam_fading");
            break;
        }
    }
    workshop_stand_at(&scene, w->layout.alley_first + 24);
    trundlers_clear(&w->trundlers);
    penguins_clear(&scene.game.penguins);
    const float flung_feet_y = game->player.body.pos.y + game->player.body.size.y;
    (void)trundlers_add(&w->trundlers, (Vec2){ game->player.body.pos.x + 60.0f, flung_feet_y }, FACING_LEFT, 3u);
    (void)penguins_add(&scene.game.penguins, (Vec2){ game->player.body.pos.x + 100.0f, flung_feet_y }, 3, FACING_LEFT);
    jumpers_clear(&w->jumpers);
    chuggers_clear(&w->chuggers);
    (void)jumpers_add(&w->jumpers, (Vec2){ game->player.body.pos.x + 140.0f, flung_feet_y }, 3u);
    (void)chuggers_add(&w->chuggers, game->player.body.pos.x + 160.0f, flung_feet_y, FACING_LEFT, 3u);
    w->chuggers.items[0].hits_left = 1;
    (void)jumpers_strike(&w->jumpers, (Rect){ w->jumpers.items[0].feet.x - 6.0f, w->jumpers.items[0].feet.y - 12.0f, 12.0f, 12.0f });
    (void)chuggers_strike(&w->chuggers, chugger_rect(&w->chuggers.items[0]));
    (void)trundlers_strike(&w->trundlers, trundler_rect(&w->trundlers.items[0]), 1);
    (void)penguins_strike(&scene.game.penguins, penguin_rect(&scene.game.penguins.items[0]), 1);
    for (int step = 0; step < 6; step++) {                                          /* the soldier beside a penguin thrown the same instant, every 4 ticks */
        scene_ticks(&scene, 0, 4);
        char name[64];
        (void)snprintf(name, sizeof name, "211_workshop_soldier_flung_%d", step);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
    }
    workshop_stand_at(&scene, game->goal_col - 9);
    scene_ticks(&scene, 0, 10);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "212_workshop_pole");
    game->player.has_lantern = true;
    game->player.lantern_is_yoyo = true;
    game->lantern_item.active = false;
    for (int k = 0; k < 3; k++) {
        scene_ticks(&scene, 0, 20);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k == 0 ? "213_workshop_yoyo_idle_a" : (k == 1 ? "213b_workshop_yoyo_idle_b" : "213c_workshop_yoyo_idle_c"));
    }
    game_free(game);
    canvas_destroy(&canvas);
    return ok;
}

/* The final belt: the parade of soldiers in every coat, the train, the belt running against him; a fresh level (the scenes before clear the creatures). */
static bool shoot_workshop_final(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    if (!workshop_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    bool ok = true;
    const WorkshopLayout *lay = &scene.game.workshop.layout;
    workshop_stand_at(&scene, lay->exit_first + 12);
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "214_workshop_final_belt");
    workshop_stand_at(&scene, lay->exit_first + 28);
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "214b_workshop_final_belt_pole");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* Claire's drawn poses at game scale, each beside Bernie's own (the same PlayerFrame), 8 to a row. */
static bool shoot_claire_poses(Canvas *canvas, const char *dir)
{
    SDL_Renderer *r = canvas->renderer;
    SDL_SetRenderDrawColor(r, 44, 30, 56, 255);
    SDL_RenderClear(r);
    static const PlayerFrame k_frames[] = {
        PF_IDLE_0, PF_IDLE_1, PF_IDLE_BLINK_0, PF_IDLE_TAP, PF_WALK_0, PF_WALK_1, PF_WALK_2, PF_WALK_3,
        PF_WALK_4, PF_WALK_5, PF_WALK_6, PF_WALK_7, PF_SKID, PF_JUMP_RISE_0, PF_JUMP_APEX, PF_JUMP_FALL_1,
        PF_LAND_0, PF_LAND_1, PF_UPPERCUT, PF_DUCK, PF_DUCK_WALK_0, PF_PUNCH, PF_PUNCH_WALK_0, PF_PUNCH_AIR };
    for (int i = 0; i < (int)(sizeof k_frames / sizeof k_frames[0]); i++) {
        const int x = 8 + (i % 8) * 56;
        const int y = 8 + (i / 8) * 40 - 2;
        draw_sprite(r, &canvas->sheet, (SpriteId)(SPRITE_PLAYER_0 + k_frames[i]), x, y, false);
        draw_sprite(r, &canvas->sheet, claire_sprite_for(k_frames[i]), x + 26, y, false);
    }
    return save_canvas(canvas, dir, "230_claire_poses");
}

/* Claire in the workshop: standing beside him, walking after him, and punching a soldier. */
static bool shoot_claire(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    if (!workshop_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    bool ok = shoot_claire_poses(&canvas, dir);
    workshop_stand_at(&scene, 8);
    scene_ticks(&scene, 0, 40);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "231_claire_standing");
    scene_ticks(&scene, BUTTON_RIGHT, 22);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "232_claire_following");
    scene.game.claire.player.punch_timer = 0.05f;
    scene_ticks(&scene, 0, 2);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "233_claire_punching");
    canvas_destroy(&canvas);
    return ok;
}

/* The meeting's talk over the dock: a message half typed, whole (the blinking arrow), a long one scrolled (both arrows), and on the narrowest screen. */
static bool shoot_dialog(const char *dir)
{
    bool ok = true;
    const int widths[2] = { view_fit(1920, 1080).width, 256 };
    for (int w = 0; w < 2 && ok; w++) {
        Canvas canvas;
        Scene scene;
        if (!canvas_create(&canvas, widths[w])) {
            return false;
        }
        if (!workshop_scene(&scene, widths[w], 21u)) {
            canvas_destroy(&canvas);
            return false;
        }
        workshop_stand_at(&scene, 8);
        scene_ticks(&scene, 0, 20);
        int count = 0;
        const DialogLine *script = game_meeting_script(&count);
        const char *suffix[2] = { "", "_narrow" };
        char name[64];
        Dialog *dialog = &scene.game.dialog;
        ok = dialog_open(dialog, script, count, dialog_columns(widths[w]));
        dialog->lock = 0.0f;
        Input idle = { 0, 0, 0 };
        for (int i = 0; i < 14; i++) {
            dialog_update(dialog, &idle);
        }
        (void)snprintf(name, sizeof name, "234_dialog_typing%s", suffix[w]);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
        for (int i = 0; i < 4 * TICKS_PER_SECOND && dialog_typing(dialog); i++) {
            dialog_update(dialog, &idle);
        }
        (void)snprintf(name, sizeof name, "235_dialog_whole%s", suffix[w]);
        scene.fx.time = 0.1f;                                         /* (the arrow blinks: on) */
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
        /* Her message, the longest one, with the box scrolled to its middle. */
        dialog->page = 2;
        dialog->lock = 0.0f;
        Input next = { BUTTON_PUNCH, BUTTON_PUNCH, 0 };
        dialog->page = 1;
        dialog->columns = 16;                                         /* (a narrow column: her message runs over the box, so both arrows are drawn) */
        dialog_update(dialog, &next);
        for (int i = 0; i < 4 * TICKS_PER_SECOND && dialog_typing(dialog); i++) {
            dialog_update(dialog, &idle);
        }
        (void)snprintf(name, sizeof name, "237_dialog_end_of_long%s", suffix[w]);
        scene.fx.time = 0.9f;                                         /* (the arrow blinks: off) */
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
        scene.fx.time = 0.1f;
        Input up = { BUTTON_UP, BUTTON_UP, 0 };
        dialog_update(dialog, &up);
        (void)snprintf(name, sizeof name, "236_dialog_scrolled%s", suffix[w]);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
        canvas_destroy(&canvas);
    }
    return ok;
}

static bool shoot_workshop(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    bool ok = workshop_scene(&scene, view.width, 21u);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    const WorkshopLayout w = scene.game.workshop.layout;
    struct { const char *name; int col; } k_views[] = {
        { "180_workshop_dock", 8 },
        { "181_workshop_alley", w.alley_first + 20 },
        { "182_workshop_loft", w.loft_first + 14 },
        { "183_workshop_hall", w.hall_first + 12 },
        { "184_workshop_boiler", w.boiler_first + 10 },
        { "185_workshop_exit", w.exit_first + 8 }
    };
    for (size_t i = 0; i < sizeof k_views / sizeof k_views[0]; i++) {
        workshop_stand_at(&scene, k_views[i].col);
        scene_ticks(&scene, 0, 30);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_views[i].name);
    }
    ok = ok && shoot_workshop_creatures(&canvas, dir) && shoot_workshop_elves(&canvas, dir);
    /* The Clockwork Yo-Yo: its gift box at the end of the hall, then in his hand, thrown, and spinning. */
    workshop_stand_at(&scene, scene.game.workshop.layout.hall_last - 6);
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "188_workshop_yoyo_box");
    scene.game.player.has_lantern = true;
    scene.game.player.lantern_is_yoyo = true;
    scene.game.lantern_item.active = false;
    scene_ticks(&scene, 0, 10);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "189_workshop_yoyo_held");
    scene.game.player.yoyo_throw = true;
    scene_ticks(&scene, 0, 8);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "190_workshop_yoyo_out");
    scene_ticks(&scene, BUTTON_FIRE, 40);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "191_workshop_yoyo_spin");
    /* The way out: the last belt, the pole and the windows, with nothing else appearing once the stage is cleared. */
    workshop_stand_at(&scene, scene.game.goal_col - 6);
    scene.game.clear_ticks = 100;
    scene_ticks(&scene, 0, 2);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "192_workshop_exit");
    canvas_destroy(&canvas);
    return ok && shoot_workshop_machinery(dir) && shoot_workshop_parts(dir) && shoot_workshop_final(dir) && shoot_claire(dir) && shoot_dialog(dir);
}

#endif /* BERNIE_WORKSHOP_SHOTS_H */
