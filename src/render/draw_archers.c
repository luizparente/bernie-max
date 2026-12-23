/*
 * draw_archers.[ch] - Blizzard Pass's Bone Archers (see draw_archers.h).
 */
#include "render/draw_archers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/draw_wanderers.h"
#include "render/frost.h"
#include "render/paint.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"
#include "render/skeleton_break.h"
#include "render/skeleton_parts.h"

#define OUTLINE   0x080a1c
#define TEAL      0x62f0e0
#define TEAL_HOT  0xd8fff8
#define MID_UP    SKELETON_MID_UP
#define HOOD      0x1e2a60
#define HOOD_DARK 0x111a42
#define HOOD_LIT  0x4a5fa8
#define VOID      0x07081a
#define WOOD      0x8a5a34
#define WOOD_LIT  0xc08a56
#define WOOD_DARK 0x4a2e1c
#define LEATHER   0x4a3426
#define LEATHER_LIT 0x7a5a40
#define STRING    0xe6e0cc
#define STEEL     0xcfd8f0
#define FEATHER   0xe9e4d2

typedef struct Look {
    Skeleton bones;
    SkeletonBreak broken;   /* the pieces of one that was struck */
    float pull;             /* x of the string's middle (ahead of the feet) */
    float draw;
    float flutter;          /* how far the hood's tail and the mantle stream behind it */
} Look;

/* The bow's three points: its upper tip, its grip, its lower tip. */
#define BOW_TOP_X 8.6f
#define BOW_TOP_UP 33.8f
#define BOW_GRIP_X 11.8f
#define BOW_GRIP_UP 24.2f
#define BOW_LOW_X 8.6f
#define BOW_LOW_UP 14.6f

static int bow_and_arrow(const Look *look, float x, float up)
{
    /* The arrow, nocked while it draws: a shaft, a steel head, three feathers at the nock. */
    if (look->draw > 0.1f && part_in_rect(x, up, look->pull, BOW_GRIP_UP - 0.5f, 14.4f, BOW_GRIP_UP + 0.5f)) {
        if (x > 12.4f) {
            return up > BOW_GRIP_UP ? (int)TEAL_HOT : (int)STEEL;
        }
        return x < look->pull + 2.6f ? (up > BOW_GRIP_UP ? (int)FEATHER : (int)BONE_SHADE) : (int)WOOD_LIT;
    }
    /* The bow: a stave bowed away from him with a wrapped grip and horn tips. */
    if (part_near_stroke(x, up, BOW_TOP_X, BOW_TOP_UP, BOW_GRIP_X, BOW_GRIP_UP, 0.75f) || part_near_stroke(x, up, BOW_GRIP_X, BOW_GRIP_UP, BOW_LOW_X, BOW_LOW_UP, 0.75f)) {
        if (up > BOW_GRIP_UP - 1.8f && up < BOW_GRIP_UP + 1.8f) {
            return LEATHER_LIT;                                                       /* the grip's wrap */
        }
        return up > BOW_GRIP_UP + 4.0f ? (x > BOW_GRIP_X - 1.0f ? (int)WOOD_LIT : (int)WOOD) : (up < BOW_GRIP_UP - 4.0f ? (int)WOOD_DARK : (int)WOOD);
    }
    if (part_in_ellipse(x, up, BOW_TOP_X - 0.2f, BOW_TOP_UP + 0.4f, 0.9f, 0.9f) || part_in_ellipse(x, up, BOW_LOW_X - 0.2f, BOW_LOW_UP - 0.4f, 0.9f, 0.9f)) {
        return BONE_LIT;                                                              /* horn nocks */
    }
    if (part_near_stroke(x, up, BOW_TOP_X, BOW_TOP_UP, look->pull, BOW_GRIP_UP, 0.28f) || part_near_stroke(x, up, look->pull, BOW_GRIP_UP, BOW_LOW_X, BOW_LOW_UP, 0.28f)) {
        return STRING;
    }
    return SHAPE_NO_COLOUR;
}

/* The deep hood: a cowl over the skull whose opening is a void with a burning eye in it, the teeth and the jaw showing under its lip, a tail that streams behind. */
static int hood_at(const Look *look, float x, float up)
{
    float sx;
    float sy;
    skeleton_skull(&look->bones, &sx, &sy);
    sx = floorf(sx + 0.5f);
    const float dx = x - sx;
    const float dy = up - sy;
    const bool cowl = part_in_ellipse(x, up, sx - 0.8f, sy + 1.8f, 6.8f, 6.6f) && (dy > -2.6f || dx < -1.4f);
    const bool face = part_in_ellipse(x, up, sx + 3.4f, sy - 0.4f, 3.2f, 3.4f) && dx > 0.8f;
    if (face) {
        const float ex = (dx - 3.0f) / 1.5f;
        const float ey = (dy + 0.7f) / 1.0f;
        if (ex * ex + ey * ey <= 1.0f) {                                              /* the eye: a burning point in the dark */
            return (int)rgb_mix(TEAL, TEAL_HOT, (int)(look->bones.glow_amount * 255.0f));
        }
        if (ex * ex + ey * ey <= 3.6f && look->bones.glow_amount > 0.2f) {
            return (int)rgb_mix(VOID, TEAL, (int)(look->bones.glow_amount * 120.0f)); /* its glow on the hollow round it */
        }
        return VOID;
    }
    if (cowl) {
        if (dx > 2.2f && dy > 0.4f && dy < 2.6f) {
            return HOOD_LIT;                                                          /* the lit lip of the hood over the brow */
        }
        return dy > 3.4f ? (dx > 0.0f ? (int)HOOD_LIT : (int)HOOD) : (dy < -1.6f || dx < -3.6f ? (int)HOOD_DARK : (int)HOOD);
    }
    /* The tail of the hood: a point that streams out behind, ragged at its end. */
    const float tail = 5.0f + look->flutter * 1.4f;
    const float along = clampf((-dx - 4.4f) / tail, 0.0f, 1.0f);
    const float yc = sy + 4.4f - along * 2.4f + 0.9f * sinf(along * 5.0f);
    if (dx < -4.4f && dx > -4.4f - tail && fabsf(up - yc) < 2.2f * (1.0f - along * 0.9f)) {
        return up > yc ? (int)HOOD_LIT : (int)HOOD;
    }
    return SHAPE_NO_COLOUR;
}

/* The quiver on its back, three arrows in it, a strap across the chest, and the ragged mantle. */
static int gear_at(const Look *look, float x, float up)
{
    const float bx = x - skeleton_sway(&look->bones, up);
    if (part_near_stroke(bx, up, -5.6f, 15.0f, -3.9f, 27.0f, 1.25f)) {
        const float t = (up - 15.0f) / 12.0f;
        return up > 26.0f ? (int)LEATHER_LIT : (bx > -4.0f + t * 1.0f ? (int)LEATHER_LIT : (int)LEATHER);
    }
    for (int a = 0; a < 3; a++) {                                                     /* three shafts with feathers sticking up out of it */
        const float tx = -3.3f - (float)a * 1.2f;
        const float tu = 29.0f + (float)((a * 2) % 3) * 1.0f;
        if (part_near_stroke(bx, up, tx - 0.6f, 26.6f, tx - 0.2f - (float)a * 0.4f, tu, 0.32f)) {
            return up > tu - 1.6f ? (a == 1 ? (int)TEAL : (int)FEATHER) : (int)WOOD_LIT;
        }
    }
    if (part_near_stroke(bx, up, -3.6f, 27.0f, 3.4f, 18.6f, 0.5f)) {
        return LEATHER;                                                               /* the strap */
    }
    return SHAPE_NO_COLOUR;
}

static int mantle_at(const Look *look, float x, float up)
{
    if (up > 6.0f && up < 27.4f) {
        const float hang = (27.4f - up) / 21.4f;
        const float centre = skeleton_sway(&look->bones, up) - 3.4f - look->flutter * hang * hang * 1.6f;
        const float half = 2.2f + hang * 2.0f;
        const int tongue = (int)floorf((x - centre + 8.0f) * 0.8f);
        const float hem = 6.0f + (float)((tongue * 5 + 1) % 4) * 1.4f;
        if (x > centre - half && x < centre + half && up > hem) {
            return x > centre + half - 1.1f ? (int)HOOD_LIT : (up > 19.0f ? (int)HOOD : (int)HOOD_DARK);
        }
    }
    return SHAPE_NO_COLOUR;
}

static int colour_at(const Look *look, float x, float up, int *depth, int *group)
{
    int piece;
    if (skeleton_break_pixel(&look->broken, x, up, &piece, depth, group)) {
        return piece;
    }
    *depth = 0;
    *group = 60;
    int colour = bow_and_arrow(look, x, up);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    *depth = 1;
    *group = 61;
    colour = hood_at(look, x, up);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    colour = skeleton_bone_at(&look->bones, x, up, 2, depth, group);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    *depth = 8;
    *group = 62;
    colour = gear_at(look, x, up);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    *depth = 9;
    *group = 63;
    return mantle_at(look, x, up);
}

void draw_archer_at(SDL_Renderer *renderer, const Archer *archer, int sx, int sy)
{
    const ArcherPose pose = archer_pose(archer);
    Look look = { .draw = pose.draw };
    skeleton_break_begin(&look.broken, BREAK_ARCHER, pose.fall, (uint32_t)archer->feet.x);
    look.bones.lean = 0.9f - pose.kick * 1.8f + pose.draw * 0.8f;
    look.bones.step = 0.0f;
    look.bones.jaw = pose.draw * 0.5f;
    look.bones.glow = TEAL;
    look.bones.glow_amount = 0.25f + 0.75f * pose.glow;                               /* a banked ember, burning when it draws */
    look.pull = BOW_GRIP_X - 1.0f - pose.draw * 7.4f;
    look.bones.arm_a[0] = BOW_GRIP_X - 1.0f;                                          /* the bow arm straight out */
    look.bones.arm_a[1] = BOW_GRIP_UP;
    const float to_string = clampf(pose.draw * 3.0f, 0.0f, 1.0f);                     /* the near hand hangs until it takes the string */
    look.bones.arm_b[0] = -3.2f + (look.pull + 0.4f + 3.2f) * to_string;
    look.bones.arm_b[1] = 14.8f + (BOW_GRIP_UP - 0.2f - 14.8f) * to_string;
    look.flutter = 1.0f + 0.5f * pose.kick;
    const int dir = pose.facing;
    const SDL_Rect box = { sx - SKELETON_RADIUS, sy - MID_UP - SKELETON_RADIUS, 2 * SKELETON_RADIUS + 1, 2 * SKELETON_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, archer->timer);
    }
    shape_begin(SKELETON_RADIUS);
    for (int iy = -SKELETON_RADIUS; iy <= SKELETON_RADIUS; iy++) {
        for (int ix = -SKELETON_RADIUS; ix <= SKELETON_RADIUS; ix++) {
            const float a = ((float)ix + 0.5f) * (float)dir;
            const float u = (float)(MID_UP - iy) - 0.5f;
            int depth;
            int group;
            const int colour = skeleton_break_tint(&look.broken, colour_at(&look, a, u, &depth, &group));
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
                if (skeleton_joint_at(&look.bones, a, u, group)) {
                    shape_joint(ix, iy, group);
                }
            }
        }
    }
    shape_end(renderer, sx, sy - MID_UP, rgb_mix(OUTLINE, TEAL, (int)(pose.glow * pose.glow * 110.0f)), 70);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)(archer->facing + 13), archer->timer);
    }
}

/* A line of pixels from (x0, y0) to (x1, y1). */
static void pixel_line(SDL_Renderer *renderer, uint32_t rgb, int x0, int y0, int x1, int y1)
{
    const int steps = (abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0)) + 1;
    for (int i = 0; i <= steps; i++) {
        const float t = (float)i / (float)steps;
        fill_square(renderer, rgb, x0 + (int)floorf((float)(x1 - x0) * t + 0.5f), y0 + (int)floorf((float)(y1 - y0) * t + 0.5f), 1);
    }
}

void draw_arrow_at(SDL_Renderer *renderer, int sx, int sy, float vx, float vy)
{
    const float speed = sqrtf(vx * vx + vy * vy);
    const float ux = speed > 0.001f ? vx / speed : 1.0f;
    const float uy = speed > 0.001f ? vy / speed : 0.0f;
    const int tx = sx - (int)floorf(ux * ARROW_LENGTH_PX + 0.5f);
    const int ty = sy - (int)floorf(uy * ARROW_LENGTH_PX + 0.5f);
    pixel_line(renderer, OUTLINE, tx - 1, ty, sx + 1, sy);                        /* a dark edge so it reads on snow and on sky */
    pixel_line(renderer, WOOD_LIT, tx, ty, sx, sy);
    fill_square(renderer, STEEL, sx, sy, 1);
    fill_square(renderer, STEEL, sx - (int)floorf(ux + 0.5f), sy - (int)floorf(uy + 0.5f), 1);
    fill_square(renderer, FEATHER, tx, ty, 1);
    fill_square(renderer, FEATHER, tx + (int)floorf(ux * 1.0f + 0.5f), ty + (int)floorf(uy * 1.0f + 0.5f) - 1, 1);
}

void draw_archers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    const ArcherField *field = &game->pass.archers;
    for (int i = 0; i < MAX_STUCK_ARROWS; i++) {                                    /* the arrows that missed: scenery, in the snow */
        const StuckArrow *stuck = &field->stuck[i];
        if (stuck->active) {
            draw_arrow_at(renderer, origin_x + to_pixel(stuck->pos.x), to_pixel(stuck->pos.y), cosf(stuck->angle), sinf(stuck->angle));     /* (whole till it splinters: fx_pass) */
        }
    }
    for (int i = 0; i < MAX_ARCHERS; i++) {
        const Archer *archer = &field->items[i];
        if (!archer->active) {
            continue;
        }
        const Vec2 feet = archer->feet;
        const int sx = origin_x + to_pixel(feet.x);
        if (sx < -SKELETON_RADIUS - 2 || sx > view_w + SKELETON_RADIUS + 2) {
            continue;
        }
        draw_archer_at(renderer, archer, sx, to_pixel(feet.y));
    }
    for (int i = 0; i < MAX_ARROWS; i++) {
        const Arrow *arrow = &field->arrows[i];
        if (arrow->active) {
            draw_arrow_at(renderer, origin_x + to_pixel(arrow->pos.x), to_pixel(arrow->pos.y), arrow->vel.x, arrow->vel.y);
        }
    }
}
