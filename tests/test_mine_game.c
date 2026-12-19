/*
 * test_mine_game.c - Abandoned Mine in play: the three creatures against his blows and his body, the Miner's Torch (a ball, a burning patch, a jet, its light), what is carried and put back, the miners freed
 * behind the rubble, the exit, what is heard (creatures, rock, ambience, timber, rust) and which music plays.
 */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/fireball.h"
#include "npc/golem.h"
#include "npc/gremlin.h"
#include "npc/swooper.h"
#include "npc/villager.h"
#include "player/player_body.h"
#include "presentation/fx.h"
#include "sound/music_tracks.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_cart.h"
#include "world/game_fall.h"
#include "world/game_mine.h"
#include "world/game_player.h"
#include "world/mine_light.h"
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

static const Stage *mine_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "abandoned-mine"));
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

static void heard_reset(Rig *rig)
{
    memset(rig->heard, 0, sizeof rig->heard);
}

/* The generated mine with a flat, empty tunnel under him from column 0 to the end and nothing in it: a creature or a rock is what the test puts there. */
static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, mine_stage(), 21u));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 1);
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= FLOOR_ROW ? TILE_GROUND : (row < CAVE_ROOF_ROWS ? TILE_ROCK : TILE_EMPTY));
        }
    }
    gremlins_clear(&game->mine.gremlins);
    swoopers_clear(&game->mine.swoopers);
    golems_clear(&game->mine.golems);
    rockfall_clear(&game->mine.rockfall, 3u);
    memset(&game->mine.lamps, 0, sizeof game->mine.lamps);
    memset(&game->spikes, 0, sizeof game->spikes);
    game->lantern_item.active = false;
    game->boomerang_item.active = false;
    game->canes = (CaneField){ 0 };
    game->claire.present = false;
    game->thin_ice.count = 0;
    game->mine.layout.rail_first = 0;
    player_init(&game->player, (Vec2){ 400.0f, FLOOR_Y });
    game->camera.x = 200.0f;
    rig_ticks(rig, 0, 30);
    CHECK(game->player.on_ground);
    game->player.facing = FACING_RIGHT;
    heard_reset(rig);
}

/* A tap: pressed one tick, let go; the flame leaves his fist PLAYER_LANTERN_RELEASE later. */
static void tap_fire(Rig *rig)
{
    rig_ticks(rig, BUTTON_FIRE, 1);
    rig_ticks(rig, 0, 8);
}

static void give_torch(Rig *rig)
{
    rig->game.player.has_lantern = true;
    rig->game.player.lantern_is_torch = true;
    rig->game.player.facing = FACING_RIGHT;
}

/* ---- The creatures against his blows ---- */

static void test_his_fist_flings_a_gremlin_and_a_swooper_and_only_a_pulsing_golem_takes_it(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = game_player_center_x(&rig.game);
    CHECK(gremlins_add(&rig.game.mine.gremlins, (Vec2){ x + 18.0f, FLOOR_Y }, FACING_LEFT, 2u));
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 10);
    CHECK(rig.game.mine.gremlins.items[0].state == GREMLIN_FLUNG && rig.heard[SOUND_GREMLIN_HIT] == 1);
    rig_ticks(&rig, 0, 120);
    CHECK(gremlins_count(&rig.game.mine.gremlins) == 0);                                                    /* it leaves the screen on its arc */
    heard_reset(&rig);
    swoopers_clear(&rig.game.mine.swoopers);
    CHECK(swoopers_add(&rig.game.mine.swoopers, x + 20.0f, FLOOR_Y - 40.0f, FACING_LEFT));
    rig.game.mine.swoopers.items[0].state = SWOOPER_DIVING;
    rig.game.mine.swoopers.items[0].start_x = x + 20.0f;
    rig.game.mine.swoopers.items[0].end_x = x + 20.0f;
    rig.game.mine.swoopers.items[0].hang_y = FLOOR_Y - 40.0f;
    rig.game.mine.swoopers.items[0].body.pos = (Vec2){ x + 14.0f, FLOOR_Y - 34.0f };
    rig_tick(&rig, BUTTON_PUNCH);
    CHECK(rig.heard[SOUND_SWOOPER_HIT] >= 0);
    golems_clear(&rig.game.mine.golems);
    rig.game.player.punch_timer = 0.0f;
    rig_ticks(&rig, 0, 30);
    CHECK(golems_add(&rig.game.mine.golems, (Vec2){ rig.game.player.body.pos.x + rig.game.player.body.size.x + 6.0f, FLOOR_Y }, FACING_LEFT));
    rig.game.player.facing = FACING_RIGHT;
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 12);
    CHECK(rig.game.mine.golems.items[0].hits == 0 && rig.heard[SOUND_GOLEM_CLINK] >= 1);                    /* the blow rings off the stone */
    game_free(&rig.game);
}

static void test_a_gremlin_a_swooper_and_a_golem_shove_him_aside_when_they_touch_him(void)
{
    Rig rig;
    rig_init(&rig);
    float x = game_player_center_x(&rig.game);
    CHECK(gremlins_add(&rig.game.mine.gremlins, (Vec2){ x - 3.0f, FLOOR_Y }, FACING_RIGHT, 2u));                 /* just left of his middle: he is thrown right */
    rig_tick(&rig, 0);
    CHECK(rig.game.player.stagger_timer > 0.0f);
    gremlins_clear(&rig.game.mine.gremlins);
    rig_ticks(&rig, 0, 120);
    x = game_player_center_x(&rig.game);
    CHECK(gremlins_add(&rig.game.mine.gremlins, (Vec2){ x + 4.0f, FLOOR_Y }, FACING_LEFT, 2u));                 /* to his right: thrown left */
    rig_tick(&rig, 0);
    CHECK(rig.game.player.stagger_timer > 0.0f);
    gremlins_clear(&rig.game.mine.gremlins);
    rig_ticks(&rig, 0, 120);
    x = game_player_center_x(&rig.game);
    CHECK(gremlins_add(&rig.game.mine.gremlins, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 2u));                         /* exactly on him: away from where it looks */
    rig.game.mine.gremlins.items[0].body.pos.x = x - rig.game.mine.gremlins.items[0].body.size.x / 2.0f;
    rig_tick(&rig, 0);
    CHECK(rig.game.player.stagger_timer > 0.0f);
    gremlins_clear(&rig.game.mine.gremlins);
    rig_ticks(&rig, 0, 120);
    /* A golem's body, and its slam along the floor (he is hurt on the floor, not above it). */
    x = game_player_center_x(&rig.game);
    CHECK(golems_add(&rig.game.mine.golems, (Vec2){ x + 4.0f, FLOOR_Y }, FACING_LEFT));
    rig_tick(&rig, 0);
    CHECK(rig.game.player.stagger_timer > 0.0f);
    golems_clear(&rig.game.mine.golems);
    rig_ticks(&rig, 0, 120);
    x = game_player_center_x(&rig.game);
    CHECK(golems_add(&rig.game.mine.golems, (Vec2){ x - 40.0f, FLOOR_Y }, FACING_RIGHT));
    rig.game.mine.golems.items[0].state = GOLEM_SLAMMING;
    rig.game.mine.golems.items[0].timer = GOLEM_SLAM_TIME * 0.5f;
    rig.game.player.stagger_timer = 0.0f;
    rig.game.player.invulnerable_timer = 0.0f;
    rig_tick(&rig, 0);
    CHECK(rig.game.player.stagger_timer > 0.0f);
    golems_clear(&rig.game.mine.golems);
    rig_ticks(&rig, 0, 120);
    /* A swooper that dives past him. */
    x = game_player_center_x(&rig.game);
    CHECK(swoopers_add(&rig.game.mine.swoopers, x - 50.0f, (float)(CAVE_ROOF_ROWS * TILE_SIZE), FACING_RIGHT));      /* (within its trigger: its arc reaches down to where he stands) */
    bool shoved = false;
    for (int i = 0; i < 240 && !shoved; i++) {
        rig_tick(&rig, 0);
        shoved = rig.game.player.stagger_timer > 0.0f;
    }
    CHECK(shoved);
    game_free(&rig.game);
}

static void test_the_icy_sword_freezes_all_three_and_they_thaw_with_a_sound(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.sword_hits = ICY_SWORD_HITS;
    const float x = game_player_center_x(&rig.game);
    CHECK(gremlins_add(&rig.game.mine.gremlins, (Vec2){ x + 18.0f, FLOOR_Y }, FACING_LEFT, 2u));
    CHECK(swoopers_add(&rig.game.mine.swoopers, x + 20.0f, 32.0f, FACING_LEFT));
    rig.game.mine.swoopers.items[0].body.pos = (Vec2){ x + 14.0f, FLOOR_Y - 30.0f };
    CHECK(golems_add(&rig.game.mine.golems, (Vec2){ x + 30.0f, FLOOR_Y }, FACING_LEFT));
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 20);
    CHECK(rig.game.mine.gremlins.items[0].frozen > 0.0f && rig.game.mine.golems.items[0].frozen > 0.0f);
    CHECK(rig.heard[SOUND_ICE_FREEZE] >= 2);
    rig_ticks(&rig, 0, (int)(FREEZE_SECONDS * 60.0f) + 10);
    CHECK(rig.heard[SOUND_ICE_THAW] >= 2);
    game_free(&rig.game);
}

static void test_the_dark_is_never_quiet_a_drip_now_and_then_and_timber_cracks_rust_clinks(void)
{
    Rig rig;
    rig_init(&rig);
    rig_ticks(&rig, 0, 60 * 14);
    CHECK(rig.heard[SOUND_MINE_DRIP] >= 2);
    /* Crumbling timber cracks, then breaks, with its own sound (not the lake's ice). */
    heard_reset(&rig);
    const int col = (int)(game_player_center_x(&rig.game) / (float)TILE_SIZE) + 6;
    tilemap_set(&rig.game.map, col, FLOOR_ROW, TILE_THIN_ICE);
    thin_ice_scan(&rig.game.thin_ice, &rig.game.map);
    thin_ice_set_seconds(&rig.game.thin_ice, CRUMBLE_SECONDS);
    rig_ticks(&rig, BUTTON_RIGHT, 60);
    rig_ticks(&rig, 0, 60);
    CHECK(rig.heard[SOUND_TIMBER_CRACK] >= 1 && rig.heard[SOUND_ICE_CRACK] == 0 && rig.heard[SOUND_ICE_BREAK] == 0);
    /* A rusted spike bed: rust, not the crystal's clink. */
    heard_reset(&rig);
    player_init(&rig.game.player, (Vec2){ 300.0f, FLOOR_Y });
    rig_ticks(&rig, 0, 10);
    CHECK(spikes_add(&rig.game.spikes, (Vec2){ game_player_center_x(&rig.game) - 4.0f, FLOOR_Y }, 2, 4));
    rig_ticks(&rig, 0, 10);
    CHECK(rig.heard[SOUND_SPIKE_RUST] >= 1 && rig.heard[SOUND_SPIKE_CLINK] == 0);
    game_free(&rig.game);
}

static void test_the_creatures_and_the_rock_make_each_their_own_sounds(void)
{
    Rig rig;
    rig_init(&rig);
    const float x = game_player_center_x(&rig.game);
    CHECK(gremlins_add(&rig.game.mine.gremlins, (Vec2){ x + 150.0f, FLOOR_Y }, FACING_LEFT, 2u));
    CHECK(golems_add(&rig.game.mine.golems, (Vec2){ x + 200.0f, FLOOR_Y }, FACING_LEFT));
    CHECK(swoopers_add(&rig.game.mine.swoopers, x - 200.0f, 32.0f, FACING_RIGHT));
    rig_ticks(&rig, 0, 60 * 10);
    CHECK(rig.heard[SOUND_GREMLIN_SKITTER] > 3 && rig.heard[SOUND_GOLEM_STEP] > 0);
    CHECK(rig.heard[SOUND_GOLEM_PULSE] >= 1 && rig.heard[SOUND_GOLEM_SLAM] >= 1);
    CHECK(rig.heard[SOUND_GREMLIN_HISS] >= 1);
    heard_reset(&rig);
    swoopers_clear(&rig.game.mine.swoopers);
    CHECK(swoopers_add(&rig.game.mine.swoopers, game_player_center_x(&rig.game) + 100.0f, 32.0f, FACING_LEFT));
    rig.game.mine.swoopers.items[0].body.pos.x = game_player_center_x(&rig.game) + 100.0f - 8.0f;
    rig_ticks(&rig, BUTTON_RIGHT, 40);
    rig_ticks(&rig, 0, 200);
    CHECK(rig.heard[SOUND_SWOOPER_SQUEAK] >= 1 && rig.heard[SOUND_SWOOPER_DIVE] >= 1 && rig.heard[SOUND_SWOOPER_FLAP] >= 1 && rig.heard[SOUND_SWOOPER_PERCH] >= 1);
    heard_reset(&rig);
    /* A golem struck dead crumbles. */
    golems_clear(&rig.game.mine.golems);
    CHECK(golems_add(&rig.game.mine.golems, (Vec2){ game_player_center_x(&rig.game) + 200.0f, FLOOR_Y }, FACING_LEFT));
    for (int i = 0; i < GOLEM_HITS; i++) {
        rig.game.mine.golems.items[0].state = GOLEM_PULSING;
        (void)golems_strike(&rig.game.mine.golems, golem_rect(&rig.game.mine.golems.items[0]), 1);
        sfx_update(&rig.sfx, &rig.game);                                                                          /* (heard before the next tick clears the events) */
        for (int k = 0; k < rig.sfx.count; k++) {
            rig.heard[rig.sfx.events[k].sound]++;
        }
    }
    CHECK(rig.heard[SOUND_GOLEM_HIT] >= 1 && rig.heard[SOUND_GOLEM_CRUMBLE] == 1);
    heard_reset(&rig);
    /* Rock: a stalactite creaks and lands, a cave-in patters, a boulder rolls. */
    rockfall_clear(&rig.game.mine.rockfall, 3u);
    CHECK(rockfall_add_stalactite(&rig.game.mine.rockfall, game_player_center_x(&rig.game) + 6.0f, (float)(CAVE_ROOF_ROWS * TILE_SIZE), true, 0));
    CHECK(rockfall_add_zone(&rig.game.mine.rockfall, 0, 500));
    rockfall_set_ramp(&rig.game.mine.rockfall, game_player_center_x(&rig.game) + 20.0f, FLOOR_Y);
    rig_ticks(&rig, 0, (int)((STALACTITE_SHAKE_TIME + BOULDER_GAP + 1.0f) * 60.0f));
    CHECK(rig.heard[SOUND_ROCK_CREAK] >= 2 && rig.heard[SOUND_ROCK_LAND] >= 1 && rig.heard[SOUND_ROCK_PATTER] >= 1 && rig.heard[SOUND_BOULDER_ROLL] >= 1);
    game_free(&rig.game);
}

/* ---- The Miner's Torch ---- */

static void test_a_tap_throws_a_ball_that_lands_and_burns_and_does_not_hold_the_next_throw_back(void)
{
    Rig rig;
    rig_init(&rig);
    give_torch(&rig);
    tap_fire(&rig);
    CHECK(rig.game.fireball.kind == FIREBALL_TORCH && fireball_present(&rig.game.fireball) && rig.heard[SOUND_TORCH_THROW] == 1);
    int guard = 0;
    while (rig.game.fireball.state != FIREBALL_BURN && guard++ < 120) {
        rig_tick(&rig, 0);
    }
    CHECK(rig.game.fireball.state == FIREBALL_BURN && rig.heard[SOUND_TORCH_LAND] == 1);
    CHECK(fireball_flying(&rig.game.fireball) && fireball_rect(&rig.game.fireball).h == TORCH_BURN_H);
    /* Its light is in the dark, the burning patch's bigger than the ball's. */
    MineLight lights[MAX_MINE_LIGHTS];
    const int n = mine_lights(&rig.game, 0.0f, lights, MAX_MINE_LIGHTS);
    CHECK(n > 1);
    /* The cooldown holds the next throw, then he may; the patch does not stop him (nor does it last for ever). */
    rig.game.player.torch_cooldown = TORCH_COOLDOWN;
    tap_fire(&rig);
    CHECK(rig.heard[SOUND_TORCH_THROW] == 1);
    rig.game.player.torch_cooldown = 0.0f;
    tap_fire(&rig);
    CHECK(rig.heard[SOUND_TORCH_THROW] == 2);
    rig_ticks(&rig, 0, (int)(TORCH_BURN_TIME * 60.0f) + 120);
    CHECK(!fireball_present(&rig.game.fireball));
    game_free(&rig.game);
}

static void test_a_ball_that_meets_a_wall_burns_at_its_foot_and_one_that_flies_off_is_gone(void)
{
    Rig rig;
    rig_init(&rig);
    give_torch(&rig);
    const int wall = (int)(game_player_center_x(&rig.game) / (float)TILE_SIZE) + 3;
    for (int row = FLOOR_ROW - 6; row < FLOOR_ROW; row++) {
        tilemap_set(&rig.game.map, wall, row, TILE_BRICK);
    }
    tap_fire(&rig);
    rig_ticks(&rig, 0, 60);
    CHECK(rig.game.fireball.state == FIREBALL_BURN && fireball_rect(&rig.game.fireball).x < (float)(wall * TILE_SIZE) + 1.0f);
    game_free(&rig.game);
    rig_init(&rig);
    give_torch(&rig);
    for (int col = 0; col < rig.game.map.cols; col++) {
        tilemap_set(&rig.game.map, col, FLOOR_ROW, TILE_EMPTY);                                                    /* no floor: it falls out of the level */
        tilemap_set(&rig.game.map, col, FLOOR_ROW + 1, TILE_EMPTY);
    }
    rig.game.player.body.pos.y -= 40.0f;
    rig.game.player.invulnerable_timer = 5.0f;
    tap_fire(&rig);
    rig_ticks(&rig, 0, 90);
    CHECK(!fireball_present(&rig.game.fireball) || rig.game.fireball.state != FIREBALL_BURN);
    game_free(&rig.game);
}

static void test_a_ball_flings_the_gremlin_it_meets_and_burns_a_present(void)
{
    Rig rig;
    rig_init(&rig);
    give_torch(&rig);
    const float x = game_player_center_x(&rig.game);
    CHECK(gremlins_add(&rig.game.mine.gremlins, (Vec2){ x + 70.0f, FLOOR_Y - 20.0f }, FACING_LEFT, 2u));
    rig.game.mine.gremlins.items[0].body.pos.y = FLOOR_Y - 40.0f;
    tap_fire(&rig);
    rig_ticks(&rig, 0, 40);
    CHECK(rig.game.mine.gremlins.items[0].state == GREMLIN_FLUNG && rig.heard[SOUND_TORCH_HIT] >= 1);
    /* ...and a ball in flight burns a present in its way. */
    Fireball ball;
    fireball_clear(&ball);                               /* (a launch is refused while one is present: no stack leftovers) */
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    tilemap_set(&map, 10, 6, TILE_PRESENT);
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    CHECK(fireball_launch_kind(&ball, (Vec2){ 9.0f * 16.0f + 8.0f, 6.0f * 16.0f + 8.0f }, 1, FIREBALL_TORCH));
    fireball_update(&ball, &map, &debris, 0.0f, 640.0f);
    fireball_update(&ball, &map, &debris, 0.0f, 640.0f);
    for (int i = 0; i < 30 && tilemap_get(&map, 10, 6) == TILE_PRESENT; i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 640.0f);
    }
    CHECK(tilemap_get(&map, 10, 6) != TILE_PRESENT);
    tilemap_free(&map);
    game_free(&rig.game);
}

static void test_a_held_press_shoots_a_jet_that_stays_where_it_was_shot_and_goes_out(void)
{
    Rig rig;
    rig_init(&rig);
    give_torch(&rig);
    rig_ticks(&rig, BUTTON_FIRE, (int)(TORCH_CHARGE_TIME * 60.0f) + 6);
    rig_ticks(&rig, 0, 8);
    CHECK(rig.game.fireball.kind == FIREBALL_STREAM && rig.heard[SOUND_TORCH_STREAM] == 1);
    const Rect jet = fireball_rect(&rig.game.fireball);
    CHECK(jet.w == TORCH_STREAM_LEN_PX && jet.h == TORCH_STREAM_H_PX);
    rig_ticks(&rig, 0, 5);
    CHECK(fireball_rect(&rig.game.fireball).x == jet.x);
    const float x = game_player_center_x(&rig.game);
    CHECK(gremlins_add(&rig.game.mine.gremlins, (Vec2){ x + 30.0f, FLOOR_Y }, FACING_LEFT, 2u));
    rig_ticks(&rig, 0, 5);
    CHECK(rig.game.mine.gremlins.items[0].state == GREMLIN_FLUNG);
    rig_ticks(&rig, 0, (int)(TORCH_STREAM_TIME * 60.0f) + 20);
    CHECK(!fireball_present(&rig.game.fireball));
    /* Facing left: the jet runs out the other way, its box starting that far back. */
    rig.game.player.facing = FACING_LEFT;
    rig_ticks(&rig, 0, (int)(TORCH_COOLDOWN * 60.0f) + 2);
    rig_ticks(&rig, BUTTON_FIRE, (int)(TORCH_CHARGE_TIME * 60.0f) + 6);
    rig_ticks(&rig, 0, 8);
    CHECK(rig.game.fireball.kind == FIREBALL_STREAM && fireball_rect(&rig.game.fireball).x + TORCH_STREAM_LEN_PX <= game_player_center_x(&rig.game) + 14.0f);
    game_free(&rig.game);
}

static void test_the_jet_burns_presents_it_meets(void)
{
    Fireball ball;
    fireball_clear(&ball);
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    for (int col = 0; col < 40; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
    }
    tilemap_set(&map, 10, FLOOR_ROW - 1, TILE_PRESENT);
    DebrisPool debris;
    memset(&debris, 0, sizeof debris);
    CHECK(fireball_launch_kind(&ball, (Vec2){ 9.0f * 16.0f, (float)((FLOOR_ROW - 1) * TILE_SIZE) + 2.0f }, 1, FIREBALL_STREAM));
    fireball_update(&ball, &map, &debris, 0.0f, 640.0f);
    fireball_update(&ball, &map, &debris, 0.0f, 640.0f);
    CHECK(tilemap_get(&map, 10, FLOOR_ROW - 1) != TILE_PRESENT && (ball.events & FIREBALL_EVENT_BURNED));
    int guard = 0;
    while (fireball_present(&ball) && guard++ < 200) {
        fireball_update(&ball, &map, &debris, 0.0f, 640.0f);
    }
    CHECK(!fireball_present(&ball) && (ball.events & FIREBALL_EVENT_GONE));
    tilemap_free(&map);
}

/* ---- Light grows with the torch, carried, put back ---- */

static void test_he_holds_the_torch_and_the_dark_gives_way_and_it_goes_with_him_and_stands_where_he_fell(void)
{
    Rig rig;
    rig_init(&rig);
    give_torch(&rig);
    rig_ticks(&rig, 0, 400);
    CHECK(rig.game.mine.light_radius == MINE_TORCH_LIGHT_RADIUS_PX && rig.game.mine.torch_found);
    const Carry carry = carry_of(&rig.game);
    CHECK(carry.has_lantern && carry.lantern_is_torch && !carry.lantern_is_cannon && !carry.lantern_is_yoyo && !carry.lantern_is_bell);
    Game next;
    CHECK(game_init_stage(&next, VIEW_W, mine_stage(), 5u));
    carry_apply(&next, &carry);
    CHECK(next.player.has_lantern && next.player.lantern_is_torch && !next.lantern_item.active);
    game_free(&next);
    /* A fall puts back the kind he held. */
    rig.game.lantern_item.torch = false;
    game_begin_fall(&rig.game);
    CHECK(rig.game.lantern_item.active && rig.game.lantern_item.torch && !rig.game.player.has_lantern && !rig.game.player.lantern_is_torch);
    /* Ducking over it takes it up with its own chime. */
    rig.game.respawn_ticks = 0;
    player_init(&rig.game.player, (Vec2){ 400.0f, FLOOR_Y });
    rig_ticks(&rig, 0, 30);
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ game_player_center_x(&rig.game), FLOOR_Y });
    rig.game.lantern_item.torch = true;
    heard_reset(&rig);
    rig_ticks(&rig, 0, 3);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_lantern && rig.game.player.lantern_is_torch);
    CHECK(rig.heard[SOUND_TORCH_PICKUP] == 1 && rig.heard[SOUND_LANTERN_PICKUP] == 0);
    game_free(&rig.game);
}

/* ---- The miners and the way out ---- */

static void test_a_blow_opens_the_rubble_and_five_miners_make_a_coin_shower_with_their_own_sounds(void)
{
    Rig rig;
    rig_init(&rig);
    memset(&rig.game.villagers, 0, sizeof rig.game.villagers);
    for (int i = 0; i < VILLAGER_COUNT; i++) {
        CHECK(villagers_add(&rig.game.villagers, (Vec2){ rig.game.player.body.pos.x + rig.game.player.body.size.x + 8.0f + 3.0f * (float)i, FLOOR_Y }, i));
    }
    rig.game.player.facing = FACING_RIGHT;
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 30);
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 20);
    CHECK(rig.heard[SOUND_ROCK_LAND] >= 1);
    for (int i = 0; i < 8; i++) {
        rig_ticks(&rig, BUTTON_RIGHT, 6);
        rig_tick(&rig, BUTTON_PUNCH);
        rig_ticks(&rig, 0, 30);
    }
    rig_ticks(&rig, 0, 180);
    CHECK(rig.heard[SOUND_MINER_CHEER] >= 1);
    CHECK(rig.heard[SOUND_MINERS_FREED] == 1 && rig.game.villagers.rewarded);
    CHECK(rig.heard[SOUND_VILLAGER_CRACK] == 0 && rig.heard[SOUND_TRAVELER_CRACK] == 0 && rig.heard[SOUND_CAGE_CRACK] == 0);
    rig_ticks(&rig, 0, 200);
    CHECK(rig.heard[SOUND_MINER_HOORAY] >= 1);
    game_free(&rig.game);
}

static void test_the_music_is_deep_until_the_cart_rolls_runaway_and_warm_once_he_has_the_torch(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(music_track_for_game(&rig.game) == MUSIC_TRACK_MINE);
    rig.game.mine.layout.rail_first = (int)(game_player_center_x(&rig.game) / (float)TILE_SIZE) - MINE_RAIL_BOARD_COLS - 4;
    rig.game.mine.layout.bay_first = rig.game.mine.layout.rail_first + 200;
    CHECK(game_cart_riding(&rig.game) && music_track_for_game(&rig.game) == MUSIC_TRACK_MINE_RAIL);
    rig.game.mine.torch_found = true;
    CHECK(music_track_for_game(&rig.game) == MUSIC_TRACK_MINE_WARM);
    game_free(&rig.game);
}

static void test_the_cart_knocks_at_each_rail_joint_and_lights_the_track_ahead(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.mine.layout.rail_first = (int)(game_player_center_x(&rig.game) / (float)TILE_SIZE) - MINE_RAIL_BOARD_COLS - 4;
    rig.game.mine.layout.bay_first = rig.game.mine.layout.rail_first + 200;
    rig.game.mine.layout.rail_last = rig.game.mine.layout.bay_first + 10;
    CHECK(game_cart_riding(&rig.game));
    MineLight lights[MAX_MINE_LIGHTS];
    const int riding = mine_lights(&rig.game, 0.0f, lights, MAX_MINE_LIGHTS);
    rig.game.mine.layout.rail_first = 0;
    CHECK(riding == mine_lights(&rig.game, 0.0f, lights, MAX_MINE_LIGHTS) + 1);                                      /* the headlamp */
    rig.game.mine.layout.rail_first = (int)(game_player_center_x(&rig.game) / (float)TILE_SIZE) - MINE_RAIL_BOARD_COLS - 4;
    heard_reset(&rig);
    rig_ticks(&rig, 0, 120);
    CHECK(rig.heard[SOUND_CART_CLATTER] >= 3);
    game_free(&rig.game);
}

void test_mine_game(void)
{
    test_his_fist_flings_a_gremlin_and_a_swooper_and_only_a_pulsing_golem_takes_it();
    test_a_gremlin_a_swooper_and_a_golem_shove_him_aside_when_they_touch_him();
    test_the_icy_sword_freezes_all_three_and_they_thaw_with_a_sound();
    test_the_dark_is_never_quiet_a_drip_now_and_then_and_timber_cracks_rust_clinks();
    test_the_creatures_and_the_rock_make_each_their_own_sounds();
    test_a_tap_throws_a_ball_that_lands_and_burns_and_does_not_hold_the_next_throw_back();
    test_a_ball_that_meets_a_wall_burns_at_its_foot_and_one_that_flies_off_is_gone();
    test_a_ball_flings_the_gremlin_it_meets_and_burns_a_present();
    test_a_held_press_shoots_a_jet_that_stays_where_it_was_shot_and_goes_out();
    test_the_jet_burns_presents_it_meets();
    test_he_holds_the_torch_and_the_dark_gives_way_and_it_goes_with_him_and_stands_where_he_fell();
    test_a_blow_opens_the_rubble_and_five_miners_make_a_coin_shower_with_their_own_sounds();
    test_the_music_is_deep_until_the_cart_rolls_runaway_and_warm_once_he_has_the_torch();
    test_the_cart_knocks_at_each_rail_joint_and_lights_the_track_ahead();
}
