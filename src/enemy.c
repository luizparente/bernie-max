#include "enemy.h"

#include <math.h>
#include <string.h>

#include "config.h"
#include "mathutil.h"
#include "rng.h"

void enemies_clear(EnemyField *enemies)
{
    memset(enemies, 0, sizeof *enemies);
}

void enemies_set_screen(EnemyField *enemies, float left, float right)
{
    enemies->screen_left = left;
    enemies->screen_right = right;
}

static int clamp_size(int size)
{
    return size < 0 ? 0 : (size >= ENEMY_SIZES ? ENEMY_SIZES - 1 : size);
}

float enemy_height(int size)
{
    const float t = (float)clamp_size(size) / (float)(ENEMY_SIZES - 1);
    const float scale = ENEMY_MIN_SCALE + (ENEMY_MAX_SCALE - ENEMY_MIN_SCALE) * t;
    return roundf(PLAYER_HEIGHT * scale);
}

float enemy_width(int size)
{
    return roundf(enemy_height(size) * ENEMY_WIDTH_RATIO);
}

int enemies_add(EnemyField *enemies, Vec2 feet, int size, Facing facing)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *enemy = &enemies->items[i];
        if (enemy->active) {
            continue;
        }
        memset(enemy, 0, sizeof *enemy);
        enemy->active = true;
        enemy->state = ENEMY_WALKING;
        enemy->size = clamp_size(size);
        enemy->facing = facing;
        enemy->thrown_dir = (int)facing;
        enemy->body.size = (Vec2){ enemy_width(enemy->size),
                                   enemy_height(enemy->size) };
        enemy->body.pos = (Vec2){ feet.x - enemy->body.size.x / 2.0f,
                                  feet.y - enemy->body.size.y };
        enemy->home_x = feet.x;
        enemy->safe = feet;
        return i;
    }
    return -1;
}

Rect enemy_rect(const Enemy *enemy)
{
    return body_rect(&enemy->body);
}

bool enemy_can_be_struck(const Enemy *enemy)
{
    return enemy->active && enemy->state != ENEMY_FLYING;
}

int enemies_count(const EnemyField *enemies)
{
    int count = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        count += enemies->items[i].active ? 1 : 0;
    }
    return count;
}

/* ---- Placement ---------------------------------------------------------- */

/* The row of the ground surface in `col`, or -1 (bricks, presents or nothing). */
static int ground_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType type = tilemap_get(map, col, row);
        if (type == TILE_GROUND) {
            return row;
        }
        if (tile_type_is_solid(type)) {
            return -1;
        }
    }
    return -1;
}

/* Rows of open air a penguin needs above the ground (the tallest is 29 px). */
#define ENEMY_AIR_ROWS 3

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
        for (int up = 1; up <= ENEMY_AIR_ROWS; up++) {
            if (row - up < 0 ||             /* the screen top is a ceiling */
                tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int enemies_place(EnemyField *enemies, const TileMap *map, uint32_t seed,
                  int first_col, int last_col)
{
    enemies_clear(enemies);

    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xBE9C01A5u));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, ENEMY_GAP_MIN_COLS / 2);

    while (col <= last_col && placed < MAX_ENEMIES) {
        int row;
        if (!spot_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const int size = rng_range(&rng, 0, ENEMY_SIZES - 1);
        const float jitter = rng_float(&rng, -4.0f, 4.0f);
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE + jitter,
                            (float)(row * TILE_SIZE) };
        if (enemies_add(enemies, feet, size, facing) >= 0) {
            placed++;
        }
        col += rng_range(&rng, ENEMY_GAP_MIN_COLS, ENEMY_GAP_MAX_COLS);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const Enemy *enemy)
{
    return enemy->body.pos.y + enemy->body.size.y;
}

static float centre_x(const Enemy *enemy)
{
    return enemy->body.pos.x + enemy->body.size.x / 2.0f;
}

static bool on_floor(const TileMap *map, const Enemy *enemy)
{
    const Rect below = { enemy->body.pos.x, feet_y(enemy),
                         enemy->body.size.x, 1.0f };
    return tilemap_rect_is_blocked(map, below);
}

/* Is there floor just past the front edge? False at a ledge. */
static bool floor_ahead(const TileMap *map, const Enemy *enemy)
{
    const Body *body = &enemy->body;
    const float x = enemy->facing == FACING_RIGHT ? body->pos.x + body->size.x
                                                  : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(enemy) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static void fall_and_move(Enemy *enemy, const TileMap *map, Contacts *contacts)
{
    Body *body = &enemy->body;
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    *contacts = physics_move(map, body, TICK_DT);
    if (contacts->bottom) {
        enemy->safe = (Vec2){ centre_x(enemy), feet_y(enemy) };
    }
}

static void update_walking(Enemy *enemy, const TileMap *map, Vec2 target)
{
    const float dx = target.x - centre_x(enemy);
    const float dy = target.y - feet_y(enemy);
    enemy->chasing = fabsf(dx) <= ENEMY_SIGHT_PX && fabsf(dy) <= ENEMY_SIGHT_HEIGHT;
    const bool grounded = on_floor(map, enemy);

    float speed;
    if (enemy->chasing) {
        /* Close enough, it stands and glares: it would otherwise overshoot,
         * turn round and shuffle back and forth over him. */
        speed = fabsf(dx) > ENEMY_STAND_OFF ? ENEMY_CHASE_SPEED : 0.0f;
        if (speed > 0.0f) {
            enemy->facing = dx > 0.0f ? FACING_RIGHT : FACING_LEFT;
        }
    } else {
        speed = ENEMY_PATROL_SPEED;
        if ((centre_x(enemy) - enemy->home_x) * (float)enemy->facing >
            ENEMY_PATROL_RADIUS) {
            enemy->facing = (Facing)-(int)enemy->facing;
        }
    }
    if (grounded && speed > 0.0f && !floor_ahead(map, enemy)) {
        if (enemy->chasing) {
            speed = 0.0f;                   /* waits at the edge */
        } else {
            enemy->facing = (Facing)-(int)enemy->facing;
        }
    }

    Body *body = &enemy->body;
    body->vel.x = approachf(body->vel.x, (float)enemy->facing * speed,
                            ENEMY_ACCEL * TICK_DT);
    Contacts contacts;
    fall_and_move(enemy, map, &contacts);
    if ((contacts.left || contacts.right) && !enemy->chasing) {
        enemy->facing = contacts.left ? FACING_RIGHT : FACING_LEFT;
    }
    enemy->walk_distance += fabsf(body->vel.x) * TICK_DT;
}

static void update_dazed(Enemy *enemy, const TileMap *map)
{
    Body *body = &enemy->body;
    body->vel.x = approachf(body->vel.x, 0.0f, ENEMY_ACCEL * 2.0f * TICK_DT);
    Contacts contacts;
    fall_and_move(enemy, map, &contacts);
    enemy->timer -= TICK_DT;
    if (enemy->timer <= 0.0f) {
        enemy->state = ENEMY_WALKING;
        enemy->home_x = centre_x(enemy);
        enemy->timer = 0.0f;
    }
}

/* Back on its feet where it last stood (it fell into a pit or never landed). */
static void put_back(Enemy *enemy)
{
    enemy->body.pos = (Vec2){ enemy->safe.x - enemy->body.size.x / 2.0f,
                              enemy->safe.y - enemy->body.size.y };
    enemy->body.vel = (Vec2){ 0.0f, 0.0f };
    enemy->state = ENEMY_DAZED;
    enemy->timer = ENEMY_DAZE_TIME;
}

/*
 * A banished penguin flies the same arc but through everything, and is gone
 * once it is off the screen (or, with no screen to leave, at the end of the
 * arc). It never lands.
 */
static void update_banished(Enemy *enemy, const EnemyField *field,
                            const TileMap *map)
{
    Body *body = &enemy->body;
    enemy->timer += TICK_DT;
    body->vel.y = minf(body->vel.y + ENEMY_THROW_GRAVITY * TICK_DT,
                       PLAYER_MAX_FALL_SPEED);
    body->pos.x += body->vel.x * TICK_DT;
    body->pos.y += body->vel.y * TICK_DT;

    bool gone = body->pos.y > tilemap_pixel_height(map) + body->size.y ||
                enemy->timer > ENEMY_MAX_FLIGHT;
    if (field->screen_right > field->screen_left) {
        gone = gone || centre_x(enemy) < field->screen_left - body->size.x ||
               centre_x(enemy) > field->screen_right + body->size.x;
    } else {
        gone = gone || enemy->timer >= 2.0f * ENEMY_THROW_SPEED_Y /
                                           ENEMY_THROW_GRAVITY;
    }
    if (gone) {
        enemy->active = false;
    }
}

static void update_flying(Enemy *enemy, const TileMap *map)
{
    Body *body = &enemy->body;
    enemy->timer += TICK_DT;
    body->vel.y = minf(body->vel.y + ENEMY_THROW_GRAVITY * TICK_DT,
                       PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);

    if (body->pos.y > tilemap_pixel_height(map) ||
        enemy->timer > ENEMY_MAX_FLIGHT) {
        put_back(enemy);
    } else if (contacts.bottom) {
        enemy->state = ENEMY_DAZED;
        enemy->timer = ENEMY_DAZE_TIME;
        body->vel = (Vec2){ 0.0f, 0.0f };
        enemy->safe = (Vec2){ centre_x(enemy), feet_y(enemy) };
    }
}

void enemies_update(EnemyField *enemies, const TileMap *map, Vec2 target)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *enemy = &enemies->items[i];
        if (!enemy->active) {
            continue;
        }
        if (enemy->state == ENEMY_FLYING && enemy->banished) {
            update_banished(enemy, enemies, map);
        } else if (enemy->state == ENEMY_FLYING) {
            update_flying(enemy, map);
        } else if (enemy->state == ENEMY_DAZED) {
            update_dazed(enemy, map);       /* always: it finishes recovering */
        } else if (fabsf(centre_x(enemy) - target.x) > ENEMY_ACTIVE_PX) {
            continue;                   /* too far away to matter: it waits */
        } else {
            update_walking(enemy, map, target);
        }
    }
}

/* ---- Strikes and touches ------------------------------------------------- */

bool enemies_throw(EnemyField *enemies, int index, int dir)
{
    if (index < 0 || index >= MAX_ENEMIES ||
        !enemy_can_be_struck(&enemies->items[index])) {
        return false;
    }
    Enemy *enemy = &enemies->items[index];
    const float flight = 2.0f * ENEMY_THROW_SPEED_Y / ENEMY_THROW_GRAVITY;
    const int toward = dir < 0 ? -1 : 1;

    /* Far enough to land past the edge of the screen it is thrown toward. */
    float range = ENEMY_DEFAULT_RANGE;
    if (enemies->screen_right > enemies->screen_left) {
        const float edge = toward > 0 ? enemies->screen_right : enemies->screen_left;
        range = (edge - centre_x(enemy)) * (float)toward + ENEMY_THROW_MARGIN;
        range = clampf(range, ENEMY_MIN_RANGE,
                       enemies->screen_right - enemies->screen_left +
                           ENEMY_THROW_MARGIN);
    }
    enemy->banished = enemy->state == ENEMY_DAZED;     /* a second blow */
    enemy->state = ENEMY_FLYING;
    enemy->timer = 0.0f;
    enemy->chasing = false;
    enemy->thrown_dir = toward;
    enemy->facing = (Facing)-enemy->thrown_dir;    /* looking back at who did it */
    enemy->body.vel = (Vec2){ (float)toward * range / flight,
                              -ENEMY_THROW_SPEED_Y };
    return true;
}

int enemies_strike(EnemyField *enemies, Rect area, int dir)
{
    int struck = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &enemies->items[i];
        if (enemy_can_be_struck(enemy) && rect_overlaps(area, enemy_rect(enemy)) &&
            enemies_throw(enemies, i, dir)) {
            struck++;
        }
    }
    return struck;
}

int enemies_touching(const EnemyField *enemies, Rect body)
{
    int best = -1;
    float best_distance = 0.0f;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &enemies->items[i];
        if (!enemy->active || enemy->state != ENEMY_WALKING) {
            continue;
        }
        Rect box = enemy_rect(enemy);
        box.x += ENEMY_BODY_INSET;
        box.w -= 2.0f * ENEMY_BODY_INSET;
        if (!rect_overlaps(box, body)) {
            continue;
        }
        const float distance = fabsf(centre_x(enemy) - (body.x + body.w / 2.0f));
        if (best < 0 || distance < best_distance) {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}
