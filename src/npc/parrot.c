/*
 * parrot.c - The Spectral Parrots of the Icebound Wreck (see parrot.h).
 */
#include "npc/parrot.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define PARROT_STREAM   0x9A2207C1u
#define WING_RATE       7.0f        /* beats a second in flight */
#define PERCH_NOTICE_UP 40.0f       /* it will not squawk at him if he is this far above its perch */
#define PERCH_NOTICE_DOWN 150.0f

void parrots_clear(ParrotField *parrots)
{
    memset(parrots, 0, sizeof *parrots);
}

static void set_centre(Parrot *parrot, Vec2 centre)
{
    parrot->body.pos = (Vec2){ centre.x - PARROT_WIDTH / 2.0f, centre.y - PARROT_HEIGHT / 2.0f };
}

static Vec2 centre_of(const Parrot *parrot)
{
    return (Vec2){ parrot->body.pos.x + parrot->body.size.x / 2.0f, parrot->body.pos.y + parrot->body.size.y / 2.0f };
}

bool parrots_add(ParrotField *parrots, Vec2 perch, Facing facing)
{
    for (int i = 0; i < MAX_PARROTS; i++) {
        Parrot *parrot = &parrots->items[i];
        if (parrot->active) {
            continue;
        }
        memset(parrot, 0, sizeof *parrot);
        parrot->active = true;
        parrot->state = PARROT_PERCHED;
        parrot->facing = (int)facing;
        parrot->perch = perch;
        parrot->body.size = (Vec2){ PARROT_WIDTH, PARROT_HEIGHT };
        set_centre(parrot, perch);
        parrot->clock = (float)(rng_hash((uint32_t)perch.x) % 100u) / 100.0f * 3.0f;       /* not all beating together */
        return true;
    }
    return false;
}

Rect parrot_rect(const Parrot *parrot)
{
    return body_rect(&parrot->body);
}

/* The row of the top of a plank or brick with open air over it in `col` (the highest such), or -1. */
static int perch_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType type = tilemap_get(map, col, row);
        if (type != TILE_SHELF && type != TILE_BRICK) {
            continue;
        }
        bool clear = row - PARROT_AIR_ROWS >= 0;
        for (int up = 1; up <= PARROT_AIR_ROWS && clear; up++) {
            clear = tilemap_get(map, col, row - up) == TILE_EMPTY;
        }
        if (clear) {
            return row;
        }
    }
    return -1;
}

int parrots_place(ParrotField *parrots, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    parrots_clear(parrots);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ PARROT_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, PARROT_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_PARROTS) {
        const int row = perch_row(map, col);
        if (row < 0) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 perch = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) - PARROT_HEIGHT / 2.0f };
        if (parrots_add(parrots, perch, facing)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, PARROT_GAP_MIN_COLS, PARROT_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

/* A point `u` (0..1) of the way along the quadratic arc from `a` through the control point `via` to `b`. */
static Vec2 arc(Vec2 a, Vec2 via, Vec2 b, float u)
{
    const float v = 1.0f - u;
    return (Vec2){ v * v * a.x + 2.0f * v * u * via.x + u * u * b.x, v * v * a.y + 2.0f * v * u * via.y + u * u * b.y };
}

/* The swoop's control point: halfway across, hung below the straight line by PARROT_DIVE_DEPTH_PX (a U of a dive). */
static Vec2 swoop_via(Vec2 a, Vec2 b)
{
    return (Vec2){ (a.x + b.x) / 2.0f, maxf(a.y, b.y) + PARROT_DIVE_DEPTH_PX };
}

static void beat(Parrot *parrot, float rate)
{
    const int beats = (int)floorf(parrot->clock * rate);
    if (beats != parrot->beats) {
        parrot->beats = beats;
        parrot->events |= PARROT_EVENT_FLAP;
    }
}

static void update_perched(Parrot *parrot, Vec2 target)
{
    parrot->rest = maxf(parrot->rest - TICK_DT, 0.0f);
    const Vec2 here = centre_of(parrot);
    const float dx = target.x - here.x;
    const float dy = target.y - here.y;
    if (fabsf(dx) <= PARROT_NOTICE_PX && dy >= -PERCH_NOTICE_UP && dy <= PERCH_NOTICE_DOWN) {
        parrot->facing = dx < 0.0f ? -1 : 1;
        if (parrot->rest <= 0.0f) {
            parrot->state = PARROT_SQUAWKING;
            parrot->timer = 0.0f;
            parrot->events |= PARROT_EVENT_SQUAWK;
        }
    }
}

static void update_squawking(Parrot *parrot, Vec2 target)
{
    parrot->timer += TICK_DT;
    parrot->facing = target.x < parrot->perch.x ? -1 : 1;
    if (parrot->timer >= PARROT_SQUAWK_TIME) {
        parrot->state = PARROT_DIVING;
        parrot->timer = 0.0f;
        parrot->to = target;                                            /* where he is now: it does not follow him */
        parrot->events |= PARROT_EVENT_DIVE;
    }
}

static void update_diving(Parrot *parrot)
{
    parrot->timer += TICK_DT;
    beat(parrot, WING_RATE);
    const float u = clampf(parrot->timer / PARROT_DIVE_TIME, 0.0f, 1.0f);
    set_centre(parrot, arc(parrot->perch, swoop_via(parrot->perch, parrot->to), parrot->to, u));
    parrot->facing = parrot->to.x < parrot->perch.x ? -1 : 1;
    if (u >= 1.0f) {
        parrot->state = PARROT_RETURNING;
        parrot->timer = 0.0f;
    }
}

static void update_returning(Parrot *parrot)
{
    parrot->timer += TICK_DT;
    beat(parrot, WING_RATE);
    const float u = clampf(parrot->timer / PARROT_RETURN_TIME, 0.0f, 1.0f);
    set_centre(parrot, arc(parrot->to, swoop_via(parrot->to, parrot->perch), parrot->perch, u));
    if (u >= 1.0f) {
        parrot->state = PARROT_PERCHED;
        parrot->rest = PARROT_REST_TIME;
        set_centre(parrot, parrot->perch);
        parrot->events |= PARROT_EVENT_PERCH;
    }
}

static void update_one(Parrot *parrot, Vec2 target, FlingScreen screen)
{
    parrot->events = 0;
    parrot->clock += TICK_DT;
    bool thawed = false;
    if (parrot->state != PARROT_FLUNG && freeze_tick(&parrot->frozen, &thawed)) {
        return;                                                         /* in the ice: it hangs where it is */
    }
    if (thawed) {
        parrot->events |= PARROT_EVENT_THAWED;
    }
    switch (parrot->state) {
    case PARROT_PERCHED:
        update_perched(parrot, target);
        break;
    case PARROT_SQUAWKING:
        update_squawking(parrot, target);
        break;
    case PARROT_DIVING:
        update_diving(parrot);
        break;
    case PARROT_RETURNING:
        update_returning(parrot);
        break;
    case PARROT_FLUNG:
    default:
        parrot->active = fling_step(&parrot->body, &parrot->timer, screen);
        break;
    }
}

void parrots_update(ParrotField *parrots, Vec2 target)
{
    for (int i = 0; i < MAX_PARROTS; i++) {
        if (parrots->items[i].active) {
            update_one(&parrots->items[i], target, parrots->screen);
        }
    }
}

static bool can_be_hit(const Parrot *parrot, Rect area)
{
    return parrot->active && parrot->state != PARROT_FLUNG && rect_overlaps(parrot_rect(parrot), area);
}

int parrots_strike(ParrotField *parrots, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_PARROTS; i++) {
        Parrot *parrot = &parrots->items[i];
        if (!can_be_hit(parrot, area)) {
            continue;
        }
        parrot->state = PARROT_FLUNG;
        parrot->timer = 0.0f;
        parrot->frozen = 0.0f;
        parrot->facing = dir < 0 ? -1 : 1;
        parrot->body.vel = fling_launch(centre_of(parrot).x, parrot->facing, parrots->screen);
        parrot->events |= PARROT_EVENT_STRUCK;
        count++;
    }
    return count;
}

int parrots_freeze(ParrotField *parrots, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_PARROTS; i++) {
        Parrot *parrot = &parrots->items[i];
        if (can_be_hit(parrot, area) && freeze_start(&parrot->frozen)) {
            parrot->events |= PARROT_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int parrots_touching(const ParrotField *parrots, Rect body)
{
    for (int i = 0; i < MAX_PARROTS; i++) {
        const Parrot *parrot = &parrots->items[i];
        if (can_be_hit(parrot, body) && parrot->frozen <= 0.0f && (parrot->state == PARROT_DIVING || parrot->state == PARROT_RETURNING)) {
            return i;
        }
    }
    return -1;
}

int parrots_count(const ParrotField *parrots)
{
    int count = 0;
    for (int i = 0; i < MAX_PARROTS; i++) {
        count += parrots->items[i].active ? 1 : 0;
    }
    return count;
}

ParrotPose parrot_pose(const Parrot *parrot)
{
    ParrotPose pose = { 0.0f, 0.0f, 0.0f, 0.0f, freeze_amount(parrot->frozen), parrot->state == PARROT_PERCHED || parrot->state == PARROT_SQUAWKING };
    switch (parrot->state) {
    case PARROT_PERCHED:
        pose.wing = 0.1f + 0.05f * sinf(parrot->clock * 2.0f);          /* folded, with an idle ruffle */
        pose.bob = sinf(parrot->clock * 3.0f);
        break;
    case PARROT_SQUAWKING:
        pose.squawk = 0.5f + 0.5f * sinf(parrot->timer * 38.0f);        /* the glow pulses, the beak works */
        pose.wing = -0.3f * clampf(parrot->timer / PARROT_SQUAWK_TIME, 0.0f, 1.0f);   /* it rears up, wings lifting */
        break;
    case PARROT_DIVING:
        pose.wing = -0.35f + 1.35f * (0.5f + 0.5f * sinf(parrot->clock * WING_RATE * 6.2831853f));
        pose.lean = 38.0f * sinf(clampf(parrot->timer / PARROT_DIVE_TIME, 0.0f, 1.0f) * 3.14159265f);
        break;
    case PARROT_RETURNING:
        pose.wing = -0.45f + 1.45f * (0.5f + 0.5f * sinf(parrot->clock * WING_RATE * 6.2831853f));
        pose.lean = -22.0f * sinf(clampf(parrot->timer / PARROT_RETURN_TIME, 0.0f, 1.0f) * 3.14159265f);
        break;
    case PARROT_FLUNG:
    default:
        pose.wing = 0.6f;
        pose.squawk = 1.0f;
        break;
    }
    return pose;
}
