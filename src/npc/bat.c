/*
 * bat.[ch] - The evil bats that hang from the roof of the cave.
 */
#include "npc/bat.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define TAU_F 6.2831853f

void bats_clear(BatField *bats)
{
    memset(bats, 0, sizeof *bats);
}

bool bats_add(BatField *bats, Vec2 perch, uint32_t seed)
{
    for (int i = 0; i < MAX_BATS; i++) {
        Bat *bat = &bats->items[i];
        if (bat->active) {
            continue;
        }
        memset(bat, 0, sizeof *bat);
        bat->active = true;
        bat->perch = perch;
        bat->pos = perch;
        bat->phase = BAT_ASLEEP;
        rng_seed(&bat->rng, rng_hash(seed ^ (uint32_t)(perch.x * 29.0f) ^ 0xBA7C0DEu));
        bat->facing = rng_percent(&bat->rng, 50) ? -1 : 1;
        waker_roll(&bat->waker, &bat->rng, BAT_WAKE_RANGE, BAT_WAKE_MIN_SHARE, BAT_ACTIVATE_PERCENT, BAT_LATE_PERCENT,
                   BAT_CONTACT_PERCENT);
        bat->clock = rng_float(&bat->rng, 0.0f, 10.0f);     /* no two sway together */
        return true;
    }
    return false;
}

int bats_place(BatField *bats, uint32_t seed, int first_col, int last_col, float perch_y)
{
    bats_clear(bats);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xBA75EEDu));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, BAT_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        if (bats_add(bats, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, perch_y }, seed)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, BAT_GAP_MIN_COLS, BAT_GAP_MAX_COLS), col, first_col, last_col);
    }
    return placed;
}

int bats_count(const BatField *bats)
{
    int count = 0;
    for (int i = 0; i < MAX_BATS; i++) {
        count += bats->items[i].active ? 1 : 0;
    }
    return count;
}

Rect bat_rect(const Bat *bat)
{
    return (Rect){ bat->pos.x - BAT_WIDTH / 2.0f, bat->pos.y - BAT_HEIGHT / 2.0f, BAT_WIDTH, BAT_HEIGHT };
}

/* ---- The script ------------------------------------------------------------------------------ */

static Vec2 quad(Vec2 a, Vec2 b, Vec2 c, float u)
{
    const float v = 1.0f - u;
    return (Vec2){ v * v * a.x + 2.0f * v * u * b.x + u * u * c.x, v * v * a.y + 2.0f * v * u * b.y + u * u * c.y };
}

/* A start slow and an end slow: the swoops are not at a steady pace. */
static float ease(float u)
{
    return u * u * (3.0f - 2.0f * u);
}

/* The loop or circle about `centre`: `turns` times round, starting and ending at `centre`, in the way it faces. */
static Vec2 around(const Bat *bat, float radius, float u)
{
    const float angle = TAU_F * u;
    return (Vec2){ bat->centre.x + (float)bat->facing * radius * sinf(angle),
                   bat->centre.y + radius * (1.0f - cosf(angle)) * 0.8f };
}

static void enter(Bat *bat, BatPhase phase)
{
    bat->phase = phase;
    bat->time = 0.0f;
    bat->centre = bat->pos;
}

static void begin_dive(Bat *bat, Vec2 target)
{
    enter(bat, BAT_DIVE);
    const float sweep = target.x >= bat->pos.x ? 1.0f : -1.0f;
    bat->facing = (int)sweep;
    bat->from = bat->pos;
    bat->via = (Vec2){ bat->pos.x, target.y };      /* straight down first, then bending in toward him */
    bat->to = target;
    bat->events |= BAT_EVENT_DIVE;
}

static void begin_climb(Bat *bat)
{
    enter(bat, BAT_CLIMB);
    bat->from = bat->pos;
    bat->to = (Vec2){ bat->pos.x + (float)bat->facing * 20.0f, bat->perch.y + BAT_CIRCLE_HEIGHT_PX };
    bat->via = (Vec2){ bat->pos.x, bat->to.y };     /* up first, then in over the top */
}

static float phase_length(BatPhase phase)
{
    switch (phase) {
    case BAT_WAKE:
        return BAT_WAKE_TIME;
    case BAT_FLUTTER:
        return BAT_FLUTTER_TIME;
    case BAT_DIVE:
        return BAT_DIVE_TIME;
    case BAT_CLIMB:
        return BAT_CLIMB_TIME;
    case BAT_CIRCLE:
        return BAT_CIRCLE_TIME;
    case BAT_ASLEEP:
    case BAT_STRUCK:
    default:
        return 0.0f;
    }
}

static void update_one(Bat *bat, Vec2 target, Rect target_box, float view_w, float screen_left, float screen_right)
{
    bat->events = 0;
    bool thawed = false;
    if (freeze_tick(&bat->frozen, &thawed)) {
        return;                                     /* in the ice: it hangs there, nothing moves */
    }
    if (thawed) {
        bat->events |= BAT_EVENT_THAWED;
    }
    bat->clock += TICK_DT;
    bat->time += TICK_DT;
    const float length = phase_length(bat->phase);
    const float u = length > 0.0f ? clampf(bat->time / length, 0.0f, 1.0f) : 0.0f;
    const bool done = length > 0.0f && bat->time >= length;

    switch (bat->phase) {
    case BAT_ASLEEP:
        bat->eyes = 0.0f;
        bat->pos = (Vec2){ bat->perch.x + 0.6f * sinf(bat->clock * 0.9f), bat->perch.y - BAT_ROOST_INSET_PX };
        if (waker_wakes(&bat->waker, target.x - bat->perch.x, view_w, rect_overlaps(bat_rect(bat), target_box),
                        BAT_LATE_DELAY)) {
            bat->facing = target.x >= bat->perch.x ? 1 : -1;
            enter(bat, BAT_WAKE);
            bat->events |= BAT_EVENT_WAKE;
        }
        break;
    case BAT_WAKE: {
        bat->eyes = clampf(u * 3.0f, 0.0f, 1.0f);
        /* It shivers in the roof (only its ears show), then pushes out and drops, catching itself at the end. */
        const bool shivering = u < BAT_WAKE_EMERGE_SHARE;
        const float shudder = shivering ? sinf(bat->clock * 60.0f) * 0.8f : 0.0f;
        const float fall = shivering ? 0.0f : ease((u - BAT_WAKE_EMERGE_SHARE) / (1.0f - BAT_WAKE_EMERGE_SHARE));
        const float roosting = bat->perch.y - BAT_ROOST_INSET_PX;
        bat->pos = (Vec2){ bat->perch.x + shudder, roosting + (bat->perch.y + BAT_DROP_PX - roosting) * fall };
        if (done) {
            enter(bat, BAT_FLUTTER);
        }
        break;
    }
    case BAT_FLUTTER:
        bat->pos = around(bat, BAT_FLUTTER_RADIUS, u);
        if (done) {
            begin_dive(bat, target);
        }
        break;
    case BAT_DIVE: {
        /* In two curves: down and in to where he was, then on past him and up. */
        const float sweep = (float)bat->facing;
        if (u < 0.55f) {
            bat->pos = quad(bat->from, bat->via, bat->to, ease(u / 0.55f));
        } else {
            const Vec2 out = { bat->to.x + sweep * BAT_DIVE_OVERSHOOT_PX, bat->to.y - 30.0f };
            const Vec2 bend = { bat->to.x + sweep * BAT_DIVE_OVERSHOOT_PX * 0.5f, bat->to.y };
            bat->pos = quad(bat->to, bend, out, ease((u - 0.55f) / 0.45f));
        }
        if (done) {
            begin_climb(bat);
        }
        break;
    }
    case BAT_CLIMB:
        bat->pos = quad(bat->from, bat->via, bat->to, ease(u));
        if (done) {
            enter(bat, BAT_CIRCLE);
        }
        break;
    case BAT_CIRCLE:
        bat->pos = around(bat, BAT_CIRCLE_RADIUS, u);
        if (done) {
            begin_dive(bat, target);
        }
        break;
    case BAT_STRUCK:
    default:
        bat->pos.x += bat->vel.x * TICK_DT;
        bat->pos.y += bat->vel.y * TICK_DT;
        bat->spin += (float)bat->facing * 900.0f * TICK_DT;
        if (bat->pos.x < screen_left - BAT_STRUCK_MARGIN_PX || bat->pos.x > screen_right + BAT_STRUCK_MARGIN_PX ||
            bat->pos.y < -BAT_STRUCK_MARGIN_PX) {
            bat->active = false;                    /* out of the screen, and gone */
        }
        break;
    }

    /* A wing beat is heard and seen each time the beat's phase comes round, while it flies. */
    if (bat->phase != BAT_ASLEEP && bat->phase != BAT_WAKE && bat->phase != BAT_STRUCK) {
        const int beats = (int)(bat->clock * BAT_FLAP_HZ);
        if (beats != bat->beats) {
            bat->events |= BAT_EVENT_FLAP;
        }
        bat->beats = beats;
    }
}

void bats_update(BatField *bats, Vec2 target, Rect target_box, float view_w, float screen_left, float screen_right)
{
    for (int i = 0; i < MAX_BATS; i++) {
        if (bats->items[i].active) {
            update_one(&bats->items[i], target, target_box, view_w, screen_left, screen_right);
        }
    }
}

int bats_strike(BatField *bats, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_BATS; i++) {
        Bat *bat = &bats->items[i];
        if (!bat->active || bat->phase == BAT_STRUCK || !rect_overlaps(bat_rect(bat), area)) {
            continue;
        }
        bat->phase = BAT_STRUCK;
        bat->frozen = 0.0f;                         /* (a blow breaks the ice) */
        bat->time = 0.0f;
        bat->facing = dir < 0 ? -1 : 1;
        bat->vel = (Vec2){ (float)bat->facing * BAT_STRUCK_SPEED_X, BAT_STRUCK_SPEED_Y };
        bat->eyes = 1.0f;
        bat->events |= BAT_EVENT_STRUCK;
        count++;
    }
    return count;
}

int bats_freeze(BatField *bats, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_BATS; i++) {
        Bat *bat = &bats->items[i];
        if (!bat->active || bat->phase == BAT_STRUCK || !rect_overlaps(bat_rect(bat), area)) {
            continue;
        }
        if (freeze_start(&bat->frozen)) {
            bat->events |= BAT_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int bats_touching(const BatField *bats, Rect body)
{
    int best = -1;
    float best_distance = 0.0f;
    const float middle = body.x + body.w / 2.0f;
    for (int i = 0; i < MAX_BATS; i++) {
        const Bat *bat = &bats->items[i];
        const bool awake = bat->phase == BAT_FLUTTER || bat->phase == BAT_DIVE || bat->phase == BAT_CLIMB ||
                           bat->phase == BAT_CIRCLE;
        if (!bat->active || !awake || bat->frozen > 0.0f || !rect_overlaps(bat_rect(bat), body)) {
            continue;
        }
        const float distance = fabsf(bat->pos.x - middle);
        if (best < 0 || distance < best_distance) {
            best = i;
            best_distance = distance;
        }
    }
    return best;
}

BatPose bat_pose(const Bat *bat)
{
    BatPose pose = { 0.0f, 0.0f, bat->eyes, false, false, 0.0f };
    switch (bat->phase) {
    case BAT_ASLEEP:
        pose.hanging = true;
        pose.folded = true;
        pose.wing = -1.0f;
        pose.tilt = BAT_HANG_TILT;
        /* An ear flicks now and then (each bat on its own beat, by where it hangs). */
        pose.ear = fmodf(bat->clock + bat->perch.x * 0.37f, BAT_EAR_FLICK_EVERY) < BAT_EAR_FLICK_TIME ? 1.0f : 0.0f;
        break;
    case BAT_WAKE: {
        /* Head down in the roof, then it turns over as it drops and its wings unfurl. */
        const float u = clampf(bat->time / BAT_WAKE_TIME, 0.0f, 1.0f);
        const float turn = clampf((u - BAT_WAKE_EMERGE_SHARE) / (1.0f - BAT_WAKE_EMERGE_SHARE), 0.0f, 1.0f);
        pose.hanging = turn < 0.5f;
        pose.folded = turn < 0.4f;
        pose.tilt = BAT_HANG_TILT * (1.0f - turn);
        pose.wing = turn < 0.4f ? -1.0f : -1.0f + (1.0f + sinf(bat->clock * TAU_F * BAT_FLAP_HZ)) * turn;
        pose.ear = u < BAT_WAKE_EMERGE_SHARE ? 1.0f : 0.0f;
        break;
    }
    case BAT_DIVE: {
        /* Wings swept back and tucked while it falls on him, spread wide as it pulls out. */
        const float u = clampf(bat->time / BAT_DIVE_TIME, 0.0f, 1.0f);
        pose.wing = u < 0.55f ? -0.7f : 0.7f * sinf(bat->clock * TAU_F * BAT_FLAP_HZ);
        pose.tilt = u < 0.55f ? 55.0f : -20.0f;
        break;
    }
    case BAT_STRUCK:
        pose.wing = 0.3f;
        pose.tilt = bat->spin;
        break;
    case BAT_FLUTTER:
    case BAT_CLIMB:
    case BAT_CIRCLE:
    default:
        pose.wing = sinf(bat->clock * TAU_F * BAT_FLAP_HZ);
        pose.tilt = bat->phase == BAT_CLIMB ? -25.0f : 0.0f;
        break;
    }
    return pose;
}
