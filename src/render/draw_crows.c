/*
 * draw_crows.[ch] - Reindeer Stables' Horseshoe Crows (see draw_crows.h).
 */
#include "render/draw_crows.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"
#include "render/tumble.h"

#define OUTLINE    0x0a0a12
#define FEATHER    0x20202e
#define SHEEN      0x5a6aa8
#define BEAK       0x9a9aa0
#define BEAK_DARK  0x62626a
#define EYE_RING   0xff3326      /* an evil red eye (the forest's eye language), with a hot heart */
#define PUPIL      0xffc040
#define FEET       0x9a6a44
#define IRON       0xa8a8b6
#define IRON_DARK  0x5a5a6a
#define NAIL       0xe8c25a
#define MID_UP     8            /* the box's middle is this far above the feet */

typedef struct Look {
    bool perched;
    float tilt;
    float ruffle;
    float wing;
    float lean;
    bool carrying;
    int dir;
} Look;

/* An iron horseshoe: a U of metal open toward `open`, with its nail holes lit gold; the shared look of the one in the talons and the one that falls. */
static bool horseshoe(float x, float up, float cx, float cy, float turn, uint32_t *out)
{
    const float dx = x - cx;
    const float dy = up - cy;
    const float c = cosf(turn);
    const float s = sinf(turn);
    const float lx = dx * c + dy * s;
    const float ly = -dx * s + dy * c;
    const float r = sqrtf(lx * lx + ly * ly);
    if (r < 1.5f || r > 3.5f || ly > 1.2f) {                                            /* a ring, open on one side */
        return false;
    }
    *out = (r > 2.2f && r < 2.8f && ly < -0.2f && fmodf(atan2f(ly, lx) + 6.2832f, 0.9f) < 0.3f) ? NAIL : (lx > 0.0f ? IRON : IRON_DARK);
    return true;
}

static int colour_at(const Look *look, float a, float up, int *depth, int *group)
{
    uint32_t c;
    const float fluff = 1.0f + 0.3f * look->ruffle;
    const float hy = 10.4f + (look->perched ? look->tilt * 0.5f : 0.0f);                /* the head: a little higher, tilting about while perched */
    *depth = 0;
    *group = 0;
    if (look->carrying && horseshoe(a, up, 1.0f, look->perched ? 2.0f : 2.6f, 0.0f, &c)) {
        return (int)c;                                                                  /* the iron horseshoe in its talons */
    }
    *group = 1;
    if (part_near_stroke(a, up, 8.4f, hy - 0.4f, 12.4f, hy - 1.2f, 0.9f)) {              /* the heavy beak, hooked at the tip */
        return (int)(up < hy - 0.9f ? BEAK_DARK : BEAK);
    }
    if (part_in_ellipse(a, up, 11.4f, hy - 1.9f, 0.9f, 0.7f)) {
        return (int)BEAK_DARK;
    }
    *group = 2;
    if (part_in_ellipse(a, up, 6.0f, hy + 0.6f, 1.6f, 1.4f)) {                           /* the evil eye: a red ring, a hot heart */
        return (int)(part_in_ellipse(a, up, 6.4f, hy + 0.5f, 0.7f, 0.7f) ? PUPIL : EYE_RING);
    }
    if (part_near_stroke(a, up, 3.6f, hy + 3.4f, 8.0f, hy + 1.5f, 0.65f)) {              /* a heavy brow, slanting down to the beak: the glare */
        return (int)OUTLINE;
    }
    *group = 3;
    if (part_in_ellipse(a, up, 5.2f, hy, 3.5f * (look->ruffle > 0.0f ? 1.1f : 1.0f), 3.2f)) {
        return (int)part_tone_facing(FEATHER, a, up, 5.2f, hy, 3.5f, 3.2f, look->dir);
    }
    if (look->ruffle > 0.0f) {                                                          /* the crown and the ruff spike up */
        for (int k = 0; k < 4; k++) {
            const float tx = 2.4f + (float)k * 1.6f;
            if (part_near_stroke(a, up, tx, hy + 2.4f, tx - 0.6f, hy + 2.4f + 2.8f * look->ruffle, 0.45f)) {
                return (int)SHEEN;
            }
        }
    }
    *depth = 1;
    *group = 4;
    if (look->perched || look->wing > 0.5f) {                                           /* the wing: folded along the back, or beating (down) */
        const float tip_y = look->perched ? 2.0f : 8.0f - 11.0f * look->wing;
        const float tip_x = look->perched ? -6.4f : -4.5f - 2.0f * look->wing;
        if (part_near_stroke(a, up, -0.6f, 7.6f, tip_x, tip_y, 2.1f) && !(look->perched && up > 8.6f)) {
            return (int)(up > 5.4f + a * 0.3f ? SHEEN : part_tone_facing(FEATHER, a, up, -2.0f, 5.0f, 5.0f, 3.0f, look->dir));      /* the sheen on the top edge only */
        }
    } else {
        const float tip_y = 8.0f + 10.5f * (1.0f - 2.0f * look->wing);
        if (part_near_stroke(a, up, -0.6f, 8.0f, -3.4f, tip_y, 2.0f)) {                  /* wings up: the long feathers fan */
            return (int)(up > 12.0f ? SHEEN : FEATHER);
        }
        if (part_near_stroke(a, up, -1.6f, 8.0f, -6.6f, tip_y - 1.6f, 1.2f)) {
            return (int)FEATHER;
        }
    }
    *depth = 2;
    *group = 5;
    if (part_in_ellipse(a, up, 0.4f, 6.6f, 5.2f * fluff, 4.8f * fluff)) {                /* the body, a scruffy chest sticking out in points */
        const float ragged = part_in_ellipse(a, up, 4.8f, 4.6f, 2.0f, 1.0f) && ((int)floorf(up * 2.0f) % 2 == 0) ? 0.0f : 1.0f;
        return (int)(ragged > 0.5f ? part_tone_facing(FEATHER, a, up, 0.0f, 6.0f, 6.4f, 4.2f, look->dir) : SHEEN);
    }
    if (part_near_stroke(a, up, -3.6f, 5.0f, look->perched ? -8.2f : -11.0f, look->perched ? 0.8f : 4.6f, 1.5f)) {    /* the tail: a wedge of long feathers */
        return (int)(up > 5.0f ? FEATHER : rgb_dim(FEATHER));
    }
    *depth = 3;
    *group = 6;
    if (look->perched) {                                                                /* the legs and toes gripping the beam */
        if (part_near_stroke(a, up, -0.6f, 2.4f, -0.8f, 0.0f, 0.5f) || part_near_stroke(a, up, 1.8f, 2.4f, 2.2f, 0.0f, 0.5f)) {
            return (int)FEET;
        }
        if (part_near_stroke(a, up, -2.0f, 0.0f, 0.8f, 0.0f, 0.5f) || part_near_stroke(a, up, 1.0f, 0.0f, 3.6f, 0.0f, 0.5f)) {
            return (int)FEET;
        }
    } else if (part_near_stroke(a, up, 0.6f, 2.4f, 1.2f, 1.0f, 0.5f)) {
        return (int)FEET;
    }
    return SHAPE_NO_COLOUR;
}

void draw_crow_at(SDL_Renderer *renderer, const Crow *crow, int sx, int sy)
{
    const CrowPose pose = crow_pose(crow);
    const Look look = { pose.perched, pose.tilt, pose.ruffle, pose.wing, pose.lean, pose.carrying, crow->facing };
    const int dir = crow->facing;
    const SDL_Rect box = { sx - CROW_RADIUS, sy - CROW_RADIUS, 2 * CROW_RADIUS + 1, 2 * CROW_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, crow->flap);
    }
    shape_begin(CROW_RADIUS);
    const float lean = pose.lean * 0.0174533f;                                      /* flying: the nose dips (nose-down by `lean`, about the body's middle) */
    const float cs = cosf(lean);
    const float sn = sinf(lean);
    for (int iy = -CROW_RADIUS; iy <= CROW_RADIUS; iy++) {
        for (int ix = -CROW_RADIUS; ix <= CROW_RADIUS; ix++) {
            const float da = ((float)ix + 0.5f) * (float)dir;
            const float dv = (float)(MID_UP - iy) - 0.5f - 6.0f;
            const float a = da * cs - dv * sn;
            const float u = 6.0f + da * sn + dv * cs;
            int depth;
            int group;
            const int colour = colour_at(&look, a, u, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
                if (group == 4 && part_in_ellipse(a, u, -0.6f, 7.8f, 2.8f, 2.8f)) {
                    shape_joint(ix, iy, group);                                     /* the wing's root */
                }
            }
        }
    }
    shape_end(renderer, sx, sy, OUTLINE, 70);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, 23u, crow->flap);
    }
}

void draw_crow_shoe(SDL_Renderer *renderer, int sx, int sy, float spin)
{
    shape_begin(6);
    for (int iy = -6; iy <= 6; iy++) {
        for (int ix = -6; ix <= 6; ix++) {
            uint32_t c;
            if (horseshoe((float)ix + 0.5f, (float)(-iy) - 0.5f, 0.0f, 0.0f, spin, &c)) {
                shape_set(ix, iy, (int)c, 0, 0);
            }
        }
    }
    shape_end(renderer, sx, sy, OUTLINE, 90);
}

void draw_crow_field(SDL_Renderer *renderer, const CrowField *field, int origin_x, int view_w, CrowDrop drop)
{
    for (int i = 0; i < MAX_CROWS; i++) {
        const Crow *crow = &field->items[i];
        if (!crow->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(crow->body.pos.x + crow->body.size.x / 2.0f);
        if (sx < -CROW_RADIUS - 2 || sx > view_w + CROW_RADIUS + 2) {
            continue;
        }
        const bool perched = crow->state == CROW_PERCHED || crow->state == CROW_RUFFLING;
        const int sy = to_pixel(perched ? crow->perch.y : crow->body.pos.y + crow->body.size.y);       /* the box's middle is a little over the feet: MID_UP */
        if (crow->state == CROW_FLUNG) {
            tumble_begin(sx, to_pixel(crow->body.pos.y + crow->body.size.y / 2.0f), tumble_quarters(crow->timer, crow->body.vel.x));
        }
        draw_crow_at(renderer, crow, sx, sy - MID_UP);
        tumble_end();
        if (crow->shoe_active) {
            drop(renderer, origin_x + to_pixel(crow->shoe.x), to_pixel(crow->shoe.y), crow->shoe_spin);
        }
    }
}

void draw_crows(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    draw_crow_field(renderer, &game->stables.crows, origin_x, view_w, draw_crow_shoe);
}
