/*
 * test_housewalk.c - The rooms of the house, linked (world/housewalk.h, game_enter.c): out of one by a side or
 * a door and into the next, with the fade between, and what he carries going along.
 */
#include <math.h>
#include <stddef.h>

#include "alloc_fault.h"
#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "world/game.h"
#include "world/house.h"
#include "world/housewalk.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/room_bedroom.h"
#include "world/room_kitchen.h"
#include "world/room_upper_staircase.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480

typedef struct Rig {
    Game game;
    HouseWalk walk;
    Input input;
} Rig;

static void rig_start(Rig *rig, HouseRoom room)
{
    CHECK(game_init_room(&rig->game, VIEW_W, room));
    housewalk_init(&rig->walk, 0x5eedu);
    rig->input = (Input){ 0 };
}

/* One tick the way main.c runs it: the walk first, the game unless it stands still. */
static bool rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    const bool swapped = housewalk_update(&rig->walk, &rig->game, &rig->input);
    if (!housewalk_frozen(&rig->walk)) {
        game_update(&rig->game, &rig->input);
    }
    return swapped;
}

static float room_width(HouseRoom room)
{
    return (float)(house_room(room)->cols * TILE_SIZE);
}

/* His feet at x, on y. */
static void stand_at(Rig *rig, float x, float feet_y)
{
    game_place_player(&rig->game, (Vec2){ x, feet_y }, FACING_RIGHT);
}

static void stand_at_the_right_wall(Rig *rig, float feet_y)
{
    stand_at(rig, room_width(rig->game.room) - PLAYER_WIDTH / 2.0f, feet_y);
}

static void stand_at_the_left_wall(Rig *rig, float feet_y)
{
    stand_at(rig, PLAYER_WIDTH / 2.0f, feet_y);
}

/* Holds `buttons` until the room changes (or a second passes); true when it did. */
static bool push_through(Rig *rig, uint32_t buttons)
{
    for (int i = 0; i < 2 * TICKS_PER_SECOND; i++) {
        if (rig_tick(rig, buttons)) {
            return true;
        }
    }
    return false;
}

/* Lets the picture come back (and the key be let go). */
static void settle(Rig *rig)
{
    for (int i = 0; i < TICKS_PER_SECOND; i++) {
        rig_tick(rig, 0);
    }
}

static float feet_x(const Rig *rig)
{
    return rig->game.player.body.pos.x + rig->game.player.body.size.x / 2.0f;
}

static float feet_y(const Rig *rig)
{
    return rig->game.player.body.pos.y + rig->game.player.body.size.y;
}

static void test_the_table_of_links_names_rooms_and_doors_that_exist(void)
{
    int exits = 0;
    const HouseExit *list = housewalk_exits(&exits);
    CHECK(list != NULL && exits >= 8);
    for (int i = 0; i < exits; i++) {
        CHECK(house_room(list[i].from) != NULL && house_room(list[i].to) != NULL);
        CHECK(list[i].from != list[i].to);
        CHECK(list[i].feet_y > 0.0f && list[i].feet_y <= HOUSEWALK_FLOOR_FEET_Y);
        for (int j = 0; j < i; j++) {      /* one way out of a side at a level, not two */
            CHECK(!(list[j].from == list[i].from && list[j].side == list[i].side && list[j].level == list[i].level));
        }
    }
    int doors = 0;
    const HouseDoor *door_list = housewalk_doors(&doors);
    CHECK(door_list != NULL && doors == 3);
    for (int i = 0; i < doors; i++) {
        int count = 0;
        const RoomPiece *pieces = house_room_pieces(door_list[i].from, &count);
        bool found = false;
        for (int p = 0; p < count; p++) {
            found = found || pieces[p].kind == door_list[i].kind;
            if (pieces[p].kind == door_list[i].kind) {
                CHECK(door_list[i].trim_left >= 0 && door_list[i].trim_right >= 0 &&
                      door_list[i].trim_left + door_list[i].trim_right < pieces[p].w);    /* a way through, inside the doorway */
            }
        }
        CHECK(found);
        if (door_list[i].to_stage != NULL) {
            const StageList stages = stage_list();
            const int index = stage_find(&stages, door_list[i].to_stage);
            CHECK(index >= 0 && !stage_at(&stages, index)->coming_soon);              /* a stage that is built */
        } else {
            CHECK(house_room(door_list[i].to) != NULL);
        }
    }
    housewalk_exits(NULL);
    housewalk_doors(NULL);
}

static void test_walking_out_by_the_right_of_the_staircase_comes_into_the_living_room_by_its_right(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_STAIRCASE);
    stand_at_the_right_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_RIGHT));
    CHECK(rig.game.room == HOUSE_LIVING_ROOM && rig.game.indoors);
    CHECK_NEAR(feet_x(&rig), room_width(HOUSE_LIVING_ROOM) - HOUSEWALK_EDGE_MARGIN, 1.0);
    CHECK_NEAR(feet_y(&rig), HOUSEWALK_FLOOR_FEET_Y, 1.0);
    CHECK(rig.game.room_entries == 1);
    game_free(&rig.game);
}

static void test_he_walks_from_the_front_door_past_the_stairs_into_the_living_room(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_STAIRCASE);
    bool crossed = false;
    for (int i = 0; i < 30 * TICKS_PER_SECOND && !crossed; i++) {      /* only the right key, from where he starts */
        crossed = rig_tick(&rig, BUTTON_RIGHT);
    }
    CHECK(crossed && rig.game.room == HOUSE_LIVING_ROOM);
    game_free(&rig.game);
}

static void test_the_living_room_leads_to_the_kitchen_by_its_left_and_back(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_LIVING_ROOM);
    stand_at_the_left_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_LEFT));
    CHECK(rig.game.room == HOUSE_KITCHEN);
    CHECK_NEAR(feet_x(&rig), HOUSEWALK_EDGE_MARGIN, 1.0);
    CHECK(!push_through(&rig, BUTTON_LEFT));        /* still holding the key he came with, and he came in by the side he left by: not straight back */
    CHECK(rig.game.room == HOUSE_KITCHEN);
    settle(&rig);                                   /* let go... */
    CHECK(push_through(&rig, BUTTON_LEFT));         /* ...and the wall leads back */
    CHECK(rig.game.room == HOUSE_LIVING_ROOM);
    /* In by its left edge, where the basket stands (32 px wide): the wall of it pushes him out, to its side. */
    CHECK(feet_x(&rig) >= HOUSEWALK_EDGE_MARGIN && feet_x(&rig) < 48.0f);
    game_free(&rig.game);
}

static void test_the_living_room_right_edge_leads_to_the_staircase_right_edge(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_LIVING_ROOM);
    stand_at_the_right_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_RIGHT));
    CHECK(rig.game.room == HOUSE_STAIRCASE);
    CHECK_NEAR(feet_x(&rig), room_width(HOUSE_STAIRCASE) - HOUSEWALK_EDGE_MARGIN, 1.0);
    game_free(&rig.game);
}

static void test_the_ends_of_the_line_lead_nowhere(void)
{
    const struct { HouseRoom room; bool left; } ends[] = {
        { HOUSE_KITCHEN, false },           /* the kitchen's right */
        { HOUSE_STAIRCASE, true },          /* the staircase's left */
        { HOUSE_PLAYROOM, false },
        { HOUSE_BEDROOM, true },
        { HOUSE_BEDROOM, false },
    };
    for (size_t i = 0; i < sizeof ends / sizeof ends[0]; i++) {
        Rig rig;
        rig_start(&rig, ends[i].room);
        if (ends[i].left) {
            stand_at_the_left_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
        } else {
            stand_at_the_right_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
        }
        CHECK(!push_through(&rig, ends[i].left ? BUTTON_LEFT : BUTTON_RIGHT));
        CHECK(rig.game.room == ends[i].room && rig.game.room_entries == 0);
        game_free(&rig.game);
    }
}

static void test_the_wall_leads_on_only_when_he_pushes_against_it(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_STAIRCASE);
    stand_at_the_right_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(!push_through(&rig, 0));                  /* standing at it is not enough */
    CHECK(!push_through(&rig, BUTTON_LEFT));        /* nor is pushing the other way */
    CHECK(!push_through(&rig, BUTTON_LEFT | BUTTON_RIGHT));     /* nor both keys (no axis) */
    stand_at(&rig, room_width(HOUSE_STAIRCASE) - 40.0f, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(rig.game.room == HOUSE_STAIRCASE);
    for (int i = 0; i < 5; i++) {                   /* a step away from the wall */
        CHECK(!rig_tick(&rig, BUTTON_RIGHT));
    }
    game_free(&rig.game);
}

static void test_the_screen_goes_dark_the_game_stands_still_and_it_comes_back(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_STAIRCASE);
    stand_at_the_right_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK_NEAR(housewalk_darkness(&rig.walk), 0.0, 1e-6);
    CHECK(!housewalk_frozen(&rig.walk));
    CHECK(!rig_tick(&rig, BUTTON_RIGHT));           /* the tick the wall is noticed */
    CHECK(housewalk_frozen(&rig.walk));
    float darkest = 0.0f;
    bool went_dark = false;
    const int ticks = (int)(2.0f * HOUSEWALK_FADE_SECONDS * (float)TICKS_PER_SECOND) + 4;
    const int level_ticks = rig.game.level_ticks;
    for (int i = 0; i < ticks; i++) {
        rig_tick(&rig, went_dark ? 0 : BUTTON_RIGHT);       /* (let go once through, or he would walk back out) */
        const float dark = housewalk_darkness(&rig.walk);
        if (housewalk_frozen(&rig.walk)) {
            CHECK(rig.game.level_ticks == level_ticks);     /* the game does not run in the dark */
            CHECK(!went_dark);                              /* and it was getting darker, never lighter, till then */
        }
        went_dark = went_dark || dark >= 1.0f - 1e-4f || rig.game.room != HOUSE_STAIRCASE;
        darkest = dark > darkest ? dark : darkest;
    }
    CHECK(darkest > 0.9f);
    CHECK_NEAR(housewalk_darkness(&rig.walk), 0.0, 1e-6);   /* the picture is back */
    CHECK(!housewalk_frozen(&rig.walk));
    game_free(&rig.game);
}

static void test_money_and_what_he_holds_go_with_him(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_LIVING_ROOM);
    rig.game.money = 37;
    rig.game.player.sword_hits = 4;
    stand_at_the_left_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_LEFT));
    CHECK(rig.game.money == 37 && rig.game.player.sword_hits == 4);
    game_free(&rig.game);

    rig_start(&rig, HOUSE_LIVING_ROOM);
    rig.game.player.has_boomerang = true;
    stand_at_the_left_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_LEFT));
    CHECK(rig.game.player.has_boomerang);
    game_free(&rig.game);
}

static void test_up_on_the_gallery_goes_to_the_landing_and_the_landing_leads_back_up(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_STAIRCASE);
    stand_at_the_right_wall(&rig, HOUSEWALK_GALLERY_FEET_Y);
    CHECK(push_through(&rig, BUTTON_RIGHT));
    CHECK(rig.game.room == HOUSE_UPPER_STAIRCASE);
    CHECK_NEAR(feet_x(&rig), HOUSEWALK_EDGE_MARGIN, 1.0);       /* in by its left, where it starts */

    settle(&rig);
    stand_at_the_left_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_LEFT));
    CHECK(rig.game.room == HOUSE_STAIRCASE);
    CHECK_NEAR(feet_x(&rig), room_width(HOUSE_STAIRCASE) - HOUSEWALK_EDGE_MARGIN, 1.0);
    CHECK_NEAR(feet_y(&rig), HOUSEWALK_GALLERY_FEET_Y, 1.0);    /* up on the gallery again */
    for (int i = 0; i < 60; i++) {
        rig_tick(&rig, 0);
    }
    CHECK(rig.game.player.on_ground);
    CHECK_NEAR(feet_y(&rig), HOUSEWALK_GALLERY_FEET_Y, 1.0);    /* and he stands on it, he does not fall */
    game_free(&rig.game);
}

static void test_a_key_held_across_a_room_leads_on_at_the_first_touch_except_where_he_came_in_by_the_same_side(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_STAIRCASE);
    stand_at_the_right_wall(&rig, HOUSEWALK_GALLERY_FEET_Y);
    CHECK(push_through(&rig, BUTTON_RIGHT));                    /* up the gallery, into the landing by its left... */
    CHECK(rig.game.room == HOUSE_UPPER_STAIRCASE);
    bool crossed = false;
    for (int i = 0; i < 20 * TICKS_PER_SECOND && !crossed; i++) {   /* ...and never let go of the key: its far wall leads on */
        crossed = rig_tick(&rig, BUTTON_RIGHT);
    }
    CHECK(crossed && rig.game.room == HOUSE_PLAYROOM);
    game_free(&rig.game);

    /* the same on the way back up the other end: opposite sides, so the far wall is open at once */
    rig_start(&rig, HOUSE_PLAYROOM);
    stand_at_the_left_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_LEFT) && rig.game.room == HOUSE_UPPER_STAIRCASE);
    crossed = false;
    for (int i = 0; i < 20 * TICKS_PER_SECOND && !crossed; i++) {
        crossed = rig_tick(&rig, BUTTON_LEFT);
    }
    CHECK(crossed && rig.game.room == HOUSE_STAIRCASE);
    game_free(&rig.game);

    /* a link that comes in by the side he left by waits for its key to be let go, or he would bounce between the two rooms */
    rig_start(&rig, HOUSE_STAIRCASE);
    stand_at_the_right_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_RIGHT));
    CHECK(rig.game.room == HOUSE_LIVING_ROOM);
    CHECK(!push_through(&rig, BUTTON_RIGHT) && rig.game.room == HOUSE_LIVING_ROOM);
    settle(&rig);
    CHECK(push_through(&rig, BUTTON_RIGHT) && rig.game.room == HOUSE_STAIRCASE);
    stand_at_the_left_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);       /* and the other wall of the room he is in was never held back */
    game_free(&rig.game);
}

static void test_the_landing_leads_to_the_playroom_and_back(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_UPPER_STAIRCASE);
    stand_at_the_right_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_RIGHT));
    CHECK(rig.game.room == HOUSE_PLAYROOM);
    CHECK_NEAR(feet_x(&rig), HOUSEWALK_EDGE_MARGIN, 1.0);
    settle(&rig);
    stand_at_the_left_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_LEFT));
    CHECK(rig.game.room == HOUSE_UPPER_STAIRCASE);
    CHECK_NEAR(feet_x(&rig), room_width(HOUSE_UPPER_STAIRCASE) - HOUSEWALK_EDGE_MARGIN, 1.0);
    game_free(&rig.game);
}

static const RoomPiece *doorway_in(HouseRoom room, int kind)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(room, &count);
    for (int i = 0; i < count; i++) {
        if (pieces[i].kind == kind) {
            return &pieces[i];
        }
    }
    return NULL;
}

static void test_up_in_front_of_the_bedroom_door_goes_in_and_up_again_comes_out(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_UPPER_STAIRCASE);
    const RoomPiece *door = doorway_in(HOUSE_UPPER_STAIRCASE, UPPER_STAIRCASE_KIND_DOORWAY);
    CHECK(door != NULL);
    const float middle = (float)door->x + (float)door->w / 2.0f;

    stand_at(&rig, (float)door->x + (float)door->w + 30.0f, HOUSEWALK_FLOOR_FEET_Y);        /* beside it */
    CHECK(!push_through(&rig, BUTTON_UP));
    CHECK(rig.game.room == HOUSE_UPPER_STAIRCASE);
    stand_at(&rig, middle, HOUSEWALK_FLOOR_FEET_Y);                                          /* in front of it */
    CHECK(!push_through(&rig, 0));                                                          /* not without Up */
    CHECK(push_through(&rig, BUTTON_UP));
    CHECK(rig.game.room == HOUSE_BEDROOM && rig.game.room_entries == 1);

    TileMap map;
    Vec2 start;
    CHECK(house_room_load(HOUSE_BEDROOM, &map, &start));
    tilemap_free(&map);
    CHECK_NEAR(feet_x(&rig), start.x, 1.0);                                 /* at the bedroom's start */

    const RoomPiece *inside = doorway_in(HOUSE_BEDROOM, BEDROOM_DOORWAY);
    CHECK(inside != NULL);
    settle(&rig);
    stand_at(&rig, (float)inside->x + (float)inside->w / 2.0f, HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_UP));
    CHECK(rig.game.room == HOUSE_UPPER_STAIRCASE);
    CHECK_NEAR(feet_x(&rig), middle, 1.0);                                  /* out in front of its door */
    CHECK(!push_through(&rig, BUTTON_UP));                                  /* Up still held: not straight back in... */
    CHECK(rig.game.room == HOUSE_UPPER_STAIRCASE);
    settle(&rig);
    CHECK(push_through(&rig, BUTTON_UP) && rig.game.room == HOUSE_BEDROOM); /* ...let go once, and the door leads in again */
    game_free(&rig.game);

    /* Up pressed before he reaches the doorway (held while he walks up to it, or during a fade) is not lost */
    rig_start(&rig, HOUSE_UPPER_STAIRCASE);
    stand_at(&rig, (float)door->x - 8.0f, HOUSEWALK_FLOOR_FEET_Y);
    bool entered = false;
    for (int i = 0; i < 4 * TICKS_PER_SECOND && !entered; i++) {
        entered = rig_tick(&rig, BUTTON_UP | BUTTON_RIGHT);
    }
    CHECK(entered && rig.game.room == HOUSE_BEDROOM);
    game_free(&rig.game);
}

static void test_a_level_can_be_left_for_a_room_and_a_bad_room_changes_nothing(void)
{
    Game game;
    CHECK(game_init_test_room(&game, VIEW_W));
    CHECK(!game_enter_room(NULL, HOUSE_KITCHEN, (Vec2){ 40.0f, 192.0f }, FACING_RIGHT));
    CHECK(!game_enter_room(&game, HOUSE_ROOM_COUNT, (Vec2){ 40.0f, 192.0f }, FACING_RIGHT));
    CHECK(!game.indoors && game.map.tiles != NULL && game.room_entries == 0);
    CHECK(game_enter_room(&game, HOUSE_KITCHEN, (Vec2){ 40.0f, 192.0f }, FACING_RIGHT));        /* from a level (the stage's) too */
    CHECK(game.indoors && game.room == HOUSE_KITCHEN && game.room_entries == 1);
    game_place_player(NULL, (Vec2){ 0.0f, 0.0f }, FACING_LEFT);
    game_free(&game);
}

static const Stage *forest(void)
{
    const StageList stages = stage_list();
    return stage_at(&stages, stage_find(&stages, "frozen-forest"));
}

/* The middle of the open half of the kitchen's sliding door, and the part of the door that is glass he cannot go through. */
static float open_half_middle(void)
{
    const RoomPiece *slider = doorway_in(HOUSE_KITCHEN, KITCHEN_SLIDER);
    return (float)slider->x + (float)(KITCHEN_SLIDER_OPEN_FROM + KITCHEN_SLIDER_OPEN_TO) / 2.0f;
}

static void test_up_in_front_of_the_open_half_of_the_kitchen_door_goes_out_to_the_forest(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_KITCHEN);
    const RoomPiece *slider = doorway_in(HOUSE_KITCHEN, KITCHEN_SLIDER);
    CHECK(slider != NULL);
    rig.game.money = 9;

    stand_at(&rig, (float)slider->x + 20.0f, HOUSEWALK_FLOOR_FEET_Y);                        /* in front of the fixed pane */
    CHECK(!push_through(&rig, BUTTON_UP));
    stand_at(&rig, (float)slider->x + (float)KITCHEN_SLIDER_OPEN_FROM - 3.0f, HOUSEWALK_FLOOR_FEET_Y);   /* just before the open half */
    CHECK(!push_through(&rig, BUTTON_UP));
    CHECK(rig.game.indoors && rig.game.room == HOUSE_KITCHEN);
    stand_at(&rig, open_half_middle(), HOUSEWALK_FLOOR_FEET_Y);                              /* in front of the open leaf */
    CHECK(!push_through(&rig, 0));                                                          /* not without Up */
    CHECK(push_through(&rig, BUTTON_UP));
    CHECK(!rig.game.indoors && rig.game.stage == forest() && rig.game.single_stage);          /* a level of the forest */
    CHECK(rig.game.room_entries == 1 && rig.game.money == 9);                                 /* the same fade and sound, his money along */
    CHECK_NEAR(feet_y(&rig), rig.game.spawn.y, 1.0);                                          /* at the level's start */
    const uint32_t first = rig.game.seed;
    game_free(&rig.game);

    /* the same again is another forest */
    rig_start(&rig, HOUSE_KITCHEN);
    stand_at(&rig, open_half_middle(), HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_UP));
    CHECK(rig.game.seed == first);                                                            /* (the same walk, the same seed) */
    game_free(&rig.game);
}

static void test_walking_out_of_the_far_left_of_the_forest_comes_back_into_the_kitchen(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_KITCHEN);
    rig.game.money = 5;
    stand_at(&rig, open_half_middle(), HOUSEWALK_FLOOR_FEET_Y);
    CHECK(push_through(&rig, BUTTON_UP));
    const uint32_t first = rig.game.seed;
    CHECK(!rig.game.indoors);
    settle(&rig);                                                                            /* (Up let go, the fade over) */
    stand_at(&rig, 40.0f, rig.game.spawn.y);

    /* he has to reach the far left: short of it nothing happens */
    CHECK(!push_through(&rig, 0));
    CHECK(!rig.game.indoors);
    CHECK(push_through(&rig, BUTTON_LEFT));
    CHECK(rig.game.indoors && rig.game.room == HOUSE_KITCHEN && rig.game.room_entries == 2);
    CHECK_NEAR(feet_x(&rig), open_half_middle(), 1.0);                                       /* on the kitchen's right, in front of the open leaf */
    CHECK_NEAR(feet_y(&rig), HOUSEWALK_FLOOR_FEET_Y, 1.0);
    CHECK(rig.game.player.facing == FACING_LEFT || input_axis_x(&rig.input) < 0);            /* looking into the room */
    CHECK(rig.game.money == 5);

    /* Up still held does not take him straight back out; let go once and it does, into a different forest */
    CHECK(!push_through(&rig, BUTTON_UP));
    CHECK(rig.game.indoors);
    settle(&rig);
    CHECK(push_through(&rig, BUTTON_UP));
    CHECK(!rig.game.indoors && rig.game.seed != first);
    game_free(&rig.game);
}

static void test_a_level_without_a_door_to_the_house_leads_nowhere(void)
{
    Rig rig;
    const StageList stages = stage_list();
    const Stage *cave = stage_at(&stages, stage_find(&stages, "ember-caverns"));        /* has no door in the house */
    CHECK(game_init_stage(&rig.game, VIEW_W, cave, 3u));
    housewalk_init(&rig.walk, 1u);
    rig.input = (Input){ 0 };
    stand_at(&rig, PLAYER_WIDTH / 2.0f, rig.game.spawn.y);
    CHECK(!push_through(&rig, BUTTON_LEFT));
    CHECK(rig.game.stage == cave && rig.game.room_entries == 0);
    game_free(&rig.game);

    HouseWalk walk;                                                                         /* the endless run: not a stage at all */
    Input input = { 0 };
    LevelParams params = level_params_for_difficulty(0.5f);
    CHECK(game_init(&rig.game, VIEW_W, 5u, &params));
    housewalk_init(&walk, 1u);
    stand_at(&rig, PLAYER_WIDTH / 2.0f, rig.game.spawn.y);
    for (int i = 0; i < 60; i++) {
        input_update(&input, BUTTON_LEFT);
        CHECK(!housewalk_update(&walk, &rig.game, &input));
    }
    CHECK(rig.game.stage == NULL && rig.game.room_entries == 0 && !housewalk_frozen(&walk));
    game_free(&rig.game);
}

static void test_the_observers_follow_him_out_of_the_house_and_back(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_KITCHEN);
    Fx fx;
    Sfx sfx;
    fx_init(&fx, VIEW_W, 3u);
    sfx_init(&sfx, 3u);
    stand_at(&rig, open_half_middle(), HOUSEWALK_FLOOR_FEET_Y);
    int shifts = 0;
    for (int i = 0; i < 12 * TICKS_PER_SECOND; i++) {
        rig_tick(&rig, i < 90 ? BUTTON_UP : (rig.game.indoors ? 0 : BUTTON_LEFT));
        fx_update(&fx, &rig.game);
        sfx_update(&sfx, &rig.game);
        for (int e = 0; e < sfx.count; e++) {
            shifts += sfx.events[e].sound == SOUND_ROOM_SHIFT ? 1 : 0;
        }
    }
    CHECK(shifts == 2 && rig.game.indoors && rig.game.room == HOUSE_KITCHEN);                /* out and back: the sound each time */
    game_free(&rig.game);
}

static void entering_body(void *arg, int failed)
{
    (void)arg;
    Game game;
    if (!game_init_room(&game, VIEW_W, HOUSE_KITCHEN)) {
        CHECK(failed);
        return;
    }
    const bool entered = game_enter_stage(&game, forest(), 11u);
    CHECK(entered == !game.indoors);                          /* it is a stage, or it is still the kitchen: never half of each */
    CHECK(entered || (game.room == HOUSE_KITCHEN && game.map.tiles != NULL && game.room_entries == 0));
    game_free(&game);
}

static void test_a_stage_that_cannot_be_built_leaves_him_in_the_kitchen(void)
{
    CHECK(alloc_sweep(entering_body, NULL, 0) >= 2);
    Game game;
    CHECK(game_init_room(&game, VIEW_W, HOUSE_KITCHEN));
    CHECK(!game_enter_stage(&game, NULL, 1u) && !game_enter_stage(NULL, forest(), 1u));
    game_free(&game);
}

/* Holds Shift for two seconds from where he starts: did he ever scoop, or throw a ball? */
static bool shift_throws_snow(Game *game)
{
    Input input = { 0 };
    bool scooped = false;
    for (int i = 0; i < 2 * TICKS_PER_SECOND; i++) {
        input_update(&input, i < 20 ? 0u : BUTTON_SNOW);   /* let him settle first */
        game_update(game, &input);
        scooped = scooped || game->player.snow_active ||
                  projectile_pool_flying_count(&game->projectiles) > 0;
    }
    return scooped;
}

static void test_no_snowballs_in_any_room_of_the_house_but_still_in_the_forest(void)
{
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        Game game;
        CHECK(game_init_room(&game, VIEW_W, (HouseRoom)room));
        CHECK(!shift_throws_snow(&game));                     /* no snow in the house: nothing to scoop */
        CHECK(!game.player.on_snow && game.player.snowless);
        game_free(&game);
    }
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, forest(), 5u));
    CHECK(shift_throws_snow(&game) && !game.player.snowless);  /* the forest is snowy, as ever */
    game_free(&game);
}

static void test_a_snow_cycle_under_way_ends_when_he_walks_into_the_house(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, forest(), 5u));
    Input input = { 0 };
    for (int i = 0; i < 40; i++) {
        input_update(&input, i < 20 ? 0u : BUTTON_SNOW);
        game_update(&game, &input);
    }
    CHECK(game.player.snow_active);                          /* mid-scoop */
    CHECK(game_enter_room(&game, HOUSE_KITCHEN, (Vec2){ 64.0f, HOUSEWALK_FLOOR_FEET_Y }, FACING_RIGHT));
    for (int i = 0; i < 4; i++) {
        input_update(&input, BUTTON_SNOW);
        game_update(&game, &input);
    }
    CHECK(!game.player.snow_active && projectile_pool_flying_count(&game.projectiles) == 0);
    game_free(&game);
}

static void test_nothing_happens_without_a_walk_a_game_or_an_input(void)
{
    Rig rig;
    rig_start(&rig, HOUSE_STAIRCASE);
    housewalk_init(NULL, 1u);
    CHECK(!housewalk_update(NULL, &rig.game, &rig.input));
    CHECK(!housewalk_update(&rig.walk, NULL, &rig.input));
    CHECK(!housewalk_update(&rig.walk, &rig.game, NULL));
    CHECK(!housewalk_frozen(NULL));
    CHECK_NEAR(housewalk_darkness(NULL), 0.0, 1e-6);
    game_free(&rig.game);
}

static void crossing_body(void *arg, int failed)
{
    (void)arg;
    Rig rig;
    if (!game_init_room(&rig.game, VIEW_W, HOUSE_STAIRCASE)) {
        CHECK(failed);
        return;
    }
    housewalk_init(&rig.walk, 7u);
    rig.input = (Input){ 0 };
    stand_at_the_right_wall(&rig, HOUSEWALK_FLOOR_FEET_Y);
    bool refused = false;
    bool crossed = false;
    for (int i = 0; i < 2 * TICKS_PER_SECOND && !crossed; i++) {
        const bool was_dark = housewalk_frozen(&rig.walk);
        crossed = rig_tick(&rig, BUTTON_RIGHT);
        if (was_dark && !housewalk_frozen(&rig.walk) && !crossed) {     /* the room could not be built: he is where he was */
            refused = true;
            CHECK(rig.game.room == HOUSE_STAIRCASE && rig.game.map.tiles != NULL);
        }
    }
    CHECK(refused == (failed != 0));
    CHECK(crossed && rig.game.room == HOUSE_LIVING_ROOM);              /* and he is still leaning on the wall: it is tried again */
    game_free(&rig.game);
}

static void test_a_room_that_cannot_be_built_leaves_him_where_he_was(void)
{
    CHECK(alloc_sweep(crossing_body, NULL, 0) >= 2);
}

void test_housewalk(void)
{
    test_the_table_of_links_names_rooms_and_doors_that_exist();
    test_walking_out_by_the_right_of_the_staircase_comes_into_the_living_room_by_its_right();
    test_he_walks_from_the_front_door_past_the_stairs_into_the_living_room();
    test_the_living_room_leads_to_the_kitchen_by_its_left_and_back();
    test_the_living_room_right_edge_leads_to_the_staircase_right_edge();
    test_the_ends_of_the_line_lead_nowhere();
    test_the_wall_leads_on_only_when_he_pushes_against_it();
    test_the_screen_goes_dark_the_game_stands_still_and_it_comes_back();
    test_money_and_what_he_holds_go_with_him();
    test_up_on_the_gallery_goes_to_the_landing_and_the_landing_leads_back_up();
    test_a_key_held_across_a_room_leads_on_at_the_first_touch_except_where_he_came_in_by_the_same_side();
    test_the_landing_leads_to_the_playroom_and_back();
    test_up_in_front_of_the_bedroom_door_goes_in_and_up_again_comes_out();
    test_a_level_can_be_left_for_a_room_and_a_bad_room_changes_nothing();
    test_up_in_front_of_the_open_half_of_the_kitchen_door_goes_out_to_the_forest();
    test_walking_out_of_the_far_left_of_the_forest_comes_back_into_the_kitchen();
    test_a_level_without_a_door_to_the_house_leads_nowhere();
    test_the_observers_follow_him_out_of_the_house_and_back();
    test_a_stage_that_cannot_be_built_leaves_him_in_the_kitchen();
    test_no_snowballs_in_any_room_of_the_house_but_still_in_the_forest();
    test_a_snow_cycle_under_way_ends_when_he_walks_into_the_house();
    test_nothing_happens_without_a_walk_a_game_or_an_input();
    test_a_room_that_cannot_be_built_leaves_him_where_he_was();
}
