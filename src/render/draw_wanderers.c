/*
 * draw_wanderers.[ch] - Blizzard Pass's Bone Wanderers (see draw_wanderers.h).
 */
#include "render/draw_wanderers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/paint.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"
#include "render/skeleton_break.h"
#include "render/skeleton_heap.h"
#include "render/skeleton_parts.h"

#define OUTLINE  0x080a1c
#define MID_UP   SKELETON_MID_UP
#define RAG      0x364382           /* a rag of old indigo cloth */
#define RAG_DARK 0x222a5c
#define RAG_LIT  0x6a82c2
#define RUST     0xa6683a
#define RUST_LIT 0xe2a46c
#define IRON     0x58628a
#define FROST    0xeaf6ff

typedef struct Look {
    Skeleton bones;
    float rise;             /* 0 a heap .. 1 standing */
    SkeletonBreak broken;   /* the pieces of one that was struck */
    float swing;            /* the chain's swing, -1 .. 1 */
    float flutter;          /* how far the rags stream behind it (px) */
} Look;

/* The wanderer's colour at (x ahead of its middle, up from its feet): the iron on its wrist, the rags over the bones, then the bones. */
static int colour_at(const Look *look, float x, float up, int *depth, int *group)
{
    int piece;
    if (skeleton_break_pixel(&look->broken, x, up, &piece, depth, group)) {
        return piece;
    }
    float sink;
    int heap_colour;
    if (skeleton_heap_pixel(x, up, look->rise, &heap_colour, depth, group, &sink)) {
        return heap_colour;                                                          /* the heap, its flying pieces, or nothing: the figure is still under the bones */
    }
    const float u = up + sink;
    const float sway = skeleton_sway(&look->bones, u);
    const float bx = x - sway;
    *depth = 0;
    *group = 40;
    /* The manacle on its wrist, with a chain that has been broken, hanging and swinging. */
    const float hx = look->bones.arm_a[0];
    const float hy = look->bones.arm_a[1];
    if (part_in_ellipse(bx, u, hx - 1.0f, hy - 0.4f, 2.0f, 2.0f) && !part_in_ellipse(bx, u, hx - 1.0f, hy - 0.4f, 1.1f, 1.1f)) {
        return u > hy ? RUST_LIT : RUST;
    }
    for (int link = 0; link < 3; link++) {
        const float lx = hx - 1.0f + look->swing * (0.6f + 0.7f * (float)link);
        const float ly = hy - 3.2f - 2.3f * (float)link;
        if (part_in_ellipse(bx, u, lx, ly, link % 2 == 0 ? 1.0f : 1.5f, link % 2 == 0 ? 1.5f : 1.0f) &&
            !part_in_ellipse(bx, u, lx, ly, 0.45f, 0.45f)) {
            return link == 0 ? (int)IRON : (int)RUST;
        }
    }
    *depth = 1;
    *group = 41;
    /* The loincloth: a ragged hem of torn strips, a belt of cord, a lit edge on the right. */
    if (part_in_rect(bx, u, -3.3f, 10.0f, 3.3f, 15.8f)) {
        const int strip = (int)floorf((bx + 4.0f) * 0.9f);
        const float hem = 10.0f + (float)((strip * 5 + 3) % 4) * 1.15f + look->flutter * 0.1f;
        if (u > hem) {
            if (u > 14.8f) {
                return RAG_DARK;                                                    /* the belt */
            }
            return bx > 2.2f ? RAG_LIT : (u > 12.2f ? RAG : (strip % 2 ? RAG_DARK : RAG));
        }
    }
    /* A torn sash across the chest, from the shoulder to the hip, with a ragged tail. */
    if (part_near_stroke(bx, u, -4.2f, 24.8f, 3.6f, 15.6f, 1.05f)) {
        const bool torn = ((int)floorf(bx * 2.0f + u) % 5) == 0 && u < 17.0f;
        if (!torn) {
            return bx > 0.0f ? RAG_LIT : (u > 20.0f ? RAG : RAG_DARK);
        }
    }
    /* A ragged scarf streaming behind the neck. */
    *depth = 9;
    *group = 42;
    for (int strip = 0; strip < 2; strip++) {
        const float y0 = 27.2f - (float)strip * 2.0f;
        const float length = 6.2f + look->flutter * (1.0f + 0.4f * (float)strip);
        const float x1 = -1.4f - length;
        const float y1 = y0 - 3.2f - (float)strip * 0.6f + look->swing * 0.6f;
        const float along = clampf((-1.4f - bx) / (length > 0.1f ? length : 0.1f), 0.0f, 1.0f);
        const float yc = y0 + (y1 - y0) * along + 0.9f * sinf(along * 6.0f + (float)strip);
        const float width = 1.7f * (1.0f - along * 0.6f);
        if (bx < -1.2f && bx > x1 && fabsf(u - yc) < width) {
            const bool torn = along > 0.6f && ((int)floorf(bx * 2.0f) & 1);
            if (!torn) {
                return u > yc ? RAG_LIT : (along > 0.5f ? RAG_DARK : RAG);
            }
        }
    }
    *depth = 2;
    const int bone = skeleton_bone_at(&look->bones, x, u, 2, depth, group);
    if (bone != SHAPE_NO_COLOUR && u > 33.0f && u < 36.0f && hash2((int)floorf(x), (int)floorf(u), 0x57a2) % 5u == 0u) {
        return FROST;                                                               /* frost on the crown of the skull */
    }
    return bone;
}

void draw_wanderer_at(SDL_Renderer *renderer, const Wanderer *wanderer, int sx, int sy)
{
    const WandererPose pose = wanderer_pose(wanderer);
    Look look = { .rise = pose.rise };
    skeleton_break_begin(&look.broken, BREAK_WANDERER, pose.fall, (uint32_t)wanderer->home_x);
    look.bones.lean = 2.6f + pose.lean * 1.4f;                                      /* hunched forward, rocking as it shuffles */
    look.bones.step = wanderer->state == WANDERER_WALKING ? sinf(wanderer->walk_distance * 3.14159265f / WANDERER_STEP_PX) : 0.0f;
    look.bones.jaw = wanderer->chasing ? 1.0f : 0.5f;
    look.bones.glow = 0x7fe8ff;                                                      /* a cold flicker in the sockets once it has seen him */
    look.bones.glow_amount = wanderer->chasing ? 0.95f : 0.4f;
    look.bones.arm_a[0] = 11.5f;                                                     /* one arm out in front, reaching; the near one hangs, clear of the ribs */
    look.bones.arm_a[1] = 21.5f - pose.lean * 0.6f;
    look.bones.arm_b[0] = -3.2f;
    look.bones.arm_b[1] = 14.6f + pose.lean * 0.6f;
    look.swing = sinf(wanderer->walk_distance * 0.5f + 1.0f) * (wanderer->state == WANDERER_WALKING ? 1.0f : 0.3f);
    look.flutter = 1.5f + 1.5f * (wanderer->chasing ? 1.0f : 0.0f);
    const int dir = pose.facing;
    const SDL_Rect box = { sx - SKELETON_RADIUS, sy - MID_UP - SKELETON_RADIUS, 2 * SKELETON_RADIUS + 1, 2 * SKELETON_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, wanderer->walk_distance);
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
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 70);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)(wanderer->facing + 7), wanderer->walk_distance);
    }
}

void draw_wanderer_field(SDL_Renderer *renderer, const WandererField *field, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_WANDERERS; i++) {
        const Wanderer *wanderer = &field->items[i];
        if (!wanderer->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(wanderer->body.pos.x + wanderer->body.size.x / 2.0f);
        if (sx < -SKELETON_RADIUS - 2 || sx > view_w + SKELETON_RADIUS + 2) {
            continue;
        }
        draw_wanderer_at(renderer, wanderer, sx, to_pixel(wanderer->body.pos.y + wanderer->body.size.y));
    }
}

void draw_wanderers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    draw_wanderer_field(renderer, &game->pass.wanderers, origin_x, view_w);
}
