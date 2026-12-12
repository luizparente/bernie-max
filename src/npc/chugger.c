/*
 * chugger.c - The Choo-Choo Chuggers of the Elf Workshop (see chugger.h).
 */
#include "npc/chugger.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define CHUGGER_STREAM  0xC40C640Fu
#define TAU_F           6.2831853f
#define WHEEL_RADIUS_PX 4.0f

void chuggers_clear(ChuggerField *chuggers)
{
    memset(chuggers, 0, sizeof *chuggers);
}

static float idle_length(uint32_t *rolls)
{
    *rolls = rng_hash(*rolls + 1u);
    return CHUGGER_IDLE_MIN + (CHUGGER_IDLE_MAX - CHUGGER_IDLE_MIN) * (float)(*rolls % 1000u) / 999.0f;
}

bool chuggers_add(ChuggerField *chuggers, float rail_left, float feet_y, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        Chugger *chugger = &chuggers->items[i];
        if (chugger->active) {
            continue;
        }
        memset(chugger, 0, sizeof *chugger);
        chugger->active = true;
        chugger->state = CHUGGER_IDLE;
        chugger->facing = (int)facing;
        chugger->hits_left = CHUGGER_HITS;
        chugger->rolls = rng_hash(seed ^ CHUGGER_STREAM);
        chugger->idle_for = idle_length(&chugger->rolls);
        chugger->rail_left = rail_left;
        chugger->rail_right = rail_left + (float)(CHUGGER_RAIL_COLS * TILE_SIZE) - CHUGGER_WIDTH;
        chugger->body.size = (Vec2){ CHUGGER_WIDTH, CHUGGER_HEIGHT };
        const float x = facing == FACING_LEFT ? chugger->rail_right : chugger->rail_left;      /* it begins at the end it points away from */
        chugger->body.pos = (Vec2){ x, feet_y - CHUGGER_HEIGHT };
        return true;
    }
    return false;
}

Rect chugger_rect(const Chugger *chugger)
{
    return body_rect(&chugger->body);
}

Rect chugger_roof_rect(const Chugger *chugger)
{
    const Rect box = chugger_rect(chugger);
    return (Rect){ box.x, box.y, box.w, CHUGGER_ROOF_PX };
}

static Rect catcher_rect(const Chugger *chugger)
{
    const Rect box = chugger_rect(chugger);
    return (Rect){ chugger->facing > 0 ? box.x + box.w - CHUGGER_CATCHER_PX : box.x, box.y + box.h / 2.0f, CHUGGER_CATCHER_PX, box.h / 2.0f };
}

/* ---- Placement ---------------------------------------------------------- */

static bool ground_run(const TileMap *map, int col, int *surface)
{
    int row = -1;
    for (int r = 0; r < map->rows && row < 0; r++) {
        row = tilemap_get(map, col, r) == TILE_GROUND ? r : -1;
    }
    if (row < 0) {
        return false;
    }
    for (int dc = 0; dc < CHUGGER_RAIL_COLS; dc++) {
        int here = -1;
        for (int r = 0; r < map->rows && here < 0; r++) {
            here = tilemap_get(map, col + dc, r) == TILE_GROUND ? r : -1;
        }
        if (here != row) {
            return false;
        }
        for (int up = 1; up <= CHUGGER_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int chuggers_place(ChuggerField *chuggers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    chuggers_clear(chuggers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ CHUGGER_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, CHUGGER_GAP_MIN_COLS / 2);
    while (col + CHUGGER_RAIL_COLS <= last_col && placed < MAX_CHUGGERS) {
        int row;
        if (!ground_run(map, col, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 50) ? FACING_LEFT : FACING_RIGHT;
        if (chuggers_add(chuggers, (float)(col * TILE_SIZE), (float)(row * TILE_SIZE), facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += CHUGGER_RAIL_COLS + enemy_ramp_gap(rng_range(&rng, CHUGGER_GAP_MIN_COLS, CHUGGER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float end_of_track(const Chugger *chugger)
{
    return chugger->facing > 0 ? chugger->rail_right : chugger->rail_left;
}

static void charge(Chugger *chugger)
{
    Body *body = &chugger->body;
    const float step = CHUGGER_SPEED * TICK_DT;
    const float end = end_of_track(chugger);
    const float left = fabsf(end - body->pos.x);
    body->pos.x += (float)chugger->facing * minf(step, left);
    chugger->travelled += minf(step, left);
    chugger->next_spark += minf(step, left);
    if (chugger->next_spark >= CHUGGER_SPARK_EVERY_PX) {
        chugger->next_spark -= CHUGGER_SPARK_EVERY_PX;
        chugger->events |= CHUGGER_EVENT_SPARK;
    }
    if (left <= step) {
        chugger->state = CHUGGER_IDLE;
        chugger->timer = 0.0f;
        chugger->facing = -chugger->facing;       /* at the end, it turns to go back the other way */
        chugger->idle_for = idle_length(&chugger->rolls);
        chugger->events |= CHUGGER_EVENT_ARRIVE;
    }
}

static void update_one(Chugger *chugger, FlingScreen screen)
{
    chugger->events = 0;
    bool thawed = false;
    if (freeze_tick(&chugger->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        chugger->events |= CHUGGER_EVENT_THAWED;
    }
    if (chugger->state == CHUGGER_DOWN) {
        chugger->active = fling_step(&chugger->body, &chugger->timer, screen);
        return;
    }
    chugger->timer += TICK_DT;
    switch (chugger->state) {
    case CHUGGER_IDLE:
        if (chugger->timer >= chugger->idle_for) {
            chugger->state = CHUGGER_WHISTLING;
            chugger->timer = 0.0f;
            chugger->events |= CHUGGER_EVENT_WHISTLE;
        }
        break;
    case CHUGGER_WHISTLING:
        if (chugger->timer >= CHUGGER_WHISTLE_TIME) {
            chugger->state = CHUGGER_CHARGING;
            chugger->timer = 0.0f;
            chugger->events |= CHUGGER_EVENT_CHARGE;
        }
        break;
    case CHUGGER_CHARGING:
        charge(chugger);
        break;
    case CHUGGER_STUNNED:
    case CHUGGER_DOWN:                          /* (flying: it never gets here) */
    default:
        if (chugger->timer >= CHUGGER_STUN_TIME) {
            chugger->state = CHUGGER_IDLE;
            chugger->timer = 0.0f;
        }
        break;
    }
}

void chuggers_update(ChuggerField *chuggers)
{
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        if (chuggers->items[i].active) {
            update_one(&chuggers->items[i], chuggers->screen);
        }
    }
}

int chuggers_strike(ChuggerField *chuggers, Rect area)
{
    int counted = 0;
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        Chugger *chugger = &chuggers->items[i];
        if (!chugger->active || chugger->state == CHUGGER_DOWN || chugger->state == CHUGGER_STUNNED || !rect_overlaps(chugger_rect(chugger), area)) {
            continue;
        }
        if (!rect_overlaps(chugger_roof_rect(chugger), area)) {
            chugger->events |= CHUGGER_EVENT_CLANK;
            continue;
        }
        chugger->hits_left--;
        chugger->timer = 0.0f;
        chugger->frozen = 0.0f;
        chugger->events |= CHUGGER_EVENT_HIT;
        chugger->state = chugger->hits_left > 0 ? CHUGGER_STUNNED : CHUGGER_DOWN;
        if (chugger->state == CHUGGER_DOWN) {                              /* beaten: the whole engine is thrown at once, the way it faced (fling.h) */
            chugger->body.vel = fling_launch(chugger->body.pos.x + chugger->body.size.x / 2.0f, chugger->facing, chuggers->screen);
        }
        counted++;
    }
    return counted;
}

int chuggers_freeze(ChuggerField *chuggers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        Chugger *chugger = &chuggers->items[i];
        if (chugger->active && chugger->state != CHUGGER_DOWN && rect_overlaps(chugger_rect(chugger), area) && freeze_start(&chugger->frozen)) {
            chugger->events |= CHUGGER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int chuggers_touching(const ChuggerField *chuggers, Rect body)
{
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        const Chugger *chugger = &chuggers->items[i];
        if (!chugger->active || chugger->frozen > 0.0f || chugger->state == CHUGGER_DOWN || chugger->state == CHUGGER_STUNNED) {
            continue;
        }
        const Rect harmful = chugger->state == CHUGGER_CHARGING ? chugger_rect(chugger) : catcher_rect(chugger);
        if (rect_overlaps(harmful, body)) {
            return i;
        }
    }
    return -1;
}

int chuggers_count(const ChuggerField *chuggers)
{
    int count = 0;
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        count += chuggers->items[i].active ? 1 : 0;
    }
    return count;
}

ChuggerPose chugger_pose(const Chugger *chugger)
{
    ChuggerPose pose = { chugger->travelled / WHEEL_RADIUS_PX, 0.0f, 0.0f, freeze_amount(chugger->frozen) };
    if (chugger->frozen > 0.0f) {
        return pose;
    }
    if (chugger->state == CHUGGER_WHISTLING) {
        pose.puff = clampf(chugger->timer / CHUGGER_WHISTLE_TIME * 2.0f, 0.0f, 1.0f);
    } else if (chugger->state == CHUGGER_CHARGING) {
        pose.shake = sinf(chugger->travelled * TAU_F / 5.0f);
    } else if (chugger->state == CHUGGER_STUNNED) {
        pose.shake = sinf(chugger->timer * 40.0f);
    }
    return pose;
}
