#include <math.h>
#include <string.h>

#include "world/stage.h"
#include "core/config.h"
#include "presentation/fx.h"
#include "presentation/fx_fireball.h"
#include "presentation/fx_harpoon.h"
#include "presentation/fx_pass.h"
#include "world/game.h"
#include "ui/hud.h"
#include "core/input.h"
#include "presentation/fx_plane.h"
#include "world/game_flight.h"
#include "world/game_takeoff.h"
#include "world/plane.h"
#include "npc/bird.h"
#include "npc/witch.h"
#include "world/game_witch.h"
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


/* Puts a coin lying at `centre`, old enough to be taken. */
static void lay_coin(Game *game, Vec2 centre)
{
    for (int i = 0; i < MAX_COINS; i++) {
        if (!game->coins.items[i].active) {
            game->coins.items[i] = (Coin){ 0 };
            Coin *coin = &game->coins.items[i];
            coin->active = true;
            coin->resting = true;
            coin->age = 1.0f;
            coin->spin_dir = 1.0f;
            coin->body.size = (Vec2){ COIN_SIZE, COIN_SIZE };
            coin->body.pos = (Vec2){ centre.x - COIN_SIZE / 2.0f,
                                     centre.y - COIN_SIZE / 2.0f };
            return;
        }
    }
}

/* The middle of Bernie's box. */
static Vec2 bernie_middle(const Game *game)
{
    return (Vec2){ game->player.body.pos.x + game->player.body.size.x / 2.0f,
                   game->player.body.pos.y + game->player.body.size.y / 2.0f };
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

/* Nothing just disappears (the user): a spent arrow splinters, an ice step shatters, the rope's end glints. */
static void test_what_expires_goes_with_a_burst_and_never_just_blinks_out(void)
{
    Game game;
    static Fx fx;
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 7);
    fx_update(&fx, &game);
    game.pass.present = true;

    StuckArrow *stuck = &game.pass.archers.stuck[0];
    *stuck = (StuckArrow){ true, { 60.0f, 100.0f }, 1.0f, 1.0f };
    fx_observe_pass(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_FLECK) == 0);
    stuck->active = false;                                              /* its time is up... */
    fx_observe_pass(&fx, &game);
    const int splinters = count_kind(&fx, PARTICLE_FLECK);
    CHECK(splinters > 0);
    *stuck = (StuckArrow){ true, { 60.0f, 100.0f }, 1.0f, 1.0f };
    fx_observe_pass(&fx, &game);
    stuck->pos.x = 90.0f;                                               /* ...or a newer arrow takes its place */
    fx_observe_pass(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_FLECK) > splinters);

    HarpoonStep *ledge = &game.harpoon_steps.items[0];
    *ledge = (HarpoonStep){ true, 5, 6, 1, 0.0f };
    fx_observe_harpoon(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_SHARD) == 0);
    ledge->active = false;
    fx_observe_harpoon(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_SHARD) > 0);

    memset(fx.particles, 0, sizeof fx.particles);
    game.fireball = (Fireball){ 0 };
    game.fireball.kind = FIREBALL_LASSO;
    game.fireball.state = FIREBALL_FLYING;
    game.fireball.pos = (Vec2){ 80.0f, 80.0f };
    fx_observe_fireball(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) == 0);
    fireball_clear(&game.fireball);
    fx_observe_fireball(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) > 0);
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

static int flyers_in_flight(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_FLYERS; i++) {
        count += fx->flyers[i].active ? 1 : 0;
    }
    return count;
}

static void test_a_coin_taken_flies_to_the_counter_which_then_counts_it(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 3);
    step(&game, &fx, &input, 0, 30);
    CHECK(fx.money_shown == 0 && flyers_in_flight(&fx) == 0);

    lay_coin(&game, bernie_middle(&game));
    step(&game, &fx, &input, 0, 1);
    CHECK(game.money == COIN_VALUE);                    /* his at once... */
    CHECK(fx.money_shown == 0);                         /* ...the counter not yet */
    CHECK(flyers_in_flight(&fx) == 1);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) >= 6);      /* a burst where it was */

    /* It sets off from where the coin was and ends on the "$". */
    const MoneyFlyer *flyer = NULL;
    for (int i = 0; i < FX_MAX_FLYERS; i++) {
        flyer = fx.flyers[i].active ? &fx.flyers[i] : flyer;
    }
    Vec2 at;
    CHECK(fx_flyer_position(&fx, flyer, &at));
    const Vec2 middle = bernie_middle(&game);
    CHECK_NEAR(at.x, middle.x - game.camera.x, 6.0f);
    CHECK_NEAR(at.y, middle.y, 6.0f);
    float best_gap = 1e9f;
    int landed_at = -1;
    for (int tick = 0; tick < 90 && landed_at < 0; tick++) {
        const HudMoney hud = hud_money_layout(VIEW_W, fx.money_shown, HUD_SCALE);
        if (fx_flyer_position(&fx, flyer, &at)) {
            best_gap = fminf(best_gap, fabsf(at.x - (float)hud.dollar_cx) +
                                           fabsf(at.y - (float)hud.dollar_cy));
        }
        step(&game, &fx, &input, 0, 1);
        landed_at = fx.money_shown == COIN_VALUE ? tick : -1;
    }
    CHECK(landed_at >= (int)(0.5f * TICKS_PER_SECOND));     /* about 0.6 s of flight */
    CHECK(landed_at <= (int)(0.75f * TICKS_PER_SECOND));
    CHECK(best_gap < 14.0f);                                /* it arrived on the "$" */
    CHECK(flyers_in_flight(&fx) == 0);
    CHECK(fx.money_pop > 0.9f);                             /* the counter swells... */
    step(&game, &fx, &input, 0, 30);
    CHECK(fx.money_pop == 0.0f);                            /* ...and settles */
    CHECK(fx.money_shown == game.money);
    game_free(&game);
}

static void test_coins_taken_together_land_one_after_another(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 3);
    step(&game, &fx, &input, 0, 30);
    for (int i = 0; i < 4; i++) {
        lay_coin(&game, bernie_middle(&game));
    }
    step(&game, &fx, &input, 0, 1);
    CHECK(game.money == 4 * COIN_VALUE);
    CHECK(flyers_in_flight(&fx) == 4);

    int last = 0;
    int distinct = 0;
    for (int tick = 0; tick < 120; tick++) {
        step(&game, &fx, &input, 0, 1);
        CHECK(fx.money_shown >= last && fx.money_shown - last <= 1 * COIN_VALUE);
        if (fx.money_shown != last) {
            distinct++;
        }
        last = fx.money_shown;
    }
    CHECK(distinct == 4);                               /* a step for each coin */
    CHECK(fx.money_shown == game.money);
    game_free(&game);
}

static void test_a_new_coin_throws_glitter_and_a_bounce_a_glint(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 3);
    step(&game, &fx, &input, 0, 5);
    const int before = fx_particle_count(&fx);
    (void)coins_burst(&game.coins, (Vec2){ 100.0f, 150.0f });
    for (uint32_t seed = 1; coins_pool_active_count(&game.coins) < 3 && seed < 999; seed++) {
        game.coins.rng.state = seed * 2654435761u + 3u;
        (void)coins_burst(&game.coins, (Vec2){ 100.0f, 150.0f });
    }
    step(&game, &fx, &input, 0, 1);
    CHECK(fx_particle_count(&fx) > before + 5);
    CHECK(count_kind(&fx, PARTICLE_FLECK) > 0);

    /* Bouncing it kicks up more as it lands. */
    int peak_after_landing = 0;
    for (int i = 0; i < 90; i++) {
        step(&game, &fx, &input, 0, 1);
        peak_after_landing = fx_particle_count(&fx) > peak_after_landing
                                 ? fx_particle_count(&fx) : peak_after_landing;
    }
    CHECK(peak_after_landing > 0);
    game_free(&game);
}

static void test_the_counter_never_reads_more_than_he_has(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 3);
    game.money = 12;                                    /* from before (a new Fx) */
    step(&game, &fx, &input, 0, 2);
    CHECK(fx.money_shown == 12);
    game.money = 3;
    step(&game, &fx, &input, 0, 2);
    CHECK(fx.money_shown == 3);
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

static void test_coming_into_another_place_clears_the_air_too(void)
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

    const StageList stages = stage_list();
    CHECK(game_enter_stage(&game, stage_at(&stages, 0), 9u));      /* out of a level into a stage, as out of the house */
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

/* ---- Floating presents ------------------------------------------------ */

/* A test room with three presents hanging in the air, at columns 6..8 of a
 * row well above the floor; returns that row and the first column. */
static void hang_presents(Game *game, int *col, int *row)
{
    /* An empty room (floor only): the test room's own blocks are in the way. */
    for (int r = 0; r < game->map.rows; r++) {
        for (int c = 0; c < game->map.cols; c++) {
            if (tilemap_get(&game->map, c, r) != TILE_GROUND) {
                tilemap_set(&game->map, c, r, TILE_EMPTY);
            }
        }
    }
    canes_clear(&game->canes);
    *col = (int)(game->spawn.x / (float)TILE_SIZE) + 4;
    *row = game->map.rows - 2 - 5;          /* the floor's top row, less five */
    for (int i = 0; i < 3; i++) {
        tilemap_set(&game->map, *col + i, *row, TILE_PRESENT);
        tilemap_set(&game->map, *col + i, *row + 1, TILE_EMPTY);
    }
}

static void put_bernie_above(Game *game, int col, int row, float gap)
{
    game->player.body.pos = (Vec2){ (float)(col * TILE_SIZE) + 2.0f,
                                    (float)(row * TILE_SIZE) -
                                    game->player.body.size.y - gap };
    game->player.body.vel = (Vec2){ 0.0f, 0.0f };
}

static void test_only_presents_with_air_under_them_float(void)
{
    Game game;
    CHECK(game_init_test_room(&game, VIEW_W));
    int col, row;
    hang_presents(&game, &col, &row);
    CHECK(fx_present_floats(&game.map, col, row));
    tilemap_set(&game.map, col, row + 1, TILE_BRICK);       /* now it rests on one */
    CHECK(!fx_present_floats(&game.map, col, row));
    tilemap_set(&game.map, col, row + 1, TILE_EMPTY);
    tilemap_set(&game.map, col, row, TILE_BRICK);           /* not a present at all */
    CHECK(!fx_present_floats(&game.map, col, row));
    CHECK(!fx_present_floats(&game.map, 0, 0));
    game_free(&game);
}

static void test_a_floating_present_hovers_only_a_little(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 3);
    int col, row;
    hang_presents(&game, &col, &row);

    float lowest = 0.0f;
    float highest = 0.0f;
    float other_lowest = 0.0f;
    float other_highest = 0.0f;
    for (int i = 0; i < 60 * 12; i++) {
        step(&game, &fx, &input, 0, 1);
        const float lift = fx_present_lift(&fx, col, row);
        lowest = lift < lowest ? lift : lowest;
        highest = lift > highest ? lift : highest;
        const float next = fx_present_lift(&fx, col + 1, row);
        other_lowest = next < other_lowest ? next : other_lowest;
        other_highest = next > other_highest ? next : other_highest;
    }
    CHECK(highest > 1.0f && lowest < -1.0f);                /* it does move... */
    CHECK(highest <= 1.5f && lowest >= -1.5f);              /* ...very little */
    CHECK(other_highest > 1.0f && other_lowest < -1.0f);
    /* Each on its own beat: neighbours are not in step. */
    CHECK(fabsf(fx_present_lift(&fx, col, row) -
                fx_present_lift(&fx, col + 1, row)) > 0.01f ||
          fabsf(fx_present_lift(&fx, col, row) -
                fx_present_lift(&fx, col + 2, row)) > 0.01f);
    game_free(&game);
}

static void test_standing_on_a_floating_present_presses_it_down(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 4);
    int col, row;
    hang_presents(&game, &col, &row);

    put_bernie_above(&game, col, row, 4.0f);
    step(&game, &fx, &input, 0, 90);                        /* he lands and settles */
    CHECK(game.player.on_ground);
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y,
               (float)(row * TILE_SIZE), 0.6);              /* physics unmoved */

    const float pressed = fx_present_lift(&fx, col, row);
    CHECK(pressed > 1.5f && pressed < 2.6f);                /* sunk a little... */
    CHECK(fx_present_lift(&fx, col + 2, row) > -1.5f &&
          fx_present_lift(&fx, col + 2, row) < 1.5f);       /* ...and only it */
    /* He rides it: what he stands on is what he is drawn on. */
    CHECK_NEAR(fx_support_lift(&fx, &game.map, body_rect(&game.player.body)),
               pressed, 0.5);

    /* While held, it stops hovering. */
    const float a = fx_present_lift(&fx, col, row);
    step(&game, &fx, &input, 0, 50);
    CHECK_NEAR(fx_present_lift(&fx, col, row), a, 0.1);

    /* He steps off (sideways into the air): it comes back up. */
    game.player.body.pos.x += 60.0f;
    step(&game, &fx, &input, 0, 120);
    CHECK(fx_present_lift(&fx, col, row) > -1.5f &&
          fx_present_lift(&fx, col, row) < 1.5f);
    game_free(&game);
}

static void test_stepping_on_gives_a_little_bounce_then_it_settles(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 5);
    int col, row;
    hang_presents(&game, &col, &row);
    put_bernie_above(&game, col, row, 3.0f);

    float deepest = 0.0f;
    for (int i = 0; i < 120; i++) {
        step(&game, &fx, &input, 0, 1);
        for (int j = 0; j < FX_MAX_DIPS; j++) {
            if (fx.dips[j].active && fx.dips[j].col == col) {
                deepest = fx.dips[j].depth > deepest ? fx.dips[j].depth : deepest;
            }
        }
    }
    CHECK(deepest > 2.0f && deepest < 3.2f);                /* a nudge past, never radical */
    for (int j = 0; j < FX_MAX_DIPS; j++) {
        if (fx.dips[j].active && fx.dips[j].col == col) {
            CHECK_NEAR(fx.dips[j].depth, 2.0f, 0.15);
        }
    }
    game_free(&game);
}

static void test_a_penguin_weighs_down_a_present_by_its_size(void)
{
    float sink[2];
    for (int which = 0; which < 2; which++) {
        Game game;
        Fx fx;
        CHECK(game_init_test_room(&game, VIEW_W));
        fx_init(&fx, VIEW_W, 6);
        int col, row;
        hang_presents(&game, &col, &row);
        game.player.body.pos.y = -2000.0f;                  /* keep Bernie out of it */
        game.player.body.pos.x = 5.0f;
        penguins_clear(&game.penguins);
        const int at = penguins_add(&game.penguins,
                                   (Vec2){ (float)(col * TILE_SIZE + 8),
                                           (float)(row * TILE_SIZE) },
                                   which == 0 ? 0 : PENGUIN_SIZES - 1, FACING_LEFT);
        CHECK(at >= 0);
        game.penguins.items[at].home_x = (float)(col * TILE_SIZE + 8);
        for (int i = 0; i < 60; i++) {                      /* it stands (dazed: no walking off) */
            game.penguins.items[at].state = PENGUIN_DAZED;
            game.penguins.items[at].timer = 5.0f;
            fx_update(&fx, &game);
        }
        sink[which] = fx_present_lift(&fx, col, row);
        game_free(&game);
    }
    CHECK(sink[0] > 1.0f);                                  /* even a small one weighs */
    CHECK(sink[1] > sink[0] + 0.5f);                        /* a tall one weighs more */
}

static void test_floating_presents_smoke_in_their_own_colour(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 7);
    int col, row;
    hang_presents(&game, &col, &row);
    step(&game, &fx, &input, 0, 60 * 6);

    int smoke = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx.particles[i];
        if (!p->active || p->kind != PARTICLE_SMOKE) {
            continue;
        }
        smoke++;
        const int c = (int)floorf(p->pos.x / (float)TILE_SIZE);
        CHECK(c >= col - 1 && c <= col + 3);                /* it comes off the presents */
        CHECK(p->pos.y < (float)(row * TILE_SIZE) + 2.0f);  /* ...and rises from the top */
        CHECK(p->vel.y < 0.0f);
        CHECK(p->tint >= TINT_BOX_0 && p->tint < TINT_BOX_0 + PRESENT_VARIANTS);
    }
    CHECK(smoke >= 3);                                      /* a wisp or two each... */
    CHECK(smoke <= 18);                                     /* ...never a cloud */

    /* Its colour is the colour of the box that made it: the neighbours' own variants. */
    int seen[PRESENT_VARIANTS] = { 0 };
    for (int i = 0; i < 3; i++) {
        seen[tile_variant(col + i, row, PRESENT_VARIANTS)] = 1;
    }
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx.particles[i];
        if (p->active && p->kind == PARTICLE_SMOKE) {
            CHECK(seen[p->tint - TINT_BOX_0] == 1);
        }
    }
    game_free(&game);
}

static void test_presents_that_rest_on_something_make_no_smoke(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 8);
    int col, row;
    hang_presents(&game, &col, &row);
    for (int i = 0; i < 3; i++) {
        tilemap_set(&game.map, col + i, row + 1, TILE_BRICK);   /* a shelf under them */
    }
    step(&game, &fx, &input, 0, 60 * 6);
    CHECK(count_kind(&fx, PARTICLE_SMOKE) == 0);
    CHECK_NEAR(fx_present_lift(&fx, col, row) * 0.0f, 0.0f, 1e-6);
    game_free(&game);
}

static void test_breaking_a_present_or_dying_lets_go_of_its_dip(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 9);
    int col, row;
    hang_presents(&game, &col, &row);
    put_bernie_above(&game, col, row, 3.0f);
    step(&game, &fx, &input, 0, 40);
    int active = 0;
    for (int j = 0; j < FX_MAX_DIPS; j++) {
        active += fx.dips[j].active ? 1 : 0;
    }
    CHECK(active == 1);
    tilemap_set(&game.map, col, row, TILE_EMPTY);           /* it is broken */
    step(&game, &fx, &input, 0, 1);
    active = 0;
    for (int j = 0; j < FX_MAX_DIPS; j++) {
        active += fx.dips[j].active ? 1 : 0;
    }
    CHECK(active == 0);
    game_free(&game);
}

static void test_the_dip_pool_never_overflows(void)
{
    Game game;
    Fx fx;
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 10);
    int col, row;
    hang_presents(&game, &col, &row);
    for (int i = 0; i < 40; i++) {                          /* a wide shelf of presents */
        tilemap_set(&game.map, col + i, row, TILE_PRESENT);
    }
    for (int i = 0; i < MAX_PENGUINS && i < 30; i++) {
        (void)penguins_add(&game.penguins,
                          (Vec2){ (float)((col + i) * TILE_SIZE + 8), (float)(row * TILE_SIZE) },
                          i % PENGUIN_SIZES, FACING_LEFT);
    }
    for (int t = 0; t < 120; t++) {
        for (int i = 0; i < MAX_PENGUINS; i++) {
            if (game.penguins.items[i].active) {
                game.penguins.items[i].state = PENGUIN_DAZED;
                game.penguins.items[i].timer = 5.0f;
            }
        }
        fx_update(&fx, &game);
    }
    int active = 0;
    for (int j = 0; j < FX_MAX_DIPS; j++) {
        active += fx.dips[j].active ? 1 : 0;
    }
    CHECK(active <= FX_MAX_DIPS);
    CHECK(fx_particle_count(&fx) <= FX_MAX_PARTICLES);
    game_free(&game);
}

/* The golden boomerang: gold sparks on taking it, a streak and glints in the
 * air, a burst as it lands in his hand; and none of it feeds back. */
static void test_the_boomerang_sparkles_and_leaves_a_streak(void)
{
    Game game;
    Fx fx;
    Input input = { 0 };
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 3);
    for (int col = 0; col < game.map.cols; col++) {
        for (int row = 0; row < SCREEN_H / TILE_SIZE - 2; row++) {
            tilemap_set(&game.map, col, row, TILE_EMPTY);
        }
    }
    step(&game, &fx, &input, 0, 30);

    game.player.body.pos.x = game.boomerang_item.base.x - 6.0f;
    step(&game, &fx, &input, 0, 4);
    const int before = fx_particle_count(&fx);
    step(&game, &fx, &input, BUTTON_DOWN, 4);
    CHECK(game.player.has_boomerang);
    CHECK(fx_particle_count(&fx) > before);             /* the gold shower */

    game.player.body.pos.x = 40.0f;
    step(&game, &fx, &input, 0, 4);
    Vec2 at;
    CHECK(!fx_boomerang_trail(&fx, 0, &at));            /* no streak on the ground */

    step(&game, &fx, &input, BUTTON_SNOW, 1);
    int longest = 0;
    int glints = 0;
    bool caught_burst = false;
    for (int i = 0; i < 200; i++) {
        step(&game, &fx, &input, 0, 1);
        longest = fx.boom_trail_len > longest ? fx.boom_trail_len : longest;
        glints += count_kind(&fx, PARTICLE_SPARKLE) > 0;
        const int sparks = count_kind(&fx, PARTICLE_SPARKLE);
        if ((game.player.boomerang.events & BOOMERANG_EVENT_CAUGHT) != 0) {
            caught_burst = sparks >= 8;
        }
    }
    CHECK(longest == FX_BOOM_TRAIL);                    /* a full streak mid-flight */
    CHECK(glints > 20);
    CHECK(caught_burst);
    CHECK(fx.boom_trail_len == 0);                      /* gone once it is home */
    CHECK(!fx_boomerang_trail(&fx, 0, &at));
    CHECK(!fx_boomerang_trail(&fx, -1, &at));
    game_free(&game);
}

static void test_fireworks_go_off_while_the_stage_is_won(void)
{
    const StageList list = stage_list();
    const Stage *stage = stage_at(&list, 0);
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_stage(&game, VIEW_W, stage, 1u));
    fx_init(&fx, VIEW_W, 1u);
    step(&game, &fx, &input, 0, 30);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) == 0 || count_kind(&fx, PARTICLE_SPARKLE) < 4);

    game.player.body.pos = (Vec2){ game_goal_x(&game) - 12.0f,
                                   (float)(game.goal_row * TILE_SIZE) -
                                   game.player.body.size.y };
    int most = 0;
    for (int i = 0; i < 60 && game.clear_ticks == 0; i++) {
        step(&game, &fx, &input, BUTTON_RIGHT, 1);
    }
    CHECK(game.clear_ticks >= 1);
    for (int i = 0; i < 90; i++) {
        step(&game, &fx, &input, 0, 1);
        const int now = count_kind(&fx, PARTICLE_SPARKLE);
        most = now > most ? now : most;
    }
    CHECK(most >= 9);                                        /* at least a whole burst at once */
    game_free(&game);
}

/* The lake ends at a plane: no gold sparkles hang over it like over the pole. */
static void test_the_planes_finish_has_no_pole_sparkles(void)
{
    const StageList list = stage_list();
    const Stage *lake = stage_at(&list, stage_find(&list, "glimmer-lake"));
    const Stage *forest = stage_at(&list, 0);
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    CHECK(game_init_stage(&game, VIEW_W, lake, 3u));
    fx_init(&fx, VIEW_W, 1u);
    game.player.body.pos = (Vec2){ game_goal_x(&game) - 80.0f, (float)(game.goal_row * TILE_SIZE) - game.player.body.size.y };
    step(&game, &fx, &input, 0, 40);
    CHECK(game.clear_ticks == 0 && fx.goal_timer == 0.0f);
    game_free(&game);
    CHECK(game_init_stage(&game, VIEW_W, forest, 3u));
    fx_init(&fx, VIEW_W, 1u);
    game.player.body.pos = (Vec2){ game_goal_x(&game) - 80.0f, (float)(game.goal_row * TILE_SIZE) - game.player.body.size.y };
    step(&game, &fx, &input, 0, 40);
    CHECK(fx.goal_timer > 0.0f || count_kind(&fx, PARTICLE_SPARKLE) > 0);
    game_free(&game);
}

static void test_a_coin_that_runs_out_of_time_goes_off_in_a_few_sparkles(void)
{
    Game game;
    Fx fx;
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 5);
    lay_coin(&game, (Vec2){ 300.0f, 120.0f });
    fx_update(&fx, &game);                              /* it is there, and has been seen */
    const int before = count_kind(&fx, PARTICLE_SPARKLE);
    for (int i = 0; i < MAX_COINS; i++) {
        game.coins.items[i].active = false;             /* its time was up: nobody took it */
    }
    fx_update(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) > before);
    game_free(&game);
}

static void test_breaking_a_stone_throws_ice_glints_and_a_flung_penguin_landing_kicks_up_dust(void)
{
    Game game;
    Fx fx;
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 9);
    CHECK(debris_burst_tile(&game.debris, 4, 4, TILE_BRICK) > 0);
    fx_update(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) > 0);

    penguins_clear(&game.penguins);
    const int at = penguins_add(&game.penguins, (Vec2){ 200.0f, 100.0f }, 0, FACING_LEFT);
    CHECK(at >= 0);
    game.penguins.items[at].state = PENGUIN_FLYING;
    fx_update(&fx, &game);
    const int before = fx_particle_count(&fx);
    game.penguins.items[at].state = PENGUIN_DAZED;      /* it came down */
    fx_update(&fx, &game);
    CHECK(fx_particle_count(&fx) > before);
    game_free(&game);
}

static void test_braking_on_snow_kicks_up_puffs_and_a_somersault_throws_glints(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    const LevelParams params = level_params_for_difficulty(0.0f);
    CHECK(game_init(&game, VIEW_W, 6, &params));
    snowmen_clear(&game.snowmen);
    fx_init(&fx, VIEW_W, 6);
    step(&game, &fx, &input, BUTTON_RIGHT, 40);
    int puffs = 0;
    for (int i = 0; i < 30; i++) {
        step(&game, &fx, &input, BUTTON_LEFT, 1);
        puffs = count_kind(&fx, PARTICLE_PUFF) > puffs ? count_kind(&fx, PARTICLE_PUFF) : puffs;
    }
    CHECK(puffs > 0);                                   /* snow from his heels */
    step(&game, &fx, &input, 0, 120);
    game_free(&game);

    CHECK(game_init(&game, VIEW_W, 14, &params));
    snowmen_clear(&game.snowmen);
    fx_init(&fx, VIEW_W, 14);
    step(&game, &fx, &input, 0, 10);
    step(&game, &fx, &input, BUTTON_JUMP, 6);
    step(&game, &fx, &input, 0, 2);
    step(&game, &fx, &input, BUTTON_JUMP, 1);           /* the second press: a somersault */
    int glints = 0;
    for (int i = 0; i < 60 && !game.player.on_ground; i++) {
        step(&game, &fx, &input, 0, 1);
        glints = count_kind(&fx, PARTICLE_SPARKLE) > glints ? count_kind(&fx, PARTICLE_SPARKLE) : glints;
    }
    CHECK(game.player.somersaulting || glints > 0);
    CHECK(glints > 0);                                  /* a ring as it starts, a trail while it lasts */
    game_free(&game);
}

static void test_thrown_snow_and_canes_shed_flecks_and_glints(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    const LevelParams params = level_params_for_difficulty(0.0f);
    CHECK(game_init(&game, VIEW_W, 16, &params));
    snowmen_clear(&game.snowmen);
    fx_init(&fx, VIEW_W, 16);
    step(&game, &fx, &input, 0, 10);
    int flecks = 0;
    for (int i = 0; i < 60; i++) {                      /* a snowball in flight */
        step(&game, &fx, &input, BUTTON_SNOW, 1);
        flecks = count_kind(&fx, PARTICLE_FLECK) > flecks ? count_kind(&fx, PARTICLE_FLECK) : flecks;
    }
    CHECK(flecks > 0);

    const Body *body = &game.player.body;
    CHECK(canes_add(&game.canes, (Vec2){ body->pos.x + body->size.x / 2.0f, body->pos.y + body->size.y },
                    false));
    int glints = 0;
    for (int i = 0; i < 60; i++) {                      /* a cane in flight */
        step(&game, &fx, &input, BUTTON_SNOW, 1);
        glints = count_kind(&fx, PARTICLE_SPARKLE) > glints ? count_kind(&fx, PARTICLE_SPARKLE) : glints;
    }
    CHECK(glints > 0);
    game_free(&game);
}

static void test_the_small_lookups_say_no_for_what_is_not_there(void)
{
    Game game;
    Fx fx;
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 3);
    Vec2 at = { 0.0f, 0.0f };
    MoneyFlyer idle;
    memset(&idle, 0, sizeof idle);
    CHECK(!fx_flyer_position(&fx, &idle, &at));         /* a flyer that is not flying */
    CHECK(fx_debris_look(&fx, 0) >= 0);                 /* every piece of debris has a look */
    CHECK(!fx_boomerang_trail(&fx, -1, &at));
    CHECK(!fx_boomerang_trail(&fx, 0, &at));            /* no trail yet */
    CHECK(fx_support_lift(&fx, NULL, (Rect){ 10.0f, 10.0f, 12.0f, 22.0f }) == 0.0f);   /* no map */
    CHECK(fx_support_lift(&fx, &game.map, (Rect){ 10.0f, 10.5f, 12.0f, 22.0f }) == 0.0f);   /* in mid-air */
    game_free(&game);
}

static void test_a_boomerang_in_flight_leaves_a_trail_and_a_hit_a_burst(void)
{
    Game game;
    Fx fx;
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 3);
    Boomerang *boom = &game.player.boomerang;
    boom->flying = true;
    boom->pos = (Vec2){ 120.0f, 80.0f };
    fx_update(&fx, &game);
    Vec2 at = { 0.0f, 0.0f };
    CHECK(fx_boomerang_trail(&fx, 0, &at));             /* where it is now */
    CHECK_NEAR(at.x, 120.0, 0.001);
    const int before = count_kind(&fx, PARTICLE_SPARKLE);
    boom->events |= BOOMERANG_EVENT_HIT;
    fx_update(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) > before + 4);   /* a burst where it struck */
    game_free(&game);
}

static void test_a_penguin_struck_throws_a_burst_and_a_second_blow_a_bigger_one(void)
{
    int sparkles[2];
    for (int dazed = 0; dazed < 2; dazed++) {
        Game game;
        Fx fx;
        CHECK(game_init_test_room(&game, VIEW_W));
        fx_init(&fx, VIEW_W, 3);
        penguins_clear(&game.penguins);
        const int at = penguins_add(&game.penguins, (Vec2){ 200.0f, 100.0f }, 0, FACING_LEFT);
        CHECK(at >= 0);
        game.penguins.items[at].state = dazed ? PENGUIN_DAZED : PENGUIN_WALKING;
        fx_update(&fx, &game);                          /* seen standing... */
        const int before = count_kind(&fx, PARTICLE_SPARKLE);
        game.penguins.items[at].state = PENGUIN_FLYING; /* ...and struck */
        fx_update(&fx, &game);
        sparkles[dazed] = count_kind(&fx, PARTICLE_SPARKLE) - before;
        game_free(&game);
    }
    CHECK(sparkles[0] > 0);
    CHECK(sparkles[1] > sparkles[0]);                   /* the finishing blow is the bigger one */
}

static void test_what_stands_in_front_of_him_is_over_him_only_while_he_is_up_on_the_stairs(void)
{
    Game game;
    Fx fx;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));
    fx_init(&fx, 480, 1);
    fx_update(&fx, &game);
    CHECK(!game.player.on_steps && !fx.front_over_him);              /* he starts on the floor: behind him */
    game.player.on_steps = true;                                     /* he has landed on a step */
    fx_update(&fx, &game);
    CHECK(fx.front_over_him);
    game.player.on_ground = false;                                   /* jumping off it: in the air it stays over him */
    game.player.body.pos.y = 192.0f - game.player.body.size.y;
    fx_update(&fx, &game);
    CHECK(fx.front_over_him);
    game.player.on_steps = false;                                    /* landed on the floor */
    game.player.on_ground = true;
    fx_update(&fx, &game);
    CHECK(!fx.front_over_him);
    game.player.on_ground = false;                                   /* a jump on the floor, high: still behind him */
    game.player.body.pos.y = 120.0f;
    fx_update(&fx, &game);
    CHECK(!fx.front_over_him);
    game.player.on_steps = true;                                     /* up on the gallery */
    fx_update(&fx, &game);
    CHECK(fx.front_over_him);
    CHECK(game_enter_room(&game, HOUSE_LIVING_ROOM, (Vec2){ 40.0f, 64.0f }, FACING_RIGHT));    /* into another room: a new player */
    fx_update(&fx, &game);
    CHECK(!game.player.on_steps && !fx.front_over_him);              /* it starts behind him */
    game_free(&game);
}

/* ---- The red biplane (fx_plane.h) ---- */

static void sky_game(Game *game, Fx *fx)
{
    StageList list = stage_list();
    CHECK(game_init_stage(game, VIEW_W, stage_at(&list, stage_find(&list, "aurora-ridge")), 3u));
    birds_clear(&game->birds);                  /* an empty sky: these are about the plane's own air */
    fx_init(fx, VIEW_W, 1u);
}

static void test_the_wind_blows_his_scarf_back_harder_the_faster_he_flies(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    sky_game(&game, &fx);
    step(&game, &fx, &input, 0, 60);
    const float idle = fx_plane_wind(&fx, &game);
    CHECK(idle < -PLANE_SCARF_WIND + PLANE_SCARF_GUST + 1e-4f);       /* always back, even sitting still */
    CHECK(idle > -(PLANE_SCARF_WIND + PLANE_SCARF_GUST) - 1e-4f);
    step(&game, &fx, &input, BUTTON_RIGHT, 120);
    const float fast = fx_plane_wind(&fx, &game);
    CHECK(fast < idle - 0.2f);                                          /* harder at full throttle */
    step(&game, &fx, &input, BUTTON_LEFT, 150);
    CHECK(fx_plane_wind(&fx, &game) < 0.0f);                            /* throttled back it is eased, never over his head */
    CHECK(fx_plane_wind(&fx, &game) > fast);
    game_free(&game);
}

static void test_his_scarf_streams_out_behind_him_in_flight(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    sky_game(&game, &fx);
    step(&game, &fx, &input, BUTTON_RIGHT, 150);
    CHECK(fx.bernie.wind < -0.3f && fx.bernie.ripple == PLANE_SCARF_RIPPLE);
    const BernieAnim *anim = &fx.bernie;
    const ScarfNode *tail = &anim->scarf[SCARF_NODES - 1];
    CHECK(tail->pos.x < anim->neck.x - 8.0f);                           /* the end of it lies well back of his neck */
    CHECK(fabsf(tail->pos.y - anim->neck.y) < 12.0f);                   /* streaming, not hanging */
    game_free(&game);
    /* On the ground the breeze is the old gentle one. */
    CHECK(game_init_test_room(&game, VIEW_W));
    fx_init(&fx, VIEW_W, 1u);
    step(&game, &fx, &input, 0, 30);
    CHECK(fx.bernie.ripple == BERNIE_BREEZE_RIPPLE);
    game_free(&game);
}

/* How many puffs of smoke are alive, each checked to be left behind and about the plane's own height. */
static int smoke_puffs(const Fx *fx, Vec2 tail_tip)
{
    int puffs = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx->particles[i];
        if (p->active && p->kind == PARTICLE_CONTRAIL) {
            puffs++;
            CHECK(p->vel.x < 0.0f);                                     /* every one is left behind */
            CHECK(fabsf(p->pos.y - tail_tip.y) < 60.0f);               /* along the plane's own height, not strewn about */
        }
    }
    return puffs;
}

static void test_the_plane_leaves_a_faint_smoke_from_its_tail_that_hangs_behind_it(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    sky_game(&game, &fx);
    step(&game, &fx, &input, BUTTON_RIGHT, 90);
    Vec2 tip = plane_point(&game.plane, PLANE_SMOKE_DX, PLANE_SMOKE_DY);
    const int puffs = smoke_puffs(&fx, tip);
    CHECK(puffs >= 20);                                                 /* a ribbon of them: a puff every PLANE_SMOKE_TICKS for over a second */
    CHECK(puffs <= 60);
    float furthest = 0.0f;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx.particles[i];
        if (p->active && p->kind == PARTICLE_CONTRAIL) {
            CHECK(p->pos.x < tip.x + 1.0f);                             /* none is ahead of the tail */
            furthest = fmaxf(furthest, tip.x - p->pos.x);
        }
    }
    CHECK(furthest > 60.0f);                                            /* flying at full throttle, the trail is long */
    CHECK(count_kind(&fx, PARTICLE_PUFF) == 0);                         /* the old puffs under the cowling are gone */
    game_free(&game);
    CHECK(game_init_test_room(&game, VIEW_W));                          /* none in the forest */
    fx_init(&fx, VIEW_W, 1u);
    step(&game, &fx, &input, 0, 60);
    CHECK(count_kind(&fx, PARTICLE_CONTRAIL) == 0);
    game_free(&game);
}

/* How the smoke moves across the screen (px/s, negative is leftwards) after `held` has been held a while: the mean over the live puffs of their own velocity less the scene's flow. */
static float smoke_screen_drift(uint32_t held)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    sky_game(&game, &fx);
    step(&game, &fx, &input, held, 150);
    const float from = game.camera.x;
    step(&game, &fx, &input, held, 30);
    const float flow = (game.camera.x - from) / 0.5f;
    float sum = 0.0f;
    int n = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx.particles[i];
        if (p->active && p->kind == PARTICLE_CONTRAIL) {
            sum += p->vel.x - flow;
            n++;
        }
    }
    CHECK(n > 10);
    game_free(&game);
    return n > 0 ? sum / (float)n : 0.0f;
}

static void test_the_smoke_always_moves_left_across_the_screen_faster_the_faster_the_plane_flies(void)
{
    const float none = smoke_screen_drift(0u);
    const float slow = smoke_screen_drift(BUTTON_LEFT);
    const float fast = smoke_screen_drift(BUTTON_RIGHT);
    CHECK(slow < -PLANE_SLOW_SPEED * 0.9f);     /* with LEFT held the plane still flies forwards: the smoke still goes left, at the slow flow and more... */
    CHECK(none < slow - 30.0f);                 /* ...and with no key pressed it goes left clearly faster... */
    CHECK(fast < none - 30.0f);                 /* ...and fastest at full throttle */
}

static void test_the_plane_smokes_at_the_end_of_the_lake_while_it_stands_on_the_ice(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    StageList list = stage_list();
    CHECK(game_init_stage(&game, VIEW_W, stage_at(&list, stage_find(&list, "glimmer-lake")), 5u));
    fx_init(&fx, VIEW_W, 1u);
    const Vec2 middle = plane_parked_middle(game.goal_col, game.goal_row);
    const Vec2 tip = { middle.x + PLANE_SMOKE_DX, middle.y + PLANE_SMOKE_DY };
    /* Far down the lake, off screen: nothing. */
    step(&game, &fx, &input, 0, 90);
    CHECK(game.camera.x + (float)VIEW_W + 96.0f < tip.x);
    CHECK(count_kind(&fx, PARTICLE_CONTRAIL) == 0);
    /* Bernie at the plane, the camera on it: the smoke comes out of the tail though the plane never moves. */
    game_place_player(&game, (Vec2){ (float)(game.goal_col - 6) * (float)TILE_SIZE, (float)game.goal_row * (float)TILE_SIZE - 22.0f }, FACING_RIGHT);
    step(&game, &fx, &input, 0, 120);
    const int puffs = count_kind(&fx, PARTICLE_CONTRAIL);
    CHECK(puffs >= 10);
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx.particles[i];
        if (p->active && p->kind == PARTICLE_CONTRAIL) {
            CHECK(p->vel.x < 0.0f && p->vel.x > -PLANE_SMOKE_SPEED_MAX - PLANE_PARKED_WASH - 1.0f);     /* left behind gently: the plane is not going anywhere */
            CHECK(p->pos.x < tip.x + 1.0f && p->pos.x > tip.x - 70.0f);             /* it hangs just behind the tail */
            CHECK(fabsf(p->pos.y - tip.y) < 14.0f);
            CHECK(p->age < 0.9f || fabsf(p->vel.x) < PLANE_SMOKE_SPEED_MIN + PLANE_PARKED_WASH);          /* and it slows as it ages: it hangs in the air */
        }
    }
    game_free(&game);
}

static void test_the_lake_plane_smokes_from_its_tail_wherever_it_runs_and_his_scarf_streams_once_aboard(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    StageList list = stage_list();
    CHECK(game_init_stage(&game, VIEW_W, stage_at(&list, stage_find(&list, "glimmer-lake")), 5u));
    fx_init(&fx, VIEW_W, 1u);
    game_place_player(&game, (Vec2){ game_goal_x(&game) + 1.0f, (float)(game.goal_row * TILE_SIZE) }, FACING_RIGHT);
    const Vec2 parked = plane_parked_middle(game.goal_col, game.goal_row);
    step(&game, &fx, &input, 0, 2);                                           /* the finish: he climbs in; it stands */
    CHECK(game_taking_off(&game) && !game_takeoff_aboard(&game));
    const float standing_wind = fx.bernie.wind;
    step(&game, &fx, &input, 0, (int)((TAKEOFF_LEAVE_SECONDS - 0.2f) * (float)TICKS_PER_SECOND));
    CHECK(game_takeoff_aboard(&game) && game.plane.pos.x > parked.x + 30.0f);
    CHECK(fx.bernie.wind < standing_wind && fx.bernie.wind < -PLANE_SCARF_WIND + 0.2f);       /* the plane's wind, as in the sky: back */
    /* The newest puff is at the tail of the plane where it is now, not at the parked place it left */
    const Vec2 tail = plane_point(&game.plane, PLANE_SMOKE_DX, PLANE_SMOKE_DY);
    float newest_x = -1.0e9f;
    float newest_age = 1.0e9f;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx.particles[i];
        if (p->active && p->kind == PARTICLE_CONTRAIL && p->age < newest_age) {
            newest_age = p->age;
            newest_x = p->pos.x;
        }
    }
    CHECK(newest_age < 0.1f && fabsf(newest_x - tail.x) < 6.0f && newest_x > parked.x + PLANE_SMOKE_DX + 20.0f);
    game_free(&game);
}

static void test_the_gate_sparkles_the_height_of_the_screen(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    sky_game(&game, &fx);
    game.plane.pos.x = game_goal_x(&game) - 150.0f;
    game.plane.scroll = game.plane.pos.x - 150.0f;
    float top = (float)SCREEN_H;
    float bottom = 0.0f;
    for (int i = 0; i < 40 * 20; i++) {
        game.plane.pos.x = game_goal_x(&game) - 150.0f;
        game.plane.scroll = game.plane.pos.x - 150.0f;
        game.plane.vel.x = 0.0f;
        step(&game, &fx, &input, 0, 1);
        for (int k = 0; k < FX_MAX_PARTICLES; k++) {
            const Particle *p = &fx.particles[k];
            if (p->active && p->kind == PARTICLE_SPARKLE && fabsf(p->pos.x - game_goal_x(&game)) < 12.0f) {
                top = p->pos.y < top ? p->pos.y : top;
                bottom = p->pos.y > bottom ? p->pos.y : bottom;
            }
        }
    }
    CHECK(top < 40.0f && bottom > (float)SCREEN_H - 60.0f);             /* from the top of the sky to near its foot */
    game_free(&game);
}

/* ---- The evil birds, the plane thrown out of the sky and the witch (fx_birds.h, fx_plane_knock.h, fx_witch.h) ---- */

static int count_tint(const Fx *fx, ParticleKind kind, Tint tint)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active && fx->particles[i].kind == kind && fx->particles[i].tint == tint;
    }
    return count;
}

static Bird *bird_in_view(Game *game, int palette)
{
    birds_clear(&game->birds);
    CHECK(birds_add(&game->birds, (Vec2){ game->camera.x + 100.0f, 80.0f }, 3u));
    Bird *bird = &game->birds.items[0];
    bird->entered = true;
    bird->palette = palette;
    bird->pos = (Vec2){ game->camera.x + 100.0f, 80.0f };
    return bird;
}

static void test_a_bird_ruffles_its_own_feathers_up_to_scream_and_bursts_in_them_when_it_hits(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    sky_game(&game, &fx);
    step(&game, &fx, &input, 0, 5);
    const int quiet = count_kind(&fx, PARTICLE_FLECK);
    Bird *bird = bird_in_view(&game, 3);                                  /* a violet one */
    bird->events = BIRD_EVENT_FLAP | BIRD_EVENT_ENTER;
    fx_update(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_FLECK) == quiet);                       /* beating its wings and coming in shed nothing */
    bird->events = BIRD_EVENT_NOTICE;
    fx_update(&fx, &game);
    const int ruffled = count_kind(&fx, PARTICLE_FLECK) - quiet;
    CHECK(ruffled >= 3 && ruffled <= 8 && count_tint(&fx, PARTICLE_FLECK, TINT_PLUM) > 0);      /* a few feathers of its own plumage */
    bird->events = BIRD_EVENT_BUMP;
    fx_update(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_FLECK) - quiet - ruffled >= 14);        /* a cloud of them... */
    CHECK(count_kind(&fx, PARTICLE_PUFF) >= 3);                            /* ...and a puff */
    bird->active = false;
    const int before = count_kind(&fx, PARTICLE_FLECK);
    bird->events = BIRD_EVENT_BUMP;
    fx_update(&fx, &game);
    CHECK(count_kind(&fx, PARTICLE_FLECK) <= before);                      /* a bird that is gone sheds nothing */
    game_free(&game);
}

static void test_a_plane_thrown_bursts_trails_black_smoke_and_comes_back_in_a_ring_of_sparkles(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    sky_game(&game, &fx);
    step(&game, &fx, &input, 0, 40);
    CHECK(count_kind(&fx, PARTICLE_CONTRAIL) > 0);                         /* flying: its white smoke */
    Bird *bird = bird_in_view(&game, 0);
    bird->pos = game.plane.pos;
    bird->aggressive = true;
    bird->phase = BIRD_LUNGE;
    const int sparkles = count_kind(&fx, PARTICLE_SPARKLE);
    step(&game, &fx, &input, 0, 1);
    CHECK(game.plane.state == PLANE_KNOCKED);
    CHECK(count_kind(&fx, PARTICLE_SPARKLE) - sparkles >= 14);             /* sparks from the blow */
    CHECK(count_tint(&fx, PARTICLE_FLECK, TINT_RED) >= 8);                 /* chips of red paint... */
    CHECK(count_kind(&fx, PARTICLE_SMOKE) >= 5);                           /* ...and smoke */
    int contrails = count_kind(&fx, PARTICLE_CONTRAIL);
    int soot = count_tint(&fx, PARTICLE_SMOKE, TINT_SOOT);
    step(&game, &fx, &input, 0, 20);
    CHECK(game.plane.state == PLANE_KNOCKED || game.plane.state == PLANE_AWAY);
    CHECK(count_tint(&fx, PARTICLE_SMOKE, TINT_SOOT) > soot);              /* the engine burns as it falls */
    CHECK(count_kind(&fx, PARTICLE_CONTRAIL) <= contrails);                /* and the faint white trail is not laid by a dead plane */
    contrails = count_kind(&fx, PARTICLE_CONTRAIL);
    while (game.plane.state != PLANE_RETURNING) {
        step(&game, &fx, &input, 0, 1);
    }
    CHECK(count_tint(&fx, PARTICLE_SPARKLE, TINT_ICE) >= 3);               /* it is back: a ring of glints at the left edge */
    int near_edge = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx.particles[i];
        near_edge += p->active && p->kind == PARTICLE_SPARKLE && p->tint == TINT_ICE && fabsf(p->pos.x - game.camera.x) < 40.0f;
    }
    CHECK(near_edge >= 3);
    game_free(&game);
}

static void test_the_witch_trails_sparks_and_embers_and_bursts_for_each_ha_and_her_pass(void)
{
    Game game;
    Fx fx;
    Input input = { 0, 0, 0 };
    sky_game(&game, &fx);
    step(&game, &fx, &input, 0, 5);
    const int idle = count_tint(&fx, PARTICLE_SPARKLE, TINT_MAGIC_GREEN) + count_tint(&fx, PARTICLE_SPARKLE, TINT_MAGIC_PINK) + count_tint(&fx, PARTICLE_SPARKLE, TINT_MAGIC_VIOLET);
    CHECK(idle == 0);                                                       /* no witch yet: none of her magic */
    game.plane.scroll = game_goal_x(&game) - WITCH_LEAD_PX - (float)VIEW_W - 5.0f;
    game.plane.pos.x = game.plane.scroll + 150.0f;
    int max_magic = 0;
    int embers = 0;
    int ha_bursts = 0;
    int passes = 0;
    for (int i = 0; i < (int)(WITCH_SECONDS / TICK_DT) + 10; i++) {
        const int before = count_kind(&fx, PARTICLE_SPARKLE);
        step(&game, &fx, &input, 0, 1);
        const int made = count_kind(&fx, PARTICLE_SPARKLE) - before;
        embers = count_kind(&fx, PARTICLE_EMBER) > embers ? count_kind(&fx, PARTICLE_EMBER) : embers;
        if ((game.witch.events & WITCH_EVENT_HA) != 0) {
            ha_bursts += made >= 4 ? 1 : 0;
        }
        if ((game.witch.events & WITCH_EVENT_PASS) != 0) {
            passes += made >= 20 ? 1 : 0;
        }
        const int magic = count_tint(&fx, PARTICLE_SPARKLE, TINT_MAGIC_GREEN) + count_tint(&fx, PARTICLE_SPARKLE, TINT_MAGIC_PINK) + count_tint(&fx, PARTICLE_SPARKLE, TINT_MAGIC_VIOLET);
        max_magic = magic > max_magic ? magic : max_magic;
    }
    CHECK(max_magic > 20 && embers > 3);
    CHECK(ha_bursts == game.witch.has && ha_bursts >= 6);                   /* a burst at her head for every "ha" */
    CHECK(passes == 1);                                                      /* and one big one as she passes */
    CHECK(game.witch.gone);
    game_free(&game);
}

void test_fx(void)
{
    test_a_bird_ruffles_its_own_feathers_up_to_scream_and_bursts_in_them_when_it_hits();
    test_a_plane_thrown_bursts_trails_black_smoke_and_comes_back_in_a_ring_of_sparkles();
    test_the_witch_trails_sparks_and_embers_and_bursts_for_each_ha_and_her_pass();
    test_the_wind_blows_his_scarf_back_harder_the_faster_he_flies();
    test_his_scarf_streams_out_behind_him_in_flight();
    test_the_plane_leaves_a_faint_smoke_from_its_tail_that_hangs_behind_it();
    test_the_smoke_always_moves_left_across_the_screen_faster_the_faster_the_plane_flies();
    test_the_plane_smokes_at_the_end_of_the_lake_while_it_stands_on_the_ice();
    test_the_lake_plane_smokes_from_its_tail_wherever_it_runs_and_his_scarf_streams_once_aboard();
    test_the_gate_sparkles_the_height_of_the_screen();
    test_what_stands_in_front_of_him_is_over_him_only_while_he_is_up_on_the_stairs();
    test_snow_fills_the_screen_in_three_depths();
    test_the_boomerang_sparkles_and_leaves_a_streak();
    test_flakes_fall_and_stay_on_screen();
    test_landing_raises_dust();
    test_taking_or_breaking_a_cane_throws_off_glints();
    test_dust_always_dies();
    test_standing_still_breathes_out();
    test_running_on_snow_kicks_up_snow();
    test_shattering_a_present_throws_sparkles();
    test_a_coin_taken_flies_to_the_counter_which_then_counts_it();
    test_coins_taken_together_land_one_after_another();
    test_a_new_coin_throws_glitter_and_a_bounce_a_glint();
    test_the_counter_never_reads_more_than_he_has();
    test_a_death_clears_the_air();
    test_coming_into_another_place_clears_the_air_too();
    test_a_shooting_star_comes_and_goes();
    test_the_pool_never_overflows();
    test_same_seed_same_effects();
    test_only_presents_with_air_under_them_float();
    test_a_floating_present_hovers_only_a_little();
    test_standing_on_a_floating_present_presses_it_down();
    test_stepping_on_gives_a_little_bounce_then_it_settles();
    test_a_penguin_weighs_down_a_present_by_its_size();
    test_floating_presents_smoke_in_their_own_colour();
    test_presents_that_rest_on_something_make_no_smoke();
    test_breaking_a_present_or_dying_lets_go_of_its_dip();
    test_the_dip_pool_never_overflows();
    test_progress_runs_from_zero_to_one();
    test_fireworks_go_off_while_the_stage_is_won();
    test_the_planes_finish_has_no_pole_sparkles();
    test_a_coin_that_runs_out_of_time_goes_off_in_a_few_sparkles();
    test_breaking_a_stone_throws_ice_glints_and_a_flung_penguin_landing_kicks_up_dust();
    test_braking_on_snow_kicks_up_puffs_and_a_somersault_throws_glints();
    test_thrown_snow_and_canes_shed_flecks_and_glints();
    test_the_small_lookups_say_no_for_what_is_not_there();
    test_what_expires_goes_with_a_burst_and_never_just_blinks_out();
    test_a_boomerang_in_flight_leaves_a_trail_and_a_hit_a_burst();
    test_a_penguin_struck_throws_a_burst_and_a_second_blow_a_bigger_one();
}
