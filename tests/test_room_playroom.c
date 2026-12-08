/*
 * test_room_playroom.c - The Playroom: what is in it, that what he stands on is where it is painted (and nothing else is
 *   solid), that every step is one he can jump and that none hangs in the air, and that a player who only runs and jumps can
 *   cross it from the start to the door (see test_livingroom.c for the living room's, the model).
 */
#include <math.h>

#include "core/config.h"
#include "core/input.h"
#include "test.h"
#include "world/game.h"
#include "world/room_playroom.h"
#include "world/tilemap.h"

#define ROOM_W (ROOM_PLAYROOM_COLS * TILE_SIZE)
#define FLOOR_ROW 12

static const RoomPiece *find_piece(int kind)
{
    int count;
    const RoomPiece *pieces = house_room_pieces(HOUSE_PLAYROOM, &count);
    for (int i = 0; i < count; i++) {
        if (pieces[i].kind == kind) {
            return &pieces[i];
        }
    }
    return NULL;
}

static void test_the_room_fills_the_widest_screen_and_has_a_carpet(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_PLAYROOM, &map, &spawn));
    CHECK(room_playroom()->cols == ROOM_PLAYROOM_COLS && map.cols == ROOM_PLAYROOM_COLS && map.rows == SCREEN_H / TILE_SIZE);
    CHECK(map.cols * TILE_SIZE >= MAX_SCREEN_W);
    for (int col = 0; col < map.cols; col++) {
        CHECK(tilemap_is_solid(&map, col, FLOOR_ROW) && tilemap_is_solid(&map, col, FLOOR_ROW + 1));
        CHECK(!tilemap_is_solid(&map, col, 0));                 /* nothing hangs from the ceiling */
    }
    CHECK_NEAR(spawn.x, 5.5f * TILE_SIZE, 0.01f);               /* in the open, before the first toy */
    CHECK_NEAR(spawn.y, (float)(FLOOR_ROW * TILE_SIZE), 0.01f);
    tilemap_free(&map);
}

static void test_every_kind_of_piece_is_in_the_room_and_inside_it(void)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_PLAYROOM, &count);
    int seen[PLAYROOM_KIND_COUNT - ROOM_KIND_PLAYROOM] = { 0 };
    for (int i = 0; i < count; i++) {
        const RoomPiece *p = &pieces[i];
        if (p->kind >= ROOM_KIND_PLAYROOM) {
            CHECK(p->kind < PLAYROOM_KIND_COUNT);
            seen[p->kind - ROOM_KIND_PLAYROOM]++;
        }
        CHECK(p->x >= 0 && p->y >= 0 && p->x + p->w <= ROOM_W && p->y + p->h <= SCREEN_H);
    }
    for (int kind = 0; kind < PLAYROOM_KIND_COUNT - ROOM_KIND_PLAYROOM; kind++) {
        CHECK(seen[kind] >= 1);
    }
    CHECK(pieces[0].kind == PLAYROOM_WALL && pieces[1].kind == PLAYROOM_FLOOR);     /* back to front */
    CHECK(pieces[0].w == ROOM_W && pieces[1].w == ROOM_W);
}

/* One solid thing: the piece that is painted there and the blocks (in tiles) that are its solid part. */
typedef struct Solid {
    int kind;
    int col;
    int row;
    int cols;
    int rows;
} Solid;

static const Solid k_solids[] = {
    { PLAYROOM_TRUCK, 9, 11, 3, 1 },
    { PLAYROOM_KITCHEN, 19, 10, 3, 2 },         /* the counter */
    { PLAYROOM_KITCHEN, 22, 9, 2, 3 },          /* and the tall unit */
    { PLAYROOM_PIANO, 26, 10, 3, 2 },
    { PLAYROOM_DOLLHOUSE, 31, 10, 4, 2 },
    { PLAYROOM_ROBOT, 37, 10, 1, 2 },
    { PLAYROOM_CUBBY, 39, 10, 10, 2 },
    { PLAYROOM_PLUSH, 40, 9, 2, 1 },            /* the pile, on the unit */
    { PLAYROOM_TUB, 45, 9, 3, 1 },              /* the tub, on the unit */
};

/* Rows between the ceiling and the carpet where a block is solid. */
static int solid_count(const TileMap *map)
{
    int n = 0;
    for (int row = 0; row < FLOOR_ROW; row++) {
        for (int col = 0; col < map->cols; col++) {
            n += tilemap_is_solid(map, col, row) ? 1 : 0;
        }
    }
    return n;
}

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

static void test_what_he_stands_on_is_where_the_furniture_is_painted_and_nothing_else(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_PLAYROOM, &map, &spawn));
    int blocks = 0;
    for (int i = 0; i < (int)(sizeof k_solids / sizeof k_solids[0]); i++) {
        const Solid *s = &k_solids[i];
        const RoomPiece *piece = find_piece(s->kind);
        CHECK(piece != NULL);
        CHECK(solid_box(&map, s->col, s->row, s->cols, s->rows, true));
        /* the painted piece covers the solid part and ends on the carpet or on what it stands on */
        CHECK(piece->x <= s->col * TILE_SIZE && piece->x + piece->w >= (s->col + s->cols) * TILE_SIZE);
        CHECK(piece->y <= s->row * TILE_SIZE && piece->y + piece->h >= (s->row + s->rows) * TILE_SIZE);
        blocks += s->cols * s->rows;
    }
    /* the blocks: a pyramid of six, 1, 2 and 3 rows rising to the right */
    const RoomPiece *pyramid = find_piece(PLAYROOM_BLOCKS);
    CHECK(pyramid != NULL && pyramid->x == 14 * TILE_SIZE && pyramid->y + pyramid->h == FLOOR_ROW * TILE_SIZE);
    CHECK(solid_box(&map, 14, 11, 3, 1, true) && solid_box(&map, 15, 10, 2, 1, true) && solid_box(&map, 16, 9, 1, 1, true));
    CHECK(solid_box(&map, 14, 10, 1, 1, false) && solid_box(&map, 14, 9, 2, 1, false));
    blocks += 6;
    /* the kitchen's counter is lower than its tall unit; the plush and tub stand on the unit, 1 tile above its top */
    CHECK(solid_box(&map, 19, 9, 3, 1, false) && solid_box(&map, 22, 8, 2, 1, false));
    CHECK(solid_box(&map, 39, 9, 1, 1, false) && solid_box(&map, 42, 9, 3, 1, false) && solid_box(&map, 48, 9, 1, 1, false));
    /* and nothing else is solid above the carpet */
    CHECK(solid_count(&map) == blocks);
    tilemap_free(&map);
}

static void test_nothing_hangs_in_the_air_and_no_step_is_beyond_a_jump(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(house_room_load(HOUSE_PLAYROOM, &map, &spawn));
    int previous = 0;
    for (int col = 0; col < map.cols; col++) {
        int height = 0;                                         /* tiles of toy standing on the carpet in this column */
        while (tilemap_is_solid(&map, col, FLOOR_ROW - 1 - height)) {
            height++;
        }
        for (int row = 0; row < FLOOR_ROW - height; row++) {
            CHECK(!tilemap_is_solid(&map, col, row));           /* nothing floats above a gap */
        }
        CHECK(height - previous <= 2);                          /* a jump clears two tiles, not three */
        previous = height;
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

static void test_a_player_who_only_runs_and_jumps_gets_from_the_start_to_the_door(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_PLAYROOM));
    const RoomPiece *door = find_piece(PLAYROOM_DOOR);
    CHECK(door != NULL && door->h == 103);
    Input input = { 0, 0, 0 };
    int ticks = 0;
    bool climbed = false;                                       /* he went over the kitchen and the cubby unit, not round them */
    while (ticks < 40 * TICKS_PER_SECOND && game.player.body.pos.x < (float)(door->x + door->w / 2)) {
        input_update(&input, bot_buttons(&game));
        game_update(&game, &input);
        climbed = climbed || (game.player.on_ground && game.player.body.pos.y + game.player.body.size.y < 150.0f);
        ticks++;
    }
    CHECK(game.player.body.pos.x >= (float)(door->x + door->w / 2));    /* he reached the door */
    CHECK(game.deaths == 0);
    CHECK(climbed);
    CHECK(ticks < 25 * TICKS_PER_SECOND);                               /* without losing his way */
    game_free(&game);
}

static void test_the_game_in_the_playroom_is_only_the_room(void)
{
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_PLAYROOM));
    CHECK(game.indoors);
    CHECK(!game.has_goal && !game.generated && !game.single_stage);
    CHECK(game.map.cols == ROOM_PLAYROOM_COLS);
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
}

void test_room_playroom(void)
{
    test_the_room_fills_the_widest_screen_and_has_a_carpet();
    test_every_kind_of_piece_is_in_the_room_and_inside_it();
    test_what_he_stands_on_is_where_the_furniture_is_painted_and_nothing_else();
    test_nothing_hangs_in_the_air_and_no_step_is_beyond_a_jump();
    test_a_player_who_only_runs_and_jumps_gets_from_the_start_to_the_door();
    test_the_game_in_the_playroom_is_only_the_room();
}
