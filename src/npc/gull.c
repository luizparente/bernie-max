/*
 * gull.[ch] - The evil seagulls of Glimmer Lake (see gull.h).
 */
#include "npc/gull.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define TAU_F 6.2831853f
#define PECK_JABS_PER_SECOND 9.0f

void gulls_clear(GullField *gulls)
{
    memset(gulls, 0, sizeof *gulls);
}

bool gulls_add(GullField *gulls, Vec2 station, uint32_t seed)
{
    for (int i = 0; i < MAX_GULLS; i++) {
        Gull *gull = &gulls->items[i];
        if (gull->active) {
            continue;
        }
        memset(gull, 0, sizeof *gull);
        gull->active = true;
        gull->station = station;
        gull->pos = station;
        gull->phase = GULL_CRUISE;
        rng_seed(&gull->rng, rng_hash(seed ^ (uint32_t)(station.x * 31.0f) ^ 0x6011A5E5u));
        gull->facing = rng_percent(&gull->rng, 50) ? -1 : 1;
        gull->clock = rng_float(&gull->rng, 0.0f, 10.0f);           /* no two beat together */
        gull->cruise_time = rng_float(&gull->rng, 0.0f, GULL_PATROL_SECONDS);
        gull->rest = 0.0f;
        return true;
    }
    return false;
}

int gulls_place(GullField *gulls, uint32_t seed, int first_col, int last_col)
{
    gulls_clear(gulls);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x6011F1E5u));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, GULL_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        const float y = rng_float(&rng, GULL_CRUISE_Y_MIN, GULL_CRUISE_Y_MAX);
        if (gulls_add(gulls, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, y }, seed)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, GULL_GAP_MIN_COLS, GULL_GAP_MAX_COLS), col, first_col, last_col);
    }
    return placed;
}

int gulls_count(const GullField *gulls)
{
    int count = 0;
    for (int i = 0; i < MAX_GULLS; i++) {
        count += gulls->items[i].active ? 1 : 0;
    }
    return count;
}

Rect gull_rect(const Gull *gull)
{
    return (Rect){ gull->pos.x - GULL_WIDTH / 2.0f, gull->pos.y - GULL_HEIGHT / 2.0f, GULL_WIDTH, GULL_HEIGHT };
}

/* ---- The script ------------------------------------------------------------------------------ */

static Vec2 quad(Vec2 a, Vec2 b, Vec2 c, float u)
{
    const float v = 1.0f - u;
    return (Vec2){ v * v * a.x + 2.0f * v * u * b.x + u * u * c.x, v * v * a.y + 2.0f * v * u * b.y + u * u * c.y };
}

static float ease(float u)
{
    return u * u * (3.0f - 2.0f * u);
}

static void enter(Gull *gull, GullPhase phase)
{
    gull->phase = phase;
    gull->time = 0.0f;
}

static float phase_length(GullPhase phase)
{
    switch (phase) {
    case GULL_STALK:
        return GULL_STALK_TIME;
    case GULL_DIVE:
        return GULL_DIVE_TIME;
    case GULL_PECK:
        return GULL_PECK_TIME;
    case GULL_CLIMB:
        return GULL_CLIMB_TIME;
    case GULL_CRUISE:
    case GULL_STRUCK:
    default:
        return 0.0f;
    }
}

/* The patrol: a slow lazy figure about the station, always flying the way it moves. */
static void cruise(Gull *gull)
{
    const float angle = TAU_F * gull->cruise_time / GULL_PATROL_SECONDS;
    gull->pos = (Vec2){ gull->station.x + GULL_PATROL_RADIUS_X * sinf(angle),
                        gull->station.y + GULL_PATROL_RADIUS_Y * sinf(2.0f * angle) };
    gull->facing = cosf(angle) >= 0.0f ? 1 : -1;
}

static void update_one(Gull *gull, Vec2 target, float screen_left, float screen_right)
{
    gull->events = 0;
    bool thawed = false;
    if (freeze_tick(&gull->frozen, &thawed)) {
        return;                                     /* in the ice: nothing moves */
    }
    if (thawed) {
        gull->events |= GULL_EVENT_THAWED;
    }
    gull->clock += TICK_DT;
    gull->time += TICK_DT;
    const float length = phase_length(gull->phase);
    const float u = length > 0.0f ? clampf(gull->time / length, 0.0f, 1.0f) : 0.0f;
    const bool done = length > 0.0f && gull->time >= length;

    switch (gull->phase) {
    case GULL_CRUISE:
        gull->cruise_time += TICK_DT;
        gull->rest -= TICK_DT;
        cruise(gull);
        if (gull->rest <= 0.0f && fabsf(target.x - gull->pos.x) < GULL_NOTICE_RANGE) {
            enter(gull, GULL_STALK);
            gull->from = gull->pos;
            gull->events |= GULL_EVENT_NOTICE;
        }
        break;
    case GULL_STALK: {
        /* In over his head, following him; it hangs there swaying while it makes up its mind. */
        const Vec2 above = { target.x + sinf(gull->clock * 6.0f) * 6.0f, target.y - GULL_STALK_HEIGHT_PX };
        gull->facing = target.x >= gull->pos.x ? 1 : -1;
        const float e = ease(u);
        gull->pos = (Vec2){ gull->from.x + (above.x - gull->from.x) * e, gull->from.y + (above.y - gull->from.y) * e };
        if (done) {
            enter(gull, GULL_DIVE);
            gull->from = gull->pos;
            gull->to = (Vec2){ target.x, target.y - 6.0f };                                    /* at his head, where he is now */
            gull->via = (Vec2){ gull->pos.x + (gull->to.x - gull->pos.x) * 0.25f, gull->pos.y + (gull->to.y - gull->pos.y) * 0.55f };
        }
        break;
    }
    case GULL_DIVE:
        gull->pos = quad(gull->from, gull->via, gull->to, u * u);         /* it speeds up as it falls */
        if (done) {
            enter(gull, GULL_PECK);
            gull->jabs = 0;
        }
        break;
    case GULL_PECK: {
        const int jabs = (int)(gull->time * PECK_JABS_PER_SECOND);
        if (jabs != gull->jabs) {
            gull->events |= GULL_EVENT_PECK;
        }
        gull->jabs = jabs;
        /* The head thrusts at him and snaps back, a few times, while the body hangs there. */
        const float jab = fmodf(gull->time * PECK_JABS_PER_SECOND, 1.0f);
        gull->pos = (Vec2){ gull->to.x + (float)gull->facing * 4.0f * sinf(jab * 3.1415927f), gull->to.y + 3.0f * sinf(jab * 3.1415927f) };
        if (done) {
            enter(gull, GULL_CLIMB);
            gull->from = gull->pos;
            gull->to = (Vec2){ gull->pos.x + (float)gull->facing * 34.0f, gull->station.y };
            gull->via = (Vec2){ gull->pos.x, gull->to.y + 8.0f };
        }
        break;
    }
    case GULL_CLIMB:
        gull->pos = quad(gull->from, gull->via, gull->to, ease(u));
        if (done) {
            enter(gull, GULL_CRUISE);
            gull->station = gull->pos;                      /* the next patrol begins from where it is: no jump */
            gull->cruise_time = 0.0f;
            gull->rest = GULL_REST_TIME;
        }
        break;
    case GULL_STRUCK:
    default:
        gull->pos.x += gull->vel.x * TICK_DT;
        gull->pos.y += gull->vel.y * TICK_DT;
        gull->spin += (float)gull->facing * 700.0f * TICK_DT;
        if (gull->pos.x < screen_left - GULL_STRUCK_MARGIN_PX || gull->pos.x > screen_right + GULL_STRUCK_MARGIN_PX ||
            gull->pos.y < -GULL_STRUCK_MARGIN_PX) {
            gull->active = false;                           /* out of the screen, and gone */
        }
        break;
    }

    /* A wing beat is heard and seen each time the beat's phase comes round, while it flies. */
    if (gull->phase != GULL_STRUCK && gull->phase != GULL_DIVE) {
        const int beats = (int)(gull->clock * GULL_FLAP_HZ * (gull->phase == GULL_CLIMB ? 1.8f : 1.0f));
        if (beats != gull->beats) {
            gull->events |= GULL_EVENT_FLAP;
        }
        gull->beats = beats;
    }
}

void gulls_update(GullField *gulls, Vec2 target, float screen_left, float screen_right)
{
    for (int i = 0; i < MAX_GULLS; i++) {
        if (gulls->items[i].active) {
            update_one(&gulls->items[i], target, screen_left, screen_right);
        }
    }
}

int gulls_strike(GullField *gulls, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_GULLS; i++) {
        Gull *gull = &gulls->items[i];
        if (!gull->active || gull->phase == GULL_STRUCK || !rect_overlaps(gull_rect(gull), area)) {
            continue;
        }
        gull->phase = GULL_STRUCK;
        gull->time = 0.0f;
        gull->frozen = 0.0f;
        gull->facing = dir < 0 ? -1 : 1;
        gull->vel = (Vec2){ (float)gull->facing * GULL_STRUCK_SPEED_X, GULL_STRUCK_SPEED_Y };
        gull->events |= GULL_EVENT_STRUCK;
        count++;
    }
    return count;
}

int gulls_freeze(GullField *gulls, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_GULLS; i++) {
        Gull *gull = &gulls->items[i];
        if (!gull->active || gull->phase == GULL_STRUCK || !rect_overlaps(gull_rect(gull), area)) {
            continue;
        }
        if (freeze_start(&gull->frozen)) {
            gull->events |= GULL_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int gulls_touching(const GullField *gulls, Rect body)
{
    int best = -1;
    float best_distance = 0.0f;
    const float middle = body.x + body.w / 2.0f;
    for (int i = 0; i < MAX_GULLS; i++) {
        const Gull *gull = &gulls->items[i];
        const bool biting = gull->phase == GULL_DIVE || gull->phase == GULL_PECK || gull->phase == GULL_CLIMB;
        if (!gull->active || !biting || gull->frozen > 0.0f || !rect_overlaps(gull_rect(gull), body)) {
            continue;
        }
        const float distance = fabsf(gull->pos.x - middle);
        if (best < 0 || distance < best_distance) {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}

GullPose gull_pose(const Gull *gull)
{
    GullPose pose = { 0.0f, 0.0f, 0.0f, 0.0f, freeze_amount(gull->frozen) };
    const float beat = sinf(gull->clock * TAU_F * GULL_FLAP_HZ);
    switch (gull->phase) {
    case GULL_CRUISE:
        /* Mostly gliding with the wings bowed, a deep beat now and then. */
        pose.wing = clampf(0.9f * beat * (0.5f + 0.5f * sinf(gull->clock * 0.8f)), -0.45f, 1.0f);
        pose.tilt = 6.0f * cosf(gull->cruise_time / GULL_PATROL_SECONDS * TAU_F);
        break;
    case GULL_STALK:
        pose.wing = clampf(0.9f * beat, -0.45f, 1.0f);
        pose.beak = clampf(gull->time / GULL_STALK_TIME * 2.0f, 0.0f, 1.0f);       /* the scream opens as it hangs over him */
        pose.tilt = -12.0f;
        break;
    case GULL_DIVE:
        pose.wing = -1.0f;                                                      /* swept right back along the body */
        pose.tilt = 62.0f;
        pose.beak = 0.2f;
        break;
    case GULL_PECK:
        pose.wing = clampf(0.5f * beat, -0.45f, 1.0f);
        pose.tilt = 35.0f;
        pose.jab = sinf(fmodf(gull->time * PECK_JABS_PER_SECOND, 1.0f) * 3.1415927f);
        pose.beak = 0.15f + 0.5f * pose.jab;
        break;
    case GULL_CLIMB:
        pose.wing = clampf(beat, -0.45f, 1.0f);
        pose.tilt = -28.0f;
        break;
    case GULL_STRUCK:
    default:
        pose.wing = 0.2f;
        pose.tilt = gull->spin;
        pose.beak = 1.0f;
        break;
    }
    if (gull->frozen > 0.0f) {
        pose.wing = 0.0f;                                                       /* held mid-glide, wings raised */
    }
    return pose;
}
