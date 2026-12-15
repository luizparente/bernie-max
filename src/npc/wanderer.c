/*
 * wanderer.[ch] - The Bone Wanderers of Blizzard Pass (see wanderer.h).
 */
#include "npc/wanderer.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"
#include "npc/skeleton_fall.h"

#define WANDERER_STREAM 0xB07E5001u
#define TAU_F 6.2831853f
#define LEDGE_MIND_TIME 1.4f        /* seconds it minds the ledge it turned at, and not him */
#define SIGHT_UP_PX 48.0f           /* it sees him this far above or below */

void wanderers_clear(WandererField *wanderers)
{
    memset(wanderers, 0, sizeof *wanderers);
}

bool wanderers_add(WandererField *wanderers, Vec2 feet, Facing facing, bool pile)
{
    for (int i = 0; i < MAX_WANDERERS; i++) {
        Wanderer *wanderer = &wanderers->items[i];
        if (wanderer->active) {
            continue;
        }
        memset(wanderer, 0, sizeof *wanderer);
        wanderer->active = true;
        wanderer->state = pile ? WANDERER_PILE : WANDERER_WALKING;
        wanderer->facing = (int)facing;
        wanderer->body.size = (Vec2){ WANDERER_WIDTH, WANDERER_HEIGHT };
        wanderer->body.pos = (Vec2){ feet.x - WANDERER_WIDTH / 2.0f, feet.y - WANDERER_HEIGHT };
        wanderer->home_x = feet.x;
        wanderer->next_step = WANDERER_STEP_PX;
        return true;
    }
    return false;
}

Rect wanderer_rect(const Wanderer *wanderer)
{
    return body_rect(&wanderer->body);
}

int wanderers_place(WandererField *wanderers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    wanderers_clear(wanderers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ WANDERER_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, WANDERER_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_WANDERERS) {
        int row;
        if (!bone_walk_spot(map, col, WANDERER_AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 70) ? FACING_LEFT : FACING_RIGHT;      /* mostly turned towards him: he comes from the left */
        const bool pile = rng_percent(&rng, WANDERER_PILE_PERCENT);
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (wanderers_add(wanderers, feet, facing, pile)) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, WANDERER_GAP_MIN_COLS, WANDERER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const Wanderer *wanderer)
{
    return wanderer->body.pos.y + wanderer->body.size.y;
}

static float centre_x(const Wanderer *wanderer)
{
    return wanderer->body.pos.x + wanderer->body.size.x / 2.0f;
}

static bool floor_ahead(const TileMap *map, const Wanderer *wanderer)
{
    const Body *body = &wanderer->body;
    const float x = wanderer->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(wanderer) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

static bool sees(const Wanderer *wanderer, Vec2 target_feet)
{
    return fabsf(target_feet.x - centre_x(wanderer)) <= WANDERER_NOTICE_PX && fabsf(target_feet.y - feet_y(wanderer)) <= SIGHT_UP_PX;
}

static void walk(Wanderer *wanderer, const TileMap *map, Vec2 target_feet, float push)
{
    wanderer->minding = maxf(wanderer->minding - TICK_DT, 0.0f);
    const bool after_him = wanderer->minding <= 0.0f && sees(wanderer, target_feet);
    if (after_him) {
        wanderer->facing = target_feet.x < centre_x(wanderer) ? -1 : 1;
        if (!wanderer->chasing) {
            wanderer->events |= WANDERER_EVENT_NOTICE;
        }
    } else if ((centre_x(wanderer) - wanderer->home_x) * (float)wanderer->facing > WANDERER_PATROL_PX) {
        wanderer->facing = -wanderer->facing;
    }
    wanderer->chasing = after_him;
    if (!floor_ahead(map, wanderer)) {
        wanderer->facing = -wanderer->facing;
        wanderer->minding = LEDGE_MIND_TIME;
    }
    Body *body = &wanderer->body;
    const float target = (float)wanderer->facing * WANDERER_SPEED + push * SKELETON_WIND_SHARE;
    body->vel.x = approachf(body->vel.x, target, WANDERER_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if (contacts.left || contacts.right) {
        wanderer->facing = contacts.left ? 1 : -1;
    }
    wanderer->walk_distance += fabsf(body->vel.x) * TICK_DT;
    if (wanderer->walk_distance >= wanderer->next_step) {
        wanderer->next_step += WANDERER_STEP_PX;
        wanderer->events |= WANDERER_EVENT_STEP;
    }
}

/* Lying in its pieces: only gravity (it was struck in mid-step or on a slope). */
static void settle(Wanderer *wanderer, const TileMap *map)
{
    Body *body = &wanderer->body;
    body->vel.x = approachf(body->vel.x, 0.0f, WANDERER_ACCEL * 4.0f * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    (void)physics_move(map, body, TICK_DT);
}

static void update_one(Wanderer *wanderer, const TileMap *map, Vec2 target_feet, float push)
{
    wanderer->events = 0;
    bool thawed = false;
    if (freeze_tick(&wanderer->frozen, &thawed)) {
        return;                                     /* in the ice: nothing moves */
    }
    if (thawed) {
        wanderer->events |= WANDERER_EVENT_THAWED;
    }
    switch (wanderer->state) {
    case WANDERER_PILE:
        if (fabsf(target_feet.x - centre_x(wanderer)) <= WANDERER_RISE_RANGE_PX && fabsf(target_feet.y - feet_y(wanderer)) <= SIGHT_UP_PX) {
            wanderer->state = WANDERER_RISING;
            wanderer->timer = 0.0f;
            wanderer->events |= WANDERER_EVENT_RISE;
        }
        break;
    case WANDERER_RISING:
        wanderer->timer += TICK_DT;
        if (wanderer->timer >= WANDERER_RISE_TIME) {
            wanderer->state = WANDERER_WALKING;
            wanderer->facing = target_feet.x < centre_x(wanderer) ? -1 : 1;
        }
        break;
    case WANDERER_WALKING:
        walk(wanderer, map, target_feet, push);
        break;
    case WANDERER_COLLAPSED:
        settle(wanderer, map);
        wanderer->timer += TICK_DT;
        if (skeleton_fall_assembling_begins(wanderer->timer)) {
            wanderer->events |= WANDERER_EVENT_RISE;                                  /* it begins to put itself together */
        }
        if (skeleton_fall_done(wanderer->timer)) {
            wanderer->state = WANDERER_WALKING;
            wanderer->facing = target_feet.x < centre_x(wanderer) ? -1 : 1;
            wanderer->chasing = false;
            wanderer->timer = 0.0f;
        }
        break;
    }
}

void wanderers_update(WandererField *wanderers, const TileMap *map, Vec2 target_feet, const Wind *wind)
{
    for (int i = 0; i < MAX_WANDERERS; i++) {
        Wanderer *wanderer = &wanderers->items[i];
        if (wanderer->active) {
            const float push = wind != NULL ? wind_push_at(wind, centre_x(wanderer)) : 0.0f;
            update_one(wanderer, map, target_feet, push);
        }
    }
}

static bool upright(const Wanderer *wanderer, Rect area)
{
    return wanderer->active && (wanderer->state == WANDERER_WALKING || wanderer->state == WANDERER_RISING) && rect_overlaps(wanderer_rect(wanderer), area);
}

int wanderers_strike(WandererField *wanderers, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_WANDERERS; i++) {
        Wanderer *wanderer = &wanderers->items[i];
        if (!upright(wanderer, area)) {
            continue;
        }
        wanderer->state = WANDERER_COLLAPSED;
        wanderer->timer = 0.0f;
        wanderer->frozen = 0.0f;
        wanderer->chasing = false;
        wanderer->facing = dir < 0 ? -1 : 1;
        wanderer->body.vel.x = (float)wanderer->facing * 20.0f;                     /* the blow's last push: a few px, no more */
        wanderer->events |= WANDERER_EVENT_STRUCK;
        count++;
    }
    return count;
}

int wanderers_freeze(WandererField *wanderers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_WANDERERS; i++) {
        Wanderer *wanderer = &wanderers->items[i];
        if (upright(wanderer, area) && freeze_start(&wanderer->frozen)) {
            wanderer->events |= WANDERER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int wanderers_touching(const WandererField *wanderers, Rect body)
{
    for (int i = 0; i < MAX_WANDERERS; i++) {
        const Wanderer *wanderer = &wanderers->items[i];
        if (wanderer->active && wanderer->state == WANDERER_WALKING && wanderer->frozen <= 0.0f && rect_overlaps(wanderer_rect(wanderer), body)) {
            return i;
        }
    }
    return -1;
}

int wanderers_count(const WandererField *wanderers)
{
    int count = 0;
    for (int i = 0; i < MAX_WANDERERS; i++) {
        count += wanderers->items[i].active ? 1 : 0;
    }
    return count;
}

WandererPose wanderer_pose(const Wanderer *wanderer)
{
    WandererPose pose = { 1.0f, 0.0f, freeze_amount(wanderer->frozen), wanderer->facing, 0.0f };
    switch (wanderer->state) {
    case WANDERER_PILE:
        pose.rise = 0.0f;
        break;
    case WANDERER_RISING:
        pose.rise = clampf(wanderer->timer / WANDERER_RISE_TIME, 0.0f, 1.0f);
        break;
    case WANDERER_COLLAPSED:
        pose.fall = wanderer->timer + TICK_DT;
        break;
    case WANDERER_WALKING:
        if (wanderer->frozen <= 0.0f) {
            pose.lean = sinf(wanderer->walk_distance * TAU_F / (2.0f * WANDERER_STEP_PX));
        }
        break;
    }
    return pose;
}
