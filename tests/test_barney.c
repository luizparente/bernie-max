/*
 * test_barney.c - Barney, his jack russell: the way finder (npc/dog_path.h), what the companions share (npc/companion.h), what he does on his own (npc/barney.h), and the game round him
 * (world/game_barney.h, game_barney_talk.h): his cell in the Snow Fort, the talk, the coins, the rooms and stages after, the sleigh, his sounds, his dust and his pictures.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "npc/barney.h"
#include "npc/dog_path.h"
#include "presentation/barney_anim.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "ui/font.h"
#include "world/carry.h"
#include "world/finale_parts.h"
#include "world/game.h"
#include "world/game_barney.h"
#include "world/game_barney_talk.h"
#include "world/game_meeting.h"
#include "world/game_player.h"
#include "world/house.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define COLS 200
#define FLOOR_ROW (SCREEN_H / TILE_SIZE - 2)
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))
#define X_OF(col) (((float)(col) + 0.5f) * (float)TILE_SIZE)
#define SECOND TICKS_PER_SECOND

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
    Input input;
    int heard[SOUND_COUNT];
    int events[16];             /* ticks each BARNEY_EVENT_* bit was set */
} Rig;

static Rig rig;

static void tick(uint32_t buttons)
{
    input_update(&rig.input, buttons);
    game_update(&rig.game, &rig.input);
    sfx_update(&rig.sfx, &rig.game);
    fx_update(&rig.fx, &rig.game);
    for (int i = 0; i < rig.sfx.count; i++) {
        rig.heard[rig.sfx.events[i].sound]++;
    }
    for (int bit = 1; bit < 16; bit <<= 1) {
        rig.events[bit] += (rig.game.barney.events & (uint32_t)bit) != 0 ? 1 : 0;
    }
}

static void ticks(uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        tick(buttons);
    }
}

static void open_floor(TileMap *map)
{
    CHECK(tilemap_init(map, COLS, SCREEN_H / TILE_SIZE));
    for (int col = 0; col < COLS; col++) {
        for (int row = FLOOR_ROW; row < map->rows; row++) {
            tilemap_set(map, col, row, TILE_GROUND);
        }
    }
}

/* A long flat floor, Bernie at `col` and Barney beside him. */
static Game *flat(int col)
{
    TileMap map;
    open_floor(&map);
    memset(&rig, 0, sizeof rig);
    game_init_blank(&rig.game, VIEW_W, &map, (Vec2){ X_OF(col), FLOOR_Y });
    sfx_init(&rig.sfx, 1u);
    fx_init(&rig.fx, VIEW_W, 3u);
    carry_apply(&rig.game, &(Carry){ .barney = true });
    ticks(0u, 3);
    memset(rig.events, 0, sizeof rig.events);
    return &rig.game;
}

static void set_column(TileMap *map, int col, int from_row, int to_row, TileType type)
{
    for (int row = from_row; row <= to_row; row++) {
        tilemap_set(map, col, row, type);
    }
}

/* One coin at rest on the floor of (col, row). */
static Coin *lay_coin(Game *game, int slot, int col, int row, float age)
{
    Coin *coin = &game->coins.items[slot];
    *coin = (Coin){ .active = true, .age = age, .spin_dir = 1.0f,
                    .body = { .pos = { X_OF(col) - COIN_SIZE / 2.0f, (float)((row + 1) * TILE_SIZE) - COIN_SIZE }, .size = { COIN_SIZE, COIN_SIZE } } };
    return coin;
}

static float gap_to_him(const Game *game)
{
    return fabsf(game->barney.feet.x - game_player_center_x(game));
}

/* ---- The way ---------------------------------------------------------------- */

static void test_where_a_dog_can_stand(void)
{
    TileMap map;
    open_floor(&map);
    set_column(&map, 30, 6, FLOOR_ROW - 1, TILE_LADDER);
    tilemap_set(&map, 40, 8, TILE_SHELF);
    CHECK(dog_can_stand(&map, (DogCell){ 10, FLOOR_ROW - 1 }) && !dog_can_stand(&map, (DogCell){ 10, FLOOR_ROW - 2 }));
    CHECK(!dog_can_stand(&map, (DogCell){ 10, FLOOR_ROW }));                          /* in the ground */
    CHECK(dog_can_stand(&map, (DogCell){ 30, 7 }) && dog_can_stand(&map, (DogCell){ 30, 5 }) && !dog_can_stand(&map, (DogCell){ 30, 4 }));
    CHECK(dog_can_stand(&map, (DogCell){ 40, 7 }));
    CHECK(!dog_can_stand(&map, (DogCell){ -1, FLOOR_ROW - 1 }) && !dog_can_stand(&map, (DogCell){ 10, -1 }) && !dog_can_stand(&map, (DogCell){ 10, map.rows }));
    DogCell cell = { 40, 2 };
    CHECK(dog_floor_below(&map, &cell) && cell.col == 40 && cell.row == 7);
    set_column(&map, 50, 0, map.rows - 1, TILE_EMPTY);
    cell = (DogCell){ 50, 3 };
    CHECK(!dog_floor_below(&map, &cell) && cell.row == 3);                            /* a pit */
    tilemap_free(&map);
}

static void test_a_leap_is_an_arc_that_ends_where_it_should(void)
{
    const Vec2 a = { 100.0f, 192.0f }, b = { 180.0f, 128.0f };
    const float seconds = dog_leap_time(a, b, 6.0f);
    CHECK_NEAR(dog_leap_at(a, b, 6.0f, 0.0f).y, a.y, 0.01);
    CHECK_NEAR(dog_leap_at(a, b, 6.0f, seconds).y, b.y, 0.05);
    CHECK_NEAR(dog_leap_at(a, b, 6.0f, seconds).x, b.x, 0.01);
    float top = a.y;
    for (float t = 0.0f; t < seconds; t += TICK_DT) {
        top = fminf(top, dog_leap_at(a, b, 6.0f, t).y);
    }
    CHECK_NEAR(top, b.y - 6.0f, 0.5);
}

static void test_the_quickest_way_walks_climbs_and_leaps(void)
{
    TileMap map;
    open_floor(&map);
    const DogCell from = { 20, FLOOR_ROW - 1 };
    DogPath path;
    /* Along the floor. */
    CHECK(dog_path_find(&map, from, NULL, 0, (DogCell){ 26, FLOOR_ROW - 1 }, &path) == -1);
    CHECK(path.arrives && path.length == 6 && path.count == 6 && path.steps[5].to.col == 26 && path.steps[0].move == DOG_WALK);
    /* Of two coins the one he can be at first; one he cannot reach in time is none. */
    const DogGoal goals[2] = { { { 60, FLOOR_ROW - 1 }, 12.0f }, { { 15, FLOOR_ROW - 1 }, 12.0f } };
    CHECK(dog_path_find(&map, from, goals, 2, from, &path) == 1 && path.length == 5);
    const DogGoal late = { { 60, FLOOR_ROW - 1 }, 0.5f };
    CHECK(dog_path_find(&map, from, &late, 1, from, &path) == -1 && path.arrives && path.length == 0);
    /* A way longer than what is kept. */
    CHECK(dog_path_find(&map, from, goals, 1, from, &path) == 0 && path.length == 40 && path.count == DOG_PATH_STEPS);
    /* Over a pit, up a ladder, over a wall. */
    for (int col = 30; col < 38; col++) {
        set_column(&map, col, FLOOR_ROW, map.rows - 1, TILE_EMPTY);
    }
    CHECK(dog_path_find(&map, from, NULL, 0, (DogCell){ 40, FLOOR_ROW - 1 }, &path) == -1 && path.arrives);
    int leaps = 0;
    for (int i = 0; i < path.count; i++) {
        leaps += path.steps[i].move == DOG_LEAP ? 1 : 0;
    }
    CHECK(leaps == 1);
    for (int row = 0; row <= 1; row++) {
        for (int col = 0; col < COLS; col++) {
            tilemap_set(&map, col, row + 1, col == 50 ? TILE_LADDER : TILE_BRICK);        /* a roof he can only go up through by the ladder */
        }
    }
    set_column(&map, 50, 1, FLOOR_ROW - 1, TILE_LADDER);
    CHECK(dog_path_find(&map, (DogCell){ 48, FLOOR_ROW - 1 }, NULL, 0, (DogCell){ 50, 0 }, &path) == -1 && path.arrives);
    CHECK(path.steps[path.length - 1].move == DOG_CLIMB);
    /* A wall to the roof: no way, and then as near as he can get. */
    set_column(&map, 60, 0, FLOOR_ROW - 1, TILE_BRICK);
    CHECK(dog_path_find(&map, (DogCell){ 55, FLOOR_ROW - 1 }, NULL, 0, (DogCell){ 65, FLOOR_ROW - 1 }, &path) == -1);
    CHECK(!path.arrives && path.steps[path.count - 1].to.col == 59);
    tilemap_free(&map);
}

/* ---- By himself --------------------------------------------------------------- */

static void test_he_keeps_beside_bernie_and_never_behind_him_for_long(void)
{
    Game *game = flat(30);
    CHECK(game->barney.present && game->barney.met && game->barney.motion == BARNEY_GROUND);
    CHECK(gap_to_him(game) <= BARNEY_FOLLOW_STOP_PX && game->barney.feet.y == FLOOR_Y);
    ticks(BUTTON_RIGHT, 4 * SECOND);
    CHECK(gap_to_him(game) < BARNEY_FOLLOW_START_PX + 40.0f && game->barney.facing == FACING_RIGHT);
    ticks(0u, 2 * SECOND);
    CHECK(gap_to_him(game) >= BARNEY_CLEAR_PX / 2.0f && gap_to_him(game) <= BARNEY_FOLLOW_START_PX);
    game->barney.feet.x = game_player_center_x(game);                                 /* right behind him: he steps out */
    ticks(0u, SECOND);
    CHECK(gap_to_him(game) >= BARNEY_CLEAR_PX);
    CHECK(rig.events[BARNEY_EVENT_REJOIN] == 0);
    /* Far off, he gallops; near, he trots. */
    game->barney.feet.x = X_OF(4);
    float fastest = 0.0f;
    for (int i = 0; i < 6 * SECOND; i++) {
        tick(0u);
        fastest = fmaxf(fastest, game->barney.speed);
    }
    CHECK_NEAR(fastest, BARNEY_RUN_SPEED, 0.1);
    CHECK(gap_to_him(game) <= BARNEY_FOLLOW_START_PX && game->barney.speed == 0.0f);
    game->player.body.pos.x += 60.0f;
    fastest = 0.0f;
    for (int i = 0; i < SECOND; i++) {
        tick(0u);
        fastest = fmaxf(fastest, game->barney.speed);
    }
    CHECK(fastest > 0.0f && fastest <= BARNEY_TROT_SPEED + 0.1f);
    game_free(game);
}

static void test_he_stands_at_bernies_other_side_when_there_is_no_floor_at_his_own(void)
{
    Game *game = flat(30);
    set_column(&game->map, 28, FLOOR_ROW, game->map.rows - 1, TILE_EMPTY);
    set_column(&game->map, 29, FLOOR_ROW, game->map.rows - 1, TILE_EMPTY);
    game->barney.feet.x = X_OF(20);
    ticks(0u, 3 * SECOND);
    CHECK(game->barney.feet.x > game_player_center_x(game));
    /* With a pit on both sides he comes to where Bernie is. */
    for (int col = 31; col < 34; col++) {
        set_column(&game->map, col, FLOOR_ROW, game->map.rows - 1, TILE_EMPTY);
    }
    game->barney.feet = (Vec2){ X_OF(20), FLOOR_Y };
    game->barney.motion = BARNEY_GROUND;
    ticks(0u, 3 * SECOND);
    CHECK_NEAR(game->barney.feet.x, X_OF(30), 0.1);
    game_free(game);
}

static void test_he_goes_after_a_coin_however_far_and_the_money_is_bernies(void)
{
    Game *game = flat(20);
    (void)lay_coin(game, 0, 120, FLOOR_ROW - 1, 1.0f);                                /* 1600 px away: three screens */
    for (int col = 50; col < 60; col++) {
        set_column(&game->map, col, FLOOR_ROW, game->map.rows - 1, TILE_EMPTY);        /* ...over a pit no jump of Bernie's crosses */
    }
    tick(0u);
    ticks(0u, (int)(BARNEY_THINK_TIME * (float)SECOND) + 2);
    CHECK(game->barney.chasing && game->barney.yip_time > 0.0f && rig.heard[SOUND_BARNEY_YIP] == 1);
    CHECK(barney_frame_of(game, 0.0f) == BARNEY_BARK_1);
    bool off_screen = false;
    for (int i = 0; i < 11 * SECOND && game->money == 0; i++) {
        tick(0u);
        off_screen = off_screen || game->barney.feet.x > game->camera.x + (float)VIEW_W;
    }
    CHECK(off_screen && game->money == COIN_VALUE && rig.events[BARNEY_EVENT_LEAP] >= 1);
    for (int i = 0; i < 12 * SECOND; i++) {                                           /* and back to him, over the pit again */
        tick(0u);
    }
    CHECK(gap_to_him(game) <= BARNEY_FOLLOW_START_PX && rig.events[BARNEY_EVENT_REJOIN] == 0);
    CHECK(rig.events[BARNEY_EVENT_LEAP] == rig.events[BARNEY_EVENT_LAND]);
    game_free(game);
}

static void test_a_coin_up_a_ladder_on_an_edge_in_the_air_or_down_a_pit(void)
{
    Game *game = flat(20);
    for (int col = 30; col < 44; col++) {
        tilemap_set(&game->map, col, 3, TILE_BRICK);
        tilemap_set(&game->map, col, 4, TILE_BRICK);
    }
    set_column(&game->map, 36, 3, FLOOR_ROW - 1, TILE_LADDER);
    set_column(&game->map, 29, 0, 4, TILE_BRICK);                                    /* walls at both ends: the ladder is the way up */
    set_column(&game->map, 44, 0, 4, TILE_BRICK);
    (void)lay_coin(game, 0, 40, 2, 1.0f);
    bool climbed = false;
    for (int i = 0; i < 8 * SECOND && game->money == 0; i++) {
        tick(0u);
        climbed = climbed || game->barney.motion == BARNEY_CLIMB;
        if (game->barney.motion == BARNEY_CLIMB) {
            const BarneyFrame frame = barney_frame_of(game, 0.0f);
            CHECK(frame >= BARNEY_TROT_0 && frame <= BARNEY_TROT_3);
        }
    }
    CHECK(climbed && game->money == COIN_VALUE);
    game_free(game);
    /* A coin whose middle is over an edge; one in the air, with the floor far under it; one over a pit, which is nothing to go after. */
    game = flat(20);
    set_column(&game->map, 40, FLOOR_ROW, game->map.rows - 1, TILE_EMPTY);
    Coin *coin = lay_coin(game, 0, 39, FLOOR_ROW - 1, 1.0f);
    coin->body.pos.x = (float)(40 * TILE_SIZE) - 4.0f;
    coin->resting = true;
    ticks(0u, 3 * SECOND);
    CHECK(game->money == COIN_VALUE);
    (void)lay_coin(game, 1, 60, 2, 1.0f);
    ticks(0u, 5 * SECOND);
    CHECK(game->money == 2 * COIN_VALUE);
    ticks(0u, 5 * SECOND);
    coin = lay_coin(game, 2, 40, 5, 1.0f);
    ticks(0u, 2);
    CHECK(!game->barney.chasing);
    game_free(game);
}

static void test_he_looks_again_when_a_wall_comes_up_and_falls_when_the_floor_goes(void)
{
    Game *game = flat(20);
    game->player.body.pos.x = X_OF(60);
    ticks(0u, SECOND);
    CHECK(game->barney.step < game->barney.path.count);
    const int ahead = (int)(game->barney.feet.x / (float)TILE_SIZE) + 1;
    set_column(&game->map, ahead, FLOOR_ROW - 2, FLOOR_ROW - 1, TILE_BRICK);          /* right before his nose */
    ticks(0u, 4 * SECOND);
    CHECK(gap_to_him(game) <= BARNEY_FOLLOW_START_PX && rig.events[BARNEY_EVENT_LEAP] >= 1);
    /* The floor goes from under him, with another below. */
    game_free(game);
    game = flat(20);
    for (int col = 0; col < COLS; col++) {
        tilemap_set(&game->map, col, 6, TILE_BRICK);
    }
    game->player.body.pos.y = 6.0f * (float)TILE_SIZE - game->player.body.size.y;
    game->barney.feet.y = 6.0f * (float)TILE_SIZE;
    ticks(0u, 20);
    const int col = (int)(game->barney.feet.x / (float)TILE_SIZE);
    tilemap_set(&game->map, col, 6, TILE_EMPTY);
    ticks(0u, 6);
    CHECK(game->barney.motion == BARNEY_DROP && barney_frame_of(game, 0.0f) == BARNEY_FALL);
    memset(rig.events, 0, sizeof rig.events);
    ticks(0u, 60);
    CHECK(rig.events[BARNEY_EVENT_LAND] >= 1);
    game_free(game);
}

static void test_lost_he_runs_in_from_the_edge_of_the_screen_or_hops_in_beside_bernie(void)
{
    /* Walled off, off the screen: he runs in. */
    Game *game = flat(20);
    game_place_player(game, (Vec2){ X_OF(100), FLOOR_Y }, FACING_RIGHT);
    game->barney.feet = (Vec2){ X_OF(20), FLOOR_Y };
    set_column(&game->map, 60, 0, FLOOR_ROW - 1, TILE_BRICK);
    bool at_edge = false;
    for (int i = 0; i < 8 * SECOND; i++) {
        const float was = game->barney.feet.x;
        tick(0u);
        at_edge = at_edge || (game->barney.feet.x - was > 60.0f && game->barney.feet.x < game->camera.x);
    }
    CHECK(at_edge && rig.events[BARNEY_EVENT_REJOIN] == 0 && gap_to_him(game) <= BARNEY_FOLLOW_START_PX);
    /* From the other side. */
    game->barney.feet.x = X_OF(150);
    set_column(&game->map, 130, 0, FLOOR_ROW - 1, TILE_BRICK);
    ticks(0u, 2 * SECOND);
    CHECK(game->barney.feet.x < X_OF(130));
    ticks(0u, 3 * SECOND);
    /* Walled off in sight: a hop, with his paws heard and a puff. */
    set_column(&game->map, 105, 0, FLOOR_ROW - 1, TILE_BRICK);
    game->barney.feet.x = X_OF(108);
    ticks(0u, 3 * SECOND);
    CHECK(rig.events[BARNEY_EVENT_REJOIN] == 1 && rig.heard[SOUND_BARNEY_HOP] == 1 && gap_to_him(game) <= BARNEY_FOLLOW_STOP_PX);
    /* Fallen out of the world: the same. */
    for (int col = 95; col < 98; col++) {
        set_column(&game->map, col, FLOOR_ROW, game->map.rows - 1, TILE_EMPTY);
    }
    game->barney.feet.x = X_OF(96);
    game->barney.motion = BARNEY_GROUND;
    ticks(0u, 3 * SECOND);
    CHECK(gap_to_him(game) <= BARNEY_FOLLOW_START_PX && game->barney.feet.y == FLOOR_Y);
    /* A gate comes down on him. */
    const int hops = rig.events[BARNEY_EVENT_REJOIN];
    const int col = (int)(game->barney.feet.x / (float)TILE_SIZE);
    set_column(&game->map, col, FLOOR_ROW - 2, FLOOR_ROW - 1, TILE_GATE);
    ticks(0u, 5);
    CHECK(rig.events[BARNEY_EVENT_REJOIN] == hops + 1 && (int)(game->barney.feet.x / (float)TILE_SIZE) != col);
    game_free(game);
}

static void test_with_no_floor_about_bernie_he_waits_for_one_and_set_down_there_he_falls(void)
{
    Game *game = flat(100);
    Barney *barney = &game->barney;
    const CoinPool none = { 0 };
    BarneySenses senses = { .leader_feet = { X_OF(100), 60.0f }, .leader_facing = -1, .leader_grounded = true, .coins = &none };
    barney->lost_time = BARNEY_LOST_TIME;
    const Vec2 was = barney->feet;
    barney_update(barney, &game->map, &senses);
    CHECK(barney->feet.x == was.x && (barney->events & BARNEY_EVENT_REJOIN) == 0);
    barney_place(barney, &game->map, &senses);
    CHECK(barney->motion == BARNEY_DROP && barney->feet.y == 60.0f);
    for (int i = 0; i < SECOND; i++) {
        barney_update(barney, &game->map, &senses);
    }
    CHECK(barney->feet.y == FLOOR_Y && barney->motion == BARNEY_GROUND);
    senses.leader_feet.y = FLOOR_Y;                                                   /* facing left, he is set down at his right */
    barney_place(barney, &game->map, &senses);
    CHECK(barney->feet.x > X_OF(100) && barney->facing == FACING_LEFT);
    game_free(game);
}

/* ---- Found -------------------------------------------------------------------- */

static const Stage *stage_of(const char *key)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, key));
}

static Game *fort(const Carry *carry, uint32_t seed)
{
    memset(&rig, 0, sizeof rig);
    CHECK(game_init_stage(&rig.game, VIEW_W, stage_of("snow-fort"), seed));
    sfx_init(&rig.sfx, 1u);
    fx_init(&rig.fx, VIEW_W, 3u);
    if (carry != NULL) {
        carry_apply(&rig.game, carry);
    }
    return &rig.game;
}

static int marked(const Game *game)
{
    int count = 0;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        count += game->villagers.items[i].barney ? 1 : 0;
    }
    return count;
}

static void test_one_of_the_five_cells_is_his_until_he_is_found(void)
{
    int clear = 0;
    for (uint32_t seed = 1; seed <= 30; seed++) {
        Game *game = fort(&(Carry){ 0 }, seed);
        const Villager *his = &game->villagers.items[game->fort.barney_cell];
        CHECK(villagers_count(&game->villagers) == FORT_PUPS && marked(game) == 1 && his->active && his->barney);
        CHECK(villager_rect(his).w == BARNEY_CELL_WIDTH);
        bool lamp = false;
        for (int i = 0; i < game->fort.props.count; i++) {
            const FortProp *prop = &game->fort.props.items[i];
            lamp = lamp || (prop->kind == FORT_PROP_TORCH && fabsf(prop->x - his->feet.x) < BARNEY_CELL_CLEAR_PX);
        }
        clear += lamp ? 0 : 1;
        game_free(game);
    }
    CHECK(clear >= 20);                                         /* most forts have such a cell; the rest take the middle one */
    Game *game = fort(&(Carry){ .barney = true }, 3u);           /* found: five pups, and he is with Bernie */
    CHECK(marked(game) == 0 && game->barney.present && villagers_count(&game->villagers) == FORT_PUPS);
    game_free(game);
    game = fort(NULL, 3u);                                      /* only built: five pups and no one */
    CHECK(marked(game) == 0 && !game->barney.present);
    game_free(game);
}

/* A flat floor in the fort with his cell beside Bernie. */
static Game *before_his_cell(void)
{
    Game *game = fort(&(Carry){ 0 }, 21u);
    for (int col = 0; col < game->map.cols; col++) {
        set_column(&game->map, col, 0, FLOOR_ROW - 1, TILE_EMPTY);
        set_column(&game->map, col, FLOOR_ROW, game->map.rows - 1, TILE_GROUND);
    }
    snowlings_clear(&game->fort.snowlings);
    kite_scouts_clear(&game->fort.kites);
    ice_knights_clear(&game->fort.knights);
    icicles_clear(&game->fort.icicles);
    catapults_clear(&game->fort.catapults);
    portcullises_clear(&game->fort.gates);
    spikes_clear(&game->spikes);
    Villager *his = &game->villagers.items[game->fort.barney_cell];
    his->feet = (Vec2){ X_OF(60), FLOOR_Y };
    game_place_player(game, (Vec2){ X_OF(60) - 26.0f, FLOOR_Y }, FACING_RIGHT);
    ticks(0u, 5);
    return game;
}

static void test_bernie_breaks_his_cell_they_talk_and_he_is_his_for_good(void)
{
    Game *game = before_his_cell();
    const Villager *his = &game->villagers.items[game->fort.barney_cell];
    tick(BUTTON_PUNCH);
    for (int i = 0; i < 3 * SECOND && !game->barney.present; i++) {
        tick(0u);
    }
    CHECK(his->state == VILLAGER_FREE && game->barney.present && !game->barney.met && game->barney.feet.x == his->feet.x);
    CHECK(rig.heard[SOUND_BARNEY_BARK] == 1 && rig.heard[SOUND_PUP_BARK] == 0);
    CHECK(!carry_of(game).barney);
    tick(0u);
    CHECK(game->barney.facing == FACING_LEFT && !game_meeting_talking(game));          /* he looks at Bernie, and waits */
    /* In the air there is no talk yet; then the two lines, word for word. */
    game->player.body.pos.y -= 60.0f;
    game->player.on_ground = false;
    game->barney.free_time = BARNEY_MEET_TIME;
    tick(0u);
    CHECK(!game_meeting_talking(game));
    for (int i = 0; i < 2 * SECOND && !game_meeting_talking(game); i++) {
        tick(0u);
    }
    CHECK(game_meeting_talking(game) && dialog_speaker(&game->dialog) == DIALOG_BERNIE && game->money == 0);
    int count = 0;
    const DialogLine *script = game_barney_script(&count);
    CHECK(count == 2 && strcmp(script[0].text, "Barney! I can't believe I've found you! Come here, boy!") == 0 && strcmp(script[0].name, "BERNIE") == 0);
    CHECK(strcmp(script[1].text, "Woof, woof!") == 0 && strcmp(script[1].name, "BARNEY") == 0 && script[1].speaker == DIALOG_BARNEY);
    for (int i = 0; i < count; i++) {
        CHECK(font_can_write(script[i].name) && font_can_write(script[i].text));
    }
    CHECK(!carry_of(game).barney);                                                    /* cut short is not found */
    for (int i = 0; i < 400 && game->dialog.page == 0; i++) {
        tick(i % 6 == 0 ? BUTTON_PUNCH : 0u);
    }
    CHECK(rig.heard[SOUND_BARNEY_BARK] == 2);                                          /* his line is barked */
    CHECK(barney_frame_of(game, 0.0f) == BARNEY_BARK_0 && barney_frame_of(game, 0.2f) == BARNEY_BARK_1);
    ticks(0u, 40);
    for (int i = 0; i < 400 && game_meeting_talking(game); i++) {
        tick(i % 6 == 0 ? BUTTON_PUNCH : 0u);
    }
    CHECK(!game_meeting_talking(game) && game->barney.met && carry_of(game).barney);
    ticks(BUTTON_RIGHT, 4 * SECOND);
    CHECK(gap_to_him(game) < 120.0f && !game_meeting_talking(game));
    /* His cell counts with the others: with all five open the coins rain. */
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        (void)villagers_swirl(&game->villagers, villager_rect(&game->villagers.items[i]));
    }
    ticks(0u, 2);
    CHECK(game->villagers.rewarded);
    ticks(0u, (int)(VILLAGER_CHEER_GAP * (float)SECOND) + 60);
    CHECK((his->events & VILLAGER_EVENT_CHEER) == 0 && his->state == VILLAGER_FREE);
    game_free(game);
}

/* ---- After -------------------------------------------------------------------- */

static void test_he_comes_along_to_the_rooms_and_the_other_stages(void)
{
    Game *game = fort(&(Carry){ .barney = true }, 5u);
    const Stage *next = stage_of("frozen-forest");
    CHECK(game_enter_stage(game, next, 8u) && game->barney.present && game->barney.met);
    CHECK(gap_to_him(game) <= BARNEY_SIDE_PX + (float)TILE_SIZE);
    CHECK(game_enter_room(game, HOUSE_LIVING_ROOM, (Vec2){ X_OF(8), 0.0f }, FACING_LEFT) && game->barney.present);
    CHECK(gap_to_him(game) <= BARNEY_SIDE_PX + (float)TILE_SIZE);
    game_free(game);
    memset(&rig, 0, sizeof rig);
    CHECK(game_init_stage(&rig.game, VIEW_W, stage_of("catacombs"), 5u));
    carry_apply(&rig.game, &(Carry){ .claire = true, .barney = true });
    CHECK(rig.game.barney.motion == BARNEY_DROP && rig.game.barney.feet.y < 0.0f);      /* down through the hole with them */
    finale_part_apply(&rig.game, "secret-chamber");
    CHECK(gap_to_him(&rig.game) <= BARNEY_SIDE_PX + (float)TILE_SIZE);
    game_free(&rig.game);
}

static void test_he_rides_home_in_the_sleigh(void)
{
    memset(&rig, 0, sizeof rig);
    Game *game = &rig.game;
    CHECK(game_init_stage(game, VIEW_W, stage_of("cold-cemetery"), 5u));
    sfx_init(&rig.sfx, 1u);
    fx_init(&rig.fx, VIEW_W, 3u);
    finale_part_apply(game, "witch-showdown");
    game_bring_barney(game);
    game_barney_board(game, 0.0f);
    CHECK(game->barney.motion != BARNEY_SEAT);                                         /* not his turn yet */
    ticks(0u, 5);
    game->finale.camera_floor = game->camera.x;
    game->finale.locked = true;
    finale_go(&game->finale, FIN_DEPART);
    bool hopped = false;
    for (int i = 0; i < 60 * SECOND && game->finale.phase < FIN_AWAY; i++) {
        tick(i % 30 == 0 ? BUTTON_CONFIRM : 0u);
        if (game->finale.phase == FIN_PRAISE) {
            CHECK(game->barney.feet.x < game->finale.sleigh.x);
        }
        hopped = hopped || (game->barney.motion == BARNEY_SEAT && barney_frame_of(game, 0.0f) == BARNEY_JUMP);
    }
    ticks(0u, 3);
    CHECK(hopped && game->barney.motion == BARNEY_SEAT);
    CHECK_NEAR(game->barney.feet.x, game->finale.sleigh.x + SLEIGH_BARNEY_X, 0.01);
    CHECK_NEAR(game->barney.feet.y, game->finale.sleigh.y - SLEIGH_FLOOR_UP - SLEIGH_BARNEY_UP, 0.01);
    CHECK(barney_frame_of(game, 0.2f) == BARNEY_SIT_1);
    game_free(game);
}

static void test_his_pictures(void)
{
    Game *game = flat(30);
    Barney *barney = &game->barney;
    barney->speed = 0.0f;
    barney->idle = 0.0f;
    CHECK(barney_frame_of(game, 0.05f) == BARNEY_BLINK);
    bool seen[3] = { false, false, false };
    for (float t = 0.2f; t < 1.4f; t += 0.02f) {
        const BarneyFrame frame = barney_frame_of(game, t);
        CHECK(frame <= BARNEY_STAND_2);
        seen[(int)frame] = true;
    }
    CHECK(seen[0] && seen[1] && seen[2]);                                             /* his tail wags */
    barney->idle = BARNEY_SIT_TIME;
    CHECK(barney_frame_of(game, 0.05f) == BARNEY_SIT_BLINK && barney_frame_of(game, 0.4f) == BARNEY_SIT_0 && barney_frame_of(game, 0.3f) == BARNEY_SIT_1);
    barney->speed = BARNEY_TROT_SPEED;
    barney->ran = 0.0f;
    CHECK(barney_frame_of(game, 0.0f) == BARNEY_TROT_0);
    barney->ran = 8.0f;
    CHECK(barney_frame_of(game, 0.0f) == BARNEY_TROT_1);
    barney->speed = BARNEY_RUN_SPEED;
    barney->ran = 45.0f;
    CHECK(barney_frame_of(game, 0.0f) == BARNEY_RUN_3);
    barney->motion = BARNEY_LEAP;
    barney->vel_y = -10.0f;
    CHECK(barney_frame_of(game, 0.0f) == BARNEY_JUMP);
    game_free(game);
}

static int particles(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active ? 1 : 0;
    }
    return count;
}

static void test_his_dust(void)
{
    Game *game = flat(30);
    memset(rig.fx.particles, 0, sizeof rig.fx.particles);
    fx_update(&rig.fx, game);
    const int before = particles(&rig.fx);
    game->barney.events = BARNEY_EVENT_LEAP;
    fx_update(&rig.fx, game);
    const int leapt = particles(&rig.fx);
    CHECK(leapt > before);
    game->player.snowless = true;                                                     /* on bare planks: dust */
    game->barney.events = BARNEY_EVENT_LAND | BARNEY_EVENT_REJOIN;
    fx_update(&rig.fx, game);
    CHECK(particles(&rig.fx) > leapt + 4);
    game_free(game);
}

void test_barney(void)
{
    test_where_a_dog_can_stand();
    test_a_leap_is_an_arc_that_ends_where_it_should();
    test_the_quickest_way_walks_climbs_and_leaps();
    test_he_keeps_beside_bernie_and_never_behind_him_for_long();
    test_he_stands_at_bernies_other_side_when_there_is_no_floor_at_his_own();
    test_he_goes_after_a_coin_however_far_and_the_money_is_bernies();
    test_a_coin_up_a_ladder_on_an_edge_in_the_air_or_down_a_pit();
    test_he_looks_again_when_a_wall_comes_up_and_falls_when_the_floor_goes();
    test_lost_he_runs_in_from_the_edge_of_the_screen_or_hops_in_beside_bernie();
    test_with_no_floor_about_bernie_he_waits_for_one_and_set_down_there_he_falls();
    test_one_of_the_five_cells_is_his_until_he_is_found();
    test_bernie_breaks_his_cell_they_talk_and_he_is_his_for_good();
    test_he_comes_along_to_the_rooms_and_the_other_stages();
    test_he_rides_home_in_the_sleigh();
    test_his_pictures();
    test_his_dust();
}
