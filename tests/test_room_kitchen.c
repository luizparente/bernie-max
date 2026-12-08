/*
 * test_room_kitchen.c - The Kitchen: what is in it, that what he stands on is where it is painted (the counter, the things
 *   on it and the tower are solid; the base cabinets and the pantry are only painted, so the floor runs the whole way in
 *   front of them), and that a player who only runs and jumps can cross it from the start to the open half of the sliding
 *   door (see test_livingroom.c for the model).
 */
#include <math.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "test.h"
#include "world/game.h"
#include "world/room_kitchen.h"

#define ROOM_W (ROOM_KITCHEN_COLS * TILE_SIZE)
#define FLOOR_ROW 12
#define COUNTER_ROW 9               /* the counter's top: 3 tiles up, a tile thick, with 2 tiles of room under it */
#define TOWER_ROW 10                /* the tower's platform: 2 tiles up */

static const RoomPiece *find_piece(KitchenKind kind, int nth)
{
    int count;
    const RoomPiece *pieces = house_room_pieces(HOUSE_KITCHEN, &count);
    for (int i = 0; i < count; i++) {
        if (pieces[i].kind == (int)kind && nth-- == 0) {
            return &pieces[i];
        }
    }
    return NULL;
}

/* True when every cell of the box (in tiles) is a one-way shelf. */
static bool shelf_box(const TileMap *map, int col, int row, int cols, int rows)
{
    for (int r = row; r < row + rows; r++) {
        for (int c = col; c < col + cols; c++) {
            if (tilemap_get(map, c, r) != TILE_SHELF) {
                return false;
            }
        }
    }
    return true;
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

static void test_the_room_is_as_wide_as_the_narrowest_screen_has_a_floor_and_a_start_at_the_left(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_KITCHEN, &map, &spawn));
    CHECK(map.cols == ROOM_KITCHEN_COLS && map.rows == SCREEN_H / TILE_SIZE);
    CHECK(map.cols * TILE_SIZE >= MIN_SCREEN_W);
    for (int col = 0; col < map.cols; col++) {
        CHECK(tilemap_is_solid(&map, col, FLOOR_ROW) && tilemap_is_solid(&map, col, FLOOR_ROW + 1));
        CHECK(!tilemap_is_solid(&map, col, 0));
    }
    CHECK_NEAR(spawn.x, 3.5f * TILE_SIZE, 0.01f);           /* in front of the first cabinets */
    CHECK_NEAR(spawn.y, (float)(FLOOR_ROW * TILE_SIZE), 0.01f);
    tilemap_free(&map);
}

/* The scene ends where the cabinets do at the left, and about 20 px after the sliding door at the right: nothing past it. */
static void test_the_scene_ends_at_the_cabinets_and_just_after_the_door(void)
{
    const RoomPiece *wall_cabinets = find_piece(KITCHEN_UPPER, 0);
    const RoomPiece *base = find_piece(KITCHEN_BASE, 0);
    const RoomPiece *counter = find_piece(KITCHEN_COUNTER, 0);
    const RoomPiece *door = find_piece(KITCHEN_SLIDER, 0);
    CHECK(wall_cabinets != NULL && base != NULL && counter != NULL && door != NULL);
    CHECK(wall_cabinets->x == 0 && base->x == 0 && counter->x == 0);
    const int margin = ROOM_W - (door->x + door->w);
    CHECK(margin >= 16 && margin <= 24);
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_KITCHEN, &count);
    for (int i = 2; i < count; i++) {                      /* past the wall and the floor, nothing reaches right of the door... */
        CHECK(pieces[i].x + pieces[i].w <= door->x + door->w);
    }
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_KITCHEN, &map, &spawn));
    for (int col = (door->x + door->w) / TILE_SIZE; col < map.cols; col++) {      /* ...and nothing is solid there but the floor */
        CHECK(solid_box(&map, col, 0, 1, FLOOR_ROW, false));
    }
    tilemap_free(&map);
}

static void test_every_kind_of_the_kitchen_is_in_it_and_inside_it(void)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_KITCHEN, &count);
    int seen[KITCHEN_KIND_COUNT - ROOM_KIND_KITCHEN] = { 0 };
    for (int i = 0; i < count; i++) {
        const RoomPiece *p = &pieces[i];
        if (p->kind >= ROOM_KIND_KITCHEN) {
            CHECK(p->kind < KITCHEN_KIND_COUNT);
            seen[p->kind - ROOM_KIND_KITCHEN]++;
        }
        CHECK(p->x >= 0 && p->y >= 0 && p->x + p->w <= ROOM_W && p->y + p->h <= SCREEN_H);
    }
    for (int kind = 0; kind < KITCHEN_KIND_COUNT - ROOM_KIND_KITCHEN; kind++) {
        CHECK(seen[kind] >= 1);
    }
    CHECK(pieces[0].kind == KITCHEN_WALL && pieces[1].kind == KITCHEN_FLOOR);       /* back to front */
    CHECK(pieces[0].w == ROOM_W && pieces[1].w == ROOM_W);
    CHECK(find_piece(KITCHEN_PANTRY, 1) == NULL);           /* one tall cabinet, and nothing else past the counter */
}

/* The counter is one unbroken one-way slab (a shelf), a tile thick and 3 tiles up, with 2 tiles (32 px: his 22 upright) of room
 * under it; the cabinets under it are only painted. */
static void test_the_counter_is_one_unbroken_shelf_over_a_walkable_floor_and_the_cabinets_are_only_painted(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_KITCHEN, &map, &spawn));
    CHECK(2 * TILE_SIZE >= (int)PLAYER_HEIGHT);
    const RoomPiece *slab = find_piece(KITCHEN_COUNTER, 0);
    CHECK(slab != NULL && find_piece(KITCHEN_COUNTER, 1) == NULL);       /* one piece, no gap: not even the sink */
    CHECK(slab->x == 0 && slab->w % TILE_SIZE == 0);
    CHECK(slab->y == COUNTER_ROW * TILE_SIZE && slab->h == TILE_SIZE);
    CHECK(shelf_box(&map, slab->x / TILE_SIZE, COUNTER_ROW, slab->w / TILE_SIZE, 1));
    CHECK(!tilemap_is_solid(&map, slab->x / TILE_SIZE, COUNTER_ROW));                     /* a shelf is not solid */
    CHECK(solid_box(&map, 0, COUNTER_ROW + 1, slab->w / TILE_SIZE, FLOOR_ROW - COUNTER_ROW - 1, false));   /* the floor under it is clear */
    CHECK(tilemap_get(&map, slab->w / TILE_SIZE, COUNTER_ROW) == TILE_EMPTY);             /* and it ends where the pantry begins */
    const KitchenKind under[] = { KITCHEN_BASE, KITCHEN_DRAWERS, KITCHEN_DISHWASHER };
    for (int k = 0; k < 3; k++) {
        for (int nth = 0; nth < 8; nth++) {
            const RoomPiece *p = find_piece(under[k], nth);
            if (p == NULL) {
                break;
            }
            CHECK(p->x % TILE_SIZE == 0 && p->w % TILE_SIZE == 0);
            CHECK(p->y == (COUNTER_ROW + 1) * TILE_SIZE && p->y + p->h == FLOOR_ROW * TILE_SIZE);   /* under the slab, on the floor */
            CHECK(solid_box(&map, p->x / TILE_SIZE, COUNTER_ROW + 1, p->w / TILE_SIZE, 2, false));  /* painted, not solid */
        }
    }
    /* The jump (50.4 px) is more than the counter's 3 tiles, so a plain jump from the floor gets up onto it. */
    CHECK(PLAYER_JUMP_HEIGHT > (float)((FLOOR_ROW - COUNTER_ROW) * TILE_SIZE));
    CHECK(PLAYER_JUMP_HEIGHT < (float)((FLOOR_ROW - COUNTER_ROW) * TILE_SIZE) + (float)TILE_SIZE / 2.0f);
    tilemap_free(&map);
}

/* The sink is as flat as the counter: a strip in its top, in the slab's own row, over its whole width, nothing sunk. */
static void test_the_sink_is_flat_in_the_counter_top(void)
{
    const RoomPiece *sink = find_piece(KITCHEN_SINK, 0);
    const RoomPiece *counter = find_piece(KITCHEN_COUNTER, 0);
    CHECK(sink != NULL && counter != NULL);
    CHECK(sink->y == counter->y && sink->h < TILE_SIZE / 2);            /* only its rim and a thin inset */
    CHECK(sink->x > 0 && sink->x + sink->w < counter->x + counter->w);
    CHECK(sink->w <= 4 * TILE_SIZE);
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_KITCHEN, &count);
    int counter_index = -1;
    int sink_index = -1;
    for (int i = 0; i < count; i++) {
        counter_index = pieces[i].kind == KITCHEN_COUNTER ? i : counter_index;
        sink_index = pieces[i].kind == KITCHEN_SINK ? i : sink_index;
    }
    CHECK(sink_index > counter_index);                      /* painted over the counter, not instead of it */
}

/* The wall cabinets are one unbroken run from the left edge to the pantry: no backsplash shows between them. */
static void test_the_wall_cabinets_are_one_run_to_the_pantry(void)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_KITCHEN, &count);
    int covered_to = 0;
    for (int i = 0; i < count; i++) {
        if (pieces[i].kind == KITCHEN_UPPER) {
            CHECK(pieces[i].x <= covered_to);               /* it starts where the one before ended (or overlaps it) */
            covered_to = pieces[i].x + pieces[i].w > covered_to ? pieces[i].x + pieces[i].w : covered_to;
        }
    }
    const RoomPiece *pantry = find_piece(KITCHEN_PANTRY, 0);
    CHECK(pantry != NULL && covered_to == pantry->x);
}

static void test_the_things_on_the_counter_are_blocks_of_the_size_they_are_painted(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_KITCHEN, &map, &spawn));
    const KitchenKind blocks[] = { KITCHEN_AIR_FRYER, KITCHEN_COFFEE_MAKER, KITCHEN_BLENDER };
    for (int k = 0; k < 3; k++) {
        const RoomPiece *p = find_piece(blocks[k], 0);
        CHECK(p != NULL);
        CHECK(p->x % TILE_SIZE == 0 && p->w % TILE_SIZE == 0 && p->h == TILE_SIZE && p->y == COUNTER_ROW * TILE_SIZE - TILE_SIZE);
        CHECK(solid_box(&map, p->x / TILE_SIZE, p->y / TILE_SIZE, p->w / TILE_SIZE, 1, true));
        CHECK(solid_box(&map, p->x / TILE_SIZE, p->y / TILE_SIZE - 1, p->w / TILE_SIZE, 1, false));   /* a hop, no more */
    }
    /* The faucet and the cup are only painted: nothing of them is solid, and they stand on the counter. */
    const RoomPiece *faucet = find_piece(KITCHEN_FAUCET, 0);
    const RoomPiece *cup = find_piece(KITCHEN_CUP, 0);
    CHECK(faucet != NULL && cup != NULL);
    CHECK(faucet->y + faucet->h == COUNTER_ROW * TILE_SIZE && cup->y + cup->h == COUNTER_ROW * TILE_SIZE);
    CHECK(solid_box(&map, faucet->x / TILE_SIZE, 4, faucet->w / TILE_SIZE, 4, false));
    CHECK(solid_box(&map, cup->x / TILE_SIZE, 4, 1, 4, false));
    tilemap_free(&map);
}

static void test_the_tower_is_solid_from_the_floor_and_the_pantry_stands_behind_it(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_KITCHEN, &map, &spawn));
    /* The tower: solid from the floor to its platform (2 up), so he cannot walk under it; the rail over it is only painted. */
    const RoomPiece *tower = find_piece(KITCHEN_TOWER, 0);
    CHECK(tower != NULL && tower->x % TILE_SIZE == 0 && tower->w % TILE_SIZE == 0);
    CHECK(tower->y + tower->h == FLOOR_ROW * TILE_SIZE);
    CHECK(solid_box(&map, tower->x / TILE_SIZE, TOWER_ROW, tower->w / TILE_SIZE, FLOOR_ROW - TOWER_ROW, true));
    CHECK(solid_box(&map, tower->x / TILE_SIZE, TOWER_ROW - 3, tower->w / TILE_SIZE, 3, false));
    CHECK(tower->y < TOWER_ROW * TILE_SIZE - TILE_SIZE);    /* the rail stands over the platform */
    /* The pantry: one tall cabinet, from the floor to the top of the wall cabinets, at the end of the run and behind the
     * tower (it begins before the tower and the tower stands over part of it), and not solid. */
    const RoomPiece *pantry = find_piece(KITCHEN_PANTRY, 0);
    const RoomPiece *upper = find_piece(KITCHEN_UPPER, 0);
    const RoomPiece *counter = find_piece(KITCHEN_COUNTER, 0);
    CHECK(pantry != NULL && upper != NULL && counter != NULL);
    CHECK(pantry->y == upper->y && pantry->y + pantry->h == FLOOR_ROW * TILE_SIZE);
    CHECK(pantry->x == counter->x + counter->w);            /* where the counter ends */
    CHECK(pantry->x < tower->x && pantry->x + pantry->w > tower->x && pantry->x + pantry->w < tower->x + 2 * tower->w);
    for (int col = pantry->x / TILE_SIZE; col < (pantry->x + pantry->w) / TILE_SIZE; col++) {
        const bool tower_col = col * TILE_SIZE >= tower->x && col * TILE_SIZE < tower->x + tower->w;
        CHECK(solid_box(&map, col, 0, 1, TOWER_ROW, false));
        CHECK(solid_box(&map, col, TOWER_ROW, 1, FLOOR_ROW - TOWER_ROW, tower_col));
    }
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_KITCHEN, &count);
    int pantry_index = -1;
    int tower_index = -1;
    for (int i = 0; i < count; i++) {
        pantry_index = pieces[i].kind == KITCHEN_PANTRY ? i : pantry_index;
        tower_index = pieces[i].kind == KITCHEN_TOWER ? i : tower_index;
    }
    CHECK(pantry_index >= 0 && tower_index > pantry_index);     /* painted back to front: the tower over the pantry */
    tilemap_free(&map);
}

/* Every solid block or shelf above the floor is under a piece that is painted as furniture: nothing is there where nothing stands. */
static void test_nothing_is_solid_where_no_furniture_is_painted(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_KITCHEN, &map, &spawn));
    const KitchenKind solid[] = { KITCHEN_COUNTER, KITCHEN_AIR_FRYER, KITCHEN_COFFEE_MAKER, KITCHEN_BLENDER, KITCHEN_TOWER };
    int blocks = 0;
    for (int row = 0; row < FLOOR_ROW; row++) {
        for (int col = 0; col < map.cols; col++) {
            if (tilemap_get(&map, col, row) == TILE_EMPTY) {
                continue;
            }
            blocks++;
            const int cx = col * TILE_SIZE + TILE_SIZE / 2;
            const int cy = row * TILE_SIZE + TILE_SIZE / 2;
            bool painted = false;
            for (int k = 0; k < 5; k++) {
                for (int nth = 0; nth < 8; nth++) {
                    const RoomPiece *p = find_piece(solid[k], nth);
                    painted = painted || (p != NULL && cx >= p->x && cx < p->x + p->w && cy >= p->y && cy < p->y + p->h);
                }
            }
            CHECK(painted);
        }
    }
    CHECK(blocks == 25 + 5 + 4);                            /* the shelf, what stands on it, the tower: nothing else */
    for (int col = 0; col < map.cols; col++) {              /* the wall cabinets hang out of his way */
        for (int row = 0; row < 5; row++) {
            CHECK(!tilemap_is_solid(&map, col, row));
        }
    }
    tilemap_free(&map);
}

/* The simplest player there is: runs right and jumps whenever something blocks him (as in test_livingroom.c). */
static uint32_t bot_buttons(const Game *game, bool jumps)
{
    const Player *player = &game->player;
    uint32_t buttons = BUTTON_RIGHT;
    if (!jumps) {
        return buttons;
    }
    if (!player->on_ground) {
        return player->body.vel.y < 0.0f ? buttons | BUTTON_JUMP : buttons;
    }
    const float right = player->body.pos.x + player->body.size.x;
    const float feet = player->body.pos.y + player->body.size.y;
    const int feet_row = (int)floorf((feet + 0.5f) / (float)TILE_SIZE);
    const int ahead = (int)floorf((right + 10.0f) / (float)TILE_SIZE);
    const bool blocked = tilemap_is_solid(&game->map, ahead, feet_row - 1) ||
                         tilemap_is_solid(&game->map, ahead, feet_row - 2);
    return blocked ? buttons | BUTTON_JUMP : buttons;
}

/* Runs the bot for up to `seconds`, until his middle passes `x`; the ticks it took. */
static int run_bot(Game *game, bool jumps, float x, int seconds)
{
    Input input = { 0, 0, 0 };
    int ticks = 0;
    while (ticks < seconds * TICKS_PER_SECOND && game->player.body.pos.x + game->player.body.size.x / 2.0f < x) {
        input_update(&input, bot_buttons(game, jumps));
        game_update(game, &input);
        ticks++;
    }
    return ticks;
}

static void test_a_player_who_only_runs_and_jumps_gets_from_the_start_to_the_open_door(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_KITCHEN));
    const RoomPiece *door = find_piece(KITCHEN_SLIDER, 0);
    CHECK(door != NULL);
    const float open_half = (float)(door->x + door->w - door->w / 6);      /* inside the open half at the right of the glass */
    const int ticks = run_bot(&game, true, open_half, 40);
    CHECK(game.player.body.pos.x + game.player.body.size.x / 2.0f >= open_half);
    CHECK(game.deaths == 0);
    CHECK(ticks < 30 * TICKS_PER_SECOND);                                  /* without losing his way */
    game_free(&game);
}

/* Puts him on his feet at (x, feet) and clears his speed. */
static void stand_at(Game *game, float x, float feet)
{
    game->player.body.pos.x = x;
    game->player.body.pos.y = feet - game->player.body.size.y;
    game->player.body.vel.x = 0.0f;
    game->player.body.vel.y = 0.0f;
}

/* A walker is never stopped by the cabinets: the floor runs in front of them, under the counter and upright, to the first
 * thing that blocks it: the tower. */
static void test_a_walker_goes_the_whole_floor_upright_and_is_stopped_by_the_tower(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_KITCHEN));
    const RoomPiece *tower = find_piece(KITCHEN_TOWER, 0);
    const RoomPiece *counter = find_piece(KITCHEN_COUNTER, 0);
    CHECK(tower != NULL && counter != NULL);
    Input input = { 0, 0, 0 };
    bool ducked = false;
    bool left_the_floor = false;
    for (int i = 0; i < 12 * TICKS_PER_SECOND; i++) {
        input_update(&input, bot_buttons(&game, false));
        game_update(&game, &input);
        ducked = ducked || game.player.ducking;
        left_the_floor = left_the_floor || game.player.body.pos.y + game.player.body.size.y > (float)(FLOOR_ROW * TILE_SIZE) + 0.5f ||
                         game.player.body.pos.y + game.player.body.size.y < (float)(FLOOR_ROW * TILE_SIZE) - 0.5f;
    }
    CHECK(game.player.body.pos.x > (float)(counter->x + counter->w) - 40.0f);   /* he walked all the cabinets, under the counter */
    CHECK(game.player.body.pos.x + game.player.body.size.x <= (float)tower->x + 0.5f);
    CHECK(game.player.body.pos.x + game.player.body.size.x >= (float)tower->x - 1.0f);        /* and stands at the tower */
    CHECK(!ducked && !left_the_floor && game.player.on_ground && game.deaths == 0);
    game_free(&game);
}

/* A plain full jump (the button held) from the floor, from many places under the counter, goes up through it with no bump
 * and ends standing on top of it; there is nothing to duck under and nothing to bump. */
static void test_a_plain_jump_from_the_floor_goes_up_through_the_counter_and_stands_on_it(void)
{
    const RoomPiece *counter = find_piece(KITCHEN_COUNTER, 0);
    const float xs[] = { 60.0f, 120.0f, 160.0f, 190.0f, 250.0f, 300.0f, 380.0f };       /* clear of the appliances on it */
    for (int k = 0; k < 7; k++) {
        Game game;
        CHECK(game_init_room(&game, 480, HOUSE_KITCHEN));
        stand_at(&game, xs[k], (float)(FLOOR_ROW * TILE_SIZE));
        Input input = { 0, 0, 0 };
        bool rose = false;
        float apex = (float)(FLOOR_ROW * TILE_SIZE);
        float highest = apex;
        for (int i = 0; i < 80; i++) {
            input_update(&input, i < 10 ? 0 : (i < 50 ? BUTTON_JUMP : 0));
            game_update(&game, &input);
            const float feet = game.player.body.pos.y + game.player.body.size.y;
            highest = feet < highest ? feet : highest;
            if (game.player.body.vel.y < 0.0f) {
                rose = true;
            } else if (rose && apex > highest) {                /* the first tick he is no longer rising: the top of the jump */
                apex = highest;
            }
        }
        CHECK(rose && apex < (float)(COUNTER_ROW * TILE_SIZE) - 1.0f);      /* no bump: he rose its full height, 50 px */
        CHECK(highest < (float)(COUNTER_ROW * TILE_SIZE));      /* he got over its top... */
        CHECK(game.player.on_ground && game.deaths == 0);
        CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, (float)(COUNTER_ROW * TILE_SIZE), 0.01f);    /* ...and stands on it */
        CHECK(game.player.body.pos.x >= (float)counter->x && game.player.body.pos.x + game.player.body.size.x <= (float)(counter->x + counter->w));
        game_free(&game);
    }
}

/* On top, from its left end, run and jump: he hops the air fryer, the coffee maker and the blender and comes off the right end to the floor. */
static void test_the_counter_run_ends_at_the_right_where_he_drops_to_the_floor(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_KITCHEN));
    const RoomPiece *counter = find_piece(KITCHEN_COUNTER, 0);
    stand_at(&game, 4.0f, (float)(COUNTER_ROW * TILE_SIZE));           /* the left end of the counter, over the air fryer's side */
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 10; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && game.player.body.pos.y + game.player.body.size.y <= (float)(COUNTER_ROW * TILE_SIZE) + 0.5f);
    CHECK(game.player.on_steps);                                        /* up on a one-way tile: its risers (none here) would be walls */
    const int ticks = run_bot(&game, true, (float)(counter->x + counter->w + 8), 25);
    CHECK(ticks < 25 * TICKS_PER_SECOND && game.deaths == 0);
    for (int i = 0; i < 40; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && game.player.body.pos.x > (float)(counter->x + counter->w));     /* he is off its right end */
    CHECK(!game.player.on_steps);                                       /* on the floor again */
    game_free(&game);
}

/* The counter is only ever a floor to him: walking its open stretch (past the blender) he is never held back by it, and walking off the
 * right end he falls to the floor beside its end, never held by its edge. Being up on it (on_steps) changes nothing here. */
static void test_walking_the_counter_is_not_held_back_by_its_own_slab(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_KITCHEN));
    const RoomPiece *counter = find_piece(KITCHEN_COUNTER, 0);
    stand_at(&game, 19.0f * TILE_SIZE, (float)(COUNTER_ROW * TILE_SIZE));     /* right of the blender (col 17) */
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 10; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && game.player.on_steps);
    float last_x = game.player.body.pos.x;
    int stalled = 0;
    for (int i = 0; i < 4 * TICKS_PER_SECOND && game.player.body.pos.x < (float)(counter->x + counter->w + 20); i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
        stalled += game.player.body.pos.x <= last_x ? 1 : 0;
        last_x = game.player.body.pos.x;
    }
    CHECK(stalled <= 2);                                                /* (the first tick of the run) */
    for (int i = 0; i < TICKS_PER_SECOND; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && !game.player.on_steps);
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, (float)(FLOOR_ROW * TILE_SIZE), 0.5f);
    game_free(&game);
}

/* The sink is no gap: walking along the top he crosses it on the same line, never dropping. */
static void test_the_sink_is_walked_across_on_the_counter_line(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_KITCHEN));
    const RoomPiece *sink = find_piece(KITCHEN_SINK, 0);
    stand_at(&game, (float)(sink->x - 20), (float)(COUNTER_ROW * TILE_SIZE));
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 10; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    bool dropped = false;
    for (int i = 0; i < 120 && game.player.body.pos.x < (float)(sink->x + sink->w + 20); i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
        dropped = dropped || game.player.body.pos.y + game.player.body.size.y > (float)(COUNTER_ROW * TILE_SIZE) + 0.5f;
    }
    CHECK(!dropped && game.player.on_ground);
    CHECK(game.player.body.pos.x > (float)(sink->x + sink->w));
    game_free(&game);
}

/* From the tower's platform one hop (and a run) reaches the end of the counter. */
static void test_the_counter_is_reached_from_the_tower_too(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_KITCHEN));
    const RoomPiece *tower = find_piece(KITCHEN_TOWER, 0);
    const RoomPiece *counter = find_piece(KITCHEN_COUNTER, 0);
    stand_at(&game, (float)tower->x + 2.0f, (float)(TOWER_ROW * TILE_SIZE));
    Input input = { 0, 0, 0 };
    bool on_the_counter = false;
    for (int i = 0; i < 80; i++) {                          /* he stands a moment, then runs left and jumps */
        input_update(&input, i < 10 ? 0 : BUTTON_LEFT | BUTTON_JUMP);
        game_update(&game, &input);
        on_the_counter = on_the_counter || (game.player.on_ground && game.player.body.pos.y + game.player.body.size.y <= (float)(COUNTER_ROW * TILE_SIZE) + 0.5f &&
                                            game.player.body.pos.x + game.player.body.size.x <= (float)(counter->x + counter->w));
    }
    CHECK(on_the_counter && game.deaths == 0);
    game_free(&game);
}

static void test_the_game_in_the_kitchen_is_only_the_room(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_KITCHEN));
    CHECK(game.indoors && game.room == HOUSE_KITCHEN);
    CHECK(!game.has_goal && !game.generated && !game.single_stage);
    CHECK(game.map.cols == ROOM_KITCHEN_COLS);
    CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f, 3.5f * TILE_SIZE, 0.5f);
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 60; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && game.deaths == 0);
    game_free(&game);
}

void test_room_kitchen(void)
{
    test_the_room_is_as_wide_as_the_narrowest_screen_has_a_floor_and_a_start_at_the_left();
    test_the_scene_ends_at_the_cabinets_and_just_after_the_door();
    test_every_kind_of_the_kitchen_is_in_it_and_inside_it();
    test_the_counter_is_one_unbroken_shelf_over_a_walkable_floor_and_the_cabinets_are_only_painted();
    test_the_sink_is_flat_in_the_counter_top();
    test_the_wall_cabinets_are_one_run_to_the_pantry();
    test_the_things_on_the_counter_are_blocks_of_the_size_they_are_painted();
    test_the_tower_is_solid_from_the_floor_and_the_pantry_stands_behind_it();
    test_nothing_is_solid_where_no_furniture_is_painted();
    test_a_player_who_only_runs_and_jumps_gets_from_the_start_to_the_open_door();
    test_a_walker_goes_the_whole_floor_upright_and_is_stopped_by_the_tower();
    test_a_plain_jump_from_the_floor_goes_up_through_the_counter_and_stands_on_it();
    test_the_sink_is_walked_across_on_the_counter_line();
    test_the_counter_run_ends_at_the_right_where_he_drops_to_the_floor();
    test_walking_the_counter_is_not_held_back_by_its_own_slab();
    test_the_counter_is_reached_from_the_tower_too();
    test_the_game_in_the_kitchen_is_only_the_room();
}
