/*
 * kettle_wisp.c - See kettle_wisp.h.
 */
#include "npc/kettle_wisp.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define WISP_STREAM 0x0E771E57u
#define WISP_VARIANTS 1

void kettle_wisps_clear(KettleWispField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

bool kettle_wisps_add(KettleWispField *field, Vec2 feet, Facing facing, uint32_t seed)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_WISPS; i++) {
        KettleWisp *wisp = &field->items[i];
        if (wisp->active) {
            continue;
        }
        memset(wisp, 0, sizeof *wisp);
        wisp->active = true;
        wisp->state = WISP_DRIFTING;
        wisp->facing = (int)facing;
        wisp->variant = (int)(rng_hash(seed ^ WISP_STREAM) % (uint32_t)WISP_VARIANTS);
        wisp->body.size = (Vec2){ WISP_WIDTH, WISP_HEIGHT };
        wisp->body.pos = (Vec2){ feet.x - WISP_WIDTH / 2.0f, feet.y - WISP_HEIGHT };
        wisp->home = wisp->body.pos;
        return true;
    }
    return false;
}

Rect kettle_wisp_rect(const KettleWisp *wisp)
{
    return body_rect(&wisp->body);
}

static bool can_be_hit(const KettleWisp *wisp, Rect area)
{
    return wisp->active && wisp->state != WISP_FLUNG && rect_overlaps(kettle_wisp_rect(wisp), area);
}

int kettle_wisps_freeze(KettleWispField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_WISPS; i++) {
        KettleWisp *wisp = &field->items[i];
        if (can_be_hit(wisp, area) && freeze_start(&wisp->frozen)) {
            wisp->events |= WISP_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int kettle_wisps_touching(const KettleWispField *field, Rect body)
{
    for (int i = 0; i < MAX_WISPS; i++) {
        const KettleWisp *wisp = &field->items[i];
        if (can_be_hit(wisp, body) && wisp->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int kettle_wisps_count(const KettleWispField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_WISPS; i++) {
        count += field->items[i].active ? 1 : 0;
    }
    return count;
}

int kettle_wisps_strike(KettleWispField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_WISPS; i++) {
        KettleWisp *wisp = &field->items[i];
        if (!can_be_hit(wisp, area)) {
            continue;
        }
        wisp->state = WISP_FLUNG;
        wisp->timer = 0.0f;
        wisp->frozen = 0.0f;
        wisp->facing = dir < 0 ? -1 : 1;
        wisp->body.vel = fling_launch(wisp->body.pos.x + wisp->body.size.x / 2.0f, wisp->facing, field->screen);
        wisp->events |= WISP_EVENT_STRUCK;
        count++;
    }
    return count;
}

int kettle_wisps_place(KettleWispField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    kettle_wisps_clear(field);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ WISP_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, WISP_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_WISPS) {
        int row;
        if (!bone_walk_spot(map, col, 5, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) - WISP_HOVER_PX };
        if (kettle_wisps_add(field, feet, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, WISP_GAP_MIN_COLS, WISP_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

Rect kettle_wisp_cone(const KettleWisp *wisp)
{
    if (!wisp->active || wisp->state != WISP_BURSTING || wisp->frozen > 0.0f) {
        return (Rect){ 0.0f, 0.0f, 0.0f, 0.0f };
    }
    const float reach = WISP_CONE_PX * clampf(wisp->timer / WISP_BURST_TIME * 2.2f, 0.25f, 1.0f);
    const float lip = wisp->body.pos.x + wisp->body.size.x / 2.0f + (float)wisp->facing * 21.0f;
    const float top = wisp->body.pos.y + 2.0f - WISP_CONE_TALL_PX / 2.0f;      /* (the lip is near its top) */
    return (Rect){ wisp->facing > 0 ? lip : lip - reach, top, reach, WISP_CONE_TALL_PX };
}

static void update_one(KettleWisp *wisp, FlingScreen screen, Rect him)
{
    wisp->events = 0;
    bool thawed = false;
    if (wisp->state != WISP_FLUNG && freeze_tick(&wisp->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        wisp->events |= WISP_EVENT_THAWED;
    }
    if (wisp->state == WISP_FLUNG) {
        wisp->active = fling_step(&wisp->body, &wisp->timer, screen);
        return;
    }
    wisp->timer += TICK_DT;
    wisp->bob += TICK_DT;
    wisp->cooldown = maxf(wisp->cooldown - TICK_DT, 0.0f);
    const float cx = wisp->body.pos.x + wisp->body.size.x / 2.0f;
    if (wisp->state == WISP_DRIFTING) {
        const float across = him.x + him.w / 2.0f - cx;
        if (wisp->cooldown <= 0.0f && fabsf(across) <= WISP_SIGHT_PX && fabsf(him.y - wisp->body.pos.y) <= WISP_SIGHT_UP_PX) {
            wisp->facing = across < 0.0f ? -1 : 1;
            wisp->state = WISP_WHISTLING;
            wisp->timer = 0.0f;
            wisp->events |= WISP_EVENT_WHISTLE;
            return;
        }
        if ((cx - wisp->home.x) * (float)wisp->facing > WISP_ROAM_PX) {
            wisp->facing = -wisp->facing;
        }
        wisp->body.pos.x += (float)wisp->facing * WISP_SPEED * TICK_DT;
        wisp->body.pos.y = wisp->home.y + sinf(wisp->bob * 2.2f) * WISP_BOB_PX;
    } else if (wisp->state == WISP_WHISTLING && wisp->timer >= WISP_WHISTLE_TIME) {
        wisp->state = WISP_BURSTING;
        wisp->timer = 0.0f;
        wisp->events |= WISP_EVENT_BURST;
    } else if (wisp->state == WISP_BURSTING && wisp->timer >= WISP_BURST_TIME) {
        wisp->state = WISP_DRIFTING;
        wisp->timer = 0.0f;
        wisp->cooldown = WISP_COOLDOWN;
    }
}

void kettle_wisps_update(KettleWispField *field, Rect him)
{
    for (int i = 0; i < MAX_WISPS; i++) {
        if (field->items[i].active) {
            update_one(&field->items[i], field->screen, him);
        }
    }
}
