/*
 * test_livingroom.c - The living room: what is in it, that what he can stand on is where the
 * furniture is painted, and that a player who only runs and jumps can cross it to the door.
 */
#include <math.h>

#include "core/config.h"
#include "core/input.h"
#include "test.h"
#include "world/game.h"
#include "world/livingroom.h"
#include "world/tilemap.h"

#define ROOM_W (LIVING_ROOM_COLS * TILE_SIZE)
#define FLOOR_ROW 12

static const RoomPiece *find_piece(RoomPieceKind kind, int variant, int nth)
{
    int count;
    const RoomPiece *pieces = house_room_pieces(HOUSE_LIVING_ROOM, &count);
    for (int i = 0; i < count; i++) {
        if (pieces[i].kind == (int)kind && pieces[i].variant == variant && nth-- == 0) {
            return &pieces[i];
        }
    }
    return NULL;
}

static void test_the_room_fills_the_widest_screen_and_has_a_floor(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_LIVING_ROOM, &map, &spawn));
    CHECK(map.cols == LIVING_ROOM_COLS && map.rows == SCREEN_H / TILE_SIZE);
    CHECK(map.cols * TILE_SIZE >= MAX_SCREEN_W);
    for (int col = 0; col < map.cols; col++) {
        CHECK(tilemap_is_solid(&map, col, FLOOR_ROW) && tilemap_is_solid(&map, col, FLOOR_ROW + 1));
        CHECK(!tilemap_is_solid(&map, col, 0));             /* nothing hangs from the ceiling */
    }
    CHECK_NEAR(spawn.x, 5.5f * TILE_SIZE, 0.01f);           /* in the open, by the window */
    CHECK_NEAR(spawn.y, (float)(FLOOR_ROW * TILE_SIZE), 0.01f);
    tilemap_free(&map);
}

static void test_loading_with_nowhere_to_put_it_changes_nothing(void)
{
    TileMap map;
    Vec2 spawn = { 1.0f, 2.0f };
    CHECK(!house_room_load(HOUSE_LIVING_ROOM, NULL, &spawn));
    CHECK(!house_room_load(HOUSE_LIVING_ROOM, &map, NULL));
    CHECK(spawn.x == 1.0f && spawn.y == 2.0f);
}

static void test_every_kind_of_piece_is_in_the_room_and_inside_it(void)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_LIVING_ROOM, &count);
    CHECK(pieces != NULL && count > ROOM_PIECE_COUNT);
    CHECK(house_room_pieces(HOUSE_LIVING_ROOM, NULL) == pieces);              /* a caller that does not want the count */

    int seen[ROOM_PIECE_COUNT] = { 0 };
    for (int i = 0; i < count; i++) {
        const RoomPiece *p = &pieces[i];
        CHECK(p->kind >= 0 && p->kind < ROOM_PIECE_COUNT);
        seen[p->kind]++;
        CHECK(p->x >= 0 && p->y >= 0 && p->w > 0 && p->h > 0);
        CHECK(p->x + p->w <= ROOM_W && p->y + p->h <= SCREEN_H);
    }
    for (int kind = 0; kind < ROOM_PIECE_COUNT; kind++) {
        CHECK(seen[kind] >= 1);
    }
    /* Back to front: the wall, then the floor, then everything that stands on them. */
    CHECK(pieces[0].kind == ROOM_WALL && pieces[1].kind == ROOM_FLOOR);
    CHECK(pieces[0].w == ROOM_W && pieces[1].w == ROOM_W);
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

static void test_what_he_stands_on_is_where_the_furniture_is_painted(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_LIVING_ROOM, &map, &spawn));

    /* The sofa: a slab 2 tiles tall under its seat; its back (the piece's top) is only painted. */
    const RoomPiece *sofa = find_piece(ROOM_SOFA, 0, 0);
    CHECK(sofa != NULL);
    CHECK(solid_box(&map, sofa->x / TILE_SIZE, 10, sofa->w / TILE_SIZE, 2, true));
    CHECK(solid_box(&map, sofa->x / TILE_SIZE, 0, sofa->w / TILE_SIZE, 10, false));
    CHECK(sofa->y + sofa->h == FLOOR_ROW * TILE_SIZE);

    /* The basket. */
    const RoomPiece *basket = find_piece(ROOM_BASKET, 0, 0);
    CHECK(basket != NULL);
    CHECK(solid_box(&map, basket->x / TILE_SIZE, 10, basket->w / TILE_SIZE, 2, true));

    /* The presents: each one is as many solid tiles as it is painted. */
    for (int nth = 0; nth < 3; nth++) {
        const RoomPiece *gift = find_piece(ROOM_GIFT, nth, 0);
        CHECK(gift != NULL);
        CHECK(solid_box(&map, gift->x / TILE_SIZE, gift->y / TILE_SIZE, gift->w / TILE_SIZE,
                        gift->h / TILE_SIZE, true));
    }

    /* The table: a beam of tiles at its top (2 tiles up), 1 tile of leg room under it (he ducks). The dining
     * set stands on the floor strip, 8 px below the line he walks on (see livingroom.c). */
    const RoomPiece *table = find_piece(ROOM_TABLE, 0, 0);
    CHECK(table != NULL);
    CHECK(solid_box(&map, table->x / TILE_SIZE, table->y / TILE_SIZE, table->w / TILE_SIZE, 1, true));
    CHECK(table->y / TILE_SIZE == FLOOR_ROW - 2);
    CHECK(solid_box(&map, table->x / TILE_SIZE, table->y / TILE_SIZE + 1, table->w / TILE_SIZE, 1, false));
    CHECK(table->y + table->h == FLOOR_ROW * TILE_SIZE + 8);

    /* The chairs at its ends: a seat 1 tile up, a block he can stand on and cannot walk through. */
    for (int side = 0; side < 2; side++) {
        const RoomPiece *chair = find_piece(ROOM_CHAIR_SIDE, side, 0);
        CHECK(chair != NULL);
        CHECK(solid_box(&map, chair->x / TILE_SIZE, FLOOR_ROW - 1, chair->w / TILE_SIZE, 1, true));
        CHECK(solid_box(&map, chair->x / TILE_SIZE, FLOOR_ROW - 2, chair->w / TILE_SIZE, 1, false));
        CHECK(chair->y + chair->h == FLOOR_ROW * TILE_SIZE + 8);
        CHECK(chair->x + chair->w == table->x || chair->x == table->x + table->w);
    }
    tilemap_free(&map);
}

/* The simplest player there is: runs right and jumps whenever something blocks him. */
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
    const bool blocked = tilemap_is_solid(&game->map, ahead, feet_row - 1) ||
                         tilemap_is_solid(&game->map, ahead, feet_row - 2);
    return blocked ? buttons | BUTTON_JUMP : buttons;
}

static void test_a_player_who_only_runs_and_jumps_gets_from_the_window_to_the_door(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_LIVING_ROOM));
    const RoomPiece *door = find_piece(ROOM_DOOR, 0, 0);
    CHECK(door != NULL);

    Input input = { 0, 0, 0 };
    int ticks = 0;
    while (ticks < 40 * TICKS_PER_SECOND && game.player.body.pos.x < (float)(door->x + door->w * 3 / 4)) {
        input_update(&input, bot_buttons(&game));
        game_update(&game, &input);
        ticks++;
    }
    CHECK(game.player.body.pos.x >= (float)(door->x + door->w * 3 / 4));    /* he reached the right-hand leaf of the doors */
    CHECK(game.deaths == 0);
    CHECK(ticks < 30 * TICKS_PER_SECOND);                               /* without losing his way */
    game_free(&game);
}

static void test_the_game_in_the_living_room_is_only_the_room(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_LIVING_ROOM));
    CHECK(game.indoors);
    CHECK(!game.has_goal && !game.generated && !game.single_stage);
    CHECK(game.map.cols == LIVING_ROOM_COLS);
    CHECK(game.view_w == 480);
    CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f, 5.5f * TILE_SIZE, 0.5f);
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

    CHECK(!game_init_room(NULL, 480, HOUSE_LIVING_ROOM));
}

void test_livingroom(void)
{
    test_the_room_fills_the_widest_screen_and_has_a_floor();
    test_loading_with_nowhere_to_put_it_changes_nothing();
    test_every_kind_of_piece_is_in_the_room_and_inside_it();
    test_what_he_stands_on_is_where_the_furniture_is_painted();
    test_a_player_who_only_runs_and_jumps_gets_from_the_window_to_the_door();
    test_the_game_in_the_living_room_is_only_the_room();
}
