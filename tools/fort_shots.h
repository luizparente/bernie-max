/*
 * fort_shots.h - The screenshots of the Snow Fort for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_FORT_SHOTS_H
#define BERNIE_FORT_SHOTS_H

#include "render/draw_ice_knights.h"
#include "render/draw_kite_scouts.h"
#include "render/draw_snowlings.h"

static bool fort_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "snow-fort"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

/* Stands him on the floor at `col`, `ticks` ticks (so what is there runs a moment before the shot). */
static void fort_stand_at(Scene *scene, int col, int ticks)
{
    Game *game = &scene->game;
    float y = (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE);
    for (int row = 0; row < game->map.rows; row++) {
        if (tilemap_is_solid(&game->map, col, row) && tilemap_get(&game->map, col, row) != TILE_BRICK) {
            y = (float)(row * TILE_SIZE);
            break;
        }
    }
    game_place_player(game, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, y }, FACING_RIGHT);
    if (game->claire.present) {
        game_bring_claire(game);
    }
    scene_ticks(scene, 0, ticks);
}

/* The level in its parts: the start, the ramparts, the courtyard, the maze's stair and inside, a hatch, the battlements, the keep and the pole. */
static bool shoot_fort_views(const char *dir)
{
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, MIN_SCREEN_W) || !fort_scene(&scene, MIN_SCREEN_W, SHOT_SEED)) {
        return false;
    }
    const FortLayout *lay = &scene.game.fort.layout;
    const struct { const char *name; int col; } views[] = {
        { "400_fort_start", 3 },
        { "401_fort_ramparts", 60 },
        { "402_fort_courtyard", lay->courtyard_first + 30 },
        { "403_fort_maze_stair", lay->stair_first - 4 },
        { "404_fort_maze_inside", lay->maze_first + 10 },
        { "405_fort_maze_hatch", lay->span_first[0] + lay->span_cols[0] - 8 },
        { "406_fort_battlement", lay->battlement_first + 20 },
        { "407_fort_keep_ward", lay->keep_first + 14 },
        { "408_fort_keep_roof", lay->exit_first - 20 },
        { "409_fort_pole", scene.game.goal_col - 18 },
    };
    bool ok = true;
    for (int i = 0; i < (int)(sizeof views / sizeof views[0]); i++) {
        fort_stand_at(&scene, views[i].col, 20);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, views[i].name);
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

static void fort_floor(SDL_Renderer *r, int sy)
{
    SDL_SetRenderDrawColor(r, 120, 130, 170, 255);
    SDL_Rect floor = { 0, sy, 480, 3 };
    SDL_RenderFillRect(r, &floor);
    SDL_SetRenderDrawColor(r, 255, 120, 160, 255);
    SDL_Rect bernie = { 4, sy - 22, 2, 22 };                          /* a bar as tall as Bernie */
    SDL_RenderFillRect(r, &bernie);
}

/* The three creatures in every pose at game scale on a plain floor, beside a 22 px bar for Bernie's height. */
static bool shoot_fort_creatures(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W * 2)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 52, 44, 96, 255);
    SDL_RenderClear(r);
    for (int row = 0; row < 4; row++) {
        fort_floor(r, 40 + row * 56);
    }
    for (int i = 0; i < 9; i++) {                                      /* the snowling: two steps, three scarves, the windup, the thrust, the rattle, frozen */
        SnowlingField field;
        snowlings_clear(&field);
        (void)snowlings_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT, (uint32_t)i);
        Snowling *s = &field.items[0];
        s->variant = i % 3;
        s->walk_distance = (float)i * SNOWLING_STEP_PX * 0.5f;
        if (i == 5) {
            s->state = SNOWLING_WINDUP;
            s->timer = SNOWLING_JAB_WINDUP * 0.9f;
        }
        if (i == 6) {
            s->state = SNOWLING_THRUST;
            s->timer = SNOWLING_JAB_THRUST;
        }
        if (i == 7) {
            s->state = SNOWLING_PAUSED;
            s->timer = 0.1f;
        }
        if (i == 8) {
            s->frozen = 3.0f;
        }
        draw_snowling_at(r, s, 36 + i * 48, 40);
    }
    for (int i = 0; i < 8; i++) {                                      /* the scout: the sweep both ways, a rock (three tilts), the pouch out, a patchwork each, frozen */
        KiteScoutField field;
        kite_scouts_clear(&field);
        (void)kite_scouts_add(&field, 0.0f, 100.0f, (uint32_t)i);
        KiteScout *k = &field.items[0];
        k->variant = i % 3;
        k->phase = (float)i * 0.9f;
        k->facing = i % 2 == 0 ? 1 : -1;
        if (i >= 2 && i <= 4) {
            k->state = KITE_ROCKING;
            k->timer = KITE_ROCK_TIME * (0.15f + 0.3f * (float)(i - 2));
        }
        if (i == 7) {
            k->frozen = 3.0f;
        }
        draw_kite_scout_at(r, k, 40 + i * 54, 96);
    }
    KiteBomb bomb = { .active = true };
    draw_kite_bomb_at(r, &bomb, 440, 80);
    bomb.burst = true;
    bomb.timer = 0.1f;
    draw_kite_bomb_at(r, &bomb, 450, 80);
    bomb.timer = 0.3f;
    draw_kite_bomb_at(r, &bomb, 470, 80);
    for (int i = 0; i < 8; i++) {                                      /* the knight: guard, the windup, the charge, panting, reeling, cracked, frozen */
        IceKnightField field;
        ice_knights_clear(&field);
        (void)ice_knights_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT);
        IceKnight *k = &field.items[0];
        k->walk_distance = (float)i * 7.0f;
        if (i == 2) {
            k->state = KNIGHT_WINDUP;
            k->timer = KNIGHT_WINDUP_TIME * 0.6f;
        }
        if (i == 3 || i == 4) {
            k->state = KNIGHT_CHARGE;
            k->timer = 0.5f;
        }
        if (i == 5) {
            k->state = KNIGHT_RECOVER;
            k->timer = 0.1f;
        }
        if (i == 6) {
            k->hits_left = KNIGHT_HITS - 1;
            k->state = KNIGHT_STAGGERED;
            k->timer = 0.1f;
        }
        if (i == 7) {
            k->hits_left = KNIGHT_HITS - 1;
            k->frozen = 3.0f;
        }
        draw_ice_knight_at(r, k, 50 + i * 58, 208);
    }
    const bool ok = save_canvas(&canvas, dir, "410_fort_creatures");
    canvas_destroy(&canvas);
    return ok;
}

/* The machines in place: a moat's drawbridge raised and lowered, a portcullis up and shut, a catapult winding and flinging, a sliding block, the pups' cells. Looks for a seed that has each. */
static bool shoot_fort_machines(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W)) {
        return false;
    }
    bool ok = true;
    bool done[6] = { false };
    for (uint32_t seed = 1; seed <= 16 && ok; seed++) {
        Scene scene;
        if (!fort_scene(&scene, MIN_SCREEN_W, seed)) {
            ok = false;
            break;
        }
        Game *game = &scene.game;
        Fort *fort = &game->fort;
        for (int i = 0; i < MAX_DRAWBRIDGES && !done[0] && ok; i++) {
            const Drawbridge *b = &fort->bridges.items[i];
            if (!b->active) {
                continue;
            }
            fort_stand_at(&scene, b->first_col - 2, 10);
            ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "411_fort_bridge_raised");
            fort->bridges.items[i].state = BRIDGE_LOWERING;
            fort->bridges.items[i].timer = FORT_BRIDGE_LOWER_TIME * 0.5f;
            fort_stand_at(&scene, b->first_col - 2, 1);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "412_fort_bridge_lowering");
            scene_ticks(&scene, 0, 40);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "413_fort_bridge_down");
            done[0] = true;
        }
        for (int i = 0; i < MAX_PORTCULLISES && !done[1] && ok; i++) {
            const Portcullis *g = &fort->gates.items[i];
            if (!g->active) {
                continue;
            }
            fort_stand_at(&scene, g->col - 4, 10);
            ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "414_fort_portcullis_up");
            scene_ticks(&scene, 0, (int)((PORTCULLIS_OPEN_TIME + PORTCULLIS_WARN_TIME + 0.4f) * 60.0f));
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "415_fort_portcullis_shut");
            {
                Portcullis *gate = &fort->gates.items[i];
                for (int t = 0; t < 600 && gate->state == PORTCULLIS_SHUT; t++) {
                    scene_ticks(&scene, 0, 1);
                }
                scene_ticks(&scene, 0, 8);                                                /* it is on its way up into the roof, not gone */
                ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "434_fort_portcullis_rising");
            }
            done[1] = true;
        }
        for (int i = 0; i < MAX_CATAPULTS && !done[2] && ok; i++) {
            const Catapult *c = &fort->catapults.items[i];
            if (!c->active) {
                continue;
            }
            fort_stand_at(&scene, (int)(c->x / (float)TILE_SIZE) - 6, 4);
            scene_ticks(&scene, 0, (int)(CATAPULT_GAP_MIN_S * 60.0f) + 40);
            ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "416_fort_catapult_winding");
            {                                                                         /* the ball in the air (a bigger snowball with its glow and trail), then breaking up on the floor */
                Catapult *cat = &fort->catapults.items[i];
                cat->state = CATAPULT_FLINGING;
                cat->ball_flying = true;
                cat->timer = CATAPULT_FLIGHT_TIME * 0.45f;
                const float floor_y = game->player.body.pos.y + game->player.body.size.y;
                cat->target_x = cat->x - 120.0f;
                cat->target_y = floor_y;
                scene_ticks(&scene, 0, 1);
                cat->ball_flying = true;
                cat->ball = (Vec2){ cat->x - 52.0f, floor_y - 84.0f };                  /* in clear air over the courtyard, whatever the arc says */
                ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "417_fort_catapult_flung");
                cat->ball = (Vec2){ cat->x - 52.0f, floor_y - 8.0f };
                catapult_ball_burst(cat, false);
                scene_ticks(&scene, 0, 5);
                ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "435_fort_catapult_burst");
            }
            done[2] = true;
        }
        for (int i = 0; i < MAX_MOVERS && !done[3] && ok; i++) {
            const Mover *m = &game->workshop.movers.items[i];
            if (!m->active) {
                continue;
            }
            fort_stand_at(&scene, (int)(m->from.x / (float)TILE_SIZE) - 3, 1);
            scene_ticks(&scene, 0, 40 + 40 * (int)(m->from.x) % 90);
            ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "418_fort_slider");
            done[3] = true;
        }
        for (int i = 0; i < MAX_VILLAGERS && !done[4] && ok; i++) {
            const Villager *v = &game->villagers.items[i];
            if (!v->active) {
                continue;
            }
            fort_stand_at(&scene, (int)(v->feet.x / (float)TILE_SIZE) - 4, 10);
            ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "419_fort_pup_cells");
            game->villagers.items[i].state = VILLAGER_FREE;
            game->villagers.items[i].timer = 0.0f;
            scene_ticks(&scene, 0, 30);
            ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "420_fort_pup_free");
            done[4] = true;
        }
        if (ok && !done[5]) {                                                               /* a crumbling ledge, stepped on: cracks stay inside it */
            for (int k = 0; k < game->thin_ice.count && !done[5]; k++) {
                ThinPatch *patch = &game->thin_ice.items[k];
                int row = 0;
                while (row < game->map.rows - 1 && tilemap_get(&game->map, patch->col, row) != TILE_THIN_ICE) {
                    row++;
                }
                if (tilemap_is_solid(&game->map, patch->col, row + 1) || patch->col < 12) {
                    continue;
                }
                fort_stand_at(&scene, patch->col - 3, 1);
                patch->origin_col = patch->col;
                patch->clock = patch->seconds * 0.7f;
                ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "436_fort_crumbling_ledge");
                done[5] = true;
            }
        }
        game_free(&scene.game);
    }
    canvas_destroy(&canvas);
    return ok && done[0] && done[1] && done[2] && done[3] && done[4] && done[5];
}

/* The scenery and the pockets: the courtyard's dummies and racks, the KEEP OUT sign, a torch, the heraldry, the dungeon's tally marks and footprints, and a coin pocket behind its cracked wall. */
static bool shoot_fort_scenery(const char *dir)
{
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, MIN_SCREEN_W) || !fort_scene(&scene, MIN_SCREEN_W, SHOT_SEED)) {
        return false;
    }
    const struct { FortPropKind kind; const char *name; int dx; } wanted[] = {
        { FORT_PROP_DUMMY, "421_fort_courtyard_dummy", -6 },
        { FORT_PROP_RACK, "422_fort_weapon_rack", -6 },
        { FORT_PROP_KEEP_OUT, "423_fort_keep_out", -6 },
        { FORT_PROP_TORCH, "424_fort_torch", -6 },
        { FORT_PROP_STANDARD, "425_fort_standard", -6 },
        { FORT_PROP_SNOWBALLS, "427_fort_snowballs", -6 },
        { FORT_PROP_SLED, "428_fort_sled", -6 },
    };
    bool ok = true;
    for (int w = 0; w < (int)(sizeof wanted / sizeof wanted[0]) && ok; w++) {
        game_free(&scene.game);                                              /* (a fresh level each: an earlier shot may have left him mid-fall, and the respawn digit shows) */
        ok = fort_scene(&scene, MIN_SCREEN_W, SHOT_SEED);
        const FortPropField *props = &scene.game.fort.props;
        bool done = false;
        for (int i = 0; ok && i < props->count && !done; i++) {
            if (props->items[i].kind != wanted[w].kind) {
                continue;
            }
            const int col = (int)(props->items[i].x / (float)TILE_SIZE);
            const int row = (int)(props->items[i].y / (float)TILE_SIZE);
            const int offsets[] = { wanted[w].dx, 6, -9, 9 };
            for (int o = 0; o < 4 && !done; o++) {                           /* a place beside it with floor at its height, never over a moat */
                if (tilemap_is_solid(&scene.game.map, col + offsets[o], row) && !tilemap_is_solid(&scene.game.map, col + offsets[o], row - 1)) {
                    fort_stand_at(&scene, col + offsets[o], 20);
                    ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, wanted[w].name);
                    done = true;
                }
            }
        }
        ok = ok && done;
    }
    game_free(&scene.game);                                                  /* (a fresh level: an earlier shot may have left him mid-fall) */
    ok = ok && fort_scene(&scene, MIN_SCREEN_W, SHOT_SEED);
    const FortPropField *props = &scene.game.fort.props;
    const FortLayout *lay = &scene.game.fort.layout;
    for (int i = 0; i < props->count && ok; i++) {                           /* the dungeon: he drops through the first hatch */
        if (props->items[i].kind == FORT_PROP_TALLY) {
            game_place_player(&scene.game, (Vec2){ props->items[i].x - 20.0f, props->items[i].y }, FACING_RIGHT);
            scene_ticks(&scene, 0, 20);
            ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "429_fort_dungeon");
            break;
        }
    }
    game_free(&scene.game);
    ok = ok && fort_scene(&scene, MIN_SCREEN_W, SHOT_SEED);
    bool found = false;
    for (int col = lay->shield_col; ok && !found && col < lay->exit_first; col++) {       /* the first cracked wall of the real level */
        for (int row = 0; row < scene.game.map.rows && !found; row++) {
            if (tilemap_get(&scene.game.map, col, row) == TILE_CRACKED) {
                fort_stand_at(&scene, col - 6, 20);
                ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "430_fort_coin_pocket");
                found = true;
            }
        }
    }
    game_free(&scene.game);
    ok = ok && fort_scene(&scene, MIN_SCREEN_W, SHOT_SEED);                  /* the Holly Shield on his arm: carried, raised, dashing (half of it over his body) */
    if (ok) {
        fort_stand_at(&scene, lay->shield_col + 8, 20);
        scene.game.player.has_lantern = true;
        scene.game.player.lantern_is_shield = true;
        scene.game.player.facing = FACING_RIGHT;
        scene_ticks(&scene, 0, 6);
        ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "431_fort_shield_carried");
        scene_ticks(&scene, BUTTON_FIRE | BUTTON_SNOW, 8);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "432_fort_shield_raised");
        scene_ticks(&scene, BUTTON_FIRE | BUTTON_SNOW | BUTTON_RIGHT, 6);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "433_fort_shield_dash");
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok && found;
}

/* The way on: the gatehouse of the fort at the very end of Reindeer Stables, past the pole, at the screen's width. */
static bool shoot_fort_gate_peek(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!stables_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    stables_stand_at(&scene, scene.game.goal_col - 9);
    const bool ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "437_fort_gate_peek_from_the_stables");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The way on: a glimpse of Arctic Falls on the keep's roof past the fort's pole, at the screen's width. */
static bool shoot_falls_peek(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!fort_scene(&scene, view.width, SHOT_SEED)) {
        canvas_destroy(&canvas);
        return false;
    }
    fort_stand_at(&scene, scene.game.goal_col - 9, 20);
    const bool ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "438_falls_peek_from_the_fort");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_fort(const char *dir)
{
    return shoot_fort_gate_peek(dir) && shoot_falls_peek(dir) && shoot_fort_views(dir) && shoot_fort_creatures(dir) && shoot_fort_machines(dir) && shoot_fort_scenery(dir);
}

#endif /* BERNIE_FORT_SHOTS_H */
