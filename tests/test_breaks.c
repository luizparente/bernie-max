/*
 * test_breaks.c - Every weapon, used the way the controller's one button uses it, still breaks blocks and both breakable walls and frees captives (world/game_breaks.h); a bare fist opens
 * neither wall and not the village's icing. And every weapon works every lever, valve wheel, switch, cage, ornament and machine (world/game_thing_blows.h; the user, 2026-12-23).
 */
#include <stdio.h>

#include "core/config.h"
#include "presentation/fx.h"
#include "presentation/fx_ward.h"
#include "sound/sfx.h"
#include "test.h"
#include "world/game.h"
#include "world/game_breaks.h"
#include "world/game_ward.h"

enum { LANTERN, CANNON, YOYO, BELL, BOW, TORCH, SHIELD, REINS, HARPOON, WATCH, FAN, MIRROR, BOOMERANG, CANE, ICY, FIST, ARMS };
enum { AT_BLOCK, AT_FROST, AT_CRACKED, AT_CAPTIVE, AT_VILLAGER, AT_MONKEY, TARGETS };

static void arm(Player *p, int item)
{
    p->has_lantern = item <= MIRROR;
    p->lantern_is_cannon = item == CANNON;   p->lantern_is_yoyo = item == YOYO;     p->lantern_is_bell = item == BELL;   p->lantern_is_bow = item == BOW;
    p->lantern_is_torch = item == TORCH;     p->lantern_is_shield = item == SHIELD; p->lantern_is_reins = item == REINS; p->lantern_is_harpoon = item == HARPOON;
    p->lantern_is_watch = item == WATCH;     p->lantern_is_fan = item == FAN;       p->lantern_is_mirror = item == MIRROR;
    p->has_boomerang = item == BOOMERANG;
    p->sword_hits = item == CANE ? PLAYER_SWORD_HITS : (item == ICY ? ICY_SWORD_HITS : 0);
}

/* One press (how 0 a tap, 1 a hold of a second and a bit, 2 held while running at it: the shield dashes) with the thing beside him; true when it gave way. */
static bool gave_way_at(int item, int target, int how, int away)
{
    static Game game;
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    for (int c = 0; c < map.cols; c++) {
        tilemap_set(&map, c, 12, TILE_GROUND);
    }
    game_init_blank(&game, 480, &map, (Vec2){ 5.5f * TILE_SIZE, 12.0f * TILE_SIZE });
    game.params.theme = target == AT_VILLAGER ? LEVEL_THEME_VILLAGE : (target == AT_MONKEY ? LEVEL_THEME_HOTSPRINGS : LEVEL_THEME_WORKSHOP);
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 30; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    game.player.facing = FACING_RIGHT;
    arm(&game.player, item);
    const int col = (int)((game.player.body.pos.x + game.player.body.size.x) / TILE_SIZE) + away;
    const TileType type = target == AT_BLOCK ? TILE_PRESENT : (target == AT_FROST ? TILE_FROST_WALL : TILE_CRACKED);
    if (target <= AT_CRACKED) {
        tilemap_set(&game.map, col, 11, type);
        tilemap_set(&game.map, col, 10, type);
    } else {
        CHECK(villagers_add(&game.villagers, (Vec2){ (float)col * TILE_SIZE, 12.0f * TILE_SIZE }, 0));
    }
    const uint32_t press = item >= CANE ? BUTTON_PUNCH : (BUTTON_FIRE | BUTTON_SNOW);
    bool done = false;
    for (int t = 0; t < 180 && !done; t++) {
        input_update(&input, t >= 1 && t < (how != 0 ? 90 : 2) ? press | (how == 2 ? BUTTON_RIGHT : 0u) : 0u);
        game_update(&game, &input);
        done = target <= AT_CRACKED ? tilemap_get(&game.map, col, 11) != type : villagers_freed(&game.villagers) > 0;
    }
    game_free(&game);
    return done;
}

static bool gave_way(int item, int target, int how)
{
    return gave_way_at(item, target, how, 1);
}

/* The user found the watch's ring doing nothing: what a weapon throws, rings or pulses out to must do it too, a few tiles off, well past his fist. */
static void test_what_reaches_further_than_his_fist_frees_and_breaks_there(void)
{
    static const int k_ranged[] = { LANTERN, CANNON, YOYO, BELL, BOW, TORCH, REINS, HARPOON, WATCH, FAN, MIRROR, BOOMERANG };
    for (size_t i = 0; i < sizeof k_ranged / sizeof k_ranged[0]; i++) {
        for (int target = 0; target < TARGETS; target++) {
            const int item = k_ranged[i];
            const bool done = gave_way_at(item, target, 0, 3) || gave_way_at(item, target, 1, 3);
            if (!done) {
                printf("    weapon %d does nothing to target %d three tiles off\n", item, target);
            }
            CHECK(done);
        }
    }
}

static void test_every_weapon_frees_and_breaks(void)
{
    for (int item = 0; item < FIST; item++) {
        for (int target = 0; target < TARGETS; target++) {
            const bool done = gave_way(item, target, 0) || gave_way(item, target, 1) || gave_way(item, target, 2);
            if (!done) {
                printf("    weapon %d does nothing to target %d\n", item, target);
            }
            CHECK(done);
        }
    }
}

static void test_a_bare_fist_keeps_its_limits(void)
{
    CHECK(gave_way(FIST, AT_BLOCK, 0));
    CHECK(gave_way(FIST, AT_CAPTIVE, 0));
    CHECK(gave_way(FIST, AT_MONKEY, 0));
    CHECK(!gave_way(FIST, AT_FROST, 0));
    CHECK(!gave_way(FIST, AT_CRACKED, 0));
    CHECK(!gave_way(FIST, AT_VILLAGER, 0));
}

static void test_a_frost_wall_goes_by_the_column(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 8, 8));
    for (int row = 1; row < 6; row++) {
        tilemap_set(&map, 3, row, TILE_FROST_WALL);
    }
    TileCell broken[2];
    CHECK(tilemap_break_frost_in_rect(&map, (Rect){ 3.0f * TILE_SIZE + 1.0f, 4.0f * TILE_SIZE + 1.0f, 2.0f, 2.0f }, broken, 2) == 5);
    CHECK(broken[0].row == 1 && broken[1].row == 2 && broken[1].type == TILE_FROST_WALL);
    CHECK(tilemap_get(&map, 3, 1) == TILE_EMPTY && tilemap_get(&map, 3, 5) == TILE_EMPTY);
    tilemap_free(&map);
}

/* The staff's bubble and the fan's gust knock down every stage's shots, and each goes in a burst: nothing gets through because it was drawn up for another stage. */
static void test_the_staff_and_the_fan_end_every_stages_shots(void)
{
    static Game game;
    CHECK(game_init_test_room(&game, 320));
    const Vec2 near = { 100.0f, 100.0f };
    const Vec2 far = { 260.0f, 100.0f };
    game.snipers.blobs[0].active = true;
    game.snipers.blobs[0].pos = near;
    game.snipers.blobs[1].active = true;
    game.snipers.blobs[1].pos = far;
    game.tank.shells[0].active = true;
    game.tank.shells[0].pos = near;
    game.wreck.cannoneers.balls[0].active = true;
    game.wreck.cannoneers.balls[0].pos = near;
    game.fort.kites.bombs[0].active = true;
    game.fort.kites.bombs[0].pos = near;
    game.hotsprings.toads.globs[0].active = true;
    game.hotsprings.toads.globs[0].pos = near;
    game.pass.archers.arrows[0].active = true;
    game.pass.archers.arrows[0].pos = near;
    game.fort.catapults.items[0].active = true;
    game.fort.catapults.items[0].ball_flying = true;
    const Rect ball = catapult_ball_rect(&game.fort.catapults.items[0]);
    CHECK(game_ward_area(&game, (Rect){ 80.0f, 80.0f, 40.0f, 40.0f }, false) == 5);    /* (the toad's water is left for the fan to blow back) */
    CHECK(!game.snipers.blobs[0].active && game.snipers.blobs[1].active && !game.tank.shells[0].active);
    CHECK(game.hotsprings.toads.globs[0].active && game.ward.count == 5);
    CHECK(game_ward_circle(&game, near, 30.0f) == 1 && !game.hotsprings.toads.globs[0].active);
    CHECK(game_ward_circle(&game, (Vec2){ ball.x + ball.w / 2.0f, ball.y + ball.h / 2.0f }, 4.0f) == 1);
    CHECK(!game.fort.catapults.items[0].ball_flying);
    for (int i = 0; i < MAX_WARDED + 2; i++) {                                         /* more than are remembered: all still end */
        game.snipers.blobs[i].active = true;
        game.snipers.blobs[i].pos = near;
    }
    CHECK(game_ward_circle(&game, near, 10.0f) == MAX_WARDED + 2 && game.ward.count == MAX_WARDED);
    static Fx fx;
    fx_init(&fx, 320, 3);
    fx_observe_ward(&fx, &game);
    CHECK(fx_particle_count(&fx) > 0);
    static Sfx sfx;
    sfx_init(&sfx, 5);
    game.ward.count = 0;
    sfx_update(&sfx, &game);
    game.ward.count = 1;
    game.ward.at[0] = near;
    sfx_update(&sfx, &game);
    int chimes = 0;
    for (int i = 0; i < sfx.count; i++) {
        chimes += sfx.events[i].sound == SOUND_BELL_DEFLECT;
    }
    CHECK(chimes > 0);
    game_free(&game);
}

/* What is not a tile or a captive but answers to a blow: one of each the game has. */
enum { ON_BRIDGE_LEVER, ON_GATE_LEVER, ON_HALLS_LEVER, ON_HOT_LEVER, ON_VALVE_WHEEL, ON_CLOCK_SWITCH, ON_SCULPTURE, ON_SANTAS_CAGE, ON_STEAM_CURTAIN, ON_CATAPULT, ON_BARREL, THINGS };
static const char *const k_things[THINGS] = { "drawbridge lever", "gate lever", "halls lever", "hot springs lever", "workshop valve wheel",
                                              "clock switch", "ice sculpture", "Santa's cage", "steam curtain", "catapult", "rolling barrel" };
enum { THROWN_CANE = ARMS, SNOWBALL, WAYS, IDLE = WAYS };     /* (IDLE: the control, no button at all) */

/* Puts the thing with its left edge at column `col` of the blank room. */
static void set_up(Game *game, int thing, int col)
{
    const float x = (float)(col * TILE_SIZE), floor = 12.0f * TILE_SIZE, mid = x + TILE_SIZE / 2.0f;
    switch (thing) {
    case ON_BRIDGE_LEVER:
        game->fort.present = true;
        CHECK(drawbridges_add(&game->fort.bridges, col + FORT_LEVER_BEFORE_COLS, 3, 12));
        break;
    case ON_GATE_LEVER:
        game->fort.present = true;
        CHECK(portcullises_add(&game->fort.gates, col + 2, 8, 4, 0.0f));
        break;
    case ON_HALLS_LEVER:
        game->halls.present = true;
        CHECK(portcullises_add(&game->halls.bars, col + 2, 8, 4, 0.0f));
        break;
    case ON_HOT_LEVER:
        game->hotsprings.present = true;
        CHECK(valves_add(&game->hotsprings.levers, (Vec2){ mid, floor - 8.0f }, 1, true));
        break;
    case ON_VALVE_WHEEL:
        CHECK(valves_add(&game->workshop.valves, (Vec2){ mid, floor - 8.0f }, 1, false));
        break;
    case ON_CLOCK_SWITCH:
        game->clocktower.present = true;
        CHECK(clock_switches_add(&game->clocktower.switches, &game->clocktower.props, (Vec2){ mid, floor }, 1, false));
        break;
    case ON_SCULPTURE:
        game->halls.present = true;
        CHECK(halls_props_add(&game->halls.props, QPROP_SWAN, x + 11.0f, floor) != NULL);
        break;
    case ON_SANTAS_CAGE:
        game->finale = (Finale){ .kind = FINALE_CATACOMBS, .phase = FIN_CAGE, .cage_x = x + 34.0f, .floor_y = floor, .right = 640.0f };
        witch_boss_init(&game->finale.witch, 7u, 0.0f, 640.0f, floor, 3, false);
        break;
    case ON_STEAM_CURTAIN:
        game->hotsprings.present = true;
        game->hotsprings.curtain = (HotBarrier){ .present = true, .col = col, .top_row = 8, .bottom_row = 11 };
        for (int row = 8; row < 12; row++) {
            tilemap_set(&game->map, col, row, TILE_GATE);
        }
        break;
    case ON_CATAPULT:
        game->fort.present = true;
        CHECK(catapults_add(&game->fort.catapults, x + CATAPULT_WIDTH / 2.0f, floor, 5u));
        break;
    default:
        game->wreck.present = true;
        game->wreck.barrels.items[0] = (Barrel){ .active = true, .state = BARREL_ROLLING, .body = { .pos = { x, floor - BARREL_SIZE_PX }, .size = { BARREL_SIZE_PX, BARREL_SIZE_PX } } };
        break;
    }
}

static bool answered(const Game *game, int thing)
{
    switch (thing) {
    case ON_BRIDGE_LEVER:
        return game->fort.bridges.items[0].state != BRIDGE_RAISED;
    case ON_GATE_LEVER:
        return game->fort.gates.items[0].held;
    case ON_HALLS_LEVER:
        return game->halls.bars.items[0].held;
    case ON_HOT_LEVER:
        return game->hotsprings.levers.items[0].spin > 0.0f;
    case ON_VALVE_WHEEL:
        return game->workshop.valves.items[0].spin > 0.0f;
    case ON_CLOCK_SWITCH:
        return game->clocktower.switches.items[0].on;
    case ON_SCULPTURE:
        return game->halls.props.items[0].kind == QPROP_SHARDS;
    case ON_SANTAS_CAGE:
        return game->finale.phase != FIN_CAGE;
    case ON_STEAM_CURTAIN:
        return game->hotsprings.curtain.open;
    case ON_CATAPULT:
        return game->fort.catapults.items[0].state == CATAPULT_BROKEN;
    default:
        return (game->wreck.barrels.items[0].events & BARREL_EVENT_POP) != 0;        /* struck (rolling into a wall bursts it too) */
    }
}

static bool worked_at(int way, int thing, int how, int away)
{
    static Game game;
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    for (int c = 0; c < map.cols; c++) {
        tilemap_set(&map, c, 12, TILE_GROUND);
    }
    game_init_blank(&game, 480, &map, (Vec2){ 5.5f * TILE_SIZE, 12.0f * TILE_SIZE });
    game.params.theme = way == SNOWBALL ? LEVEL_THEME_FOREST : LEVEL_THEME_WORKSHOP;          /* (a snowball needs snow to scoop) */
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 30; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    game.player.facing = FACING_RIGHT;
    arm(&game.player, way == IDLE ? FIST : way == THROWN_CANE ? CANE : (way == SNOWBALL ? FIST : way));
    /* A barrel comes at him: it starts further out, as one does in play, and he presses again and again until it is on him. */
    set_up(&game, thing, (int)((game.player.body.pos.x + game.player.body.size.x) / TILE_SIZE) + away + (thing == ON_BARREL ? 4 : 0));
    const uint32_t press = way == IDLE ? 0u : way == SNOWBALL ? BUTTON_SNOW : (way >= CANE && way <= FIST ? BUTTON_PUNCH : (BUTTON_FIRE | BUTTON_SNOW));
    bool done = false;
    for (int t = 0; t < 180 && !done; t++) {
        const bool pressing = thing == ON_BARREL && how == 0 ? t % 24 < 2 : t >= 1 && t < (how != 0 ? 90 : 2);
        input_update(&input, pressing ? press | (how == 2 ? BUTTON_RIGHT : 0u) : 0u);
        game_update(&game, &input);
        done = answered(&game, thing);
    }
    game_free(&game);
    return done;
}

static void test_every_weapon_works_every_lever_switch_and_cage(void)
{
    for (int thing = 0; thing < THINGS; thing++) {
        const bool alone = worked_at(IDLE, thing, 0, 3);
        if (alone) {
            printf("    the %s answers with no button pressed\n", k_things[thing]);
        }
        CHECK(!alone);                                      /* (or the rest proves nothing) */
    }
    for (int way = 0; way < WAYS; way++) {
        for (int thing = 0; thing < THINGS; thing++) {
            if (way == WATCH && (thing == ON_CATAPULT || thing == ON_BARREL)) {
                continue;                                   /* what moves at him the watch holds still, as it holds a creature */
            }
            if (way == SNOWBALL && (thing == ON_VALVE_WHEEL || thing == ON_SANTAS_CAGE || thing == ON_BARREL)) {
                continue;                                   /* the workshop, the catacombs and the Wreck (where the barrels are) have no snow to scoop */
            }
            const bool done = worked_at(way, thing, 0, 1) || worked_at(way, thing, 1, 1) || worked_at(way, thing, 2, 1);
            if (!done) {
                printf("    weapon %d does not work the %s\n", way, k_things[thing]);
            }
            CHECK(done);
            if (way == SHIELD || way == CANE || way == ICY || way == FIST) {
                continue;                                   /* (his arm's length) */
            }
            const bool far_off = worked_at(way, thing, 0, 3) || worked_at(way, thing, 1, 3);
            if (!far_off) {
                printf("    weapon %d does not reach the %s three tiles off\n", way, k_things[thing]);
            }
            CHECK(far_off);
        }
    }
}

void test_breaks(void)
{
    test_every_weapon_works_every_lever_switch_and_cage();
    test_the_staff_and_the_fan_end_every_stages_shots();
    test_every_weapon_frees_and_breaks();
    test_what_reaches_further_than_his_fist_frees_and_breaks_there();
    test_a_bare_fist_keeps_its_limits();
    test_a_frost_wall_goes_by_the_column();
}
