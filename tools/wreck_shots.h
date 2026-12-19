/*
 * wreck_shots.h - The screenshots of the Icebound Wreck for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_WRECK_SHOTS_H
#define BERNIE_WRECK_SHOTS_H

#include "player/player_body.h"
#include "render/draw_barrels.h"
#include "render/draw_cannoneers.h"
#include "render/draw_deckhands.h"
#include "render/draw_bow.h"
#include "render/draw_parrots.h"
#include "render/draw_scuttlers.h"
#include "render/draw_util.h"
#include "render/draw_wreck_props.h"
#include "render/wreck_tiles.h"

static bool wreck_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "icebound-wreck"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

static void wreck_stand_at(Scene *scene, int col)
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

static void wreck_floor(SDL_Renderer *r, int sy)
{
    SDL_SetRenderDrawColor(r, 120, 150, 170, 255);
    SDL_Rect floor = { 0, sy, 480, 3 };
    SDL_RenderFillRect(r, &floor);
    SDL_SetRenderDrawColor(r, 255, 120, 160, 255);
    SDL_Rect bernie = { 4, sy - 22, 2, 22 };
    SDL_RenderFillRect(r, &bernie);
}

/* The three creatures in every pose at game scale on a plain floor, beside a 22 px bar for Bernie's height. */
static bool shoot_wreck_creatures(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W * 2)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 40, 90, 110, 255);
    SDL_RenderClear(r);
    for (int row = 0; row < 4; row++) {
        wreck_floor(r, 52 + row * 54);
    }
    for (int i = 0; i < 9; i++) {                                      /* the crab: walking phases, tucked, rattling, frozen, then a buried one heaving and climbing out */
        ScuttlerField field;
        scuttlers_clear(&field);
        (void)scuttlers_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT, (uint32_t)i);
        Scuttler *s = &field.items[0];
        s->walk_distance = (float)i * SCUTTLER_STEP_PX * 0.5f;
        s->variant = i % 2;
        if (i == 3 || i == 4) {
            s->state = SCUTTLER_TUCKED;
            s->timer = i == 3 ? 0.05f : 0.2f;
        }
        if (i == 5) {
            s->frozen = 3.0f;
        }
        if (i == 6) {
            s->state = SCUTTLER_TREMBLING;
            s->timer = SCUTTLER_TREMBLE_TIME * 0.7f;
        }
        if (i == 7 || i == 8) {
            s->state = SCUTTLER_RISING;
            s->timer = SCUTTLER_RISE_TIME * (i == 7 ? 0.45f : 0.85f);
        }
        draw_scuttler_at(r, s, 40 + i * 44, 52);
    }
    for (int i = 0; i < 6; i++) {                                      /* the parrot: perched, squawking, diving, flapping back, frozen */
        ParrotField field;
        parrots_clear(&field);
        (void)parrots_add(&field, (Vec2){ 0.0f, 0.0f }, FACING_RIGHT);
        Parrot *p = &field.items[0];
        static const ParrotState k_state[6] = { PARROT_PERCHED, PARROT_SQUAWKING, PARROT_DIVING, PARROT_DIVING, PARROT_RETURNING, PARROT_PERCHED };
        p->state = k_state[i];
        p->timer = (float)i * 0.15f;
        p->clock = (float)i * 0.3f;
        if (i == 5) {
            p->frozen = 3.0f;
        }
        draw_parrot_at(r, p, 40 + i * 44, 80 + 0);
    }
    for (int i = 0; i < 5; i++) {                                      /* the gunner: idle, fuse lit, firing recoil, staggered, frozen */
        CannoneerField field;
        cannoneers_clear(&field);
        (void)cannoneers_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT, (uint32_t)i);
        Cannoneer *c = &field.items[0];
        c->state = i == 1 ? CANNONEER_LIGHTING : (i == 3 ? CANNONEER_STAGGERED : CANNONEER_IDLE);
        c->timer = 0.3f;
        c->recoil = i == 2 ? 0.05f : 5.0f;
        c->clock = (float)i;
        if (i == 4) {
            c->frozen = 3.0f;
        }
        draw_cannoneer_at(r, c, 56 + i * 76, 214 - 0);
    }
    Cannonball ball = { .active = true };
    draw_cannonball_at(r, &ball, 400, 190);
    ball.splash = 0.15f;
    draw_cannonball_at(r, &ball, 430, 190);
    const bool ok = save_canvas(&canvas, dir, "330_wreck_creatures");
    canvas_destroy(&canvas);
    return ok;
}

/* Every prop and the deckhands, at game scale. */
static bool shoot_wreck_props(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W * 2)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 40, 90, 110, 255);
    SDL_RenderClear(r);
    for (int row = 0; row < 3; row++) {
        wreck_floor(r, 60 + row * 70);
    }
    for (int k = 0; k < WPROP_KIND_COUNT; k++) {
        WreckProp prop = { .active = true, .kind = (WreckPropKind)k, .variant = k % 2 };
        draw_wreck_prop_at(r, &canvas.sheet, &prop, 30 + (k % 7) * 62, 100 + (k / 7) * 70, 0.5f);
    }
    for (int v = 0; v < 4; v++) {
        Villager hand = { .active = true, .state = v < 2 ? VILLAGER_ICED : (v == 2 ? VILLAGER_CRACKING : VILLAGER_FREE), .variant = v, .timer = 0.2f };
        draw_deckhand_at(r, &hand, 40 + v * 50, 200, 0.4f);
    }
    const bool ok = save_canvas(&canvas, dir, "331_wreck_props");
    canvas_destroy(&canvas);
    return ok;
}

/* The ship in its parts and its ending, at the screen's width. */
static bool shoot_wreck_views(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!wreck_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    const WreckLayout *lay = &scene.game.wreck.layout;
    const struct { int col; const char *name; } k_views[] = {
        { 3, "340_wreck_bay" }, { 0, "341_wreck_gangway" }, { 0, "342_wreck_deck" }, { 0, "343_wreck_wheel" },
        { 0, "344_wreck_rigging" }, { 0, "345_wreck_hold" }, { 0, "346_wreck_stern" }, { 0, "347_wreck_exit" },
    };
    const int cols[] = { 3, lay->gangway_first - 6, lay->deck_first + 20, lay->wheel_col - 4, lay->wheel_col + 40,
                         lay->hold_first + 4, lay->stern_first + 20, scene.game.goal_col - 9 };
    bool ok = true;
    for (int i = 0; i < 8; i++) {
        wreck_stand_at(&scene, cols[i]);
        scene_ticks(&scene, 0, 40);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_views[i].name);
    }
    /* The way off: past the pole they hop on the sledge, and it runs off to the right into Glacier Slide (the user, 2026-12-19). */
    wreck_stand_at(&scene, scene.game.goal_col - 1);
    scene.game.claire.present = true;
    scene_ticks(&scene, BUTTON_RIGHT, 40);
    scene_ticks(&scene, 0, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "362_wreck_ride_hop");
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "363_wreck_ride_aboard");
    scene_ticks(&scene, 0, 40);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "364_wreck_ride_off");
    /* The Ghost Bow in his hand, and the arrow it looses a moment later. */
    wreck_stand_at(&scene, lay->wheel_col + 4);
    scene.game.player.has_lantern = true;
    scene.game.player.lantern_is_bow = true;
    scene_ticks(&scene, 0, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "348_wreck_bow_held");
    scene_ticks(&scene, BUTTON_FIRE, 1);
    scene_ticks(&scene, 0, 14);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "349_wreck_bow_arrow");
    /* A hoist with him on it, a boom, and the stalactites under the yardarms (none of them was painted: he floated). */
    const MoverField *movers = &scene.game.workshop.movers;
    const struct { MoverKind kind; const char *name; } k_riders[2] = { { MOVER_LIFT, "350_wreck_hoist" }, { MOVER_CATWALK, "351_wreck_boom" } };
    for (int r = 0; r < 2; r++) {
        for (int i = 0; i < MAX_MOVERS; i++) {
            if (movers->items[i].active && movers->items[i].kind == k_riders[r].kind) {
                const Mover *m = &movers->items[i];
                wreck_stand_at(&scene, (int)(m->pos.x / (float)TILE_SIZE) + 1);
                scene_ticks(&scene, 0, 30);
                const Mover *live = &scene.game.workshop.movers.items[i];
                game_place_player(&scene.game, (Vec2){ live->pos.x + live->width / 2.0f, live->pos.y - 22.0f }, FACING_RIGHT);
                scene_ticks(&scene, 0, 12);
                ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_riders[r].name);
                break;
            }
        }
    }
    /* A hoist at the bottom of its travel: its crate rests ON the floor (the user, 2026-12-19: it went into the ground). */
    for (int i = 0; i < MAX_MOVERS; i++) {
        Mover *m = &scene.game.workshop.movers.items[i];
        if (m->active && m->kind == MOVER_LIFT) {
            wreck_stand_at(&scene, (int)(m->from.x / (float)TILE_SIZE) - 3);
            scene_ticks(&scene, 0, 10);
            m->pos = m->from;
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "359_wreck_hoist_at_rest");
            break;
        }
    }
    /* A stalactite that lets go and blows up in pieces: the moment after it hits the deck, and a little later when the splinters are falling. */
    IcicleField *icicles = &scene.game.wreck.icicles;
    for (int i = 0; i < MAX_ICICLES; i++) {
        if (icicles->items[i].active) {
            icicles->items[i].drops = true;
            wreck_stand_at(&scene, (int)(icicles->items[i].x / (float)TILE_SIZE) - 1);
            for (int tick = 0; tick < 240 && !(icicles->items[i].events & ICICLE_EVENT_SHATTER); tick++) {
                scene_ticks(&scene, 0, 1);
            }
            scene_ticks(&scene, 0, 3);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "352_wreck_icicle_burst_a");
            scene_ticks(&scene, 0, 9);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "352_wreck_icicle_burst_b");
            break;
        }
    }
    /* Crates stacked two high on the bay's ice (once the ice and the deep ice under them drew as dark deck and hull). */
    wreck_stand_at(&scene, 54);
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "353_wreck_crates_on_the_bay");
    /* Blocks hung a tile up over the deck: the deck under them is the same snowy planks as beside them (it once drew as bare dark hull). */
    const TileMap *map = &scene.game.map;
    for (int col = scene.game.wreck.layout.deck_first; col < scene.game.wreck.layout.hold_first; col++) {
        int row = 0;
        while (row < map->rows && tilemap_get(map, col, row) != TILE_GROUND && tilemap_get(map, col, row) != TILE_ICE) {
            row++;
        }
        if (row > 3 && row < map->rows && tilemap_get(map, col, row) == TILE_GROUND && tilemap_get(map, col, row - 1) == TILE_EMPTY && tilemap_get(map, col, row - 2) == TILE_BRICK) {
            wreck_stand_at(&scene, col - 4);
            scene_ticks(&scene, 0, 30);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "354_wreck_crates_hung_over_the_deck");
            break;
        }
    }
    /* Crates over the bay's ice, before and after he breaks them: the ground under them is the same ground (the user, 2026-12-19: "uniformity is key"). */
    for (int col = 0; col < scene.game.map.cols; col++) {
        if (tilemap_get(&scene.game.map, col, SCREEN_H / TILE_SIZE - 3) == TILE_BRICK && !wreck_column_is_ship(&scene.game.map, col)) {
            wreck_stand_at(&scene, col - 4);
            scene_ticks(&scene, 0, 10);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "360_wreck_bay_crates");
            for (int c = 0; c < scene.game.map.cols; c++) {
                for (int r = 0; r < scene.game.map.rows; r++) {
                    const TileType type = tilemap_get(&scene.game.map, c, r);
                    if (type == TILE_BRICK || type == TILE_PRESENT) {
                        tilemap_set(&scene.game.map, c, r, TILE_EMPTY);
                    }
                }
            }
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "361_wreck_bay_crates_broken");
            break;
        }
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_wreck(const char *dir)
{
    return shoot_wreck_creatures(dir) && shoot_wreck_props(dir) && shoot_wreck_views(dir);
}

#endif /* BERNIE_WRECK_SHOTS_H */
