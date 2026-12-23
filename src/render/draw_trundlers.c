/*
 * draw_trundlers.[ch] - The Elf Workshop's Tin Soldier Trundlers (see draw_trundlers.h).
 */
#include "render/draw_trundlers.h"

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
#define MID_UP    8             /* the box's middle is this far above the feet */

static const uint32_t k_coat[TRUNDLER_COATS] = { 0xd0303a, 0x2c5cc0, 0x2c9a48, 0xe0b028, 0x8a44c0, 0xe87a1c };
#define BRASS     0xf0c050
#define TROUSERS  0xf2ead8
#define BOOT      0x2a1a1a
#define SKIN      0xf0c090
#define SHAKO     0x2a2230
#define STOCK     0x8a5a2c
#define STEEL     0xd8dce8

typedef struct Look {
    uint32_t coat;
    float lean;
    float step;             /* -1 .. 1: which foot is up */
    float key;              /* 0 .. 1: the key's turn */
} Look;

/* The colour of the soldier standing upright at (x, up), x ahead of the middle: the first part that is there, front to back. */
static int colour_at(const Look *look, float x, float up, int *depth, int *group)
{
    const float sway = look->lean * 0.9f * (up / TRUNDLER_HEIGHT);           /* the march rocks the upper body */
    const float bx = x - sway;
    *depth = 0;
    *group = 4;
    /* The white glove of its near hand, on the rifle. */
    if (part_in_ellipse(bx, up, 3.6f, 7.4f, 1.2f, 1.2f)) {
        *group = 5;
        return 0xfffaf0;
    }
    /* The rifle, carried at the shoulder: a stock, a barrel and a bayonet that pokes above the hat. */
    if (part_near_stroke(bx, up, 3.5f, 6.5f, 6.0f, 15.5f, 0.6f)) {
        return up > 14.0f ? (int)STEEL : (up > 11.0f ? (int)0x6a6a7a : (int)STOCK);
    }
    *depth = 1;
    *group = 5;
    /* The near arm, from a shoulder in the middle of its chest, bent forward to the rifle. */
    if (part_near_stroke(bx, up, -0.4f, 10.4f, 0.6f, 8.0f, 0.95f) || part_near_stroke(bx, up, 0.6f, 8.0f, 3.2f, 7.5f, 0.85f)) {
        return (int)part_tone_rect(look->coat, bx, up, -1.4f, 7.0f, 2.8f, 11.4f);
    }
    *depth = 2;
    *group = 1;
    /* The shako: a tall black cylinder with a brass plate and a red plume. */
    if (part_in_ellipse(bx, up, 0.2f, 17.0f, 0.8f, 0.8f)) {
        return 0xe83a48;
    }
    if (part_in_rect(bx, up, -2.6f, 14.2f, 2.6f, 16.6f)) {
        if (part_in_rect(bx, up, 0.6f, 14.9f, 1.8f, 16.0f)) {
            return BRASS;
        }
        return (int)part_tone_rect(SHAKO, bx, up, -2.6f, 14.2f, 2.6f, 16.6f);
    }
    *depth = 3;
    *group = 2;
    /* The face: round, rosy, a scowling brow over red eyes, a moustache. */
    if (part_in_ellipse(bx, up, 0.2f, 12.4f, 2.5f, 2.3f)) {
        if (part_in_rect(bx, up, 0.7f, 12.7f, 1.7f, 13.6f)) {
            return up > 13.2f ? 0x2a1418 : 0xe83030;                         /* a brow and an eye */
        }
        if (part_in_rect(bx, up, -0.3f, 11.0f, 2.2f, 11.6f)) {
            return 0x5a3a28;                                                    /* the moustache */
        }
        if (part_in_rect(bx, up, -1.4f, 11.4f, -0.6f, 12.2f)) {
            return 0xe8886a;                                                    /* a rosy cheek */
        }
        return (int)part_tone(SKIN, bx, up, 0.2f, 12.4f, 2.5f, 2.3f);
    }
    *depth = 4;
    *group = 0;
    /* The coat: buttons, a white cross-belt, a gold belt; the key at its back. */
    if (part_in_rect(bx, up, -3.6f, 5.6f, 3.6f, 11.6f)) {
        if (part_in_rect(bx, up, 1.6f, 6.0f, 2.2f, 11.2f) && ((int)floorf(up) & 1) == 0) {
            return BRASS;                                                       /* two columns of buttons would be too many: one */
        }
        if (part_near_stroke(bx, up, -3.4f, 11.2f, 3.0f, 7.2f, 0.7f)) {
            return up > 9.2f ? 0xfffaf0 : 0xdcd4c4;                             /* the cross-belt */
        }
        if (up < 7.2f) {
            return up < 6.4f ? 0xb88a2a : BRASS;                                /* the belt */
        }
        return (int)part_tone_rect(look->coat, bx, up, -3.6f, 5.6f, 3.6f, 11.6f);
    }
    *depth = 5;
    *group = 6;
    if (look->key > 0.5f ? part_in_rect(bx, up, -5.6f, 7.2f, -3.6f, 11.4f) && (part_in_rect(bx, up, -5.6f, 8.0f, -4.6f, 10.6f) == false)
                         : part_in_rect(bx, up, -6.4f, 8.6f, -3.6f, 9.6f)) {
        return BRASS;
    }
    *depth = 6;
    *group = 3;
    /* The legs: white trousers and black boots; the one that steps is lifted. */
    for (int leg = 0; leg < 2; leg++) {
        const float x0 = leg == 0 ? -2.6f : 0.4f;
        const float lift = (leg == 0 ? look->step > 0.3f : look->step < -0.3f) ? 1.4f : 0.0f;
        const float ahead = lift > 0.0f ? 0.8f : 0.0f;
        if (part_in_rect(bx, up, x0 + ahead, 0.0f + lift, x0 + 2.2f + ahead, 2.0f + lift)) {
            return BOOT;
        }
        if (part_in_rect(bx, up, x0 + ahead, 2.0f + lift, x0 + 2.2f + ahead, 5.8f)) {
            return (int)part_tone_rect(TROUSERS, bx, up, x0, 2.0f, x0 + 2.2f, 5.8f);
        }
    }
    return SHAPE_NO_COLOUR;
}

void draw_trundler_at(SDL_Renderer *renderer, const Trundler *trundler, int sx, int sy)
{
    const TrundlerPose pose = trundler_pose(trundler);
    const Look look = { k_coat[(unsigned)trundler->coat % (unsigned)TRUNDLER_COATS], pose.lean,
                        sinf(trundler->walk_distance * 3.14159265f / TRUNDLER_STEP_PX), pose.key };
    const int dir = trundler->facing;
    const SDL_Rect box = { sx - TRUNDLER_RADIUS, sy - MID_UP - TRUNDLER_RADIUS, 2 * TRUNDLER_RADIUS + 1, 2 * TRUNDLER_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, trundler->walk_distance);
    }
    shape_begin(TRUNDLER_RADIUS);
    for (int iy = -TRUNDLER_RADIUS; iy <= TRUNDLER_RADIUS; iy++) {
        for (int ix = -TRUNDLER_RADIUS; ix <= TRUNDLER_RADIUS; ix++) {
            const float a = ((float)ix + 0.5f) * (float)dir;            /* ahead of the feet */
            const float u = (float)(MID_UP - iy) - 0.5f;                /* above the floor */
            int depth;
            int group;
            const int colour = colour_at(&look, a, u, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
                if (group == 5 && part_in_ellipse(a - pose.lean * 0.9f * (u / TRUNDLER_HEIGHT), u, -1.5f, 9.4f, 1.3f, 1.3f)) {
                    shape_joint(ix, iy, group);                                     /* its shoulder */
                }
            }
        }
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 40);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)trundler->coat, trundler->walk_distance);
    }
}

void draw_trundlers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        const Trundler *trundler = &game->workshop.trundlers.items[i];
        if (!trundler->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(trundler->body.pos.x + trundler->body.size.x / 2.0f);
        if (sx < -TRUNDLER_RADIUS - 2 || sx > view_w + TRUNDLER_RADIUS + 2) {
            continue;
        }
        if (trundler->state == TRUNDLER_FLUNG) {                 /* thrown away: spinning end over end about its middle, like a penguin */
            tumble_begin(sx, to_pixel(trundler->body.pos.y + trundler->body.size.y / 2.0f), tumble_quarters(trundler->timer, trundler->body.vel.x));
        }
        draw_trundler_at(renderer, trundler, sx, to_pixel(trundler->body.pos.y + trundler->body.size.y));
        tumble_end();
    }
}
