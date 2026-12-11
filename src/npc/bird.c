/*
 * bird.[ch] - The evil birds of Aurora Ridge (see bird.h).
 */
#include "npc/bird.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/enemy_ramp.h"

#define TAU_F 6.2831853f
#define PI_F 3.14159265f
#define DEGREES(radians) ((radians) * 180.0f / PI_F)

void birds_clear(BirdField *birds)
{
    memset(birds, 0, sizeof *birds);
}

bool birds_add(BirdField *birds, Vec2 station, uint32_t seed)
{
    for (int i = 0; i < MAX_BIRDS; i++) {
        Bird *bird = &birds->items[i];
        if (bird->active) {
            continue;
        }
        memset(bird, 0, sizeof *bird);
        bird->active = true;
        bird->station = station;
        rng_seed(&bird->rng, rng_hash(seed ^ (uint32_t)(station.x * 31.0f) ^ (uint32_t)(station.y * 7.0f) ^ 0xB1BD5EEDu));
        const float roll = rng_float(&bird->rng, 0.0f, 1.0f);
        bird->size = BIRD_SIZE_MIN + (BIRD_SIZE_MAX - BIRD_SIZE_MIN) * roll * roll;      /* squared: sparrows are common, an eagle is a sight */
        bird->palette = rng_range(&bird->rng, 0, BIRD_PALETTES - 1);
        bird->dir = rng_percent(&bird->rng, BIRD_TOWARD_PERCENT) ? -1 : 1;
        bird->facing = bird->dir;
        bird->speed = rng_float(&bird->rng, BIRD_SPEED_MIN, BIRD_SPEED_MAX);
        bird->bob_phase = rng_float(&bird->rng, 0.0f, TAU_F);
        bird->clock = rng_float(&bird->rng, 0.0f, 10.0f);                                /* no two beat together */
        bird->aggressive = rng_percent(&bird->rng, BIRD_ATTACK_PERCENT);
        return true;
    }
    return false;
}

int birds_place(BirdField *birds, uint32_t seed, int first_col, int last_col)
{
    birds_clear(birds);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xB1BD0F1Eu));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, BIRD_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        const Vec2 at = { ((float)col + 0.5f) * (float)TILE_SIZE, rng_float(&rng, BIRD_Y_MIN, BIRD_Y_MAX) };
        placed += birds_add(birds, at, seed) ? 1 : 0;
        if (rng_percent(&rng, BIRD_GANG_PERCENT)) {
            const int extra = rng_range(&rng, BIRD_GANG_MIN_EXTRA, BIRD_GANG_MAX_EXTRA);
            for (int i = 0; i < extra; i++) {
                const Vec2 mate = { at.x + rng_float(&rng, -BIRD_GANG_SPREAD_X, BIRD_GANG_SPREAD_X),
                                    clampf(at.y + rng_float(&rng, -BIRD_GANG_SPREAD_Y, BIRD_GANG_SPREAD_Y), BIRD_Y_MIN, BIRD_Y_MAX) };
                placed += birds_add(birds, mate, seed) ? 1 : 0;
            }
        }
        col += enemy_ramp_gap(rng_range(&rng, BIRD_GAP_MIN_COLS, BIRD_GAP_MAX_COLS), col, first_col, last_col);
    }
    return placed;
}

int birds_count(const BirdField *birds)
{
    int count = 0;
    for (int i = 0; i < MAX_BIRDS; i++) {
        count += birds->items[i].active ? 1 : 0;
    }
    return count;
}

Rect bird_rect(const Bird *bird)
{
    const float w = BIRD_WIDTH * bird->size;
    const float h = BIRD_HEIGHT * bird->size;
    return (Rect){ bird->pos.x - w / 2.0f, bird->pos.y - h / 2.0f, w, h };
}

float bird_flap_seconds(const Bird *bird)
{
    return powf(bird->size, 0.6f) / BIRD_FLAP_HZ;
}

/* ---- The flight --------------------------------------------------------------------------------- */

/* The velocity `vel` taken toward `want` by at most BIRD_ACCEL a second. */
static Vec2 approach_vel(Vec2 vel, Vec2 want)
{
    return (Vec2){ approachf(vel.x, want.x, BIRD_ACCEL * TICK_DT), approachf(vel.y, want.y, BIRD_ACCEL * TICK_DT) };
}

/* The angle from `from` to `to` (radians, y down), and the shortest turn from `heading` to it. */
static float turn_between(float heading, float wanted)
{
    float turn = fmodf(wanted - heading, TAU_F);
    turn = turn > PI_F ? turn - TAU_F : (turn < -PI_F ? turn + TAU_F : turn);
    return turn;
}

static void begin_lunge(Bird *bird, Vec2 target)
{
    bird->phase = BIRD_LUNGE;
    bird->time = 0.0f;
    bird->heading = atan2f(target.y - bird->pos.y, target.x - bird->pos.x);
    bird->vel = (Vec2){ BIRD_LUNGE_SPEED * cosf(bird->heading), BIRD_LUNGE_SPEED * sinf(bird->heading) };
    bird->events |= BIRD_EVENT_LUNGE;
}

static void end_lunge(Bird *bird)
{
    bird->phase = BIRD_CRUISE;
    bird->time = 0.0f;
    bird->attacked = true;                  /* it has had its go: now it only flies by */
}

static void update_one(Bird *bird, Vec2 target, bool prey, float screen_left, float screen_right)
{
    bird->events = 0;
    if (!bird->entered) {
        if (screen_right < bird->station.x) {
            return;                         /* still only a place in the sky */
        }
        bird->entered = true;
        bird->pos = (Vec2){ screen_right + BIRD_ENTER_MARGIN, bird->station.y };
        bird->vel = (Vec2){ (float)bird->dir * bird->speed, 0.0f };
        bird->events |= BIRD_EVENT_ENTER;
    }
    bird->clock += TICK_DT;
    bird->time += TICK_DT;
    bird->ruffled = fmaxf(bird->ruffled - TICK_DT, 0.0f);

    switch (bird->phase) {
    case BIRD_CRUISE: {
        bird->vel = approach_vel(bird->vel, (Vec2){ (float)bird->dir * bird->speed, 0.0f });
        bird->pos.y += BIRD_BOB_PX * TAU_F * BIRD_BOB_HZ * cosf(TAU_F * BIRD_BOB_HZ * bird->clock + bird->bob_phase) * TICK_DT;
        const bool in_view = bird->pos.x > screen_left && bird->pos.x < screen_right;
        const float dx = target.x - bird->pos.x;
        const float dy = target.y - bird->pos.y;
        if (bird->aggressive && !bird->attacked && prey && in_view && dx * dx + dy * dy < BIRD_NOTICE_RANGE * BIRD_NOTICE_RANGE) {
            bird->phase = BIRD_WARN;
            bird->time = 0.0f;
            bird->events |= BIRD_EVENT_NOTICE;
        }
        break;
    }
    case BIRD_WARN:
        bird->vel = approach_vel(bird->vel, (Vec2){ (float)bird->dir * bird->speed * BIRD_WARN_SLOWDOWN, 0.0f });
        bird->facing = target.x >= bird->pos.x ? 1 : -1;
        if (bird->time >= BIRD_WARN_TIME) {
            begin_lunge(bird, target);
        }
        break;
    case BIRD_LUNGE:
    default: {
        const float wanted = atan2f(target.y - bird->pos.y, target.x - bird->pos.x);
        const float limit = BIRD_LUNGE_TURN * PI_F / 180.0f * TICK_DT;
        bird->heading += clampf(turn_between(bird->heading, wanted), -limit, limit);
        bird->vel = (Vec2){ BIRD_LUNGE_SPEED * cosf(bird->heading), BIRD_LUNGE_SPEED * sinf(bird->heading) };
        const bool passed = bird->time > 0.2f && (target.x - bird->pos.x) * bird->vel.x + (target.y - bird->pos.y) * bird->vel.y < 0.0f;
        if (bird->time >= BIRD_LUNGE_TIME || passed) {
            end_lunge(bird);
        }
        break;
    }
    }
    bird->pos.x += bird->vel.x * TICK_DT;
    bird->pos.y += bird->vel.y * TICK_DT;
    if (bird->phase != BIRD_WARN && fabsf(bird->vel.x) > 12.0f) {
        bird->facing = bird->vel.x < 0.0f ? -1 : 1;
    }

    /* A wing beat is heard and seen each time the beat's phase comes round, while it flies (not in the strike: the wings are folded). */
    if (bird->phase != BIRD_LUNGE) {
        const int beats = (int)(bird->clock / bird_flap_seconds(bird));
        if (beats != bird->beats) {
            bird->events |= BIRD_EVENT_FLAP;
        }
        bird->beats = beats;
    }
    if (bird->pos.x < screen_left - BIRD_LEAVE_MARGIN || bird->pos.x > screen_right + BIRD_LEAVE_MARGIN ||
        bird->pos.y < -BIRD_LEAVE_MARGIN || bird->pos.y > (float)SCREEN_H + BIRD_LEAVE_MARGIN) {
        bird->active = false;               /* out of the screen, and gone */
    }
}

void birds_update(BirdField *birds, Vec2 target, bool prey, float screen_left, float screen_right)
{
    for (int i = 0; i < MAX_BIRDS; i++) {
        if (birds->items[i].active) {
            update_one(&birds->items[i], target, prey, screen_left, screen_right);
        }
    }
}

int birds_touching(const BirdField *birds, Rect body)
{
    int best = -1;
    float best_distance = 0.0f;
    const float middle = body.x + body.w / 2.0f;
    for (int i = 0; i < MAX_BIRDS; i++) {
        const Bird *bird = &birds->items[i];
        if (!bird->active || !bird->entered || !rect_overlaps(bird_rect(bird), body)) {
            continue;
        }
        const float distance = fabsf(bird->pos.x - middle);
        if (best < 0 || distance < best_distance) {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}

void bird_bump(Bird *bird)
{
    bird->events |= BIRD_EVENT_BUMP;
    bird->ruffled = BIRD_RUFFLE_TIME;
    end_lunge(bird);
}

BirdPose bird_pose(const Bird *bird)
{
    BirdPose pose = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    const float beat = sinf(bird->clock * TAU_F / bird_flap_seconds(bird));
    switch (bird->phase) {
    case BIRD_CRUISE:
        /* Mostly beating, with a glide now and then (a bigger bird glides more). */
        pose.flap = beat * (0.65f + 0.35f * sinf(bird->clock * 0.8f + bird->bob_phase));
        pose.tilt = clampf(bird->vel.y * 0.18f, -14.0f, 14.0f);
        break;
    case BIRD_WARN:
        pose.spread = clampf(bird->time / 0.15f, 0.0f, 1.0f);
        pose.flap = 0.85f * sinf(bird->clock * TAU_F / bird_flap_seconds(bird) * 1.5f);
        pose.beak = clampf(bird->time / BIRD_WARN_TIME * 2.0f, 0.0f, 1.0f);
        pose.glare = 1.0f;
        pose.tilt = -12.0f;
        break;
    case BIRD_LUNGE:
    default:
        pose.fold = 1.0f;
        pose.tilt = DEGREES(atan2f(bird->vel.y, fabsf(bird->vel.x)));
        pose.beak = 0.35f;
        pose.glare = 1.0f;
        break;
    }
    if (bird->ruffled > 0.0f) {
        pose.beak = 1.0f;
        pose.flap = 0.9f * beat;
        pose.tilt = -22.0f;
        pose.fold = 0.0f;
    }
    return pose;
}
