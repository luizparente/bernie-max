/*
 * test_room_staircase.c - The Staircase: what is in it, that what he stands on is where it is painted, and that a player who
 *   only runs and jumps can cross it (see test_livingroom.c for the living room's, the model).
 */
#include <math.h>

#include "core/config.h"
#include "core/input.h"
#include "test.h"
#include "world/game.h"
#include "world/room_staircase.h"
#include "world/tilemap.h"

#define ROOM_W (ROOM_STAIRCASE_COLS * TILE_SIZE)
#define FLOOR_ROW 12

static const RoomPiece *find_piece(int kind, int variant)
{
    int count;
    const RoomPiece *pieces = house_room_pieces(HOUSE_STAIRCASE, &count);
    for (int i = 0; i < count; i++) {
        if (pieces[i].kind == kind && pieces[i].variant == variant) {
            return &pieces[i];
        }
    }
    return NULL;
}

/* True when every cell of the box (in tiles) is solid / is not. */
static bool solid_box(const TileMap *map, int col, int row, int cols, int rows, bool solid)
{
    for (int r = row; r < row + rows; r++) {
        for (int c = col; c < col + cols; c++) {
            if (tilemap_is_solid(map, c, r) != solid) {
                return false;
            }
        }
    }
    return true;
}

static void test_the_hall_is_narrow_but_fills_the_narrowest_screen_and_has_a_floor(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_find("staircase", &(HouseRoom){ HOUSE_LIVING_ROOM }));
    CHECK(house_room_load(HOUSE_STAIRCASE, &map, &spawn));
    CHECK(map.cols == ROOM_STAIRCASE_COLS && map.rows == SCREEN_H / TILE_SIZE);
    CHECK(map.cols * TILE_SIZE >= MIN_SCREEN_W && map.cols * TILE_SIZE < MAX_SCREEN_W);     /* it ends where its walls do */
    for (int col = 0; col < map.cols; col++) {
        CHECK(solid_box(&map, col, FLOOR_ROW, 1, 2, true));
        CHECK(solid_box(&map, col, 0, 1, 4, false));                    /* nothing hangs from the ceiling, nor stands as high as the gallery */
    }
    const RoomPiece *door = find_piece(STAIRCASE_DOOR, 0);
    CHECK(door != NULL);
    CHECK(spawn.x > (float)door->x && spawn.x < (float)(door->x + door->w));      /* he starts in front of the front door */
    CHECK(door->x >= 40 && door->x <= 50);                              /* the room ends a short way to the left of the door's sidelight */
    CHECK_NEAR(spawn.y, (float)(FLOOR_ROW * TILE_SIZE), 0.01f);
    tilemap_free(&map);
}

static void test_every_kind_of_piece_is_used_and_the_hall_is_tidy(void)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_STAIRCASE, &count);
    int seen[STAIRCASE_KIND_COUNT - ROOM_KIND_STAIRCASE] = { 0 };
    int doors[2] = { 0, 0 };
    int mats = 0;
    int banisters[2] = { 0, 0 };
    for (int i = 0; i < count; i++) {
        const RoomPiece *p = &pieces[i];
        const bool own = p->kind >= ROOM_KIND_STAIRCASE && p->kind < STAIRCASE_KIND_COUNT;
        CHECK(own || (p->kind >= 0 && p->kind < ROOM_PIECE_COUNT));
        if (own) {
            seen[p->kind - ROOM_KIND_STAIRCASE]++;
        }
        CHECK(p->variant >= 0 && p->variant <= 1);
        CHECK((p->front != 0) == (p->kind == STAIRCASE_BANISTER));      /* the banisters are in front of him, nothing else is */
        CHECK(p->dw == p->w && p->dh == p->h);                          /* nothing is shrunk: painted at the size it has */
        doors[p->kind == STAIRCASE_DOOR ? p->variant : 0] += p->kind == STAIRCASE_DOOR;
        mats += p->kind == STAIRCASE_MAT;
        banisters[p->kind == STAIRCASE_BANISTER ? p->variant : 0] += p->kind == STAIRCASE_BANISTER;
    }
    for (int kind = 0; kind < STAIRCASE_KIND_COUNT - ROOM_KIND_STAIRCASE; kind++) {
        CHECK(seen[kind] >= 1);
    }
    CHECK(doors[0] == 1 && doors[1] == 1);                              /* the front door and the big one */
    CHECK(mats == 1);                                                   /* one big mat, not two */
    CHECK(banisters[0] == 1 && banisters[1] == 1);                      /* up the flight, along the gallery */
    CHECK(pieces[0].kind == STAIRCASE_WALL && pieces[1].kind == STAIRCASE_FLOOR);
    CHECK(pieces[0].w == ROOM_W && pieces[1].w == ROOM_W);
    CHECK(find_piece(STAIRCASE_MAT, 0)->w > 92);                        /* bigger than the old big one */
}

static void test_the_doors_are_the_size_of_the_living_rooms(void)
{
    const RoomPiece *front = find_piece(STAIRCASE_DOOR, 0);
    const RoomPiece *big = find_piece(STAIRCASE_DOOR, 1);
    CHECK(front != NULL && big != NULL);
    CHECK(front->y + front->h == FLOOR_ROW * TILE_SIZE && big->y + big->h == FLOOR_ROW * TILE_SIZE);
    CHECK(front->h - 4 == 103 && big->h - 4 == 103);                    /* a door 103 px tall under 4 px of casing */
    CHECK(big->w == 83 && front->w == 4 + 22 + 3 + 75 + 3 + 22 + 4);    /* the front door has a sidelight on each side, one frame */
}

static void test_the_steps_are_one_way_tiles_a_tile_higher_each_and_end_level_with_the_gallery(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_STAIRCASE, &map, &spawn));
    const RoomPiece *stairs = find_piece(STAIRCASE_STAIRS, 0);
    CHECK(stairs != NULL);
    CHECK(stairs->x == STAIRCASE_FOOT_X && stairs->w == STAIRCASE_STEPS * STAIRCASE_STEP);
    CHECK(stairs->y + stairs->h == FLOOR_ROW * TILE_SIZE && stairs->y == STAIRCASE_TOP_Y);
    const int first = STAIRCASE_FOOT_X / TILE_SIZE;
    for (int step = 0; step < STAIRCASE_STEPS; step++) {
        const int top_row = FLOOR_ROW - (step + 1);                     /* one tile higher at every column */
        for (int row = 0; row < FLOOR_ROW; row++) {
            /* a one-way tile at the step's top and nothing else in the column: the floor under the stairs is free */
            CHECK(tilemap_get(&map, first + step, row) == (row == top_row ? TILE_SHELF : TILE_EMPTY));
        }
    }
    CHECK(STAIRCASE_TOP_Y == (FLOOR_ROW - STAIRCASE_STEPS) * TILE_SIZE);
    CHECK(tilemap_get(&map, first - 1, FLOOR_ROW - 1) == TILE_EMPTY);   /* the first step rises from the floor, one tile: nothing in front of it */
    tilemap_free(&map);
}

static void test_the_gallery_is_a_floor_one_tile_thick_with_the_hall_under_it(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_STAIRCASE, &map, &spawn));
    const RoomPiece *landing = find_piece(STAIRCASE_LANDING, 0);
    CHECK(landing != NULL);
    CHECK(landing->x == STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP && landing->y == STAIRCASE_TOP_Y);
    CHECK(landing->x + landing->w == ROOM_W);
    const int row = STAIRCASE_TOP_Y / TILE_SIZE;
    for (int col = landing->x / TILE_SIZE; col < ROOM_STAIRCASE_COLS; col++) {
        CHECK(tilemap_get(&map, col, row) == TILE_SHELF);               /* a one-way slab: not solid, he lands on it from above */
        CHECK(!tilemap_is_solid(&map, col, row));
    }
    CHECK(solid_box(&map, landing->x / TILE_SIZE, row, landing->w / TILE_SIZE, FLOOR_ROW - row, false));   /* he can walk under it, upright */

    const RoomPiece *big = find_piece(STAIRCASE_DOOR, 1);
    CHECK(big != NULL && big->x >= landing->x && big->x + big->w <= ROOM_W);
    CHECK(big->x - (STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP) == 25);       /* 25 px of wall between the stairs' end and the door */
    CHECK(ROOM_W - (big->x + big->w) >= 40 && ROOM_W - (big->x + big->w) <= 60);      /* and the room ends a short way past it */
    CHECK(big->y > landing->y + TILE_SIZE);                             /* the gallery is over the door, not in it */
    CHECK(solid_box(&map, big->x / TILE_SIZE, row + 1, big->w / TILE_SIZE + 1, FLOOR_ROW - row - 1, false));

    /* The exit is the far right end, the last two tiles, where the scene ends: reached on the floor or on the gallery. */
    CHECK(STAIRCASE_EXIT_X >= landing->x && STAIRCASE_EXIT_X + 2 * TILE_SIZE == ROOM_W);
    CHECK(tilemap_get(&map, STAIRCASE_EXIT_X / TILE_SIZE, row) == TILE_SHELF);

    /* The gallery's banister is in front of him, runs from the head of the stairs to the room's edge and off the scene. */
    const RoomPiece *rail = find_piece(STAIRCASE_BANISTER, 1);
    CHECK(rail != NULL && rail->front == 1);
    CHECK(rail->x <= STAIRCASE_TOP_X + TILE_SIZE && rail->x + rail->w == ROOM_W);
    tilemap_free(&map);
}

/* The dresser is decor: painted behind him, not solid. The gate and the stairs' foot are in the open. */
static void test_the_dresser_is_decor_he_can_walk_past_and_not_climb(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_STAIRCASE, &map, &spawn));

    const RoomPiece *dresser = find_piece(STAIRCASE_DRESSER, 0);
    CHECK(dresser != NULL);
    CHECK(dresser->y + dresser->h == FLOOR_ROW * TILE_SIZE && dresser->h == 2 * TILE_SIZE);
    CHECK(solid_box(&map, dresser->x / TILE_SIZE, 0, (dresser->w + TILE_SIZE - 1) / TILE_SIZE + 1, FLOOR_ROW, false));   /* nothing of it is solid */

    /* The props stand on the dresser's top, not in it. */
    const RoomPiece *bag = find_piece(STAIRCASE_BAG, 0);
    const RoomPiece *plant = find_piece(STAIRCASE_PLANT, 0);
    CHECK(bag != NULL && plant != NULL);
    CHECK(bag->y + bag->h == dresser->y && plant->y + plant->h == dresser->y);
    CHECK(bag->x >= dresser->x && bag->x + bag->w <= plant->x && plant->x + plant->w <= dresser->x + dresser->w);

    /* The gate stands between the dresser and the stairs on the floor, in the open. */
    const RoomPiece *gate = find_piece(STAIRCASE_GATE, 0);
    CHECK(gate != NULL);
    CHECK(gate->x >= dresser->x + dresser->w && gate->x + gate->w <= STAIRCASE_FOOT_X);
    CHECK(solid_box(&map, gate->x / TILE_SIZE, 10, (gate->w + TILE_SIZE - 1) / TILE_SIZE, 2, false));
    tilemap_free(&map);

    /* He walks straight through the dresser's place, and dropped on its top he falls to the floor. */
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));
    game.player.body.pos.x = (float)(dresser->x - 40);
    Input input = { 0, 0, 0 };
    const float goal = (float)(dresser->x + dresser->w + 4);
    for (int i = 0; i < 4 * TICKS_PER_SECOND && game.player.body.pos.x < goal; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
        CHECK(game.player.on_ground);                                   /* never up on it */
    }
    CHECK(game.player.body.pos.x >= goal);
    game.player.body.pos.x = (float)(dresser->x + dresser->w / 2);
    game.player.body.pos.y = (float)dresser->y - game.player.body.size.y - 30.0f;
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    for (int i = 0; i < TICKS_PER_SECOND; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, (float)(FLOOR_ROW * TILE_SIZE), 0.5f);
    game_free(&game);
}

/* Nothing is solid above the floor (the steps and the gallery are one-way), and every one-way tile is the top row of a painted step or of the gallery. */
static void test_nothing_is_solid_that_is_not_painted(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_STAIRCASE, &map, &spawn));
    static const int k_kinds[] = { STAIRCASE_STAIRS, STAIRCASE_LANDING };
    int shelves = 0;
    for (int row = 0; row < FLOOR_ROW; row++) {
        for (int col = 0; col < map.cols; col++) {
            CHECK(!tilemap_is_solid(&map, col, row));
            if (tilemap_get(&map, col, row) != TILE_SHELF) {
                continue;
            }
            shelves++;
            bool painted = false;
            for (int k = 0; k < 2; k++) {
                const RoomPiece *p = find_piece(k_kinds[k], 0);
                painted = painted || (p != NULL && col * TILE_SIZE >= p->x && (col + 1) * TILE_SIZE <= p->x + p->w &&
                                      row * TILE_SIZE >= p->y && (row + 1) * TILE_SIZE <= p->y + p->h);
            }
            CHECK(painted);
        }
    }
    CHECK(shelves == STAIRCASE_STEPS + (ROOM_STAIRCASE_COLS - STAIRCASE_FOOT_X / TILE_SIZE - STAIRCASE_STEPS));    /* a tile a step, a tile a column of the gallery */
    tilemap_free(&map);
}

/* The player that climbs: runs right and jumps whenever a one-way tile one to three tiles higher than his feet is just ahead of him. */
static uint32_t bot_buttons(const Game *game)
{
    const Player *player = &game->player;
    uint32_t buttons = BUTTON_RIGHT;
    if (!player->on_ground) {
        return player->body.vel.y < 0.0f ? buttons | BUTTON_JUMP : buttons;
    }
    const float right = player->body.pos.x + player->body.size.x;
    const float feet = player->body.pos.y + player->body.size.y;
    const int feet_row = (int)floorf((feet + 0.5f) / (float)TILE_SIZE);
    const int ahead = (int)floorf((right + 10.0f) / (float)TILE_SIZE);
    bool step_ahead = false;
    for (int up = 1; up <= 3; up++) {
        step_ahead = step_ahead || tilemap_get(&game->map, ahead, feet_row - up) == TILE_SHELF;
    }
    return step_ahead ? buttons | BUTTON_JUMP : buttons;
}

static void test_a_player_who_only_runs_and_jumps_gets_from_the_front_door_to_the_way_up(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));

    Input input = { 0, 0, 0 };
    int ticks = 0;
    bool climbed = false;                                               /* was he on the steps, on the way */
    while (ticks < 40 * TICKS_PER_SECOND && game.player.body.pos.x < (float)STAIRCASE_EXIT_X) {
        input_update(&input, bot_buttons(&game));
        game_update(&game, &input);
        const float feet = game.player.body.pos.y + game.player.body.size.y;
        climbed = climbed || (game.player.on_ground && feet <= (float)(FLOOR_ROW * TILE_SIZE - 4 * TILE_SIZE) &&
                              game.player.body.pos.x < (float)STAIRCASE_TOP_X);
        ticks++;
    }
    const float feet = game.player.body.pos.y + game.player.body.size.y;
    CHECK(game.player.body.pos.x >= (float)STAIRCASE_EXIT_X);           /* he reached the gallery's far end... */
    CHECK_NEAR(feet, (float)STAIRCASE_TOP_Y, 0.5f);                     /* ...up on the gallery, not under it */
    CHECK(climbed);                                                     /* by way of the steps */
    CHECK(game.deaths == 0);
    CHECK(ticks < 30 * TICKS_PER_SECOND);
    game_free(&game);
}

/* One who only walks gets to the far end on the floor, past the stairs and under the gallery, and never goes up. */
static void test_a_player_who_only_walks_reaches_the_far_end_on_the_floor(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));
    Input input = { 0, 0, 0 };
    int ticks = 0;
    while (ticks < 20 * TICKS_PER_SECOND && game.player.body.pos.x < (float)STAIRCASE_EXIT_X) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
        CHECK(game.player.on_ground);
        CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, (float)(FLOOR_ROW * TILE_SIZE), 0.5f);
        ticks++;
    }
    CHECK(game.player.body.pos.x >= (float)STAIRCASE_EXIT_X);
    CHECK(game.deaths == 0);
    game_free(&game);
}

/* A jump from x (running right from the left, or standing), the jump held: where he lands (his x and his feet). */
typedef struct Landing {
    float x;
    float feet;
} Landing;

static Landing jump_from(float x, bool running)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));
    game.player.body.pos.x = running ? 60.0f : x;
    game.player.body.pos.y = (float)(FLOOR_ROW * TILE_SIZE) - game.player.body.size.y;
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    Input input = { 0, 0, 0 };
    const uint32_t move = running ? BUTTON_RIGHT : 0;
    for (int i = 0; i < 600 && (running ? game.player.body.pos.x < x : i < 10); i++) {      /* the run-up (when he stands, a few ticks to settle) */
        input_update(&input, move);
        game_update(&game, &input);
    }
    for (int i = 0; i < 200; i++) {
        input_update(&input, move | (i < 40 ? BUTTON_JUMP : 0));
        game_update(&game, &input);
        if (i > 5 && game.player.on_ground) {
            break;
        }
    }
    const Landing landing = { game.player.body.pos.x, game.player.body.pos.y + game.player.body.size.y };
    game_free(&game);
    return landing;
}

/* Jumping at the entrance climbs; jumping anywhere else does nothing. Measured, standing: his x (left edge) 314..320 lands on step 1,
 * 326..338 on step 2, 344..362 on step 3 (the highest a jump reaches: its apex puts his feet at 141.6, step 3's top is 144); up to 308 (his
 * right edge left of the first step, 320) and from 368 on he lands on the floor again. */
static void test_a_standing_jump_climbs_only_at_the_entrance(void)
{
    const float floor_y = (float)(FLOOR_ROW * TILE_SIZE);
    for (float x = 60.0f; x <= 308.0f; x += 8.0f) {                     /* in front of the stairs, the door and the mat included */
        CHECK_NEAR(jump_from(x, false).feet, floor_y, 0.5f);
    }
    CHECK_NEAR(jump_from(316.0f, false).feet, floor_y - 1.0f * TILE_SIZE, 0.5f);
    CHECK_NEAR(jump_from(332.0f, false).feet, floor_y - 2.0f * TILE_SIZE, 0.5f);
    CHECK_NEAR(jump_from(352.0f, false).feet, floor_y - 3.0f * TILE_SIZE, 0.5f);
    for (float x = 368.0f; x <= 560.0f; x += 8.0f) {                    /* under the higher steps and the gallery, and the big door */
        const Landing landing = jump_from(x, false);
        CHECK_NEAR(landing.feet, floor_y, 0.5f);
        CHECK_NEAR(landing.x, x, 1.0f);
    }
}

/* A running jump (the full run, 100 px/s, flies 70 px): from x0 (his left edge) up to 241 it ends on the floor, from 251 to 321 on a step
 * (251..261 step 1, 271..291 step 2, 301..321 step 3), from 331 on on the floor again beyond the steps. */
static void test_a_running_jump_over_the_entrance_climbs(void)
{
    const float floor_y = (float)(FLOOR_ROW * TILE_SIZE);
    for (float x = 100.0f; x <= 241.0f; x += 20.0f) {
        CHECK_NEAR(jump_from(x, true).feet, floor_y, 0.5f);
    }
    CHECK_NEAR(jump_from(256.0f, true).feet, floor_y - 1.0f * TILE_SIZE, 0.5f);
    CHECK_NEAR(jump_from(281.0f, true).feet, floor_y - 2.0f * TILE_SIZE, 0.5f);
    CHECK_NEAR(jump_from(311.0f, true).feet, floor_y - 3.0f * TILE_SIZE, 0.5f);
    for (float x = 331.0f; x <= 421.0f; x += 30.0f) {
        CHECK_NEAR(jump_from(x, true).feet, floor_y, 0.5f);
    }
}

/* On a step he can stand (down does not drop him through), walk off the left end onto the floor, and from the gallery walk left all the way down. */
static void test_he_comes_down_again_and_walks_on(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));
    Input input = { 0, 0, 0 };
    game.player.body.pos.x = (float)(STAIRCASE_FOOT_X + 2) ;            /* on step 1 */
    game.player.body.pos.y = (float)(FLOOR_ROW - 1) * TILE_SIZE - game.player.body.size.y;
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    for (int i = 0; i < 30; i++) {
        input_update(&input, BUTTON_DOWN);                              /* ducked on the step, still on it */
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground);
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, (float)((FLOOR_ROW - 1) * TILE_SIZE), 0.5f);
    for (int i = 0; i < 2 * TICKS_PER_SECOND; i++) {
        input_update(&input, BUTTON_LEFT);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground);
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, (float)(FLOOR_ROW * TILE_SIZE), 0.5f);   /* back on the floor... */
    for (int i = 0; i < 6 * TICKS_PER_SECOND; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
    }
    CHECK(game.player.body.pos.x > (float)(STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP));   /* ...and he walks on, past the stairs */
    CHECK(game.player.on_ground);

    game.player.body.pos.x = (float)(STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP + 40);     /* on the gallery */
    game.player.body.pos.y = (float)STAIRCASE_TOP_Y - game.player.body.size.y;
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    for (int i = 0; i < 12 * TICKS_PER_SECOND && game.player.body.pos.x > 100.0f; i++) {
        input_update(&input, BUTTON_LEFT);
        game_update(&game, &input);
    }
    CHECK(game.player.body.pos.x <= 100.0f);                            /* down the steps, step by step, and on to the door */
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, (float)(FLOOR_ROW * TILE_SIZE), 0.5f);
    CHECK(game.deaths == 0);
    game_free(&game);
}

/* The way to the big door is open for someone who stays down: under the gallery. */
static void test_the_big_door_can_be_reached_on_the_floor(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));
    const RoomPiece *big = find_piece(STAIRCASE_DOOR, 1);
    CHECK(big != NULL);
    game.player.body.pos.x = (float)(STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP + 8);
    game.player.body.pos.y = (float)(FLOOR_ROW * TILE_SIZE) - game.player.body.size.y;
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 6 * TICKS_PER_SECOND && game.player.body.pos.x < (float)(big->x + big->w / 2); i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
    }
    CHECK(game.player.body.pos.x >= (float)(big->x + big->w / 2));
    CHECK(game.player.on_ground);
    game_free(&game);
}

/* Puts him on step `step` (1..8; 0 is the floor), his left edge `inset` px into its tile, and lets him settle: standing on it. */
static void stand_on_step(Game *game, int step, float inset)
{
    CHECK(game_init_room(game, 480, HOUSE_STAIRCASE));
    game->player.body.pos.x = (float)(STAIRCASE_FOOT_X + (step - 1) * STAIRCASE_STEP) + inset;
    game->player.body.pos.y = (float)(FLOOR_ROW * TILE_SIZE - step * TILE_SIZE) - game->player.body.size.y;
    game->player.body.vel = (Vec2){ 0.0f, 0.0f };
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 10; i++) {
        input_update(&input, 0);
        game_update(game, &input);
    }
}

static float feet_of(const Game *game)
{
    return game->player.body.pos.y + game->player.body.size.y;
}

/* The riser: standing on a step and walking on, he stops against the next step's side (he does not slide into it and fall off the stairs). */
static void test_a_step_has_a_riser_he_cannot_walk_through(void)
{
    for (int step = 1; step < STAIRCASE_STEPS; step++) {
        Game game;
        stand_on_step(&game, step, 2.0f);
        const float top = (float)(FLOOR_ROW * TILE_SIZE - step * TILE_SIZE);
        CHECK(game.player.on_ground && game.player.on_steps);          /* landed on a one-way tile */
        Input input = { 0, 0, 0 };
        for (int i = 0; i < 2 * TICKS_PER_SECOND; i++) {
            input_update(&input, BUTTON_RIGHT);
            game_update(&game, &input);
            CHECK(game.player.on_ground);                               /* never off the step, never falling */
            CHECK_NEAR(feet_of(&game), top, 0.01f);
        }
        const float wall = (float)(STAIRCASE_FOOT_X + step * STAIRCASE_STEP);       /* the next step's left side */
        CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x, wall, 0.01f);
        CHECK(game.player.on_steps && game.deaths == 0);
        game_free(&game);
    }
    Game game;                                                          /* the top step runs on into the gallery */
    stand_on_step(&game, STAIRCASE_STEPS, 2.0f);
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 2 * TICKS_PER_SECOND; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
    }
    CHECK(game.player.body.pos.x > (float)(STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP + 40));
    CHECK_NEAR(feet_of(&game), (float)STAIRCASE_TOP_Y, 0.01f);
    game_free(&game);
}

/* Walking left off a step lands on a lower one (at a walk's 100 px/s the fall of a step takes 20 px of walking, so he lands one or two
 * steps down: still up on the steps), and from the first step on the floor (no longer). Never back up, never stuck on the riser. */
static void test_walking_left_off_a_step_lands_on_a_lower_one(void)
{
    for (int step = STAIRCASE_STEPS; step >= 1; step--) {
        Game game;
        stand_on_step(&game, step, 2.0f);
        const float top = (float)(FLOOR_ROW * TILE_SIZE - step * TILE_SIZE);
        Input input = { 0, 0, 0 };
        bool landed = false;
        for (int i = 0; i < 3 * TICKS_PER_SECOND && !landed; i++) {
            input_update(&input, BUTTON_LEFT);
            game_update(&game, &input);
            landed = game.player.on_ground && feet_of(&game) > top + 1.0f;
        }
        CHECK(landed);
        const float feet = feet_of(&game);
        CHECK(feet >= top + (float)STAIRCASE_STEP - 0.01f && feet <= top + 2.0f * (float)STAIRCASE_STEP + 0.01f);
        CHECK(feet <= (float)(FLOOR_ROW * TILE_SIZE) + 0.01f);
        CHECK(game.player.on_steps == (feet < (float)(FLOOR_ROW * TILE_SIZE) - 0.5f));      /* only the floor clears it */
        game_free(&game);
    }
}

/* A hop with the right key held takes him from each step up onto the next ones: blocked by the riser only until his feet clear its top. */
static void test_a_hop_from_each_step_goes_up_onto_the_next(void)
{
    for (int step = 1; step < STAIRCASE_STEPS; step++) {
        Game game;
        stand_on_step(&game, step, 2.0f);
        const float top = (float)(FLOOR_ROW * TILE_SIZE - step * TILE_SIZE);
        Input input = { 0, 0, 0 };
        for (int i = 0; i < 90; i++) {
            input_update(&input, BUTTON_RIGHT | (i < 30 ? BUTTON_JUMP : 0));
            game_update(&game, &input);
        }
        CHECK(game.player.on_ground && game.player.on_steps);
        CHECK(feet_of(&game) <= top - (float)STAIRCASE_STEP + 0.01f);   /* up on a higher step (or the gallery) */
        CHECK(game.player.body.pos.x > (float)(STAIRCASE_FOOT_X + step * STAIRCASE_STEP));
        game_free(&game);
    }
}

/* Landing from a floor jump at the far edge of the entrance (x=362: his right side 6 px into step 4's column) leaves him against the riser,
 * not trapped: he can step back, and hop up with the right key held. */
static void test_a_landing_against_a_riser_does_not_trap_him(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));
    game.player.body.pos.x = 362.0f;
    game.player.body.pos.y = (float)(FLOOR_ROW * TILE_SIZE) - game.player.body.size.y;
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 80; i++) {
        input_update(&input, i < 10 ? 0 : (i < 50 ? BUTTON_JUMP : 0));
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && game.player.on_steps);
    CHECK_NEAR(feet_of(&game), (float)(FLOOR_ROW * TILE_SIZE - 3 * TILE_SIZE), 0.01f);      /* on step 3 */
    for (int i = 0; i < 30; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
    }
    const float against = game.player.body.pos.x;
    for (int i = 0; i < 6; i++) {
        input_update(&input, BUTTON_LEFT);
        game_update(&game, &input);
    }
    CHECK(game.player.body.pos.x < against - 2.0f && game.player.on_ground);        /* free to step back, still on the step */
    for (int i = 0; i < 90; i++) {
        input_update(&input, BUTTON_RIGHT | (i < 30 ? BUTTON_JUMP : 0));
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && feet_of(&game) <= (float)(FLOOR_ROW * TILE_SIZE - 4 * TILE_SIZE) + 0.01f);   /* up on step 4 or beyond */
    game_free(&game);
}

/* The flag follows where he last landed: set on a step, cleared on the floor, and never set by walking the floor. */
static void test_he_is_up_on_the_steps_only_after_landing_on_one(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));
    CHECK(!game.player.on_steps);
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 6 * TICKS_PER_SECOND && game.player.body.pos.x < (float)STAIRCASE_EXIT_X; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
        CHECK(!game.player.on_steps);                                   /* under the steps and the gallery, never */
    }
    game_free(&game);
    stand_on_step(&game, 2, 2.0f);                                      /* up, jump off the left and down to the floor */
    CHECK(game.player.on_steps);
    for (int i = 0; i < 3 * TICKS_PER_SECOND; i++) {
        input_update(&input, i < 60 ? BUTTON_LEFT : 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && !game.player.on_steps);
    CHECK_NEAR(feet_of(&game), (float)(FLOOR_ROW * TILE_SIZE), 0.01f);
    game_free(&game);
}

static void test_the_game_in_the_hall_is_only_the_room(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_STAIRCASE));
    CHECK(game.indoors);
    CHECK(!game.has_goal && !game.generated && !game.single_stage);
    CHECK(game.map.cols == ROOM_STAIRCASE_COLS);
    for (int i = 0; i < MAX_PENGUINS; i++) {
        CHECK(!game.penguins.items[i].active);
    }
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 60; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && game.deaths == 0);
    game_free(&game);
}

void test_room_staircase(void)
{
    test_the_hall_is_narrow_but_fills_the_narrowest_screen_and_has_a_floor();
    test_every_kind_of_piece_is_used_and_the_hall_is_tidy();
    test_the_doors_are_the_size_of_the_living_rooms();
    test_the_steps_are_one_way_tiles_a_tile_higher_each_and_end_level_with_the_gallery();
    test_the_gallery_is_a_floor_one_tile_thick_with_the_hall_under_it();
    test_the_dresser_is_decor_he_can_walk_past_and_not_climb();
    test_nothing_is_solid_that_is_not_painted();
    test_a_player_who_only_runs_and_jumps_gets_from_the_front_door_to_the_way_up();
    test_a_player_who_only_walks_reaches_the_far_end_on_the_floor();
    test_a_standing_jump_climbs_only_at_the_entrance();
    test_a_running_jump_over_the_entrance_climbs();
    test_he_comes_down_again_and_walks_on();
    test_the_big_door_can_be_reached_on_the_floor();
    test_a_step_has_a_riser_he_cannot_walk_through();
    test_walking_left_off_a_step_lands_on_a_lower_one();
    test_a_hop_from_each_step_goes_up_onto_the_next();
    test_a_landing_against_a_riser_does_not_trap_him();
    test_he_is_up_on_the_steps_only_after_landing_on_one();
    test_the_game_in_the_hall_is_only_the_room();
}
