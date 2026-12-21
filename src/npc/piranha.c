/*
 * piranha.c - The Icefang Piranhas of Arctic Falls (see piranha.h).
 */
#include "npc/piranha.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/freeze.h"

#define PIRANHA_STREAM 0x91A4A011u

void piranhas_clear(PiranhaField *piranhas)
{
    memset(piranhas, 0, sizeof *piranhas);
}

bool piranhas_add(PiranhaField *piranhas, float x, float water_y, float delay)
{
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        Piranha *piranha = &piranhas->items[i];
        if (piranha->active) {
            continue;
        }
        memset(piranha, 0, sizeof *piranha);
        piranha->active = true;
        piranha->state = PIRANHA_LURKING;
        piranha->facing = 1;
        piranha->home_x = x;
        piranha->water_y = water_y;
        piranha->delay = delay;
        piranha->body.size = (Vec2){ PIRANHA_WIDTH, PIRANHA_HEIGHT };
        piranha->body.pos = (Vec2){ x - PIRANHA_WIDTH / 2.0f, water_y };
        return true;
    }
    return false;
}

Rect piranha_rect(const Piranha *piranha)
{
    return body_rect(&piranha->body);
}

int piranhas_place(PiranhaField *piranhas, const FallsGap *gaps, int count, float water_y, uint32_t seed)
{
    piranhas_clear(piranhas);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ PIRANHA_STREAM));
    int placed = 0;
    for (int g = 0; g < count; g++) {
        const int group = rng_range(&rng, 1, PIRANHA_GROUP_MAX);
        for (int k = 0; k < group; k++) {
            const float span = (float)(gaps[g].cols * TILE_SIZE);
            const float x = (float)(gaps[g].first_col * TILE_SIZE) + span * (0.25f + 0.5f * ((float)k + 0.5f) / (float)group);
            if (piranhas_add(piranhas, x, water_y, PIRANHA_STAGGER_TIME * (float)k)) {
                placed++;
            }
        }
    }
    return placed;
}

static float centre_x(const Piranha *piranha)
{
    return piranha->body.pos.x + piranha->body.size.x / 2.0f;
}

static void submerge(Piranha *piranha, PiranhaState state)
{
    piranha->state = state;
    piranha->timer = 0.0f;
    piranha->body.vel = (Vec2){ 0.0f, 0.0f };
    piranha->body.pos = (Vec2){ piranha->home_x - PIRANHA_WIDTH / 2.0f, piranha->water_y };
}

static void lurk(Piranha *piranha, Rect him)
{
    const float across = fabsf((him.x + him.w / 2.0f) - piranha->home_x);
    const bool near_the_water = him.y + him.h >= piranha->water_y - 5.0f * (float)TILE_SIZE;
    if (across <= PIRANHA_REACH_PX && near_the_water) {
        piranha->state = PIRANHA_RIPPLING;
        piranha->timer = 0.0f;
        piranha->facing = (him.x + him.w / 2.0f) < piranha->home_x ? -1 : 1;
        piranha->events |= PIRANHA_EVENT_RIPPLE;
    }
}

static void ripple(Piranha *piranha)
{
    piranha->timer += TICK_DT;
    if (piranha->timer >= PIRANHA_RIPPLE_TIME + piranha->delay) {
        piranha->state = PIRANHA_LEAPING;
        piranha->timer = 0.0f;
        piranha->body.vel = (Vec2){ (float)piranha->facing * PIRANHA_LEAP_DRIFT, -PIRANHA_LEAP_SPEED };
        piranha->events |= PIRANHA_EVENT_LEAP;
    }
}

static void leap(Piranha *piranha)
{
    Body *body = &piranha->body;
    body->vel.y += PIRANHA_GRAVITY * TICK_DT;
    body->pos.x += body->vel.x * TICK_DT;
    body->pos.y += body->vel.y * TICK_DT;
    if (body->vel.y > 0.0f && body->pos.y >= piranha->water_y) {
        submerge(piranha, PIRANHA_RESTING);
        piranha->events |= PIRANHA_EVENT_SPLASH;
    }
}

static void rest(Piranha *piranha)
{
    piranha->timer += TICK_DT;
    if (piranha->timer >= PIRANHA_REST_TIME) {
        piranha->state = PIRANHA_LURKING;
    }
}

static void update_one(Piranha *piranha, FlingScreen screen, Rect him)
{
    piranha->events = 0;
    bool thawed = false;
    if (piranha->state != PIRANHA_FLUNG && freeze_tick(&piranha->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        piranha->events |= PIRANHA_EVENT_THAWED;
    }
    switch (piranha->state) {
    case PIRANHA_LURKING:
        lurk(piranha, him);
        break;
    case PIRANHA_RIPPLING:
        ripple(piranha);
        break;
    case PIRANHA_LEAPING:
        leap(piranha);
        break;
    case PIRANHA_RESTING:
        rest(piranha);
        break;
    case PIRANHA_FLUNG:
    default:
        piranha->active = fling_step(&piranha->body, &piranha->timer, screen);
        break;
    }
}

void piranhas_update(PiranhaField *piranhas, Rect him)
{
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        if (piranhas->items[i].active) {
            update_one(&piranhas->items[i], piranhas->screen, him);
        }
    }
}

static bool can_be_hit(const Piranha *piranha, Rect area)
{
    return piranha->active && piranha->state == PIRANHA_LEAPING && rect_overlaps(piranha_rect(piranha), area);
}

int piranhas_strike(PiranhaField *piranhas, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        Piranha *piranha = &piranhas->items[i];
        if (!can_be_hit(piranha, area)) {
            continue;
        }
        piranha->state = PIRANHA_FLUNG;
        piranha->timer = 0.0f;
        piranha->frozen = 0.0f;
        piranha->facing = dir < 0 ? -1 : 1;
        piranha->body.vel = fling_launch(centre_x(piranha), piranha->facing, piranhas->screen);
        piranha->events |= PIRANHA_EVENT_STRUCK;
        count++;
    }
    return count;
}

int piranhas_freeze(PiranhaField *piranhas, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        Piranha *piranha = &piranhas->items[i];
        if (can_be_hit(piranha, area) && freeze_start(&piranha->frozen)) {
            piranha->events |= PIRANHA_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int piranhas_touching(const PiranhaField *piranhas, Rect body)
{
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        if (can_be_hit(&piranhas->items[i], body) && piranhas->items[i].frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int piranhas_count(const PiranhaField *piranhas)
{
    int count = 0;
    for (int i = 0; i < MAX_PIRANHAS; i++) {
        count += piranhas->items[i].active ? 1 : 0;
    }
    return count;
}

PiranhaPose piranha_pose(const Piranha *piranha)
{
    PiranhaPose pose = { 0.0f, 0.0f, freeze_amount(piranha->frozen) };
    if (piranha->state == PIRANHA_RIPPLING) {
        pose.ripple = clampf(piranha->timer / (PIRANHA_RIPPLE_TIME + piranha->delay), 0.0f, 1.0f);
    } else if (piranha->state == PIRANHA_LEAPING || piranha->state == PIRANHA_FLUNG) {
        pose.arc = clampf(piranha->body.vel.y / PIRANHA_LEAP_SPEED, -1.0f, 1.0f);
    }
    return pose;
}
