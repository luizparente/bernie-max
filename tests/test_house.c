/*
 * test_house.c - The house: every room is there, can be found by its key, loads, and is sound (the same checks for each:
 * a floor, a start, pieces inside the room). What is particular to a room is in test_room_<name>.c.
 */
#include <string.h>

#include "core/config.h"
#include "test.h"
#include "world/house.h"

static void test_every_room_is_in_the_house_and_can_be_found_by_its_key(void)
{
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        const RoomDef *def = house_room((HouseRoom)room);
        CHECK(def != NULL);
        if (def == NULL) {
            continue;
        }
        HouseRoom found = HOUSE_ROOM_COUNT;
        CHECK(house_room_find(def->key, &found) && found == (HouseRoom)room);
        CHECK(def->name != NULL && strlen(def->name) > 0);
        for (int other = 0; other < room; other++) {
            CHECK(strcmp(def->key, house_room((HouseRoom)other)->key) != 0);
        }
    }
    CHECK(house_room((HouseRoom)-1) == NULL && house_room(HOUSE_ROOM_COUNT) == NULL);
}

static void test_a_room_that_is_not_there_is_not_found(void)
{
    HouseRoom room = HOUSE_KITCHEN;
    CHECK(!house_room_find("the-garage", &room) && room == HOUSE_KITCHEN);
    CHECK(!house_room_find(NULL, &room) && !house_room_find("kitchen", NULL));
    CHECK(house_room_pieces(HOUSE_ROOM_COUNT, NULL) == NULL);
    int count = 99;
    CHECK(house_room_pieces(HOUSE_ROOM_COUNT, &count) == NULL && count == 0);
}

static void test_every_room_loads_with_a_floor_and_a_start(void)
{
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        const RoomDef *def = house_room((HouseRoom)room);
        TileMap map;
        Vec2 spawn;
        CHECK(house_room_load((HouseRoom)room, &map, &spawn));
        CHECK(map.cols == def->cols && map.rows == SCREEN_H / TILE_SIZE);
        CHECK(map.cols * TILE_SIZE >= MIN_SCREEN_W);        /* at least the narrowest screen; a room narrower than the screen is centred */
        CHECK(def->row_count == SCREEN_H / TILE_SIZE);
        bool floor_everywhere = true;
        for (int col = 0; col < map.cols; col++) {
            floor_everywhere = floor_everywhere && tilemap_is_solid(&map, col, map.rows - 1);
        }
        CHECK(floor_everywhere);
        CHECK(spawn.x > 0.0f && spawn.x < (float)(map.cols * TILE_SIZE));
        CHECK(!tilemap_is_solid(&map, (int)(spawn.x / (float)TILE_SIZE), (int)(spawn.y / (float)TILE_SIZE) - 1));
        tilemap_free(&map);
    }
}

static void test_every_piece_is_inside_its_room_and_drawn_no_bigger_than_designed(void)
{
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        const RoomDef *def = house_room((HouseRoom)room);
        int count = 0;
        const RoomPiece *pieces = house_room_pieces((HouseRoom)room, &count);
        CHECK(pieces == def->pieces && count == def->piece_count && count > 0);
        CHECK(house_room_pieces((HouseRoom)room, NULL) == pieces);     /* a caller that does not want the count */
        for (int i = 0; i < count; i++) {
            const RoomPiece *piece = &pieces[i];
            CHECK(piece->w > 0 && piece->h > 0 && piece->dw >= piece->w && piece->dh >= piece->h);
            CHECK(piece->x >= 0 && piece->x + piece->w <= def->cols * TILE_SIZE);
            CHECK(piece->y >= 0 && piece->y + piece->h <= SCREEN_H);
            /* a shared kind, or one of this room's own range, and no other room's */
            CHECK(piece->kind >= 0 && piece->kind < ROOM_PIECE_COUNT ? true
                  : piece->kind / ROOM_KIND_STRIDE == (room == HOUSE_LIVING_ROOM ? -1 : room));
        }
    }
}

static void test_loading_a_room_with_nowhere_to_put_it_changes_nothing(void)
{
    TileMap map;
    Vec2 spawn = { 1.0f, 2.0f };
    CHECK(!house_room_load(HOUSE_KITCHEN, NULL, &spawn));
    CHECK(!house_room_load(HOUSE_KITCHEN, &map, NULL));
    CHECK(!house_room_load(HOUSE_ROOM_COUNT, &map, &spawn));
    CHECK(spawn.x == 1.0f && spawn.y == 2.0f);
}

void test_house(void)
{
    test_every_room_is_in_the_house_and_can_be_found_by_its_key();
    test_a_room_that_is_not_there_is_not_found();
    test_every_room_loads_with_a_floor_and_a_start();
    test_every_piece_is_inside_its_room_and_drawn_no_bigger_than_designed();
    test_loading_a_room_with_nowhere_to_put_it_changes_nothing();
}
