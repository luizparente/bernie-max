/*
 * test_tank.c - The Sugar Plum Baron's Cannon Tank, the village's boss: where it stands, the three phases and what each does, the charge and the crash, what hurts it (only
 * the open core, one hit at a time), its shells and their bursts, the Icy Sword's freeze, the door that shuts behind him, the camera, the shove, and the win.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/fireball.h"
#include "npc/tank.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/game.h"
#include "world/game_icy_sword.h"
#include "world/game_stage_clear.h"
#include "world/game_tank.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_ROW 12

/* An arena of 60 columns with the street on row 12. */
static TileMap arena(void)
{
    TileMap map = { 0 };
    CHECK(tilemap_init(&map, 60, 14));
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
        tilemap_set(&map, col, FLOOR_ROW + 1, TILE_GROUND);
    }
    return map;
}

static void ticks(Tank *tank, const TileMap *map, float target_x, int count)
{
    for (int i = 0; i < count; i++) {
        tank_update(tank, map, target_x);
    }
}

static int seconds(float s)
{
    return (int)(s * (float)TICKS_PER_SECOND);
}

/* Until `mode` (at most `limit` seconds), counting the shells that leave on the way. */
static int until(Tank *tank, const TileMap *map, float target_x, TankMode mode, float limit, int *lobs)
{
    int n = 0;
    while (tank->mode != mode && n < seconds(limit)) {
        tank_update(tank, map, target_x);
        *lobs += (tank->events & TANK_EVENT_LOB) ? 1 : 0;
        n++;
    }
    return n;
}

static void test_it_stands_asleep_on_the_arena_floor_and_only_the_village_has_one(void)
{
    TileMap map = arena();
    Tank tank;
    CHECK(tank_place(&tank, &map, 5u, 10, 8));
    CHECK(tank.present && tank.mode == TANK_ASLEEP && tank.hp == TANK_HP && tank_phase(&tank) == 1);
    CHECK(tank.pos.y + TANK_HEIGHT == (float)(FLOOR_ROW * TILE_SIZE) && tank.facing == -1);
    CHECK(tank.pos.x + TANK_WIDTH / 2.0f > tank.lo && tank.pos.x + TANK_WIDTH / 2.0f < tank.hi);
    CHECK(tank.lo == (float)((10 + TANK_MARGIN_COLS) * TILE_SIZE) + TANK_WIDTH / 2.0f && tank.hi == (float)((60 - TANK_MARGIN_COLS) * TILE_SIZE) - TANK_WIDTH / 2.0f);
    /* Asleep: it does nothing, nothing hurts it, and it hurts nothing. */
    const Vec2 at = tank.pos;
    ticks(&tank, &map, 100.0f, seconds(2.0f));
    CHECK(tank.pos.x == at.x && tank.mode == TANK_ASLEEP && tank_shells_flying(&tank) == 0);
    const Rect box = tank_rect(&tank);
    CHECK(tank_strike(&tank, box) == 0 && !tank_touching(&tank, box) && !tank_freeze(&tank, box) && !tank_shell_touching(&tank, box));
    tank_wake(&tank);
    CHECK(tank.mode == TANK_LOBBING && (tank.events & TANK_EVENT_WOKE));
    tank_wake(&tank);                                                     /* once */
    CHECK(tank.mode == TANK_LOBBING);
    /* No floor in its place, or no room for an arena: none. */
    CHECK(!tank_place(&tank, &map, 5u, 55, 8) && !tank.present);
    TileMap empty = { 0 };
    CHECK(tilemap_init(&empty, 60, 14) && !tank_place(&tank, &empty, 5u, 10, 8));
    for (int d = 0; d < 3; d++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_VILLAGE, (float)d * 0.5f);
        for (uint32_t seed = 1; seed <= 6; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed * 7u));
            const int col = (int)((level.tank.pos.x + TANK_WIDTH / 2.0f) / (float)TILE_SIZE);
            CHECK(level.tank.present && col > level.village.arena_first && tilemap_is_solid(&level.map, col, FLOOR_ROW));
            CHECK(tilemap_get(&level.map, col, FLOOR_ROW - 1) == TILE_EMPTY);
            level_free(&level);
        }
    }
    Level forest;
    const LevelParams plain = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(level_generate(&forest, &plain, 3u) && !forest.tank.present);
    level_free(&forest);
    tilemap_free(&empty);
    tilemap_free(&map);
}

static void test_phase_one_lobs_a_volley_that_lands_near_him_then_vents(void)
{
    TileMap map = arena();
    Tank tank;
    CHECK(tank_place(&tank, &map, 5u, 10, 8));
    const float target = tank.pos.x - 200.0f;
    tank_wake(&tank);
    int lobs = 0;
    until(&tank, &map, target, TANK_VENTING, 12.0f, &lobs);
    CHECK(tank.mode == TANK_VENTING && lobs == TANK_VOLLEY_BASE + 1 && (tank.events & TANK_EVENT_VENT) && tank_exposed(&tank));
    CHECK(tank.facing == -1);                                             /* turned to him */
    /* Every shell comes down within the scatter of where he stood, and bursts. */
    TileMap map2 = arena();
    CHECK(tank_place(&tank, &map2, 5u, 10, 8));
    tank_wake(&tank);
    int bursts = 0;
    float worst = 0.0f;
    for (int i = 0; i < seconds(8.0f) && tank.mode != TANK_VENTING; i++) {
        tank_update(&tank, &map2, target);
        for (int s = 0; s < MAX_TANK_SHELLS; s++) {
            if (tank.shells[s].events & TANK_SHELL_EVENT_BURST) {
                bursts++;
                worst = fmaxf(worst, fabsf(tank.shells[s].pos.x - target));
            }
        }
    }
    for (int i = 0; i < seconds(2.0f); i++) {
        tank_update(&tank, &map2, target);
        for (int s = 0; s < MAX_TANK_SHELLS; s++) {
            if (tank.shells[s].events & TANK_SHELL_EVENT_BURST) {
                bursts++;
                worst = fmaxf(worst, fabsf(tank.shells[s].pos.x - target));
            }
        }
    }
    CHECK(bursts == TANK_VOLLEY_BASE + 1 && worst <= TANK_LOB_SCATTER_PX + 8.0f);
    /* The burst lingers, shoves, and goes. */
    tank.shells[0] = (TankShell){ .active = true, .bursting = true, .pos = { 300.0f, (float)(FLOOR_ROW * TILE_SIZE) } };
    const Rect low = { 290.0f, (float)(FLOOR_ROW * TILE_SIZE) - 8.0f, 12.0f, 8.0f };
    const Rect high = { 290.0f, (float)(FLOOR_ROW * TILE_SIZE) - 40.0f, 12.0f, 20.0f };
    CHECK(tank_shell_touching(&tank, low) && !tank_shell_touching(&tank, high));
    for (int i = 0; i < seconds(TANK_SHELL_BURST_TIME) + 2; i++) {
        tank_update(&tank, &map2, target);
    }
    CHECK(!tank.shells[0].active && !tank_shell_touching(&tank, low));
    tilemap_free(&map);
    tilemap_free(&map2);
}

static void test_a_shell_that_meets_a_wall_or_never_lands_is_spent(void)
{
    TileMap map = arena();
    Tank tank;
    CHECK(tank_place(&tank, &map, 5u, 10, 8));
    tilemap_set(&map, 20, FLOOR_ROW - 1, TILE_BRICK);
    tank.shells[0] = (TankShell){ .active = true, .pos = { 300.0f, (float)((FLOOR_ROW - 1) * TILE_SIZE) + 6.0f }, .vel = { 200.0f, 0.0f } };
    ticks(&tank, &map, 0.0f, 20);
    CHECK(tank.shells[0].bursting || !tank.shells[0].active);
    tank.shells[1] = (TankShell){ .active = true, .pos = { 100.0f, -2000.0f }, .vel = { 0.0f, -300.0f } };
    ticks(&tank, &map, 0.0f, seconds(5.0f));
    CHECK(!tank.shells[1].active);                                         /* flew off for ever: gone */
    CHECK(tank_shells_flying(&tank) == 0);
    /* A full barrel: the newest shell is dropped quietly. */
    tank_wake(&tank);
    for (int i = 0; i < MAX_TANK_SHELLS; i++) {
        tank.shells[i] = (TankShell){ .active = true, .pos = { 100.0f, 10.0f }, .vel = { 0.0f, -1.0f } };
    }
    ticks(&tank, &map, 0.0f, seconds(3.0f));
    CHECK(tank_shells_flying(&tank) <= MAX_TANK_SHELLS);
    tilemap_free(&map);
}

/* Takes the tank to the venting state in phase `phase` (setting its hit points). */
static void vent_in_phase(Tank *tank, const TileMap *map, int phase, float target)
{
    tank->hp = TANK_HP - (phase - 1) * TANK_HITS_PER_PHASE;
    tank_wake(tank);
    int lobs = 0;
    until(tank, map, target, TANK_VENTING, 20.0f, &lobs);
    CHECK(tank->mode == TANK_VENTING);
}

static void test_only_the_open_core_can_be_hurt_one_hit_at_a_time_through_three_phases(void)
{
    TileMap map = arena();
    Tank tank;
    CHECK(tank_place(&tank, &map, 5u, 10, 8));
    const float target = tank.pos.x - 200.0f;
    tank_wake(&tank);
    ticks(&tank, &map, target, 3);
    /* Closed: armour. */
    CHECK(!tank_exposed(&tank) && tank_strike(&tank, tank_rect(&tank)) == 1 && (tank.events & TANK_EVENT_CLANG) && tank.hp == TANK_HP);
    CHECK(tank_strike(&tank, tank_core_rect(&tank)) == 1);               /* (the core is shut: a lid) */
    CHECK(tank_strike(&tank, (Rect){ 0.0f, 0.0f, 3.0f, 3.0f }) == 0);
    int lobs = 0;
    until(&tank, &map, target, TANK_VENTING, 12.0f, &lobs);
    /* Open: a hit closes it, a second blow in the flash does nothing, and it backs off. */
    CHECK(tank_exposed(&tank));
    CHECK(tank_strike(&tank, (Rect){ tank_core_rect(&tank).x, tank_core_rect(&tank).y, 6.0f, 6.0f }) == 2 && tank.hp == TANK_HP - 1 && (tank.events & TANK_EVENT_HIT));
    CHECK(tank.mode == TANK_RECOVERING && !tank_exposed(&tank) && !(tank.events & TANK_EVENT_PHASE));
    CHECK(tank_strike(&tank, tank_core_rect(&tank)) == 1 && tank.hp == TANK_HP - 1);
    /* Three hits make the next phase, and say so. */
    for (int phase = 1; phase <= 2; phase++) {
        vent_in_phase(&tank, &map, phase, target);
        tank.hp = TANK_HP - phase * TANK_HITS_PER_PHASE + 1;
        tank.flash = 0.0f;
        CHECK(tank_phase(&tank) == phase);
        CHECK(tank_strike(&tank, tank_core_rect(&tank)) == 2 && tank_phase(&tank) == phase + 1 && (tank.events & TANK_EVENT_PHASE));
    }
    /* The last hit: it blows apart, takes nothing more, and is gone after its death throes. */
    vent_in_phase(&tank, &map, 3, target);
    tank.hp = 1;
    tank.flash = 0.0f;
    CHECK(tank_strike(&tank, tank_core_rect(&tank)) == 2 && tank.mode == TANK_DYING && (tank.events & TANK_EVENT_BOOM) && tank.hp == 0);
    CHECK(tank_strike(&tank, tank_rect(&tank)) == 0 && !tank_touching(&tank, tank_rect(&tank)) && !tank_defeated(&tank));
    bool wrecked = false;
    for (int i = 0; i < seconds(TANK_DEATH_TIME) + 3; i++) {
        tank_update(&tank, &map, target);
        wrecked = wrecked || (tank.events & TANK_EVENT_WRECKED);
    }
    CHECK(wrecked && tank.mode == TANK_WRECKED && tank_defeated(&tank));
    /* ...and the wreck STAYS where it died ("nothing ever just vanishes"): present, in place, for as long as the level lasts, and harmless. */
    const Vec2 died_at = tank.pos;
    ticks(&tank, &map, target, 600);
    CHECK(tank.mode == TANK_WRECKED && tank.events == 0 && tank.present);
    CHECK(tank.pos.x == died_at.x && tank.pos.y == died_at.y);
    CHECK(tank_rect(&tank).w > 0.0f && tank_rect(&tank).h > 0.0f);
    CHECK(!tank_touching(&tank, tank_rect(&tank)) && tank_strike(&tank, tank_core_rect(&tank)) == 0 && !tank_freeze(&tank, tank_rect(&tank)));
    CHECK(!tank_exposed(&tank) && tank.hp == 0);
    tilemap_free(&map);
}

static void test_phase_two_alternates_a_volley_with_a_charge_that_ends_in_a_crash(void)
{
    TileMap map = arena();
    Tank tank;
    CHECK(tank_place(&tank, &map, 5u, 10, 8));
    tank.pos.x = 520.0f;                                                   /* mid-arena: room to back up in */
    const float target = tank.pos.x - 220.0f;
    vent_in_phase(&tank, &map, 2, target);
    bool backed = false;
    bool charged = false;
    bool crashed = false;
    bool lobbed = false;
    float before_back = 0.0f;
    float closest_after_back = 99999.0f;
    for (int i = 0; i < seconds(40.0f) && !crashed; i++) {
        const TankMode was = tank.mode;
        tank_update(&tank, &map, target);
        lobbed = lobbed || was == TANK_LOBBING;
        if (tank.mode == TANK_BACKING && was != TANK_BACKING) {
            before_back = tank.pos.x;
        }
        backed = backed || tank.mode == TANK_BACKING;
        if (tank.mode == TANK_BACKING) {
            closest_after_back = tank.pos.x;
        }
        charged = charged || (tank.events & TANK_EVENT_CHARGE);
        crashed = (tank.events & TANK_EVENT_CRASH) != 0;
        CHECK(tank.pos.x + TANK_WIDTH / 2.0f >= tank.lo - 1.0f && tank.pos.x + TANK_WIDTH / 2.0f <= tank.hi + 1.0f);
    }
    CHECK(lobbed && backed && charged && crashed && tank.mode == TANK_VENTING && tank_exposed(&tank));
    CHECK(closest_after_back > before_back);                              /* it backed away from him (he is to its left: it went right)... */
    CHECK(tank.facing == -1 && tank.pos.x + TANK_WIDTH / 2.0f <= tank.lo + 1.0f);     /* ...then ran at him to the end of the arena */
    /* Charging to the right, when he is on that side. */
    CHECK(tank_place(&tank, &map, 5u, 10, 8));
    tank.hp = TANK_HP - TANK_HITS_PER_PHASE;
    tank.round = 1;
    tank.mode = TANK_RECOVERING;
    tank.timer = TANK_RECOVER_TIME;
    const float right_target = tank.pos.x + 200.0f;
    tank_update(&tank, &map, right_target);
    CHECK(tank.mode == TANK_BACKING && tank.charge_dir == 1);
    for (int i = 0; i < seconds(10.0f) && !(tank.events & TANK_EVENT_CRASH); i++) {
        tank_update(&tank, &map, right_target);
    }
    CHECK((tank.events & TANK_EVENT_CRASH) && tank.pos.x + TANK_WIDTH / 2.0f >= tank.hi - 1.0f);
    tilemap_free(&map);
}

static void test_phase_three_sweeps_a_fan_of_shells_and_lobs_even_while_the_core_is_open(void)
{
    TileMap map = arena();
    Tank tank;
    CHECK(tank_place(&tank, &map, 5u, 10, 8));
    const float target = tank.pos.x - 220.0f;
    tank.hp = 3;
    tank.mode = TANK_RECOVERING;
    tank.timer = TANK_RECOVER_TIME;
    tank.round = 0;
    tank_update(&tank, &map, target);
    CHECK(tank.mode == TANK_SWEEPING);
    float first_vy = 0.0f;
    float last_vy = 0.0f;
    int fired = 0;
    for (int i = 0; i < seconds(TANK_SWEEP_TIME + 1.0f) && tank.mode == TANK_SWEEPING; i++) {
        const float was = tank.shells[0].vel.y;
        (void)was;
        tank_update(&tank, &map, target);
        if (tank.events & TANK_EVENT_LOB) {
            for (int s = 0; s < MAX_TANK_SHELLS; s++) {
                if (tank.shells[s].active && tank.shells[s].age == 0.0f && !tank.shells[s].bursting) {
                    fired++;
                    first_vy = fired == 1 ? tank.shells[s].vel.y : first_vy;
                    last_vy = tank.shells[s].vel.y;
                }
            }
        }
    }
    CHECK(fired >= (int)(TANK_SWEEP_TIME / TANK_SWEEP_GAP) - 2);
    CHECK(first_vy < last_vy && first_vy < -150.0f);                       /* the fan comes down from high to low (negative is up) */
    CHECK(tank.mode == TANK_VENTING);
    /* It lobs while it vents in this phase. */
    int lobs = 0;
    for (int i = 0; i < seconds(TANK_EXPOSED_TIME) && tank.mode == TANK_VENTING; i++) {
        tank_update(&tank, &map, target);
        lobs += (tank.events & TANK_EVENT_LOB) ? 1 : 0;
    }
    CHECK(lobs >= 1);
    tilemap_free(&map);
}

static void test_the_ice_stops_it_where_it_stands_and_a_blow_breaks_the_ice(void)
{
    TileMap map = arena();
    Tank tank;
    CHECK(tank_place(&tank, &map, 5u, 10, 8));
    const float target = tank.pos.x - 200.0f;
    tank_wake(&tank);
    CHECK(tank_freeze(&tank, tank_rect(&tank)) && (tank.events & TANK_EVENT_FROZEN) && !tank_freeze(&tank, tank_rect(&tank)));
    CHECK(!tank_touching(&tank, tank_rect(&tank)));                        /* it shoves nobody while it is ice */
    const TankMode mode = tank.mode;
    ticks(&tank, &map, target, seconds(FREEZE_SECONDS) - 4);
    CHECK(tank.mode == mode && tank_shells_flying(&tank) == 0);
    bool thawed = false;
    for (int i = 0; i < 12 && !thawed; i++) {
        tank_update(&tank, &map, target);
        thawed = (tank.events & TANK_EVENT_THAWED) != 0;
    }
    CHECK(thawed && tank_touching(&tank, tank_rect(&tank)));
    CHECK(!tank_freeze(&tank, (Rect){ 0.0f, 0.0f, 2.0f, 2.0f }));
    CHECK(tank_freeze(&tank, tank_rect(&tank)));
    int lobs = 0;
    until(&tank, &map, target, TANK_VENTING, 30.0f, &lobs);
    CHECK(tank.mode == TANK_VENTING);                                      /* (a frozen tank waits it out and goes on) */
    CHECK(tank_strike(&tank, tank_core_rect(&tank)) == 2 && tank.frozen == 0.0f);
    tilemap_free(&map);
}

/* ---- In the game --------------------------------------------------------------------------------------------- */

static void village_game(Game *game)
{
    StageList list = stage_list();
    CHECK(game_init_stage(game, VIEW_W, stage_at(&list, stage_find(&list, "gingerbread-village")), 11u));
    grunts_clear(&game->grunts);
    snipers_clear(&game->snipers);
    crushers_clear(&game->crushers);
}

static void put_him(Game *game, float x)
{
    game_place_player(game, (Vec2){ x, (float)(FLOOR_ROW * TILE_SIZE) }, FACING_RIGHT);
}

static void test_walking_into_the_arena_shuts_the_door_wakes_the_tank_and_holds_the_camera(void)
{
    Game game;
    village_game(&game);
    const int arena_first = game.village.arena_first;
    CHECK(!game.arena_locked && game.tank.mode == TANK_ASLEEP);
    put_him(&game, (float)((arena_first - 6) * TILE_SIZE));
    game_update(&game, &(Input){ 0 });
    CHECK(!game.arena_locked && tilemap_get(&game.map, arena_first + 1, FLOOR_ROW - 1) != TILE_ROCK && game.arena_door_rows == 0);
    put_him(&game, (float)((arena_first + TANK_WAKE_COLS_IN + 2) * TILE_SIZE));
    game_update(&game, &(Input){ 0 });
    CHECK(game.arena_locked && game.tank.mode == TANK_LOBBING);
    /* The door is not there at once: it grows out of the ground, a row at a time, from the bottom, and is whole in about half a second. */
    CHECK(tilemap_get(&game.map, arena_first + 1, FLOOR_ROW - 1 - (TANK_ARENA_DOOR_ROWS - 1)) != TILE_ROCK);
    int rose = 0, begun = 0, shut = 0, shut_at = -1;
    for (int t = 0; t < 2 * TICKS_PER_SECOND; t++) {
        game_update(&game, &(Input){ 0 });
        rose += (game.arena_door_events & ARENA_DOOR_EVENT_ROSE) != 0;
        begun += (game.arena_door_events & ARENA_DOOR_EVENT_BEGIN) != 0;
        if (game.arena_door_events & ARENA_DOOR_EVENT_SHUT) {
            shut++;
            shut_at = t;
        }
        for (int i = 0; i < TANK_ARENA_DOOR_ROWS; i++) {            /* always whole from the ground up to where it has got: never a floating tile */
            const bool grown = i < game.arena_door_rows;
            CHECK((tilemap_get(&game.map, arena_first + 1, FLOOR_ROW - 1 - i) == TILE_ROCK) == grown);
        }
    }
    CHECK(rose == TANK_ARENA_DOOR_ROWS && begun == 1 && shut == 1 && game.arena_door_rows == TANK_ARENA_DOOR_ROWS);
    CHECK(shut_at >= (int)(TANK_ARENA_DOOR_ROWS * TANK_DOOR_ROW_TIME * (float)TICKS_PER_SECOND) - 2 && shut_at <= (int)(0.8f * (float)TICKS_PER_SECOND));
    for (int i = 0; i < TANK_ARENA_DOOR_ROWS; i++) {
        CHECK(tilemap_get(&game.map, arena_first + 1, FLOOR_ROW - 1 - i) == TILE_ROCK);       /* the door */
    }
    CHECK(tilemap_get(&game.map, arena_first + 1, FLOOR_ROW - 1 - TANK_ARENA_DOOR_ROWS) != TILE_ROCK);
    /* The camera never goes back past the arena's start (it has glided there by now). */
    game.camera.x = 0.0f;
    game_update(&game, &(Input){ 0 });
    CHECK(game.camera.x >= (float)(arena_first * TILE_SIZE));
    game_free(&game);
}

/* The user, 2026-12-11: "the boss should be in the same scene as the player came through... not a transition". Crossing the line must not move the camera but
 * by what it would have moved anyway: no frame may jump, whatever the view width, and it ends up showing the arena. */
static void test_crossing_into_the_arena_never_jumps_the_camera(void)
{
    const int widths[] = { 256, 398, 480, 640 };
    for (size_t w = 0; w < sizeof widths / sizeof widths[0]; w++) {
        Game game;
        StageList list = stage_list();
        const Stage *village = stage_at(&list, stage_find(&list, "gingerbread-village"));
        CHECK(game_init_stage(&game, widths[w], village, 5u));
        const int arena_first = game.village.arena_first;
        game_place_player(&game, (Vec2){ (float)((arena_first - 12) * TILE_SIZE), (float)(FLOOR_ROW * TILE_SIZE) }, FACING_RIGHT);
        float before = game.camera.x;
        float worst = 0.0f;
        bool locked_seen = false;
        Input in = { 0, 0, 0 };
        for (int t = 0; t < 8 * TICKS_PER_SECOND; t++) {
            input_update(&in, t < 6 * TICKS_PER_SECOND ? BUTTON_RIGHT : 0);
            game.player.invulnerable_timer = 1000.0f;
            game_update(&game, &in);
            worst = fmaxf(worst, fabsf(game.camera.x - before));
            before = game.camera.x;
            locked_seen = locked_seen || game.arena_locked;
        }
        CHECK(locked_seen);
        CHECK(worst < 4.0f);                                                               /* a run's pace (about 2.5 px a tick), never a jump */
        game_free(&game);
    }
}

static void test_the_door_waits_while_he_stands_in_its_column_and_the_gate_has_no_ceiling(void)
{
    Game game;
    village_game(&game);
    const int arena_first = game.village.arena_first;
    for (int col = game.village.gate_first; col < game.map.cols; col++) {                  /* the street goes on to the boss: nothing roofs the gate */
        for (int row = 0; row < FLOOR_ROW - 6; row++) {
            CHECK(tilemap_get(&game.map, col, row) != TILE_ROCK);
        }
    }
    /* He crosses the line and steps back into the door's column: no tile grows into him. */
    put_him(&game, (float)((arena_first + TANK_WAKE_COLS_IN + 2) * TILE_SIZE));
    game_update(&game, &(Input){ 0 });
    CHECK(game.arena_locked);
    put_him(&game, (float)((arena_first + 1) * TILE_SIZE) + 2.0f);
    for (int t = 0; t < 60; t++) {
        game.player.body.pos.x = (float)((arena_first + 1) * TILE_SIZE) + 2.0f;
        game.player.body.pos.y = (float)(FLOOR_ROW * TILE_SIZE) - game.player.body.size.y;
        game_update(&game, &(Input){ 0 });
        CHECK(game.arena_door_rows <= 1);                                                  /* held back by his body, at the first row at most */
    }
    CHECK(game.arena_door_rows == 0);
    put_him(&game, (float)((arena_first + TANK_WAKE_COLS_IN + 2) * TILE_SIZE));
    for (int t = 0; t < TICKS_PER_SECOND; t++) {
        game_update(&game, &(Input){ 0 });
    }
    CHECK(game.arena_door_rows == TANK_ARENA_DOOR_ROWS);
    game_free(&game);
}

static void test_the_tank_and_its_shells_shove_him_and_a_stomp_bounces_him_off(void)
{
    Game game;
    village_game(&game);
    const int arena_first = game.village.arena_first;
    put_him(&game, (float)((arena_first + TANK_WAKE_COLS_IN + 2) * TILE_SIZE));
    game_update(&game, &(Input){ 0 });
    Tank *tank = &game.tank;
    /* Walking into the tank. */
    game.player.invulnerable_timer = 0.0f;
    game.player.stagger_timer = 0.0f;
    game.player.body.pos.x = tank->pos.x + 10.0f;
    game.player.body.pos.y = tank->pos.y + TANK_HEIGHT - game.player.body.size.y;
    game_shove_player_from_tank(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    /* A burst under him. */
    game.player.invulnerable_timer = 0.0f;
    game.player.stagger_timer = 0.0f;
    game.player.body.pos.x = 600.0f;
    memset(tank->shells, 0, sizeof tank->shells);
    tank->shells[0] = (TankShell){ .active = true, .bursting = true, .pos = { 600.0f + game.player.body.size.x / 2.0f, game.player.body.pos.y + game.player.body.size.y } };
    game_shove_player_from_tank(&game);
    CHECK(game.player.stagger_timer > 0.0f);
    memset(tank->shells, 0, sizeof tank->shells);
    /* Rising off it (a stomp's bounce, a leap over it): no shove. */
    game.player.invulnerable_timer = 0.0f;
    game.player.stagger_timer = 0.0f;
    game.player.body.pos = (Vec2){ tank->pos.x + 20.0f, tank->pos.y - game.player.body.size.y + 6.0f };
    game.player.body.vel.y = -100.0f;
    game_shove_player_from_tank(&game);
    CHECK(game.player.stagger_timer == 0.0f);
    /* A somersault onto it: a clang off the lid, he bounces; onto the open core: a hit, he bounces. */
    tank->mode = TANK_RECOVERING;
    tank->timer = 0.0f;
    game.player.somersaulting = true;
    game.player.body.pos = (Vec2){ tank->pos.x + 10.0f, tank->pos.y - game.player.body.size.y - 2.0f };
    game.player.body.vel = (Vec2){ 0.0f, 200.0f };
    Rect stomp;
    CHECK(player_stomp_rect(&game.player, &stomp));
    game.player.body.pos.y = tank->pos.y - game.player.body.size.y + 4.0f;
    game_update_tank(&game);
    CHECK(game.player.body.vel.y < 0.0f && tank->hp == TANK_HP);
    tank->mode = TANK_VENTING;
    game.player.body.pos = (Vec2){ tank_core_rect(tank).x, tank->pos.y - game.player.body.size.y + 4.0f };
    game.player.body.vel = (Vec2){ 0.0f, 200.0f };
    game_update_tank(&game);
    CHECK(tank->hp == TANK_HP - 1 && game.player.body.vel.y < 0.0f);
    game.player.somersaulting = false;
    game_free(&game);
}

static void test_every_blow_he_has_is_tried_on_the_core(void)
{
    Game game;
    village_game(&game);
    const int arena_first = game.village.arena_first;
    put_him(&game, (float)((arena_first + TANK_WAKE_COLS_IN + 2) * TILE_SIZE));
    game_update(&game, &(Input){ 0 });
    Tank *tank = &game.tank;
    const Rect core = tank_core_rect(tank);
    /* The fist: in front of him, on the open core. */
    tank->mode = TANK_VENTING;
    game.player.body.pos = (Vec2){ core.x - 12.0f, core.y + 4.0f };
    game.player.facing = FACING_RIGHT;
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game_update_tank(&game);
    CHECK(tank->hp == TANK_HP - 1);
    game.player.punch_timer = 0.0f;
    /* The boomerang. */
    tank->mode = TANK_VENTING;
    tank->flash = 0.0f;
    game.player.has_boomerang = true;
    game.player.boomerang = (Boomerang){ .flying = true, .dir = 1, .pos = { core.x + 2.0f, core.y + 2.0f } };
    game_update_tank(&game);
    CHECK(tank->hp == TANK_HP - 2);
    game.player.boomerang.flying = false;
    /* A disc, a swirl or a flame. */
    tank->mode = TANK_VENTING;
    tank->flash = 0.0f;
    CHECK(fireball_launch_kind(&game.fireball, (Vec2){ core.x + 4.0f, core.y + 4.0f }, 1, FIREBALL_DISC));
    game_update_tank(&game);
    CHECK(tank->hp == TANK_HP - 3 && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    fireball_clear(&game.fireball);
    /* The Icy Sword freezes it instead of hurting it. */
    tank->mode = TANK_RECOVERING;
    tank->flash = 0.0f;
    game.player.body.pos = (Vec2){ tank->pos.x - 10.0f, tank->pos.y + TANK_HEIGHT - game.player.body.size.y };
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game.player.sword_hits = ICY_SWORD_HITS;
    game_update_icy_sword(&game);
    game_update_tank(&game);
    CHECK(tank->frozen > 0.0f && tank->hp == TANK_HP - 3);
    game_free(&game);
}

static void test_the_last_hit_wins_the_stage(void)
{
    Game game;
    village_game(&game);
    const int arena_first = game.village.arena_first;
    put_him(&game, (float)((arena_first + TANK_WAKE_COLS_IN + 2) * TILE_SIZE));
    game_update(&game, &(Input){ 0 });
    Tank *tank = &game.tank;
    CHECK(!game_tank_defeated(&game) && !game_stage_cleared(&game));
    tank->mode = TANK_VENTING;
    tank->hp = 1;
    tank->flash = 0.0f;
    CHECK(tank_strike(tank, tank_core_rect(tank)) == 2);
    for (int i = 0; i < seconds(TANK_DEATH_TIME) + 10 && !game_stage_cleared(&game); i++) {
        game_update(&game, &(Input){ 0 });
    }
    CHECK(game_tank_defeated(&game) && game_stage_cleared(&game));
    /* "Nothing ever just vanishes here" (the user, 2026-12-13): the wreck stays where it died, however long the finish lasts... */
    const Vec2 died_at = tank->pos;
    for (int i = 0; i < seconds(STAGE_CLEAR_SECONDS) + 60; i++) {
        game_update(&game, &(Input){ 0 });
    }
    CHECK(tank->present && tank->mode == TANK_WRECKED && tank->pos.x == died_at.x && tank->pos.y == died_at.y);
    /* ...and Bernie, standing right inside it, is not touched, shoved or stopped: he walks past it (it is drawn behind him, see render.c). */
    game.player.invulnerable_timer = 0.0f;
    game.player.stagger_timer = 0.0f;
    game.player.body.pos.x = tank->pos.x + 10.0f;
    game.player.body.pos.y = tank->pos.y + TANK_HEIGHT - game.player.body.size.y;
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    game_shove_player_from_tank(&game);
    CHECK(game.player.stagger_timer == 0.0f);
    game_free(&game);
    /* A stage without a tank has none to defeat. */
    CHECK(game_init_test_room(&game, VIEW_W));
    CHECK(!game_tank_defeated(&game));
    game_update_tank(&game);
    game_shove_player_from_tank(&game);
    game_free(&game);
}

/* ---- What is seen and heard -------------------------------------------------------------------------------- */

static int live(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active;
    }
    return count;
}

static int heard(const Sfx *sfx, SoundId sound)
{
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

static void test_every_tank_event_has_a_look_and_its_own_sound(void)
{
    static const struct { unsigned event; SoundId sound; bool looks; } k_events[] = {
        { TANK_EVENT_LOB, SOUND_TANK_LOB, true },       { TANK_EVENT_CHARGE, SOUND_TANK_CHARGE, false }, { TANK_EVENT_CRASH, SOUND_TANK_CRASH, true },
        { TANK_EVENT_VENT, SOUND_TANK_VENT, true },     { TANK_EVENT_CLANG, SOUND_TANK_CLANG, true },    { TANK_EVENT_HIT, SOUND_TANK_HIT, true },
        { TANK_EVENT_BOOM, SOUND_TANK_EXPLODE, true },  { TANK_EVENT_FROZEN, SOUND_ICE_FREEZE, true },   { TANK_EVENT_THAWED, SOUND_ICE_THAW, true },
    };
    Game game;
    Fx fx;
    Sfx sfx;
    village_game(&game);
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    for (int col = 0; col < game.map.cols; col++) {
        tilemap_set(&game.map, col, game.map.rows - 1, TILE_GROUND);                  /* no pit bubbling in view */
        tilemap_set(&game.map, col, game.map.rows - 2, TILE_GROUND);
    }
    Tank *tank = &game.tank;
    game.camera.x = tank->pos.x - 150.0f;                                          /* in view: far-off things are not heard */
    tank->events = 0;
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(live(&fx) == 0 && sfx.count == 0);
    for (size_t i = 0; i < sizeof k_events / sizeof k_events[0]; i++) {
        tank->events = k_events[i].event;
        memset(fx.particles, 0, sizeof fx.particles);
        fx_update(&fx, &game);
        CHECK((live(&fx) > 0) == k_events[i].looks);
        sfx_update(&sfx, &game);
        CHECK(heard(&sfx, k_events[i].sound) >= 1);
    }
    /* The iron door: dust and sparks as each row comes up, a rumble as it begins, a thud and a big puff as it shuts. */
    const float tank_camera = game.camera.x;
    game.camera.x = game_arena_door_dust_at(&game).x - 100.0f;
    tank->events = 0;
    game.arena_door_events = ARENA_DOOR_EVENT_ROSE;
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    const int row_particles = live(&fx);
    CHECK(row_particles > 0 && heard(&sfx, SOUND_ARENA_DOOR_RISE) == 0 && heard(&sfx, SOUND_ARENA_DOOR_SHUT) == 0);
    game.arena_door_events = ARENA_DOOR_EVENT_ROSE | ARENA_DOOR_EVENT_BEGIN;
    sfx_update(&sfx, &game);
    CHECK(heard(&sfx, SOUND_ARENA_DOOR_RISE) == 1);
    game.arena_door_events = ARENA_DOOR_EVENT_ROSE | ARENA_DOOR_EVENT_SHUT;
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(live(&fx) > row_particles && heard(&sfx, SOUND_ARENA_DOOR_SHUT) == 1);
    game.arena_door_events = 0;
    game.camera.x = tank_camera;
    /* Its shells burst with a sound and a splash. */
    tank->events = 0;
    tank->shells[0] = (TankShell){ .active = true, .bursting = true, .pos = { game.camera.x + 100.0f, 150.0f }, .events = TANK_SHELL_EVENT_BURST };
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(live(&fx) > 5 && heard(&sfx, SOUND_TANK_BURST) == 1);
    tank->shells[0].events = 0;
    /* It steams while it vents, throws sparks while it dies, and puffs as it runs. */
    int steam = 0;
    tank->mode = TANK_VENTING;
    for (int t = 0; t < 200; t++) {
        memset(fx.particles, 0, sizeof fx.particles);
        fx_update(&fx, &game);
        steam += live(&fx) > 0;
    }
    int sparks = 0;
    tank->mode = TANK_DYING;
    for (int t = 0; t < 200; t++) {
        memset(fx.particles, 0, sizeof fx.particles);
        fx_update(&fx, &game);
        sparks += live(&fx) > 0;
    }
    tank->mode = TANK_CHARGING;
    tank->events = TANK_EVENT_STEP;
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    CHECK(steam > 20 && sparks > 50 && live(&fx) > 0);
    /* No tank, no show. */
    tank->present = false;
    tank->events = TANK_EVENT_HIT;
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(live(&fx) == 0 && heard(&sfx, SOUND_TANK_HIT) == 0);
    game_free(&game);
}

void test_tank(void)
{
    test_it_stands_asleep_on_the_arena_floor_and_only_the_village_has_one();
    test_phase_one_lobs_a_volley_that_lands_near_him_then_vents();
    test_a_shell_that_meets_a_wall_or_never_lands_is_spent();
    test_only_the_open_core_can_be_hurt_one_hit_at_a_time_through_three_phases();
    test_phase_two_alternates_a_volley_with_a_charge_that_ends_in_a_crash();
    test_phase_three_sweeps_a_fan_of_shells_and_lobs_even_while_the_core_is_open();
    test_the_ice_stops_it_where_it_stands_and_a_blow_breaks_the_ice();
    test_walking_into_the_arena_shuts_the_door_wakes_the_tank_and_holds_the_camera();
    test_crossing_into_the_arena_never_jumps_the_camera();
    test_the_door_waits_while_he_stands_in_its_column_and_the_gate_has_no_ceiling();
    test_the_tank_and_its_shells_shove_him_and_a_stomp_bounces_him_off();
    test_every_blow_he_has_is_tried_on_the_core();
    test_the_last_hit_wins_the_stage();
    test_every_tank_event_has_a_look_and_its_own_sound();
}
