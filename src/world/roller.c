/*
 * roller.c - The Elf Workshop's rolling toys and their chutes (see roller.h).
 */
#include "world/roller.h"

#include <string.h>

#include "core/config.h"
#include "npc/freeze.h"
#include "core/mathutil.h"
#include "core/rng.h"

#define ROLLER_STREAM   0xA011E7B5u
#define ROLLER_POP_TIME 0.25f
#define CHUTE_RUN_COLS  5

static const float k_sizes[ROLLER_KINDS] = { 7.0f, 10.0f, 14.0f };      /* marble, ball, wheel: px across */

void rollers_clear(RollerField *rollers)
{
    memset(rollers, 0, sizeof *rollers);
}

bool rollers_add_chute(RollerField *rollers, Vec2 mouth, int dir, float phase)
{
    for (int i = 0; i < MAX_CHUTES; i++) {
        if (!rollers->chutes[i].active) {
            rollers->chutes[i] = (Chute){ .active = true, .mouth = mouth, .dir = dir < 0 ? -1 : 1, .timer = phase };
            return true;
        }
    }
    return false;
}

bool rollers_drop(RollerField *rollers, int index, uint32_t seed)
{
    if (index < 0 || index >= MAX_CHUTES || !rollers->chutes[index].active) {
        return false;
    }
    const Chute *chute = &rollers->chutes[index];
    for (int i = 0; i < MAX_ROLLERS; i++) {
        Roller *roller = &rollers->items[i];
        if (!roller->active) {
            memset(roller, 0, sizeof *roller);
            roller->active = true;
            roller->kind = (int)(rng_hash(seed ^ ROLLER_STREAM) % (uint32_t)ROLLER_KINDS);
            roller->dir = chute->dir;
            const float size = k_sizes[roller->kind];
            roller->body.size = (Vec2){ size, size };
            roller->body.pos = (Vec2){ chute->mouth.x - size / 2.0f, chute->mouth.y };
            return true;
        }
    }
    return false;
}

Rect roller_rect(const Roller *roller)
{
    return body_rect(&roller->body);
}

static int floor_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType tile = tilemap_get(map, col, row);
        if (tile == TILE_GROUND || tile == TILE_BELT) {
            return row;
        }
    }
    return -1;
}

static bool run_is_good(const TileMap *map, int col, int *surface)
{
    const int row = floor_row(map, col);
    if (row < 0) {
        return false;
    }
    for (int dc = -CHUTE_RUN_COLS / 2; dc <= CHUTE_RUN_COLS / 2; dc++) {
        if (floor_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= 4; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int rollers_place(RollerField *rollers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ ROLLER_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, CHUTE_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_CHUTES) {
        int row;
        if (!run_is_good(map, col, &row)) {
            col++;
            continue;
        }
        const int dir = rng_percent(&rng, 50) ? 1 : -1;
        const float phase = rng_float(&rng, 0.0f, ROLLER_PERIOD);
        const Vec2 mouth = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)((row - 4) * TILE_SIZE) };
        if (rollers_add_chute(rollers, mouth, dir, phase)) {
            placed++;
        }
        col += rng_range(&rng, CHUTE_GAP_MIN_COLS, CHUTE_GAP_MAX_COLS) * gap_percent / 100;
    }
    return placed;
}

static void roll(Roller *roller, const TileMap *map)
{
    Body *body = &roller->body;
    body->vel.x = (float)roller->dir * ROLLER_SPEED;
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left || contacts.right) {
        roller->dir = contacts.left ? 1 : -1;
        roller->events |= ROLLER_EVENT_BOUNCE;
    }
    roller->spin += (float)roller->dir * ROLLER_SPEED * TICK_DT * 2.0f / body->size.x;      /* radians: it rolls without slipping */
    if (body->pos.y > tilemap_pixel_height(map)) {
        roller->active = false;              /* rolled off into a pit */
    }
}

void rollers_update(RollerField *rollers, const TileMap *map, float near_x, float far_x, uint32_t seed)
{
    for (int i = 0; i < MAX_CHUTES; i++) {
        Chute *chute = &rollers->chutes[i];
        chute->events = 0;
        if (!chute->active || chute->mouth.x < near_x - ROLLER_SCREEN_MARGIN_PX || chute->mouth.x > far_x + ROLLER_SCREEN_MARGIN_PX) {
            continue;
        }
        chute->timer += TICK_DT;
        if (chute->timer >= ROLLER_PERIOD) {
            chute->timer -= ROLLER_PERIOD;
            if (rollers_drop(rollers, i, seed + (uint32_t)i * 7919u + (uint32_t)(chute->mouth.x))) {
                chute->events |= CHUTE_EVENT_DROP;
            }
        }
    }
    for (int i = 0; i < MAX_ROLLERS; i++) {
        Roller *roller = &rollers->items[i];
        if (!roller->active) {
            continue;
        }
        roller->events = 0;
        if (freeze_tick(&roller->frozen, NULL)) {
            continue;
        }
        if (roller->popped > 0.0f) {
            roller->popped += TICK_DT;
            roller->active = roller->popped < ROLLER_POP_TIME;
        } else {
            roll(roller, map);
        }
    }
}

int rollers_strike(RollerField *rollers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_ROLLERS; i++) {
        Roller *roller = &rollers->items[i];
        if (roller->active && roller->popped <= 0.0f && rect_overlaps(roller_rect(roller), area)) {
            roller->popped = TICK_DT;
            roller->events |= ROLLER_EVENT_POP;
            count++;
        }
    }
    return count;
}

int rollers_touching(const RollerField *rollers, Rect body)
{
    for (int i = 0; i < MAX_ROLLERS; i++) {
        const Roller *roller = &rollers->items[i];
        if (roller->active && roller->popped <= 0.0f && roller->frozen <= 0.0f && rect_overlaps(roller_rect(roller), body)) {
            return i;
        }
    }
    return -1;
}

int rollers_count(const RollerField *rollers)
{
    int count = 0;
    for (int i = 0; i < MAX_ROLLERS; i++) {
        count += rollers->items[i].active ? 1 : 0;
    }
    return count;
}

int rollers_chutes(const RollerField *rollers)
{
    int count = 0;
    for (int i = 0; i < MAX_CHUTES; i++) {
        count += rollers->chutes[i].active ? 1 : 0;
    }
    return count;
}
