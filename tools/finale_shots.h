/*
 * finale_shots.h - The ending's screenshots for render_shots.c (included there: it needs its Canvas and Scene): the real stages, played to each moment by the game itself.
 *   build/render-shots DIR finale
 */
#ifndef BERNIE_FINALE_SHOTS_H
#define BERNIE_FINALE_SHOTS_H

#include "world/finale_parts.h"
#include "world/game_stage_clear.h"

#define FINALE_SHOT_W 398       /* a 16:9 screen */

static bool finale_scene_at(Scene *scene, const char *stage_key, const char *part)
{
    const StageList stages = stage_list();
    *scene = (Scene){ .view_w = FINALE_SHOT_W };
    fx_init(&scene->fx, FINALE_SHOT_W, SHOT_SEED);
    if (!game_init_stage(&scene->game, FINALE_SHOT_W, stage_at(&stages, stage_find(&stages, stage_key)), SHOT_SEED)) {
        return false;
    }
    finale_part_apply(&scene->game, part);
    scene_ticks(scene, 0, 2);
    return true;
}

/* Walks right until the ending reaches `phase` (or `limit` ticks pass), hopping now and then over what is in the way. */
static void finale_walk_to(Scene *scene, FinalePhase phase, int limit)
{
    for (int i = 0; i < limit && scene->game.finale.phase < phase; i++) {
        scene_tick(scene, BUTTON_RIGHT | ((i / 24) % 2 == 0 ? BUTTON_JUMP : 0u));
    }
}

/* Presses through a talk until the ending moves to `phase`. */
static void finale_talk_to(Scene *scene, FinalePhase phase)
{
    for (int i = 0; i < 4000 && scene->game.finale.phase < phase; i++) {
        scene_tick(scene, i % 40 == 0 ? BUTTON_JUMP : 0u);
    }
}

static void finale_wait(Scene *scene, FinalePhase phase, int limit)
{
    for (int i = 0; i < limit && scene->game.finale.phase < phase; i++) {
        scene_tick(scene, 0u);
    }
}

static void finale_wait_move(Scene *scene, BossMove move, int limit)
{
    for (int i = 0; i < limit && scene->game.finale.witch.move != move; i++) {
        scene->game.player.invulnerable_timer = 1.0f;           /* he is only here to be looked at */
        scene_tick(scene, 0u);
    }
}

/* Punches the cage: he is stood beside it first. */
static void finale_hit_cage(Scene *scene, FinalePhase phase)
{
    Game *game = &scene->game;
    game->player.body.pos.x = game->finale.cage_x - 44.0f;
    scene_ticks(scene, 0u, 20);
    game->player.facing = FACING_RIGHT;
    for (int i = 0; i < 40 && game->finale.phase < phase; i++) {
        scene_tick(scene, i % 20 == 0 ? BUTTON_PUNCH : 0u);
    }
}

#define FSHOT(name) (ok = ok && save_shot(canvas.renderer, canvas.target, &canvas.sheet, &scene, false, dir, (name)))

static bool shoot_finale(const char *dir)
{
    Canvas canvas;
    static Scene scene;
    if (!canvas_create(&canvas, FINALE_SHOT_W)) {
        return false;
    }
    bool ok = finale_scene_at(&scene, "snow-queens-halls", "dark-hole");
    for (int i = 0; ok && i < 900 && !game_stage_cleared(&scene.game); i++) {
        scene.game.player.invulnerable_timer = 1.0f;
        scene_tick(&scene, BUTTON_RIGHT | ((i / 24) % 2 == 0 ? BUTTON_JUMP : 0u));
    }
    scene.game.player.invulnerable_timer = 0.0f;
    scene_ticks(&scene, 0u, 95);
    FSHOT("f01_floor_cracks");
    scene_ticks(&scene, 0u, 35);
    FSHOT("f02_falling_in");
    scene_ticks(&scene, 0u, 30);
    FSHOT("f02b_fallen");
    game_free(&scene.game);

    ok = ok && finale_scene_at(&scene, "catacombs", NULL);
    scene_ticks(&scene, 0u, 10);
    FSHOT("f03_catacombs_drop");
    scene_ticks(&scene, 0u, 60);
    FSHOT("f04_catacombs_start");
    for (int i = 0; i < 260; i++) {
        scene.game.player.invulnerable_timer = 1.0f;
        scene_tick(&scene, BUTTON_RIGHT | ((i / 24) % 2 == 0 ? BUTTON_JUMP : 0u));
    }
    scene.game.player.invulnerable_timer = 0.0f;
    FSHOT("f05_catacombs_walk");
    game_free(&scene.game);

    ok = ok && finale_scene_at(&scene, "catacombs", "secret-chamber");
    finale_walk_to(&scene, FIN_STORY, 900);
    scene_ticks(&scene, 0u, 100);
    FSHOT("f06_santa_found");
    finale_talk_to(&scene, FIN_CAGE);
    scene_ticks(&scene, 0u, 30);
    FSHOT("f07_cage_waits");
    finale_hit_cage(&scene, FIN_ARRIVE);
    scene_ticks(&scene, 0u, 100);
    FSHOT("f08_witch_arrives");
    finale_wait(&scene, FIN_THREAT, 400);
    scene_ticks(&scene, 0u, 120);
    FSHOT("f09_witch_threat");
    finale_talk_to(&scene, FIN_FIGHT);
    finale_wait_move(&scene, BOSS_CAST, 900);
    scene_ticks(&scene, 0u, 30);
    FSHOT("f10_fight_cast");
    finale_wait_move(&scene, BOSS_HURL, 600);
    scene_ticks(&scene, 0u, 30);
    FSHOT("f11_fight_hex");
    finale_wait_move(&scene, BOSS_SWOOP, 900);
    scene_ticks(&scene, 0u, 45);
    FSHOT("f12_fight_swoop");
    finale_wait_move(&scene, BOSS_SHAKE, 900);
    scene_ticks(&scene, 0u, 60);
    FSHOT("f13_fight_skulls");
    finale_wait_move(&scene, BOSS_DIZZY, 900);
    scene_ticks(&scene, 0u, 20);
    FSHOT("f14_fight_dizzy");
    scene.game.finale.witch.round = scene.game.finale.witch.rounds - 1;
    scene.game.finale.witch.hits = BOSS_ROUND_HITS - 1;
    for (int i = 0; i < 90 && scene.game.finale.phase == FIN_FIGHT; i++) {
        scene.game.player.body.pos.x = scene.game.finale.witch.pos.x - 26.0f;
        scene.game.player.facing = FACING_RIGHT;
        scene_tick(&scene, i % 30 < 10 ? (BUTTON_JUMP | (i % 30 == 6 ? BUTTON_PUNCH : 0u)) : 0u);
    }
    finale_wait(&scene, FIN_WARNING, 400);
    scene_ticks(&scene, 0u, 130);
    FSHOT("f15_naughty_list");
    finale_talk_to(&scene, FIN_LEAVE);
    scene_ticks(&scene, 0u, 50);
    FSHOT("f16_witch_leaves");
    finale_wait(&scene, FIN_FREE, 400);
    finale_hit_cage(&scene, FIN_BREAK);
    scene_ticks(&scene, 0u, 8);
    FSHOT("f17a_cage_sparks");
    scene_ticks(&scene, 0u, 37);
    FSHOT("f17_cage_breaks");
    finale_wait(&scene, FIN_THANKS, 300);
    scene_ticks(&scene, 0u, 100);
    FSHOT("f18_santa_free");
    finale_talk_to(&scene, FIN_RUNS);
    scene_ticks(&scene, 0u, 30);
    FSHOT("f19_santa_runs");
    finale_wait(&scene, FIN_PASSAGE, 400);
    scene_ticks(&scene, 0u, 120);
    FSHOT("f20_passage_opens");
    game_free(&scene.game);

    ok = ok && finale_scene_at(&scene, "cold-cemetery", NULL);
    scene_ticks(&scene, 0u, 30);
    FSHOT("f21_cemetery_start");
    for (int i = 0; i < 700; i++) {
        scene.game.player.invulnerable_timer = 1.0f;
        scene_tick(&scene, BUTTON_RIGHT | ((i / 24) % 2 == 0 ? BUTTON_JUMP : 0u));
        if (i == 250) {
            FSHOT("f22_cemetery_walk");
        }
        if (i == 450) {
            FSHOT("f23_cemetery_walk2");
        }
    }
    FSHOT("f24_cemetery_walk3");
    game_free(&scene.game);

    ok = ok && finale_scene_at(&scene, "cold-cemetery", "witch-showdown");
    finale_walk_to(&scene, FIN_ARRIVE, 900);
    finale_wait(&scene, FIN_THREAT, 400);
    scene_ticks(&scene, 0u, 200);
    FSHOT("f24b_showdown_ah_you_again");
    finale_talk_to(&scene, FIN_FIGHT);
    finale_wait_move(&scene, BOSS_SUMMON, 600);
    scene_ticks(&scene, 0u, 150);
    scene.game.player.invulnerable_timer = 0.0f;
    FSHOT("f25_showdown_summons");
    finale_wait_move(&scene, BOSS_DIZZY, 1500);
    scene.game.player.invulnerable_timer = 0.0f;
    FSHOT("f26_showdown_dizzy");
    scene.game.finale.witch.round = scene.game.finale.witch.rounds - 1;
    scene.game.finale.witch.hits = BOSS_ROUND_HITS - 1;
    for (int i = 0; i < 120 && scene.game.finale.phase == FIN_FIGHT; i++) {
        scene.game.player.body.pos.x = scene.game.finale.witch.pos.x - 26.0f;
        scene.game.player.facing = FACING_RIGHT;
        scene.game.player.invulnerable_timer = 1.0f;
        scene_tick(&scene, i % 30 < 10 ? (BUTTON_JUMP | (i % 30 == 6 ? BUTTON_PUNCH : 0u)) : 0u);
    }
    finale_wait(&scene, FIN_CONCEDE, 600);
    scene.game.player.invulnerable_timer = 0.0f;
    scene_ticks(&scene, 0u, 120);
    FSHOT("f27_she_concedes");
    finale_talk_to(&scene, FIN_DEPART);
    scene_ticks(&scene, 0u, 50);
    FSHOT("f28_she_flees");
    finale_wait(&scene, FIN_SLEIGH_IN, 400);
    scene_ticks(&scene, 0u, 80);
    FSHOT("f29_santa_arrives");
    finale_wait(&scene, FIN_PRAISE, 400);
    scene_ticks(&scene, 0u, 130);
    FSHOT("f30_santa_praises");
    finale_talk_to(&scene, FIN_BOARD);
    scene_ticks(&scene, 0u, 30);
    FSHOT("f31_hopping_aboard");
    scene_ticks(&scene, 0u, 60);
    FSHOT("f32_aboard");
    finale_wait(&scene, FIN_AWAY, 300);
    scene_ticks(&scene, 0u, 70);
    FSHOT("f33_take_off");
    finale_wait(&scene, FIN_GIFT_TALK, 400);
    scene_ticks(&scene, 0u, 180);
    FSHOT("f34_grab_the_presents");
    finale_talk_to(&scene, FIN_RIDE);
    scene_ticks(&scene, BUTTON_PUNCH, 16);
    FSHOT("f35_throw_wind");
    scene_ticks(&scene, BUTTON_PUNCH, 200);
    FSHOT("f36_presents");
    finale_wait(&scene, FIN_FLY_OFF, 3000);
    scene_ticks(&scene, 0u, 80);
    FSHOT("f37_flying_off");
    finale_wait(&scene, FIN_THE_END, 400);
    scene_ticks(&scene, 0u, 150);
    FSHOT("f38_the_end_writing");
    scene_ticks(&scene, 0u, 300);
    FSHOT("f39_the_end");
    finale_wait(&scene, FIN_FADE, 400);
    scene_ticks(&scene, 0u, 60);
    FSHOT("f40_fading");
    finale_wait(&scene, FIN_DEDICATION, 300);
    scene_ticks(&scene, 0u, 300);
    FSHOT("f41_dedication");
    game_free(&scene.game);
    canvas_destroy(&canvas);
    return ok;
}

#undef FSHOT

#endif /* BERNIE_FINALE_SHOTS_H */
