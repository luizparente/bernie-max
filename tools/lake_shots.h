/*
 * lake_shots.h - The screenshots of Glimmer Lake for render_shots.c (included there: it needs its Canvas and Scene).
 */
#ifndef BERNIE_LAKE_SHOTS_H
#define BERNIE_LAKE_SHOTS_H

/* The lake stage on a game. */
static bool lake_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "glimmer-lake"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

static bool shoot_lake(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    bool ok = lake_scene(&scene, view.width, 21u);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    scene_ticks(&scene, 0, 30);
    scene_ticks(&scene, 0, 240);                                    /* the storm builds */
    ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "110_lake_start");

    /* The gulls, one in each state, over the ice. */
    gulls_clear(&scene.game.gulls);
    struct { GullPhase phase; float time; float clock; float vy; } k_gull[] = {
        { GULL_CRUISE, 0.0f, 0.4f, 0.0f }, { GULL_CRUISE, 0.0f, 0.5f, 0.0f }, { GULL_STALK, 0.5f, 0.3f, 0.0f },
        { GULL_DIVE, 0.3f, 0.2f, 0.0f }, { GULL_PECK, 0.1f, 0.2f, 0.0f }, { GULL_PECK, 0.2f, 0.4f, 0.0f },
        { GULL_CLIMB, 0.3f, 0.1f, 0.0f }, { GULL_CLIMB, 0.5f, 0.17f, 0.0f }, { GULL_STRUCK, 0.2f, 0.2f, 0.0f } };
    const int n = (int)(sizeof k_gull / sizeof k_gull[0]);
    for (int i = 0; i < n; i++) {
        const Vec2 at = { scene.game.camera.x + 40.0f + (float)i * 40.0f, 70.0f };
        (void)gulls_add(&scene.game.gulls, at, 3u + (uint32_t)i);
        Gull *g = &scene.game.gulls.items[i];
        g->facing = 1;
        g->phase = k_gull[i].phase;
        g->time = k_gull[i].time;
        g->clock = k_gull[i].clock;
        g->jabs = 0;
        g->spin = 40.0f;
    }
    scene.game.gulls.items[1].frozen = FREEZE_SECONDS;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "111_lake_gulls");

    /* The sealions: asleep, waking, roaring, charging (two steps), stunned, breaching, frozen. */
    gulls_clear(&scene.game.gulls);
    sealions_clear(&scene.game.sealions);
    const float floor_y = (float)((SCREEN_H / TILE_SIZE - 2) * TILE_SIZE);
    struct { SealionPhase phase; float time; float walk; float clock; } k_sl[] = {
        { SEALION_ASLEEP, 0.0f, 0.0f, 0.0f }, { SEALION_ASLEEP, 0.0f, 0.0f, 1.3f }, { SEALION_WAKING, 0.35f, 0.0f, 0.0f },
        { SEALION_WAKING, 0.85f, 0.0f, 0.0f }, { SEALION_CHARGING, 0.0f, 0.0f, 0.0f }, { SEALION_CHARGING, 0.0f, 12.0f, 0.0f },
        { SEALION_STUNNED, 0.3f, 0.0f, 0.0f }, { SEALION_BREACH, 0.0f, 0.0f, 0.0f } };
    const int sn = (int)(sizeof k_sl / sizeof k_sl[0]);
    for (int i = 0; i < sn; i++) {
        const int at = sealions_add_sleeper(&scene.game.sealions,
                                            (Vec2){ scene.game.camera.x + 40.0f + (float)i * 52.0f, floor_y }, 5u + (uint32_t)i);
        Sealion *l = &scene.game.sealions.items[at];
        l->phase = k_sl[i].phase;
        l->time = k_sl[i].time;
        l->walk_distance = k_sl[i].walk;
        l->clock = k_sl[i].clock;
        l->facing = 1;
        if (l->phase == SEALION_BREACH) {
            l->body.pos.y -= 40.0f;
            l->body.vel.y = -120.0f;
        }
    }
    sealions_add_sleeper(&scene.game.sealions, (Vec2){ scene.game.camera.x + 40.0f + (float)sn * 52.0f, floor_y }, 99u);
    scene.game.sealions.items[sn].frozen = FREEZE_SECONDS;
    scene.game.sealions.items[sn].phase = SEALION_CHARGING;
    game_place_player(&scene.game, (Vec2){ scene.game.camera.x + 10.0f, floor_y }, FACING_RIGHT);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "112_lake_sealions");

    /* Breaching, the whole arc of the leap (rising, at the top, falling) and both ways round: none may be cut off at an edge of its picture. */
    sealions_clear(&scene.game.sealions);
    static const float k_vy[6] = { -260.0f, -150.0f, -30.0f, 60.0f, 170.0f, 260.0f };
    for (int i = 0; i < 6; i++) {
        const int at = sealions_add_sleeper(&scene.game.sealions,
                                            (Vec2){ scene.game.camera.x + 90.0f + (float)i * 100.0f, floor_y }, 40u + (uint32_t)i);
        Sealion *l = &scene.game.sealions.items[at];
        l->phase = SEALION_BREACH;
        l->facing = i % 2 == 0 ? 1 : -1;
        l->body.pos.y -= 70.0f;
        l->body.vel = (Vec2){ (float)l->facing * 90.0f, k_vy[i] };
    }
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "112_lake_breach");

    /* The Icy Sword: planted at three leans, then in his hand: carried, struck three times (the slash), and frozen enemies. */
    sealions_clear(&scene.game.sealions);
    for (int i = 0; i < MAX_CANES; i++) {
        scene.game.canes.items[i].active = false;
    }
    for (int i = 0; i < 3; i++) {
        (void)canes_plant(&scene.game.canes, (Vec2){ scene.game.camera.x + 110.0f + (float)i * 22.0f, floor_y },
                          true, -10.0f + 10.0f * (float)i, ICY_SWORD_HITS, -1);
    }
    game_place_player(&scene.game, (Vec2){ scene.game.camera.x + 30.0f, floor_y }, FACING_RIGHT);
    scene.game.player.sword_hits = ICY_SWORD_HITS;
    scene_ticks(&scene, 0, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "113_lake_sword_held");
    scene_tick(&scene, BUTTON_PUNCH);
    for (int i = 0; i < 3; i++) {
        scene_ticks(&scene, BUTTON_PUNCH, 4);
        char name[40];
        (void)snprintf(name, sizeof name, "114_lake_sword_swing_%c", 'a' + i);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, name);
    }
    /* Frozen foes of every kind, in a row. */
    penguins_clear(&scene.game.penguins);
    bats_clear(&scene.game.bats);
    burrowers_clear(&scene.game.burrowers);
    const float fx0 = scene.game.camera.x + 60.0f;
    const int p0 = penguins_add(&scene.game.penguins, (Vec2){ fx0, floor_y }, 1, FACING_LEFT);
    const int p1 = penguins_add(&scene.game.penguins, (Vec2){ fx0 + 40.0f, floor_y }, 2, FACING_LEFT);
    const int p2 = penguins_add(&scene.game.penguins, (Vec2){ fx0 + 90.0f, floor_y }, 0, FACING_LEFT);
    scene.game.penguins.items[p2].species = SPECIES_WORM;
    scene.game.penguins.items[p0].frozen = FREEZE_SECONDS;
    scene.game.penguins.items[p1].frozen = 1.0f;
    scene.game.penguins.items[p2].frozen = FREEZE_SECONDS;
    (void)bats_add(&scene.game.bats, (Vec2){ fx0 + 130.0f, 60.0f }, 7u);
    scene.game.bats.items[0].frozen = FREEZE_SECONDS;
    scene.game.bats.items[0].phase = BAT_FLUTTER;
    /* ...and a worm frozen halfway out of the floor. */
    burrowers_clear(&scene.game.burrowers);
    (void)burrowers_add(&scene.game.burrowers, (Vec2){ scene.game.camera.x + 190.0f, floor_y }, 9u);
    scene.game.burrowers.items[0].phase = BURROWER_GRAB;
    scene.game.burrowers.items[0].time = 0.2f;
    scene.game.burrowers.items[0].frozen = FREEZE_SECONDS * 0.45f;          /* thawing: the frost gives way pixel by pixel */
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "115_lake_frozen");
    penguins_clear(&scene.game.penguins);
    bats_clear(&scene.game.bats);
    burrowers_clear(&scene.game.burrowers);
    for (int i = 0; i < MAX_CANES; i++) {
        scene.game.canes.items[i].active = false;
    }
    scene.game.player.sword_hits = 0;

    /* The thin ice, the very same ice as the floor, cracking: whole (a hairline) to nearly gone, two shots of patches five columns wide. */
    thin_ice_scan(&scene.game.thin_ice, &scene.game.map);                 /* (what the level has) */
    static const float k_progress[2][4] = { { -1.0f, 0.18f, 0.42f, 0.62f }, { 0.74f, 0.88f, 0.97f, 0.0f } };
    for (int shot = 0; shot < 2; shot++) {
        scene.game.thin_ice.count = 0;
        for (int i = 0; i < (shot == 0 ? 4 : 3); i++) {
            const int col = (int)(scene.game.camera.x / (float)TILE_SIZE) + 3 + i * 6;
            for (int dc = 0; dc < 5; dc++) {
                tilemap_set(&scene.game.map, col + dc, scene.game.map.rows - 2, TILE_THIN_ICE);
                tilemap_set(&scene.game.map, col + dc, scene.game.map.rows - 1, TILE_THIN_ICE);
            }
            ThinPatch *patch = &scene.game.thin_ice.items[scene.game.thin_ice.count++];
            const float progress = k_progress[shot][i];
            *patch = (ThinPatch){ .col = col, .cols = 5, .clock = progress < 0.0f ? -1.0f : progress * THIN_ICE_BREAK_SECONDS,
                                  .origin_col = col + 2 };
        }
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir,
                             shot == 0 ? "116_lake_thin_ice_a" : "116_lake_thin_ice_b");
    }

    /* The ambush: the ice swelling over a lurking sealion, early and about to break, beside a hole to the water. */
    sealions_clear(&scene.game.sealions);
    const int base_col = (int)(scene.game.camera.x / (float)TILE_SIZE) + 4;
    for (int dc = 0; dc < 6; dc++) {
        tilemap_set(&scene.game.map, base_col + dc, scene.game.map.rows - 2, TILE_THIN_ICE);
        tilemap_set(&scene.game.map, base_col + dc, scene.game.map.rows - 1, TILE_THIN_ICE);
    }
    const int a0 = sealions_add_ambusher(&scene.game.sealions, base_col, 3, 7u);
    const int a1 = sealions_add_ambusher(&scene.game.sealions, base_col + 3, 3, 8u);
    scene.game.sealions.items[a0].phase = SEALION_WARNING;
    scene.game.sealions.items[a0].time = 0.25f * SEALION_WARN_TIME;
    scene.game.sealions.items[a1].phase = SEALION_WARNING;
    scene.game.sealions.items[a1].time = 0.95f * SEALION_WARN_TIME;
    for (int dc = 0; dc < 4; dc++) {                                       /* and a hole, open to the water, with a sealion lurking */
        tilemap_set(&scene.game.map, base_col + 9 + dc, scene.game.map.rows - 2, TILE_EMPTY);
        tilemap_set(&scene.game.map, base_col + 9 + dc, scene.game.map.rows - 1, TILE_EMPTY);
    }
    const int a2 = sealions_add_ambusher(&scene.game.sealions, base_col + 20, 3, 9u);
    scene.game.sealions.items[a2].phase = SEALION_LURKING;
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "117_lake_ambush_and_water");

    game_free(&scene.game);

    /* A real level further on: its floating stones in clusters, its penguins, a sleeper on a big rock. */
    ok = ok && lake_scene(&scene, view.width, 31u);
    int first = -1;
    for (int col = 40; col < scene.game.map.cols && first < 0; col++) {
        for (int row = 0; row < scene.game.map.rows - 2; row++) {
            if (tilemap_get(&scene.game.map, col, row) == TILE_BRICK) {
                first = col;
                break;
            }
        }
    }
    game_place_player(&scene.game, (Vec2){ (float)(first - 6) * (float)TILE_SIZE, floor_y }, FACING_RIGHT);
    scene_ticks(&scene, 0, 90);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "118_lake_floaters");
    game_free(&scene.game);

    /* The red biplane at the end: waiting with its propeller turning slowly, and then, the stage won, running (blurred). */
    ok = ok && lake_scene(&scene, view.width, 41u);
    const float plane_x = (float)(scene.game.goal_col - 11) * (float)TILE_SIZE;
    game_place_player(&scene.game, (Vec2){ plane_x, floor_y }, FACING_RIGHT);
    scene_ticks(&scene, 0, 60);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "119_lake_biplane_waiting");
    game_finish_stage(&scene.game);
    scene_ticks(&scene, 0, 20);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "119_lake_biplane_running");
    game_free(&scene.game);

    /* The plane takes him away (game_takeoff.h): touching it, he hops in; it runs along the ice, leaves it and climbs. */
    ok = ok && lake_scene(&scene, view.width, 41u);
    game_place_player(&scene.game, (Vec2){ game_goal_x(&scene.game) + 1.0f, floor_y }, FACING_RIGHT);
    scene_ticks(&scene, 0, 14);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "128_lake_takeoff_hop");
    scene_ticks(&scene, 0, 31);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "129_lake_takeoff_roll");
    scene_ticks(&scene, 0, 35);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "130_lake_takeoff_lift");
    scene_ticks(&scene, 0, 25);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "131_lake_takeoff_climb");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

#endif /* BERNIE_LAKE_SHOTS_H */
