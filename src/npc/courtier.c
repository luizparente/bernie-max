/*
 * courtier.c - The Frost Courtiers (see courtier.h).
 */
#include "npc/courtier.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define COURTIER_STREAM 0x3C0A71E4u

#define STRIDE_PX      5.0f         /* px glided per drawing */
#define STEP_SOUND_PX  30.0f        /* one glide sound each whole stride */
#define BOW_SECONDS    0.22f        /* each drawing of the bow... */
#define RAISE_SECONDS  0.16f        /* ...of the raised arm... */
#define SPIN_SECONDS   0.06f        /* ...of the pirouette... */
#define HIT_SECONDS    0.1f         /* ...and of the blow */
#define AIR_ROWS       3

void courtiers_clear(CourtierField *field)
{
    if (field != NULL) {
        memset(field->items, 0, sizeof field->items);
    }
}

bool courtiers_add(CourtierField *field, Vec2 feet, Facing facing, uint32_t seed)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_COURTIERS; i++) {
        Courtier *c = &field->items[i];
        if (!c->active) {
            *c = (Courtier){ .active = true, .state = COURTIER_GLIDING, .facing = (int)facing, .variant = (int)(rng_hash(seed) % COURTIER_VARIANT_COUNT) };
            c->body.size = (Vec2){ COURTIER_WIDTH, COURTIER_HEIGHT };
            c->body.pos = (Vec2){ feet.x - COURTIER_WIDTH / 2.0f, feet.y - COURTIER_HEIGHT };
            c->home_x = feet.x;
            c->next_bow = COURTIER_BOW_EVERY_PX;
            c->next_step = STEP_SOUND_PX;
            return true;
        }
    }
    return false;
}

int courtiers_place(CourtierField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ COURTIER_STREAM ^ (uint32_t)first_col));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, COURTIER_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        int row;
        if (!bone_walk_spot(map, col, AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (!courtiers_add(field, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing, rng_hash(seed + (uint32_t)col))) {
            break;
        }
        placed++;
        col += enemy_ramp_gap(rng_range(&rng, COURTIER_GAP_MIN_COLS, COURTIER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

Rect courtier_rect(const Courtier *courtier)
{
    return body_rect(&courtier->body);
}

static float centre_x(const Courtier *c)
{
    return c->body.pos.x + c->body.size.x / 2.0f;
}

static float feet_y(const Courtier *c)
{
    return c->body.pos.y + c->body.size.y;
}

static bool floor_ahead(const TileMap *map, const Courtier *c)
{
    const float x = c->facing > 0 ? c->body.pos.x + c->body.size.x : c->body.pos.x - 2.0f;
    return tilemap_rect_is_blocked(map, (Rect){ x, feet_y(c) + 1.0f, 2.0f, 2.0f });
}

/* Runs it at `target` px/s. True when a wall stopped it. */
static bool move(Courtier *c, const TileMap *map, float target)
{
    Body *body = &c->body;
    body->vel.x = approachf(body->vel.x, target, COURTIER_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    return (contacts.left && c->facing < 0) || (contacts.right && c->facing > 0);
}

static void enter(Courtier *c, CourtierState state, uint8_t event)
{
    c->state = state;
    c->timer = 0.0f;
    c->events |= event;
}

static void glide(Courtier *c, const TileMap *map, Rect him)
{
    c->rest = maxf(c->rest - TICK_DT, 0.0f);
    const float across = (him.x + him.w / 2.0f) - centre_x(c);
    if (c->rest <= 0.0f && fabsf(across) <= COURTIER_SIGHT_PX && fabsf((him.y + him.h) - feet_y(c)) <= COURTIER_SIGHT_UP_PX) {
        c->facing = across < 0.0f ? -1 : 1;
        c->body.vel.x = 0.0f;
        enter(c, COURTIER_RAISING, COURTIER_EVENT_RAISE);
        return;
    }
    if ((centre_x(c) - c->home_x) * (float)c->facing > COURTIER_PATROL_PX || !floor_ahead(map, c)) {
        c->facing = -c->facing;
        c->body.vel.x = 0.0f;
    }
    if (move(c, map, floor_ahead(map, c) ? (float)c->facing * COURTIER_SPEED : 0.0f)) {
        c->facing = -c->facing;
    }
    c->walk_distance += fabsf(c->body.vel.x) * TICK_DT;
    if (c->walk_distance >= c->next_step) {
        c->next_step += STEP_SOUND_PX;
        c->events |= COURTIER_EVENT_GLIDE;
    }
    if (c->walk_distance >= c->next_bow) {
        c->next_bow += COURTIER_BOW_EVERY_PX;
        c->body.vel.x = 0.0f;
        enter(c, COURTIER_BOWING, COURTIER_EVENT_BOW);
    }
}

static void stand_for(Courtier *c, const TileMap *map, float seconds, CourtierState next, uint8_t event)
{
    (void)move(c, map, 0.0f);
    c->timer += TICK_DT;
    if (c->timer >= seconds) {
        enter(c, next, event);
    }
}

static void pirouette(Courtier *c, const TileMap *map)
{
    if (!floor_ahead(map, c)) {
        c->body.vel.x = 0.0f;                              /* the slide stops at the edge of its floor */
    } else {
        c->body.vel.x = (float)c->facing * COURTIER_SPIN_SPEED;
    }
    (void)move(c, map, c->body.vel.x);
    c->timer += TICK_DT;
    if (c->timer >= COURTIER_SPIN_TIME) {
        c->home_x = centre_x(c);
        c->rest = COURTIER_REST_TIME;
        c->body.vel.x = 0.0f;
        enter(c, COURTIER_GLIDING, 0);
    }
}

static void update_one(Courtier *c, const TileMap *map, FlingScreen screen, Rect him)
{
    c->events = 0;
    bool thawed = false;
    if (c->state != COURTIER_FLUNG && freeze_tick(&c->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        c->events |= COURTIER_EVENT_THAWED;
    }
    if (c->curtain && c->state != COURTIER_FLUNG) {
        c->body.vel.x = 0.0f;
        (void)move(c, map, 0.0f);
        c->state = COURTIER_BOWING;
        c->timer = minf(c->timer + TICK_DT, 2.5f * BOW_SECONDS);       /* down to the bottom of the bow, and held there */
        return;
    }
    switch (c->state) {
    case COURTIER_GLIDING:
        glide(c, map, him);
        break;
    case COURTIER_BOWING:
        stand_for(c, map, COURTIER_BOW_TIME, COURTIER_GLIDING, 0);
        break;
    case COURTIER_RAISING:
        stand_for(c, map, COURTIER_RAISE_TIME, COURTIER_PIROUETTE, COURTIER_EVENT_SPIN);
        break;
    case COURTIER_PIROUETTE:
        pirouette(c, map);
        break;
    case COURTIER_HURT:
    case COURTIER_FLUNG:
    default:
        c->active = fling_step(&c->body, &c->timer, screen);
        break;
    }
}

void courtiers_update(CourtierField *field, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_COURTIERS; i++) {
        if (field->items[i].active) {
            update_one(&field->items[i], map, field->screen, him);
        }
    }
}

static bool can_be_hit(const Courtier *c, Rect area)
{
    return c->active && c->state != COURTIER_FLUNG && rect_overlaps(courtier_rect(c), area);
}

int courtiers_strike(CourtierField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_COURTIERS; i++) {
        Courtier *c = &field->items[i];
        if (!can_be_hit(c, area)) {
            continue;
        }
        count++;
        c->frozen = 0.0f;
        c->facing = dir < 0 ? -1 : 1;
        c->body.vel = fling_launch(centre_x(c), c->facing, field->screen);
        enter(c, COURTIER_FLUNG, COURTIER_EVENT_STRUCK);
    }
    return count;
}

int courtiers_freeze(CourtierField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_COURTIERS; i++) {
        Courtier *c = &field->items[i];
        if (can_be_hit(c, area) && freeze_start(&c->frozen)) {
            c->events |= COURTIER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int courtiers_touching(const CourtierField *field, Rect body)
{
    for (int i = 0; i < MAX_COURTIERS; i++) {
        const Courtier *c = &field->items[i];
        if (c->active && c->state != COURTIER_FLUNG && !c->curtain && c->frozen <= 0.0f && rect_overlaps(courtier_rect(c), body)) {
            return i;
        }
    }
    return -1;
}

int courtiers_count(const CourtierField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_COURTIERS; i++) {
        count += field->items[i].active ? 1 : 0;
    }
    return count;
}

void courtiers_curtain(CourtierField *field)
{
    for (int i = 0; i < MAX_COURTIERS; i++) {
        Courtier *c = &field->items[i];
        if (c->active && c->state != COURTIER_FLUNG && !c->curtain) {
            c->curtain = true;
            c->state = COURTIER_BOWING;
            c->timer = 0.0f;
            c->events |= COURTIER_EVENT_BOW;
        }
    }
}

static int step_of(float amount, float each, int count)
{
    const int i = (int)(amount / each);
    return i < 0 ? 0 : (i >= count ? count - 1 : i);
}

int courtier_frame(const Courtier *courtier)
{
    switch (courtier->state) {
    case COURTIER_BOWING: {
        if (courtier->curtain) {
            return COURTIER_FRAME_BOW + step_of(courtier->timer, BOW_SECONDS, COURTIER_BOW_FRAMES);
        }
        const int i = step_of(courtier->timer, BOW_SECONDS, 2 * COURTIER_BOW_FRAMES - 1);      /* down, and up again */
        return COURTIER_FRAME_BOW + (i < COURTIER_BOW_FRAMES ? i : 2 * COURTIER_BOW_FRAMES - 2 - i);
    }
    case COURTIER_RAISING:
        return COURTIER_FRAME_RAISE + step_of(courtier->timer, RAISE_SECONDS, COURTIER_RAISE_FRAMES);
    case COURTIER_PIROUETTE:
        return COURTIER_FRAME_SPIN + (int)(courtier->timer / SPIN_SECONDS) % COURTIER_SPIN_FRAMES;
    case COURTIER_HURT:
    case COURTIER_FLUNG:
        return COURTIER_FRAME_HIT + step_of(courtier->timer, HIT_SECONDS, COURTIER_HIT_FRAMES);
    default:
        return COURTIER_FRAME_GLIDE + (int)(courtier->walk_distance / STRIDE_PX) % COURTIER_GLIDE_FRAMES;
    }
}
