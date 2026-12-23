/*
 * geyser_toad.c - See geyser_toad.h.
 */
#include "npc/geyser_toad.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define TOAD_STREAM 0x70AD5911u
#define TOAD_VARIANTS 1

void geyser_toads_clear(GeyserToadField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

bool geyser_toads_add(GeyserToadField *field, Vec2 feet, Facing facing, uint32_t seed)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_TOADS; i++) {
        GeyserToad *toad = &field->items[i];
        if (toad->active) {
            continue;
        }
        memset(toad, 0, sizeof *toad);
        toad->active = true;
        toad->state = TOAD_SITTING;
        toad->facing = (int)facing;
        toad->variant = (int)(rng_hash(seed ^ TOAD_STREAM) % (uint32_t)TOAD_VARIANTS);
        toad->body.size = (Vec2){ TOAD_WIDTH, TOAD_HEIGHT };
        toad->body.pos = (Vec2){ feet.x - TOAD_WIDTH / 2.0f, feet.y - TOAD_HEIGHT };
        toad->spot_x[0] = feet.x;
        toad->spot_x[1] = feet.x;
        toad->floor_y = feet.y;
        return true;
    }
    return false;
}

Rect geyser_toad_rect(const GeyserToad *toad)
{
    return body_rect(&toad->body);
}

static bool can_be_hit(const GeyserToad *toad, Rect area)
{
    return toad->active && toad->state != TOAD_FLUNG && rect_overlaps(geyser_toad_rect(toad), area);
}

int geyser_toads_freeze(GeyserToadField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_TOADS; i++) {
        GeyserToad *toad = &field->items[i];
        if (can_be_hit(toad, area) && freeze_start(&toad->frozen)) {
            toad->events |= TOAD_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int geyser_toads_touching(const GeyserToadField *field, Rect body)
{
    for (int i = 0; i < MAX_TOADS; i++) {
        const GeyserToad *toad = &field->items[i];
        if (can_be_hit(toad, body) && toad->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int geyser_toads_count(const GeyserToadField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_TOADS; i++) {
        count += field->items[i].active ? 1 : 0;
    }
    return count;
}

int geyser_toads_strike(GeyserToadField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_TOADS; i++) {
        GeyserToad *toad = &field->items[i];
        if (!can_be_hit(toad, area) || toad->state == TOAD_STRUCK) {
            continue;                                             /* reeling from the last one: the same blow is not two */
        }
        count++;
        toad->timer = 0.0f;
        toad->facing = dir < 0 ? 1 : -1;
        if (++toad->blows < TOAD_BLOWS && !freeze_iced(toad->frozen)) {
            toad->state = TOAD_STRUCK;
            toad->events |= TOAD_EVENT_HURT;
            continue;
        }
        toad->state = TOAD_FLUNG;
        toad->frozen = 0.0f;
        toad->body.vel = fling_launch(toad->body.pos.x + toad->body.size.x / 2.0f, dir < 0 ? -1 : 1, field->screen);
        toad->events |= TOAD_EVENT_STRUCK;
    }
    return count;
}

bool geyser_toads_scalding(const GeyserToadField *field, Rect body, float *from_x)
{
    for (int i = 0; i < MAX_TOAD_GLOBS; i++) {
        const ToadGlob *glob = &field->globs[i];
        const ToadSplash *splash = &field->splashes[i];
        if (glob->active && rect_overlaps((Rect){ glob->pos.x - 4.0f, glob->pos.y - 4.0f, 8.0f, 8.0f }, body)) {
            *from_x = glob->pos.x;
            return true;
        }
        if (splash->active && splash->age < TOAD_SPLASH_TIME * 0.6f &&
            rect_overlaps((Rect){ splash->at.x - TOAD_SPLASH_HALF_PX, splash->at.y - 14.0f, TOAD_SPLASH_HALF_PX * 2.0f, 16.0f }, body)) {
            *from_x = splash->at.x;
            return true;
        }
    }
    return false;
}

/* The glob leaves its mouth for where he stands now: a high arc that takes TOAD_FLIGHT_TIME. */
static void spit(GeyserToadField *field, const GeyserToad *toad, Rect him)
{
    for (int i = 0; i < MAX_TOAD_GLOBS; i++) {
        ToadGlob *glob = &field->globs[i];
        if (glob->active) {
            continue;
        }
        const float x = toad->body.pos.x + toad->body.size.x / 2.0f + (float)toad->facing * 18.0f;
        const float y = toad->body.pos.y + 10.0f;
        const float t = TOAD_FLIGHT_TIME;
        *glob = (ToadGlob){ true, { x, y }, { (him.x + him.w / 2.0f - x) / t, (him.y + him.h - y) / t - 0.5f * TOAD_GLOB_GRAVITY * t }, him.y + him.h };
        return;
    }
}

static void fly_globs(GeyserToadField *field, const TileMap *map)
{
    for (int i = 0; i < MAX_TOAD_GLOBS; i++) {
        ToadSplash *splash = &field->splashes[i];
        if (splash->active) {
            splash->age += TICK_DT;
            splash->active = splash->age < TOAD_SPLASH_TIME;
        }
        ToadGlob *glob = &field->globs[i];
        if (!glob->active) {
            continue;
        }
        glob->vel.y += TOAD_GLOB_GRAVITY * TICK_DT;
        glob->pos.x += glob->vel.x * TICK_DT;
        glob->pos.y += glob->vel.y * TICK_DT;
        const bool hit = tilemap_rect_is_blocked(map, (Rect){ glob->pos.x - 2.0f, glob->pos.y - 2.0f, 4.0f, 4.0f });
        if (hit || (glob->vel.y > 0.0f && glob->pos.y >= glob->floor_y)) {
            glob->active = false;
            *splash = (ToadSplash){ true, { glob->pos.x, hit ? glob->pos.y : glob->floor_y }, 0.0f };
        }
    }
}

static void turn_to(GeyserToad *toad, GeyserToadState state)
{
    toad->state = state;
    toad->timer = 0.0f;
}

static void sit(GeyserToad *toad, Rect him)
{
    const float cx = toad->body.pos.x + toad->body.size.x / 2.0f;
    const float across = him.x + him.w / 2.0f - cx;
    if (fabsf(across) > TOAD_SIGHT_PX) {
        return;
    }
    toad->facing = across < 0.0f ? -1 : 1;
    if (toad->cooldown > 0.0f) {
        return;
    }
    if (toad->spits >= TOAD_SPITS_PER_HOP && toad->spot_x[0] != toad->spot_x[1]) {
        toad->spits = 0;
        toad->spot = 1 - toad->spot;
        toad->facing = toad->spot_x[toad->spot] < cx ? -1 : 1;
        turn_to(toad, TOAD_HOPPING);
        toad->events |= TOAD_EVENT_HOP;
    } else {
        turn_to(toad, TOAD_INFLATING);
        toad->events |= TOAD_EVENT_GURGLE;
    }
}

static void hop(GeyserToad *toad)
{
    const float u = clampf(toad->timer / TOAD_HOP_TIME, 0.0f, 1.0f);
    const float from = toad->spot_x[1 - toad->spot], to = toad->spot_x[toad->spot];
    const float across = clampf((u - 0.15f) / 0.7f, 0.0f, 1.0f);          /* it rises clear of the pool's lip before it goes anywhere, and comes down straight */
    toad->body.pos.x = from + (to - from) * across - toad->body.size.x / 2.0f;
    toad->body.pos.y = toad->floor_y - toad->body.size.y - TOAD_HOP_HEIGHT_PX * 4.0f * u * (1.0f - u);
    if (u >= 1.0f) {
        turn_to(toad, TOAD_SITTING);
        toad->cooldown = TOAD_SPIT_EVERY / 2.0f;
        toad->events |= TOAD_EVENT_LAND;
    }
}

static void update_one(GeyserToadField *field, GeyserToad *toad, Rect him)
{
    toad->events = 0;
    bool thawed = false;
    if (toad->state != TOAD_FLUNG && freeze_tick(&toad->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        toad->events |= TOAD_EVENT_THAWED;
    }
    if (toad->state == TOAD_FLUNG) {
        toad->active = fling_step(&toad->body, &toad->timer, field->screen);
        return;
    }
    toad->timer += TICK_DT;
    toad->cooldown = maxf(toad->cooldown - TICK_DT, 0.0f);
    if (toad->state == TOAD_SITTING) {
        sit(toad, him);
    } else if (toad->state == TOAD_INFLATING && toad->timer >= TOAD_INFLATE_TIME) {
        turn_to(toad, TOAD_SPITTING);
        toad->events |= TOAD_EVENT_SPIT;
        spit(field, toad, him);
    } else if (toad->state == TOAD_SPITTING && toad->timer >= TOAD_SPIT_TIME) {
        turn_to(toad, TOAD_SITTING);
        toad->cooldown = TOAD_SPIT_EVERY;
        toad->spits++;
    } else if (toad->state == TOAD_HOPPING) {
        hop(toad);
    } else if (toad->state == TOAD_STRUCK && toad->timer >= TOAD_STRUCK_TIME) {
        turn_to(toad, TOAD_SITTING);
    }
}

void geyser_toads_update(GeyserToadField *field, const TileMap *map, Rect him)
{
    fly_globs(field, map);
    for (int i = 0; i < MAX_TOADS; i++) {
        if (field->items[i].active) {
            update_one(field, &field->items[i], him);
        }
    }
}
