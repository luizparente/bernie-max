#include "ui/worldmap.h"

#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "sound/sfx.h"
#include "ui/menu.h"
#include "world/tree.h"

enum {
    HOP_TICKS = 24,             /* his hop for joy when a stage is chosen */
    HOP_HEIGHT = 14,            /* px at the top of it */
    GROUND_ROWS = 2,            /* the strip of snow along the bottom of the screen */
    SIDE_ROOM = 64              /* px beside the board it takes to dress the scenery */
};

static int ticks_of(float seconds)
{
    return (int)(seconds * (float)TICKS_PER_SECOND + 0.5f);
}

Vec2 worldmap_node_feet(const WorldMap *map, int node)
{
    const MapNode *at = &map->def->nodes[node];
    return (Vec2){ (float)(map->offset_x + at->x), (float)at->y };
}

Vec2 worldmap_bernie_feet(const WorldMap *map)
{
    const Vec2 from = worldmap_node_feet(map, map->node);
    if (map->to == MAP_NO_NODE || map->path_length <= 0.0f) {
        return from;
    }
    const Vec2 to = worldmap_node_feet(map, map->to);
    const float t = map->walked / map->path_length;
    return (Vec2){ from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t };
}

int worldmap_focus_node(const WorldMap *map)
{
    return map->to != MAP_NO_NODE ? map->to : map->node;
}

bool worldmap_standing(const WorldMap *map)
{
    return map->to == MAP_NO_NODE;
}

int worldmap_stage(const WorldMap *map)
{
    return map->def->nodes[map->chosen].stage;
}

const Progress *worldmap_progress(const WorldMap *map)
{
    return &map->progress;
}

float worldmap_reveal(const WorldMap *map, int node)
{
    const int total = ticks_of(MAP_REVEAL_SECONDS);
    const int ticks = map->reveal[node];
    if (ticks >= total) {
        return 1.0f;
    }
    return ticks <= 0 ? 0.0f : (float)ticks / (float)total;
}

float worldmap_fade(const WorldMap *map)
{
    const int total = ticks_of(MAP_LEAVE_SECONDS);
    const int start = total - ticks_of(MAP_FADE_SECONDS);
    if (map->leaving_ticks <= start) {
        return 0.0f;
    }
    const float u = (float)(map->leaving_ticks - start) / (float)(total - start);
    return u > 1.0f ? 1.0f : u;
}

int worldmap_event_sounds(unsigned events, SoundEvent *out, int capacity)
{
    static const struct { unsigned bit; SoundEvent sound; } k_sounds[] = {
        { WORLDMAP_EVENT_STEP, { SOUND_COUNTDOWN, 0.40f, 0.0f, 1.20f } },
        { WORLDMAP_EVENT_ARRIVE, { SOUND_COUNTDOWN, 0.30f, 0.0f, 1.55f } },
        { WORLDMAP_EVENT_BLOCKED, { SOUND_COUNTDOWN, 0.60f, 0.0f, 0.50f } },
        { WORLDMAP_EVENT_ENTER, { SOUND_PICKUP, 0.80f, 0.0f, 1.00f } },
        { WORLDMAP_EVENT_BACK, { SOUND_COUNTDOWN, 0.50f, 0.0f, 0.75f } },
        { WORLDMAP_EVENT_UNLOCK, { SOUND_COIN, 0.75f, 0.0f, 0.90f } },
    };
    int count = 0;
    for (int i = 0; i < (int)(sizeof k_sounds / sizeof k_sounds[0]); i++) {
        if ((events & k_sounds[i].bit) != 0u && count < capacity) {
            out[count++] = k_sounds[i].sound;
        }
    }
    return count;
}

/* ---- Building -------------------------------------------------------------------- */

static void refresh_open(WorldMap *map)
{
    (void)world_open_nodes(map->def, &map->progress, map->open);
}

static int start_node(const WorldMap *map)
{
    const int played = world_node_of_stage(map->def, map->progress.last_stage);
    return played != MAP_NO_NODE && map->open[played] ? played : map->def->start;
}

/*
 * The scenery beside the board, only where the screen is wider than it: pines
 * and a pile of presents with a candy cane on the left, a pine and a friendly
 * snowman on the right, all standing on the strip of snow at the bottom.
 */
static void dress_the_world(WorldMap *map)
{
    Game *world = &map->world;
    const int rows = world->map.rows;
    const float ground = (float)((rows - GROUND_ROWS) * TILE_SIZE);
    const int left = map->offset_x;
    const int right = map->offset_x + MAP_BOARD_W;
    if (left < SIDE_ROOM / 2) {
        return;
    }
    (void)trees_add(&world->trees, (Vec2){ (float)left - 30.0f, ground },
                    TREE_SIZES - 1, 1, false, false);
    (void)trees_add(&world->trees, (Vec2){ (float)right + 30.0f, ground },
                    TREE_SIZES - 3, 0, true, false);
    const int col = (left - 52) / TILE_SIZE;
    if (col >= 0) {
        tilemap_set(&world->map, col, rows - GROUND_ROWS - 1, TILE_PRESENT);
        tilemap_set(&world->map, col + 1, rows - GROUND_ROWS - 1, TILE_PRESENT);
        tilemap_set(&world->map, col, rows - GROUND_ROWS - 2, TILE_PRESENT);
        (void)canes_add(&world->canes, (Vec2){ (float)(col + 3) * (float)TILE_SIZE, ground },
                        false);
    }
    if (right + SIDE_ROOM <= map->view_w) {
        (void)snowmen_add(&world->snowmen, (Vec2){ (float)right + 14.0f, ground },
                          true, 0, 0, 0, 0, 0);
    }
}

bool worldmap_init(WorldMap *map, const WorldDef *def, const StageList *stages,
                   const Progress *progress, int view_w)
{
    *map = (WorldMap){ .def = def, .stages = *stages, .progress = *progress,
                       .view_w = view_w, .to = MAP_NO_NODE };
    map->offset_x = (view_w - MAP_BOARD_W) / 2;
    for (int i = 0; i < MAP_MAX_NODES; i++) {
        map->reveal[i] = WORLDMAP_REVEAL_DONE;
    }
    refresh_open(map);
    map->node = start_node(map);

    TileMap tiles;
    if (!tilemap_init(&tiles, (view_w + TILE_SIZE - 1) / TILE_SIZE, SCREEN_H / TILE_SIZE)) {
        return false;
    }
    if (!game_init_blank(&map->world, view_w, &tiles, worldmap_node_feet(map, map->node))) {
        tilemap_free(&tiles);
        return false;
    }
    map->world.camera.x = 0.0f;
    for (int col = 0; col < map->world.map.cols; col++) {
        for (int row = map->world.map.rows - GROUND_ROWS; row < map->world.map.rows; row++) {
            tilemap_set(&map->world.map, col, row, TILE_GROUND);
        }
    }
    dress_the_world(map);
    return true;
}

void worldmap_free(WorldMap *map)
{
    game_free(&map->world);
}

/* ---- Coming back --------------------------------------------------------------------- */

void worldmap_resume(WorldMap *map)
{
    map->leaving = WORLDMAP_OUTCOME_NONE;
    map->outcome = WORLDMAP_OUTCOME_NONE;
    map->leaving_ticks = 0;
    map->hop_ticks = 0;
    map->events = 0;
    map->wait_ticks = 0;
    /* He is standing where he chose the stage, whatever he was doing. */
    if (map->chosen >= 0 && map->chosen < map->def->node_count) {
        map->node = map->chosen;
    }
    map->to = MAP_NO_NODE;
    map->walked = 0.0f;
}

void worldmap_stage_cleared(WorldMap *map, int stage)
{
    bool before[MAP_MAX_NODES];
    for (int i = 0; i < MAP_MAX_NODES; i++) {
        before[i] = map->open[i];
    }
    progress_clear_stage(&map->progress, stage);
    refresh_open(map);
    worldmap_resume(map);
    const int pause = ticks_of(MAP_ARRIVE_PAUSE_SECONDS);
    for (int i = 0; i < map->def->node_count; i++) {
        if (map->open[i] && !before[i]) {
            map->reveal[i] = -pause;
        }
    }
    map->wait_ticks = pause;
}

/* ---- Walking ------------------------------------------------------------------------ */

/* The key of each way, indexed by MapDir. */
static const Button k_dir_button[MAP_DIR_COUNT] = {
    BUTTON_UP, BUTTON_DOWN, BUTTON_LEFT, BUTTON_RIGHT
};

/* The way the keys ask to go: a fresh press first, else any that is held. -1: none. */
static int wanted_dir(const Input *input)
{
    for (int dir = 0; dir < MAP_DIR_COUNT; dir++) {
        if (input_was_pressed(input, k_dir_button[dir])) {
            return dir;
        }
    }
    for (int dir = 0; dir < MAP_DIR_COUNT; dir++) {
        if (input_is_held(input, k_dir_button[dir])) {
            return dir;
        }
    }
    return -1;
}

static float length_between(const WorldMap *map, int a, int b)
{
    const Vec2 from = worldmap_node_feet(map, a);
    const Vec2 to = worldmap_node_feet(map, b);
    return hypotf(to.x - from.x, to.y - from.y);
}

static void set_off(WorldMap *map, int next)
{
    map->to = next;
    map->walked = 0.0f;
    map->path_length = length_between(map, map->node, next);
    map->events |= WORLDMAP_EVENT_STEP;
}

static void face_along(WorldMap *map, int from, int to)
{
    const float dx = worldmap_node_feet(map, to).x - worldmap_node_feet(map, from).x;
    if (dx < -0.5f) {
        map->world.player.facing = FACING_LEFT;
    } else if (dx > 0.5f) {
        map->world.player.facing = FACING_RIGHT;
    }
}

static void read_keys(WorldMap *map, const Input *input, bool escape)
{
    if (escape) {
        map->leaving = WORLDMAP_OUTCOME_MENU;
        map->leaving_ticks = 1;
        map->events |= WORLDMAP_EVENT_BACK;
        return;
    }
    if (map->to != MAP_NO_NODE) {
        /* Walking: pressing the way back turns him round on the path. */
        for (int dir = 0; dir < MAP_DIR_COUNT; dir++) {
            if (input_was_pressed(input, k_dir_button[dir]) &&
                world_neighbour(map->def, map->to, (MapDir)dir) == map->node) {
                const int back = map->node;
                map->node = map->to;
                map->to = back;
                map->walked = map->path_length - map->walked;
                break;
            }
        }
        return;
    }
    const int dir = wanted_dir(input);
    if (dir >= 0) {
        const int next = world_neighbour(map->def, map->node, (MapDir)dir);
        if (next != MAP_NO_NODE && map->open[next] &&
            world_path_open(map->def, &map->progress, map->open, map->node, next)) {
            set_off(map, next);
            return;
        }
        if (next != MAP_NO_NODE && input_was_pressed(input, k_dir_button[dir])) {
            map->events |= WORLDMAP_EVENT_BLOCKED;     /* a closed path: not yet */
            return;
        }
        /* No path that way: a key held on the side does not stop him choosing. */
    }
    if (menu_input_chooses(input) && map->def->nodes[map->node].stage != MAP_NO_STAGE) {
        map->chosen = map->node;
        map->leaving = WORLDMAP_OUTCOME_ENTER;
        map->leaving_ticks = 1;
        map->hop_ticks = 1;
        map->events |= WORLDMAP_EVENT_ENTER;
    }
}

static void walk(WorldMap *map)
{
    if (map->to == MAP_NO_NODE) {
        return;
    }
    map->walked += MAP_WALK_SPEED * TICK_DT;
    if (map->walked >= map->path_length) {
        map->node = map->to;
        map->to = MAP_NO_NODE;
        map->walked = 0.0f;
        map->events |= WORLDMAP_EVENT_ARRIVE;
    }
}

/* Puts Bernie where the map says, with the pose that goes with it. */
static void place_bernie(WorldMap *map)
{
    Player *player = &map->world.player;
    const Vec2 feet = worldmap_bernie_feet(map);
    const bool walking = map->to != MAP_NO_NODE && map->leaving_ticks == 0;

    if (walking) {
        face_along(map, map->node, map->to);
        player->walk_distance += MAP_WALK_SPEED * TICK_DT;
    }
    player->body.vel = (Vec2){ walking ? (float)player->facing * MAP_WALK_SPEED : 0.0f, 0.0f };
    player->on_ground = true;
    player->jumping = false;

    float lift = 0.0f;
    if (map->hop_ticks > 0 && map->hop_ticks <= HOP_TICKS) {
        const float t = (float)map->hop_ticks / (float)HOP_TICKS;
        lift = (float)HOP_HEIGHT * 4.0f * t * (1.0f - t);
        player->body.vel.y = -(float)HOP_HEIGHT * 4.0f * (1.0f - 2.0f * t) /
                             ((float)HOP_TICKS * TICK_DT);
        player->on_ground = false;
        player->jumping = t < 0.5f;
    }
    player->body.pos = (Vec2){ feet.x - player->body.size.x / 2.0f,
                               feet.y - player->body.size.y - lift };
}

static void advance_reveals(WorldMap *map)
{
    const int total = ticks_of(MAP_REVEAL_SECONDS);
    for (int i = 0; i < map->def->node_count; i++) {
        if (map->reveal[i] >= total) {
            map->reveal[i] = WORLDMAP_REVEAL_DONE;
        } else {
            if (++map->reveal[i] == 1) {
                map->events |= WORLDMAP_EVENT_UNLOCK;
            }
        }
    }
}

void worldmap_update(WorldMap *map, const Input *input, bool escape)
{
    map->events = 0;
    map->ticks++;
    if (map->leaving_ticks == 0) {
        if (map->wait_ticks > 0) {
            map->wait_ticks--;
        } else {
            read_keys(map, input, escape);
        }
        walk(map);
    } else {
        map->leaving_ticks++;
        if (map->hop_ticks > 0) {
            map->hop_ticks++;
        }
        if (map->leaving_ticks >= ticks_of(MAP_LEAVE_SECONDS)) {
            map->outcome = map->leaving;
        }
    }
    advance_reveals(map);
    place_bernie(map);

    /* The friendly snowman looks round, as it does in the menu (game_update would). */
    const Body *body = &map->world.player.body;
    snowmen_update(&map->world.snowmen, &map->world.map, &map->world.foe_balls,
                   (Vec2){ body->pos.x + body->size.x / 2.0f, body->pos.y + body->size.y / 2.0f },
                   body->size, body->vel, (float)map->view_w);
}
