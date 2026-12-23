/*
 * cuckoo.[ch] - See cuckoo.h.
 */
#include "npc/cuckoo.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/freeze.h"
#include "world/clock_machines.h"

#define SILL_UP        10.0f    /* it sits this far up in its door (the picture's sill) */
#define CLACK_EVERY    0.32f
#define LAUNCH_OUT_PX  10.0f    /* thrown this far out on its spring before the dive */

void cuckoos_clear(CuckooField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

static Vec2 sill(const Cuckoo *cuckoo)
{
    return (Vec2){ cuckoo->door.x - CUCKOO_WIDTH / 2.0f, cuckoo->door.y - SILL_UP - CUCKOO_HEIGHT };
}

bool cuckoos_add(CuckooField *field, Vec2 door, Facing facing)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        Cuckoo *one = &field->items[i];
        if (one->clock) {
            continue;
        }
        memset(one, 0, sizeof *one);
        one->active = true;
        one->clock = true;
        one->body.size = (Vec2){ CUCKOO_WIDTH, CUCKOO_HEIGHT };
        one->door = door;
        one->body.pos = sill(one);
        one->facing = facing;
        return true;
    }
    return false;
}

Rect cuckoo_rect(const Cuckoo *cuckoo)
{
    return body_rect(&cuckoo->body);
}

float cuckoo_post_foot(const Cuckoo *cuckoo, const TileMap *map)
{
    const int col = (int)(cuckoo->door.x / (float)TILE_SIZE);
    for (int row = (int)(cuckoo->door.y / (float)TILE_SIZE); row < map->rows; row++) {
        if (tilemap_is_solid(map, col, row) || tilemap_get(map, col, row) == TILE_SHELF) {
            return (float)(row * TILE_SIZE);
        }
    }
    return (float)tilemap_pixel_height(map);
}

bool cuckoo_is_out(const Cuckoo *cuckoo)
{
    return cuckoo->active && cuckoo->state != CUCKOO_HOUSED && cuckoo->state != CUCKOO_CALLING && cuckoo->state != CUCKOO_FLUNG;
}

static void enter(Cuckoo *cuckoo, CuckooState state)
{
    cuckoo->state = state;
    cuckoo->timer = 0.0f;
}

static void watch(Cuckoo *cuckoo, Rect him)
{
    cuckoo->rest = maxf(cuckoo->rest - TICK_DT, 0.0f);
    cuckoo->timer += TICK_DT;
    const float across = (him.x + him.w / 2.0f) - cuckoo->door.x;
    const float below = (him.y + him.h) - cuckoo->door.y;
    if (cuckoo->rest <= 0.0f && fabsf(across) <= CUCKOO_SIGHT_PX && below >= -24.0f && below <= CUCKOO_DOOR_UP_PX + 24.0f) {
        cuckoo->facing = across < 0.0f ? -1 : 1;
        enter(cuckoo, CUCKOO_CALLING);
        cuckoo->events |= CUCKOO_EVENT_CHIME;
    }
}

static void call(Cuckoo *cuckoo, Rect him)
{
    cuckoo->timer += TICK_DT;
    if (cuckoo->timer >= CUCKOO_CALL_TIME) {
        const float x = him.x + him.w / 2.0f;
        cuckoo->facing = x < cuckoo->door.x ? -1 : 1;
        cuckoo->target = (Vec2){ clampf(x, cuckoo->door.x - CUCKOO_SIGHT_PX, cuckoo->door.x + CUCKOO_SIGHT_PX), him.y + him.h / 2.0f };
        cuckoo->from = sill(cuckoo);
        cuckoo->body.pos = cuckoo->from;
        cuckoo->next_clack = CLACK_EVERY;
        enter(cuckoo, CUCKOO_LAUNCHING);
        cuckoo->events |= CUCKOO_EVENT_LAUNCH;
    }
}

static void launch(Cuckoo *cuckoo)
{
    cuckoo->timer += TICK_DT;
    cuckoo->body.pos.x = cuckoo->from.x + (float)cuckoo->facing * LAUNCH_OUT_PX * minf(cuckoo->timer / CUCKOO_LAUNCH_TIME, 1.0f);
    if (cuckoo->timer >= CUCKOO_LAUNCH_TIME) {
        cuckoo->from = cuckoo->body.pos;
        enter(cuckoo, CUCKOO_DIVING);
    }
}

/* The arc: down to where he stood at the middle of it, and up again as far on the other side. */
static void dive(Cuckoo *cuckoo)
{
    cuckoo->timer += TICK_DT;
    const float u = minf(cuckoo->timer / CUCKOO_DIVE_TIME, 1.0f);
    const float low_x = cuckoo->target.x - CUCKOO_WIDTH / 2.0f;
    const float low_y = cuckoo->target.y - CUCKOO_HEIGHT / 2.0f;
    cuckoo->body.pos.x = cuckoo->from.x + (low_x - cuckoo->from.x) * 2.0f * u;
    cuckoo->body.pos.y = cuckoo->from.y + (low_y - cuckoo->from.y) * 4.0f * u * (1.0f - u);
    if (cuckoo->timer >= cuckoo->next_clack) {
        cuckoo->next_clack += CLACK_EVERY;
        cuckoo->events |= CUCKOO_EVENT_CLACK;
    }
    if (u >= 1.0f) {
        cuckoo->next_clack = CLACK_EVERY;
        enter(cuckoo, CUCKOO_RETURNING);
    }
}

static void come_home(Cuckoo *cuckoo)
{
    const Vec2 home = sill(cuckoo);
    const float dx = home.x - cuckoo->body.pos.x;
    const float dy = home.y - cuckoo->body.pos.y;
    const float far = sqrtf(dx * dx + dy * dy);
    const float step = CUCKOO_RETURN_SPEED * TICK_DT;
    cuckoo->timer += TICK_DT;
    cuckoo->facing = dx < -1.0f ? -1 : (dx > 1.0f ? 1 : cuckoo->facing);
    if (cuckoo->timer >= cuckoo->next_clack) {
        cuckoo->next_clack += CLACK_EVERY;
        cuckoo->events |= CUCKOO_EVENT_CLACK;
    }
    if (far <= step) {
        cuckoo->body.pos = home;
        enter(cuckoo, CUCKOO_PERCHED);
    } else {
        cuckoo->body.pos.x += dx / far * step;
        cuckoo->body.pos.y += dy / far * step;
    }
}

static void update_one(Cuckoo *cuckoo, FlingScreen screen, Rect him)
{
    cuckoo->events = 0;
    if (cuckoo->state == CUCKOO_FLUNG) {
        cuckoo->active = fling_step(&cuckoo->body, &cuckoo->timer, screen);
        return;
    }
    bool thawed = false;
    if (freeze_tick(&cuckoo->frozen, &thawed)) {
        return;
    }
    cuckoo->events |= thawed ? CUCKOO_EVENT_THAWED : 0;
    switch (cuckoo->state) {
    case CUCKOO_CALLING:
        call(cuckoo, him);
        break;
    case CUCKOO_LAUNCHING:
        launch(cuckoo);
        break;
    case CUCKOO_DIVING:
        dive(cuckoo);
        break;
    case CUCKOO_RETURNING:
        come_home(cuckoo);
        break;
    case CUCKOO_PERCHED:
        cuckoo->timer += TICK_DT;
        if (cuckoo->timer >= CUCKOO_PERCH_TIME) {
            cuckoo->rest = CUCKOO_REST_TIME;
            enter(cuckoo, CUCKOO_HOUSED);
            cuckoo->events |= CUCKOO_EVENT_SHUT;
        }
        break;
    case CUCKOO_HOUSED:
    case CUCKOO_FLUNG:
    default:
        watch(cuckoo, him);
        break;
    }
}

void cuckoos_update(CuckooField *field, Rect him)
{
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        if (field->items[i].active) {
            update_one(&field->items[i], field->screen, him);
        }
    }
}

static bool can_be_hit(const Cuckoo *cuckoo, Rect area)
{
    return cuckoo_is_out(cuckoo) && rect_overlaps(cuckoo_rect(cuckoo), area);
}

int cuckoos_strike(CuckooField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        Cuckoo *cuckoo = &field->items[i];
        if (!can_be_hit(cuckoo, area)) {
            continue;
        }
        cuckoo->frozen = 0.0f;
        cuckoo->facing = dir < 0 ? -1 : 1;
        cuckoo->body.vel = fling_launch(cuckoo->body.pos.x + cuckoo->body.size.x / 2.0f, cuckoo->facing, field->screen);
        enter(cuckoo, CUCKOO_FLUNG);
        cuckoo->events |= CUCKOO_EVENT_STRUCK;
        count++;
    }
    return count;
}

int cuckoos_freeze(CuckooField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        Cuckoo *cuckoo = &field->items[i];
        if (can_be_hit(cuckoo, area) && freeze_start(&cuckoo->frozen)) {
            cuckoo->events |= CUCKOO_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int cuckoos_touching(const CuckooField *field, Rect body)
{
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        const Cuckoo *cuckoo = &field->items[i];
        if (cuckoo_is_out(cuckoo) && cuckoo->frozen <= 0.0f && rect_overlaps(cuckoo_rect(cuckoo), body)) {
            return i;
        }
    }
    return -1;
}
