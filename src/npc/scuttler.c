/*
 * scuttler.c - The Barnacle Scuttlers of the Icebound Wreck (see scuttler.h).
 */
#include "npc/scuttler.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define SCUTTLER_STREAM 0x5C177E12u
#define SCUTTLER_ACCEL  220.0f
#define TAU_F           6.2831853f
#define SCUTTLER_BURY_SALT 0x0B07ED11u

void scuttlers_clear(ScuttlerField *scuttlers)
{
    memset(scuttlers, 0, sizeof *scuttlers);
}

static Scuttler *add_one(ScuttlerField *scuttlers, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        Scuttler *scuttler = &scuttlers->items[i];
        if (scuttler->active) {
            continue;
        }
        memset(scuttler, 0, sizeof *scuttler);
        scuttler->active = true;
        scuttler->state = SCUTTLER_SCUTTLING;
        scuttler->facing = (int)facing;
        scuttler->variant = (int)(rng_hash(seed ^ SCUTTLER_STREAM) % (uint32_t)SCUTTLER_VARIANTS);
        scuttler->body.size = (Vec2){ SCUTTLER_WIDTH, SCUTTLER_HEIGHT };
        scuttler->body.pos = (Vec2){ feet.x - SCUTTLER_WIDTH / 2.0f, feet.y - SCUTTLER_HEIGHT };
        scuttler->home_x = feet.x;
        scuttler->next_step = SCUTTLER_STEP_PX;
        return scuttler;
    }
    return NULL;
}

bool scuttlers_add(ScuttlerField *scuttlers, Vec2 feet, Facing facing, uint32_t seed)
{
    return add_one(scuttlers, feet, facing, seed) != NULL;
}

Rect scuttler_rect(const Scuttler *scuttler)
{
    return body_rect(&scuttler->body);
}

int scuttlers_place(ScuttlerField *scuttlers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    scuttlers_clear(scuttlers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SCUTTLER_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, SCUTTLER_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_SCUTTLERS) {
        int row;
        if (!bone_walk_spot(map, col, SCUTTLER_AIR_ROWS, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        Scuttler *added = add_one(scuttlers, feet, facing, rng_hash(seed + (uint32_t)col));
        if (added != NULL) {
            placed++;
            /* the second half of the stage: some lie buried (a roll of its own, so the places above never move) */
            if (col >= (first_col + last_col) / 2 && (int)(rng_hash(seed + (uint32_t)col + SCUTTLER_BURY_SALT) % 100u) < SCUTTLER_BURY_PERCENT) {
                added->state = SCUTTLER_BURIED;
            }
        }
        col += enemy_ramp_gap(rng_range(&rng, SCUTTLER_GAP_MIN_COLS, SCUTTLER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float feet_y(const Scuttler *scuttler)
{
    return scuttler->body.pos.y + scuttler->body.size.y;
}

static float centre_x(const Scuttler *scuttler)
{
    return scuttler->body.pos.x + scuttler->body.size.x / 2.0f;
}

/* Is there floor just past the front edge? False at a ledge. */
static bool floor_ahead(const TileMap *map, const Scuttler *scuttler)
{
    const Body *body = &scuttler->body;
    const float x = scuttler->facing > 0 ? body->pos.x + body->size.x : body->pos.x - 2.0f;
    const Rect probe = { x, feet_y(scuttler) + 1.0f, 2.0f, 2.0f };
    return tilemap_rect_is_blocked(map, probe);
}

/* The list's push on it: only on the glazed planks, and a share of what he feels. */
static float slide_of(const Scuttler *scuttler, const TileMap *map, const Listing *listing)
{
    if (listing == NULL) {
        return 0.0f;
    }
    const int col = (int)floorf(centre_x(scuttler) / (float)TILE_SIZE);
    const int row = (int)floorf((feet_y(scuttler) + 1.0f) / (float)TILE_SIZE);
    return tilemap_get(map, col, row) == TILE_ICE ? listing_push_at(listing, centre_x(scuttler)) * LIST_SLIDE_SHARE : 0.0f;
}

static void tuck(Scuttler *scuttler)
{
    scuttler->state = SCUTTLER_TUCKED;
    scuttler->timer = 0.0f;
    scuttler->events |= SCUTTLER_EVENT_TUCK;
}

static void move(Scuttler *scuttler, const TileMap *map, float target, float slide)
{
    Body *body = &scuttler->body;
    body->vel.x = approachf(body->vel.x, target + slide, SCUTTLER_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    /* A wall in front tucks it; the rattle then turns it round, ONCE: it must not be turned here as well, or the rattle would turn it back at the wall and it would rattle there for ever. */
    if (scuttler->state == SCUTTLER_SCUTTLING && ((contacts.left && scuttler->facing < 0) || (contacts.right && scuttler->facing > 0))) {
        tuck(scuttler);
    }
}

static void scuttle(Scuttler *scuttler, const TileMap *map, const Listing *listing)
{
    const float slide = slide_of(scuttler, map, listing);
    if ((centre_x(scuttler) - scuttler->home_x) * (float)scuttler->facing > SCUTTLER_PATROL_PX || !floor_ahead(map, scuttler)) {
        tuck(scuttler);                                         /* the end of its patrol, or a ledge: it tucks in before it turns */
        return;
    }
    move(scuttler, map, (float)scuttler->facing * SCUTTLER_SPEED, slide);
    scuttler->walk_distance += fabsf(scuttler->body.vel.x) * TICK_DT;
    if (scuttler->walk_distance >= scuttler->next_step) {
        scuttler->next_step += SCUTTLER_STEP_PX;
        scuttler->events |= SCUTTLER_EVENT_STEP;
    }
}

static void rattle(Scuttler *scuttler, const TileMap *map, const Listing *listing)
{
    move(scuttler, map, 0.0f, slide_of(scuttler, map, listing));
    scuttler->timer += TICK_DT;
    if (scuttler->timer >= SCUTTLER_TUCK_TIME) {
        scuttler->facing = -scuttler->facing;
        scuttler->state = SCUTTLER_SCUTTLING;
    }
}

/* Under the floor: it waits for him; once he is near the snow heaves, and then it bursts out. */
static void lurk(Scuttler *scuttler, Rect him)
{
    const Rect me = scuttler_rect(scuttler);
    const float across = fabsf((him.x + him.w / 2.0f) - (me.x + me.w / 2.0f));
    const float level = fabsf((him.y + him.h) - (me.y + me.h));
    if (across <= SCUTTLER_AMBUSH_REACH_PX && level <= SCUTTLER_AMBUSH_LEVEL_PX) {
        scuttler->state = SCUTTLER_TREMBLING;
        scuttler->timer = 0.0f;
        scuttler->events |= SCUTTLER_EVENT_TREMBLE;
    }
}

static void heave(Scuttler *scuttler)
{
    scuttler->timer += TICK_DT;
    if (scuttler->timer >= SCUTTLER_TREMBLE_TIME) {
        scuttler->state = SCUTTLER_RISING;
        scuttler->timer = 0.0f;
        scuttler->events |= SCUTTLER_EVENT_BURST;
    }
}

static void climb_out(Scuttler *scuttler)
{
    scuttler->timer += TICK_DT;
    if (scuttler->timer >= SCUTTLER_RISE_TIME) {
        scuttler->state = SCUTTLER_SCUTTLING;
        scuttler->home_x = centre_x(scuttler);                  /* it patrols about the place it came up */
    }
}

static void update_one(Scuttler *scuttler, const TileMap *map, const Listing *listing, FlingScreen screen, Rect him)
{
    scuttler->events = 0;
    bool thawed = false;
    if (scuttler->state != SCUTTLER_FLUNG && freeze_tick(&scuttler->frozen, &thawed)) {
        return;                                                 /* in the ice: nothing moves */
    }
    if (thawed) {
        scuttler->events |= SCUTTLER_EVENT_THAWED;
    }
    switch (scuttler->state) {
    case SCUTTLER_BURIED:
        lurk(scuttler, him);
        break;
    case SCUTTLER_TREMBLING:
        heave(scuttler);
        break;
    case SCUTTLER_RISING:
        climb_out(scuttler);
        break;
    case SCUTTLER_SCUTTLING:
        scuttle(scuttler, map, listing);
        break;
    case SCUTTLER_TUCKED:
        rattle(scuttler, map, listing);
        break;
    case SCUTTLER_FLUNG:
    default:
        scuttler->active = fling_step(&scuttler->body, &scuttler->timer, screen);
        break;
    }
}

void scuttlers_update(ScuttlerField *scuttlers, const TileMap *map, const Listing *listing, Rect him)
{
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        if (scuttlers->items[i].active) {
            update_one(&scuttlers->items[i], map, listing, scuttlers->screen, him);
        }
    }
}

static bool can_be_hit(const Scuttler *scuttler, Rect area)
{
    return scuttler->active && scuttler->state != SCUTTLER_FLUNG && scuttler->state != SCUTTLER_BURIED && scuttler->state != SCUTTLER_TREMBLING && rect_overlaps(scuttler_rect(scuttler), area);
}

int scuttlers_strike(ScuttlerField *scuttlers, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        Scuttler *scuttler = &scuttlers->items[i];
        if (!can_be_hit(scuttler, area)) {
            continue;
        }
        scuttler->state = SCUTTLER_FLUNG;
        scuttler->timer = 0.0f;
        scuttler->frozen = 0.0f;
        scuttler->facing = dir < 0 ? -1 : 1;
        scuttler->body.vel = fling_launch(centre_x(scuttler), scuttler->facing, scuttlers->screen);
        scuttler->events |= SCUTTLER_EVENT_STRUCK;
        count++;
    }
    return count;
}

int scuttlers_freeze(ScuttlerField *scuttlers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        Scuttler *scuttler = &scuttlers->items[i];
        if (can_be_hit(scuttler, area) && freeze_start(&scuttler->frozen)) {
            scuttler->events |= SCUTTLER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int scuttlers_touching(const ScuttlerField *scuttlers, Rect body)
{
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        const Scuttler *scuttler = &scuttlers->items[i];
        if (can_be_hit(scuttler, body) && scuttler->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int scuttlers_count(const ScuttlerField *scuttlers)
{
    int count = 0;
    for (int i = 0; i < MAX_SCUTTLERS; i++) {
        count += scuttlers->items[i].active ? 1 : 0;
    }
    return count;
}

ScuttlerPose scuttler_pose(const Scuttler *scuttler)
{
    ScuttlerPose pose = { 0.0f, 0.0f, 0.0f, freeze_amount(scuttler->frozen), 1.0f, 0.0f };
    if (scuttler->state == SCUTTLER_BURIED) {
        pose.rise = 0.0f;
    } else if (scuttler->state == SCUTTLER_TREMBLING) {
        pose.rise = 0.0f;
        pose.heave = clampf(scuttler->timer / SCUTTLER_TREMBLE_TIME, 0.0f, 1.0f);
    } else if (scuttler->state == SCUTTLER_RISING) {
        pose.rise = clampf(scuttler->timer / SCUTTLER_RISE_TIME, 0.0f, 1.0f);
        pose.legs = 1.0f;
    } else if (scuttler->state == SCUTTLER_FLUNG) {
        pose.legs = 1.0f;                                                       /* thrown: legs wide */
    } else if (scuttler->state == SCUTTLER_TUCKED) {
        pose.tuck = clampf(scuttler->timer / (SCUTTLER_TUCK_TIME * 0.25f), 0.0f, 1.0f);
        pose.rattle = sinf(scuttler->timer * 90.0f);                            /* a fast shiver */
    } else if (scuttler->frozen <= 0.0f) {
        pose.legs = sinf(scuttler->walk_distance * TAU_F / (2.0f * SCUTTLER_STEP_PX));
    }
    return pose;
}
