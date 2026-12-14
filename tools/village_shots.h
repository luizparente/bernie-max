/*
 * village_shots.h - The screenshots of Gingerbread Village for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_VILLAGE_SHOTS_H
#define BERNIE_VILLAGE_SHOTS_H

#include "player/player_lantern.h"
#include "render/draw_tank.h"

/* The village stage on a game. */
static bool village_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "gingerbread-village"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

/* Puts Bernie (and the camera) at world column `col`, standing on whatever floor is there. */
static void village_stand_at(Scene *scene, int col)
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
    scene_ticks(scene, 0, 4);
}

/* The Cannon Tank and its Baron in every mode and phase, side by side on a plain floor, for judging the paint at game scale (a 22 px bar is Bernie's height). */
static bool shoot_tank_sheet(Canvas *canvas, const char *dir)
{
    static const struct { TankMode mode; int hp; int facing; float flash; float frozen; } k_tanks[] = {
        { TANK_LOBBING, 9, 1, 0.0f, 0.0f }, { TANK_VENTING, 9, 1, 0.0f, 0.0f }, { TANK_CHARGING, 6, -1, 0.0f, 0.0f },
        { TANK_VENTING, 3, 1, 0.0f, 0.0f }, { TANK_RECOVERING, 6, 1, 0.0f, 0.0f },
        { TANK_ASLEEP, 9, 1, 0.0f, 0.0f }, { TANK_BACKING, 6, -1, 0.0f, 0.0f }, { TANK_LOBBING, 6, 1, 0.07f, 0.0f },
        { TANK_LOBBING, 3, 1, 0.0f, FREEZE_SECONDS }, { TANK_DYING, 1, 1, 0.0f, 0.0f }
    };
    SDL_Renderer *r = canvas->renderer;
    SDL_SetRenderDrawColor(r, 44, 26, 52, 255);
    SDL_RenderClear(r);
    const int columns = canvas->target->w / 96;
    for (int i = 0; i < (int)(sizeof k_tanks / sizeof k_tanks[0]); i++) {
        const int sx = 48 + (i % 5) * 96 + (columns > 5 ? 0 : 0);
        const int sy = 108 + (i / 5) * 108;
        SDL_SetRenderDrawColor(r, 92, 62, 70, 255);
        SDL_Rect floor = { sx - 46, sy + 1, 92, 3 };
        SDL_RenderFillRect(r, &floor);
        Tank tank = { .present = true, .mode = k_tanks[i].mode, .hp = k_tanks[i].hp, .facing = k_tanks[i].facing, .flash = k_tanks[i].flash,
                      .frozen = k_tanks[i].frozen, .pos = { (float)(i * 7), 0.0f } };
        draw_tank_at(r, &tank, sx, sy, 0.9f + (float)i * 0.05f);
    }
    SDL_SetRenderDrawColor(r, 255, 120, 160, 255);
    SDL_Rect bernie = { 2, 108 - 22, 2, 22 };
    SDL_RenderFillRect(r, &bernie);
    return save_canvas(canvas, dir, "172_village_tank_sheet");
}

static bool shoot_village(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    bool ok = village_scene(&scene, view.width, 21u);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    const VillageLayout v = scene.game.village;
    const int cols = scene.game.map.cols;
    struct { const char *name; int col; } k_views[] = {
        { "140_village_gate", 8 },
        { "141_village_rooftops", (int)((float)cols * 0.30f) },
        { "142_village_underpass_in", v.tunnel_first - 6 },
        { "143_village_underpass", v.tunnel_first + 12 },
        { "144_village_falls", (int)((float)cols * 0.70f) },
        { "145_village_foundry_gate", v.gate_first + 4 },
        { "146_village_arena", v.arena_first + 14 }
    };
    for (size_t i = 0; i < sizeof k_views / sizeof k_views[0]; i++) {
        village_stand_at(&scene, k_views[i].col);
        scene_ticks(&scene, 0, 30);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, k_views[i].name);
    }
    /* The arena view locked the arena and grew its door: undo that, so the shots after it are the street again. */
    scene.game.arena_locked = false;
    scene.game.arena_door_rows = 0;
    for (int row = 0; row < scene.game.map.rows; row++) {
        if (tilemap_get(&scene.game.map, v.arena_first + 1, row) == TILE_ROCK) {
            tilemap_set(&scene.game.map, v.arena_first + 1, row, TILE_EMPTY);
        }
    }
    scene.game.tank.mode = TANK_ASLEEP;
    /* The walk to the boss, a frame every few columns: nothing may jump from one to the next (the user: the boss is in the same scene he came through). */
    for (int i = 0; i < 12; i++) {
        char name[64];
        (void)snprintf(name, sizeof name, "170_village_approach_%02d", i);
        village_stand_at(&scene, v.gate_first - 40 + i * 8);
        scene_ticks(&scene, 0, 30);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
        scene.game.arena_locked = false;
    }
    scene.game.arena_locked = false;
    scene.game.arena_door_rows = 0;
    for (int row = 0; row < scene.game.map.rows; row++) {
        if (tilemap_get(&scene.game.map, v.arena_first + 1, row) == TILE_ROCK) {
            tilemap_set(&scene.game.map, v.arena_first + 1, row, TILE_EMPTY);
        }
    }
    scene.game.tank.mode = TANK_ASLEEP;
    /* The Gumdrop Grunts: every colour walking, then flat, flung and frozen, beside a penguin for scale. */
    village_stand_at(&scene, 8);
    grunts_clear(&scene.game.grunts);
    penguins_clear(&scene.game.penguins);
    const float floor_y = (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE);
    struct { GruntState state; float walk; float timer; float frozen; } k_g[] = {
        { GRUNT_WALKING, 0.0f, 0.0f, 0.0f }, { GRUNT_WALKING, 4.5f, 0.0f, 0.0f }, { GRUNT_WALKING, 9.0f, 0.0f, 0.0f },
        { GRUNT_WALKING, 13.5f, 0.0f, 0.0f }, { GRUNT_WALKING, 2.0f, 0.0f, 0.0f },
        { GRUNT_FLUNG, 0.0f, 0.02f, 0.0f }, { GRUNT_FLUNG, 0.0f, 0.2f, 0.0f },
        { GRUNT_FLUNG, 0.0f, 0.2f, 0.0f }, { GRUNT_WALKING, 0.0f, 0.0f, FREEZE_SECONDS } };
    const int gn = (int)(sizeof k_g / sizeof k_g[0]);
    for (int i = 0; i < gn; i++) {
        (void)grunts_add(&scene.game.grunts, (Vec2){ scene.game.camera.x + 40.0f + (float)i * 34.0f, floor_y }, i % 2 ? FACING_LEFT : FACING_RIGHT, 11u + (uint32_t)i * 7u);
        Grunt *g = &scene.game.grunts.items[i];
        g->colour = i % GRUNT_COLOURS;
        g->state = k_g[i].state;
        g->walk_distance = k_g[i].walk;
        g->timer = k_g[i].timer;
        g->frozen = k_g[i].frozen;
    }
    (void)penguins_add(&scene.game.penguins, (Vec2){ scene.game.camera.x + 40.0f + (float)gn * 34.0f, floor_y }, 1, FACING_LEFT);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "147_village_grunts");
    /* The Icing Snipers: watching, left and right, at the instant of a shot, recovering, flung (two stages), frozen; a blob in the air and a patch. */
    grunts_clear(&scene.game.grunts);
    penguins_clear(&scene.game.penguins);
    snipers_clear(&scene.game.snipers);
    struct { Facing facing; float recoil; SniperState state; float timer; float frozen; } k_s[] = {
        { FACING_RIGHT, SNIPER_RECOIL_TIME, SNIPER_WATCHING, 0.0f, 0.0f }, { FACING_LEFT, SNIPER_RECOIL_TIME, SNIPER_WATCHING, 0.0f, 0.0f },
        { FACING_RIGHT, 0.0f, SNIPER_WATCHING, 0.0f, 0.0f }, { FACING_RIGHT, 0.12f, SNIPER_WATCHING, 0.0f, 0.0f },
        { FACING_RIGHT, SNIPER_RECOIL_TIME, SNIPER_FLUNG, 0.15f, 0.0f }, { FACING_RIGHT, SNIPER_RECOIL_TIME, SNIPER_FLUNG, 0.4f, 0.0f },
        { FACING_LEFT, SNIPER_RECOIL_TIME, SNIPER_WATCHING, 0.0f, FREEZE_SECONDS } };
    const int sn = (int)(sizeof k_s / sizeof k_s[0]);
    for (int i = 0; i < sn; i++) {
        (void)snipers_add(&scene.game.snipers, (Vec2){ scene.game.camera.x + 40.0f + (float)i * 34.0f, floor_y }, k_s[i].facing, 3u + (uint32_t)i);
        Sniper *sn_ = &scene.game.snipers.items[i];
        sn_->recoil = k_s[i].recoil;
        sn_->state = k_s[i].state;
        sn_->timer = k_s[i].timer;
        sn_->frozen = k_s[i].frozen;
        sn_->countdown = 99.0f;
    }
    scene.game.snipers.blobs[0] = (IcingBlob){ .active = true, .pos = { scene.game.camera.x + 300.0f, floor_y - 40.0f }, .vel = { 80.0f, 60.0f } };
    scene.game.snipers.blobs[1] = (IcingBlob){ .active = true, .pos = { scene.game.camera.x + 330.0f, floor_y - 52.0f }, .vel = { 80.0f, -40.0f } };
    scene.game.snipers.patches[0] = (StickyPatch){ true, scene.game.camera.x + 380.0f, floor_y, STICKY_PATCH_SECONDS };
    scene.game.snipers.patches[1] = (StickyPatch){ true, scene.game.camera.x + 430.0f, floor_y, 0.6f };
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "148_village_snipers");
    /* The Peppermint Pop Cannon: the gift box in the underpass, the cannon in his hand (charging, nearly full, full), the disc, the swirl and a pop. */
    snipers_clear(&scene.game.snipers);
    crushers_clear(&scene.game.crushers);
    grunts_clear(&scene.game.grunts);
    const Vec2 box = scene.game.lantern_item.base;
    village_stand_at(&scene, (int)(box.x / (float)TILE_SIZE) - 8);
    game_place_player(&scene.game, (Vec2){ box.x - 60.0f, box.y + (float)(SKY_PLATFORM_ROWS_UP * TILE_SIZE) }, FACING_RIGHT);     /* on the street, under the ledge the box is on */
    scene_ticks(&scene, 0, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "150_village_cannon_box");
    scene.game.lantern_item.active = false;
    scene.game.player.has_lantern = true;
    scene.game.player.lantern_is_cannon = true;
    scene.game.player.cannon_charging = true;
    scene.game.player.cannon_charge = 0.3f * CANNON_CHARGE_TIME;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "151_village_cannon_charge_low");
    scene.game.player.cannon_charge = CANNON_CHARGE_TIME;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "152_village_cannon_charge_full");
    scene.game.player.cannon_charging = false;
    scene.game.player.cannon_charge = 0.0f;
    village_stand_at(&scene, 8);                                  /* out in the open street: the shot flies on and leaves its glitter trail */
    scene.game.player.has_lantern = true;
    scene.game.player.lantern_is_cannon = true;
    const Vec2 muzzle = player_lantern_origin(&scene.game.player);
    (void)fireball_launch_kind(&scene.game.fireball, (Vec2){ muzzle.x + 40.0f, muzzle.y }, 1, FIREBALL_DISC);
    draw_ticks(&canvas, &scene, 6);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "153_village_cannon_disc");
    fireball_clear(&scene.game.fireball);
    (void)fireball_launch_kind(&scene.game.fireball, (Vec2){ muzzle.x + 40.0f, muzzle.y }, 1, FIREBALL_SWIRL);
    draw_ticks(&canvas, &scene, 6);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "154_village_cannon_swirl");
    scene.game.fireball = (Fireball){ .state = FIREBALL_FLARE, .dir = 1, .pos = scene.game.fireball.pos, .age = 0.07f, .events = FIREBALL_EVENT_FLARED, .kind = FIREBALL_DISC };
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "155_village_cannon_pop");
    fireball_clear(&scene.game.fireball);
    scene.game.player.lantern_cast = true;                        /* the cannon kicks back as it fires */
    scene.game.player.punch_timer = PLAYER_PUNCH_DURATION - 0.1f;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "167_village_cannon_recoil");
    scene.game.player.lantern_cast = false;
    scene.game.player.punch_timer = 0.0f;
    scene.game.player.has_lantern = false;
    scene.game.player.lantern_is_cannon = false;
    village_stand_at(&scene, 20);

    /* The Candy Cane Crushers: crouching (two depths), springing, in the air, hit (flash), flipped the other way, frozen; a shockwave running. */
    snipers_clear(&scene.game.snipers);
    crushers_clear(&scene.game.crushers);
    struct { Facing facing; CrusherState state; float timer; float flash; float frozen; } k_c[] = {
        { FACING_RIGHT, CRUSHER_CROUCHING, 0.0f, 0.0f, 0.0f }, { FACING_RIGHT, CRUSHER_CROUCHING, CRUSHER_CROUCH_TIME, 0.0f, 0.0f },
        { FACING_RIGHT, CRUSHER_HOPPING, 0.1f, 0.0f, 0.0f }, { FACING_LEFT, CRUSHER_CROUCHING, 0.2f, 0.0f, 0.0f },
        { FACING_RIGHT, CRUSHER_CROUCHING, 0.0f, 0.07f, 0.0f }, { FACING_LEFT, CRUSHER_CROUCHING, 0.0f, 0.0f, FREEZE_SECONDS } };
    const int cn = (int)(sizeof k_c / sizeof k_c[0]);
    for (int i = 0; i < cn; i++) {
        (void)crushers_add(&scene.game.crushers, (Vec2){ scene.game.camera.x + 40.0f + (float)i * 40.0f, floor_y }, k_c[i].facing);
        Crusher *c = &scene.game.crushers.items[i];
        c->state = k_c[i].state;
        c->timer = k_c[i].timer;
        c->flash = k_c[i].flash;
        c->frozen = k_c[i].frozen;
        if (c->state == CRUSHER_HOPPING) {
            c->body.pos.y -= 26.0f;
        }
    }
    scene.game.crushers.shocks[0] = (Shockwave){ true, scene.game.camera.x + 300.0f, floor_y, 1, 10.0f };
    scene.game.crushers.shocks[1] = (Shockwave){ true, scene.game.camera.x + 340.0f, floor_y, -1, 60.0f };
    (void)penguins_add(&scene.game.penguins, (Vec2){ scene.game.camera.x + 380.0f, floor_y }, 1, FACING_LEFT);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "149_village_crushers");
    /* The trapped gingerbread folk: in the icing, the icing cracking (early, late), and free in each scarf (one in mid-hop). */
    village_stand_at(&scene, 20);
    villagers_clear(&scene.game.villagers);
    crushers_clear(&scene.game.crushers);
    grunts_clear(&scene.game.grunts);
    struct { VillagerState state; float timer; int variant; } k_v[] = {
        { VILLAGER_ICED, 0.0f, 0 }, { VILLAGER_CRACKING, 0.15f, 1 }, { VILLAGER_CRACKING, 0.4f, 2 }, { VILLAGER_FREE, 0.1f, 0 },
        { VILLAGER_FREE, 0.8f, 1 }, { VILLAGER_FREE, 0.8f, 2 }, { VILLAGER_FREE, 0.8f, 3 } };
    for (int i = 0; i < 7; i++) {
        (void)villagers_add(&scene.game.villagers, (Vec2){ scene.game.camera.x + 60.0f + (float)i * 36.0f, floor_y }, k_v[i].variant);
        scene.game.villagers.items[i].state = k_v[i].state;
        scene.game.villagers.items[i].timer = k_v[i].timer;
    }
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "162_village_villagers");
    villagers_clear(&scene.game.villagers);

    /* The gumdrop springs (green, red, red squashed mid-throw) and the rock-candy spikes (one and two tiles, each colour). */
    village_stand_at(&scene, 20);
    const SpringField level_springs = scene.game.springs;                  /* (the level's own, for the sky shots further on) */
    springs_clear(&scene.game.springs);
    spikes_clear(&scene.game.spikes);
    {
        const float cx = scene.game.camera.x;
        (void)springs_add(&scene.game.springs, (Vec2){ cx + 60.0f, floor_y }, false);
        (void)springs_add(&scene.game.springs, (Vec2){ cx + 100.0f, floor_y }, true);
        (void)springs_add(&scene.game.springs, (Vec2){ cx + 140.0f, floor_y }, true);
        scene.game.springs.items[2].squash = 0.05f;
        (void)springs_add(&scene.game.springs, (Vec2){ cx + 180.0f, floor_y }, false);
        scene.game.springs.items[3].squash = 0.15f;
        (void)spikes_add(&scene.game.spikes, (Vec2){ cx + 220.0f, floor_y }, 1, 0);
        (void)spikes_add(&scene.game.spikes, (Vec2){ cx + 260.0f, floor_y }, 2, 1);
        (void)spikes_add(&scene.game.spikes, (Vec2){ cx + 320.0f, floor_y }, 2, 2);
    }
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "163_village_constructs");
    scene.game.springs = level_springs;
    spikes_clear(&scene.game.spikes);

    /* The licorice rope ladders: a run of them with their top, and a short one. */
    village_stand_at(&scene, 8);
    for (int row = 6; row <= 11; row++) {
        tilemap_set(&scene.game.map, 12, row, TILE_LADDER);
    }
    tilemap_set(&scene.game.map, 14, 10, TILE_LADDER);
    tilemap_set(&scene.game.map, 14, 11, TILE_LADDER);
    scene_ticks(&scene, 0, 4);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "168_village_ropes");

    /* The sky ledge over a red spring, with presents and the Pop Cannon's box on it; Bernie on the street beside the spring. */
    village_stand_at(&scene, 20);
    {
        /* The ledge over the first spring that has one, with its presents; Bernie on the street beside it, the cannon's box on it. */
        const Spring *spring = NULL;
        for (int i = 0; i < MAX_SPRINGS && spring == NULL; i++) {
            const Spring *s = &scene.game.springs.items[i];
            spring = s->active && tilemap_get(&scene.game.map, (int)(s->feet.x / (float)TILE_SIZE), (int)(s->feet.y / (float)TILE_SIZE) - SKY_PLATFORM_ROWS_UP) == TILE_SHELF
                         && (int)(s->feet.x / (float)TILE_SIZE) > 40 ? s : NULL;
        }
        const int ledge_col = spring != NULL ? (int)(spring->feet.x / (float)TILE_SIZE) : 20;
        village_stand_at(&scene, ledge_col - 6);
        game_place_player(&scene.game, (Vec2){ ((float)ledge_col - 3.0f) * (float)TILE_SIZE, spring != NULL ? spring->feet.y : (float)(12 * TILE_SIZE) }, FACING_RIGHT);
        scene_ticks(&scene, 0, 20);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "164_village_sky_ledge");
    }
    /* The sky over the street further on: ledges all along it, one after another, so there is always one to go up to. */
    village_stand_at(&scene, 300);
    scene_ticks(&scene, 0, 10);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "169_village_sky_ledges_street");
    village_stand_at(&scene, 420);
    scene_ticks(&scene, 0, 10);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "171_village_sky_ledges_street");
    /* The iron door growing behind him at the arena's start (it is half grown), and the gate before it: the street goes straight on. */
    village_stand_at(&scene, v.arena_first - 14);
    scene_ticks(&scene, 0, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "165_village_gate_approach");
    village_stand_at(&scene, v.arena_first + TANK_WAKE_COLS_IN - 1);   /* one step short of the line */
    for (int t = 0; t < 120 && !scene.game.arena_locked; t++) {
        scene_ticks(&scene, BUTTON_RIGHT, 1);                                   /* he crosses the line, the tank wakes, the door starts to grow */
    }
    scene_ticks(&scene, 0, (int)(4.0f * TANK_DOOR_ROW_TIME * (float)TICKS_PER_SECOND));      /* about four rows up */
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "166_village_door_growing");

    /* The Cannon Tank in the arena: waking and lobbing (a shell in the air, a burst on the street), venting with the core open, hit, frozen, blowing apart. */
    village_stand_at(&scene, v.arena_first + 12);
    Tank *tank = &scene.game.tank;
    scene.game.camera.x = (float)((v.arena_first + 4) * TILE_SIZE);
    tank->pos.x = (float)((v.arena_first + 22) * TILE_SIZE);
    tank->facing = -1;
    tank->mode = TANK_LOBBING;
    tank->shells[0] = (TankShell){ .active = true, .pos = { tank->pos.x - 70.0f, tank->pos.y - 10.0f }, .vel = { -80.0f, -30.0f } };
    tank->shells[1] = (TankShell){ .active = true, .bursting = true, .pos = { tank->pos.x - 150.0f, tank->pos.y + TANK_HEIGHT }, .age = 0.1f };
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "156_village_tank_lob");
    memset(tank->shells, 0, sizeof tank->shells);
    tank->mode = TANK_VENTING;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "157_village_tank_vent");
    tank->flash = 0.07f;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "158_village_tank_hit");
    tank->flash = 0.0f;
    tank->mode = TANK_CHARGING;
    tank->charge_dir = -1;
    tank->facing = 1;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "159_village_tank_charge");
    tank->facing = -1;
    tank->frozen = FREEZE_SECONDS;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "160_village_tank_frozen");
    tank->frozen = 0.0f;
    tank->mode = TANK_DYING;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "161_village_tank_dying");
    /* It stays: the wreck where it died, with Bernie walking past in front of it (nothing ever just vanishes). */
    tank->mode = TANK_WRECKED;
    tank->hp = 0;
    scene.game.player.body.pos.x = tank->pos.x - 4.0f;
    scene.game.player.body.pos.y = tank->pos.y + TANK_HEIGHT - scene.game.player.body.size.y;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "173_village_tank_wreck");
    ok = ok && shoot_tank_sheet(&canvas, dir);
    canvas_destroy(&canvas);
    return ok;
}

#endif /* BERNIE_VILLAGE_SHOTS_H */
