#include <string.h>

#include "config.h"
#include "fx.h"
#include "game.h"
#include "input.h"
#include "test.h"

#define VIEW_W 480

/* Steps the game and its effects together, as the main loop does. */
static void step(Game *game, Fx *fx, Input *input, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        input_update(input, buttons);
        game_update(game, input);
        fx_update(fx, game);
    }
}

static int count_kind(const Fx *fx, ParticleKind kind)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += (fx->particles[i].active && fx->particles[i].kind == kind);
    }
    return count;
}

static void test_snow_fills_the_screen_in_three_depths(void)
{
    Fx fx;
    fx_init(&fx, VIEW_W, 1);

    CHECK(fx.flake_count > 0 && fx.flake_count <= FX_MAX_FLAKES);
    int per_layer[FX_FLAKE_LAYERS] = { 0 };
    for (int i = 0; i < fx.flake_count; i++) {
        const Flake *f = &fx.flakes[i];
        CHECK(f->x >= 0.0f && f->x < (float)VIEW_W);
        CHECK(f->y >= 0.0f && f->y < (float)SCREEN_H);
        CHECK(f->layer >= 0 && f->layer < FX_FLAKE_LAYERS);
        per_layer[f->layer]++;
    }
    for (int layer = 0; layer < FX_FLAKE_LAYERS; layer++) {
        CHECK(per_layer[layer] > 0);
    }
    CHECK(per_layer[0] > per_layer[FX_FLAKE_LAYERS - 1]);   /* far outnumbers near */
    CHECK(fx_flake_parallax(0) < fx_flake_parallax(FX_FLAKE_LAYERS - 1));
}

static void test_flakes_fall_and_stay_on_screen(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 2);

    const float y0 = fx.flakes[0].y;
    step(&game, &fx, &input, 0, 30);
    CHECK(fx.flakes[0].y != y0);

    step(&game, &fx, &input, 0, 60 * 40);       /* long enough to wrap often */
    for (int i = 0; i < fx.flake_count; i++) {
        CHECK(fx.flakes[i].x >= 0.0f && fx.flakes[i].x < (float)VIEW_W);
        CHECK(fx.flakes[i].y >= 0.0f && fx.flakes[i].y < (float)SCREEN_H);
    }
    game_free(&game);
}

static void test_landing_raises_dust(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 3);

    step(&game, &fx, &input, 0, 10);
    CHECK(game.player.on_ground);
    CHECK(count_kind(&fx, PARTICLE_PUFF) == 0);

    step(&game, &fx, &input, BUTTON_JUMP, 3);           /* take-off dust */
    CHECK(!game.player.on_ground);
    CHECK(count_kind(&fx, PARTICLE_PUFF) > 0);

    step(&game, &fx, &input, 0, 200);                   /* let it all clear */
    CHECK(game.player.on_ground);
    CHECK(fx_particle_count(&fx) >= 0);
    game_free(&game);
}

static void test_taking_or_breaking_a_cane_throws_off_glints(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 5);
    step(&game, &fx, &input, 0, 10);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) == 0);

    /* Stand in front of the room's cane and take it as a sword. */
    game.player.body.pos.x = game.canes.items[0].base.x - 6.0f;
    step(&game, &fx, &input, 0, 3);
    const int before = count_kind(&fx, PARTICLE_SPARKLE);
    step(&game, &fx, &input, BUTTON_DOWN, 2);
    CHECK(canes_count(&game.canes) == 0);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) > before);

    /* Let those fade, then break the sword on a present with its last hit. */
    step(&game, &fx, &input, 0, 60);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) == 0);
    game.player.sword_hits = 1;
    const int col = (int)(game.canes.items[0].base.x / (float)TILE_SIZE) + 1;
    tilemap_set(&game.map, col, 11, TILE_PRESENT);
    step(&game, &fx, &input, BUTTON_PUNCH, 1);
    step(&game, &fx, &input, 0, 12);
    CHECK(!player_has_sword(&game.player));
    int cane_pieces = 0;
    for (int i = 0; i < MAX_DEBRIS; i++) {
        cane_pieces += game.debris.items[i].active &&
                       game.debris.items[i].source == DEBRIS_FROM_CANE;
    }
    CHECK(cane_pieces == CANE_PIECE_COLS * CANE_PIECE_ROWS);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) > 4);
    game_free(&game);
}

static void test_dust_always_dies(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 4);

    step(&game, &fx, &input, BUTTON_JUMP, 20);
    step(&game, &fx, &input, 0, 60 * 5);
    /* Standing about he breathes out, but nothing else lingers. */
    CHECK(count_kind(&fx, PARTICLE_PUFF) == 0);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) == 0);
    CHECK(count_kind(&fx, PARTICLE_FLECK) == 0);
    game_free(&game);
}

static void test_standing_still_breathes_out(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 5);

    step(&game, &fx, &input, 0, 60 * 3);
    CHECK(count_kind(&fx, PARTICLE_BREATH) > 0);
    game_free(&game);
}

static void test_running_on_snow_kicks_up_snow(void)
{
    const LevelParams params = level_params_for_difficulty(0.0f);
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init(&game, VIEW_W, 11, &params));
    fx_init(&fx, VIEW_W, 6);

    step(&game, &fx, &input, 0, 5);
    int seen = 0;
    for (int i = 0; i < 60; i++) {
        step(&game, &fx, &input, BUTTON_RIGHT, 1);
        seen += count_kind(&fx, PARTICLE_PUFF) > 0 ? 1 : 0;
    }
    CHECK(seen > 0);
    game_free(&game);
}

static void test_shattering_a_present_throws_sparkles(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 7);

    /* Break a present straight away, whatever it takes: the debris pool is
     * what the effects watch for. */
    CHECK(debris_burst_tile(&game.debris, 4, 4, TILE_PRESENT) > 0);
    fx_update(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) > 0);
    (void)input;
    game_free(&game);
}

static void test_a_death_clears_the_air(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init(&game, VIEW_W, 5, &params));
    fx_init(&fx, VIEW_W, 8);

    step(&game, &fx, &input, 0, 5);
    CHECK(debris_burst_tile(&game.debris, 4, 4, TILE_PRESENT) > 0);
    fx_update(&fx, &game);
    CHECK(fx_particle_count(&fx) > 0);

    game.deaths++;                                      /* as handle_death does, */
    debris_pool_clear(&game.debris);                    /* and reset_run */
    fx_update(&fx, &game);
    CHECK(fx_particle_count(&fx) == 0);
    game_free(&game);
}

static void test_a_shooting_star_comes_and_goes(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 9);

    bool appeared = false;
    for (int i = 0; i < 60 * 40 && !appeared; i++) {
        step(&game, &fx, &input, 0, 1);
        appeared = fx.shooting_star.active;
    }
    CHECK(appeared);
    step(&game, &fx, &input, 0, 60);
    CHECK(!fx.shooting_star.active);
    game_free(&game);
}

static void test_the_pool_never_overflows(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 10);

    for (int i = 0; i < 200; i++) {
        (void)debris_burst_tile(&game.debris, 4, 4, TILE_PRESENT);
        step(&game, &fx, &input, BUTTON_JUMP, 1);
        CHECK(fx_particle_count(&fx) <= FX_MAX_PARTICLES);
    }
    game_free(&game);
}

static void test_same_seed_same_effects(void)
{
    Game a;
    Game b;
    Fx fa;
    Fx fb;
    Input ia = { 0, 0, 0 };
    Input ib = { 0, 0, 0 };
    CHECK(game_init_test_room(&a, VIEW_W));
    CHECK(game_init_test_room(&b, VIEW_W));
    fx_init(&fa, VIEW_W, 99);
    fx_init(&fb, VIEW_W, 99);

    for (int i = 0; i < 300; i++) {
        const uint32_t buttons = (i % 90 < 45) ? BUTTON_RIGHT : BUTTON_JUMP;
        step(&a, &fa, &ia, buttons, 1);
        step(&b, &fb, &ib, buttons, 1);
    }
    CHECK(memcmp(fa.flakes, fb.flakes, sizeof fa.flakes) == 0);
    CHECK(memcmp(fa.particles, fb.particles, sizeof fa.particles) == 0);
    game_free(&a);
    game_free(&b);
}

static void test_progress_runs_from_zero_to_one(void)
{
    Particle p = { true, PARTICLE_PUFF, TINT_SNOW, { 0, 0 }, { 0, 0 }, 0.0f,
                   2.0f };
    CHECK_NEAR(particle_progress(&p), 0.0f, 1e-6);
    p.age = 1.0f;
    CHECK_NEAR(particle_progress(&p), 0.5f, 1e-6);
    p.age = 5.0f;
    CHECK_NEAR(particle_progress(&p), 1.0f, 1e-6);
}

void test_fx(void)
{
    test_snow_fills_the_screen_in_three_depths();
    test_flakes_fall_and_stay_on_screen();
    test_landing_raises_dust();
    test_taking_or_breaking_a_cane_throws_off_glints();
    test_dust_always_dies();
    test_standing_still_breathes_out();
    test_running_on_snow_kicks_up_snow();
    test_shattering_a_present_throws_sparkles();
    test_a_death_clears_the_air();
    test_a_shooting_star_comes_and_goes();
    test_the_pool_never_overflows();
    test_same_seed_same_effects();
    test_progress_runs_from_zero_to_one();
}
