/*
 * test_room_bedroom.c - The Bedroom: what is in it, that what he stands on is where it is painted, that what stands
 *   on something stands on it, and that a player who only runs and jumps can cross it from the door to the window
 *   (see test_livingroom.c for the living room's, the model).
 */
#include <math.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "test.h"
#include "world/game.h"
#include "world/room_bedroom.h"
#include "world/tilemap.h"

#define FLOOR_ROW 12

static const RoomPiece *find_piece(BedroomKind kind, int variant, int nth)
{
    int count;
    const RoomPiece *pieces = house_room_pieces(HOUSE_BEDROOM, &count);
    for (int i = 0; i < count; i++) {
        if (pieces[i].kind == (int)kind && pieces[i].variant == variant && nth-- == 0) {
            return &pieces[i];
        }
    }
    return NULL;
}

/* Whether every tile of the box (col, row, cols x rows) is `solid`. */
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

static void test_the_room_fills_the_narrowest_screen_and_has_a_floor(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_BEDROOM, &map, &spawn));
    CHECK(map.cols == ROOM_BEDROOM_COLS && map.rows == SCREEN_H / TILE_SIZE);
    CHECK(map.cols * TILE_SIZE >= MIN_SCREEN_W);
    for (int col = 0; col < map.cols; col++) {
        CHECK(tilemap_is_solid(&map, col, FLOOR_ROW) && tilemap_is_solid(&map, col, FLOOR_ROW + 1));
        CHECK(!tilemap_is_solid(&map, col, 0));                 /* nothing hangs from the ceiling */
    }
    CHECK_NEAR(spawn.x, 10.5f * TILE_SIZE, 0.01f);              /* in the open, by the door */
    CHECK_NEAR(spawn.y, (float)(FLOOR_ROW * TILE_SIZE), 0.01f);
    CHECK(spawn.x < (float)find_piece(BEDROOM_CRIB, 0, 0)->x);  /* and the crib is the first thing on his way */
    tilemap_free(&map);
}

/* Every kind of the room's range is in it (a painter is only worth having if something uses it), each variant too. */
static void test_every_kind_and_look_of_piece_is_used(void)
{
    for (int kind = BEDROOM_WALL; kind < BEDROOM_KIND_COUNT; kind++) {
        CHECK(find_piece((BedroomKind)kind, 0, 0) != NULL);
    }
    CHECK(find_piece(BEDROOM_DOOR, 1, 0) != NULL);              /* the double door's second leaf */
    CHECK(find_piece(BEDROOM_PILLOW, 0, 0) != NULL && find_piece(BEDROOM_PILLOW, 1, 0) != NULL &&
          find_piece(BEDROOM_PILLOW, 2, 0) != NULL);
    for (int look = 0; look < 5; look++) {
        CHECK(find_piece(BEDROOM_ORNAMENT, look, 0) != NULL);
    }
    CHECK(find_piece(BEDROOM_ORNAMENT, 3, 1) != NULL);          /* a lamp on the shelf, and one on the table */
    CHECK(find_piece(BEDROOM_WALL, 0, 1) == NULL && find_piece(BEDROOM_BED, 0, 1) == NULL);     /* one of each */
}

static void test_what_he_stands_on_is_where_the_furniture_is_painted(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_BEDROOM, &map, &spawn));

    /* The crib: its rail (8 px down its box) is 2 tiles up, solid right down to the floor. */
    const RoomPiece *crib = find_piece(BEDROOM_CRIB, 0, 0);
    CHECK(crib != NULL);
    CHECK(solid_box(&map, crib->x / TILE_SIZE, FLOOR_ROW - 2, crib->w / TILE_SIZE, 2, true));
    CHECK(solid_box(&map, crib->x / TILE_SIZE, 0, crib->w / TILE_SIZE, FLOOR_ROW - 2, false));
    CHECK(crib->y + 8 == (FLOOR_ROW - 2) * TILE_SIZE && crib->y + crib->h == FLOOR_ROW * TILE_SIZE);

    /* The bed: the mattress's top is the box's top, 2 tiles up, the plinth under it the second tile. The crib stands against it. */
    const RoomPiece *bed = find_piece(BEDROOM_BED, 0, 0);
    CHECK(bed != NULL);
    CHECK(solid_box(&map, bed->x / TILE_SIZE, FLOOR_ROW - 2, bed->w / TILE_SIZE, 2, true));
    CHECK(solid_box(&map, bed->x / TILE_SIZE, 8, bed->w / TILE_SIZE, 2, false));     /* (the shelf is row 7) */
    CHECK(bed->y == (FLOOR_ROW - 2) * TILE_SIZE && bed->y + bed->h == FLOOR_ROW * TILE_SIZE);
    CHECK(crib->x + crib->w == bed->x);

    /* The headboard stands on the mattress, no wider than the bed: painted, not solid. */
    const RoomPiece *head = find_piece(BEDROOM_HEADBOARD, 0, 0);
    CHECK(head != NULL && head->y + head->h == bed->y && head->x == bed->x && head->w == bed->w);

    /* The bedside table: 3 tiles up, against the bed. */
    const RoomPiece *table = find_piece(BEDROOM_TABLE, 0, 0);
    CHECK(table != NULL);
    CHECK(solid_box(&map, table->x / TILE_SIZE, FLOOR_ROW - 3, table->w / TILE_SIZE, 3, true));
    CHECK(solid_box(&map, table->x / TILE_SIZE, 0, table->w / TILE_SIZE, FLOOR_ROW - 3, false));
    CHECK(table->y == (FLOOR_ROW - 3) * TILE_SIZE && table->y + table->h == FLOOR_ROW * TILE_SIZE);
    CHECK(bed->x + bed->w == table->x);

    /* The window hangs on the wall: nothing under it or in front of it is solid, and it runs down to the floor (its curtains do). */
    const RoomPiece *window = find_piece(BEDROOM_WINDOW, 0, 0);
    CHECK(window != NULL);
    CHECK(window->y + window->h == FLOOR_ROW * TILE_SIZE);
    CHECK(solid_box(&map, window->x / TILE_SIZE, 0, window->w / TILE_SIZE, FLOOR_ROW, false));
    CHECK(table->x + table->w == window->x);
    CHECK(BEDROOM_EXIT_X > window->x && BEDROOM_EXIT_X < window->x + window->w);        /* the exit is in front of it */
    CHECK(window->x + window->w + 3 * TILE_SIZE <= map.cols * TILE_SIZE);                /* the room ends soon after */
    CHECK(window->x + window->w + 4 * TILE_SIZE >= map.cols * TILE_SIZE);

    /* The double door: two leaves, one each side of the doorway, 40 px wide, and the crib begins about 50 px after the right one. */
    const RoomPiece *doorway = find_piece(BEDROOM_DOORWAY, 0, 0);
    const RoomPiece *right_leaf = find_piece(BEDROOM_DOOR, 0, 0);
    const RoomPiece *left_leaf = find_piece(BEDROOM_DOOR, 1, 0);
    CHECK(doorway != NULL && right_leaf != NULL && left_leaf != NULL);
    CHECK(find_piece(BEDROOM_DOOR, 0, 1) == NULL && find_piece(BEDROOM_DOOR, 1, 1) == NULL);     /* exactly two */
    CHECK(left_leaf->x < doorway->x && right_leaf->x + right_leaf->w > doorway->x + doorway->w);
    CHECK(left_leaf->w == right_leaf->w && left_leaf->y == right_leaf->y && left_leaf->h == right_leaf->h);
    CHECK(left_leaf->x + left_leaf->w - doorway->x == doorway->x + doorway->w - right_leaf->x);     /* symmetric about the doorway */
    CHECK(left_leaf->x > 0 && left_leaf->x < 40);                                                   /* a short bit of wall to its left */
    const int gap = crib->x - (right_leaf->x + right_leaf->w);
    CHECK(gap >= 40 && gap <= 60);

    /* The shelf: one row of tiles, 5 up, over the bed, clear of the table by 2 tiles, and tall enough over the mattress to walk under. */
    const RoomPiece *shelf = find_piece(BEDROOM_SHELF, 0, 0);
    CHECK(shelf != NULL);
    CHECK(solid_box(&map, shelf->x / TILE_SIZE, FLOOR_ROW - 5, shelf->w / TILE_SIZE, 1, true));
    CHECK(solid_box(&map, shelf->x / TILE_SIZE, FLOOR_ROW - 4, shelf->w / TILE_SIZE, 2, false));     /* a gap down to the mattress */
    CHECK(shelf->y == (FLOOR_ROW - 5) * TILE_SIZE && shelf->h == TILE_SIZE);
    CHECK(shelf->x >= bed->x && shelf->x + shelf->w <= bed->x + bed->w);
    CHECK(table->x - (shelf->x + shelf->w) == 2 * TILE_SIZE);
    CHECK((float)(bed->y - (shelf->y + shelf->h)) > PLAYER_HEIGHT - 1.0f - (float)TILE_SIZE);   /* he walks under it... */
    CHECK((float)(bed->y - (shelf->y + shelf->h)) < (float)TILE_SIZE * 2.5f);                 /* ...but it is no taller than he needs */

    /* Nothing else is solid but the floor: every solid tile above it is one of the furniture counted above. */
    int solid = 0;
    for (int row = 0; row < FLOOR_ROW; row++) {
        for (int col = 0; col < map.cols; col++) {
            solid += tilemap_is_solid(&map, col, row) ? 1 : 0;
        }
    }
    CHECK(solid == (crib->w + bed->w) / TILE_SIZE * 2 + table->w / TILE_SIZE * 3 + shelf->w / TILE_SIZE);
    tilemap_free(&map);
}

/* What stands on something stands on it: the pillows on the mattress, the ornaments on the shelf or the table. */
static void test_what_stands_on_the_furniture_stands_on_it(void)
{
    const RoomPiece *bed = find_piece(BEDROOM_BED, 0, 0);
    const RoomPiece *shelf = find_piece(BEDROOM_SHELF, 0, 0);
    const RoomPiece *table = find_piece(BEDROOM_TABLE, 0, 0);
    CHECK(bed != NULL && shelf != NULL && table != NULL);
    for (int look = 0; look < 3; look++) {
        const RoomPiece *pillow = find_piece(BEDROOM_PILLOW, look, 0);
        CHECK(pillow != NULL);
        CHECK(pillow->y + pillow->h == bed->y);
        CHECK(pillow->x >= bed->x && pillow->x + pillow->w <= bed->x + bed->w);
    }
    int on_the_shelf = 0;
    int on_the_table = 0;
    for (int look = 0; look < 5; look++) {
        for (int nth = 0; nth < 2; nth++) {
            const RoomPiece *thing = find_piece(BEDROOM_ORNAMENT, look, nth);
            if (thing == NULL) {
                continue;
            }
            const bool shelf_x = thing->x >= shelf->x && thing->x + thing->w <= shelf->x + shelf->w;
            const bool table_x = thing->x >= table->x && thing->x + thing->w <= table->x + table->w;
            CHECK((shelf_x && thing->y + thing->h == shelf->y) || (table_x && thing->y + thing->h == table->y));
            on_the_shelf += shelf_x ? 1 : 0;
            on_the_table += table_x ? 1 : 0;
        }
    }
    CHECK(on_the_shelf == 4 && on_the_table == 2);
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

static float feet_y(const Game *game)
{
    return game->player.body.pos.y + game->player.body.size.y;
}

static float centre_x(const Game *game)
{
    return game->player.body.pos.x + game->player.body.size.x / 2.0f;
}

static void test_a_player_who_only_runs_and_jumps_gets_from_the_door_to_the_window(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_BEDROOM));
    Input input = { 0, 0, 0 };
    int ticks = 0;
    bool on_crib = false;
    while (ticks < 40 * TICKS_PER_SECOND && !(game.player.on_ground && centre_x(&game) >= (float)BEDROOM_EXIT_X)) {
        input_update(&input, bot_buttons(&game));
        game_update(&game, &input);
        ticks++;
        on_crib = on_crib || (game.player.on_ground && feet_y(&game) == (float)((FLOOR_ROW - 2) * TILE_SIZE));
    }
    CHECK(game.player.on_ground && centre_x(&game) >= (float)BEDROOM_EXIT_X);
    CHECK_NEAR(feet_y(&game), (float)(FLOOR_ROW * TILE_SIZE), 0.01f);   /* on the floor in front of the window... */
    CHECK(on_crib);                                                     /* ...by way of the crib and the bed (the table he clears or climbs) */
    CHECK(game.deaths == 0);
    CHECK(ticks < 25 * TICKS_PER_SECOND);                               /* without losing his way */
    game_free(&game);
}

/* The shelf is an optional ledge: from the table, one jump to the left puts him on its end. */
static void test_he_can_jump_from_the_table_onto_the_shelf(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_BEDROOM));
    const RoomPiece *table = find_piece(BEDROOM_TABLE, 0, 0);
    const RoomPiece *shelf = find_piece(BEDROOM_SHELF, 0, 0);
    CHECK(table != NULL && shelf != NULL);
    game.player.body.pos.x = (float)table->x + 2.0f;                    /* on the table, at its left edge */
    game.player.body.pos.y = (float)table->y - game.player.body.size.y;
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 4; i++) {                                       /* let him settle on it */
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && feet_y(&game) == (float)table->y);
    bool up = false;
    for (int i = 0; i < 90 && !up; i++) {
        input_update(&input, BUTTON_LEFT | (i < 22 ? BUTTON_JUMP : 0u));
        game_update(&game, &input);
        up = game.player.on_ground && feet_y(&game) == (float)shelf->y;
    }
    CHECK(up);
    CHECK(centre_x(&game) >= (float)shelf->x && centre_x(&game) <= (float)(shelf->x + shelf->w));
    game_free(&game);
}

/* The table is the step between the bed and the floor by the window: walking off its right edge lands him there. */
static void test_he_steps_off_the_table_to_the_floor_by_the_window(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_BEDROOM));
    const RoomPiece *table = find_piece(BEDROOM_TABLE, 0, 0);
    CHECK(table != NULL);
    game.player.body.pos.x = (float)table->x + 6.0f;
    game.player.body.pos.y = (float)table->y - game.player.body.size.y;
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 4; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && feet_y(&game) == (float)table->y);
    for (int i = 0; i < 60; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && feet_y(&game) == (float)(FLOOR_ROW * TILE_SIZE));
    CHECK(centre_x(&game) > (float)(table->x + table->w));
    game_free(&game);
}

/* He can walk along the mattress under the shelf, from the crib to the table, without ever touching it. */
static void test_he_walks_under_the_shelf(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_BEDROOM));
    const RoomPiece *bed = find_piece(BEDROOM_BED, 0, 0);
    CHECK(bed != NULL);
    game.player.body.pos.x = (float)bed->x + 2.0f;
    game.player.body.pos.y = (float)bed->y - game.player.body.size.y;
    game.player.body.vel = (Vec2){ 0.0f, 0.0f };
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 3 * TICKS_PER_SECOND && centre_x(&game) < (float)(bed->x + bed->w - 20); i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
    }
    CHECK(centre_x(&game) >= (float)(bed->x + bed->w - 20));
    CHECK(game.player.on_ground && feet_y(&game) == (float)bed->y);
    game_free(&game);
}

void test_room_bedroom(void)
{
    test_the_room_fills_the_narrowest_screen_and_has_a_floor();
    test_every_kind_and_look_of_piece_is_used();
    test_what_he_stands_on_is_where_the_furniture_is_painted();
    test_what_stands_on_the_furniture_stands_on_it();
    test_a_player_who_only_runs_and_jumps_gets_from_the_door_to_the_window();
    test_he_can_jump_from_the_table_onto_the_shelf();
    test_he_walks_under_the_shelf();
    test_he_steps_off_the_table_to_the_floor_by_the_window();
}
