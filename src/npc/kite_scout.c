/*
 * kite_scout.c - The Kite Scouts of the Snow Fort (see kite_scout.h).
 */
#include "npc/kite_scout.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/bone_ground.h"
#include "npc/enemy_ramp.h"
#include "npc/freeze.h"

#define KITE_STREAM   0x4B17E5C0u
#define BOMB_GRAVITY  420.0f
#define TAU_F         6.2831853f

void kite_scouts_clear(KiteScoutField *field)
{
    memset(field, 0, sizeof *field);
}

static float roll_gap(KiteScout *scout)
{
    scout->rng = rng_hash(scout->rng + 0x9E3779B9u);
    return KITE_DROP_GAP_MIN + (KITE_DROP_GAP_MAX - KITE_DROP_GAP_MIN) * (float)(scout->rng % 1000u) / 999.0f;
}

bool kite_scouts_add(KiteScoutField *field, float feet_x, float floor_y, uint32_t seed)
{
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        KiteScout *scout = &field->items[i];
        if (scout->active) {
            continue;
        }
        memset(scout, 0, sizeof *scout);
        scout->active = true;
        scout->state = KITE_GLIDING;
        scout->rng = rng_hash(seed ^ KITE_STREAM);
        scout->variant = (int)(scout->rng % (uint32_t)KITE_VARIANTS);
        scout->facing = (scout->rng >> 8) % 2u == 0u ? -1 : 1;
        scout->body.size = (Vec2){ KITE_WIDTH, KITE_HEIGHT };
        scout->home_x = feet_x;
        scout->home_y = floor_y - KITE_ALTITUDE_PX - KITE_HEIGHT;
        scout->phase = (float)((scout->rng >> 12) % 628u) / 100.0f;
        scout->drop_in = roll_gap(scout) * 0.5f;
        scout->body.pos = (Vec2){ feet_x - KITE_WIDTH / 2.0f + sinf(scout->phase) * KITE_SWEEP_PX, scout->home_y };
        return true;
    }
    return false;
}

Rect kite_scout_rect(const KiteScout *scout)
{
    return body_rect(&scout->body);
}

int kite_scouts_place(KiteScoutField *field, const TileMap *map, uint32_t seed, int first_col, int last_col, int gap_percent)
{
    kite_scouts_clear(field);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ KITE_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, KITE_GAP_MIN_COLS / 2);
    while (col <= last_col && placed < MAX_KITE_SCOUTS) {
        int row;
        if (bone_walk_spot(map, col, KITE_AIR_ROWS, &row)) {
            if (kite_scouts_add(field, ((float)col + 0.5f) * (float)TILE_SIZE, (float)(row * TILE_SIZE), rng_hash(seed + (uint32_t)col))) {
                placed++;
            }
            col += enemy_ramp_gap(rng_range(&rng, KITE_GAP_MIN_COLS, KITE_GAP_MAX_COLS) * gap_percent / 100, col, first_col, last_col);
        } else {
            col++;
        }
    }
    return placed;
}

/* ---- Behaviour ---------------------------------------------------------- */

static float centre_x(const KiteScout *scout)
{
    return scout->body.pos.x + scout->body.size.x / 2.0f;
}

static void drop_bomb(KiteScoutField *field, const KiteScout *scout)
{
    for (int i = 0; i < MAX_KITE_BOMBS; i++) {
        KiteBomb *bomb = &field->bombs[i];
        if (!bomb->active) {
            memset(bomb, 0, sizeof *bomb);
            bomb->active = true;
            bomb->pos = (Vec2){ centre_x(scout) - KITE_BOMB_SIZE / 2.0f, scout->body.pos.y + scout->body.size.y - 4.0f };
            return;
        }
    }
}

static void glide(KiteScout *scout, Rect him)
{
    const float before = scout->phase;
    scout->phase += KITE_SPEED / KITE_SWEEP_PX * TICK_DT;
    if (floorf(scout->phase / (TAU_F / 2.0f)) != floorf(before / (TAU_F / 2.0f))) {
        scout->events |= KITE_EVENT_FLAP;                       /* the end of a sweep: the cloth snaps as it comes round */
    }
    const float run = cosf(scout->phase);
    scout->facing = run >= 0.0f ? 1 : -1;
    scout->body.pos.x = scout->home_x - KITE_WIDTH / 2.0f + sinf(scout->phase) * KITE_SWEEP_PX;
    scout->body.pos.y = scout->home_y + sinf(scout->phase * 2.3f) * KITE_BOB_PX;
    scout->drop_in -= TICK_DT;
    const float across = fabsf((him.x + him.w / 2.0f) - centre_x(scout));
    if (scout->drop_in <= 0.0f && across <= KITE_DROP_REACH_PX && him.y > scout->body.pos.y + scout->body.size.y) {
        scout->state = KITE_ROCKING;                            /* it stops and rocks: the telegraph */
        scout->timer = 0.0f;
        scout->events |= KITE_EVENT_ROCK;
    }
}

static void rock(KiteScoutField *field, KiteScout *scout)
{
    scout->timer += TICK_DT;
    scout->body.pos.y = scout->home_y + sinf(scout->phase * 2.3f) * KITE_BOB_PX * 0.4f;
    if (scout->timer >= KITE_ROCK_TIME) {
        drop_bomb(field, scout);
        scout->events |= KITE_EVENT_DROP;
        scout->state = KITE_GLIDING;
        scout->drop_in = roll_gap(scout);
    }
}

static void update_one(KiteScoutField *field, KiteScout *scout, Rect him)
{
    scout->events = 0;
    bool thawed = false;
    if (scout->state != KITE_FLUNG && freeze_tick(&scout->frozen, &thawed)) {
        return;                                                 /* in the ice: it hangs */
    }
    if (thawed) {
        scout->events |= KITE_EVENT_THAWED;
    }
    switch (scout->state) {
    case KITE_GLIDING:
        glide(scout, him);
        break;
    case KITE_ROCKING:
        rock(field, scout);
        break;
    case KITE_FLUNG:
    default:
        scout->active = fling_step(&scout->body, &scout->timer, field->screen);
        break;
    }
}

static void update_bomb(KiteBomb *bomb, const TileMap *map)
{
    bomb->events = 0;
    bomb->timer += TICK_DT;
    if (bomb->burst) {
        bomb->active = bomb->timer < KITE_BOMB_PUFF_TIME;
        return;
    }
    bomb->vel.y += BOMB_GRAVITY * TICK_DT;
    bomb->pos.y += bomb->vel.y * TICK_DT;
    if (tilemap_rect_is_blocked(map, (Rect){ bomb->pos.x, bomb->pos.y, KITE_BOMB_SIZE, KITE_BOMB_SIZE }) || bomb->pos.y > (float)(map->rows * TILE_SIZE)) {
        bomb->burst = true;
        bomb->timer = 0.0f;
        bomb->events |= KITE_BOMB_EVENT_BURST;
    }
}

void kite_scouts_update(KiteScoutField *field, const TileMap *map, Rect him)
{
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        if (field->items[i].active) {
            update_one(field, &field->items[i], him);
        }
    }
    for (int i = 0; i < MAX_KITE_BOMBS; i++) {
        if (field->bombs[i].active) {
            update_bomb(&field->bombs[i], map);
        }
    }
}

static bool can_be_hit(const KiteScout *scout, Rect area)
{
    return scout->active && scout->state != KITE_FLUNG && rect_overlaps(kite_scout_rect(scout), area);
}

int kite_scouts_strike(KiteScoutField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        KiteScout *scout = &field->items[i];
        if (!can_be_hit(scout, area)) {
            continue;
        }
        scout->state = KITE_FLUNG;
        scout->timer = 0.0f;
        scout->frozen = 0.0f;
        scout->facing = dir < 0 ? -1 : 1;
        scout->body.vel = fling_launch(centre_x(scout), scout->facing, field->screen);
        scout->events |= KITE_EVENT_STRUCK;
        count++;
    }
    return count;
}

int kite_scouts_freeze(KiteScoutField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        KiteScout *scout = &field->items[i];
        if (can_be_hit(scout, area) && freeze_start(&scout->frozen)) {
            scout->events |= KITE_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int kite_scouts_touching(const KiteScoutField *field, Rect body)
{
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        const KiteScout *scout = &field->items[i];
        if (can_be_hit(scout, body) && scout->frozen <= 0.0f) {
            return i;
        }
    }
    return -1;
}

Rect kite_bomb_rect(const KiteBomb *bomb)
{
    return (Rect){ bomb->pos.x, bomb->pos.y, KITE_BOMB_SIZE, KITE_BOMB_SIZE };
}

int kite_bombs_touching(KiteScoutField *field, Rect body)
{
    for (int i = 0; i < MAX_KITE_BOMBS; i++) {
        KiteBomb *bomb = &field->bombs[i];
        if (bomb->active && !bomb->burst && rect_overlaps(kite_bomb_rect(bomb), body)) {
            bomb->burst = true;
            bomb->timer = 0.0f;
            bomb->events |= KITE_BOMB_EVENT_BURST;
            return i;
        }
    }
    return -1;
}

int kite_scouts_count(const KiteScoutField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_KITE_SCOUTS; i++) {
        count += field->items[i].active ? 1 : 0;
    }
    return count;
}

KitePose kite_pose(const KiteScout *scout)
{
    KitePose pose = { scout->phase * 3.0f, 0.0f, 0.0f, freeze_amount(scout->frozen) };
    if (scout->frozen > 0.0f) {
        return pose;
    }
    if (scout->state == KITE_ROCKING) {
        const float u = clampf(scout->timer / KITE_ROCK_TIME, 0.0f, 1.0f);
        pose.rock = sinf(u * TAU_F * 1.5f) * (1.0f - 0.35f * u);       /* it tips this way and that, three half rocks */
        pose.pouch = u;
    }
    return pose;
}
