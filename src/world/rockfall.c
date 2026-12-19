/*
 * rockfall.[ch] - Abandoned Mine's falling rock (see rockfall.h).
 */
#include "world/rockfall.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/enemy_ramp.h"

#define ROCKFALL_STREAM 0xCA7E1A55u

void rockfall_clear(RockfallField *field, uint32_t seed)
{
    memset(field, 0, sizeof *field);
    rng_seed(&field->rng, rng_hash(seed ^ ROCKFALL_STREAM));
}

static Rock *take_slot(RockfallField *field)
{
    for (int i = 0; i < MAX_ROCKS; i++) {
        if (!field->items[i].active) {
            memset(&field->items[i], 0, sizeof field->items[i]);
            field->items[i].active = true;
            return &field->items[i];
        }
    }
    return NULL;
}

bool rockfall_add_stalactite(RockfallField *field, float x, float roof_y, bool drops, int variant)
{
    Rock *rock = take_slot(field);
    if (rock == NULL) {
        return false;
    }
    rock->kind = ROCK_STALACTITE;
    rock->state = ROCK_HANGING;
    rock->drops = drops;
    rock->variant = variant;
    rock->body.size = (Vec2){ STALACTITE_WIDTH_PX, STALACTITE_LENGTH_PX };
    rock->body.pos = (Vec2){ x - STALACTITE_WIDTH_PX / 2.0f, roof_y };
    return true;
}

bool rockfall_add_zone(RockfallField *field, int first_col, int last_col)
{
    for (int i = 0; i < MAX_CAVEIN_ZONES; i++) {
        if (!field->zones[i].active) {
            field->zones[i] = (CaveInZone){ .active = true, .first_col = first_col, .last_col = last_col, .timer = -1.0f };
            return true;
        }
    }
    return false;
}

void rockfall_set_ramp(RockfallField *field, float x, float y)
{
    field->ramp = (BoulderRamp){ .active = true, .top_x = x, .top_y = y, .timer = BOULDER_GAP };
}

int rockfall_place_stalactites(RockfallField *field, const TileMap *map, uint32_t seed, int first_col, int last_col)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ ROCKFALL_STREAM ^ 0x57A1u));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, STALACTITE_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        if (!tilemap_is_solid(map, col, CAVE_ROOF_ROWS - 1) || tilemap_get(map, col, CAVE_ROOF_ROWS) != TILE_EMPTY) {
            col++;
            continue;
        }
        const bool drops = rng_percent(&rng, STALACTITE_DROP_PERCENT);
        if (rockfall_add_stalactite(field, ((float)col + 0.5f) * (float)TILE_SIZE, (float)(CAVE_ROOF_ROWS * TILE_SIZE), drops, (int)(rng_hash(seed + (uint32_t)col) % 3u))) {
            placed++;
        }
        col += rng_range(&rng, STALACTITE_GAP_MIN_COLS, STALACTITE_GAP_MAX_COLS);
    }
    return placed;
}

Rect rock_rect(const Rock *rock)
{
    return body_rect(&rock->body);
}

static void spawn_dropper(RockfallField *field, RockKind kind, float x, float size, RockState state)
{
    Rock *rock = take_slot(field);
    if (rock == NULL) {
        return;
    }
    rock->kind = kind;
    rock->state = state;
    rock->body.size = (Vec2){ size, size };
    rock->body.pos = (Vec2){ x - size / 2.0f, (float)(CAVE_ROOF_ROWS * TILE_SIZE) };
    rock->variant = (int)(rng_next(&field->rng) % 3u);
}

static void update_zone(RockfallField *field, CaveInZone *zone, Vec2 target, bool target_ok)
{
    const float left = (float)(zone->first_col * TILE_SIZE);
    const float right = (float)((zone->last_col + 1) * TILE_SIZE);
    const bool inside = target_ok && target.x >= left && target.x <= right;
    if (!inside) {
        zone->timer = -1.0f;
        zone->woke = false;
        return;
    }
    if (zone->timer < 0.0f) {
        zone->timer = 0.0f;
        zone->next_pebble = 0.0f;
        zone->next_rock = CAVEIN_PEBBLE_TIME;
    }
    if (!zone->woke) {
        zone->woke = true;
        field->events |= ROCK_EVENT_CREAK;
        field->event_x = target.x;
    }
    zone->timer += TICK_DT;
    if (zone->timer < CAVEIN_PEBBLE_TIME && zone->timer >= zone->next_pebble) {
        zone->next_pebble += CAVEIN_PEBBLE_GAP;
        spawn_dropper(field, ROCK_PEBBLE, rng_float(&field->rng, left, right), PEBBLE_SIZE_PX, ROCK_DROPPING);
        field->events |= ROCK_EVENT_PATTER;
        field->event_x = target.x;
    }
    if (zone->timer >= zone->next_rock - CAVEIN_ROCK_WARN && zone->timer < zone->next_rock - CAVEIN_ROCK_WARN + TICK_DT) {
        const float x = clampf(target.x + rng_float(&field->rng, -22.0f, 22.0f), left + ROCK_SIZE_PX, right - ROCK_SIZE_PX);
        spawn_dropper(field, ROCK_FALLING, x, ROCK_SIZE_PX, ROCK_WARNING);     /* dust over its column first */
    }
    if (zone->timer >= zone->next_rock) {
        zone->next_rock += CAVEIN_ROCK_GAP;
    }
}

/* It hits something and bursts: for ROCK_SHATTER_TIME `timer` is the seconds since, and the painter flies the pieces from it. */
static void break_rock(Rock *rock)
{
    rock->state = ROCK_BROKEN;
    rock->timer = 0.0f;
    rock->events |= ROCK_EVENT_LAND;
}

static void update_rock(Rock *rock, const TileMap *map, Vec2 target, bool target_ok)
{
    rock->events = 0;
    rock->timer += TICK_DT;
    switch (rock->state) {
    case ROCK_HANGING:
        if (rock->drops && target_ok && fabsf(target.x - (rock->body.pos.x + rock->body.size.x / 2.0f)) < STALACTITE_TRIGGER_PX && target.y > rock->body.pos.y) {
            rock->state = ROCK_WARNING;
            rock->timer = 0.0f;
            rock->events |= ROCK_EVENT_CREAK;
        }
        break;
    case ROCK_WARNING:
        if (rock->timer >= (rock->kind == ROCK_STALACTITE ? STALACTITE_SHAKE_TIME : CAVEIN_ROCK_WARN)) {
            rock->state = ROCK_DROPPING;
            rock->timer = 0.0f;
            rock->events |= ROCK_EVENT_DROP;
        }
        break;
    case ROCK_DROPPING:
    case ROCK_ROLLING: {
        const bool rolling = rock->state == ROCK_ROLLING;
        rock->body.vel.y = minf(rock->body.vel.y + ROCK_GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED * 1.4f);
        if (rolling) {
            rock->body.vel.x = -BOULDER_SPEED_PX;
        }
        const Contacts contacts = physics_move(map, &rock->body, TICK_DT);
        if (!rolling && contacts.bottom) {
            break_rock(rock);
        } else if (rolling && (contacts.left || rock->body.pos.y > (float)SCREEN_H)) {
            break_rock(rock);                                                   /* it smashes at the foot of the ramp's wall, or falls into a pit */
        } else if (!rolling && rock->body.pos.y > (float)SCREEN_H) {
            rock->active = false;
        }
        break;
    }
    case ROCK_BROKEN:
    default:
        if (rock->kind == ROCK_PEBBLE || rock->timer >= ROCK_SHATTER_TIME) {
            rock->active = false;
        }
        break;
    }
}

static void update_ramp(RockfallField *field, Vec2 target, bool target_ok)
{
    BoulderRamp *ramp = &field->ramp;
    if (!ramp->active) {
        return;
    }
    const bool near = target_ok && fabsf(target.x - ramp->top_x) < BOULDER_TRIGGER_PX;
    if (!near) {
        ramp->timer = BOULDER_GAP;
        return;
    }
    ramp->timer -= TICK_DT;
    if (ramp->timer <= 0.0f) {
        ramp->timer = BOULDER_GAP;
        Rock *rock = take_slot(field);
        if (rock != NULL) {
            rock->kind = ROCK_BOULDER;
            rock->state = ROCK_ROLLING;
            rock->body.size = (Vec2){ BOULDER_SIZE_PX, BOULDER_SIZE_PX };
            rock->body.pos = (Vec2){ ramp->top_x - BOULDER_SIZE_PX / 2.0f, ramp->top_y - BOULDER_SIZE_PX };
            rock->variant = (int)(rng_next(&field->rng) % 3u);
            field->events |= ROCK_EVENT_ROLL;
            field->event_x = ramp->top_x;
        }
    }
}

void rockfall_update(RockfallField *field, const TileMap *map, Vec2 target, bool target_ok)
{
    field->events = 0;
    for (int i = 0; i < MAX_CAVEIN_ZONES; i++) {
        if (field->zones[i].active) {
            update_zone(field, &field->zones[i], target, target_ok);
        }
    }
    update_ramp(field, target, target_ok);
    for (int i = 0; i < MAX_ROCKS; i++) {
        if (field->items[i].active) {
            update_rock(&field->items[i], map, target, target_ok);
        }
    }
}

int rockfall_touching(const RockfallField *field, Rect body)
{
    for (int i = 0; i < MAX_ROCKS; i++) {
        const Rock *rock = &field->items[i];
        const bool hurts = rock->state == ROCK_HANGING || rock->state == ROCK_DROPPING || rock->state == ROCK_ROLLING || (rock->state == ROCK_WARNING && rock->kind == ROCK_STALACTITE);
        if (rock->active && hurts && rock->kind != ROCK_PEBBLE && rect_overlaps(rock_rect(rock), body)) {
            return i;
        }
    }
    return -1;
}

int rockfall_count(const RockfallField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_ROCKS; i++) {
        count += field->items[i].active ? 1 : 0;
    }
    return count;
}
