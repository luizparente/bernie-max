/*
 * test_clock_game.c - The Clocktower played: the generated tower (its parts in order, fair to cross, the same from the same seed), and its rules over the game (the watch, the works, midnight,
 * the mail tubes, the sounds, the music).
 */
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "test.h"

#include "core/config.h"
#include "core/tuning.h"
#include "presentation/fx.h"
#include "sound/music_tracks.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_time_stop.h"
#include "world/game_bell_chamber.h"
#include "world/game_warps.h"
#include "world/game_watch.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/stage.h"

#define VIEW_W  398
#define FLOOR_Y ((float)(BASE_SURFACE_ROW * TILE_SIZE))

typedef struct Rig {
    Game game;
    Input input;
    Sfx sfx;
    Fx fx;
    int heard[SOUND_COUNT];
} Rig;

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

static const Stage *tower_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "clocktower"));
}

/* The generated tower with a flat floor under him and nothing of it left: the rule under test is what happens. */
static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, tower_stage(), 21u));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 3);
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= BASE_SURFACE_ROW ? TILE_GROUND : TILE_EMPTY);
        }
    }
    cog_beetles_clear(&game->clocktower.beetles);
    cuckoos_clear(&game->clocktower.cuckoos);
    gargoyles_clear(&game->clocktower.gargoyles);
    clock_machines_clear(&game->clocktower.machines);
    clock_switches_clear(&game->clocktower.switches);
    clock_panels_clear(&game->clocktower.panels);
    clock_props_clear(&game->clocktower.props);
    movers_clear(&game->workshop.movers);
    memset(&game->workshop.warps, 0, sizeof game->workshop.warps);
    villagers_clear(&game->villagers);
    penguins_clear(&game->penguins);
    game->lantern_item.active = false;
    game->boomerang_item.active = false;
    game->claire.present = false;
    player_init(&game->player, (Vec2){ 400.0f, FLOOR_Y });
    game->camera.x = 200.0f;
    rig_ticks(rig, 0, 30);
    CHECK(game->player.on_ground);
    game->player.facing = FACING_RIGHT;
}

static void give_the_watch(Rig *rig)
{
    rig->game.player.has_lantern = true;
    rig->game.player.lantern_is_watch = true;
}

/* ---- the generated tower ---- */

static int machines_of(const Level *level, ClockMachineKind kind)
{
    int count = 0;
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        count += level->clocktower.machines.items[i].active && level->clocktower.machines.items[i].kind == kind;
    }
    return count;
}

static void test_every_level_has_its_parts_in_order(void)
{
    for (int d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 10; seed++) {
            LevelParams params = level_params_for_theme(LEVEL_THEME_CLOCKTOWER, (float)d * 0.5f);
            Level level;
            CHECK(level_generate(&level, &params, seed));
            const Clocktower *tower = &level.clocktower;
            const ClockLayout *lay = &tower->layout;
            CHECK(tower->present && level.theme == LEVEL_THEME_CLOCKTOWER);
            CHECK(lay->hall_first > 0 && lay->watch_col > lay->hall_first && lay->shaft_first > lay->watch_col && lay->escapement_first > lay->shaft_first);
            CHECK(lay->room_first > lay->escapement_first && lay->room_last > lay->room_first && lay->bell_first > lay->room_last && lay->bell_col > lay->bell_first);
            CHECK(level.lantern.active && level.lantern.watch && (int)(level.lantern.base.x / (float)TILE_SIZE) == lay->watch_col);
            CHECK(villagers_count(&level.villagers) == CLOCK_MICE);
            CHECK(machines_of(&level, CMACH_PENDULUM) >= 3 && machines_of(&level, CMACH_GEAR) >= 6 && machines_of(&level, CMACH_HAND) >= 2 && machines_of(&level, CMACH_PAWL) >= 2);
            CHECK(machines_of(&level, CMACH_WEIGHT) >= 2 && machines_of(&level, CMACH_LIFT) >= 1 && machines_of(&level, CMACH_RAIL) >= 1 && machines_of(&level, CMACH_SPIKES) >= 3);
            int beetles = 0;
            int cuckoos = 0;
            int gargoyles = 0;
            for (int i = 0; i < MAX_COG_BEETLES; i++) {
                beetles += tower->beetles.items[i].active;
            }
            for (int i = 0; i < MAX_CUCKOOS; i++) {
                cuckoos += tower->cuckoos.items[i].active;
            }
            for (int i = 0; i < MAX_GARGOYLES; i++) {
                gargoyles += tower->gargoyles.items[i].active;
            }
            CHECK(beetles >= 6 && cuckoos >= 2 && gargoyles >= 2);
            CHECK(tower->switches.items[0].active && tower->panels.items[0].active && tower->panels.items[1].for_mice);
            /* past the pole: flat solid floor with nothing over it, for the glimpse of the next stage */
            for (int col = level.goal_col + 1; col < level.goal_col + 7; col++) {
                CHECK(tilemap_is_solid(&level.map, col, level.goal_row));
                for (int row = level.goal_row - 6; row < level.goal_row; row++) {
                    CHECK(tilemap_get(&level.map, col, row) == TILE_EMPTY);
                }
            }
            /* no gap in the floor is wider than a jump */
            int run = 0;
            for (int col = 0; col < level.map.cols; col++) {
                run = tilemap_is_solid(&level.map, col, LEVEL_ROWS - 1) ? 0 : run + 1;
                CHECK(run <= CLOCK_PIT_COLS);
            }
            level_free(&level);
        }
    }
}

static void test_every_cuckoo_clock_stands_on_a_post_down_to_a_floor(void)
{
    int clocks = 0, bad = 0;
    for (int hardness = 0; hardness <= 2; hardness++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_CLOCKTOWER, (float)hardness / 2.0f);
        for (uint32_t seed = 1; seed <= 200; seed++) {
            static Level level;
            CHECK(level_generate(&level, &params, seed * 7919u));
            for (int i = 0; i < MAX_CUCKOOS; i++) {
                const Cuckoo *cuckoo = &level.clocktower.cuckoos.items[i];
                if (!cuckoo->active) {
                    continue;
                }
                clocks++;
                const float foot = cuckoo_post_foot(cuckoo, &level.map);
                const int col = (int)(cuckoo->door.x / (float)TILE_SIZE);
                const int row = (int)(foot / (float)TILE_SIZE);
                bad += foot <= cuckoo->door.y || row >= level.map.rows || tilemap_get(&level.map, col, row) == TILE_PRESENT ? 1 : 0;
            }
            level_free(&level);
        }
    }
    CHECK(clocks > 1000);
    CHECK(bad == 0);
    TileMap pit;
    CHECK(tilemap_init(&pit, 8, 14));
    const Cuckoo over_nothing = { .door = { 40.0f, 60.0f } };
    CHECK_NEAR(cuckoo_post_foot(&over_nothing, &pit), (float)tilemap_pixel_height(&pit), 0.01f);
    tilemap_free(&pit);
}

/*
 * Two towers compared value by value. Not with memcmp: a struct has unused bytes between its fields, the compiler may leave anything in them, and GitHub's did (the same tower "differed" there
 * and nowhere else, 2026-12-23).
 */
static bool same_vec(Vec2 a, Vec2 b)
{
    return a.x == b.x && a.y == b.y;
}

static bool same_screen(FlingScreen a, FlingScreen b)
{
    return a.left == b.left && a.right == b.right && a.bottom == b.bottom;
}

static bool same_layout(const ClockLayout *a, const ClockLayout *b)
{
    return a->hall_first == b->hall_first && a->watch_col == b->watch_col && a->shaft_first == b->shaft_first && a->escapement_first == b->escapement_first &&
           a->room_first == b->room_first && a->room_last == b->room_last && a->bell_first == b->bell_first && a->bell_col == b->bell_col;
}

static bool same_beetle(const CogBeetle *a, const CogBeetle *b)
{
    return a->active == b->active && a->state == b->state && a->facing == b->facing && a->timer == b->timer && a->walk_distance == b->walk_distance &&
           a->frozen == b->frozen && a->variant == b->variant && a->carried == b->carried && a->machine == b->machine && a->along == b->along &&
           a->next_tick == b->next_tick && a->walked == b->walked && a->rest == b->rest && a->events == b->events && same_vec(a->body.pos, b->body.pos) &&
           same_vec(a->body.size, b->body.size) && same_vec(a->body.vel, b->body.vel);
}

static bool same_cuckoo(const Cuckoo *a, const Cuckoo *b)
{
    return a->active == b->active && a->clock == b->clock && a->state == b->state && a->facing == b->facing && a->timer == b->timer &&
           a->walk_distance == b->walk_distance && a->frozen == b->frozen && a->rest == b->rest && a->next_clack == b->next_clack && a->events == b->events &&
           same_vec(a->door, b->door) && same_vec(a->from, b->from) && same_vec(a->target, b->target) && same_vec(a->body.pos, b->body.pos) &&
           same_vec(a->body.size, b->body.size) && same_vec(a->body.vel, b->body.vel);
}

static bool same_gargoyle(const Gargoyle *a, const Gargoyle *b)
{
    return a->active == b->active && a->state == b->state && a->facing == b->facing && a->timer == b->timer && a->walk_distance == b->walk_distance &&
           a->frozen == b->frozen && a->hits_left == b->hits_left && a->ring == b->ring && a->ring_stopped == b->ring_stopped && a->rest == b->rest &&
           a->events == b->events && same_vec(a->ring_at, b->ring_at) && same_vec(a->body.pos, b->body.pos) && same_vec(a->body.size, b->body.size) &&
           same_vec(a->body.vel, b->body.vel);
}

static bool same_machine(const ClockMachine *a, const ClockMachine *b)
{
    return a->active == b->active && a->kind == b->kind && a->x == b->x && a->y == b->y && a->size == b->size && a->dir == b->dir && a->phase == b->phase &&
           a->bare == b->bare && a->rocks == b->rocks && a->harmless == b->harmless && a->halted == b->halted && a->stopped == b->stopped && a->train == b->train &&
           a->clock == b->clock && a->mover == b->mover && a->footholds == b->footholds && a->events == b->events;
}

static bool same_prop(const ClockProp *a, const ClockProp *b)
{
    return a->active == b->active && a->kind == b->kind && a->x == b->x && a->floor_y == b->floor_y && a->state == b->state;
}

static bool same_switch(const ClockSwitch *a, const ClockSwitch *b)
{
    return a->active == b->active && a->winds == b->winds && a->train == b->train && a->prop == b->prop && a->on == b->on && a->cooldown == b->cooldown &&
           a->events == b->events && same_vec(a->base, b->base);
}

static bool same_panel(const ClockPanel *a, const ClockPanel *b)
{
    return a->active == b->active && a->col == b->col && a->row == b->row && a->for_mice == b->for_mice && a->state == b->state && a->timer == b->timer &&
           a->events == b->events;
}

static bool same_tower(const Clocktower *a, const Clocktower *b)
{
    bool same = a->present == b->present && a->hung == b->hung && same_layout(&a->layout, &b->layout) && a->pulse == b->pulse && same_vec(a->pulse_at, b->pulse_at) &&
                a->pulse_wide == b->pulse_wide && a->stop_left == b->stop_left && a->finale == b->finale && a->tolls == b->tolls && a->events == b->events &&
                same_screen(a->beetles.screen, b->beetles.screen) && same_screen(a->cuckoos.screen, b->cuckoos.screen) && same_screen(a->gargoyles.screen, b->gargoyles.screen) &&
                same_vec(a->gargoyles.stop_at, b->gargoyles.stop_at) && a->gargoyles.stop_radius == b->gargoyles.stop_radius;
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        same = same && same_beetle(&a->beetles.items[i], &b->beetles.items[i]);
    }
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        same = same && same_cuckoo(&a->cuckoos.items[i], &b->cuckoos.items[i]);
    }
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        same = same && same_gargoyle(&a->gargoyles.items[i], &b->gargoyles.items[i]);
    }
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        same = same && same_machine(&a->machines.items[i], &b->machines.items[i]);
    }
    for (int i = 0; i < MAX_CLOCK_PROPS; i++) {
        same = same && same_prop(&a->props.items[i], &b->props.items[i]);
    }
    for (int i = 0; i < MAX_CLOCK_SWITCHES; i++) {
        same = same && same_switch(&a->switches.items[i], &b->switches.items[i]);
    }
    for (int i = 0; i < MAX_CLOCK_PANELS; i++) {
        same = same && same_panel(&a->panels.items[i], &b->panels.items[i]);
    }
    return same;
}

static void test_the_same_seed_makes_the_same_tower(void)
{
    LevelParams params = level_params_for_theme(LEVEL_THEME_CLOCKTOWER, 0.5f);
    Level a;
    Level b;
    CHECK(level_generate(&a, &params, 77u) && level_generate(&b, &params, 77u));
    CHECK(memcmp(a.map.tiles, b.map.tiles, (size_t)a.map.cols * (size_t)a.map.rows * sizeof *a.map.tiles) == 0);
    CHECK(same_tower(&a.clocktower, &b.clocktower));
    level_free(&b);
    CHECK(level_generate(&b, &params, 78u) && !same_tower(&a.clocktower, &b.clocktower));       /* another seed, another tower */
    level_free(&a);
    level_free(&b);
}

/* A plank has to be got on to: some ground, or some moving foothold, within a jump of it. */
static void test_every_plank_can_be_reached(void)
{
    for (uint32_t seed = 1; seed <= 12; seed++) {
        LevelParams params = level_params_for_theme(LEVEL_THEME_CLOCKTOWER, 0.5f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 31u));
        for (int row = 1; row < LEVEL_ROWS; row++) {
            for (int col = 1; col < level.map.cols; col++) {
                if (tilemap_get(&level.map, col, row) != TILE_SHELF || tilemap_get(&level.map, col - 1, row) == TILE_SHELF) {
                    continue;
                }
                const float left = (float)(col * TILE_SIZE);
                const float top = (float)(row * TILE_SIZE);
                bool found = false;
                for (int c = col - 3; c < col; c++) {                   /* ground close by */
                    for (int r = row; r <= row + 3; r++) {
                        found |= tilemap_is_support(&level.map, c, r);
                    }
                }
                for (int i = 0; i < MAX_MOVERS; i++) {                  /* or a foothold that travels close by */
                    const Mover *mover = &level.workshop.movers.items[i];
                    if (mover->active) {
                        found |= mover->from.y <= top + 48.0f && mover->to.y >= top - 8.0f && mover->to.x + mover->width >= left - 40.0f && mover->from.x <= left;
                    }
                }
                CHECK(found);
            }
        }
        level_free(&level);
    }
}

static void test_no_platform_of_the_works_ever_runs_through_a_tile(void)
{
    for (uint32_t seed = 1; seed <= 12; seed++) {
        LevelParams params = level_params_for_theme(LEVEL_THEME_CLOCKTOWER, 1.0f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 101u));
        for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
            level.clocktower.machines.items[i].halted = false;
        }
        int inside = 0;
        for (int tick = 0; tick < 60 * 24; tick++) {
            clock_machines_update(&level.clocktower.machines, &level.workshop.movers, (Vec2){ 0.0f, 0.0f }, 0.0f);
            for (int i = 0; i < MAX_MOVERS; i++) {
                const Mover *mover = &level.workshop.movers.items[i];
                if (!mover->active) {
                    continue;
                }
                for (int col = tile_first_overlapped(mover->pos.x); col <= tile_last_overlapped(mover->pos.x + mover->width); col++) {
                    const TileType tile = tilemap_get(&level.map, col, tile_first_overlapped(mover->pos.y));
                    inside += tile != TILE_EMPTY && tile != TILE_LADDER;
                }
            }
        }
        CHECK(inside == 0);
        level_free(&level);
    }
}

/* A runner-jumper: the works that only bump him and the creatures taken away, he must get to the pole on every tower. */
static bool land_ahead(const Game *game, int dir)
{
    Body body = game->player.body;
    const float start_x = body.pos.x;
    for (int i = 0; i < 120; i++) {
        const float rate = dir == 0 ? PLAYER_AIR_DRAG : PLAYER_AIR_ACCEL;
        const float target = (float)dir * PLAYER_MAX_SPEED;
        body.vel.x += body.vel.x < target ? fminf(rate * TICK_DT, target - body.vel.x) : -fminf(rate * TICK_DT, body.vel.x - target);
        body.vel.y += GRAVITY * TICK_DT / 2.0f;
        if (physics_move(&game->map, &body, TICK_DT).bottom) {
            return body.pos.y + body.size.y < LAVA_SURFACE_Y && body.pos.x >= start_x - 0.5f;
        }
        body.vel.y += GRAVITY * TICK_DT / 2.0f;
        if (body.pos.y > LAVA_SURFACE_Y) {
            return false;
        }
    }
    return false;
}

static uint32_t bot(const Game *game)
{
    const Player *player = &game->player;
    if (!player->on_ground) {
        const uint32_t hold = player->body.vel.y < 0.0f ? BUTTON_JUMP : 0u;
        if (land_ahead(game, 1)) {
            return BUTTON_RIGHT | hold;
        }
        return (land_ahead(game, 0) ? 0u : (uint32_t)BUTTON_LEFT) | hold;
    }
    const float right = player->body.pos.x + player->body.size.x;
    const int row = (int)floorf((player->body.pos.y + player->body.size.y + 0.5f) / (float)TILE_SIZE);
    bool ground = false;
    for (int r = row; r <= row + 3; r++) {
        ground |= tilemap_is_support(&game->map, (int)floorf((right - 6.0f) / (float)TILE_SIZE), r);
    }
    const int ahead = (int)floorf((right + 10.0f) / (float)TILE_SIZE);
    const bool blocked = tilemap_is_solid(&game->map, ahead, row - 1) || tilemap_is_solid(&game->map, ahead, row - 2);
    return !ground || blocked ? BUTTON_RIGHT | BUTTON_JUMP : BUTTON_RIGHT;
}

static void test_a_bot_reaches_the_pole_at_every_difficulty(void)
{
    static Game game;
    for (int d = 0; d < 3; d++) {
        for (uint32_t seed = 1; seed <= 3; seed++) {
            const LevelParams params = level_params_for_theme(LEVEL_THEME_CLOCKTOWER, (float)d * 0.5f);
            CHECK(game_init(&game, VIEW_W, seed, &params));
            cog_beetles_clear(&game.clocktower.beetles);
            cuckoos_clear(&game.clocktower.cuckoos);
            gargoyles_clear(&game.clocktower.gargoyles);
            for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
                ClockMachine *m = &game.clocktower.machines.items[i];
                if (m->kind == CMACH_SPIKES || m->kind == CMACH_PAWL || m->kind == CMACH_WEIGHT || (m->kind == CMACH_PENDULUM && m->dir == 0)) {
                    m->active = false;
                } else if (m->kind == CMACH_GEAR) {
                    m->harmless = true;
                }
            }
            Input input = { 0, 0, 0 };
            float best = 0.0f;
            int at = 0;
            for (int t = 0; t < 20 * 3600 && game.levels_completed == 0 && game.deaths == 0; t++) {
                input_update(&input, bot(&game));
                game_update(&game, &input);
                if (game.player.body.pos.x > best + 1.0f) {
                    best = game.player.body.pos.x;
                    at = t;
                } else if (t - at > 480) {
                    break;
                }
            }
            CHECK(game.levels_completed == 1);
            game_free(&game);
        }
    }
}

static void test_the_stage_is_the_tail_after_the_falls_and_its_music_races_in_the_bell_chamber(void)
{
    static Rig rig;
    rig_init(&rig);
    CHECK(tower_stage() != NULL && !tower_stage()->coming_soon && tower_stage()->theme == LEVEL_THEME_CLOCKTOWER);
    CHECK(rig.game.player.snowless);
    CHECK(!game_in_bell_chamber(&rig.game) && !game_in_bell_chamber(NULL));
    CHECK(music_track_for_game(&rig.game) == MUSIC_TRACK_CLOCKTOWER);
    rig.game.player.body.pos.x = (float)((rig.game.clocktower.layout.bell_first + 2) * TILE_SIZE);
    CHECK(game_in_bell_chamber(&rig.game));
    CHECK(music_track_for_game(&rig.game) == MUSIC_TRACK_CLOCKTOWER_BELL);
    game_free(&rig.game);
}

/* ---- the Chrono Pocket Watch ---- */

static void test_a_tap_opens_a_pulse_that_stops_the_works_and_a_hold_a_wider_one(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    give_the_watch(&rig);
    CHECK(clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = CMACH_RAIL, .x = 430.0f, .y = 150.0f, .size = 44.0f }));
    CHECK(clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = CMACH_RAIL, .x = 900.0f, .y = 150.0f, .size = 44.0f }));
    rig_tick(&rig, BUTTON_FIRE);
    rig_ticks(&rig, 0, 30);
    CHECK(game->clocktower.stop_left > 0.0f && !game->clocktower.pulse_wide && game->player.watch_pulse == 0);
    CHECK_NEAR(game_watch_stop_radius(game), WATCH_RADIUS_PX, 0.01f);
    CHECK(rig.heard[SOUND_WATCH_PULSE] == 1);
    const float near = game->clocktower.machines.items[0].clock;
    const float far = game->clocktower.machines.items[1].clock;
    rig_ticks(&rig, 0, 40);
    CHECK_NEAR(game->clocktower.machines.items[0].clock, near, 0.0001f);
    CHECK(game->clocktower.machines.items[1].clock > far + 0.5f);
    rig_tick(&rig, BUTTON_FIRE);                                            /* still cooling */
    rig_ticks(&rig, 0, 30);
    CHECK(rig.heard[SOUND_WATCH_PULSE] == 1);
    rig_ticks(&rig, 0, (int)((WATCH_COOLDOWN + 1.0f) * 60.0f));
    CHECK(game->clocktower.stop_left == 0.0f && game_watch_stop_radius(game) == 0.0f && rig.heard[SOUND_WATCH_END] == 1);
    rig_ticks(&rig, BUTTON_FIRE, (int)(WATCH_CHARGE_TIME * 60.0f) + 30);
    rig_ticks(&rig, 0, 30);
    CHECK(game->clocktower.pulse_wide && rig.heard[SOUND_WATCH_WIDE] == 1 && rig.heard[SOUND_WATCH_CHARGED] == 1);
    CHECK_NEAR(game_watch_stop_radius(game), WATCH_RADIUS_WIDE_PX, 0.01f);
    game_free(game);
}

/* A beetle, a cuckoo in its dive and a gargoyle in the ring, a beetle far outside it. */
static void ring_of_three(Rig *rig)
{
    Game *game = &rig->game;
    CHECK(cog_beetles_add(&game->clocktower.beetles, (Vec2){ 440.0f, FLOOR_Y }, FACING_RIGHT, 0));
    CHECK(cog_beetles_add(&game->clocktower.beetles, (Vec2){ 900.0f, FLOOR_Y }, FACING_RIGHT, 0));
    CHECK(cuckoos_add(&game->clocktower.cuckoos, (Vec2){ 420.0f, FLOOR_Y - 10.0f }, FACING_LEFT));
    CHECK(gargoyles_add(&game->clocktower.gargoyles, (Vec2){ 396.0f, FLOOR_Y }, FACING_LEFT));
    rig_ticks(rig, 0, 10);
    Cuckoo *cuckoo = &game->clocktower.cuckoos.items[0];
    cuckoo->state = CUCKOO_DIVING;
    cuckoo->timer = 0.2f;
    cuckoo->from = (Vec2){ 440.0f, FLOOR_Y - 90.0f };
    cuckoo->target = (Vec2){ 380.0f, FLOOR_Y - 20.0f };
    cuckoo->body.pos = (Vec2){ 430.0f, FLOOR_Y - 50.0f };
    game->clocktower.stop_left = 2.0f;
    game->clocktower.pulse_at = (Vec2){ 430.0f, FLOOR_Y - 30.0f };
}

static void test_what_the_ring_touches_stands_still_and_goes_on_where_it_was(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    ring_of_three(&rig);
    rig_tick(&rig, 0);
    const CogBeetle *near = &game->clocktower.beetles.items[0];
    const CogBeetle *far = &game->clocktower.beetles.items[1];
    const Cuckoo *cuckoo = &game->clocktower.cuckoos.items[0];
    const Gargoyle *gargoyle = &game->clocktower.gargoyles.items[0];
    const Vec2 at_near = near->body.pos, at_far = far->body.pos, at_bird = cuckoo->body.pos;
    const float bird_timer = cuckoo->timer, beast_timer = gargoyle->timer;
    rig_ticks(&rig, 0, 60);
    CHECK(game_time_stopped(game, body_rect(&near->body)) && game_time_stopped(game, cuckoo_rect(cuckoo)) && game_time_stopped(game, gargoyle_rect(gargoyle)) && !game_time_stopped(game, body_rect(&far->body)));
    CHECK_NEAR(near->body.pos.x, at_near.x, 0.001f);
    CHECK_NEAR(cuckoo->body.pos.y, at_bird.y, 0.001f);
    CHECK_NEAR(cuckoo->timer, bird_timer, 0.0001f);
    CHECK_NEAR(gargoyle->timer, beast_timer, 0.0001f);
    CHECK(fabsf(far->body.pos.x - at_far.x) > 5.0f);
    rig_ticks(&rig, 0, 70);                                                 /* the ring runs out */
    CHECK(game->clocktower.stop_left == 0.0f && !game_time_stopped(game, body_rect(&near->body)) && !game_time_stopped(game, cuckoo_rect(cuckoo)) && !game_time_stopped(game, gargoyle_rect(gargoyle)));
    CHECK(fabsf(near->body.pos.x - at_near.x) < 70.0f * TICK_DT * COG_BEETLE_SPEED + 1.0f);
    CHECK(fabsf(near->body.pos.y - at_near.y) < 0.5f);
    game_free(game);
}

static void test_a_creature_struck_in_stopped_time_is_thrown_at_once(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    ring_of_three(&rig);
    rig_tick(&rig, 0);
    CogBeetle *near = &game->clocktower.beetles.items[0];
    Cuckoo *cuckoo = &game->clocktower.cuckoos.items[0];
    Gargoyle *gargoyle = &game->clocktower.gargoyles.items[0];
    CHECK(cog_beetles_strike(&game->clocktower.beetles, body_rect(&near->body), 1) == 1);
    CHECK(cuckoos_strike(&game->clocktower.cuckoos, cuckoo_rect(cuckoo), 1) == 1);
    CHECK(gargoyles_strike(&game->clocktower.gargoyles, gargoyle_rect(gargoyle), 1) == 1);
    const Vec2 at_near = near->body.pos, at_bird = cuckoo->body.pos;
    rig_ticks(&rig, 0, 4);
    CHECK(fabsf(near->body.pos.x - at_near.x) > 4.0f && fabsf(cuckoo->body.pos.x - at_bird.x) > 4.0f);
    CHECK(gargoyle->state == GARGOYLE_STAGGERED && gargoyle->frozen == 0.0f);                /* its stagger plays out, not held... */
    rig_ticks(&rig, 0, (int)(GARGOYLE_STUN_TIME * 60.0f) + 4);
    CHECK(gargoyle->state != GARGOYLE_STAGGERED && game_time_stopped(game, gargoyle_rect(gargoyle)));          /* ...then the ring has it again... */
    CHECK(gargoyles_strike(&game->clocktower.gargoyles, gargoyle_rect(gargoyle), 1) == 1);       /* ...and the second blow sends it off */
    const float at_beast = gargoyle->body.pos.x;
    rig_ticks(&rig, 0, 4);
    CHECK(gargoyle->state == GARGOYLE_FLUNG && fabsf(gargoyle->body.pos.x - at_beast) > 4.0f);
    game_free(game);
}

static void test_a_platform_he_stands_on_stops_and_carries_him_nowhere_and_he_still_walks(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = CMACH_RAIL, .x = 440.0f, .y = 140.0f, .size = 64.0f }));
    clock_machines_attach(&game->clocktower.machines, &game->workshop.movers);
    game->player.body.pos = (Vec2){ 440.0f - game->player.body.size.x / 2.0f, 140.0f - game->player.body.size.y - 1.0f };
    rig_ticks(&rig, 0, 30);
    CHECK(game->player.on_ground);
    game->clocktower.stop_left = 2.0f;
    game->clocktower.pulse_at = (Vec2){ 440.0f, 130.0f };
    rig_tick(&rig, 0);
    const Vec2 held = game->player.body.pos;
    rig_ticks(&rig, 0, 60);
    CHECK_NEAR(game->player.body.pos.x, held.x, 0.01f);
    CHECK_NEAR(game->player.body.pos.y, held.y, 0.01f);
    rig_ticks(&rig, BUTTON_RIGHT, 6);
    CHECK(game->player.body.pos.x > held.x + 1.0f);                             /* time is stopped for the works, not for him */
    rig_ticks(&rig, 0, 30);
    const float before = game->player.body.pos.x;
    game->clocktower.stop_left = TICK_DT;
    rig_ticks(&rig, 0, 2);
    CHECK(game->player.on_ground && fabsf(game->player.body.pos.x - before) <= 2.0f * CLOCK_RAIL_RUN * CLOCK_RAIL_RATE * TICK_DT + 0.1f);
    game_free(game);
}

static void test_his_sister_keeps_moving_a_new_cast_moves_the_ring_and_a_fall_lets_time_run(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    give_the_watch(&rig);
    game->claire.present = true;
    game->claire.player = game->player;
    game->claire.player.has_lantern = false;
    game->claire.player.body.pos.x -= 60.0f;
    CHECK(cog_beetles_add(&game->clocktower.beetles, (Vec2){ 470.0f, FLOOR_Y }, FACING_RIGHT, 0));
    rig_tick(&rig, BUTTON_FIRE);
    rig_ticks(&rig, 0, 30);
    CHECK(game_time_stopped(game, body_rect(&game->clocktower.beetles.items[0].body)));
    const float sister = game->claire.player.body.pos.x;
    rig_ticks(&rig, BUTTON_RIGHT, 60);
    CHECK(game->claire.player.body.pos.x > sister + 10.0f);
    game->player.body.pos.x = 1200.0f;                                          /* warped away (a mail tube): the ring stays where it was cast */
    rig_ticks(&rig, 0, 2);
    CHECK(game_time_stopped(game, body_rect(&game->clocktower.beetles.items[0].body)));
    rig_ticks(&rig, 0, (int)(WATCH_COOLDOWN * 60.0f));
    rig_tick(&rig, BUTTON_FIRE);                                                /* a new cast, far off: the old place runs again */
    rig_ticks(&rig, 0, 30);
    CHECK(game->clocktower.stop_left > 0.0f && !game_time_stopped(game, body_rect(&game->clocktower.beetles.items[0].body)));
    const int runs = rig.heard[SOUND_WATCH_END];
    game->player.body.pos.y = (float)tilemap_pixel_height(&game->map) + 80.0f;        /* down a gap */
    rig_ticks(&rig, 0, 3);
    CHECK(game->clocktower.stop_left == 0.0f && rig.heard[SOUND_WATCH_END] == runs + 1);
    game_free(game);
}

static void test_a_snowball_hangs_harmless_in_the_ring_and_flies_on_after(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    game->clocktower.stop_left = 1.0f;
    game->clocktower.pulse_at = (Vec2){ 440.0f, 180.0f };
    Projectile *ball = &game->foe_balls.items[0];
    ball->state = PROJECTILE_FLYING;
    ball->kind = PROJECTILE_FOE_BALL;
    ball->body.pos = (Vec2){ 436.0f, FLOOR_Y - 14.0f };                       /* right on him */
    ball->body.size = (Vec2){ 4.0f, 4.0f };
    ball->body.vel = (Vec2){ 100.0f, 0.0f };
    rig_ticks(&rig, 0, 40);
    CHECK(ball->state == PROJECTILE_FLYING && ball->held && game->player.stagger_timer == 0.0f);
    CHECK_NEAR(ball->body.pos.x, 436.0f, 0.01f);
    CHECK_NEAR(ball->body.vel.x, 100.0f, 0.01f);
    CHECK_NEAR(ball->body.vel.y, 0.0f, 0.01f);
    game->player.body.pos.x = 300.0f;
    rig_ticks(&rig, 0, 25);
    CHECK(!ball->held && ball->body.pos.x > 436.0f);
    game_free(game);
}

static void test_the_watch_is_taken_carried_and_kept_through_a_fall(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    fire_lantern_pickup_set(&game->lantern_item, (Vec2){ 440.0f, FLOOR_Y });
    game->lantern_item.watch = true;
    rig_ticks(&rig, BUTTON_RIGHT, 30);
    rig_ticks(&rig, BUTTON_DOWN, 20);
    CHECK(game->player.has_lantern && game->player.lantern_is_watch);
    CHECK(rig.heard[SOUND_WATCH_PICKUP] == 1);
    const Carry carry = carry_of(game);
    CHECK(carry.items.held == STAGE_ITEM_WATCH);
    static Rig next;
    rig_init(&next);
    carry_apply(&next.game, &carry);
    CHECK(next.game.player.has_lantern && next.game.player.lantern_is_watch);
    rig_ticks(&rig, 0, 60);
    game->player.body.pos.y = (float)tilemap_pixel_height(&game->map) + 80.0f;        /* down a gap */
    rig_ticks(&rig, 0, 60 * 8);
    CHECK(game->deaths == 1 && !game->lantern_item.active && game->player.has_lantern && game->player.lantern_is_watch);
    game_free(&next.game);
    game_free(game);
}

/* ---- the works over the game ---- */

static void test_a_punch_throws_a_lever_and_a_snowball_opens_the_brass_panel(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(clock_switches_add(&game->clocktower.switches, &game->clocktower.props, (Vec2){ 418.0f, FLOOR_Y }, 1, false));
    CHECK(clock_switches_add(&game->clocktower.switches, &game->clocktower.props, (Vec2){ 700.0f, FLOOR_Y }, 2, true));
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 20);
    CHECK(game->clocktower.switches.items[0].on && rig.heard[SOUND_CLOCK_LEVER] == 1);
    CHECK(clock_panels_add(&game->clocktower.panels, &game->map, 40, BASE_SURFACE_ROW - 3, false));
    Projectile *ball = &game->projectiles.items[0];
    ball->state = PROJECTILE_FLYING;
    ball->body.pos = (Vec2){ 40.0f * TILE_SIZE - 12.0f, FLOOR_Y - 24.0f };
    ball->body.size = (Vec2){ 4.0f, 4.0f };
    ball->body.vel = (Vec2){ 100.0f, 0.0f };
    rig_ticks(&rig, 0, 80);
    CHECK(game->clocktower.panels.items[0].state == CPANEL_OPEN && rig.heard[SOUND_BRASS_PANEL] == 1);
    ball->state = PROJECTILE_FLYING;
    ball->body.pos = (Vec2){ 700.0f, FLOOR_Y - 12.0f };
    ball->body.vel = (Vec2){ 100.0f, -40.0f };
    rig_tick(&rig, 0);
    CHECK(game->clocktower.switches.items[1].on && rig.heard[SOUND_CLOCK_WIND] == 1);
    game_free(game);
}

static void test_the_works_and_creatures_bump_him_and_are_heard(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = CMACH_SPIKES, .x = 440.0f, .y = FLOOR_Y, .size = 32.0f }));
    rig_ticks(&rig, BUTTON_RIGHT, 40);
    CHECK(rig.heard[SOUND_TEETH_CLANK] >= 1 && rig.heard[SOUND_HURT] >= 1);
    clock_machines_clear(&game->clocktower.machines);
    CHECK(clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = CMACH_PENDULUM, .x = 600.0f, .y = 4.0f, .size = 100.0f }));
    CHECK(clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = CMACH_PAWL, .x = 560.0f, .y = FLOOR_Y }));
    CHECK(clock_machines_add(&game->clocktower.machines, (ClockMachine){ .kind = CMACH_WEIGHT, .x = 520.0f, .y = 6.0f, .size = 100.0f }));
    player_init(&game->player, (Vec2){ 420.0f, FLOOR_Y });
    rig_ticks(&rig, 0, 60 * 7);
    CHECK(rig.heard[SOUND_PENDULUM_TOCK] && rig.heard[SOUND_PAWL_CLICK] && rig.heard[SOUND_PAWL_SNAP] && rig.heard[SOUND_WEIGHT_DROP] && rig.heard[SOUND_WEIGHT_THUD]);
    clock_machines_clear(&game->clocktower.machines);

    player_init(&game->player, (Vec2){ 420.0f, FLOOR_Y });
    CHECK(cog_beetles_add(&game->clocktower.beetles, (Vec2){ 450.0f, FLOOR_Y }, FACING_LEFT, 0));
    rig_ticks(&rig, 0, 60 * 3);
    CHECK(rig.heard[SOUND_COG_REAR] && rig.heard[SOUND_COG_NIP] && rig.heard[SOUND_COG_TICK]);
    cog_beetles_clear(&game->clocktower.beetles);
    player_init(&game->player, (Vec2){ 420.0f, FLOOR_Y });
    CHECK(cuckoos_add(&game->clocktower.cuckoos, (Vec2){ 460.0f, FLOOR_Y - CUCKOO_DOOR_UP_PX }, FACING_LEFT));
    rig_ticks(&rig, 0, 60 * 6);
    CHECK(rig.heard[SOUND_SENTRY_CHIME] && rig.heard[SOUND_SENTRY_LAUNCH] && rig.heard[SOUND_SENTRY_CLACK] && rig.heard[SOUND_SENTRY_SHUT]);
    cuckoos_clear(&game->clocktower.cuckoos);
    player_init(&game->player, (Vec2){ 420.0f, FLOOR_Y });
    CHECK(gargoyles_add(&game->clocktower.gargoyles, (Vec2){ 480.0f, FLOOR_Y }, FACING_LEFT));
    rig_ticks(&rig, 0, 60 * 3);
    CHECK(rig.heard[SOUND_GARGOYLE_REAR] && rig.heard[SOUND_GARGOYLE_SLAM] && rig.heard[SOUND_GARGOYLE_RING]);

    /* bumped by the gargoyle itself, then struck twice by his fist */
    player_init(&game->player, (Vec2){ 472.0f, FLOOR_Y });
    rig_ticks(&rig, 0, 2);
    CHECK(game->player.invulnerable_timer > 0.0f);
    for (int blow = 0; blow < 2; blow++) {
        player_init(&game->player, (Vec2){ game->clocktower.gargoyles.items[0].body.pos.x - 8.0f, FLOOR_Y });
        game->player.invulnerable_timer = 5.0f;
        game->player.facing = FACING_RIGHT;
        rig_tick(&rig, BUTTON_PUNCH);
        rig_ticks(&rig, 0, 50);
    }
    CHECK(rig.heard[SOUND_GARGOYLE_HURT] == 1 && rig.heard[SOUND_GARGOYLE_HIT] == 1);

    for (int kind = 0; kind < 2; kind++) {                                  /* the other two: bumped, then struck */
        player_init(&game->player, (Vec2){ 420.0f, FLOOR_Y });
        game->player.invulnerable_timer = 5.0f;
        rig_ticks(&rig, 0, 4);
        if (kind == 0) {
            CHECK(cog_beetles_add(&game->clocktower.beetles, (Vec2){ 436.0f, FLOOR_Y }, FACING_RIGHT, 0));
        } else {
            CHECK(cuckoos_add(&game->clocktower.cuckoos, (Vec2){ 434.0f, FLOOR_Y + 4.0f }, FACING_RIGHT));
            game->clocktower.cuckoos.items[0].state = CUCKOO_PERCHED;
        }
        game->player.facing = FACING_RIGHT;
        rig_tick(&rig, BUTTON_PUNCH);
        rig_ticks(&rig, 0, 30);
    }
    CHECK(rig.heard[SOUND_COG_HIT] == 1 && rig.heard[SOUND_SENTRY_HIT] == 1);
    for (int kind = 0; kind < 2; kind++) {
        cog_beetles_clear(&game->clocktower.beetles);
        cuckoos_clear(&game->clocktower.cuckoos);
        player_init(&game->player, (Vec2){ 420.0f, FLOOR_Y });
        if (kind == 0) {
            CHECK(cog_beetles_add(&game->clocktower.beetles, (Vec2){ 420.0f, FLOOR_Y }, FACING_RIGHT, 0));
        } else {
            CHECK(cuckoos_add(&game->clocktower.cuckoos, (Vec2){ 420.0f, FLOOR_Y }, FACING_RIGHT));
            game->clocktower.cuckoos.items[0].state = CUCKOO_PERCHED;
        }
        rig_ticks(&rig, 0, 2);
        CHECK(game->player.invulnerable_timer > 0.0f);
    }
    game_free(game);
}

static void test_the_mice_are_freed_the_inner_panel_opens_and_the_tube_carries_him(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(clock_panels_add(&game->clocktower.panels, &game->map, 60, BASE_SURFACE_ROW - 3, true));
    (void)villagers_add(&game->villagers, (Vec2){ 418.0f, FLOOR_Y }, 0);
    for (int i = 0; i < 6 && !villagers_all_freed(&game->villagers); i++) {
        player_init(&game->player, (Vec2){ 404.0f, FLOOR_Y });
        game->player.facing = FACING_RIGHT;
        rig_tick(&rig, BUTTON_PUNCH);
        rig_ticks(&rig, 0, 30);
    }
    CHECK(villagers_all_freed(&game->villagers));
    rig_ticks(&rig, 0, 240);
    CHECK(rig.heard[SOUND_MOUSE_CRACK] && rig.heard[SOUND_MOUSE_FREED] && rig.heard[SOUND_MICE_FREED]);
    CHECK(game->clocktower.panels.items[0].state == CPANEL_OPEN);

    CHECK(warps_add(&game->workshop.warps, (Vec2){ 700.0f, FLOOR_Y }, (Vec2){ 900.0f, FLOOR_Y }, true));
    player_init(&game->player, (Vec2){ 700.0f, FLOOR_Y });
    game->camera.x = 500.0f;
    rig_ticks(&rig, 0, 10);
    for (int i = 0; i < 180; i++) {
        rig_tick(&rig, i < 20 ? BUTTON_DOWN : 0u);
        if (game->warp_requested) {
            CHECK(game_warp_arrive(game));
        }
    }
    CHECK(rig.heard[SOUND_TUBE_IN] == 1 && rig.heard[SOUND_TUBE_OUT] == 1 && rig.heard[SOUND_WARP_ENTER] == 0);
    CHECK(game->player.body.pos.x > 850.0f);
    game_free(game);
}

static void test_midnight_tolls_and_the_gear_snaps_free(void)
{
    static Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    Clocktower *tower = &game->clocktower;
    CHECK(clock_machines_add(&tower->machines, (ClockMachine){ .kind = CMACH_GEAR, .x = 600.0f, .y = 100.0f, .size = 24.0f, .dir = 1, .bare = true, .halted = true }));
    CHECK(clock_props_add(&tower->props, CPROP_BELL, 500.0f, FLOOR_Y, 0));
    game->has_goal = true;
    player_init(&game->player, (Vec2){ game_goal_x(game) - 30.0f, FLOOR_Y });
    game->camera.x = game_goal_x(game) - 200.0f;
    rig_ticks(&rig, BUTTON_RIGHT, 60);
    rig_ticks(&rig, 0, 100);
    CHECK(tower->finale > 0.0f && tower->tolls == 3 && !tower->machines.items[0].halted && tower->props.items[0].state == 1);
    CHECK(rig.heard[SOUND_GEAR_FREE] == 1 && rig.heard[SOUND_MIDNIGHT_TOLL] == 3);
    game_free(game);
}

void test_clock_game(void)
{
    test_every_level_has_its_parts_in_order();
    test_every_cuckoo_clock_stands_on_a_post_down_to_a_floor();
    test_the_same_seed_makes_the_same_tower();
    test_every_plank_can_be_reached();
    test_no_platform_of_the_works_ever_runs_through_a_tile();
    test_a_bot_reaches_the_pole_at_every_difficulty();
    test_the_stage_is_the_tail_after_the_falls_and_its_music_races_in_the_bell_chamber();
    test_a_tap_opens_a_pulse_that_stops_the_works_and_a_hold_a_wider_one();
    test_what_the_ring_touches_stands_still_and_goes_on_where_it_was();
    test_a_creature_struck_in_stopped_time_is_thrown_at_once();
    test_a_platform_he_stands_on_stops_and_carries_him_nowhere_and_he_still_walks();
    test_his_sister_keeps_moving_a_new_cast_moves_the_ring_and_a_fall_lets_time_run();
    test_a_snowball_hangs_harmless_in_the_ring_and_flies_on_after();
    test_the_watch_is_taken_carried_and_kept_through_a_fall();
    test_a_punch_throws_a_lever_and_a_snowball_opens_the_brass_panel();
    test_the_works_and_creatures_bump_him_and_are_heard();
    test_the_mice_are_freed_the_inner_panel_opens_and_the_tube_carries_him();
    test_midnight_tolls_and_the_gear_snaps_free();
}
