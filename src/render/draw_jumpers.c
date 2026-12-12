/*
 * draw_jumpers.[ch] - The Elf Workshop's Jack-in-the-Box Jumpers (see draw_jumpers.h).
 */
#include "render/draw_jumpers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/tumble.h"
#include "render/frost.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"

#define OUTLINE   0x1c0e12
#define BRASS     0xf0c050
#define BRASS_DK  0xa8741c
#define FACE      0xf8ecdc
#define HAIR      0xe8502a
#define RED       0xe8303c
#define GOLD      0xf6c830

static const uint32_t k_crate[JUMPER_COLOURS] = { 0xd8343c, 0x20a89c, 0xf0b428, 0x8a50d0 };

#define LID_LENGTH 14.0f
#define LID_OPEN   1.9f         /* radians: the lid thrown back */
#define SPRING_HALF 3.0f
#define HEAD_MID   7.0f         /* the head's middle over the neck */

typedef struct Look {
    uint32_t crate;
    float extension;
    float rattle;
    float lid;
    float knocked;
    bool shut;
} Look;

/* The clown's head in its own frame (x to the right of the neck, up from it): the first part that is there, front to back. */
static int head_colour(const Look *look, float x, float up, int *depth, int *group)
{
    *depth = 0;
    *group = 3;
    const bool dazed = look->knocked > 0.0f;
    /* The eyes: white with a red pupil and a scowling brow, or crossed out when it has been hit. */
    for (int side = -1; side <= 1; side += 2) {
        const float ex = (float)side * 2.5f;
        if (dazed) {
            if (part_near_stroke(x, up, ex - 1.1f, 7.4f, ex + 1.1f, 9.6f, 0.5f) || part_near_stroke(x, up, ex - 1.1f, 9.6f, ex + 1.1f, 7.4f, 0.5f)) {
                return 0x2a1418;
            }
        } else {
            if (part_near_stroke(x, up, ex - (float)side * 1.9f, 11.0f, ex + (float)side * 1.1f, 9.6f, 0.55f)) {
                return 0x2a1418;                                                /* the brow slants down to the middle */
            }
            if (part_in_ellipse(x, up, ex, 8.4f, 1.0f, 1.0f)) {
                return 0xe82a2a;
            }
            if (part_in_ellipse(x, up, ex, 8.4f, 1.8f, 1.6f)) {
                return 0xffffff;
            }
        }
    }
    if (part_in_ellipse(x, up, 0.0f, 6.0f, 1.5f, 1.5f)) {
        return up > 6.7f && x > 0.2f ? 0xff9aa0 : (int)RED;                  /* the nose, with a glint */
    }
    if (part_in_rect(x, up, -3.2f, 3.2f, 3.2f, 4.6f) && !dazed) {
        return ((int)floorf(x + 4.0f) & 1) == 0 && up > 3.6f ? 0xfff6e0 : 0x7a1020;      /* a grin of teeth */
    }
    if (part_in_rect(x, up, -2.0f, 3.0f, 2.0f, 4.0f) && dazed) {
        return 0x7a1020;                                                     /* a dazed mouth */
    }
    *depth = 1;
    *group = 2;
    /* The cap: stacked red and yellow, bent to one side, with a gold bell. */
    if (part_in_ellipse(x, up, 6.0f, 19.4f, 1.3f, 1.3f)) {
        return GOLD;
    }
    if (part_in_ellipse(x, up, 4.6f, 17.6f, 2.0f, 2.2f)) {
        return (int)part_tone(RED, x, up, 4.6f, 17.6f, 2.0f, 2.2f);
    }
    if (part_in_ellipse(x, up, 2.4f, 15.6f, 3.6f, 2.0f)) {
        return (int)part_tone(GOLD, x, up, 2.4f, 15.6f, 3.6f, 2.0f);
    }
    if (part_in_ellipse(x, up, 0.0f, 13.6f, 6.4f, 2.0f)) {
        return (int)part_tone(RED, x, up, 0.0f, 13.6f, 6.4f, 2.0f);
    }
    *depth = 2;
    *group = 1;
    for (int side = -1; side <= 1; side += 2) {                              /* the puffs of hair either side */
        if (part_in_ellipse(x, up, (float)side * 6.9f, 7.6f, 2.4f, 2.8f)) {
            return (int)part_tone(HAIR, x, up, (float)side * 6.9f, 7.6f, 2.4f, 2.8f);
        }
    }
    *depth = 3;
    *group = 0;
    if (part_in_ellipse(x, up, 0.0f, HEAD_MID, 6.3f, 6.4f)) {
        return (int)part_tone(FACE, x, up, 0.0f, HEAD_MID, 6.3f, 6.4f);
    }
    return SHAPE_NO_COLOUR;
}

/* The whole thing at (x, up): x to the right of the middle of the crate, up from its bottom. */
static int colour_at(const Look *look, float x, float up, int *depth, int *group)
{
    const float top = 12.0f;
    const float neck = top + look->extension + 0.5f;
    /* The head: turned on the neck as it lolls after a blow, a little shaken at the start. */
    if (look->extension > 0.0f) {
        const float tilt = look->knocked * 0.9f;
        const float hx = x;
        const float hu = up - neck;
        const float c = cosf(tilt);
        const float s = sinf(tilt);
        const int colour = head_colour(look, hx * c + hu * s, -hx * s + hu * c, depth, group);
        if (colour != SHAPE_NO_COLOUR) {
            return colour;
        }
        *depth = 4;
        *group = 5;
        if (part_in_ellipse(x, up, 0.0f, neck + 0.5f, 6.4f, 2.0f)) {         /* the ruffled collar */
            return (((int)floorf(x + 8.0f) / 2) & 1) == 0 ? (int)GOLD : (int)RED;
        }
        *depth = 5;
        *group = 6;
        if (up >= top && up <= top + look->extension && fabsf(x) <= SPRING_HALF + 0.5f) {   /* the coil: a front turn zig-zagging across, a darker turn behind it */
            const float front = SPRING_HALF * sinf(up * 1.0472f);
            if (fabsf(x - front) <= 1.0f) {
                return x > front ? 0xfff0a0 : (int)BRASS;
            }
            if (fabsf(x + front) <= 1.0f) {
                return (int)BRASS_DK;
            }
        }
    }
    *depth = 6;
    *group = 7;
    /* The lid, swung up about its back hinge: a board with a rim, brass at the hinge. */
    {
        const float a = look->lid * LID_OPEN;
        const float ex = -8.0f + LID_LENGTH * cosf(a);
        const float eu = top + LID_LENGTH * sinf(a);
        if (look->lid > 0.0f && part_near_stroke(x, up, -8.0f, top + 0.6f, ex, eu, 2.0f)) {
            return up > top + 4.0f ? (int)part_tone(look->crate, x, up, ex, eu, 4.0f, 8.0f) : (int)BRASS;
        }
    }
    *depth = 7;
    *group = 8;
    /* The crate: a painted box with a lit top edge, brass corners and a star on the front. */
    const float sway = look->rattle * 0.9f;
    const float cx = x - sway;
    if (part_in_rect(cx, up, -8.0f, 0.0f, 8.0f, top)) {
        if (look->lid == 0.0f && up >= top - 2.2f) {
            return up >= top - 0.7f ? 0xfff0c8 : (int)part_tone(look->crate, cx, up, 0.0f, top, 8.0f, 2.0f);       /* the shut lid */
        }
        for (int k = 0; k < 4; k++) {
            const float kx = (k % 2) ? 6.2f : -8.0f;
            const float ku = (k / 2) ? top - 2.8f : 0.0f;
            if (part_in_rect(cx, up, kx, ku, kx + 1.8f, ku + 2.8f)) {
                return k % 2 ? (int)BRASS : (int)BRASS_DK;
            }
        }
        if (part_in_rect(cx, up, -1.2f, 4.6f, 1.2f, 7.4f) || part_in_rect(cx, up, -2.8f, 5.6f, 2.8f, 6.4f)) {
            return 0xfff6e0;                                                    /* the star */
        }
        return (int)part_tone_rect(look->crate, cx, up, -8.0f, 0.0f, 8.0f, top);
    }
    return SHAPE_NO_COLOUR;
}

int jumper_paint_radius(float extension)
{
    const float total = fmaxf(12.0f + extension + 12.0f + 9.0f, 12.0f + LID_LENGTH + 2.0f);
    return (int)ceilf(fmaxf(total / 2.0f, (float)JUMPER_PAINT_SIDE)) + 4;
}

void draw_jumper_at(SDL_Renderer *renderer, const Jumper *jumper, int sx, int sy)
{
    const JumperPose pose = jumper_pose(jumper);
    const Look look = { k_crate[(unsigned)jumper->colour % (unsigned)JUMPER_COLOURS], pose.extension, pose.rattle, pose.lid, pose.knocked, pose.extension <= 0.0f };
    const int radius = jumper_paint_radius(pose.extension);
    const int centre_up = radius - 3;                       /* the box's middle is this far above the crate's bottom: its floor is 3 below the crate */
    const SDL_Rect box = { sx - radius, sy - centre_up - radius, 2 * radius + 1, 2 * radius + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, (float)jumper->colour);
    }
    shape_begin(radius);
    for (int iy = -radius; iy <= radius; iy++) {
        for (int ix = -radius; ix <= radius; ix++) {
            int depth;
            int group;
            const int colour = colour_at(&look, (float)ix + 0.5f, (float)(centre_up - iy) - 0.5f, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
            }
        }
    }
    shape_end(renderer, sx, sy - centre_up, OUTLINE, 40);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)jumper->colour, jumper->timer);
    }
}

void draw_jumpers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    const int reach = jumper_paint_radius(JUMPER_REACH_PX) + 2;
    for (int i = 0; i < MAX_JUMPERS; i++) {
        const Jumper *jumper = &game->workshop.jumpers.items[i];
        if (!jumper->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(jumper->feet.x);
        if (sx < -reach || sx > view_w + reach) {
            continue;
        }
        if (jumper->state == JUMPER_KNOCKED) {                   /* thrown away: the whole toy spins end over end about its middle (crate and spring), like a penguin */
            const float middle = (JUMPER_BOX_HEIGHT + jumper_pose(jumper).extension) / 2.0f;
            tumble_begin(sx, to_pixel(jumper->feet.y - middle), tumble_quarters(jumper->timer, jumper->fly.vel.x));
        }
        draw_jumper_at(renderer, jumper, sx, to_pixel(jumper->feet.y));
        tumble_end();
    }
}
