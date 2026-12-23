/*
 * ghost.c - See ghost.h.
 */
#include "npc/ghost.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "npc/freeze.h"

void ghosts_clear(GhostField *ghosts)
{
    memset(ghosts, 0, sizeof *ghosts);
}

bool ghosts_add(GhostField *ghosts, Vec2 home)
{
    for (int i = 0; i < MAX_GHOSTS; i++) {
        Ghost *g = &ghosts->items[i];
        if (g->active) {
            continue;
        }
        *g = (Ghost){ .active = true, .state = GHOST_DRIFT, .home = home, .facing = -1, .clock = (float)i * 1.7f };
        g->body.size = (Vec2){ GHOST_WIDTH, GHOST_HEIGHT };
        g->body.pos = (Vec2){ home.x - GHOST_WIDTH / 2.0f, home.y - GHOST_HEIGHT / 2.0f };
        return true;
    }
    return false;
}

Rect ghost_rect(const Ghost *ghost)
{
    return (Rect){ ghost->body.pos.x, ghost->body.pos.y, ghost->body.size.x, ghost->body.size.y };
}

float ghost_lunge_amount(const Ghost *ghost)
{
    if (ghost->state == GHOST_WARN) {
        return clampf(ghost->timer / GHOST_WARN_TIME, 0.0f, 1.0f) * 0.6f;
    }
    return ghost->state == GHOST_LUNGE || ghost->state == GHOST_FLUNG ? 1.0f : 0.0f;
}

static Vec2 middle_of(const Ghost *g)
{
    return (Vec2){ g->body.pos.x + g->body.size.x / 2.0f, g->body.pos.y + g->body.size.y / 2.0f };
}

static void set_middle(Ghost *g, Vec2 at)
{
    g->body.pos = (Vec2){ at.x - g->body.size.x / 2.0f, at.y - g->body.size.y / 2.0f };
}

static Vec2 drift_spot(const Ghost *g)
{
    return (Vec2){ g->home.x + sinf(g->clock * 0.9f) * GHOST_DRIFT_X, g->home.y + sinf(g->clock * 2.1f) * GHOST_DRIFT_Y };
}

static void turn_to(Ghost *g, GhostState state)
{
    g->state = state;
    g->timer = 0.0f;
}

static void haunt(Ghost *g, Rect him)
{
    const Vec2 at = middle_of(g);
    const float to_x = him.x + him.w / 2.0f - at.x;
    switch (g->state) {
    case GHOST_DRIFT:
        set_middle(g, drift_spot(g));
        g->rest = maxf(g->rest - TICK_DT, 0.0f);
        g->facing = to_x < 0.0f ? -1 : 1;
        if (g->rest <= 0.0f && fabsf(to_x) < GHOST_NOTICE_PX) {
            turn_to(g, GHOST_WARN);
            g->events |= GHOST_EVENT_MOAN;
        }
        return;
    case GHOST_WARN:
        if (g->timer >= GHOST_WARN_TIME) {
            const float to_y = him.y + him.h / 2.0f - at.y;
            const float far_off = hypotf(to_x, to_y);
            g->body.vel = far_off > 0.0f ? (Vec2){ to_x / far_off * GHOST_LUNGE_SPEED, to_y / far_off * GHOST_LUNGE_SPEED } : (Vec2){ 0.0f, GHOST_LUNGE_SPEED };
            g->facing = to_x < 0.0f ? -1 : 1;
            turn_to(g, GHOST_LUNGE);
            g->events |= GHOST_EVENT_LUNGE;
        }
        return;
    case GHOST_LUNGE:
        g->body.pos.x += g->body.vel.x * TICK_DT;
        g->body.pos.y += g->body.vel.y * TICK_DT;
        if (g->timer >= GHOST_LUNGE_TIME) {
            turn_to(g, GHOST_RETURN);
        }
        return;
    default: {                                      /* GHOST_RETURN */
        const Vec2 home = drift_spot(g);
        const float dx = home.x - at.x, dy = home.y - at.y, left = hypotf(dx, dy);
        const float step = GHOST_RETURN_SPEED * TICK_DT;
        if (left <= step) {
            turn_to(g, GHOST_DRIFT);
            g->rest = GHOST_COOLDOWN;
            return;
        }
        g->facing = dx < 0.0f ? -1 : 1;
        set_middle(g, (Vec2){ at.x + dx / left * step, at.y + dy / left * step });
        return;
    }
    }
}

void ghosts_update(GhostField *ghosts, Rect him)
{
    for (int i = 0; i < MAX_GHOSTS; i++) {
        Ghost *g = &ghosts->items[i];
        if (!g->active) {
            continue;
        }
        g->events = 0;
        if (g->state == GHOST_FLUNG) {
            g->clock += TICK_DT;
            g->active = fling_step(&g->body, &g->timer, ghosts->screen);
            continue;
        }
        bool thawed = false;
        if (freeze_tick(&g->frozen, &thawed)) {
            continue;
        }
        g->events |= thawed ? GHOST_EVENT_THAWED : 0;
        g->clock += TICK_DT;
        g->timer += TICK_DT;
        haunt(g, him);
    }
}

int ghosts_strike(GhostField *ghosts, Rect area, int dir)
{
    int struck = 0;
    for (int i = 0; i < MAX_GHOSTS; i++) {
        Ghost *g = &ghosts->items[i];
        if (!g->active || g->state == GHOST_FLUNG || !rect_overlaps(area, ghost_rect(g))) {
            continue;
        }
        turn_to(g, GHOST_FLUNG);
        g->frozen = 0.0f;
        g->facing = -dir;
        g->body.vel = fling_launch(middle_of(g).x, dir, ghosts->screen);
        g->events |= GHOST_EVENT_STRUCK;
        struck++;
    }
    return struck;
}

int ghosts_freeze(GhostField *ghosts, Rect area)
{
    int frozen = 0;
    for (int i = 0; i < MAX_GHOSTS; i++) {
        Ghost *g = &ghosts->items[i];
        if (g->active && g->state != GHOST_FLUNG && rect_overlaps(area, ghost_rect(g)) && freeze_start(&g->frozen)) {
            g->events |= GHOST_EVENT_FROZEN;
            frozen++;
        }
    }
    return frozen;
}

int ghosts_touching(const GhostField *ghosts, Rect body)
{
    for (int i = 0; i < MAX_GHOSTS; i++) {
        const Ghost *g = &ghosts->items[i];
        if (g->active && g->state != GHOST_FLUNG && g->frozen <= 0.0f && rect_overlaps(body, ghost_rect(g))) {
            return i;
        }
    }
    return -1;
}

int ghosts_count(const GhostField *ghosts)
{
    int count = 0;
    for (int i = 0; i < MAX_GHOSTS; i++) {
        count += ghosts->items[i].active ? 1 : 0;
    }
    return count;
}
