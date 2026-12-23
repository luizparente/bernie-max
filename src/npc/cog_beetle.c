/*
 * cog_beetle.[ch] - See cog_beetle.h.
 */
#include "npc/cog_beetle.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/freeze.h"

#define BEETLE_ACCEL 300.0f

void cog_beetles_clear(CogBeetleField *field)
{
    if (field != NULL) {
        memset(field, 0, sizeof *field);
    }
}

bool cog_beetles_add(CogBeetleField *field, Vec2 feet, Facing facing, int variant)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        CogBeetle *one = &field->items[i];
        if (one->active) {
            continue;
        }
        memset(one, 0, sizeof *one);
        one->active = true;
        one->body.size = (Vec2){ COG_BEETLE_WIDTH, COG_BEETLE_HEIGHT };
        one->body.pos = (Vec2){ feet.x - COG_BEETLE_WIDTH / 2.0f, feet.y - COG_BEETLE_HEIGHT };
        one->facing = facing;
        one->variant = variant < 0 ? 0 : variant % COG_BEETLE_VARIANTS;
        one->next_tick = COG_BEETLE_STEP_PX;
        return true;
    }
    return false;
}

static bool deck_of(const ClockMachineField *machines, int machine, Rect *deck)
{
    Rect footholds[CLOCK_HAND_STEPS];
    if (machines == NULL || machine < 0 || machine >= MAX_CLOCK_MACHINES || !machines->items[machine].active || clock_machine_footholds(&machines->items[machine], footholds) == 0) {
        return false;
    }
    *deck = footholds[0];
    return true;
}

static void sit_on(CogBeetle *beetle, Rect deck)
{
    beetle->along = clampf(beetle->along, COG_BEETLE_WIDTH / 2.0f, deck.w - COG_BEETLE_WIDTH / 2.0f);
    beetle->body.pos = (Vec2){ deck.x + beetle->along - COG_BEETLE_WIDTH / 2.0f, deck.y - COG_BEETLE_HEIGHT };
}

bool cog_beetles_add_on(CogBeetleField *field, const ClockMachineField *machines, int machine, int variant)
{
    Rect deck;
    if (field == NULL || !deck_of(machines, machine, &deck) || !cog_beetles_add(field, (Vec2){ deck.x + deck.w / 2.0f, deck.y }, FACING_LEFT, variant)) {
        return false;
    }
    for (int i = MAX_COG_BEETLES - 1; i >= 0; i--) {
        CogBeetle *one = &field->items[i];
        if (one->active) {
            one->carried = true;
            one->machine = machine;
            one->along = deck.w / 2.0f;
            one->state = BEETLE_RIDING;
            sit_on(one, deck);
            break;
        }
    }
    return true;
}

static float centre_x(const CogBeetle *beetle)
{
    return beetle->body.pos.x + beetle->body.size.x / 2.0f;
}

static float feet_y(const CogBeetle *beetle)
{
    return beetle->body.pos.y + beetle->body.size.y;
}

static CogBeetleState walking(const CogBeetle *beetle)
{
    return beetle->carried ? BEETLE_RIDING : BEETLE_CRAWLING;
}

static void enter(CogBeetle *beetle, CogBeetleState state)
{
    beetle->state = state;
    beetle->timer = 0.0f;
}

static void fall(CogBeetle *beetle, const TileMap *map, float target)
{
    Body *body = &beetle->body;
    body->vel.x = approachf(body->vel.x, target, BEETLE_ACCEL * TICK_DT);
    body->vel.y = minf(body->vel.y + GRAVITY * TICK_DT, PLAYER_MAX_FALL_SPEED);
    const Contacts contacts = physics_move(map, body, TICK_DT);
    if ((contacts.left && beetle->facing < 0) || (contacts.right && beetle->facing > 0)) {
        beetle->facing = -beetle->facing;
    }
}

static bool sees(const CogBeetle *beetle, Rect him)
{
    const float ahead = ((him.x + him.w / 2.0f) - centre_x(beetle)) * (float)beetle->facing;
    return beetle->rest <= 0.0f && ahead >= 0.0f && ahead <= COG_BEETLE_SIGHT_PX && fabsf((him.y + him.h) - feet_y(beetle)) <= 10.0f;
}

static void walk(CogBeetle *beetle, const TileMap *map, const Rect *deck, Rect him)
{
    if (sees(beetle, him)) {
        enter(beetle, BEETLE_REARING);
        beetle->events |= BEETLE_EVENT_REAR;
        return;
    }
    if (deck != NULL) {                                     /* on a platform: to one end of it and back */
        beetle->along += (float)beetle->facing * COG_BEETLE_SPEED * TICK_DT;
        if ((beetle->facing > 0 && beetle->along >= deck->w - COG_BEETLE_WIDTH / 2.0f) || (beetle->facing < 0 && beetle->along <= COG_BEETLE_WIDTH / 2.0f)) {
            beetle->facing = -beetle->facing;
        }
        sit_on(beetle, *deck);
        beetle->walk_distance += COG_BEETLE_SPEED * TICK_DT;
    } else {
        const float x = beetle->facing > 0 ? beetle->body.pos.x + beetle->body.size.x : beetle->body.pos.x - 2.0f;
        if (!tilemap_rect_is_blocked(map, (Rect){ x, feet_y(beetle) + 1.0f, 2.0f, 2.0f })) {
            beetle->facing = -beetle->facing;               /* it turns at a ledge */
        }
        fall(beetle, map, (float)beetle->facing * COG_BEETLE_SPEED);
        beetle->walk_distance += fabsf(beetle->body.vel.x) * TICK_DT;
    }
    if (beetle->walk_distance >= beetle->next_tick) {
        beetle->next_tick += COG_BEETLE_STEP_PX;
        beetle->events |= BEETLE_EVENT_TICK;
    }
    beetle->walked += TICK_DT;
    beetle->timer += TICK_DT;
    if (beetle->walked >= COG_BEETLE_WALK_SECONDS) {
        beetle->walked = 0.0f;
        enter(beetle, BEETLE_IDLING);
    }
}

static void stand(CogBeetle *beetle, const TileMap *map, const Rect *deck)
{
    if (deck != NULL) {
        sit_on(beetle, *deck);
    } else {
        fall(beetle, map, 0.0f);
    }
}

static void update_one(CogBeetle *beetle, const TileMap *map, const ClockMachineField *machines, FlingScreen screen, Rect him)
{
    beetle->events = 0;
    if (beetle->state == BEETLE_FLUNG) {
        beetle->active = fling_step(&beetle->body, &beetle->timer, screen);
        return;
    }
    Rect deck;
    const bool carried = beetle->carried && deck_of(machines, beetle->machine, &deck);
    bool thawed = false;
    if (freeze_tick(&beetle->frozen, &thawed)) {
        if (carried) {
            sit_on(beetle, deck);                           /* frozen, it still goes where its platform goes */
        }
        return;
    }
    beetle->events |= thawed ? BEETLE_EVENT_THAWED : 0;
    beetle->rest = maxf(beetle->rest - TICK_DT, 0.0f);
    const Rect *on = carried ? &deck : NULL;
    switch (beetle->state) {
    case BEETLE_IDLING:
        stand(beetle, map, on);
        beetle->timer += TICK_DT;
        if (beetle->timer >= COG_BEETLE_IDLE_SECONDS) {
            enter(beetle, walking(beetle));
        }
        break;
    case BEETLE_REARING:
        stand(beetle, map, on);
        beetle->timer += TICK_DT;
        if (beetle->timer >= COG_BEETLE_REAR_TIME) {
            enter(beetle, BEETLE_NIPPING);
            beetle->events |= BEETLE_EVENT_NIP;
        }
        break;
    case BEETLE_NIPPING:
        stand(beetle, map, on);
        beetle->timer += TICK_DT;
        if (beetle->timer >= COG_BEETLE_NIP_TIME) {
            beetle->rest = COG_BEETLE_NIP_REST;
            enter(beetle, walking(beetle));
        }
        break;
    case BEETLE_CRAWLING:
    case BEETLE_RIDING:
    case BEETLE_FLUNG:
    default:
        walk(beetle, map, on, him);
        break;
    }
}

void cog_beetles_update(CogBeetleField *field, const TileMap *map, const ClockMachineField *machines, Rect him)
{
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        if (field->items[i].active) {
            update_one(&field->items[i], map, machines, field->screen, him);
        }
    }
}

static bool can_be_hit(const CogBeetle *beetle, Rect area)
{
    return beetle->active && beetle->state != BEETLE_FLUNG && rect_overlaps(body_rect(&beetle->body), area);
}

int cog_beetles_strike(CogBeetleField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        CogBeetle *beetle = &field->items[i];
        if (!can_be_hit(beetle, area)) {
            continue;
        }
        beetle->frozen = 0.0f;
        beetle->facing = dir < 0 ? -1 : 1;
        beetle->body.vel = fling_launch(centre_x(beetle), beetle->facing, field->screen);
        enter(beetle, BEETLE_FLUNG);
        beetle->events |= BEETLE_EVENT_STRUCK;
        count++;
    }
    return count;
}

int cog_beetles_freeze(CogBeetleField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        CogBeetle *beetle = &field->items[i];
        if (can_be_hit(beetle, area) && freeze_start(&beetle->frozen)) {
            beetle->events |= BEETLE_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

int cog_beetles_touching(const CogBeetleField *field, Rect body)
{
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        const CogBeetle *beetle = &field->items[i];
        if (!beetle->active || beetle->state == BEETLE_FLUNG || beetle->frozen > 0.0f) {
            continue;
        }
        Rect box = body_rect(&beetle->body);
        if (beetle->state == BEETLE_NIPPING) {
            box.x -= beetle->facing < 0 ? COG_BEETLE_NIP_REACH : 0.0f;
            box.w += COG_BEETLE_NIP_REACH;
        }
        if (rect_overlaps(box, body)) {
            return i;
        }
    }
    return -1;
}
