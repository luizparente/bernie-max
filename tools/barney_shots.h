/*
 * barney_shots.h - Barney's screenshots for render_shots.c (included there: it needs its Canvas and Scene, and fort_scene and finale_scene_at): found, talked to, after a coin, at rest,
 * and in Santa's sleigh. All of it the game itself, played.
 *   build/render-shots DIR barney
 */
#ifndef BERNIE_BARNEY_SHOTS_H
#define BERNIE_BARNEY_SHOTS_H

#include "world/carry.h"
#include "world/game_barney.h"

#define BSHOT(name) (ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, (name)))

/* The dungeon floor beside his cell, in a game that has not found him. */
static bool barney_scene(Scene *scene)
{
    if (!fort_scene(scene, FINALE_SHOT_W, SHOT_SEED)) {
        return false;
    }
    Game *game = &scene->game;
    carry_apply(game, &(Carry){ .claire = true });
    snowlings_clear(&game->fort.snowlings);
    icicles_clear(&game->fort.icicles);
    const Vec2 cell = game->villagers.items[game->fort.barney_cell].feet;
    game_place_player(game, (Vec2){ cell.x - 40.0f, cell.y }, FACING_RIGHT);
    scene_ticks(scene, 0u, 20);
    return true;
}

static bool shoot_barney(const char *dir)
{
    Canvas canvas;
    static Scene scene;
    if (!canvas_create(&canvas, FINALE_SHOT_W)) {
        return false;
    }
    bool ok = barney_scene(&scene);
    Game *game = &scene.game;
    BSHOT("b01_in_his_cell");
    for (int i = 0; ok && i < 60 && game->villagers.items[game->fort.barney_cell].state == VILLAGER_ICED; i++) {
        scene_tick(&scene, i < 10 ? BUTTON_RIGHT : (i % 20 == 0 ? BUTTON_PUNCH : 0u));
    }
    scene_ticks(&scene, 0u, 14);
    BSHOT("b02_it_breaks");
    for (int i = 0; ok && i < 200 && !game->barney.present; i++) {
        scene_tick(&scene, 0u);
    }
    scene_ticks(&scene, 0u, 8);
    BSHOT("b03_out");
    scene_ticks(&scene, 0u, 150);
    BSHOT("b04_bernie_speaks");
    for (int i = 0; ok && i < 200 && game->dialog.page == 0; i++) {
        scene_tick(&scene, i % 20 == 0 ? BUTTON_PUNCH : 0u);
    }
    scene_ticks(&scene, 0u, 50);
    BSHOT("b05_woof_woof");
    for (int i = 0; ok && i < 200 && game->dialog.active; i++) {
        scene_tick(&scene, i % 20 == 0 ? BUTTON_PUNCH : 0u);
    }
    scene_ticks(&scene, 0u, 230);
    BSHOT("b06_sitting_by");
    for (int i = 0; ok && i < 9; i++) {
        (void)coins_burst(&game->coins, (Vec2){ game->player.body.pos.x + 150.0f, game->player.body.pos.y });
    }
    scene_ticks(&scene, 0u, 10);
    BSHOT("b07_yip");
    scene_ticks(&scene, 0u, 14);
    BSHOT("b08_after_the_coins");
    game_free(game);

    ok = ok && fort_scene(&scene, FINALE_SHOT_W, SHOT_SEED);
    carry_apply(game, &(Carry){ .claire = true, .barney = true });
    fort_stand_at(&scene, 30, 40);
    for (int i = 0; ok && i < 3; i++) {                     /* he comes over the moat to Bernie: going up, coming down, on the ground */
        static const char *const k_names[3] = { "b09_leaping", "b10_coming_down", "b11_following" };
        for (int k = 0; i == 0 && k < 400 && game->barney.motion != BARNEY_LEAP; k++) {
            if (k == 0) {
                DogCell bank = { 12, 0 };
                (void)dog_floor_below(&game->map, &bank);
                game->barney.feet = dog_cell_feet(bank);
            }
            scene_tick(&scene, 0u);
        }
        scene_ticks(&scene, 0u, i == 0 ? 12 : 16);
        BSHOT(k_names[i]);
    }
    if (ok) {                                               /* all three on one spot, a cane in Bernie's hand: he is in front of them both */
        game->player.sword_hits = 3;
        const Body *him = &game->player.body;
        game->barney.feet = (Vec2){ him->pos.x + him->size.x / 2.0f, him->pos.y + him->size.y };
        game->claire.player.body.pos = (Vec2){ him->pos.x + 6.0f, him->pos.y + him->size.y - game->claire.player.body.size.y };
        BSHOT("b11b_in_front_of_both");
    }
    game_free(game);

    ok = ok && finale_scene_at(&scene, "cold-cemetery", "witch-showdown");
    game_bring_barney(game);
    game->finale.phase = FIN_DEPART;                        /* she has gone: the sleigh comes */
    game->finale.camera_floor = game->camera.x;
    game->finale.locked = true;
    finale_wait(&scene, FIN_SLEIGH_IN, 900);
    finale_wait(&scene, FIN_PRAISE, 900);
    scene_ticks(&scene, 0u, 30);
    BSHOT("b12_the_sleigh_waits");
    finale_talk_to(&scene, FIN_BOARD);
    scene_ticks(&scene, 0u, 24);
    BSHOT("b13_hopping_in");
    finale_wait(&scene, FIN_AWAY, 400);
    scene_ticks(&scene, 0u, 20);
    BSHOT("b14_up_and_away");
    finale_wait(&scene, FIN_GIFT_TALK, 400);
    scene_ticks(&scene, 0u, 100);
    BSHOT("b15_over_the_roofs");
    game_free(game);
    canvas_destroy(&canvas);
    return ok;
}

#undef BSHOT

#endif /* BERNIE_BARNEY_SHOTS_H */
