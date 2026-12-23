/*
 * draw_gremlins.[ch] - Abandoned Mine's Coal Gremlins (see draw_gremlins.h).
 */
#include "render/draw_gremlins.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"
#include "render/tumble.h"

#define OUTLINE   0x07080c
#define MID_UP    7             /* the box's middle is this far above the feet */
#define SOOT      0x24252e
#define SOOT_LIT  0x4a5062
#define COAL      0x15161c
#define COAL_GLINT 0x8a96b4
#define EYE       0xffb83a
#define EYE_HOT   0xfff0a8
#define TOOTH     0xe8e2cc
#define INSIDE    0x5a1a14

typedef struct Look {
    float step;             /* -1 .. 1: which foot / hand is forward */
    float stoop;            /* 0 .. 1: how low it hunches (the build) */
    bool flung;
} Look;

static int soot(float x, float up, float cx, float cy, float rx, float ry)
{
    return (int)part_tone(SOOT, x, up, cx, cy, rx, ry);
}

/* The colour of the gremlin standing at (x, up), x ahead of the middle: the first part that is there, front to back. */
static int colour_at(const Look *look, float x, float up, int *depth, int *group)
{
    const float lo = look->stoop * 0.8f;                 /* a stooped one carries its body lower */
    const float bob = look->step * 0.5f;
    *depth = 0;
    *group = 0;
    /* The eyes: two amber slits with a hot centre, burning under a heavy brow. */
    if (part_in_ellipse(x, up, 4.5f, 8.2f - lo + bob * 0.2f, 1.1f, 0.9f) || part_in_ellipse(x, up, 2.4f, 8.5f - lo + bob * 0.2f, 1.0f, 0.8f)) {
        return up > 8.4f - lo ? EYE : EYE_HOT;
    }
    *depth = 1;
    *group = 1;
    /* The grin: a ragged row of pale teeth in a dark mouth. */
    if (part_in_rect(x, up, 3.4f, 5.9f - lo, 6.4f, 6.9f - lo)) {
        return (((int)floorf(x * 1.6f)) & 1) == 0 && up > 6.3f - lo ? TOOTH : INSIDE;
    }
    /* The ears: two long points swept back and up. */
    if (part_near_stroke(x, up, 2.0f, 9.4f - lo, 0.4f, 13.6f - lo, 0.75f) || part_near_stroke(x, up, 4.0f, 9.6f - lo, 5.6f, 13.2f - lo, 0.7f)) {
        return up > 12.0f - lo ? SOOT_LIT : SOOT;
    }
    *depth = 2;
    *group = 2;
    /* The head: low and forward, heavy-browed. */
    if (part_in_ellipse(x, up, 3.6f, 7.8f - lo, 3.3f, 2.9f)) {
        return soot(x, up, 3.6f, 7.8f - lo, 3.3f, 2.9f);
    }
    *depth = 3;
    *group = 3;
    /* The near arm: long, reaching to the floor ahead, ending in a knuckle. */
    const float hand = 4.8f + look->step * 1.6f;
    if (part_in_ellipse(x, up, hand, 1.2f, 1.5f, 1.2f)) {
        return (int)part_tone(SOOT, x, up, hand, 1.2f, 1.5f, 1.2f);
    }
    if (part_near_stroke(x, up, 1.2f, 6.2f - lo, hand, 1.4f, 0.85f)) {
        return soot(x, up, 1.2f, 4.0f, 2.5f, 3.2f);
    }
    *depth = 4;
    *group = 4;
    /* The sack of coal on its back: three lumps with a glint on their upper right edge. */
    const struct { float x, y, r; } k_lump[] = { { -3.6f, 8.6f - lo, 1.7f }, { -1.4f, 10.2f - lo, 1.5f }, { -4.8f, 6.0f - lo, 1.4f }, { -2.4f, 7.6f - lo, 1.3f } };
    for (int i = 0; i < 4; i++) {
        if (part_in_ellipse(x, up, k_lump[i].x, k_lump[i].y, k_lump[i].r, k_lump[i].r)) {
            return x - k_lump[i].x > 0.3f && up - k_lump[i].y > 0.3f ? COAL_GLINT : COAL;
        }
    }
    /* The body: a hunched, round back. */
    *group = 5;
    if (part_in_ellipse(x, up, -1.0f, 6.0f - lo, 4.4f, 3.8f)) {
        return soot(x, up, -1.0f, 6.0f - lo, 4.4f, 3.8f);
    }
    *depth = 5;
    *group = 6;
    /* The far arm, behind the body, and the legs: short and bowed; the one that steps is lifted. */
    const float far_hand = 2.0f - look->step * 1.6f;
    if (part_near_stroke(x, up, 0.0f, 5.0f - lo, far_hand, 1.2f, 0.75f) || part_in_ellipse(x, up, far_hand, 1.0f, 1.3f, 1.1f)) {
        return (int)part_tone(SOOT, x, up, far_hand, 1.0f, 1.4f, 3.0f) - 0x050508;
    }
    for (int leg = 0; leg < 2; leg++) {
        const float x0 = leg == 0 ? -3.0f : 0.2f;
        const float lift = (leg == 0 ? look->step > 0.3f : look->step < -0.3f) ? 1.2f : 0.0f;
        if (part_in_rect(x, up, x0, 0.0f + lift, x0 + 2.4f, 3.6f)) {
            return soot(x, up, x0 + 1.2f, 1.8f, 1.4f, 2.0f);
        }
    }
    return SHAPE_NO_COLOUR;
}

void draw_gremlin_at(SDL_Renderer *renderer, const Gremlin *gremlin, int sx, int sy)
{
    const GremlinPose pose = gremlin_pose(gremlin);
    const Look look = { pose.bob, (float)gremlin->build / 2.0f, pose.flung };
    const int dir = gremlin->facing;
    const SDL_Rect box = { sx - GREMLIN_RADIUS, sy - MID_UP - GREMLIN_RADIUS, 2 * GREMLIN_RADIUS + 1, 2 * GREMLIN_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, gremlin->walk_distance);
    }
    shape_begin(GREMLIN_RADIUS);
    for (int iy = -GREMLIN_RADIUS; iy <= GREMLIN_RADIUS; iy++) {
        for (int ix = -GREMLIN_RADIUS; ix <= GREMLIN_RADIUS; ix++) {
            const float a = ((float)ix + 0.5f) * (float)dir;
            const float u = (float)(MID_UP - iy) - 0.5f;
            int depth;
            int group;
            const int colour = colour_at(&look, a, u, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
                if (group == 3 && part_in_ellipse(a, u, 1.2f, 6.2f - look.stoop * 0.8f, 1.8f, 1.8f)) {
                    shape_joint(ix, iy, group);                                     /* the near arm's shoulder */
                }
            }
        }
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 46);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)gremlin->build, gremlin->walk_distance);
    }
}

void draw_gremlins(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_GREMLINS; i++) {
        const Gremlin *gremlin = &game->mine.gremlins.items[i];
        if (!gremlin->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(gremlin->body.pos.x + gremlin->body.size.x / 2.0f);
        if (sx < -GREMLIN_RADIUS - 2 || sx > view_w + GREMLIN_RADIUS + 2) {
            continue;
        }
        if (gremlin->state == GREMLIN_FLUNG) {
            tumble_begin(sx, to_pixel(gremlin->body.pos.y + gremlin->body.size.y / 2.0f), tumble_quarters(gremlin->timer, gremlin->body.vel.x));
        }
        draw_gremlin_at(renderer, gremlin, sx, to_pixel(gremlin->body.pos.y + gremlin->body.size.y));
        tumble_end();
    }
}
