/*
 * catapult.[ch] - The Snow Fort's catapult terraces (see catapult.h).
 */
#include "world/catapult.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "npc/freeze.h"
#include "core/mathutil.h"
#include "npc/bone_ground.h"

#define CATAPULT_STREAM 0xCA7A9017u
#define ARC_PX          90.0f           /* how high the ball's arc rises over the straight line to its target */
#define AIR_ROWS        (CATAPULT_TERRACE_ROWS + 4)
#define ARM_TIP_UP      16.0f           /* the throwing arm's tip stands this far over the terrace when wound back */
#define ARM_TIP_OUT     12.0f           /* ...and this far before the machine's middle */

void catapults_clear(CatapultField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

bool catapults_add(CatapultField *field, float x, float feet, uint32_t seed)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        Catapult *catapult = &field->items[i];
        if (!catapult->active) {
            *catapult = (Catapult){ .active = true, .state = CATAPULT_IDLE, .x = x, .feet = feet };
            rng_seed(&catapult->rng, rng_hash(seed));
            catapult->timer = rng_float(&catapult->rng, 0.0f, CATAPULT_GAP_MIN_S);
            return true;
        }
    }
    return false;
}

int catapults_place(CatapultField *field, TileMap *map, uint32_t seed, int first_col, int last_col)
{
    catapults_clear(field);
    if (field == NULL) {
        return 0;
    }
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ CATAPULT_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, CATAPULT_GAP_COLS / 2);
    while (col + CATAPULT_TERRACE_COLS < last_col && placed < MAX_CATAPULTS) {
        int row = 0;
        bool flat = true;
        for (int dc = -2; dc < CATAPULT_TERRACE_COLS + 2 && flat; dc++) {
            int r;
            flat = bone_walk_spot(map, col + dc, AIR_ROWS, &r) && (dc == -2 || r == row);
            row = dc == -2 ? r : row;
        }
        if (!flat) {
            col++;
            continue;
        }
        for (int dc = 0; dc < CATAPULT_TERRACE_COLS; dc++) {
            for (int dr = 1; dr <= CATAPULT_TERRACE_ROWS; dr++) {
                tilemap_set(map, col + dc, row - dr, TILE_BRICK);
            }
        }
        const float x = ((float)col + (float)CATAPULT_TERRACE_COLS / 2.0f) * (float)TILE_SIZE;
        if (catapults_add(field, x, (float)((row - CATAPULT_TERRACE_ROWS) * TILE_SIZE), rng_hash(seed + (uint32_t)col))) {
            placed++;
        }
        col += rng_range(&rng, CATAPULT_GAP_COLS * 3 / 4, CATAPULT_GAP_COLS * 5 / 4);
    }
    return placed;
}

Rect catapult_rect(const Catapult *catapult)
{
    return (Rect){ catapult->x - (float)CATAPULT_WIDTH / 2.0f, catapult->feet - (float)CATAPULT_HEIGHT, (float)CATAPULT_WIDTH, (float)CATAPULT_HEIGHT };
}

Rect catapult_ball_rect(const Catapult *catapult)
{
    const float s = (float)CATAPULT_BALL_SIZE;
    return (Rect){ catapult->ball.x - s / 2.0f, catapult->ball.y - s / 2.0f, s, s };
}

float catapult_arm(const Catapult *catapult)
{
    if (catapult->state == CATAPULT_CREAKING) {
        return clampf(catapult->timer / CATAPULT_CREAK_TIME, 0.0f, 1.0f);
    }
    if (catapult->state == CATAPULT_FLINGING) {
        return clampf(1.0f - catapult->timer / 0.25f, 0.0f, 1.0f);
    }
    return 0.0f;
}

/* The first floor at or under `y` in the column of `x`. */
static float floor_below(const TileMap *map, float x, float y)
{
    const int col = (int)floorf(x / (float)TILE_SIZE);
    for (int row = (int)floorf(y / (float)TILE_SIZE); row < map->rows; row++) {
        if (tilemap_is_support(map, col, row)) {
            return (float)(row * TILE_SIZE);
        }
    }
    return y;
}

static void aim(Catapult *catapult, const TileMap *map, Rect body)
{
    catapult->target_x = body.x + body.w / 2.0f;
    catapult->target_y = floor_below(map, catapult->target_x, body.y + body.h - 4.0f);
}

static Vec2 arm_tip(const Catapult *catapult)
{
    return (Vec2){ catapult->x - ARM_TIP_OUT, catapult->feet - ARM_TIP_UP };
}

static void fly(Catapult *catapult)
{
    const Vec2 from = arm_tip(catapult);
    const float u = clampf(catapult->timer / CATAPULT_FLIGHT_TIME, 0.0f, 1.0f);
    catapult->ball.x = from.x + (catapult->target_x - from.x) * u;
    catapult->ball.y = from.y + (catapult->target_y - (float)CATAPULT_BALL_SIZE / 2.0f - from.y) * u - 4.0f * ARC_PX * u * (1.0f - u);
}

void catapult_ball_burst(Catapult *catapult, bool harmless)
{
    if (catapult == NULL || !catapult->ball_flying) {
        return;
    }
    catapult->ball_flying = false;
    catapult->burst = CATAPULT_BURST_TIME;
    catapult->burst_harmless = harmless;
    catapult->target_x = catapult->ball.x;                              /* the splash is where the ball is */
    catapult->target_y = catapult->ball.y + (float)CATAPULT_BALL_SIZE / 2.0f;
    catapult->events |= CATAPULT_EVENT_LAND;
}

/* Does the ball's box touch a solid tile? */
static bool ball_in_solid(const TileMap *map, const Catapult *catapult)
{
    const Rect box = catapult_ball_rect(catapult);
    for (int i = 0; i < 9; i++) {                                       /* the corners, the edges' middles and the middle */
        const float x = box.x + box.w * (float)(i % 3) / 2.0f - (i % 3 == 2 ? 0.01f : 0.0f);
        const float y = box.y + box.h * (float)(i / 3) / 2.0f - (i / 3 == 2 ? 0.01f : 0.0f);
        if (tilemap_is_solid(map, (int)floorf(x / (float)TILE_SIZE), (int)floorf(y / (float)TILE_SIZE))) {
            return true;
        }
    }
    return false;
}

void catapults_update(CatapultField *field, const TileMap *map, Rect body)
{
    if (field == NULL) {
        return;
    }
    const float bx = body.x + body.w / 2.0f;
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        Catapult *c = &field->items[i];
        c->events = 0;
        if (freeze_tick(&c->frozen, NULL)) {
            continue;
        }
        if (!c->active) {
            continue;
        }
        c->burst = fmaxf(c->burst - TICK_DT, 0.0f);
        c->timer += TICK_DT;
        if (c->state == CATAPULT_IDLE) {
            const float before = c->x - bx;                     /* how far before the machine he is (he comes from the left) */
            if (before >= (float)CATAPULT_MIN_RANGE_PX && before <= (float)CATAPULT_RANGE_PX && c->timer >= CATAPULT_GAP_MIN_S) {
                c->state = CATAPULT_CREAKING;
                c->timer = 0.0f;
                c->events |= CATAPULT_EVENT_CREAK;
                aim(c, map, body);
            }
        } else if (c->state == CATAPULT_CREAKING) {
            aim(c, map, body);                                  /* the marker follows him until it lets go */
            if (c->timer >= CATAPULT_CREAK_TIME) {
                c->state = CATAPULT_FLINGING;
                c->timer = 0.0f;
                c->ball_flying = true;
                c->events |= CATAPULT_EVENT_LAUNCH;
                fly(c);
            }
        } else if (c->state == CATAPULT_FLINGING) {
            if (c->ball_flying) {
                fly(c);
                if (c->timer >= CATAPULT_FLIGHT_TIME || (c->timer >= CATAPULT_BALL_FREE_TIME && ball_in_solid(map, c))) {
                    catapult_ball_burst(c, false);                      /* on the floor it was aimed at, or on any wall or ceiling in its way */
                }
            } else if (c->burst <= 0.0f) {
                c->state = CATAPULT_IDLE;
                c->timer = CATAPULT_GAP_MIN_S - rng_float(&c->rng, CATAPULT_GAP_MIN_S, CATAPULT_GAP_MAX_S);   /* waits the rolled gap before the next */
            }
        }
    }
}

int catapults_strike(CatapultField *field, Rect box)
{
    int broken = 0;
    if (field == NULL) {
        return 0;
    }
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        Catapult *c = &field->items[i];
        if (c->active && c->state != CATAPULT_BROKEN && rect_overlaps(box, catapult_rect(c))) {
            c->state = CATAPULT_BROKEN;
            c->ball_flying = false;
            c->events |= CATAPULT_EVENT_BREAK;
            broken++;
        }
    }
    return broken;
}

int catapults_touching(const CatapultField *field, Rect body)
{
    for (int i = 0; field != NULL && i < MAX_CATAPULTS; i++) {
        const Catapult *c = &field->items[i];
        if (!c->active || c->frozen > 0.0f) {
            continue;
        }
        if (c->ball_flying && rect_overlaps(body, catapult_ball_rect(c))) {
            return i;
        }
        if (c->burst > 0.0f && !c->burst_harmless) {
            const Rect area = { c->target_x - (float)CATAPULT_BURST_RADIUS_PX, c->target_y - (float)CATAPULT_BURST_RADIUS_PX, 2.0f * (float)CATAPULT_BURST_RADIUS_PX, (float)CATAPULT_BURST_RADIUS_PX + 4.0f };
            if (rect_overlaps(body, area)) {
                return i;
            }
        }
    }
    return -1;
}

int catapults_count(const CatapultField *field)
{
    int n = 0;
    for (int i = 0; field != NULL && i < MAX_CATAPULTS; i++) {
        n += field->items[i].active ? 1 : 0;
    }
    return n;
}
