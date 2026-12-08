/*
 * test_room_upper_staircase.c - The Upper Staircase: what is in it, that nothing but the floor is solid (it has no platforms), where he
 *   starts, and that a player who only runs right reaches the dark doorway (see test_livingroom.c for the living room's, the model).
 */
#include "core/config.h"
#include "core/input.h"
#include "test.h"
#include "world/game.h"
#include "world/room_upper_staircase.h"
#include "world/tilemap.h"

#define FLOOR_ROW 12

static const RoomPiece *find_piece(int kind, int variant, int nth)
{
    int count;
    const RoomPiece *pieces = house_room_pieces(HOUSE_UPPER_STAIRCASE, &count);
    for (int i = 0; i < count; i++) {
        if (pieces[i].kind == kind && pieces[i].variant == variant && nth-- == 0) {
            return &pieces[i];
        }
    }
    return NULL;
}

static void test_the_landing_is_a_short_room_with_a_floor_and_a_start_at_the_left(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(room_upper_staircase()->cols == ROOM_UPPER_STAIRCASE_COLS && ROOM_UPPER_STAIRCASE_COLS == 20);
    CHECK(ROOM_UPPER_STAIRCASE_COLS * TILE_SIZE >= MIN_SCREEN_W);       /* narrower than a wide screen: the camera centres it */
    CHECK(house_room_load(HOUSE_UPPER_STAIRCASE, &map, &spawn));
    CHECK(map.cols == ROOM_UPPER_STAIRCASE_COLS && map.rows == SCREEN_H / TILE_SIZE);
    for (int col = 0; col < map.cols; col++) {
        CHECK(tilemap_is_solid(&map, col, FLOOR_ROW) && tilemap_is_solid(&map, col, FLOOR_ROW + 1));
        CHECK(!tilemap_is_solid(&map, col, 0));
    }
    /* He starts at the far left, a short way in from the wall, in front of the bedroom's open door. */
    CHECK_NEAR(spawn.x, 3.5f * TILE_SIZE, 0.01f);
    CHECK_NEAR(spawn.y, (float)(FLOOR_ROW * TILE_SIZE), 0.01f);
    const RoomPiece *bedroom = find_piece(UPPER_STAIRCASE_KIND_DOORWAY, 0, 0);
    const RoomPiece *last_switch = find_piece(ROOM_PLATE, 0, 1);
    CHECK(bedroom != NULL && last_switch != NULL);
    CHECK(spawn.x > (float)bedroom->x && spawn.x < (float)(bedroom->x + bedroom->w));
    CHECK(spawn.x < (float)(ROOM_UPPER_STAIRCASE_COLS * TILE_SIZE) / 4.0f);
    CHECK(bedroom->x >= TILE_SIZE);                                     /* a bit of wall at the left end */
    CHECK(last_switch->x + last_switch->w + TILE_SIZE <= ROOM_UPPER_STAIRCASE_COLS * TILE_SIZE);   /* and just after the last switch at the right end */
    CHECK(last_switch->x + last_switch->w + 2 * TILE_SIZE > ROOM_UPPER_STAIRCASE_COLS * TILE_SIZE);   /* but only a short bit */
    CHECK(find_piece(UPPER_STAIRCASE_KIND_DOORWAY, 1, 0) == NULL);      /* no second doorway: the scene is cut at the switch */
    tilemap_free(&map);
}

static void test_every_kind_of_the_room_is_used_and_inside_it(void)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_UPPER_STAIRCASE, &count);
    int seen[UPPER_STAIRCASE_KINDS] = { 0 };
    for (int i = 0; i < count; i++) {
        const RoomPiece *p = &pieces[i];
        if (p->kind >= ROOM_KIND_UPPER_STAIRCASE) {
            CHECK(p->kind - ROOM_KIND_UPPER_STAIRCASE < UPPER_STAIRCASE_KINDS);
            seen[p->kind - ROOM_KIND_UPPER_STAIRCASE]++;
        }
        CHECK(p->x >= 0 && p->y >= 0 && p->w > 0 && p->h > 0);
        CHECK(p->x + p->w <= ROOM_UPPER_STAIRCASE_COLS * TILE_SIZE && p->y + p->h <= SCREEN_H);
    }
    for (int kind = 0; kind < UPPER_STAIRCASE_KINDS; kind++) {
        CHECK(seen[kind] >= 1);
    }
    CHECK(pieces[0].kind == UPPER_STAIRCASE_KIND_WALL && pieces[1].kind == UPPER_STAIRCASE_KIND_CARPET);
    CHECK(pieces[0].w == ROOM_UPPER_STAIRCASE_COLS * TILE_SIZE && pieces[1].w == ROOM_UPPER_STAIRCASE_COLS * TILE_SIZE);   /* wall and carpet run to both edges */
    CHECK(seen[UPPER_STAIRCASE_KIND_PENDANTS - ROOM_KIND_UPPER_STAIRCASE] == 1);        /* one cluster of three lights */
    CHECK(seen[UPPER_STAIRCASE_KIND_DOORWAY - ROOM_KIND_UPPER_STAIRCASE] == 1);         /* only the bedroom's doorway */
}

/* Everything on the wall stands close to its neighbour (a few pixels of wall between them, never touching), the way out a short walk from the start. */
static void test_everything_stands_close_together_without_touching(void)
{
    const RoomPiece *wall[] = {
        find_piece(UPPER_STAIRCASE_KIND_DOORWAY, 0, 0), find_piece(UPPER_STAIRCASE_KIND_PICTURE, 0, 0),
        find_piece(ROOM_PLATE, 0, 0), find_piece(UPPER_STAIRCASE_KIND_DOOR, 0, 0),
        find_piece(ROOM_PLATE, 0, 1),
    };
    for (int i = 0; i < 5; i++) {
        CHECK(wall[i] != NULL);
    }
    for (int i = 0; i + 1 < 5 && wall[i] != NULL && wall[i + 1] != NULL; i++) {
        const int gap = wall[i + 1]->x - (wall[i]->x + wall[i]->w);
        CHECK(gap >= 6 && gap <= 16);
    }
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_UPPER_STAIRCASE, &map, &spawn));
    CHECK(wall[4] != NULL && wall[4]->x - (int)spawn.x < 260);     /* the walk from the start to the end of the room */
    tilemap_free(&map);
}

/* A flat landing: the floor is the only thing he can stand on (the doors, the picture and the lights are painted on the wall). */
static void test_nothing_but_the_floor_is_solid(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_UPPER_STAIRCASE, &map, &spawn));
    int solid = 0;
    for (int row = 0; row < FLOOR_ROW; row++) {
        for (int col = 0; col < map.cols; col++) {
            solid += tilemap_is_solid(&map, col, row) ? 1 : 0;
        }
    }
    CHECK(solid == 0);
    tilemap_free(&map);
}

/* The simplest player there is: only runs right, never jumps. There is nothing to jump. The way out is the right end of the room, by the last switch. */
static void test_a_player_who_only_runs_right_gets_from_the_bedroom_door_to_the_end_by_the_switch(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_UPPER_STAIRCASE));
    const RoomPiece *last_switch = find_piece(ROOM_PLATE, 0, 1);
    CHECK(last_switch != NULL);

    Input input = { 0, 0, 0 };
    int ticks = 0;
    while (ticks < 40 * TICKS_PER_SECOND && game.player.body.pos.x < (float)last_switch->x) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
        CHECK(game.player.on_ground);                                   /* never leaves the floor */
        ticks++;
    }
    CHECK(game.player.body.pos.x >= (float)last_switch->x);             /* he reached the switch at the end */
    CHECK(ticks < 5 * TICKS_PER_SECOND);                                /* a short walk: the room is only 320 px */
    /* Going on right he stops at the end wall: he cannot leave the room or fall out of it. */
    for (int i = 0; i < 2 * TICKS_PER_SECOND; i++) {
        input_update(&input, BUTTON_RIGHT);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && game.deaths == 0);
    CHECK(game.player.body.pos.x + game.player.body.size.x <= (float)(ROOM_UPPER_STAIRCASE_COLS * TILE_SIZE));
    CHECK(game.player.body.pos.x + game.player.body.size.x > (float)(last_switch->x + last_switch->w));
    game_free(&game);
}

static void test_the_game_on_the_landing_is_only_the_room(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_UPPER_STAIRCASE));
    CHECK(game.indoors && !game.has_goal && !game.generated);
    CHECK(game.map.cols == ROOM_UPPER_STAIRCASE_COLS);
    Input input = { 0, 0, 0 };
    for (int i = 0; i < 60; i++) {
        input_update(&input, 0);
        game_update(&game, &input);
    }
    CHECK(game.player.on_ground && game.deaths == 0);
    CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f, 3.5f * TILE_SIZE, 0.5f);
    game_free(&game);
}

void test_room_upper_staircase(void)
{
    test_the_landing_is_a_short_room_with_a_floor_and_a_start_at_the_left();
    test_every_kind_of_the_room_is_used_and_inside_it();
    test_everything_stands_close_together_without_touching();
    test_nothing_but_the_floor_is_solid();
    test_a_player_who_only_runs_right_gets_from_the_bedroom_door_to_the_end_by_the_switch();
    test_the_game_on_the_landing_is_only_the_room();
}
