/*
 * prism_sprite.c - The Prism Sprites (see prism_sprite.h).
 */
#include "npc/prism_sprite.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/freeze.h"

#define ORBIT_SECONDS  0.12f        /* each drawing of the orbit... */
#define CHIME_SECONDS  0.17f        /* ...of the chime (three: half a second)... */
#define FIRE_SECONDS   0.1f         /* ...of the shot... */
#define HIT_SECONDS    0.1f         /* ...and of the blow */
#define BEAM_STEP_PX   2.0f         /* the beam is felt every this far along it */
#define ONE_TURN       6.2831853f

void prism_sprites_clear(PrismSpriteField *field)
{
    if (field != NULL) {
        memset(field->items, 0, sizeof field->items);
    }
}

bool prism_sprites_add(PrismSpriteField *field, Vec2 middle, Facing facing)
{
    if (field == NULL) {
        return false;
    }
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        PrismSprite *s = &field->items[i];
        if (!s->active) {
            *s = (PrismSprite){ .active = true, .state = PRISM_ORBITING, .facing = (int)facing };
            s->body.size = (Vec2){ PRISM_SPRITE_SIZE, PRISM_SPRITE_SIZE };
            s->body.pos = (Vec2){ middle.x - PRISM_SPRITE_SIZE / 2.0f, middle.y - PRISM_SPRITE_SIZE / 2.0f };
            s->anchor = middle;
            return true;
        }
    }
    return false;
}

Rect prism_sprite_rect(const PrismSprite *sprite)
{
    return body_rect(&sprite->body);
}

static float centre_x(const PrismSprite *s)
{
    return s->body.pos.x + s->body.size.x / 2.0f;
}

static float centre_y(const PrismSprite *s)
{
    return s->body.pos.y + s->body.size.y / 2.0f;
}

static void orbit(PrismSprite *s, Rect him)
{
    const float before = fmodf(s->anim * PRISM_ORBIT_SPEED, ONE_TURN);
    s->anim += TICK_DT;
    const float turn = s->anim * PRISM_ORBIT_SPEED;
    if (fmodf(turn, ONE_TURN) < before) {
        s->events |= PRISM_EVENT_TINKLE;
    }
    const float x = s->anchor.x + sinf(s->anim * PRISM_DRIFT_SPEED) * PRISM_DRIFT_PX + sinf(turn) * PRISM_ORBIT_PX;
    const float y = s->anchor.y + (1.0f - cosf(turn)) * PRISM_ORBIT_PX * 0.4f;
    if (x != centre_x(s)) {
        s->facing = x < centre_x(s) ? -1 : 1;
    }
    s->body.pos = (Vec2){ x - s->body.size.x / 2.0f, y - s->body.size.y / 2.0f };
    s->rest = maxf(s->rest - TICK_DT, 0.0f);
    const float across = (him.x + him.w / 2.0f) - x;
    const float down = (him.y + him.h / 2.0f) - y;
    if (s->rest <= 0.0f && fabsf(across) <= PRISM_SIGHT_PX && down > 0.0f && down <= PRISM_SIGHT_PX) {
        s->facing = across < 0.0f ? -1 : 1;
        s->aim = atan2f(down, maxf(fabsf(across) - PRISM_MUZZLE_PX, 1.0f));
        s->state = PRISM_CHIMING;
        s->timer = 0.0f;
        s->events |= PRISM_EVENT_CHIME;
    }
}

static void chime(PrismSprite *s)
{
    s->timer += TICK_DT;
    if (s->timer >= PRISM_CHIME_TIME) {
        s->state = PRISM_FIRING;
        s->timer = 0.0f;
        s->beam_angle = s->aim - PRISM_SWEEP_RAD / 2.0f;
        s->events |= PRISM_EVENT_FIRE;
    }
}

static void fire(PrismSprite *s)
{
    s->timer += TICK_DT;
    s->beam_angle = s->aim - PRISM_SWEEP_RAD / 2.0f + PRISM_SWEEP_RAD * minf(s->timer / PRISM_FIRE_TIME, 1.0f);
    if (s->timer >= PRISM_FIRE_TIME) {
        s->state = PRISM_ORBITING;
        s->timer = 0.0f;
        s->rest = PRISM_REST_TIME;
    }
}

static void update_one(PrismSprite *s, FlingScreen screen, Rect him)
{
    s->events = 0;
    bool thawed = false;
    if (s->state != PRISM_FLUNG && freeze_tick(&s->frozen, &thawed)) {
        return;
    }
    if (thawed) {
        s->events |= PRISM_EVENT_THAWED;
    }
    switch (s->state) {
    case PRISM_ORBITING:
        orbit(s, him);
        break;
    case PRISM_CHIMING:
        chime(s);
        break;
    case PRISM_FIRING:
        fire(s);
        break;
    case PRISM_HURT:
    case PRISM_FLUNG:
    default:
        s->active = fling_step(&s->body, &s->timer, screen);
        break;
    }
}

void prism_sprites_update(PrismSpriteField *field, Rect him)
{
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        if (field->items[i].active) {
            update_one(&field->items[i], field->screen, him);
        }
    }
}

static bool can_be_hit(const PrismSprite *s, Rect area)
{
    return s->active && s->state != PRISM_FLUNG && rect_overlaps(prism_sprite_rect(s), area);
}

int prism_sprites_strike(PrismSpriteField *field, Rect area, int dir)
{
    int count = 0;
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        PrismSprite *s = &field->items[i];
        if (!can_be_hit(s, area)) {
            continue;
        }
        count++;
        s->frozen = 0.0f;
        s->facing = dir < 0 ? -1 : 1;
        s->state = PRISM_FLUNG;
        s->timer = 0.0f;
        s->body.vel = fling_launch(centre_x(s), s->facing, field->screen);
        s->events |= PRISM_EVENT_STRUCK;
    }
    return count;
}

int prism_sprites_freeze(PrismSpriteField *field, Rect area)
{
    int count = 0;
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        PrismSprite *s = &field->items[i];
        if (can_be_hit(s, area) && freeze_start(&s->frozen)) {
            s->events |= PRISM_EVENT_FROZEN;
            count++;
        }
    }
    return count;
}

bool prism_sprite_beam(const PrismSprite *sprite, Vec2 *from, Vec2 *dir)
{
    if (!sprite->active || sprite->state != PRISM_FIRING) {
        return false;
    }
    *from = (Vec2){ centre_x(sprite) + (float)sprite->facing * PRISM_MUZZLE_PX, centre_y(sprite) };
    *dir = (Vec2){ cosf(sprite->beam_angle) * (float)sprite->facing, sinf(sprite->beam_angle) };
    return true;
}

int prism_beam_reach(const TileMap *map, float x, float y, Vec2 dir)
{
    int i = 0;
    while (i < (int)PRISM_BEAM_LENGTH && !tilemap_is_solid(map, (int)floorf((x + dir.x * (float)i) / (float)TILE_SIZE), (int)floorf((y + dir.y * (float)i) / (float)TILE_SIZE))) {
        i++;
    }
    return i;
}

static bool beam_touches(const PrismSprite *s, const TileMap *map, Rect body)
{
    Vec2 from, dir;
    if (s->frozen > 0.0f || !prism_sprite_beam(s, &from, &dir)) {
        return false;
    }
    const float reach = (float)prism_beam_reach(map, from.x, from.y, dir);
    for (float i = 0.0f; i < reach; i += BEAM_STEP_PX) {
        if (rect_overlaps((Rect){ from.x + dir.x * i - 1.0f, from.y + dir.y * i - 1.0f, 2.0f, 2.0f }, body)) {
            return true;
        }
    }
    return false;
}

int prism_sprites_touching(const PrismSpriteField *field, const TileMap *map, Rect body, int *push)
{
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        const PrismSprite *s = &field->items[i];
        if (!s->active || s->state == PRISM_FLUNG || s->frozen > 0.0f) {
            continue;
        }
        const bool beam = beam_touches(s, map, body);
        if (beam || rect_overlaps(prism_sprite_rect(s), body)) {
            if (push != NULL) {
                *push = beam ? s->facing : (body.x + body.w / 2.0f < centre_x(s) ? -1 : 1);
            }
            return i;
        }
    }
    return -1;
}

int prism_sprites_count(const PrismSpriteField *field)
{
    int count = 0;
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        count += field->items[i].active ? 1 : 0;
    }
    return count;
}

static int step_of(float amount, float each, int count)
{
    const int i = (int)(amount / each);
    return i < 0 ? 0 : (i >= count ? count - 1 : i);
}

int prism_sprite_frame(const PrismSprite *sprite)
{
    switch (sprite->state) {
    case PRISM_CHIMING:
        return PRISM_FRAME_CHIME + step_of(sprite->timer, CHIME_SECONDS, PRISM_CHIME_FRAMES);
    case PRISM_FIRING:
        return PRISM_FRAME_FIRE + step_of(sprite->timer, FIRE_SECONDS, PRISM_FIRE_FRAMES);
    case PRISM_HURT:
    case PRISM_FLUNG:
        return PRISM_FRAME_HIT + step_of(sprite->timer, HIT_SECONDS, PRISM_HIT_FRAMES);
    default:
        return PRISM_FRAME_ORBIT + (int)(sprite->anim / ORBIT_SECONDS) % PRISM_ORBIT_FRAMES;
    }
}
