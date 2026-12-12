#include "world/housewalk.h"

#include "world/game_warps.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "core/tuning.h"
#include "world/game_player.h"
#include "world/game_takeoff.h"
#include "world/room_bedroom.h"
#include "world/room_kitchen.h"
#include "world/room_upper_staircase.h"
#include "world/roompiece.h"
#include "world/stage.h"

/* Both sides glue on the ground floor (see the header); the upstairs links go out of one side into the other. */
#define FLOOR HOUSEWALK_FLOOR_FEET_Y
#define GALLERY HOUSEWALK_GALLERY_FEET_Y

static const HouseExit k_exits[] = {
    { HOUSE_STAIRCASE,       HOUSE_SIDE_RIGHT, HOUSE_LEVEL_FLOOR,   HOUSE_LIVING_ROOM,     HOUSE_SIDE_RIGHT, FLOOR },
    { HOUSE_LIVING_ROOM,     HOUSE_SIDE_RIGHT, HOUSE_LEVEL_ANY,     HOUSE_STAIRCASE,       HOUSE_SIDE_RIGHT, FLOOR },
    { HOUSE_LIVING_ROOM,     HOUSE_SIDE_LEFT,  HOUSE_LEVEL_ANY,     HOUSE_KITCHEN,         HOUSE_SIDE_LEFT,  FLOOR },
    { HOUSE_KITCHEN,         HOUSE_SIDE_LEFT,  HOUSE_LEVEL_ANY,     HOUSE_LIVING_ROOM,     HOUSE_SIDE_LEFT,  FLOOR },
    { HOUSE_STAIRCASE,       HOUSE_SIDE_RIGHT, HOUSE_LEVEL_GALLERY, HOUSE_UPPER_STAIRCASE, HOUSE_SIDE_LEFT,  FLOOR },
    { HOUSE_UPPER_STAIRCASE, HOUSE_SIDE_LEFT,  HOUSE_LEVEL_ANY,     HOUSE_STAIRCASE,       HOUSE_SIDE_RIGHT, GALLERY },
    { HOUSE_UPPER_STAIRCASE, HOUSE_SIDE_RIGHT, HOUSE_LEVEL_ANY,     HOUSE_PLAYROOM,        HOUSE_SIDE_LEFT,  FLOOR },
    { HOUSE_PLAYROOM,        HOUSE_SIDE_LEFT,  HOUSE_LEVEL_ANY,     HOUSE_UPPER_STAIRCASE, HOUSE_SIDE_RIGHT, FLOOR },
};

static const HouseDoor k_doors[] = {
    { .from = HOUSE_UPPER_STAIRCASE, .kind = UPPER_STAIRCASE_KIND_DOORWAY, .to = HOUSE_BEDROOM, .to_kind = -1 },
    { .from = HOUSE_BEDROOM, .kind = BEDROOM_DOORWAY, .to = HOUSE_UPPER_STAIRCASE, .to_kind = UPPER_STAIRCASE_KIND_DOORWAY },
    /* the kitchen's sliding door, in front of its open half (only), out to the first stage; its left edge leads back here */
    { .from = HOUSE_KITCHEN, .kind = KITCHEN_SLIDER, .trim_left = KITCHEN_SLIDER_OPEN_FROM,
      .trim_right = KITCHEN_SLIDER_W - KITCHEN_SLIDER_OPEN_TO, .to_stage = HOUSE_FIRST_STAGE_KEY },
};

#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

const HouseExit *housewalk_exits(int *count)
{
    if (count != NULL) {
        *count = COUNT(k_exits);
    }
    return k_exits;
}

const HouseDoor *housewalk_doors(int *count)
{
    if (count != NULL) {
        *count = COUNT(k_doors);
    }
    return k_doors;
}

void housewalk_init(HouseWalk *walk, uint32_t seed)
{
    if (walk == NULL) {
        return;
    }
    *walk = (HouseWalk){ .phase = HOUSEWALK_PHASE_WALK, .disarm = -1, .armed_left = true, .armed_right = true, .armed_up = true,
                         .seed = seed };
}

/* Where a way out leads: a room (his feet at `feet`, looking `facing`) or a stage; and what to hold back on arrival. */
typedef struct Way {
    HouseRoom room;
    const Stage *stage;     /* not NULL: a stage, and the rest is not used */
    Vec2 feet;
    Facing facing;
    bool by_door;           /* it is a door he takes */
    bool by_air;            /* it is the lake's plane */
    bool by_warp;           /* it is a toy-chute pipe: he stays in the stage */
    int disarm;             /* the side to hold back on arrival (-1: none) */
} Way;

/* Starts the fade to that way. */
static void leave(HouseWalk *walk, const Way *way)
{
    walk->by_door = way->by_door;
    walk->by_air = way->by_air;
    walk->by_warp = way->by_warp;
    walk->disarm = way->disarm;
    walk->phase = HOUSEWALK_PHASE_OUT;
    walk->timer = 0.0f;
    walk->to = way->room;
    walk->to_stage = way->stage;
    walk->feet = way->feet;
    walk->facing = way->facing;
}

static bool level_matches(HouseLevel level, const Game *game)
{
    const float feet = game->player.body.pos.y + game->player.body.size.y;
    const bool high = feet < HOUSEWALK_HIGH_FEET_Y;
    return level == HOUSE_LEVEL_ANY || (level == HOUSE_LEVEL_GALLERY) == high;
}

/* The first piece of this kind in a room (every doorway of the table is one: test_housewalk checks; else the last piece). */
static const RoomPiece *doorway_of(HouseRoom room, int kind)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(room, &count);
    int i = 0;
    while (i + 1 < count && pieces[i].kind != kind) {
        i++;
    }
    return &pieces[i];
}

/* Is the game's player in front of the way through the door (the middle of his body between its jambs)? */
static bool in_front_of(const Game *game, const HouseDoor *door, const RoomPiece *doorway)
{
    const float x = game_player_center_x(game);
    return x >= (float)(doorway->x + door->trim_left) && x <= (float)(doorway->x + doorway->w - door->trim_right);
}

/* The middle of the way through the door, in the room. */
static float door_middle(const HouseDoor *door, const RoomPiece *doorway)
{
    return (float)doorway->x + (float)(door->trim_left + doorway->w - door->trim_right) / 2.0f;
}

/* Up held at a door (and let go since the last one he came through): the way through it, or NULL. */
static const HouseDoor *door_at(const HouseWalk *walk, const Game *game, const Input *input)
{
    if (!walk->armed_up || !input_is_held(input, BUTTON_UP)) {
        return NULL;
    }
    for (int i = 0; i < COUNT(k_doors); i++) {
        const RoomPiece *doorway = doorway_of(k_doors[i].from, k_doors[i].kind);
        if (k_doors[i].from == game->room && in_front_of(game, &k_doors[i], doorway)) {
            return &k_doors[i];
        }
    }
    return NULL;
}

/* Where his feet are when he comes out in front of a room's doorway (or at the start, kind -1). */
static Vec2 door_arrival(const HouseDoor *door)
{
    const RoomPiece *doorway = door->to_kind < 0 ? NULL : doorway_of(door->to, door->to_kind);
    if (doorway != NULL) {
        return (Vec2){ (float)doorway->x + (float)doorway->w / 2.0f, HOUSEWALK_FLOOR_FEET_Y };
    }
    TileMap map;
    Vec2 start = { 0.0f, HOUSEWALK_FLOOR_FEET_Y };
    if (house_room_load(door->to, &map, &start)) {
        tilemap_free(&map);
    }
    return start;
}

/* Is he leaning on a side wall (pushing the key towards it)? `side` receives which. */
static bool leaning_on_wall(const Game *game, const Input *input, HouseSide *side)
{
    const Body *body = &game->player.body;
    const float width = (float)(game->map.cols * TILE_SIZE);
    const int axis = input_axis_x(input);
    if (axis < 0 && body->pos.x <= 0.5f) {
        *side = HOUSE_SIDE_LEFT;
        return true;
    }
    if (axis > 0 && body->pos.x + body->size.x >= width - 0.5f) {
        *side = HOUSE_SIDE_RIGHT;
        return true;
    }
    return false;
}

/* Where his feet are on the side of a room he comes in by. */
static Vec2 side_arrival(const HouseExit *exit)
{
    const RoomDef *room = house_room(exit->to);
    const float width = (float)(room->cols * TILE_SIZE);
    const float x = exit->enter == HOUSE_SIDE_LEFT ? HOUSEWALK_EDGE_MARGIN : width - HOUSEWALK_EDGE_MARGIN;
    return (Vec2){ x, exit->feet_y };
}

/* The stage of a door that leads out to one. */
static const Stage *stage_of(const HouseDoor *door)
{
    const StageList list = stage_list();
    return stage_at(&list, stage_find(&list, door->to_stage));
}

/* The way through a door: out to its stage, or into its room. */
static Way way_through(const HouseDoor *door)
{
    if (door->to_stage != NULL) {
        return (Way){ .stage = stage_of(door), .by_door = true, .disarm = -1 };
    }
    return (Way){ .room = door->to, .feet = door_arrival(door), .facing = FACING_RIGHT, .by_door = true, .disarm = -1 };
}

/* The stages that fly on into the next without the map: the lake's plane carries him up into the sky (game_takeoff.h). */
static const struct { const char *from; const char *to; } k_flights[] = {
    { "glimmer-lake", "aurora-ridge" },
};

/* Where the plane of the stage he is in takes him (NULL: nowhere, or the stage is not one of those). */
static const Stage *flight_from(const Game *game)
{
    for (int i = 0; game->stage != NULL && i < COUNT(k_flights); i++) {
        if (strcmp(k_flights[i].from, game->stage->key) == 0) {
            const StageList list = stage_list();
            return stage_at(&list, stage_find(&list, k_flights[i].to));
        }
    }
    return NULL;
}

/* The door that leads out to the stage he is in (NULL: there is none, or it is not a stage). */
static const HouseDoor *door_to_stage_of(const Game *game)
{
    for (int i = 0; game->stage != NULL && i < COUNT(k_doors); i++) {
        if (k_doors[i].to_stage != NULL && strcmp(k_doors[i].to_stage, game->stage->key) == 0) {
            return &k_doors[i];
        }
    }
    return NULL;
}

/* In a stage he came out to: its far left leads back to the house, in front of the door he went out by, looking into the room. */
static void walk_in_a_stage(HouseWalk *walk, const Game *game, const Input *input)
{
    if (game->warp_requested) {
        leave(walk, &(Way){ .by_warp = true, .disarm = -1 });
        return;
    }
    const Stage *flown_to = flight_from(game);
    if (flown_to != NULL && game_takeoff_ready(game)) {
        leave(walk, &(Way){ .stage = flown_to, .by_air = true, .disarm = -1 });
        return;
    }
    const HouseDoor *door = door_to_stage_of(game);
    HouseSide side;
    if (door == NULL || !leaning_on_wall(game, input, &side) || side != HOUSE_SIDE_LEFT || !walk->armed_left) {
        return;
    }
    const RoomPiece *doorway = doorway_of(door->from, door->kind);
    leave(walk, &(Way){ .room = door->from, .feet = { door_middle(door, doorway), HOUSEWALK_FLOOR_FEET_Y },
                        .facing = FACING_LEFT, .by_door = true, .disarm = -1 });
}

static void walk_about(HouseWalk *walk, const Game *game, const Input *input)
{
    if (!game->indoors) {
        walk_in_a_stage(walk, game, input);
        return;
    }
    const HouseDoor *door = door_at(walk, game, input);
    if (door != NULL) {
        const Way way = way_through(door);
        leave(walk, &way);
        return;
    }
    HouseSide side;
    if (!leaning_on_wall(game, input, &side) || !(side == HOUSE_SIDE_LEFT ? walk->armed_left : walk->armed_right)) {
        return;
    }
    for (int i = 0; i < COUNT(k_exits); i++) {
        if (k_exits[i].from == game->room && k_exits[i].side == side && level_matches(k_exits[i].level, game)) {
            leave(walk, &(Way){ .room = k_exits[i].to, .feet = side_arrival(&k_exits[i]),
                                .facing = k_exits[i].enter == HOUSE_SIDE_LEFT ? FACING_RIGHT : FACING_LEFT,
                                .disarm = k_exits[i].enter == side ? (int)side : -1 });   /* the same side he left by: wait for the key to be let go */
            return;
        }
    }
}

bool housewalk_update(HouseWalk *walk, Game *game, const Input *input)
{
    if (walk == NULL || game == NULL || input == NULL) {
        return false;
    }
    /* A side or a doorway leads in again once its key was let go (in the dark too: he may let go while the room fades in). */
    walk->armed_left = walk->armed_left || !input_is_held(input, BUTTON_LEFT);
    walk->armed_right = walk->armed_right || !input_is_held(input, BUTTON_RIGHT);
    walk->armed_up = walk->armed_up || !input_is_held(input, BUTTON_UP);
    bool swapped = false;
    switch (walk->phase) {
    case HOUSEWALK_PHASE_WALK:
        walk_about(walk, game, input);
        break;
    case HOUSEWALK_PHASE_OUT:
        walk->timer += TICK_DT;
        if (walk->timer >= HOUSEWALK_FADE_SECONDS) {
            /* If the room cannot be built he stays where he is: back to playing. */
            swapped = walk->by_warp ? game_warp_arrive(game)
                      : walk->to_stage != NULL
                          ? game_enter_stage(game, walk->to_stage, rng_hash(walk->seed + (uint32_t)game->room_entries * 0x9e3779b9u))
                          : game_enter_room(game, walk->to, walk->feet, walk->facing);
            walk->phase = swapped ? HOUSEWALK_PHASE_IN : HOUSEWALK_PHASE_WALK;
            walk->timer = 0.0f;
            if (swapped) {                  /* (a refused room guards nothing: he is leaning on the wall still, and tries again) */
                walk->armed_left = walk->disarm != HOUSE_SIDE_LEFT;
                walk->armed_right = walk->disarm != HOUSE_SIDE_RIGHT;
                walk->armed_up = !walk->by_door;
            }
        }
        break;
    default:    /* IN */
        walk->timer += TICK_DT;
        if (walk->timer >= HOUSEWALK_FADE_SECONDS) {
            walk->phase = HOUSEWALK_PHASE_WALK;
        }
        break;
    }
    return swapped;
}

bool housewalk_frozen(const HouseWalk *walk)
{
    return walk != NULL && walk->phase == HOUSEWALK_PHASE_OUT && !walk->by_air;
}

float housewalk_darkness(const HouseWalk *walk)
{
    if (walk == NULL || walk->phase == HOUSEWALK_PHASE_WALK) {
        return 0.0f;
    }
    const float t = clampf(walk->timer / HOUSEWALK_FADE_SECONDS, 0.0f, 1.0f);
    return walk->phase == HOUSEWALK_PHASE_OUT ? t : 1.0f - t;
}
