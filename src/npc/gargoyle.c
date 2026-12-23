/*
 * gargoyle.[ch] - See gargoyle.h.
 */
#include "npc/gargoyle.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/freeze.h"
#include "world/clock_machines.h"

#define STRIKE_AT      0.18f    /* into the slam, when the hammer meets the bell */
#define GARGOYLE_ACCEL 300.0f
#define RING_START_PX  6.0f

void gargoyles_clear(GargoyleField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

bool gargoyles_add(GargoyleField *field, Vec2 feet, Facing facing)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        Gargoyle *one = &field->items[i];
        if (one->active) {
            continue;
        }
        memset(one, 0, sizeof *one);
        one->active = true;
        one->body.size = (Vec2){ GARGOYLE_WIDTH, GARGOYLE_HEIGHT };
        one->body.pos = (Vec2){ feet.x - GARGOYLE_WIDTH / 2.0f, feet.y - GARGOYLE_HEIGHT };
        one->facing = facing;
        one->hits_left = GARGOYLE_HITS;
        return true;
    }
    return false;
}

Rect gargoyle_rect(const Gargoyle *gargoyle)
{
    return body_rect(&gargoyle->body);
}

static float centre_x(const Gargoyle *gargoyle)
{
    return gargoyle->body.pos.x + gargoyle->body.size.x / 2.0f;
}

static float feet_y(const Gargoyle *gargoyle)
{
    return gargoyle->body.pos.y + gargoyle->body.size.y;
}

static void enter(Gargoyle *gargoyle, GargoyleState state)
{
    gargoyle->state = state;
    gargoyle->timer = 0.0f;
}

/* It keeps its perch: it only ever moves when a blow throws it back, and never over an edge. */
static void settle(Gargoyle *gargoyle, const TileMap *map)
{
    Body *body = &gargoyle->body;
    if (body->vel.x != 0.0f) {
        const float x = body->vel.x > 0.0f ? body->pos.x + body->size.x : body->pos.x - 2.0f;
        if (!tilemap_rect_is_blocked(map, (Rect){ x, feet_y(gargoyle) + 1.0f, 2.0f, 2.0f })) {
            body->vel.x = 0.0f;
        }
    }
    body->vel.x = approachf(body->vel.x, 0.0f, GARGOYLE_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    (void)physics_move(map, body, TICK_DT);
}

static void perch(Gargoyle *gargoyle, Rect him)
{
    gargoyle->timer += TICK_DT;
    const float across = (him.x + him.w / 2.0f) - centre_x(gargoyle);
    if (gargoyle->rest <= 0.0f && gargoyle->ring <= 0.0f && fabsf(across) <= GARGOYLE_SIGHT_PX && fabsf((him.y + him.h) - feet_y(gargoyle)) <= GARGOYLE_SIGHT_UP_PX) {
        gargoyle->facing = across < 0.0f ? -1 : 1;
        enter(gargoyle, GARGOYLE_REARING);
        gargoyle->events |= GARGOYLE_EVENT_REAR;
    }
}

static void slam(Gargoyle *gargoyle)
{
    const float before = gargoyle->timer;
    gargoyle->timer += TICK_DT;
    if (before < STRIKE_AT && gargoyle->timer >= STRIKE_AT) {
        gargoyle->ring = RING_START_PX;
        gargoyle->ring_at = (Vec2){ centre_x(gargoyle), feet_y(gargoyle) };
        gargoyle->events |= GARGOYLE_EVENT_SLAM;
    }
    if (gargoyle->timer >= GARGOYLE_SLAM_TIME) {
        enter(gargoyle, GARGOYLE_RECOVERING);
    }
}

/* The ring's two fronts, and where it was struck: the watch's circle on any of them holds the whole ring where it is. */
static bool ring_caught(const Gargoyle *gargoyle, Vec2 stop_at, float stop_radius)
{
    for (int k = -1; k <= 1; k++) {
        const float x = gargoyle->ring_at.x + (float)k * gargoyle->ring;
        if (clock_in_ring((Rect){ x - CHIME_RING_HALF_PX, gargoyle->ring_at.y - CHIME_RING_TALL_PX, 2.0f * CHIME_RING_HALF_PX, CHIME_RING_TALL_PX }, stop_at, stop_radius)) {
            return true;
        }
    }
    return false;
}

static void spread_ring(Gargoyle *gargoyle, Vec2 stop_at, float stop_radius)
{
    gargoyle->ring_stopped = gargoyle->ring > 0.0f && ring_caught(gargoyle, stop_at, stop_radius);
    if (gargoyle->ring <= 0.0f || gargoyle->ring_stopped) {
        return;
    }
    gargoyle->ring += CHIME_RING_SPEED * TICK_DT;
    if (gargoyle->ring >= CHIME_RING_FAR_PX) {
        gargoyle->ring = 0.0f;
    }
}

static void update_one(Gargoyle *gargoyle, const TileMap *map, FlingScreen screen, Rect him, Vec2 stop_at, float stop_radius)
{
    gargoyle->events = 0;
    if (gargoyle->state == GARGOYLE_FLUNG) {
        gargoyle->active = fling_step(&gargoyle->body, &gargoyle->timer, screen);
        return;
    }
    spread_ring(gargoyle, stop_at, stop_radius);
    bool thawed = false;
    if (freeze_tick(&gargoyle->frozen, &thawed)) {
        return;
    }
    gargoyle->events |= thawed ? GARGOYLE_EVENT_THAWED : 0;
    gargoyle->rest = maxf(gargoyle->rest - TICK_DT, 0.0f);
    settle(gargoyle, map);
    switch (gargoyle->state) {
    case GARGOYLE_REARING:
        gargoyle->timer += TICK_DT;
        if (gargoyle->timer >= GARGOYLE_REAR_TIME) {
            enter(gargoyle, GARGOYLE_SLAMMING);
        }
        break;
    case GARGOYLE_SLAMMING:
        slam(gargoyle);
        break;
    case GARGOYLE_RECOVERING:
        gargoyle->timer += TICK_DT;
        if (gargoyle->timer >= GARGOYLE_RECOVER_TIME) {
            enter(gargoyle, GARGOYLE_PERCHED);
        }
        break;
    case GARGOYLE_STAGGERED:
        gargoyle->timer += TICK_DT;
        if (gargoyle->timer >= GARGOYLE_STUN_TIME) {
            enter(gargoyle, GARGOYLE_PERCHED);
        }
        break;
    case GARGOYLE_PERCHED:
    case GARGOYLE_FLUNG:
    default:
        perch(gargoyle, him);
        break;
    }
}

void gargoyles_update(GargoyleField *field, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        if (field->items[i].active) {
            update_one(&field->items[i], map, field->screen, him, field->stop_at, field->stop_radius);
        }
    }
}

static bool can_be_hit(const Gargoyle *gargoyle, Rect area)
{
    return gargoyle->active && gargoyle->state != GARGOYLE_FLUNG && gargoyle->state != GARGOYLE_STAGGERED && rect_overlaps(gargoyle_rect(gargoyle), area);
}

int gargoyles_strike(GargoyleField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        Gargoyle *gargoyle = &field->items[i];
        if (!can_be_hit(gargoyle, area)) {
            continue;
        }
        count++;
        gargoyle->hits_left--;
        gargoyle->frozen = 0.0f;
        gargoyle->facing = dir < 0 ? 1 : -1;                /* a blow turns it to face the way it came from */
        if (gargoyle->hits_left > 0) {
            enter(gargoyle, GARGOYLE_STAGGERED);
            gargoyle->body.vel.x = (dir < 0 ? -1.0f : 1.0f) * GARGOYLE_KNOCK_SPEED;
            gargoyle->events |= GARGOYLE_EVENT_HURT;
            continue;
        }
        enter(gargoyle, GARGOYLE_FLUNG);
        gargoyle->ring = 0.0f;
        gargoyle->facing = dir < 0 ? -1 : 1;
        gargoyle->body.vel = fling_launch(centre_x(gargoyle), gargoyle->facing, field->screen);
        gargoyle->events |= GARGOYLE_EVENT_STRUCK;
    }
    return count;
}

int gargoyles_freeze(GargoyleField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        Gargoyle *gargoyle = &field->items[i];
        if (can_be_hit(gargoyle, area) && freeze_start(&gargoyle->frozen)) {
            gargoyle->events |= GARGOYLE_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int gargoyles_touching(const GargoyleField *field, Rect body)
{
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        const Gargoyle *gargoyle = &field->items[i];
        if (gargoyle->active && gargoyle->state != GARGOYLE_FLUNG && gargoyle->state != GARGOYLE_STAGGERED && gargoyle->frozen <= 0.0f && rect_overlaps(gargoyle_rect(gargoyle), body)) {
            return i;
        }
    }
    return -1;
}

bool gargoyles_ring_hits(const GargoyleField *field, Rect body, float *from_x)
{
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        const Gargoyle *gargoyle = &field->items[i];
        if (!gargoyle->active || gargoyle->ring <= 0.0f || gargoyle->ring_stopped) {
            continue;
        }
        const float feet = body.y + body.h;
        const float far = fabsf((body.x + body.w / 2.0f) - gargoyle->ring_at.x);
        const float slack = CHIME_RING_HALF_PX + body.w / 2.0f;
        if (feet > gargoyle->ring_at.y - CHIME_RING_TALL_PX && feet <= gargoyle->ring_at.y + 4.0f && fabsf(far - gargoyle->ring) <= slack) {
            *from_x = gargoyle->ring_at.x;
            return true;
        }
    }
    return false;
}
