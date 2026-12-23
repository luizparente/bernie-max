/*
 * sealion.c - The evil sealions of Glimmer Lake (see sealion.h).
 */
#include "npc/sealion.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/freeze.h"
#include "world/level_builder.h"

#define TAU_F 6.2831853f
#define SEALION_STREAM 0x5EA110Au
#define SEALION_TOUCH_INSET 3.0f

void sealions_clear(SealionField *sealions)
{
    memset(sealions, 0, sizeof *sealions);
}

static float centre_x(const Sealion *s)
{
    return s->body.pos.x + s->body.size.x / 2.0f;
}

static float feet_y(const Sealion *s)
{
    return s->body.pos.y + s->body.size.y;
}

static Sealion *take(SealionField *sealions, uint32_t seed, float salt)
{
    for (int i = 0; i < MAX_SEALIONS; i++) {
        if (!sealions->items[i].active) {
            Sealion *s = &sealions->items[i];
            memset(s, 0, sizeof *s);
            s->active = true;
            s->body.size = (Vec2){ SEALION_WIDTH, SEALION_HEIGHT };
            s->patch_col = -1;
            rng_seed(&s->rng, rng_hash(seed ^ (uint32_t)(salt * 17.0f) ^ SEALION_STREAM));
            s->facing = rng_percent(&s->rng, 50) ? -1 : 1;
            s->clock = rng_float(&s->rng, 0.0f, 6.0f);
            return s;
        }
    }
    return NULL;
}

static int index_of(const SealionField *sealions, const Sealion *s)
{
    return (int)(s - sealions->items);
}

int sealions_add_sleeper(SealionField *sealions, Vec2 feet, uint32_t seed)
{
    Sealion *s = take(sealions, seed, feet.x);
    if (s == NULL) {
        return -1;
    }
    s->phase = SEALION_ASLEEP;
    s->home = feet;
    s->body.pos = (Vec2){ feet.x - SEALION_WIDTH / 2.0f, feet.y - SEALION_HEIGHT };
    waker_roll(&s->waker, &s->rng, SEALION_WAKE_RANGE, SEALION_WAKE_MIN_SHARE, SEALION_ACTIVATE_PERCENT,
               SEALION_LATE_PERCENT, SEALION_CONTACT_PERCENT);
    return index_of(sealions, s);
}

int sealions_add_ambusher(SealionField *sealions, int col, int cols, uint32_t seed)
{
    Sealion *s = take(sealions, seed, (float)col);
    if (s == NULL) {
        return -1;
    }
    s->phase = SEALION_LURKING;
    s->patch_col = col;
    s->patch_cols = cols;
    s->home = (Vec2){ ((float)col + (float)cols / 2.0f) * (float)TILE_SIZE, (float)((LEVEL_ROWS - 2) * TILE_SIZE) };
    s->body.pos = (Vec2){ s->home.x - SEALION_WIDTH / 2.0f, WATER_SURFACE_Y };
    return index_of(sealions, s);
}

int sealions_count(const SealionField *sealions)
{
    int count = 0;
    for (int i = 0; i < MAX_SEALIONS; i++) {
        count += sealions->items[i].active ? 1 : 0;
    }
    return count;
}

Rect sealion_rect(const Sealion *s)
{
    return (Rect){ s->body.pos.x, s->body.pos.y, s->body.size.x, s->body.size.y };
}

bool sealion_visible(const Sealion *s)
{
    return s->phase != SEALION_LURKING;
}

/* ---- Placement -------------------------------------------------------------------------------- */

/* The first solid row of a column, or -1. */
static int top_of(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_is_solid(map, col, row)) {
            return row;
        }
    }
    return -1;
}

int sealions_place(SealionField *sealions, const TileMap *map, uint32_t seed, int first_col, int last_col)
{
    sealions_clear(sealions);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x5EA1F10Du));
    int placed = 0;

    /* Ambushers first (under thin-ice patches wide enough to hold one), so a full pool of sleepers never starves the breach out of a level. */
    int col = first_col;
    while (col <= last_col) {
        int end = col;
        if (tilemap_get(map, col, map->rows - 1) == TILE_THIN_ICE) {
            while (end + 1 <= last_col && tilemap_get(map, end + 1, map->rows - 1) == TILE_THIN_ICE) {
                end++;
            }
            if (end - col + 1 >= 3 && rng_percent(&rng, SEALION_AMBUSH_PERCENT) &&
                sealions_add_ambusher(sealions, col, end - col + 1, seed) >= 0) {
                placed++;
            }
        }
        col = end + 1;
    }
    /* Sleepers: on every run of BIG_ROCK_MIN_COLS+ brick columns that share one top. */
    col = first_col;
    while (col <= last_col) {
        const int top = top_of(map, col);
        int end = col;
        if (top >= 0 && tilemap_get(map, col, top) == TILE_BRICK && tilemap_get(map, col, top + 1) == TILE_BRICK) {
            while (end + 1 <= last_col && top_of(map, end + 1) == top && tilemap_get(map, end + 1, top) == TILE_BRICK) {
                end++;
            }
            if (end - col + 1 >= BIG_ROCK_MIN_COLS && rng_percent(&rng, SEALION_ROCK_PERCENT)) {
                const Vec2 feet = { ((float)(col + end) / 2.0f + 0.5f) * (float)TILE_SIZE, (float)(top * TILE_SIZE) };
                if (sealions_add_sleeper(sealions, feet, seed) >= 0) {
                    placed++;
                }
            }
        }
        col = end + 1;
    }

    return placed;
}

/* ---- Moving ----------------------------------------------------------------------------------- */

static Contacts fall_and_move(Sealion *s, const TileMap *map)
{
    s->body.vel.y = minf(s->body.vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    return physics_move(map, &s->body, TICK_DT);
}

static void enter(Sealion *s, SealionPhase phase)
{
    s->phase = phase;
    s->time = 0.0f;
}

static float ease(float u)
{
    return u * u * (3.0f - 2.0f * u);
}

static void face(Sealion *s, float toward_x)
{
    s->facing = toward_x >= centre_x(s) ? 1 : -1;
}

/* It has gone into the water through a hole: it is under, out of sight, and will come up again. */
static void drop_into_water(Sealion *s)
{
    s->events |= SEALION_EVENT_SPLASH;
    s->home = (Vec2){ centre_x(s), (float)WATER_SURFACE_Y };
    s->patch_col = -1;
    s->patch_cols = 0;
    s->body.vel = (Vec2){ 0.0f, 0.0f };
    s->body.pos.y = WATER_SURFACE_Y;
    enter(s, SEALION_LURKING);
}

static void step_sound(Sealion *s)
{
    if (s->walk_distance >= s->next_step) {
        s->next_step = s->walk_distance + SEALION_STEP_PX;
        s->events |= SEALION_EVENT_STEP;
    }
}

static void update_one(Sealion *s, const TileMap *map, Vec2 target, Rect target_box, float view_w)
{
    s->events = 0;
    bool thawed = false;
    if (freeze_tick(&s->frozen, &thawed)) {
        s->body.vel.x = 0.0f;
        if (s->phase != SEALION_LURKING && s->phase != SEALION_WARNING) {
            (void)fall_and_move(s, map);                    /* ice does not hold it up in the air */
        }
        return;
    }
    if (thawed) {
        s->events |= SEALION_EVENT_THAWED;
    }
    s->clock += TICK_DT;
    s->time += TICK_DT;
    const float dx = target.x - centre_x(s);

    switch (s->phase) {
    case SEALION_ASLEEP:
        s->snore += TICK_DT;
        if (s->snore >= SEALION_SNORE_EVERY) {
            s->snore -= SEALION_SNORE_EVERY;
            s->events |= SEALION_EVENT_SNORE;
        }
        (void)fall_and_move(s, map);
        if (waker_wakes(&s->waker, dx, view_w, rect_overlaps(sealion_rect(s), target_box), SEALION_LATE_DELAY)) {
            enter(s, SEALION_WAKING);
            face(s, target.x);
        }
        break;
    case SEALION_WAKING: {
        const float before = s->time - TICK_DT;
        if (before < SEALION_WAKE_TIME * SEALION_ROAR_SHARE && s->time >= SEALION_WAKE_TIME * SEALION_ROAR_SHARE) {
            s->events |= SEALION_EVENT_ROAR;
        }
        face(s, target.x);
        (void)fall_and_move(s, map);
        if (s->time >= SEALION_WAKE_TIME) {
            enter(s, SEALION_CHARGING);
        }
        break;
    }
    case SEALION_CHARGING: {
        const bool sees = fabsf(dx) <= SEALION_SIGHT_PX && fabsf(target.y - feet_y(s)) <= SEALION_SIGHT_PX;
        float speed = 0.0f;
        if (sees && fabsf(dx) > SEALION_STAND_OFF) {
            speed = SEALION_CHARGE_SPEED;
            face(s, target.x);
        }
        s->body.vel.x = approachf(s->body.vel.x, (float)s->facing * speed, SEALION_ACCEL * TICK_DT);
        (void)fall_and_move(s, map);
        s->walk_distance += fabsf(s->body.vel.x) * TICK_DT;
        step_sound(s);
        break;
    }
    case SEALION_STUNNED:
        s->body.vel.x = approachf(s->body.vel.x, 0.0f, SEALION_ACCEL * TICK_DT);
        (void)fall_and_move(s, map);
        if (s->time >= SEALION_STUN_TIME) {
            enter(s, SEALION_CHARGING);
            face(s, target.x);
        }
        break;
    case SEALION_LURKING: {
        const bool over = s->patch_col >= 0
            ? fabsf(target.x - s->home.x) <= (float)s->patch_cols * (float)TILE_SIZE / 2.0f + SEALION_LURK_REACH_PX &&
              fabsf(target.y - s->home.y) <= 2.0f * (float)TILE_SIZE
            : s->time >= SEALION_RETURN_TIME && fabsf(dx) <= SEALION_SIGHT_PX;
        if (over) {
            enter(s, SEALION_WARNING);
            s->events |= SEALION_EVENT_WARN;
            face(s, target.x);
        }
        break;
    }
    case SEALION_WARNING:
        face(s, target.x);
        if (s->time >= SEALION_WARN_TIME) {
            s->events |= SEALION_EVENT_BURST;
            /* Up out of the water through the place where the ice was, at him. */
            s->body.pos = (Vec2){ s->home.x - SEALION_WIDTH / 2.0f, s->home.y + (float)TILE_SIZE - SEALION_HEIGHT };
            s->body.vel = (Vec2){ (float)s->facing * SEALION_BREACH_SPEED_X, -SEALION_BREACH_SPEED_Y };
            enter(s, SEALION_BREACH);
        }
        break;
    case SEALION_BREACH:
    default: {
        const Contacts contacts = fall_and_move(s, map);
        if (contacts.bottom) {
            s->events |= SEALION_EVENT_LAND;
            s->body.vel.x = 0.0f;
            enter(s, SEALION_CHARGING);
            s->next_step = s->walk_distance + SEALION_STEP_PX;
        }
        break;
    }
    }

    /* Into the water: through a hole in the ice, or off the edge of one. */
    if (s->phase != SEALION_LURKING && s->phase != SEALION_WARNING && s->phase != SEALION_BREACH &&
        feet_y(s) > WATER_SURFACE_Y + SEALION_HEIGHT / 2.0f) {
        drop_into_water(s);
    }
    if (s->phase == SEALION_BREACH && feet_y(s) > (float)(LEVEL_ROWS * TILE_SIZE)) {
        drop_into_water(s);                                 /* it came down in a hole */
    }
}

void sealions_update(SealionField *sealions, const TileMap *map, Vec2 target, Rect target_box, float view_w)
{
    for (int i = 0; i < MAX_SEALIONS; i++) {
        if (sealions->items[i].active) {
            update_one(&sealions->items[i], map, target, target_box, view_w);
        }
    }
}

int sealions_strike(SealionField *sealions, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_SEALIONS; i++) {
        Sealion *s = &sealions->items[i];
        const bool open = s->phase == SEALION_ASLEEP || s->phase == SEALION_WAKING || s->phase == SEALION_CHARGING ||
                          s->phase == SEALION_BREACH;
        if (!s->active || !open || freeze_iced(s->frozen) || !rect_overlaps(sealion_rect(s), area)) {
            continue;
        }
        s->frozen = 0.0f;                                   /* (a blow lets go of one that time had stopped) */
        enter(s, SEALION_STUNNED);
        s->facing = dir < 0 ? 1 : -1;                       /* it faces what hit it */
        s->body.vel = (Vec2){ (dir < 0 ? -1.0f : 1.0f) * SEALION_KNOCK_SPEED, -SEALION_KNOCK_LIFT };
        s->events |= SEALION_EVENT_STRUCK;
        count++;
    }
    return count;
}

int sealions_freeze(SealionField *sealions, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_SEALIONS; i++) {
        Sealion *s = &sealions->items[i];
        if (!s->active || !sealion_visible(s) || s->phase == SEALION_WARNING || !rect_overlaps(sealion_rect(s), area)) {
            continue;
        }
        if (freeze_start(&s->frozen)) {
            s->events |= SEALION_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int sealions_touching(const SealionField *sealions, Rect body)
{
    int best = -1;
    float best_distance = 0.0f;
    const float middle = body.x + body.w / 2.0f;
    for (int i = 0; i < MAX_SEALIONS; i++) {
        const Sealion *s = &sealions->items[i];
        if (!s->active || (s->phase != SEALION_CHARGING && s->phase != SEALION_BREACH) || s->frozen > 0.0f) {
            continue;
        }
        const Rect rect = sealion_rect(s);
        const Rect inner = { rect.x + SEALION_TOUCH_INSET, rect.y + SEALION_TOUCH_INSET, rect.w - 2.0f * SEALION_TOUCH_INSET,
                             rect.h - SEALION_TOUCH_INSET };
        if (!rect_overlaps(inner, body)) {
            continue;
        }
        const float distance = fabsf(centre_x(s) - middle);
        if (best < 0 || distance < best_distance) {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}

SealionPose sealion_pose(const Sealion *s)
{
    SealionPose pose = { 0 };
    pose.frozen = freeze_amount(s->frozen);
    switch (s->phase) {
    case SEALION_ASLEEP:
        pose.breathe = 0.5f + 0.5f * sinf(s->clock * TAU_F / SEALION_SNORE_EVERY);
        pose.head_lift = 0.0f;
        break;
    case SEALION_WAKING: {
        const float u = clampf(s->time / SEALION_WAKE_TIME, 0.0f, 1.0f);
        pose.rise = ease(clampf(u / 0.55f, 0.0f, 1.0f));
        pose.head_lift = ease(clampf(u / 0.7f, 0.0f, 1.0f));
        pose.jaw = u > SEALION_ROAR_SHARE && u < 0.92f ? 1.0f : 0.0f;
        pose.shake = u > SEALION_ROAR_SHARE ? sinf(s->time * 70.0f) * 0.4f : 0.0f;
        break;
    }
    case SEALION_CHARGING:
        pose.rise = 0.62f;
        pose.head_lift = 0.45f;
        pose.waddle = sinf(s->walk_distance / SEALION_STEP_PX * 3.1415927f);
        pose.jaw = fabsf(s->body.vel.x) > 10.0f ? 0.35f : 0.0f;
        break;
    case SEALION_STUNNED: {
        const float u = clampf(s->time / SEALION_STUN_TIME, 0.0f, 1.0f);
        pose.rise = 0.35f;
        pose.head_lift = 0.2f;
        pose.jaw = 0.5f * (1.0f - u);
        pose.shake = sinf(s->time * 38.0f) * (1.0f - u);
        break;
    }
    case SEALION_BREACH:
        pose.rise = 0.85f;
        pose.head_lift = 1.0f;
        pose.jaw = 1.0f;
        pose.tilt = clampf(s->body.vel.y * 0.12f, -40.0f, 40.0f);
        break;
    case SEALION_LURKING:
    case SEALION_WARNING:
    default:
        break;
    }
    return pose;
}
