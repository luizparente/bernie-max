/*
 * ice_knight.c - The Ice Knights of the Snow Fort (see ice_knight.h).
 */
#include "npc/ice_knight.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define KNIGHT_STREAM 0x1CE41C47u
#define KNIGHT_ACCEL  420.0f
#define KNIGHT_STEP_PX 14.0f
#define TAU_F         6.2831853f

void ice_knights_clear(IceKnightField *field)
{
    memset(field, 0, sizeof *field);
}

bool ice_knights_add(IceKnightField *field, Vec2 feet, Facing facing)
{
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        IceKnight *knight = &field->items[i];
        if (knight->active) {
            continue;
        }
        memset(knight, 0, sizeof *knight);
        knight->active = true;
        knight->state = KNIGHT_GUARD;
        knight->facing = (int)facing;
        knight->hits_left = KNIGHT_HITS;
        knight->body.size = (Vec2){ KNIGHT_WIDTH, KNIGHT_HEIGHT };
        knight->body.pos = (Vec2){ feet.x - KNIGHT_WIDTH / 2.0f, feet.y - KNIGHT_HEIGHT };
        knight->home_x = feet.x;
        knight->next_step = KNIGHT_STEP_PX;
        return true;
    }
    return false;
}

Rect ice_knight_rect(const IceKnight *knight)
{
    return body_rect(&knight->body);
}

int ice_knights_place(IceKnightField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    int placed = 0;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ KNIGHT_STREAM));
    int col = first_col + rng_range(&rng, 0, KNIGHT_GAP_MIN_COLS / 2);
    while (col <= last_col) {
        int row;
        if (!bone_walk_spot(map, col, KNIGHT_AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (ice_knights_add(field, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) }, facing)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, KNIGHT_GAP_MIN_COLS, KNIGHT_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const IceKnight *knight)
{
    return knight->body.pos.y + knight->body.size.y;
}

static float centre_x(const IceKnight *knight)
{
    return knight->body.pos.x + knight->body.size.x / 2.0f;
}

static bool floor_ahead(const TileMap *map, const IceKnight *knight)
{
    const Body *body = &knight->body;
    const float x = knight->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(knight) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static Contacts move(IceKnight *knight, const TileMap *map, float target)
{
    Body *body = &knight->body;
    body->vel.x = approachf(body->vel.x, target, KNIGHT_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    return physics_move(map, body, TICK_DT);
}

static void step_sound(IceKnight *knight)
{
    knight->walk_distance += fabsf(knight->body.vel.x) * TICK_DT;
    if (knight->walk_distance >= knight->next_step) {
        knight->next_step += KNIGHT_STEP_PX;
        knight->events |= KNIGHT_EVENT_STEP;
    }
}

/* Is he in its sight: ahead or behind within KNIGHT_SIGHT_PX, and level? (which way it must turn is `side`.) */
static bool sees(const IceKnight *knight, Rect him, int *side)
{
    const float across = (him.x + him.w / 2.0f) - centre_x(knight);
    *side = across < 0.0f ? -1 : 1;
    return fabsf(across) <= KNIGHT_SIGHT_PX && fabsf((him.y + him.h) - feet_y(knight)) <= KNIGHT_SIGHT_LEVEL_PX;
}

static void guard(IceKnight *knight, const TileMap *map, Rect him)
{
    int side;
    if (sees(knight, him, &side)) {
        knight->facing = side;                                  /* it turns to him, plants its feet and lowers the shield */
        knight->state = KNIGHT_WINDUP;
        knight->timer = 0.0f;
        knight->events |= KNIGHT_EVENT_WINDUP;
        return;
    }
    const float from_home = centre_x(knight) - knight->home_x;
    if (from_home * (float)knight->facing > KNIGHT_PATROL_PX || !floor_ahead(map, knight)) {
        knight->facing = -knight->facing;                       /* the end of its beat: about face */
    }
    const Contacts contacts = move(knight, map, (float)knight->facing * KNIGHT_MARCH_SPEED);
    if ((contacts.left && knight->facing < 0) || (contacts.right && knight->facing > 0)) {
        knight->facing = -knight->facing;
    }
    step_sound(knight);
}

static void wind_up(IceKnight *knight, const TileMap *map)
{
    (void)move(knight, map, 0.0f);
    knight->timer += TICK_DT;
    if (knight->timer >= KNIGHT_WINDUP_TIME) {
        knight->state = KNIGHT_CHARGE;
        knight->timer = 0.0f;
        knight->events |= KNIGHT_EVENT_CHARGE;
    }
}

static void charge(IceKnight *knight, const TileMap *map)
{
    const bool edge = !floor_ahead(map, knight);
    const Contacts contacts = move(knight, map, edge ? 0.0f : (float)knight->facing * KNIGHT_CHARGE_SPEED);
    step_sound(knight);
    knight->timer += TICK_DT;
    const bool wall = (contacts.left && knight->facing < 0) || (contacts.right && knight->facing > 0);
    if (edge || wall || knight->timer >= KNIGHT_CHARGE_MAX_TIME) {
        knight->state = KNIGHT_RECOVER;
        knight->timer = 0.0f;
        knight->body.vel.x = 0.0f;                              /* it stops where it is: its rush must never carry it over the ledge it stopped at */
    }
}

static void recover(IceKnight *knight, const TileMap *map)
{
    (void)move(knight, map, 0.0f);
    knight->timer += TICK_DT;
    if (knight->timer >= KNIGHT_RECOVER_TIME) {
        knight->state = KNIGHT_GUARD;
    }
}

static void stagger(IceKnight *knight, const TileMap *map)
{
    (void)move(knight, map, 0.0f);
    knight->timer += TICK_DT;
    if (knight->timer >= KNIGHT_STAGGER_TIME) {
        knight->state = KNIGHT_GUARD;
    }
}

static void update_one(IceKnight *knight, const TileMap *map, FlingScreen screen, Rect him)
{
    knight->events = 0;
    bool thawed = false;
    if (knight->state != KNIGHT_FLUNG && freeze_tick(&knight->frozen, &thawed)) {
        return;                                                 /* in the ice: nothing moves */
    }
    if (thawed) {
        knight->events |= KNIGHT_EVENT_THAWED;
    }
    switch (knight->state) {
    case KNIGHT_GUARD:
        guard(knight, map, him);
        break;
    case KNIGHT_WINDUP:
        wind_up(knight, map);
        break;
    case KNIGHT_CHARGE:
        charge(knight, map);
        break;
    case KNIGHT_RECOVER:
        recover(knight, map);
        break;
    case KNIGHT_STAGGERED:
        stagger(knight, map);
        break;
    case KNIGHT_FLUNG:
    default:
        knight->active = fling_step(&knight->body, &knight->timer, screen);
        break;
    }
}

void ice_knights_update(IceKnightField *field, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        if (field->items[i].active) {
            update_one(&field->items[i], map, field->screen, him);
        }
    }
}

static bool can_be_hit(const IceKnight *knight, Rect area)
{
    return knight->active && knight->state != KNIGHT_FLUNG && rect_overlaps(ice_knight_rect(knight), area);
}

int ice_knights_strike(IceKnightField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        IceKnight *knight = &field->items[i];
        if (!can_be_hit(knight, area) || knight->state == KNIGHT_STAGGERED) {
            continue;                                           /* (a knight that is already reeling takes no second blow from the same swing) */
        }
        count++;
        knight->frozen = 0.0f;
        knight->hits_left--;
        if (knight->hits_left > 0) {
            knight->state = KNIGHT_STAGGERED;                   /* the shield cracks: it reels */
            knight->timer = 0.0f;
            knight->events |= KNIGHT_EVENT_CRACKED;
            continue;
        }
        knight->state = KNIGHT_FLUNG;
        knight->timer = 0.0f;
        knight->facing = dir < 0 ? -1 : 1;
        knight->body.vel = fling_launch(centre_x(knight), knight->facing, field->screen);
        knight->events |= KNIGHT_EVENT_STRUCK;
    }
    return count;
}

int ice_knights_freeze(IceKnightField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        IceKnight *knight = &field->items[i];
        if (can_be_hit(knight, area) && freeze_start(&knight->frozen)) {
            knight->events |= KNIGHT_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int ice_knights_touching(const IceKnightField *field, Rect body)
{
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        const IceKnight *knight = &field->items[i];
        if (can_be_hit(knight, body) && knight->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int ice_knights_count(const IceKnightField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        count += field->items[i].active ? 1 : 0;
    }
    return count;
}

KnightPose knight_pose(const IceKnight *knight)
{
    KnightPose pose = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, knight->hits_left < KNIGHT_HITS, freeze_amount(knight->frozen) };
    if (knight->frozen > 0.0f) {
        return pose;
    }
    switch (knight->state) {
    case KNIGHT_WINDUP:
        pose.shield = clampf(knight->timer / KNIGHT_WINDUP_TIME, 0.0f, 1.0f);
        pose.mist = 0.5f;
        break;
    case KNIGHT_CHARGE:
        pose.shield = 1.0f;
        pose.charge = clampf(knight->timer / 0.25f, 0.0f, 1.0f);
        pose.legs = sinf(knight->walk_distance * TAU_F / (2.0f * KNIGHT_STEP_PX));
        break;
    case KNIGHT_RECOVER:
        pose.shield = 1.0f - clampf(knight->timer / KNIGHT_RECOVER_TIME, 0.0f, 1.0f);
        pose.mist = 1.0f - 0.5f * clampf(knight->timer / KNIGHT_RECOVER_TIME, 0.0f, 1.0f);
        break;
    case KNIGHT_STAGGERED:
        pose.stagger = 1.0f - clampf(knight->timer / KNIGHT_STAGGER_TIME, 0.0f, 1.0f);
        break;
    case KNIGHT_FLUNG:
        pose.legs = 1.0f;
        break;
    case KNIGHT_GUARD:
    default:
        pose.legs = sinf(knight->walk_distance * TAU_F / (2.0f * KNIGHT_STEP_PX));
        pose.mist = 0.25f;
        break;
    }
    return pose;
}
