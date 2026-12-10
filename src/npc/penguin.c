#include "npc/penguin.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

void penguins_clear(PenguinField *penguins)
{
    memset(penguins, 0, sizeof *penguins);
}

void penguins_set_screen(PenguinField *penguins, float left, float right)
{
    penguins->screen_left = left;
    penguins->screen_right = right;
}

static int clamp_size(int size)
{
    return size < 0 ? 0 : (size >= PENGUIN_SIZES ? PENGUIN_SIZES - 1 : size);
}

float penguin_height(int size)
{
    const float t = (float)clamp_size(size) / (float)(PENGUIN_SIZES - 1);
    const float scale = PENGUIN_MIN_SCALE + (PENGUIN_MAX_SCALE - PENGUIN_MIN_SCALE) * t;
    return roundf(PLAYER_HEIGHT * scale);
}

float penguin_width(int size)
{
    return roundf(penguin_height(size) * PENGUIN_WIDTH_RATIO);
}

int penguins_add(PenguinField *penguins, Vec2 feet, int size, Facing facing)
{
    for (int i = 0; i < MAX_PENGUINS; i++) {
        Penguin *penguin = &penguins->items[i];
        if (penguin->active) {
            continue;
        }
        memset(penguin, 0, sizeof *penguin);
        penguin->active = true;
        penguin->state = PENGUIN_WALKING;
        penguin->size = clamp_size(size);
        penguin->facing = facing;
        penguin->thrown_dir = (int)facing;
        penguin->body.size = (Vec2){ penguin_width(penguin->size),
                                   penguin_height(penguin->size) };
        penguin->body.pos = (Vec2){ feet.x - penguin->body.size.x / 2.0f,
                                  feet.y - penguin->body.size.y };
        penguin->home_x = feet.x;
        penguin->safe = feet;
        return i;
    }
    return -1;
}

Rect penguin_rect(const Penguin *penguin)
{
    return body_rect(&penguin->body);
}

bool penguin_can_be_struck(const Penguin *penguin)
{
    return penguin->active && penguin->state != PENGUIN_FLYING;
}

void penguins_make_worms(PenguinField *penguins, uint32_t seed)
{
    for (int i = 0; i < MAX_PENGUINS; i++) {
        penguins->items[i].species = SPECIES_WORM;
        penguins->items[i].colour = worm_colour_roll(seed ^ ((uint32_t)i * 0x9E3779B1u));
    }
}

int penguins_count(const PenguinField *penguins)
{
    int count = 0;
    for (int i = 0; i < MAX_PENGUINS; i++) {
        count += penguins->items[i].active ? 1 : 0;
    }
    return count;
}

/* ---- Placement ---------------------------------------------------------- */

/* The row of the ground surface in `col`, or -1 (bricks, presents or nothing). */
static int ground_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType type = tilemap_get(map, col, row);
        if (type == TILE_GROUND || type == TILE_ICE) {      /* (the lake's floor is ice) */
            return row;
        }
        if (tile_type_is_solid(type)) {
            return -1;
        }
    }
    return -1;
}

/* Rows of open air a penguin needs above the ground (the tallest is 29 px). */
#define PENGUIN_AIR_ROWS 3

/* Flat ground five tiles wide with open air over it. Gives the surface row. */
static bool spot_is_good(const TileMap *map, int col, int *surface)
{
    const int row = ground_row(map, col);
    if (row < 0) {
        return false;
    }
    for (int dc = -2; dc <= 2; dc++) {
        if (ground_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= PENGUIN_AIR_ROWS; up++) {
            if (row - up < 0 ||             /* the screen top is a ceiling */
                tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int penguins_place(PenguinField *penguins, const TileMap *map, uint32_t seed,
                  int first_col, int last_col, int gap_percent)
{
    penguins_clear(penguins);

    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xBE9C01A5u));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, PENGUIN_GAP_MIN_COLS / 2);

    while (col <= last_col && placed < MAX_PENGUINS) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const int size = rng_range(&rng, 0, PENGUIN_SIZES - 1);
        const float jitter = rng_float(&rng, -4.0f, 4.0f);
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE + jitter,
                            (float)(row * TILE_SIZE) };
        if (penguins_add(penguins, feet, size, facing) >= 0) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, PENGUIN_GAP_MIN_COLS, PENGUIN_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const Penguin *penguin)
{
    return penguin->body.pos.y + penguin->body.size.y;
}

static float centre_x(const Penguin *penguin)
{
    return penguin->body.pos.x + penguin->body.size.x / 2.0f;
}

static bool on_floor(const TileMap *map, const Penguin *penguin)
{
    const Rect below = { penguin->body.pos.x, feet_y(penguin),
                         penguin->body.size.x, 1.0f };
    return tilemap_rect_is_blocked(map, below);
}

/* Is there floor just past the front edge? False at a ledge. */
static bool floor_ahead(const TileMap *map, const Penguin *penguin)
{
    const Body *body = &penguin->body;
    const float x = penguin->facing == FACING_RIGHT ? body->pos.x + body->size.x
                                                  : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(penguin) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void fall_and_move(Penguin *penguin, const TileMap *map, Contacts *contacts)
{
    Body *body = &penguin->body;
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    *contacts = physics_move(map, body, TICK_DT);
    if (contacts->bottom) {
        penguin->safe = (Vec2){ centre_x(penguin), feet_y(penguin) };
    }
}

static void update_walking(Penguin *penguin, const TileMap *map, Vec2 target)
{
    const float dx = target.x - centre_x(penguin);
    const float dy = target.y - feet_y(penguin);
    penguin->chasing = fabsf(dx) <= PENGUIN_SIGHT_PX && fabsf(dy) <= PENGUIN_SIGHT_HEIGHT;
    const bool grounded = on_floor(map, penguin);

    float speed;
    if (penguin->chasing) {
        /* Close enough, it stands and glares: it would otherwise overshoot,
         * turn round and shuffle back and forth over him. */
        speed = fabsf(dx) > PENGUIN_STAND_OFF ? PENGUIN_CHASE_SPEED : 0.0f;
        if (speed > 0.0f) {
            penguin->facing = dx > 0.0f ? FACING_RIGHT : FACING_LEFT;
        }
    } else {
        speed = PENGUIN_PATROL_SPEED;
        if ((centre_x(penguin) - penguin->home_x) * (float)penguin->facing >
            PENGUIN_PATROL_RADIUS) {
            penguin->facing = (Facing)-(int)penguin->facing;
        }
    }
    if (grounded && speed > 0.0f && !floor_ahead(map, penguin)) {
        if (penguin->chasing) {
            speed = 0.0f;                   /* waits at the edge */
        } else {
            penguin->facing = (Facing)-(int)penguin->facing;
        }
    }

    Body *body = &penguin->body;
    body->vel.x = approachf(body->vel.x, (float)penguin->facing * speed,
                            PENGUIN_ACCEL * TICK_DT);
    Contacts contacts;
    fall_and_move(penguin, map, &contacts);
    if ((contacts.left || contacts.right) && !penguin->chasing) {
        penguin->facing = contacts.left ? FACING_RIGHT : FACING_LEFT;
    }
    penguin->walk_distance += fabsf(body->vel.x) * TICK_DT;
}

static void update_dazed(Penguin *penguin, const TileMap *map)
{
    Body *body = &penguin->body;
    body->vel.x = approachf(body->vel.x, 0.0f, PENGUIN_ACCEL * 2.0f * TICK_DT);
    Contacts contacts;
    fall_and_move(penguin, map, &contacts);
    penguin->timer -= TICK_DT;
    if (penguin->timer <= 0.0f) {
        penguin->state = PENGUIN_WALKING;
        penguin->home_x = centre_x(penguin);
        penguin->timer = 0.0f;
    }
}

/* Back on its feet where it last stood (it fell into a pit or never landed). */
static void put_back(Penguin *penguin)
{
    penguin->body.pos = (Vec2){ penguin->safe.x - penguin->body.size.x / 2.0f,
                              penguin->safe.y - penguin->body.size.y };
    penguin->body.vel = (Vec2){ 0.0f, 0.0f };
    penguin->state = PENGUIN_DAZED;
    penguin->timer = PENGUIN_DAZE_TIME;
}

/*
 * A banished penguin flies the same arc but through everything, and is gone
 * once it is off the screen (or, with no screen to leave, at the end of the
 * arc). It never lands.
 */
static void update_banished(Penguin *penguin, const PenguinField *field,
                            const TileMap *map)
{
    Body *body = &penguin->body;
    penguin->timer += TICK_DT;
    body->vel.y = minf(body->vel.y + PENGUIN_THROW_GRAVITY * TICK_DT,
                       PLAYER_MAX_FALL_SPEED);
    body->pos.x += body->vel.x * TICK_DT;
    body->pos.y += body->vel.y * TICK_DT;

    bool gone = body->pos.y > tilemap_pixel_height(map) + body->size.y ||
                penguin->timer > PENGUIN_MAX_FLIGHT;
    if (field->screen_right > field->screen_left) {
        gone = gone || centre_x(penguin) < field->screen_left - body->size.x ||
               centre_x(penguin) > field->screen_right + body->size.x;
    } else {
        gone = gone || penguin->timer >= 2.0f * PENGUIN_THROW_SPEED_Y /
                                           PENGUIN_THROW_GRAVITY;
    }
    if (gone) {
        penguin->active = false;
    }
}

/*
 * A thrown walker is to land past the edge of the screen, out of sight, and walk back; if that spot is a pit (the cave is
 * full of lava) it would fall in and be put back where it was, in plain view. So it lands on the first firm ground at its
 * own height from there on (a floor two tiles wide with room above), within PENGUIN_LAND_SEARCH_PX. Where the spot is
 * already ground, or there is none in reach, the throw stays as it was.
 */
static void aim_throw(Penguin *penguin, const TileMap *map)
{
    const float flight = 2.0f * PENGUIN_THROW_SPEED_Y / PENGUIN_THROW_GRAVITY;
    const int toward = penguin->thrown_dir;
    const float from = centre_x(penguin);
    const float target = from + penguin->body.vel.x * flight;
    const int row = (int)floorf(feet_y(penguin) / (float)TILE_SIZE + 0.5f);
    for (float reach = 0.0f; reach <= PENGUIN_LAND_SEARCH_PX; reach += (float)TILE_SIZE) {
        const float x = target + (float)toward * reach;
        const int col = (int)floorf(x / (float)TILE_SIZE);
        if (tilemap_is_solid(map, col, row) && tilemap_is_solid(map, col + toward, row) &&
            !tilemap_is_solid(map, col, row - 1) && !tilemap_is_solid(map, col, row - 2)) {
            penguin->body.vel.x = (x - from) / flight;
            return;
        }
    }
}

static void update_flying(Penguin *penguin, const TileMap *map)
{
    Body *body = &penguin->body;
    if (!penguin->aimed) {
        penguin->aimed = true;
        aim_throw(penguin, map);
    }
    penguin->timer += TICK_DT;
    body->vel.y = minf(body->vel.y + PENGUIN_THROW_GRAVITY * TICK_DT,
                       PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);

    if (body->pos.y > tilemap_pixel_height(map) ||
        penguin->timer > PENGUIN_MAX_FLIGHT) {
        put_back(penguin);
    } else if (contacts.bottom) {
        penguin->state = PENGUIN_DAZED;
        penguin->timer = PENGUIN_DAZE_TIME;
        body->vel = (Vec2){ 0.0f, 0.0f };
        penguin->safe = (Vec2){ centre_x(penguin), feet_y(penguin) };
    }
}

void penguins_update(PenguinField *penguins, const TileMap *map, Vec2 target)
{
    for (int i = 0; i < MAX_PENGUINS; i++) {
        Penguin *penguin = &penguins->items[i];
        if (!penguin->active) {
            continue;
        }
        penguin->events = 0;
        if (penguin->state != PENGUIN_FLYING) {
            bool thawed = false;
            if (freeze_tick(&penguin->frozen, &thawed)) {
                penguin->body.vel.x = 0.0f;         /* a block of ice: it does not walk, glare, or recover */
                continue;
            }
            if (thawed) {
                penguin->events |= PENGUIN_EVENT_THAWED;
            }
        }
        if (penguin->state == PENGUIN_FLYING && penguin->banished) {
            update_banished(penguin, penguins, map);
        } else if (penguin->state == PENGUIN_FLYING) {
            update_flying(penguin, map);
        } else if (penguin->state == PENGUIN_DAZED) {
            update_dazed(penguin, map);       /* always: it finishes recovering */
        } else if (fabsf(centre_x(penguin) - target.x) > PENGUIN_ACTIVE_PX) {
            continue;                   /* too far away to matter: it waits */
        } else {
            update_walking(penguin, map, target);
        }
    }
}

/* ---- Strikes and touches ------------------------------------------------- */

int penguins_freeze(PenguinField *penguins, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_PENGUINS; i++) {
        Penguin *penguin = &penguins->items[i];
        if (!penguin->active || penguin->state == PENGUIN_FLYING || !rect_overlaps(penguin_rect(penguin), area)) {
            continue;
        }
        if (freeze_start(&penguin->frozen)) {
            penguin->events |= PENGUIN_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

bool penguins_throw(PenguinField *penguins, int index, int dir)
{
    if (index < 0 || index >= MAX_PENGUINS ||
        !penguin_can_be_struck(&penguins->items[index])) {
        return false;
    }
    Penguin *penguin = &penguins->items[index];
    penguin->frozen = 0.0f;                     /* (a blow breaks the ice) */
    const float flight = 2.0f * PENGUIN_THROW_SPEED_Y / PENGUIN_THROW_GRAVITY;
    const int toward = dir < 0 ? -1 : 1;

    /* Far enough to land past the edge of the screen it is thrown toward. */
    float range = PENGUIN_DEFAULT_RANGE;
    if (penguins->screen_right > penguins->screen_left) {
        const float edge = toward > 0 ? penguins->screen_right : penguins->screen_left;
        range = (edge - centre_x(penguin)) * (float)toward + PENGUIN_THROW_MARGIN;
        range = clampf(range, PENGUIN_MIN_RANGE,
                       penguins->screen_right - penguins->screen_left +
                           PENGUIN_THROW_MARGIN);
    }
    penguin->banished = penguin->state == PENGUIN_DAZED;     /* a second blow */
    penguin->state = PENGUIN_FLYING;
    penguin->timer = 0.0f;
    penguin->chasing = false;
    penguin->aimed = false;
    penguin->thrown_dir = toward;
    penguin->facing = (Facing)-penguin->thrown_dir;    /* looking back at who did it */
    penguin->body.vel = (Vec2){ (float)toward * range / flight,
                              -PENGUIN_THROW_SPEED_Y };
    return true;
}

int penguins_strike(PenguinField *penguins, Rect area, int dir)
{
    int struck = 0;
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &penguins->items[i];
        if (penguin_can_be_struck(penguin) && rect_overlaps(area, penguin_rect(penguin)) &&
            penguins_throw(penguins, i, dir)) {
            struck++;
        }
    }
    return struck;
}

int penguins_touching(const PenguinField *penguins, Rect body)
{
    int best = -1;
    float best_distance = 0.0f;
    for (int i = 0; i < MAX_PENGUINS; i++) {
        const Penguin *penguin = &penguins->items[i];
        if (!penguin->active || penguin->state != PENGUIN_WALKING || penguin->frozen > 0.0f) {
            continue;
        }
        Rect box = penguin_rect(penguin);
        box.x += PENGUIN_BODY_INSET;
        box.w -= 2.0f * PENGUIN_BODY_INSET;
        if (!rect_overlaps(box, body)) {
            continue;
        }
        const float distance = fabsf(centre_x(penguin) - (body.x + body.w / 2.0f));
        if (best < 0 || distance < best_distance) {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}
