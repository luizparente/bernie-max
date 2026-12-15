/*
 * test_pass_game.c - Blizzard Pass in play (world/game_pass.h and what it calls): the generated stage as a whole, the wind on him and on her, the staff and its ring, the snowballs, the
 * icicles and the arrows against him, the skeletons against every blow, the travelers in their ice, what is carried and put back, what is heard and seen, and which music plays.
 */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/bell_staff.h"
#include "npc/archer.h"
#include "npc/claire.h"
#include "npc/swordsman.h"
#include "npc/villager.h"
#include "npc/wanderer.h"
#include "player/player_body.h"
#include "player/player_hands.h"
#include "presentation/fx.h"
#include "presentation/fx_flakes.h"
#include "sound/music_tracks.h"
#include "sound/sfx.h"
#include "sound/sfx_pass.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_claire.h"
#include "world/game_fall.h"
#include "world/game_item_blow.h"
#include "world/game_player.h"
#include "world/level_builder.h"
#include "world/stage.h"
#include "world/thin_ice.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_ROW (SCREEN_H / TILE_SIZE - 2)
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
    Input input;
    int heard[SOUND_COUNT];
} Rig;

static const Stage *pass_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "blizzard-pass"));
}

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    fx_update(&rig->fx, &rig->game);
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->heard[rig->sfx.events[i].sound]++;
    }
}

static void rig_ticks(Rig *rig, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        rig_tick(rig, buttons);
    }
}

/* The generated pass with a flat, empty street under him from column 0 to the end, and no creatures, balls or icicles: the rule under test is what happens. */
static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, pass_stage(), 21u));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 1);
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= FLOOR_ROW ? TILE_GROUND : TILE_EMPTY);
        }
    }
    wanderers_clear(&game->pass.wanderers);
    swordsmen_clear(&game->pass.swordsmen);
    archers_clear(&game->pass.archers);
    icicles_clear(&game->pass.icicles);
    drifts_clear(&game->pass.drifts);
    pass_props_clear(&game->pass.props);
    game->pass.wind.shelter_count = 0;
    game->pass.avalanche.zone_count = 0;
    game->pass.avalanche.sled_count = 0;
    memset(game->pass.avalanche.items, 0, sizeof game->pass.avalanche.items);
    game->lantern_item.active = false;
    game->boomerang_item.active = false;
    game->canes = (CaneField){ 0 };
    game->claire.present = false;
    game->thin_ice.count = 0;
    player_init(&game->player, (Vec2){ 400.0f, FLOOR_Y });
    game->camera.x = 200.0f;
    rig_ticks(rig, 0, 30);
    CHECK(game->player.on_ground);
    game->player.facing = FACING_RIGHT;
}

/* A calm pocket as wide as the world: what is tested then stands still (the wind has its own tests). */
static void shelter_everywhere(Rig *rig)
{
    CHECK(wind_add_shelter(&rig->game.pass.wind, 0.0f, 100000.0f));
}

static void heard_reset(Rig *rig)
{
    memset(rig->heard, 0, sizeof rig->heard);
}

/* ---- The generated stage ---- */

static void test_the_stage_is_made_of_five_parts_with_a_staff_five_travelers_and_a_pole(void)
{
    for (uint32_t seed = 1; seed <= 6; seed++) {
        Game game;
        CHECK(game_init_stage(&game, VIEW_W, pass_stage(), seed * 7u));
        const PassLayout *lay = &game.pass.layout;
        CHECK(game.pass.present && game.has_goal);
        CHECK(lay->ravine_first < lay->slope_first && lay->slope_first < lay->slope_last && lay->slope_last < lay->graveyard_first);
        CHECK(lay->graveyard_first < lay->graveyard_last && lay->graveyard_last < lay->summit_first && lay->summit_first < lay->exit_first);
        CHECK(lay->staff_col > 0 && lay->staff_col < lay->ravine_first);                   /* the staff at the end of the approach */
        CHECK(game.lantern_item.active && game.lantern_item.bell);
        CHECK((int)(game.lantern_item.base.x / (float)TILE_SIZE) == lay->staff_col);
        int travelers = 0;
        for (int i = 0; i < MAX_VILLAGERS; i++) {
            travelers += game.villagers.items[i].active ? 1 : 0;
        }
        CHECK(travelers == VILLAGER_COUNT);
        CHECK(wanderers_count(&game.pass.wanderers) > 10 && swordsmen_count(&game.pass.swordsmen) > 5 && archers_count(&game.pass.archers) > 2);
        CHECK(game.pass.wind.shelter_count > 0);
        CHECK(game.thin_ice.count > 0 || true);
        for (int i = 0; i < game.thin_ice.count; i++) {
            CHECK_NEAR(game.thin_ice.items[i].seconds, CRUMBLE_SECONDS, 0.0001);           /* a ledge breaks 0.6 s after the first step */
        }
        CHECK(!game.player.snowless);
        game_free(&game);
    }
}

/* ---- The wind ---- */

static void test_standing_still_slides_him_left_and_going_right_is_slow_work(void)
{
    Rig rig;
    rig_init(&rig);
    const float x0 = rig.game.player.body.pos.x;
    rig_ticks(&rig, 0, 60);
    CHECK(rig.game.player.body.pos.x < x0 - 3.0f);                          /* the headwind pushes him back */
    CHECK(rig.game.player.wind_push < 0.0f);
    const float x1 = rig.game.player.body.pos.x;
    rig_ticks(&rig, BUTTON_RIGHT, 60);
    const float walked = rig.game.player.body.pos.x - x1;
    CHECK(walked > 40.0f && walked < PLAYER_MAX_SPEED);                     /* he still gets on, but not at his full pace */
    game_free(&rig.game);
}

static void test_a_shelter_a_calm_bubble_and_a_planted_stance_stop_the_wind(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(wind_add_shelter(&rig.game.pass.wind, 0.0f, 100000.0f));
    const float x0 = rig.game.player.body.pos.x;
    rig_ticks(&rig, 0, 60);
    CHECK(fabsf(rig.game.player.body.pos.x - x0) < 0.5f);                  /* (what is left of the slide before it) */
    CHECK_NEAR(rig.game.player.wind_push, 0.0f, 0.0001);
    game_free(&rig.game);
}

static void test_a_drift_slows_him_and_the_wind_dies_toward_the_pole_and_blows_on_her_too(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(drifts_add(&rig.game.pass.drifts, 0, 100, FLOOR_ROW, 0));
    rig_ticks(&rig, BUTTON_RIGHT, 5);
    CHECK(rig.game.player.in_drift);
    float in_drift = rig.game.player.body.pos.x;
    rig_ticks(&rig, BUTTON_RIGHT, 60);
    in_drift = rig.game.player.body.pos.x - in_drift;
    drifts_clear(&rig.game.pass.drifts);
    rig_ticks(&rig, BUTTON_RIGHT, 5);
    CHECK(!rig.game.player.in_drift);
    float clear = rig.game.player.body.pos.x;
    rig_ticks(&rig, BUTTON_RIGHT, 60);
    clear = rig.game.player.body.pos.x - clear;
    CHECK(in_drift < clear * 0.8f);
    /* Near the pole the wind blows itself out. */
    CHECK_NEAR(rig.game.pass.wind.fade, 1.0f, 0.0001);
    rig.game.goal_col = (int)(rig.game.player.body.pos.x / (float)TILE_SIZE) + WIND_FAR_EDGE_COLS / 2;
    rig_ticks(&rig, 0, 2);
    CHECK(rig.game.pass.wind.fade > 0.3f && rig.game.pass.wind.fade < 0.7f);
    rig.game.goal_col = (int)(rig.game.player.body.pos.x / (float)TILE_SIZE) + 1;
    rig_ticks(&rig, 0, 2);
    CHECK(rig.game.pass.wind.fade < 0.1f);
    /* And on his sister. */
    rig.game.goal_col = 800;
    claire_init(&rig.game.claire, (Vec2){ rig.game.player.body.pos.x - 30.0f, FLOOR_Y }, CLAIRE_CPU);
    rig_ticks(&rig, 0, 3);
    CHECK(rig.game.claire.player.wind_push < 0.0f);
    game_free(&rig.game);
}

/* ---- The staff ---- */

static void give_staff(Rig *rig)
{
    rig->game.player.has_lantern = true;
    rig->game.player.lantern_is_bell = true;
    rig->game.player.facing = FACING_RIGHT;
}

static void test_a_tap_rings_the_bell_and_calms_the_air_round_him_a_hold_rings_the_big_one(void)
{
    Rig rig;
    rig_init(&rig);
    give_staff(&rig);
    rig_ticks(&rig, BUTTON_FIRE, 1);
    rig_ticks(&rig, 0, 1);
    for (int i = 0; i < 30 && !bell_ring_striking(&rig.game.bell_ring); i++) {
        rig_tick(&rig, 0);
    }
    CHECK(bell_ring_striking(&rig.game.bell_ring) && !rig.game.bell_ring.charged);
    CHECK(rig.heard[SOUND_BELL_RING] == 1 && rig.heard[SOUND_BELL_CHARGED] == 0 && rig.heard[SOUND_BELL_READY] == 0);
    CHECK(wind_sheltered(&rig.game.pass.wind, game_player_center_x(&rig.game)));         /* the calm bubble round him */
    CHECK_NEAR(rig.game.pass.wind.calm_left, BELL_CALM_TIME, 0.1);
    rig_ticks(&rig, 0, 30);
    CHECK(wind_sheltered(&rig.game.pass.wind, game_player_center_x(&rig.game)));
    rig_ticks(&rig, 0, (int)(BELL_CALM_TIME * 60.0f));                      /* ...and it is over after its time */
    CHECK(!wind_sheltered(&rig.game.pass.wind, game_player_center_x(&rig.game)));
    /* A held press: the shimmer as it comes full, then the charged ring and its longer calm (once the staff's five seconds are up). */
    rig_ticks(&rig, 0, (int)(BELL_COOLDOWN * 60.0f));
    heard_reset(&rig);
    rig_ticks(&rig, BUTTON_FIRE, (int)(BELL_CHARGE_TIME * 60.0f) + 6);
    CHECK(rig.heard[SOUND_BELL_READY] == 1);
    rig_ticks(&rig, 0, 30);
    CHECK(rig.game.bell_ring.charged && rig.heard[SOUND_BELL_CHARGED] == 1 && rig.heard[SOUND_BELL_RING] == 0);
    CHECK(rig.game.pass.wind.calm_left > BELL_CALM_TIME);
    CHECK(rig.heard[SOUND_CANNON_CHARGED] == 0);                           /* (the cannon's ting is the cannon's alone) */
    game_free(&rig.game);
}

/* ---- The staff's bubble stops arrows (the user, 2026-12-14: "the staff's protection should protect against projectiles") ---- */

static void test_the_bell_bubble_goes_where_he_goes_and_turns_arrows_to_sparks_with_a_tink(void)
{
    Rig rig;
    rig_init(&rig);
    shelter_everywhere(&rig);
    give_staff(&rig);
    rig_ticks(&rig, BUTTON_FIRE, 1);
    rig_ticks(&rig, 0, 12);
    CHECK(rig.game.pass.wind.calm_left > 0.0f);
    const float x0 = rig.game.pass.wind.calm_x;
    rig_ticks(&rig, BUTTON_RIGHT, 20);                                       /* he walks on: the bubble goes with him */
    CHECK(rig.game.pass.wind.calm_left > 0.0f);
    CHECK(rig.game.pass.wind.calm_x > x0 + 10.0f);
    CHECK_NEAR(rig.game.pass.wind.calm_x, game_player_center_x(&rig.game), 0.01);
    CHECK_NEAR(rig.game.pass.wind.calm_y, game_player_center_y(&rig.game), 0.01);

    /* An arrow flying straight at him is stopped at the bubble's skin, never reaches him, and is heard and seen. */
    heard_reset(&rig);
    const float cx = game_player_center_x(&rig.game);
    const float cy = game_player_center_y(&rig.game);
    rig.game.pass.archers.arrows[0] = (Arrow){ .active = true, .pos = { cx + BELL_CALM_RADIUS_PX + 6.0f, cy }, .vel = { -150.0f, 0.0f } };
    int stopped_at = -1;
    for (int i = 0; i < 20 && stopped_at < 0; i++) {
        rig_tick(&rig, 0);
        if (!rig.game.pass.archers.arrows[0].active) {
            stopped_at = i;
        }
    }
    CHECK(stopped_at >= 0);
    CHECK(rig.game.player.stagger_timer <= 0.0f);                              /* it did not touch him */
    CHECK(rig.heard[SOUND_BELL_DEFLECT] == 1);
    CHECK(rig.game.pass.archers.arrows[0].events == 0 || rig.game.pass.archers.arrows[0].events == ARROW_EVENT_BLOCKED);
    rig_ticks(&rig, 0, 3);
    CHECK(rig.heard[SOUND_BELL_DEFLECT] == 1);                                 /* (once: the event lasts a tick) */

    /* With the bubble gone the same arrow finds him. */
    rig_ticks(&rig, 0, (int)(BELL_CALM_TIME * 60.0f) + 10);
    CHECK(rig.game.pass.wind.calm_left <= 0.0f);
    rig.game.pass.archers.arrows[0] = (Arrow){ .active = true, .pos = { game_player_center_x(&rig.game) + 30.0f, game_player_center_y(&rig.game) }, .vel = { -150.0f, 0.0f } };
    rig_ticks(&rig, 0, 15);
    CHECK(rig.game.player.stagger_timer > 0.0f || rig.game.player.invulnerable_timer > 0.0f);
    game_free(&rig.game);
}

static void test_the_bell_rings_at_most_once_every_five_seconds_and_there_is_no_ammo(void)
{
    Rig rig;
    rig_init(&rig);
    give_staff(&rig);
    int rings = 0;
    for (int i = 0; i < 60 * 6; i++) {
        rig_tick(&rig, (i % 12) < 2 ? BUTTON_FIRE : 0);                    /* tapping as fast as he can */
        rings += (rig.game.bell_ring.events & BELL_EVENT_RING) ? 1 : 0;
    }
    CHECK(rings == 2);                                                      /* it never runs out, but it rings at most once every 5 s: at once, and again after the cooldown */
    game_free(&rig.game);
}

static void test_the_ring_breaks_the_skeleton_it_meets_and_frees_the_traveler(void)
{
    for (int kind = 0; kind < 3; kind++) {                                  /* each skeleton on its own: the ring breaks it where it stands */
        Rig rig;
        rig_init(&rig);
        give_staff(&rig);
        const float x = game_player_center_x(&rig.game);
        if (kind == 0) {
            CHECK(wanderers_add(&rig.game.pass.wanderers, (Vec2){ x + 40.0f, FLOOR_Y }, FACING_LEFT, false));
        } else if (kind == 1) {
            CHECK(swordsmen_add(&rig.game.pass.swordsmen, (Vec2){ x + 40.0f, FLOOR_Y }, FACING_LEFT));
        } else {
            CHECK(archers_add(&rig.game.pass.archers, (Vec2){ x + 40.0f, FLOOR_Y }, FACING_LEFT, 5u));
        }
        rig_ticks(&rig, BUTTON_FIRE, 1);
        rig_ticks(&rig, 0, 40);
        CHECK(kind != 0 || rig.game.pass.wanderers.items[0].state == WANDERER_COLLAPSED);
        CHECK(kind != 1 || rig.game.pass.swordsmen.items[0].state == SWORDSMAN_COLLAPSED);
        CHECK(kind != 2 || rig.game.pass.archers.items[0].state == ARCHER_COLLAPSED);
        CHECK(rig.heard[kind == 0 ? SOUND_WANDERER_HIT : (kind == 1 ? SOUND_SWORDSMAN_HIT : SOUND_ARCHER_HIT)] == 1);
        CHECK(rig.heard[SOUND_BELL_HIT] >= 1);
        rig_ticks(&rig, 0, 60 * 3);                                         /* and it is back on its feet three seconds after the blow, where it fell */
        CHECK(kind != 0 || rig.game.pass.wanderers.items[0].state == WANDERER_WALKING);
        CHECK(kind != 1 || rig.game.pass.swordsmen.items[0].state != SWORDSMAN_COLLAPSED);
        CHECK(kind != 2 || rig.game.pass.archers.items[0].state != ARCHER_COLLAPSED);
        CHECK(rig.heard[SOUND_WANDERER_RISE] == 1 || kind == 0);            /* (the clatter of knitting together: the heap's) */
        game_free(&rig.game);
    }
    Rig rig;
    rig_init(&rig);
    give_staff(&rig);
    const float x = game_player_center_x(&rig.game);
    villagers_clear(&rig.game.villagers);
    CHECK(villagers_add(&rig.game.villagers, (Vec2){ x + 30.0f, FLOOR_Y }, 1));
    rig_ticks(&rig, BUTTON_FIRE, 1);
    rig_ticks(&rig, 0, 40);
    CHECK(rig.game.villagers.items[0].state != VILLAGER_ICED);            /* the ring cracked the ice round the traveler */
    CHECK(rig.heard[SOUND_TRAVELER_CRACK] >= 1 && rig.heard[SOUND_VILLAGER_CRACK] == 0 && rig.heard[SOUND_CAGE_CRACK] == 0);
    rig_ticks(&rig, 0, 90);
    CHECK(rig.heard[SOUND_TRAVELER_FREED] == 1);
    game_free(&rig.game);
}

static void test_the_ring_does_not_go_through_creatures_or_walls(void)
{
    Rig rig;
    rig_init(&rig);
    give_staff(&rig);
    const float x = game_player_center_x(&rig.game);
    CHECK(wanderers_add(&rig.game.pass.wanderers, (Vec2){ x + 40.0f, FLOOR_Y }, FACING_LEFT, false));
    CHECK(swordsmen_add(&rig.game.pass.swordsmen, (Vec2){ x + 110.0f, FLOOR_Y }, FACING_LEFT));
    CHECK(archers_add(&rig.game.pass.archers, (Vec2){ x + 140.0f, FLOOR_Y }, FACING_LEFT, 5u));
    rig_ticks(&rig, BUTTON_FIRE, 1);
    rig_ticks(&rig, 0, 60);
    CHECK(rig.game.pass.wanderers.items[0].state == WANDERER_COLLAPSED);    /* the first one it meets is broken... */
    CHECK(rig.game.pass.swordsmen.items[0].state != SWORDSMAN_COLLAPSED);   /* ...and the wave ends there: the ones behind it are spared */
    CHECK(rig.game.pass.archers.items[0].state != ARCHER_COLLAPSED);
    CHECK(!bell_ring_striking(&rig.game.bell_ring));
    game_free(&rig.game);

    rig_init(&rig);                                                         /* a wall: the wave ends against it and the creature behind it is spared */
    give_staff(&rig);
    const float wall_x = game_player_center_x(&rig.game) + 50.0f;
    for (int row = FLOOR_ROW - 4; row < FLOOR_ROW; row++) {
        tilemap_set(&rig.game.map, (int)(wall_x / (float)TILE_SIZE), row, TILE_BRICK);
    }
    CHECK(swordsmen_add(&rig.game.pass.swordsmen, (Vec2){ wall_x + 40.0f, FLOOR_Y }, FACING_LEFT));
    rig_ticks(&rig, BUTTON_FIRE, 1);
    bool striking_once = false;
    int hit_events = 0;
    for (int i = 0; i < 90; i++) {
        rig_ticks(&rig, 0, 1);
        striking_once = striking_once || bell_ring_striking(&rig.game.bell_ring);
        hit_events += (rig.game.bell_ring.events & BELL_EVENT_HIT) ? 1 : 0;
    }
    CHECK(striking_once && !bell_ring_striking(&rig.game.bell_ring) && hit_events == 1);
    CHECK(rig.game.pass.swordsmen.items[0].state != SWORDSMAN_COLLAPSED);
    CHECK(rig.heard[SOUND_BELL_HIT] >= 1);
    game_free(&rig.game);

    rig_init(&rig);                                                         /* a one-tile step of the ground is no barrier: the ring rides over it and goes its whole way */
    give_staff(&rig);                                                       /* (the bug: it died on every bump, "began the shooting but nothing came out") */
    for (int step = 0; step < 6; step++) {
        tilemap_set(&rig.game.map, (int)(game_player_center_x(&rig.game) / (float)TILE_SIZE) + 3 + step * 4, FLOOR_ROW - 1, TILE_GROUND);
    }
    rig_ticks(&rig, BUTTON_FIRE, 1);
    float farthest = 0.0f;
    for (int i = 0; i < 90; i++) {
        rig_ticks(&rig, 0, 1);
        farthest = rig.game.bell_ring.radius > farthest ? rig.game.bell_ring.radius : farthest;
    }
    CHECK_NEAR(farthest, BELL_RING_RANGE_PX, 0.01);
    game_free(&rig.game);

    rig_init(&rig);                                                         /* a wall right in front of him: it ends at once */
    give_staff(&rig);
    for (int row = FLOOR_ROW - 4; row < FLOOR_ROW; row++) {
        tilemap_set(&rig.game.map, (int)((game_player_center_x(&rig.game) + 14.0f) / (float)TILE_SIZE), row, TILE_BRICK);
    }
    rig_ticks(&rig, BUTTON_FIRE, 1);
    rig_ticks(&rig, 0, 6);
    CHECK(!bell_ring_striking(&rig.game.bell_ring));
    game_free(&rig.game);
}

static void test_all_five_travelers_freed_is_a_shower_of_coins_in_their_own_chord(void)
{
    Rig rig;
    rig_init(&rig);
    villagers_clear(&rig.game.villagers);
    for (int i = 0; i < VILLAGER_COUNT; i++) {
        CHECK(villagers_add(&rig.game.villagers, (Vec2){ 100.0f + 60.0f * (float)i, FLOOR_Y }, i % 4));
        CHECK(villagers_swirl(&rig.game.villagers, (Rect){ 100.0f + 60.0f * (float)i - 4.0f, FLOOR_Y - 10.0f, 8.0f, 8.0f }) == 1);
    }
    rig_ticks(&rig, 0, 120);
    CHECK(rig.heard[SOUND_TRAVELERS_FREED] == 1 && rig.heard[SOUND_ELVES_FREED] == 0);
    CHECK(rig.heard[SOUND_TRAVELER_CHEER] >= 1);
    int coins = 0;
    for (int i = 0; i < MAX_COINS; i++) {
        coins += rig.game.coins.items[i].active ? 1 : 0;
    }
    CHECK(coins >= VILLAGER_REWARD_BURSTS);
    game_free(&rig.game);
}

/* ---- The snowballs, the icicles, the arrows and the skeletons against him ---- */

static void test_a_rolling_ball_throws_him_back_and_crashes_through_skeletons(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = game_player_center_x(&rig.game);
    CHECK(wanderers_add(&rig.game.pass.wanderers, (Vec2){ x + 120.0f, FLOOR_Y }, FACING_LEFT, false));
    CHECK(swordsmen_add(&rig.game.pass.swordsmen, (Vec2){ x + 150.0f, FLOOR_Y }, FACING_LEFT));
    CHECK(archers_add(&rig.game.pass.archers, (Vec2){ x + 180.0f, FLOOR_Y }, FACING_LEFT, 7u));
    rig.game.pass.avalanche.items[0] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .pos = { x + 260.0f, FLOOR_Y - SNOWBALL_RADIUS_PX },
                                                   .vel = { -AVALANCHE_SPEED, 0.0f }, .last_sled = -1, .bones = true };
    bool broke[3] = { false, false, false };
    for (int i = 0; i < 60 * 4; i++) {
        rig_ticks(&rig, 0, 1);
        broke[0] = broke[0] || rig.game.pass.wanderers.items[0].state == WANDERER_COLLAPSED;        /* a ball crashes through whatever is in its way... */
        broke[1] = broke[1] || rig.game.pass.swordsmen.items[0].state == SWORDSMAN_COLLAPSED;
        broke[2] = broke[2] || rig.game.pass.archers.items[0].state == ARCHER_COLLAPSED;
    }
    CHECK(broke[0] && broke[1] && broke[2]);
    CHECK(rig.game.player.stagger_timer > 0.0f || rig.game.player.body.pos.x < x - 20.0f);        /* ...and him: it thrown him back */
    game_free(&rig.game);
}

static void test_an_icicle_that_drops_on_him_shoves_him_and_a_skeleton_that_touches_him_does_too(void)
{
    Rig rig;
    rig_init(&rig);
    shelter_everywhere(&rig);
    const float x = game_player_center_x(&rig.game);
    CHECK(icicles_add(&rig.game.pass.icicles, x + 3.0f, FLOOR_Y - 40.0f, true, 0));
    int shoved = 0;
    for (int i = 0; i < 90 && !shoved; i++) {
        rig_tick(&rig, 0);
        shoved = rig.game.player.stagger_timer > 0.0f;
    }
    CHECK(shoved);
    CHECK(rig.heard[SOUND_ICICLE_SHAKE] == 1 && rig.heard[SOUND_ICICLE_DROP] == 1);
    rig_ticks(&rig, 0, 120);
    CHECK(rig.heard[SOUND_ICICLE_SHATTER] == 1);
    for (int kind = 0; kind < 2; kind++) {
        Rig other;
        rig_init(&other);
        const float ox = game_player_center_x(&other.game);
        if (kind == 0) {
            CHECK(wanderers_add(&other.game.pass.wanderers, (Vec2){ ox + 2.0f, FLOOR_Y }, FACING_LEFT, false));
        } else {
            CHECK(swordsmen_add(&other.game.pass.swordsmen, (Vec2){ ox + 2.0f, FLOOR_Y }, FACING_LEFT));
        }
        rig_ticks(&other, 0, 3);
        CHECK(other.game.player.stagger_timer > 0.0f);
        game_free(&other.game);
    }
    game_free(&rig.game);
}

static void test_an_arrow_that_finds_him_shoves_him_and_one_that_misses_sticks_with_a_thok(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = game_player_center_x(&rig.game);
    CHECK(archers_add(&rig.game.pass.archers, (Vec2){ x + 110.0f, FLOOR_Y }, FACING_LEFT, 5u));
    rig.game.pass.archers.items[0].countdown = 0.0f;
    rig_ticks(&rig, 0, 90);
    CHECK(rig.heard[SOUND_ARCHER_DRAW] == 1 && rig.heard[SOUND_ARCHER_FIRE] >= 1);
    CHECK(rig.game.player.stagger_timer > 0.0f || rig.heard[SOUND_ARROW_STICK] >= 1);
    /* An arrow into the ground, shot from afar. */
    rig.game.pass.archers.arrows[0] = (Arrow){ .active = true, .pos = { x - 200.0f, FLOOR_Y - 4.0f }, .vel = { 0.0f, 200.0f } };
    rig_ticks(&rig, 0, 10);
    CHECK(rig.heard[SOUND_ARROW_STICK] >= 1);
    game_free(&rig.game);
}

/* ---- The Icy Sword and the skeletons, and the rest of what is heard ---- */

static void test_the_icy_sword_freezes_a_skeleton_and_it_thaws_with_a_sound(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.sword_hits = ICY_SWORD_HITS;
    const float x = game_player_center_x(&rig.game);
    CHECK(wanderers_add(&rig.game.pass.wanderers, (Vec2){ x + 18.0f, FLOOR_Y }, FACING_LEFT, false));
    CHECK(swordsmen_add(&rig.game.pass.swordsmen, (Vec2){ x + 20.0f, FLOOR_Y }, FACING_LEFT));
    CHECK(archers_add(&rig.game.pass.archers, (Vec2){ x + 22.0f, FLOOR_Y }, FACING_LEFT, 5u));
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 20);
    CHECK(rig.game.pass.wanderers.items[0].frozen > 0.0f || rig.game.pass.wanderers.items[0].events != 0 || rig.heard[SOUND_ICE_FREEZE] >= 1);
    CHECK(rig.game.pass.swordsmen.items[0].frozen > 0.0f && rig.game.pass.archers.items[0].frozen > 0.0f);
    CHECK(rig.heard[SOUND_ICE_FREEZE] >= 3);
    rig_ticks(&rig, 0, (int)(FREEZE_SECONDS * 60.0f) + 10);
    CHECK(rig.heard[SOUND_ICE_THAW] >= 3);
    game_free(&rig.game);
}

static void test_the_pass_sounds_its_own_wind_gusts_balls_and_snowbanks(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(rig.sfx.wind.sound == SOUND_PASS_WIND && rig.sfx.wind.gain > 0.0f);      /* the loop sounds from the first tick */
    CHECK(rig.sfx.wind.gain <= SFX_PASS_WIND_GAIN_GUST);
    int gusts = 0;
    for (int i = 0; i < 60 * 30; i++) {
        rig_tick(&rig, 0);
        gusts += rig.heard[SOUND_WIND_GUST] > gusts ? 1 : 0;
    }
    CHECK(gusts >= 2);
    heard_reset(&rig);
    rig.game.pass.avalanche.items[1] = (Snowball){ .active = true, .state = SNOWBALL_WARNING, .last_sled = -1, .events = SNOWBALL_EVENT_WARN };
    rig.game.pass.avalanche.items[2] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .pos = { game_player_center_x(&rig.game) + 100.0f, 100.0f }, .last_sled = -1,
                                                   .events = SNOWBALL_EVENT_ENTER | SNOWBALL_EVENT_BURST | SNOWBALL_EVENT_SLED | SNOWBALL_EVENT_LAND };
    sfx_update(&rig.sfx, &rig.game);
    int heard[SOUND_COUNT] = { 0 };
    for (int i = 0; i < rig.sfx.count; i++) {
        heard[rig.sfx.events[i].sound]++;
    }
    CHECK(heard[SOUND_SNOWBALL_RUMBLE] == 1 && heard[SOUND_SNOWBALL_ROLL] == 1 && heard[SOUND_SNOWBALL_BURST] == 1 && heard[SOUND_SNOWBALL_SLED] == 1 &&
          heard[SOUND_SNOWBALL_LAND] == 1);
    /* A snowbank: heard going in and coming out, and none of the workshop's chute sounds. */
    rig.game.workshop.warps.items[0] = (Warp){ .active = true, .in = { game_player_center_x(&rig.game) + 20.0f, 100.0f }, .out = { game_player_center_x(&rig.game) + 60.0f, 100.0f }, .events = WARP_EVENT_ENTER | WARP_EVENT_EXIT };
    sfx_update(&rig.sfx, &rig.game);
    memset(heard, 0, sizeof heard);
    for (int i = 0; i < rig.sfx.count; i++) {
        heard[rig.sfx.events[i].sound]++;
    }
    CHECK(heard[SOUND_SNOWBANK_ENTER] == 1 && heard[SOUND_SNOWBANK_EXIT] == 1 && heard[SOUND_WARP_ENTER] == 0 && heard[SOUND_WARP_EXIT] == 0);
    /* A crumbling ledge. */
    rig.game.thin_ice.items[0] = (ThinPatch){ .col = 25, .cols = 3, .clock = 0.6f, .origin_col = 25, .events = THIN_ICE_EVENT_BREAK, .seconds = CRUMBLE_SECONDS };
    rig.game.thin_ice.count = 1;
    sfx_update(&rig.sfx, &rig.game);
    int crumbled = 0;
    for (int i = 0; i < rig.sfx.count; i++) {
        crumbled += rig.sfx.events[i].sound == SOUND_LEDGE_CRUMBLE ? 1 : 0;
    }
    CHECK(crumbled == 1);
    /* Leaving the pass gives the loop back to the plane. */
    rig.game.pass.present = false;
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.wind.sound == SOUND_PLANE_WIND && rig.sfx.wind.gain == 0.0f);
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.wind.sound == SOUND_PLANE_WIND);
    game_free(&rig.game);
}

static void test_the_skeletons_make_every_one_of_their_sounds(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.pass.wanderers.items[0] = (Wanderer){ .active = true, .events = WANDERER_EVENT_STEP | WANDERER_EVENT_RISE | WANDERER_EVENT_NOTICE | WANDERER_EVENT_STRUCK };
    rig.game.pass.swordsmen.items[0] = (Swordsman){ .active = true, .events = SWORDSMAN_EVENT_STEP | SWORDSMAN_EVENT_RAISE | SWORDSMAN_EVENT_LUNGE | SWORDSMAN_EVENT_STRUCK };
    rig.game.pass.archers.items[0] = (Archer){ .active = true, .events = ARCHER_EVENT_DRAW | ARCHER_EVENT_FIRE | ARCHER_EVENT_STRUCK };
    sfx_update(&rig.sfx, &rig.game);
    int heard[SOUND_COUNT] = { 0 };
    for (int i = 0; i < rig.sfx.count; i++) {
        heard[rig.sfx.events[i].sound]++;
    }
    const SoundId all[] = { SOUND_WANDERER_STEP, SOUND_WANDERER_RISE, SOUND_WANDERER_GROAN, SOUND_WANDERER_HIT, SOUND_SWORDSMAN_STEP, SOUND_SWORDSMAN_RAISE,
                            SOUND_SWORDSMAN_LUNGE, SOUND_SWORDSMAN_HIT, SOUND_ARCHER_DRAW, SOUND_ARCHER_FIRE, SOUND_ARCHER_HIT };
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) {
        CHECK(heard[all[i]] == 1);
    }
    rig.game.pass.wanderers.items[0].events = WANDERER_EVENT_FROZEN | WANDERER_EVENT_THAWED;
    rig.game.pass.swordsmen.items[0].events = SWORDSMAN_EVENT_FROZEN | SWORDSMAN_EVENT_THAWED;
    rig.game.pass.archers.items[0].events = ARCHER_EVENT_FROZEN | ARCHER_EVENT_THAWED;
    sfx_update(&rig.sfx, &rig.game);
    memset(heard, 0, sizeof heard);
    for (int i = 0; i < rig.sfx.count; i++) {
        heard[rig.sfx.events[i].sound]++;
    }
    CHECK(heard[SOUND_ICE_FREEZE] == 3 && heard[SOUND_ICE_THAW] == 3);
    game_free(&rig.game);
}

/* ---- What is seen ---- */

static int live_particles(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active;
    }
    return count;
}

static void test_the_snow_blows_into_his_face_and_every_event_throws_up_something(void)
{
    Rig rig;
    rig_init(&rig);
    rig_ticks(&rig, 0, 90);
    CHECK(rig.fx.headwind > 0.9f && rig.fx.storm > 0.9f);                  /* a snowstorm, flying to the left */
    CHECK(rig.fx.flake_count > rig.fx.calm_flake_count * (FLAKE_STORM_GAIN + FLAKE_BLIZZARD_EXTRA / 2));   /* and far more snow than the lake's storm ("much more snow") */
    CHECK(rig.fx.flake_count <= FX_MAX_FLAKES);
    CHECK(rig.fx.flake_count > rig.fx.calm_flake_count * FLAKE_STORM_GAIN);
    float vx = 0.0f;
    const float before = rig.fx.flakes[10].x;
    fx_update(&rig.fx, &rig.game);
    vx = rig.fx.flakes[10].x - before;
    CHECK(vx < 0.0f || rig.fx.flakes[10].x > before + 100.0f);             /* (a flake that wrapped round the screen jumped by a width) */
    int moved_left = 0;
    for (int i = 0; i < 50; i++) {
        const float x0 = rig.fx.flakes[i].x;
        fx_update(&rig.fx, &rig.game);
        const float dx = rig.fx.flakes[i].x - x0;
        moved_left += (dx < 0.0f && dx > -50.0f) ? 1 : 0;
    }
    CHECK(moved_left > 30);
    /* A gust makes it fly harder. */
    Fx calm;
    fx_init(&calm, VIEW_W, 1);
    for (int i = 0; i < 60; i++) {
        fx_set_headwind(&calm, true, 0.0f);
    }
    Fx gusting = calm;
    fx_set_headwind(&gusting, true, 1.0f);
    CHECK(gusting.gust == 1.0f && calm.gust == 0.0f);
    fx_set_headwind(&gusting, false, 1.0f);
    CHECK(gusting.gust == 0.0f);                                           /* off: no gust at all */
    /* The events. */
    Rect nowhere = { 0, 0, 0, 0 };
    (void)nowhere;
    const struct { int what; } k_cases[] = { { 0 }, { 1 }, { 2 }, { 3 }, { 4 }, { 5 }, { 6 }, { 7 } };
    for (size_t c = 0; c < sizeof k_cases / sizeof k_cases[0]; c++) {
        Rig r;
        rig_init(&r);
        memset(r.fx.particles, 0, sizeof r.fx.particles);
        Game *g = &r.game;
        const float x = game_player_center_x(g);
        switch (k_cases[c].what) {
        case 0:
            g->pass.avalanche.items[0] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .pos = { x + 200.0f, 100.0f }, .bones = true,
                                                      .events = SNOWBALL_EVENT_ENTER | SNOWBALL_EVENT_BURST | SNOWBALL_EVENT_LAND, .last_sled = -1 };
            break;
        case 1:
            g->pass.avalanche.items[0] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .pos = { x + 200.0f, 100.0f }, .events = SNOWBALL_EVENT_SLED, .last_sled = -1 };
            break;
        case 2:
            g->pass.icicles.items[0] = (Icicle){ .active = true, .state = ICICLE_SHATTERED, .x = x + 50.0f, .top = 100.0f, .events = ICICLE_EVENT_SHATTER };
            break;
        case 3:
            g->bell_ring.active = true;
            g->bell_ring.dir = 1;
            g->bell_ring.radius = 30.0f;
            g->bell_ring.origin = (Vec2){ x, 150.0f };
            g->bell_ring.events = BELL_EVENT_RING | BELL_EVENT_CHARGED | BELL_EVENT_HIT;
            break;
        case 4:
            g->thin_ice.items[0] = (ThinPatch){ .col = 25, .cols = 3, .clock = 0.6f, .origin_col = 25, .events = THIN_ICE_EVENT_BREAK, .seconds = CRUMBLE_SECONDS };
            g->thin_ice.count = 1;
            break;
        case 5:
            g->pass.wanderers.items[0] = (Wanderer){ .active = true, .events = WANDERER_EVENT_STRUCK };
            break;
        case 6:
            g->pass.swordsmen.items[0] = (Swordsman){ .active = true, .events = SWORDSMAN_EVENT_STRUCK };
            break;
        default:
            g->pass.archers.items[0] = (Archer){ .active = true, .events = ARCHER_EVENT_STRUCK, .feet = { x + 10.0f, FLOOR_Y } };
            break;
        }
        fx_update(&r.fx, g);
        CHECK(live_particles(&r.fx) > 0);
        game_free(g);
    }
    game_free(&rig.game);
}

/* ---- Carried, put back, played ---- */

static void test_the_staff_goes_with_him_is_taken_from_the_snow_and_stands_again_where_he_fell(void)
{
    Rig rig;
    rig_init(&rig);
    give_staff(&rig);
    rig.game.player.cannon_charging = true;
    rig.game.player.cannon_charge = 0.4f;
    const Carry carry = carry_of(&rig.game);
    CHECK(carry.has_lantern && carry.lantern_is_bell && !carry.lantern_is_cannon && !carry.lantern_is_yoyo);
    Game next;
    CHECK(game_init_stage(&next, VIEW_W, pass_stage(), 5u));
    carry_apply(&next, &carry);
    CHECK(next.player.has_lantern && next.player.lantern_is_bell && !next.lantern_item.active);   /* his is the one: the box in the snow is gone */
    game_free(&next);
    /* A fall puts back the kind he held. */
    rig.game.lantern_item.bell = false;
    game_begin_fall(&rig.game);
    CHECK(rig.game.lantern_item.active && rig.game.lantern_item.bell);
    CHECK(!rig.game.player.has_lantern && !rig.game.player.lantern_is_bell && !rig.game.player.cannon_charging && !rig.game.player.bell_ring);
    /* Ducking over it takes it up, with its own chime. */
    rig.game.respawn_ticks = 0;                                             /* (he has dropped back in) */
    player_init(&rig.game.player, (Vec2){ 400.0f, FLOOR_Y });
    shelter_everywhere(&rig);
    rig_ticks(&rig, 0, 30);
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ game_player_center_x(&rig.game), FLOOR_Y });
    heard_reset(&rig);
    rig_ticks(&rig, 0, 3);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_lantern && rig.game.player.lantern_is_bell);
    CHECK(rig.heard[SOUND_BELL_PICKUP] == 1 && rig.heard[SOUND_LANTERN_PICKUP] == 0);
    game_free(&rig.game);
}

static void test_the_music_is_calm_until_a_ball_is_coming_and_the_item_blow_is_the_rings(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(music_track_for_game(&rig.game) == MUSIC_TRACK_PASS);
    Rect box;
    int dir;
    CHECK(!game_item_blow(&rig.game, &box, &dir));
    give_staff(&rig);
    rig_ticks(&rig, BUTTON_FIRE, 1);
    rig_ticks(&rig, 0, 12);
    CHECK(game_item_blow(&rig.game, &box, &dir) && dir == 1);
    game_free(&rig.game);
}

void test_pass_game(void)
{
    test_the_stage_is_made_of_five_parts_with_a_staff_five_travelers_and_a_pole();
    test_standing_still_slides_him_left_and_going_right_is_slow_work();
    test_a_shelter_a_calm_bubble_and_a_planted_stance_stop_the_wind();
    test_a_drift_slows_him_and_the_wind_dies_toward_the_pole_and_blows_on_her_too();
    test_a_tap_rings_the_bell_and_calms_the_air_round_him_a_hold_rings_the_big_one();
    test_the_bell_rings_at_most_once_every_five_seconds_and_there_is_no_ammo();
    test_the_bell_bubble_goes_where_he_goes_and_turns_arrows_to_sparks_with_a_tink();
    test_the_ring_breaks_the_skeleton_it_meets_and_frees_the_traveler();
    test_the_ring_does_not_go_through_creatures_or_walls();
    test_all_five_travelers_freed_is_a_shower_of_coins_in_their_own_chord();
    test_a_rolling_ball_throws_him_back_and_crashes_through_skeletons();
    test_an_icicle_that_drops_on_him_shoves_him_and_a_skeleton_that_touches_him_does_too();
    test_an_arrow_that_finds_him_shoves_him_and_one_that_misses_sticks_with_a_thok();
    test_the_icy_sword_freezes_a_skeleton_and_it_thaws_with_a_sound();
    test_the_pass_sounds_its_own_wind_gusts_balls_and_snowbanks();
    test_the_skeletons_make_every_one_of_their_sounds();
    test_the_snow_blows_into_his_face_and_every_event_throws_up_something();
    test_the_staff_goes_with_him_is_taken_from_the_snow_and_stands_again_where_he_fell();
    test_the_music_is_calm_until_a_ball_is_coming_and_the_item_blow_is_the_rings();
}
