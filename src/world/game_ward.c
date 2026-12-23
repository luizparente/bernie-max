/*
 * game_ward.[ch] - See game_ward.h.
 */
#include "world/game_ward.h"

#include "player/projectile.h"
#include "world/foe_shots.h"

typedef struct Warding {
    Ward *ward;
    Rect area;
    float radius;               /* 0: the area is the rect; else a circle about its middle */
    bool globs;
    int count;
} Warding;

static bool reached(const Warding *w, Rect box)
{
    if (w->radius <= 0.0f) {
        return rect_overlaps(box, w->area);
    }
    const float dx = box.x + box.w / 2.0f - (w->area.x + w->area.w / 2.0f);
    const float dy = box.y + box.h / 2.0f - (w->area.y + w->area.h / 2.0f);
    return dx * dx + dy * dy <= w->radius * w->radius;
}

static void burst_at(Warding *w, Rect box)
{
    if (w->ward->count < MAX_WARDED) {
        w->ward->at[w->ward->count++] = (Vec2){ box.x + box.w / 2.0f, box.y + box.h / 2.0f };
    }
    w->count++;
}

static void end_shot(void *context, const FoeShot *shot)
{
    Warding *w = context;
    if ((w->globs || shot->kind != FOE_SHOT_GLOB) && reached(w, shot->box)) {
        *shot->flying = false;
        burst_at(w, shot->box);
    }
}

static int ward(Game *game, Warding w)
{
    foe_shots_each(game, end_shot, &w);
    for (int i = 0; i < MAX_PROJECTILES; i++) {                 /* the snowmen's balls burst as they always do */
        const Projectile *ball = &game->foe_balls.items[i];
        if (ball->state == PROJECTILE_FLYING && reached(&w, body_rect(&ball->body))) {
            (void)projectile_spend(&game->foe_balls, i, &game->debris);
            w.count++;
        }
    }
    for (int i = 0; i < MAX_CATAPULTS; i++) {
        Catapult *c = &game->fort.catapults.items[i];
        if (c->active && c->ball_flying && reached(&w, catapult_ball_rect(c))) {
            c->ball_flying = false;
            burst_at(&w, catapult_ball_rect(c));
        }
    }
    return w.count;
}

int game_ward_area(Game *game, Rect area, bool globs)
{
    return ward(game, (Warding){ &game->ward, area, 0.0f, globs, 0 });
}

int game_ward_circle(Game *game, Vec2 centre, float radius)
{
    return ward(game, (Warding){ &game->ward, { centre.x, centre.y, 0.0f, 0.0f }, radius, true, 0 });
}
