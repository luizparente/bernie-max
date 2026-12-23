/*
 * steam_macaque.c - See steam_macaque.h.
 */
#include "npc/steam_macaque.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define MACAQUE_STREAM 0x5A0E1A17u
#define MACAQUE_VARIANTS 3

void steam_macaques_clear(SteamMacaqueField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

bool steam_macaques_add(SteamMacaqueField *field, Vec2 feet, Facing facing, uint32_t seed)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_MACAQUES; i++) {
        SteamMacaque *macaque = &field->items[i];
        if (macaque->active) {
            continue;
        }
        memset(macaque, 0, sizeof *macaque);
        macaque->active = true;
        macaque->state = MACAQUE_SCAMPERING;
        macaque->facing = (int)facing;
        macaque->variant = (int)(rng_hash(seed ^ MACAQUE_STREAM) % (uint32_t)MACAQUE_VARIANTS);
        macaque->body.size = (Vec2){ MACAQUE_WIDTH, MACAQUE_HEIGHT };
        macaque->body.pos = (Vec2){ feet.x - MACAQUE_WIDTH / 2.0f, feet.y - MACAQUE_HEIGHT };
        macaque->next_step = MACAQUE_STEP_PX;
        macaque->next_hop = MACAQUE_HOP_EVERY_PX;
        return true;
    }
    return false;
}

Rect steam_macaque_rect(const SteamMacaque *macaque)
{
    return body_rect(&macaque->body);
}

static bool can_be_hit(const SteamMacaque *macaque, Rect area)
{
    return macaque->active && macaque->state != MACAQUE_FLUNG && rect_overlaps(steam_macaque_rect(macaque), area);
}

int steam_macaques_freeze(SteamMacaqueField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_MACAQUES; i++) {
        SteamMacaque *macaque = &field->items[i];
        if (can_be_hit(macaque, area) && freeze_start(&macaque->frozen)) {
            macaque->events |= MACAQUE_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int steam_macaques_touching(const SteamMacaqueField *field, Rect body)
{
    for (int i = 0; i < MAX_MACAQUES; i++) {
        const SteamMacaque *macaque = &field->items[i];
        if (can_be_hit(macaque, body) && macaque->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int steam_macaques_count(const SteamMacaqueField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_MACAQUES; i++) {
        count += field->items[i].active ? 1 : 0;
    }
    return count;
}

int steam_macaques_strike(SteamMacaqueField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_MACAQUES; i++) {
        SteamMacaque *macaque = &field->items[i];
        if (!can_be_hit(macaque, area)) {
            continue;
        }
        macaque->state = MACAQUE_FLUNG;
        macaque->timer = 0.0f;
        macaque->frozen = 0.0f;
        macaque->facing = dir < 0 ? -1 : 1;
        macaque->body.vel = fling_launch(macaque->body.pos.x + macaque->body.size.x / 2.0f, macaque->facing, field->screen);
        macaque->events |= MACAQUE_EVENT_STRUCK;
        count++;
    }
    return count;
}

int steam_macaques_place(SteamMacaqueField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    steam_macaques_clear(field);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ MACAQUE_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, MACAQUE_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_MACAQUES) {
        int row;
        if (!bone_walk_spot(map, col, 3, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (steam_macaques_add(field, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, MACAQUE_GAP_MIN_COLS, MACAQUE_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* Whether there is something to stand on `ahead` px in front of it (a deck of planks counts). */
static bool floor_at(const TileMap *map, const SteamMacaque *macaque, float ahead)
{
    const float cx = macaque->body.pos.x + macaque->body.size.x / 2.0f;
    const float x = cx + (float)macaque->facing * (macaque->body.size.x / 2.0f + ahead);
    const int col = (int)floorf(x / (float)TILE_SIZE);
    const int row = (int)floorf((macaque->body.pos.y + macaque->body.size.y + 1.0f) / (float)TILE_SIZE);
    return tilemap_is_support(map, col, row);
}

/* Moves at `vx` with gravity; returns what it met. */
static Contacts move(SteamMacaque *macaque, const TileMap *map, float vx)
{
    macaque->body.vel.x = vx;
    macaque->body.vel.y = minf(macaque->body.vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    return physics_move(map, &macaque->body, TICK_DT);
}

static void scamper(SteamMacaque *macaque, const TileMap *map)
{
    if (!floor_at(map, macaque, 2.0f)) {
        macaque->facing = -macaque->facing;
    }
    const Contacts met = move(macaque, map, (float)macaque->facing * MACAQUE_SPEED);
    if ((met.left && macaque->facing < 0) || (met.right && macaque->facing > 0)) {
        macaque->facing = -macaque->facing;
    }
    macaque->walk_distance += MACAQUE_SPEED * TICK_DT;
    if (macaque->walk_distance >= macaque->next_step) {
        macaque->next_step += MACAQUE_STEP_PX;
        macaque->events |= MACAQUE_EVENT_STEP;
    }
    if (macaque->walk_distance >= macaque->next_hop) {
        macaque->next_hop = macaque->walk_distance + MACAQUE_HOP_EVERY_PX;
        if (floor_at(map, macaque, MACAQUE_HOP_AHEAD_PX)) {
            macaque->state = MACAQUE_CROUCHING;
            macaque->timer = 0.0f;
        }
    }
}

static void turn_to(SteamMacaque *macaque, SteamMacaqueState state)
{
    macaque->state = state;
    macaque->timer = 0.0f;
}

static void update_one(SteamMacaque *macaque, const TileMap *map, FlingScreen screen)
{
    macaque->events = 0;
    bool thawed = false;
    if (macaque->state != MACAQUE_FLUNG && freeze_tick(&macaque->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        macaque->events |= MACAQUE_EVENT_THAWED;
    }
    if (macaque->state == MACAQUE_FLUNG) {
        macaque->active = fling_step(&macaque->body, &macaque->timer, screen);
        return;
    }
    macaque->timer += TICK_DT;
    switch (macaque->state) {
    case MACAQUE_CROUCHING:
        (void)move(macaque, map, 0.0f);
        if (macaque->timer >= MACAQUE_CROUCH_TIME) {
            turn_to(macaque, MACAQUE_HOPPING);
            macaque->body.vel.y = -MACAQUE_HOP_SPEED;
            macaque->events |= MACAQUE_EVENT_HOP;
        }
        break;
    case MACAQUE_HOPPING:
        if (move(macaque, map, (float)macaque->facing * MACAQUE_SPEED).bottom) {
            turn_to(macaque, MACAQUE_LANDING);
            macaque->hops++;
            macaque->events |= MACAQUE_EVENT_LAND;
        }
        break;
    case MACAQUE_LANDING:
        (void)move(macaque, map, 0.0f);
        if (macaque->timer >= MACAQUE_LAND_TIME) {
            const bool sits = macaque->hops % MACAQUE_ADJUST_EVERY == 0;
            turn_to(macaque, sits ? MACAQUE_ADJUSTING : MACAQUE_SCAMPERING);
            macaque->events |= sits ? MACAQUE_EVENT_ADJUST : 0;
        }
        break;
    case MACAQUE_ADJUSTING:
        (void)move(macaque, map, 0.0f);
        if (macaque->timer >= MACAQUE_ADJUST_TIME) {
            turn_to(macaque, MACAQUE_SCAMPERING);
        }
        break;
    default:
        scamper(macaque, map);
        break;
    }
}

void steam_macaques_update(SteamMacaqueField *field, const TileMap *map)
{
    for (int i = 0; i < MAX_MACAQUES; i++) {
        if (field->items[i].active) {
            update_one(&field->items[i], map, field->screen);
        }
    }
}
