/*
 * draw_swoopers.[ch] - Abandoned Mine's Gravebat Swoopers (see draw_swoopers.h).
 */
#include "render/draw_swoopers.h"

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

#define OUTLINE   0x0a0b12
#define ASH       0x9a9cac      /* the grave-pale fur */
#define ASH_DARK  0x686a7c
#define BONE      0xd8d6c8
#define MEMBRANE  0x4a4c62
#define MEMBRANE_LIT 0x6e7090
#define SOCKET    0x14151e
#define EYE_GOLD  0xffd24a
#define EYE_HOT   0xfff8c8

typedef struct Look {
    float wings;            /* 0 folded .. 1 down-stroke */
    float eyes;
    float tilt;             /* radians: nose down is positive */
    bool hanging;
} Look;

/* Is (x, up) inside the triangle a-b-c? */
static bool in_triangle(float x, float up, float ax, float ay, float bx, float by, float cx, float cy)
{
    const float d1 = (x - bx) * (ay - by) - (ax - bx) * (up - by);
    const float d2 = (x - cx) * (by - cy) - (bx - cx) * (up - cy);
    const float d3 = (x - ax) * (cy - ay) - (cx - ax) * (up - ay);
    const bool neg = d1 < 0.0f || d2 < 0.0f || d3 < 0.0f;
    const bool pos = d1 > 0.0f || d2 > 0.0f || d3 > 0.0f;
    return !(neg && pos);
}

static int eye_colour(const Look *look, float x, float up, float ex, float ey, int *depth, int *group)
{
    *depth = 0;
    *group = 0;
    if (look->eyes > 0.6f && part_in_ellipse(x, up, ex, ey, 1.15f, 1.0f)) {
        return part_in_ellipse(x, up, ex + 0.2f, ey, 0.5f, 0.5f) ? EYE_HOT : EYE_GOLD;
    }
    if (look->eyes > 0.0f && part_in_ellipse(x, up, ex, ey, 0.7f, 0.6f)) {
        return EYE_GOLD;                                                          /* the dim half of the flash: a pinprick */
    }
    if (part_in_ellipse(x, up, ex, ey, 1.4f, 1.3f)) {
        return SOCKET;                                                            /* the hollow */
    }
    return SHAPE_NO_COLOUR;
}

/* The flying bat at (x, up) in its own frame (x ahead of the middle, up from the middle), already turned by the tilt. */
static int colour_flying(const Look *look, float x, float up, int *depth, int *group)
{
    const float flap = look->wings * 2.0f - 1.0f;                                 /* -1 up .. +1 down */
    const float far_tip_up = -flap * 7.5f + 0.5f;
    int colour = eye_colour(look, x, up, 4.6f, 1.6f, depth, group);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    *depth = 1;
    *group = 1;
    /* The ears: tall, hollow, thin. */
    if (part_near_stroke(x, up, 2.8f, 3.4f, 1.8f, 8.0f, 0.8f) || part_near_stroke(x, up, 4.6f, 3.4f, 6.4f, 7.6f, 0.7f)) {
        return up > 6.0f ? BONE : ASH;
    }
    *depth = 2;
    *group = 2;
    /* The face: a pale skull with a snub muzzle and a row of needle teeth. */
    if (part_in_ellipse(x, up, 4.0f, 1.6f, 3.2f, 2.8f) || part_in_ellipse(x, up, 6.4f, 0.4f, 1.8f, 1.2f)) {
        if (part_in_rect(x, up, 5.0f, -0.6f, 8.0f, 0.0f) && (((int)floorf(x * 2.0f)) & 1) == 0) {
            return BONE;
        }
        return (int)part_tone(ASH, x, up, 4.0f, 1.6f, 3.2f, 2.8f);
    }
    *depth = 3;
    *group = 3;
    /* The near wing: an arm and three fanned finger bones, a membrane stretched between them. Up-stroke tips high, down-stroke low. */
    const float e = -flap * 1.05f;                                                 /* the wing's elevation above level, radians */
    static const float k_len[3] = { 12.0f, 10.0f, 7.5f };
    static const float k_delta[3] = { 0.30f, -0.05f, -0.45f };
    float tx[3];
    float ty[3];
    for (int i = 0; i < 3; i++) {
        tx[i] = -k_len[i] * cosf(e + k_delta[i]);
        ty[i] = 1.2f + k_len[i] * sinf(e + k_delta[i]);
    }
    for (int i = 0; i < 3; i++) {
        if (part_near_stroke(x, up, 0.2f, 1.2f, tx[i], ty[i], 0.55f)) {
            return BONE;
        }
    }
    if (in_triangle(x, up, 0.2f, 1.2f, tx[0], ty[0], tx[1], ty[1]) || in_triangle(x, up, 0.2f, 1.2f, tx[1], ty[1], tx[2], ty[2]) ||
        in_triangle(x, up, 0.2f, 1.2f, tx[2], ty[2], -3.8f, -1.6f)) {
        return up > 1.0f ? MEMBRANE_LIT : MEMBRANE;
    }
    *depth = 4;
    *group = 4;
    /* The body: a short furred barrel. */
    if (part_in_ellipse(x, up, -0.6f, 0.0f, 3.2f, 3.6f)) {
        return (int)part_tone(ASH, x, up, -0.6f, 0.0f, 3.2f, 3.6f);
    }
    if (part_near_stroke(x, up, -2.8f, -2.0f, -4.4f, -3.4f, 0.8f)) {
        return ASH_DARK;                                                          /* the tail's stub, and a foot curled under */
    }
    *depth = 5;
    *group = 5;
    /* The far wing, a little behind and darker. */
    if (in_triangle(x, up, 0.6f, 1.4f, -1.4f, far_tip_up, -7.5f, far_tip_up * 0.8f) || part_near_stroke(x, up, 0.4f, 1.4f, -1.4f, far_tip_up, 0.5f)) {
        return ASH_DARK - 0x101018;
    }
    return SHAPE_NO_COLOUR;
}

/* The sleeping bat hanging from the roof at up = 12: the shroud of its wings, its small head under it, claws on the roof. */
static int colour_hanging(const Look *look, float x, float up, int *depth, int *group)
{
    /* In this frame the roof is at the top of the box (up = 6 from the middle) and the bat hangs down from it. */
    int colour = eye_colour(look, x, up, 1.4f, -3.4f, depth, group);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    *depth = 1;
    *group = 1;
    /* The ears hang down on either side of the face: thin and hollow. */
    if (part_near_stroke(x, up, -0.6f, -2.0f, -1.6f, -5.6f, 0.7f) || part_near_stroke(x, up, 2.6f, -2.2f, 3.8f, -5.4f, 0.65f)) {
        return up < -4.0f ? BONE : ASH;
    }
    *depth = 2;
    *group = 2;
    if (part_in_ellipse(x, up, 1.2f, -2.8f, 2.8f, 2.3f)) {                         /* the skull face, snub nose down */
        return (int)part_tone(ASH, x, up, 1.2f, -2.8f, 2.8f, 2.3f);
    }
    *depth = 3;
    *group = 3;
    /* The shroud: both wings folded round it, with the bones showing as ribs under the membrane. */
    if (part_in_ellipse(x, up, 0.0f, 1.2f, 4.1f, 4.7f) || part_in_rect(x, up, -2.6f, 4.0f, 2.6f, 6.0f)) {
        if (part_near_stroke(x, up, -2.4f, 5.0f, -1.0f, -1.2f, 0.45f) || part_near_stroke(x, up, 2.2f, 5.0f, 1.2f, -1.0f, 0.4f)) {
            return BONE;
        }
        return (int)part_tone(MEMBRANE, x, up, 0.0f, 1.2f, 4.1f, 4.7f) + (up > 1.0f ? 0x0a0a10 : 0);
    }
    *depth = 4;
    *group = 4;
    if (part_in_rect(x, up, -2.4f, 5.6f, -1.2f, 6.4f) || part_in_rect(x, up, 1.2f, 5.6f, 2.4f, 6.4f)) {
        return BONE;                                                                /* the claws that hold the roof */
    }
    return SHAPE_NO_COLOUR;
}

void draw_swooper_at(SDL_Renderer *renderer, const Swooper *swooper, int sx, int sy)
{
    const SwooperPose pose = swooper_pose(swooper);
    const Look look = { pose.wings, pose.eyes, pose.tilt * 0.45f, pose.upside_down };
    const int dir = swooper->facing;
    const SDL_Rect box = { sx - SWOOPER_RADIUS, sy - SWOOPER_RADIUS, 2 * SWOOPER_RADIUS + 1, 2 * SWOOPER_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, swooper->flap_phase);
    }
    const float c = cosf(look.tilt);
    const float s = sinf(look.tilt);
    shape_begin(SWOOPER_RADIUS);
    for (int iy = -SWOOPER_RADIUS; iy <= SWOOPER_RADIUS; iy++) {
        for (int ix = -SWOOPER_RADIUS; ix <= SWOOPER_RADIUS; ix++) {
            const float a = ((float)ix + 0.5f) * (float)dir;
            const float u = -((float)iy + 0.5f);
            const float ra = look.hanging ? a : a * c - u * s * -1.0f;               /* turned by the tilt: nose down is positive */
            const float ru = look.hanging ? u : u * c + a * s * -1.0f;
            int depth;
            int group;
            const int colour = look.hanging ? colour_hanging(&look, ra, ru, &depth, &group) : colour_flying(&look, ra, ru, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
                if (!look.hanging && group == 3 && part_in_ellipse(ra, ru, 0.2f, 1.2f, 2.4f, 2.4f)) {
                    shape_joint(ix, iy, group);                                     /* the wing's shoulder */
                }
            }
        }
    }
    shape_end(renderer, sx, sy, OUTLINE, 60);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, 7u, swooper->flap_phase);
    }
}

void draw_swoopers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        const Swooper *swooper = &game->mine.swoopers.items[i];
        if (!swooper->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(swooper->body.pos.x + swooper->body.size.x / 2.0f);
        if (sx < -SWOOPER_RADIUS - 2 || sx > view_w + SWOOPER_RADIUS + 2) {
            continue;
        }
        const int sy = to_pixel(swooper->body.pos.y + swooper->body.size.y / 2.0f);
        if (swooper->state == SWOOPER_FLUNG) {
            tumble_begin(sx, sy, tumble_quarters(swooper->timer, swooper->body.vel.x));
        }
        draw_swooper_at(renderer, swooper, sx, sy);
        tumble_end();
    }
}
