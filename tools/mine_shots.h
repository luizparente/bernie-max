/*
 * mine_shots.h - The screenshots of Abandoned Mine for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_MINE_SHOTS_H
#define BERNIE_MINE_SHOTS_H

#include "player/player_lantern.h"
#include "world/game_claire.h"
#include "world/quake.h"
#include "render/draw_golems.h"
#include "render/draw_gremlins.h"
#include "render/draw_swoopers.h"

static bool mine_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "abandoned-mine"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

/* Puts Bernie (and the camera) at world column `col`, standing on the floor that is there. */
static void mine_stand_at(Scene *scene, int col)
{
    Game *game = &scene->game;
    float y = (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE);
    for (int row = CAVE_ROOF_ROWS; row < game->map.rows; row++) {
        if (tilemap_is_solid(&game->map, col, row)) {
            y = (float)(row * TILE_SIZE) - 22.0f;
            break;
        }
    }
    game_place_player(game, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, y }, FACING_RIGHT);
    scene_ticks(scene, 0, 4);
}

/* The first column at or after `from` with level floor for 8 columns either side (a place to stand and watch: no pit, no step). */
static int mine_flat_col(const Game *game, int from)
{
    for (int col = from; col < game->map.cols - 12; col++) {
        int row = -1;
        for (int r = CAVE_ROOF_ROWS; r < game->map.rows && row < 0; r++) {
            row = tilemap_is_solid(&game->map, col, r) ? r : -1;
        }
        bool flat = row > 0;
        for (int dc = -8; dc <= 8 && flat; dc++) {
            flat = tilemap_is_solid(&game->map, col + dc, row) && !tilemap_is_solid(&game->map, col + dc, row - 1);
        }
        if (flat) {
            return col;
        }
    }
    return from;
}

/* The stage in its parts, at the screen's width. */
static bool shoot_mine_views(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!mine_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    const MineLayout *lay = &scene.game.mine.layout;
    static const char *const k_names[] = { "320_mine_start", "321_mine_tunnels", "322_mine_rail", "323_mine_bay", "324_mine_gilded", "325_mine_gallery", "326_mine_shaft", "327_mine_exit" };
    const int cols[] = { 3, 120, lay->rail_first + 20, lay->bay_first + 2, lay->gilded_first + 20, lay->gallery_first + 12, lay->shaft_first - 3, lay->exit_first + 6 };
    bool ok = true;
    for (int i = 0; i < 8; i++) {
        mine_stand_at(&scene, cols[i]);
        scene_ticks(&scene, 0, 40);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_names[i]);
    }
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The Miner's Torch: standing in its bay, in his hand, the ball in the air, the patch it leaves, the jet, and what the light does once it is his. */
static bool shoot_mine_torch(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!mine_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    bool ok = true;
    mine_stand_at(&scene, game->mine.layout.torch_col - 5);
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "330_mine_torch_item");
    game->lantern_item.active = false;
    game->player.has_lantern = true;
    game->player.lantern_is_torch = true;
    scene_ticks(&scene, 0, 120);                                   /* the light swells to the torch's size */
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "331_mine_torch_held");
    const Vec2 origin = player_lantern_origin(&game->player);
    (void)fireball_launch_kind(&game->fireball, origin, 1, FIREBALL_TORCH);
    scene_ticks(&scene, 0, 14);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "332_mine_torch_ball");
    scene_ticks(&scene, 0, 40);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "333_mine_torch_patch");
    fireball_clear(&game->fireball);
    (void)fireball_launch_kind(&game->fireball, origin, 1, FIREBALL_STREAM);
    scene_ticks(&scene, 0, 16);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "334_mine_torch_stream");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The three creatures in every state side by side on a plain floor, lit as if in a lamp's pool (a 22 px bar is Bernie's height), with the darkness off. */
static bool shoot_mine_creatures(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W * 2)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 24, 28, 40, 255);
    SDL_RenderClear(r);
    /* Row 1: gremlins: three builds walking (both feet), flung, frozen, facing left. */
    static const struct { int build; float walk; GremlinState state; float frozen; int facing; } k_g[] = {
        { 0, 0.0f, GREMLIN_WALKING, 0.0f, 1 }, { 1, 4.0f, GREMLIN_WALKING, 0.0f, 1 }, { 2, 0.0f, GREMLIN_WALKING, 0.0f, 1 }, { 1, 12.0f, GREMLIN_WALKING, 0.0f, -1 },
        { 1, 0.0f, GREMLIN_FLUNG, 0.0f, 1 }, { 1, 0.0f, GREMLIN_WALKING, FREEZE_SECONDS, 1 } };
    pass_floor(r, 40);
    pass_bar(r, 4, 40);
    for (int i = 0; i < (int)(sizeof k_g / sizeof k_g[0]); i++) {
        GremlinField field;
        gremlins_clear(&field);
        (void)gremlins_add(&field, (Vec2){ 0.0f, 100.0f }, k_g[i].facing > 0 ? FACING_RIGHT : FACING_LEFT, (uint32_t)(i));
        Gremlin *g = &field.items[0];
        g->build = k_g[i].build;
        g->walk_distance = k_g[i].walk;
        g->state = k_g[i].state;
        g->frozen = k_g[i].frozen;
        draw_gremlin_at(r, g, 40 + i * 44, 40);
    }
    /* Row 2: swoopers: asleep, the alert flash (on, off), the dive's start, bottom, climb, flung, frozen. */
    static const struct { SwooperState state; float timer; float phase; float frozen; int facing; } k_s[] = {
        { SWOOPER_HANGING, 0.0f, 0.0f, 0.0f, 1 }, { SWOOPER_ALERT, 0.02f, 0.0f, 0.0f, 1 }, { SWOOPER_ALERT, 0.12f, 0.0f, 0.0f, 1 }, { SWOOPER_DIVING, 0.1f, 1.0f, 0.0f, 1 },
        { SWOOPER_DIVING, 0.62f, 3.6f, 0.0f, 1 }, { SWOOPER_DIVING, 1.1f, 5.4f, 0.0f, 1 }, { SWOOPER_DIVING, 0.62f, 0.4f, 0.0f, -1 }, { SWOOPER_FLUNG, 0.0f, 0.0f, 0.0f, 1 },
        { SWOOPER_HANGING, 0.0f, 0.0f, FREEZE_SECONDS, 1 } };
    pass_floor(r, 130);
    for (int i = 0; i < (int)(sizeof k_s / sizeof k_s[0]); i++) {
        SwooperField field;
        swoopers_clear(&field);
        (void)swoopers_add(&field, 100.0f, 32.0f, k_s[i].facing > 0 ? FACING_RIGHT : FACING_LEFT);
        Swooper *s = &field.items[0];
        s->state = k_s[i].state;
        s->timer = k_s[i].timer;
        s->flap_phase = k_s[i].phase;
        s->frozen = k_s[i].frozen;
        draw_swooper_at(r, s, 30 + i * 50, 82);
    }
    pass_bar(r, 4, 130);
    /* Row 3: golems: walking (both feet), the wind-up (a third, two thirds, full), the slam, the recovery, a hit's flinch, frozen. */
    static const struct { GolemState state; float timer; float walk; float hurt; float frozen; } k_o[] = {
        { GOLEM_WALKING, 0.5f, 0.0f, 0.0f, 0.0f }, { GOLEM_WALKING, 0.5f, 6.0f, 0.0f, 0.0f }, { GOLEM_PULSING, 0.3f, 0.0f, 0.0f, 0.0f }, { GOLEM_PULSING, 0.6f, 0.0f, 0.0f, 0.0f },
        { GOLEM_PULSING, 0.88f, 0.0f, 0.0f, 0.0f }, { GOLEM_SLAMMING, 0.1f, 0.0f, 0.0f, 0.0f }, { GOLEM_RECOVERING, 0.3f, 0.0f, 0.0f, 0.0f }, { GOLEM_WALKING, 0.5f, 0.0f, 0.3f, 0.0f },
        { GOLEM_WALKING, 0.5f, 0.0f, 0.0f, FREEZE_SECONDS } };
    pass_floor(r, 220);
    pass_bar(r, 4, 220);
    for (int i = 0; i < (int)(sizeof k_o / sizeof k_o[0]); i++) {
        GolemField field;
        golems_clear(&field);
        (void)golems_add(&field, (Vec2){ 0.0f, 100.0f }, FACING_RIGHT);
        Golem *g = &field.items[0];
        g->state = k_o[i].state;
        g->timer = k_o[i].timer;
        g->walk_distance = k_o[i].walk;
        g->hurt = k_o[i].hurt;
        g->frozen = k_o[i].frozen;
        draw_golem_at(r, g, 40 + i * 50, 220);
    }
    const bool ok = save_canvas(&canvas, dir, "340_mine_creatures");
    canvas_destroy(&canvas);
    return ok;
}

/* Falling rock and the cart: a stalactite shaking over him with dust, a cave-in's pebbles and a rock, a boulder on the cavern's ramp, and the Rail Run in the cart (the headlamp lighting the way). */
static bool shoot_mine_rockfall(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!mine_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    RockfallField *field = &game->mine.rockfall;
    bool ok = true;
    const int at = mine_flat_col(game, 100);
    mine_stand_at(&scene, at);
    rockfall_clear(field, 7u);
    (void)rockfall_add_stalactite(field, ((float)at + 0.5f) * (float)TILE_SIZE, (float)(CAVE_ROOF_ROWS * TILE_SIZE), true, 1);
    (void)rockfall_add_stalactite(field, ((float)at - 2.5f) * (float)TILE_SIZE, (float)(CAVE_ROOF_ROWS * TILE_SIZE), false, 0);
    (void)rockfall_add_stalactite(field, ((float)at + 3.5f) * (float)TILE_SIZE, (float)(CAVE_ROOF_ROWS * TILE_SIZE), false, 2);
    scene_ticks(&scene, 0, 3);
    field->items[0].state = ROCK_WARNING;
    field->items[0].timer = 0.2f;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "350_mine_stalactite");
    rockfall_clear(field, 7u);
    (void)rockfall_add_zone(field, at - 8, at + 8);
    scene_ticks(&scene, 0, 120);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "351_mine_cavein_pebbles");
    scene_ticks(&scene, 0, 55);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "352_mine_cavein_rock");
    if (game->mine.layout.gilded_first > 0) {
        mine_stand_at(&scene, game->mine.layout.gilded_first + 30);
        rockfall_clear(field, 7u);
        rockfall_set_ramp(field, ((float)(game->mine.layout.gilded_first + 32) + 0.5f) * (float)TILE_SIZE, (float)(((SCREEN_H / TILE_SIZE) - 2 - MINE_GILDED_ELEVATION) * TILE_SIZE));
        scene_ticks(&scene, 0, 240);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "353_mine_boulder");
    }
    mine_stand_at(&scene, mine_flat_col(game, game->mine.layout.rail_first + 20));
    scene_ticks(&scene, 0, 50);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "354_mine_cart");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* A rock that lands blows up in pieces (the user, 2026-12-18): a stalactite, a cave-in's rock and a boulder, each from the instant it bursts to the last of the pieces, on a plain floor, darkness off. */
static bool shoot_mine_rock_pieces(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, MIN_SCREEN_W * 2)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    SDL_SetRenderDrawColor(r, 24, 28, 40, 255);
    SDL_RenderClear(r);
    static const float k_times[8] = { 0.0f, 0.05f, 0.13f, 0.25f, 0.4f, 0.55f, 0.75f, 0.85f };
    static const RockKind k_kinds[3] = { ROCK_STALACTITE, ROCK_FALLING, ROCK_BOULDER };
    for (int row = 0; row < 3; row++) {
        const int floor_y = 70 + row * 74;
        pass_floor(r, floor_y);
        for (int i = 0; i < 8; i++) {
            Rock rock = { .active = true, .kind = k_kinds[row], .state = ROCK_BROKEN, .variant = row == 0 ? 1 : 2, .timer = k_times[i] };
            const float size = k_kinds[row] == ROCK_BOULDER ? BOULDER_SIZE_PX : ROCK_SIZE_PX;
            rock.body.size = (Vec2){ row == 0 ? STALACTITE_WIDTH_PX : size, row == 0 ? STALACTITE_LENGTH_PX : size };
            rock.body.pos = (Vec2){ (float)(34 + i * 62) - rock.body.size.x / 2.0f, (float)floor_y - rock.body.size.y };
            draw_rock_shards(r, &rock, 0);
        }
    }
    const bool ok = save_canvas(&canvas, dir, "358_mine_rock_pieces");
    canvas_destroy(&canvas);
    return ok;
}

/* Both of them in their carts on the Rail Run, and the whole mine thrown by an earthquake at its worst (the user, 2026-12-18). */
static bool shoot_mine_ride_and_quake(Canvas *canvas, Scene *scene, const char *dir)
{
    Game *game = &scene->game;
    bool ok = true;
    const int at = mine_flat_col(game, game->mine.layout.rail_first + 24);
    game_bring_claire(game);
    mine_stand_at(scene, at);
    game_bring_claire(game);
    scene_ticks(scene, 0, 40);
    ok = ok && save_shot(canvas->renderer, canvas->target, &canvas->sheet, scene, false, dir, "330_mine_cart_both");
    game->quake.shaking = true;
    for (float t = QUAKE_ATTACK_TIME + 0.3f; t < QUAKE_ATTACK_TIME + 3.0f; t += 0.01f) {
        game->quake.t = t;
        int dx;
        int dy;
        quake_shake(&game->quake, &dx, &dy);
        if (abs(dx) >= 6 && abs(dy) >= 4) {
            break;
        }
    }
    ok = ok && save_shot(canvas->renderer, canvas->target, &canvas->sheet, scene, false, dir, "331_mine_quake");
    game->quake.shaking = false;
    return ok;
}

/* The Flooded Gallery and its five miners: trapped behind their rubble, one cracking, all free (and the coins that rain). */
static bool shoot_mine_miners(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!mine_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    VillagerField *miners = &game->villagers;
    bool ok = true;
    const float x = miners->items[0].feet.x;
    game_place_player(game, (Vec2){ x - 40.0f, miners->items[0].feet.y - 22.0f }, FACING_RIGHT);
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "360_mine_miners_trapped");
    (void)villagers_swirl(miners, villager_rect(&miners->items[0]));
    scene_ticks(&scene, 0, 12);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "361_mine_miners_cracking");
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        (void)villagers_swirl(miners, villager_rect(&miners->items[i]));
    }
    scene_ticks(&scene, 0, 120);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "362_mine_miners_free");
    mine_stand_at(&scene, game->goal_col - 8);
    scene_ticks(&scene, 0, 40);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "363_mine_exit_cage");
    game->clear_ticks = 3 * TICKS_PER_SECOND;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "364_mine_exit_daylight");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

/* The user's 2026-12-18 fixes: a lamp on its chain with Bernie jumping into it (it is behind him), and the top of a ladder out of the gallery: it stands over the raised floor and he stands beside it. */
static bool shoot_mine_fixes(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    Scene scene;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    if (!mine_scene(&scene, view.width, 21u)) {
        canvas_destroy(&canvas);
        return false;
    }
    Game *game = &scene.game;
    bool ok = true;
    const MineLamp *lamp = &game->mine.lamps.items[0];
    game_place_player(game, (Vec2){ lamp->pos.x, lamp->pos.y + 14.0f }, FACING_RIGHT);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "328_mine_lamp_behind_him");
    const int top = SCREEN_H / TILE_SIZE - 2 - MINE_GILDED_ELEVATION;
    const int ladder = game->mine.layout.gallery_first;
    game_place_player(game, (Vec2){ ((float)ladder + 2.5f) * (float)TILE_SIZE, (float)(top * TILE_SIZE) }, FACING_LEFT);
    scene_ticks(&scene, 0, 4);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "329_mine_ladder_top");
    ok = ok && shoot_mine_ride_and_quake(&canvas, &scene, dir);
    game_place_player(game, (Vec2){ ((float)game->goal_col - 7.0f) * (float)TILE_SIZE, (float)(game->goal_row * TILE_SIZE) }, FACING_RIGHT);
    scene_ticks(&scene, 0, 30);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "332_mine_exit");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

static bool shoot_mine(const char *dir)
{
    return shoot_mine_views(dir) && shoot_mine_torch(dir) && shoot_mine_rockfall(dir) && shoot_mine_miners(dir) && shoot_mine_creatures(dir) && shoot_mine_rock_pieces(dir) && shoot_mine_fixes(dir);
}

#endif /* BERNIE_MINE_SHOTS_H */
