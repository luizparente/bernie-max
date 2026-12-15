/*
 * archer.[ch] - The Bone Archers of Blizzard Pass (see archer.h).
 */
#include "npc/archer.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"
#include "npc/skeleton_fall.h"

#define ARCHER_STREAM 0xA2C4E125u
#define MUZZLE_AHEAD  9.0f
#define MUZZLE_UP     19.0f
#define ARROW_HIT_PX  4.0f      /* the head's box */

void archers_clear(ArcherField *archers)
{
    memset(archers, 0, sizeof *archers);
}

bool archers_add(ArcherField *archers, Vec2 feet, Facing facing, uint32_t seed)
{
    for (int i = 0; i < MAX_ARCHERS; i++) {
        Archer *archer = &archers->items[i];
        if (archer->active) {
            continue;
        }
        memset(archer, 0, sizeof *archer);
        Rng rng;
        rng_seed(&rng, rng_hash(seed ^ ARCHER_STREAM));
        archer->active = true;
        archer->state = ARCHER_WATCHING;
        archer->feet = feet;
        archer->facing = (int)facing;
        archer->gap = ARCHER_GAP * (float)(100 + rng_range(&rng, -ARCHER_GAP_SPREAD_PERCENT, ARCHER_GAP_SPREAD_PERCENT)) / 100.0f;
        archer->countdown = ARCHER_FIRST_DELAY;
        archer->recoil = ARCHER_RECOIL_TIME;
        return true;
    }
    return false;
}

Rect archer_rect(const Archer *archer)
{
    return (Rect){ archer->feet.x - ARCHER_WIDTH / 2.0f, archer->feet.y - ARCHER_HEIGHT, ARCHER_WIDTH, ARCHER_HEIGHT };
}

int archers_place(ArcherField *archers, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    archers_clear(archers);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ ARCHER_STREAM));
    int placed = 0;
    int col = first_col;
    while (col <= last_col && placed < MAX_ARCHERS) {
        int row;
        if (!bone_perch_spot(map, col, &row)) {
            col++;
            continue;
        }
        const Facing facing = rng_percent(&rng, 80) ? FACING_LEFT : FACING_RIGHT;
        const Vec2 feet = { ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (archers_add(archers, feet, facing, rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += enemy_ramp_gap(rng_range(&rng, ARCHER_GAP_MIN_COLS, ARCHER_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static bool in_range(const Archer *archer, Vec2 target_feet)
{
    const float dx = target_feet.x - archer->feet.x;
    const float dy = target_feet.y - archer->feet.y;
    return fabsf(dx) <= ARCHER_RANGE_PX && dy >= -ARCHER_RANGE_UP_PX && dy <= ARCHER_RANGE_DOWN_PX;
}

static void loose(ArcherField *archers, const Archer *archer, Vec2 target_feet)
{
    for (int i = 0; i < MAX_ARROWS; i++) {
        Arrow *arrow = &archers->arrows[i];
        if (arrow->active) {
            continue;
        }
        const Vec2 muzzle = { archer->feet.x + (float)archer->facing * MUZZLE_AHEAD, archer->feet.y - MUZZLE_UP };
        const float dx = target_feet.x - muzzle.x;
        const float dy = target_feet.y - 9.0f - muzzle.y;
        const float flight = clampf(fabsf(dx) / ARROW_SPEED, 0.25f, 1.4f);
        memset(arrow, 0, sizeof *arrow);
        arrow->active = true;
        arrow->pos = muzzle;
        arrow->vel = (Vec2){ dx / flight, (dy - 0.5f * ARROW_GRAVITY * flight * flight) / flight };     /* aimed true for a still day: the wind is what bends it */
        return;
    }
}

static void update_archer(ArcherField *archers, Archer *archer, Vec2 target_feet)
{
    archer->events = 0;
    bool thawed = false;
    if (freeze_tick(&archer->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        archer->events |= ARCHER_EVENT_THAWED;
    }
    if (archer->state == ARCHER_COLLAPSED) {
        archer->timer += TICK_DT;
        if (skeleton_fall_assembling_begins(archer->timer)) {
            archer->events |= ARCHER_EVENT_REASSEMBLE;                                  /* it begins to put itself together */
        }
        if (skeleton_fall_done(archer->timer)) {
            archer->state = ARCHER_WATCHING;
            archer->facing = target_feet.x < archer->feet.x ? -1 : 1;
            archer->countdown = archer->gap;
            archer->timer = 0.0f;
        }
        return;
    }
    archer->recoil = minf(archer->recoil + TICK_DT, ARCHER_RECOIL_TIME);
    if (archer->state == ARCHER_DRAWING) {
        archer->timer += TICK_DT;
        archer->facing = target_feet.x < archer->feet.x ? -1 : 1;
        if (archer->timer >= ARCHER_DRAW_TIME) {
            loose(archers, archer, target_feet);
            archer->state = ARCHER_WATCHING;
            archer->countdown = archer->gap;
            archer->recoil = 0.0f;
            archer->events |= ARCHER_EVENT_FIRE;
        }
        return;
    }
    if (!in_range(archer, target_feet)) {
        archer->countdown = ARCHER_FIRST_DELAY;
        return;
    }
    archer->facing = target_feet.x < archer->feet.x ? -1 : 1;
    archer->countdown -= TICK_DT;
    if (archer->countdown <= 0.0f) {
        archer->state = ARCHER_DRAWING;
        archer->timer = 0.0f;
        archer->events |= ARCHER_EVENT_DRAW;
    }
}

static void add_stuck(ArcherField *archers, Vec2 at, float angle)
{
    int oldest = 0;
    for (int i = 0; i < MAX_STUCK_ARROWS; i++) {
        const StuckArrow *stuck = &archers->stuck[i];
        if (!stuck->active) {
            oldest = i;
            break;
        }
        if (stuck->life < archers->stuck[oldest].life) {
            oldest = i;
        }
    }
    archers->stuck[oldest] = (StuckArrow){ true, at, angle, ARROW_STICK_TIME };
}

/* Flies one arrow a tick: true when it struck `body`. */
static bool fly_arrow(ArcherField *archers, Arrow *arrow, const TileMap *map, Rect body, const Wind *wind)
{
    arrow->events = 0;
    arrow->age += TICK_DT;
    const float push = wind != NULL ? wind_push_at(wind, arrow->pos.x) : 0.0f;
    arrow->vel.x += push * ARROW_WIND_PULL * TICK_DT;
    arrow->vel.y += ARROW_GRAVITY * TICK_DT;
    arrow->pos.x += arrow->vel.x * TICK_DT;
    arrow->pos.y += arrow->vel.y * TICK_DT;
    const Rect head = { arrow->pos.x - ARROW_HIT_PX / 2.0f, arrow->pos.y - ARROW_HIT_PX / 2.0f, ARROW_HIT_PX, ARROW_HIT_PX };
    if (rect_overlaps(head, body)) {
        arrow->events |= ARROW_EVENT_HIT;
        arrow->active = false;
        return true;
    }
    if (tilemap_rect_is_blocked(map, head)) {
        arrow->events |= ARROW_EVENT_STUCK;
        add_stuck(archers, arrow->pos, atan2f(arrow->vel.y, arrow->vel.x));
        arrow->active = false;
    } else if (arrow->age >= ARROW_MAX_AGE || arrow->pos.y > tilemap_pixel_height(map)) {
        arrow->active = false;
    }
    return false;
}

int archers_update(ArcherField *archers, const TileMap *map, Vec2 target_feet, Rect body, const Wind *wind)
{
    for (int i = 0; i < MAX_ARROWS; i++) {
        archers->arrows[i].events = 0;                                  /* an event lasts the tick it happened in (a stuck arrow's used to stay set for good) */
    }
    for (int i = 0; i < MAX_ARCHERS; i++) {
        if (archers->items[i].active) {
            update_archer(archers, &archers->items[i], target_feet);
        }
    }
    int hits = 0;
    for (int i = 0; i < MAX_ARROWS; i++) {
        if (archers->arrows[i].active && fly_arrow(archers, &archers->arrows[i], map, body, wind)) {
            hits++;
        }
    }
    for (int i = 0; i < MAX_STUCK_ARROWS; i++) {
        StuckArrow *stuck = &archers->stuck[i];
        if (stuck->active) {
            stuck->life -= TICK_DT;
            stuck->active = stuck->life > 0.0f;
        }
    }
    return hits;
}

static bool can_be_hit(const Archer *archer, Rect area)
{
    return archer->active && archer->state != ARCHER_COLLAPSED && rect_overlaps(archer_rect(archer), area);
}

int archers_strike(ArcherField *archers, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_ARCHERS; i++) {
        Archer *archer = &archers->items[i];
        if (!can_be_hit(archer, area)) {
            continue;
        }
        archer->state = ARCHER_COLLAPSED;
        archer->timer = 0.0f;
        archer->frozen = 0.0f;
        archer->facing = dir < 0 ? -1 : 1;
        archer->events |= ARCHER_EVENT_STRUCK;
        count++;
    }
    return count;
}

int archers_freeze(ArcherField *archers, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_ARCHERS; i++) {
        Archer *archer = &archers->items[i];
        if (can_be_hit(archer, area) && freeze_start(&archer->frozen)) {
            archer->events |= ARCHER_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int archers_touching(const ArcherField *archers, Rect body)
{
    for (int i = 0; i < MAX_ARCHERS; i++) {
        const Archer *archer = &archers->items[i];
        if (can_be_hit(archer, body) && archer->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

int archers_count(const ArcherField *archers)
{
    int count = 0;
    for (int i = 0; i < MAX_ARCHERS; i++) {
        count += archers->items[i].active ? 1 : 0;
    }
    return count;
}

int archers_arrows_flying(const ArcherField *archers)
{
    int count = 0;
    for (int i = 0; i < MAX_ARROWS; i++) {
        count += archers->arrows[i].active ? 1 : 0;
    }
    return count;
}

int archers_arrows_stuck(const ArcherField *archers)
{
    int count = 0;
    for (int i = 0; i < MAX_STUCK_ARROWS; i++) {
        count += archers->stuck[i].active ? 1 : 0;
    }
    return count;
}

ArcherPose archer_pose(const Archer *archer)
{
    ArcherPose pose = { archer->facing, 0.0f, 0.0f, 1.0f - clampf(archer->recoil / ARCHER_RECOIL_TIME, 0.0f, 1.0f), freeze_amount(archer->frozen), 0.0f };
    if (archer->state == ARCHER_COLLAPSED) {
        pose.fall = archer->timer + TICK_DT;
        pose.kick = 0.0f;
    }
    if (archer->state == ARCHER_DRAWING) {
        pose.draw = clampf(archer->timer / (ARCHER_DRAW_TIME * 0.8f), 0.0f, 1.0f);
        pose.glow = clampf(archer->timer / ARCHER_DRAW_TIME, 0.0f, 1.0f);
    }
    return pose;
}

int archers_block_arrows(ArcherField *archers, float x, float y, float radius)
{
    int blocked = 0;
    for (int i = 0; i < MAX_ARROWS; i++) {
        Arrow *arrow = &archers->arrows[i];
        const float dx = arrow->pos.x - x;
        const float dy = arrow->pos.y - y;
        if (arrow->active && dx * dx + dy * dy <= radius * radius) {
            arrow->active = false;
            arrow->events |= ARROW_EVENT_BLOCKED;
            blocked++;
        }
    }
    return blocked;
}
