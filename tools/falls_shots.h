/*
 * falls_shots.h - The screenshots of Arctic Falls for render_shots.c (included there: it needs its Canvas and Scene).
 *   build/render-shots DIR falls
 */
#ifndef BERNIE_FALLS_SHOTS_H
#define BERNIE_FALLS_SHOTS_H

static bool falls_scene(Scene *scene, int view_w, uint32_t seed)
{
    const StageList stages = stage_list();
    const Stage *stage = stage_at(&stages, stage_find(&stages, "arctic-falls"));
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    return game_init_stage(&scene->game, view_w, stage, seed);
}

/* Stands him on the floor of column `col` (the topmost solid tile there) and lets the camera find him. */
static void falls_stand_at(Scene *scene, int col, int floor_row)
{
    Game *game = &scene->game;
    int row = floor_row;
    for (int r = 0; r < game->map.rows && floor_row < 0; r++) {
        if (tilemap_is_solid(&game->map, col, r)) {
            row = r;
            break;
        }
    }
    game_place_player(game, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, FACING_RIGHT);
    scene_ticks(scene, 0, 30);
}

static bool shoot_falls(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    Scene scene;
    bool ok = falls_scene(&scene, view.width, 21u);
    if (!ok) {
        canvas_destroy(&canvas);
        return false;
    }
    const FallsLayout *lay = &scene.game.falls.layout;
    scene_ticks(&scene, 0, 30);
    ok = save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "400_falls_start");
    falls_stand_at(&scene, lay->camp_first + 12, -1);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "401_falls_camp");
    if (scene.game.lantern_item.active) {                            /* the sled with the harpoon, then the harpoon in his hand */
        falls_stand_at(&scene, (int)(scene.game.lantern_item.base.x / (float)TILE_SIZE) - 5, -1);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "408_falls_the_harpoon_sled");
        Player *him = &scene.game.player;
        him->has_lantern = true;
        him->lantern_is_harpoon = true;
        scene.game.lantern_item.active = false;
        scene_ticks(&scene, 0, 4);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "409_falls_the_harpoon_held");
        (void)fireball_launch_kind(&scene.game.fireball, player_lantern_origin(him), (int)him->facing, FIREBALL_HARPOON);
        scene_ticks(&scene, 0, 14);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "410_falls_the_harpoon_flying");
    }
    {                                                               /* the creatures, each in its poses, in a row on the camp's floor */
        Game *g = &scene.game;
        const int base = lay->camp_first + 20;
        falls_stand_at(&scene, base, -1);
        const float floor_y = g->player.body.pos.y + g->player.body.size.y;
        for (int k = 0; k < MAX_TROOPERS; k++) {
            g->falls.troopers.items[k].active = false;
        }
        for (int k = 0; k < MAX_WALRUSES; k++) {
            g->falls.walruses.items[k].active = false;
        }
        const TrooperState tstates[4] = { TROOPER_MARCHING, TROOPER_LEANING, TROOPER_SLIDING, TROOPER_DIZZY };
        for (int k = 0; k < 4; k++) {
            troopers_add(&g->falls.troopers, (Vec2){ ((float)(base + 3 + 3 * k) + 0.5f) * (float)TILE_SIZE, floor_y }, FACING_LEFT, (uint32_t)k);
            g->falls.troopers.items[k].state = tstates[k];
            g->falls.troopers.items[k].timer = TROOPER_LEAN_TIME * 0.7f;
        }
        const WalrusState wstates[3] = { WALRUS_PLODDING, WALRUS_REARING, WALRUS_STUNNED };
        for (int k = 0; k < 3; k++) {
            walruses_add(&g->falls.walruses, (Vec2){ ((float)(base + 16 + 5 * k) + 0.5f) * (float)TILE_SIZE, floor_y }, FACING_LEFT, (uint32_t)k);
            g->falls.walruses.items[k].state = wstates[k];
            g->falls.walruses.items[k].timer = 0.4f;
        }
        g->falls.walruses.items[1].variant = 1;
        scene.game.camera.x += 120.0f;
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "411_falls_creatures");
        for (int k = 0; k < MAX_TROOPERS; k++) {
            g->falls.troopers.items[k].active = false;
        }
        for (int k = 0; k < MAX_WALRUSES; k++) {
            g->falls.walruses.items[k].active = false;
        }
    }
    {                                                               /* the camp's furniture, as the level laid it: the first five stand in a row, all five kinds */
        Game *g = &scene.game;
        const FallsProp *first = &g->falls.props.items[0];
        falls_stand_at(&scene, (int)(first->x / (float)TILE_SIZE) - 2, -1);
        scene.game.camera.x += 150.0f;
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "414_falls_camp_props");
    }
    {                                                               /* the other furniture close up, set down by hand: crates, a barrel, a rack and a lamp */
        Game *g = &scene.game;
        const int base = lay->camp_first + 4;
        falls_stand_at(&scene, base, -1);
        const float floor_y = g->player.body.pos.y + g->player.body.size.y;
        falls_props_clear(&g->falls.props);
        const FallsPropKind kinds[4] = { FPROP_CRATES, FPROP_BARREL, FPROP_RACK, FPROP_LAMP };
        int col = base + 2;
        for (int k = 0; k < 4; k++) {
            falls_props_add(&g->falls.props, kinds[k], ((float)col + (float)falls_prop_cols(kinds[k]) / 2.0f) * (float)TILE_SIZE, floor_y);
            col += falls_prop_cols(kinds[k]) + 1;
        }
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "415_falls_furniture");
    }
    falls_stand_at(&scene, lay->wall_col[0] - 8, -1);
    scene.game.player.has_lantern = true;
    scene.game.player.lantern_is_harpoon = true;
    scene.game.fireball = (Fireball){ 0 };
    for (int k = 0; k < 2; k++) {                                    /* two steps, as if thrown at the wall */
        harpoon_steps_add(&scene.game.harpoon_steps, &scene.game.map, lay->wall_col[0] - 1, 8 + 2 * k, 1);
    }
    scene_ticks(&scene, 0, 2);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "402_falls_the_first_wall");
    falls_stand_at(&scene, lay->wall_col[1] - 8, -1);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "403_falls_the_second_wall");
    for (int row = 10; row <= 11; row++) {                          /* the cave, opened (the charged harpoon does this): he stands inside among the seals */
        tilemap_set(&scene.game.map, lay->cave_door_col, row, TILE_EMPTY);
    }
    falls_stand_at(&scene, lay->cave_first + 1, SCREEN_H / TILE_SIZE - 2);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "404_falls_cave");
    falls_stand_at(&scene, lay->rapids_first + 20, -1);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "405_falls_rapids");
    if (lay->gap_count > 0) {
        falls_stand_at(&scene, lay->gaps[0].first_col - 6, lay->gaps[0].surface_row);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "406_falls_a_gap");
    }
    if (lay->gap_count > 0) {                                       /* the water: a piranha mid-leap, one rippling, a geyser erupting, the floes */
        Game *g = &scene.game;
        const FallsGap *gap = &lay->gaps[lay->gap_count > 2 ? 2 : 0];
        falls_stand_at(&scene, gap->first_col - 4, gap->surface_row);
        piranhas_clear(&g->falls.piranhas);
        piranhas_add(&g->falls.piranhas, (float)((gap->first_col + 1) * TILE_SIZE), WATER_SURFACE_Y, 0.0f);
        piranhas_add(&g->falls.piranhas, (float)((gap->first_col + 3) * TILE_SIZE), WATER_SURFACE_Y, 0.0f);
        g->falls.piranhas.items[0].state = PIRANHA_LEAPING;
        g->falls.piranhas.items[0].body.pos.y = WATER_SURFACE_Y - 40.0f;
        g->falls.piranhas.items[0].body.vel.y = -120.0f;
        g->falls.piranhas.items[1].state = PIRANHA_RIPPLING;
        g->falls.piranhas.items[1].timer = 0.35f;
        geysers_clear(&g->falls.geysers);
        geysers_add(&g->falls.geysers, (float)((gap->first_col - 8) * TILE_SIZE), (float)(gap->surface_row * TILE_SIZE), GEYSER_REST_TIME + GEYSER_BUBBLE_TIME + 0.3f);
        geysers_add(&g->falls.geysers, (float)((gap->first_col - 11) * TILE_SIZE), (float)(gap->surface_row * TILE_SIZE), GEYSER_REST_TIME + 0.7f);
        ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "412_falls_water");
    }
    falls_stand_at(&scene, lay->rapids_first + 1, -1);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "413_falls_the_lip");
    falls_stand_at(&scene, lay->exit_first + 8, -1);
    ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, "407_falls_the_far_shore");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

#endif /* BERNIE_FALLS_SHOTS_H */
