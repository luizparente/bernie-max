/*
 * draw_chuggers.[ch] - The Elf Workshop's Choo-Choo Chuggers (see draw_chuggers.h).
 */
#include "render/draw_chuggers.h"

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

#define OUTLINE  0x1c0e12
#define COBALT   0x2c5cc0
#define CAB      0xd0303a
#define ROOF     0xf0b428
#define IRON     0x3c3448
#define BLACK    0x2a2230
#define BRASS    0xf0c050
#define STEEL    0xd8dce8
#define WHEEL_R  3.4f
#define MID_UP   10             /* the box's middle is this far above the wheels' bottom */

static const float k_wheel_x[3] = { -10.0f, -0.5f, 8.5f };

typedef struct Look {
    float wheels;
    bool lamp;              /* the headlamp is lit */
} Look;

/* The locomotive standing upright, facing right, at (x, up): x from the middle, up from the rail. The first part there, front to back. */
static int colour_at(const Look *look, float x, float up, int *depth, int *group)
{
    *depth = 0;
    *group = 0;
    /* The cowcatcher: a grille and three steel spikes with red points, reaching out in front. */
    for (int k = 0; k < 3; k++) {
        const float u = 2.0f + 2.7f * (float)k;
        if (part_near_stroke(x, up, 11.6f, u, 15.4f, u, 0.75f)) {
            return x > 13.6f ? 0xe83030 : (int)STEEL;
        }
    }
    if (part_in_rect(x, up, 11.0f, 0.8f, 12.4f, 8.6f)) {
        return (int)part_tone_rect(0x8a8aa0, x, up, 11.0f, 0.8f, 12.4f, 8.6f);
    }
    *depth = 1;
    *group = 1;
    /* The wheels, red-rimmed, with spokes that turn, and the connecting rod between them. */
    for (int w = 0; w < 3; w++) {
        const float dx = x - k_wheel_x[w];
        const float dy = up - WHEEL_R;
        if (dx * dx + dy * dy <= WHEEL_R * WHEEL_R) {
            const float r2 = dx * dx + dy * dy;
            if (r2 < 1.1f) {
                return (int)BRASS;
            }
            for (int spoke = 0; spoke < 2; spoke++) {
                const float a = look->wheels + (float)spoke * 1.5708f;
                if (part_near_stroke(dx, dy, -cosf(a) * 2.6f, -sinf(a) * 2.6f, cosf(a) * 2.6f, sinf(a) * 2.6f, 0.45f)) {
                    return 0xf2ead8;
                }
            }
            return r2 > 5.8f ? (dx - dy > 0.0f ? 0xff6a6a : 0xd0303a) : (int)IRON;
        }
    }
    {
        const float cx0 = k_wheel_x[0] + cosf(look->wheels) * 1.7f;
        const float cy0 = WHEEL_R + sinf(look->wheels) * 1.7f;
        const float cx1 = k_wheel_x[2] + cosf(look->wheels) * 1.7f;
        if (part_near_stroke(x, up, cx0, cy0, cx1, cy0, 0.55f)) {
            return (int)STEEL;
        }
    }
    *depth = 2;
    *group = 2;
    /* The headlamp under a scowl, on the smokebox door. */
    if (part_in_ellipse(x, up, 11.2f, 9.8f, 1.7f, 1.7f)) {
        return look->lamp ? (up > 10.2f ? 0xfffbc0 : 0xffd44a) : 0x585060;
    }
    if (part_near_stroke(x, up, 9.4f, 12.6f, 12.8f, 11.4f, 0.55f)) {
        return 0x2a1418;
    }
    /* The stack, flared at the lip, and the brass dome. */
    if (part_in_rect(x, up, 4.4f, 19.0f, 8.8f, 20.0f)) {
        return up > 19.5f ? (int)BRASS : (int)IRON;
    }
    if (part_in_rect(x, up, 5.0f, 14.0f, 8.2f, 19.0f)) {
        return (int)part_tone_rect(BLACK, x, up, 5.0f, 14.0f, 8.2f, 19.0f);
    }
    if (part_in_ellipse(x, up, 0.5f, 14.8f, 2.3f, 2.1f)) {
        return (int)part_tone(BRASS, x, up, 0.5f, 14.8f, 2.3f, 2.1f);
    }
    *depth = 3;
    *group = 3;
    /* The cab: a red box with a lit window under a gold roof that overhangs it. */
    if (part_in_rect(x, up, -15.4f, 15.2f, -3.0f, 17.6f)) {
        return up > 16.8f ? 0xffe27a : ((int)floorf(x + 20.0f) % 4 == 0 ? 0xa87a10 : (int)part_tone_rect(ROOF, x, up, -15.4f, 15.2f, -3.0f, 17.6f));
    }
    if (part_in_rect(x, up, -13.0f, 8.8f, -8.6f, 13.2f)) {
        return (x > -11.2f && x < -10.6f) || (up > 10.6f && up < 11.2f) ? (int)IRON : (up > 11.8f ? 0xffe27a : 0xffb83a);
    }
    if (part_in_rect(x, up, -14.6f, 4.4f, -3.8f, 15.2f)) {
        return (int)part_tone_rect(CAB, x, up, -14.6f, 4.4f, -3.8f, 15.2f);
    }
    *depth = 4;
    *group = 4;
    /* The boiler: a cobalt cylinder banded in brass, with rivets. */
    if (part_in_rect(x, up, -3.8f, 4.8f, 10.4f, 14.6f)) {
        if (part_in_rect(x, up, 0.0f, 4.8f, 1.2f, 14.6f) || part_in_rect(x, up, 5.4f, 4.8f, 6.6f, 14.6f)) {
            return (int)part_tone_rect(BRASS, x, up, 0.0f, 4.8f, 1.2f, 14.6f);
        }
        if (((int)floorf(x * 1.0f + 20.0f) % 4 == 2) && ((int)floorf(up) % 4 == 2)) {
            return 0xa8c8ff;                                                    /* a rivet */
        }
        return (int)part_tone_rect(COBALT, x, up, -3.8f, 4.8f, 10.4f, 14.6f);
    }
    if (part_in_rect(x, up, 10.4f, 5.4f, 12.4f, 14.0f)) {
        return (int)IRON;                                                       /* the smokebox door */
    }
    *depth = 5;
    *group = 5;
    if (part_in_rect(x, up, -15.0f, 2.2f, 12.4f, 5.4f)) {
        return (int)part_tone_rect(IRON, x, up, -15.0f, 2.2f, 12.4f, 5.4f);      /* the chassis */
    }
    return SHAPE_NO_COLOUR;
}

void draw_chugger_at(SDL_Renderer *renderer, const Chugger *chugger, int sx, int sy)
{
    const ChuggerPose pose = chugger_pose(chugger);
    const Look look = { pose.wheels, chugger->state != CHUGGER_STUNNED && chugger->state != CHUGGER_DOWN };
    const float lift = (pose.shake > 0.0f ? pose.shake : -pose.shake) * 0.8f;
    const float jitter = pose.shake * 0.7f;
    const int dir = chugger->facing;
    const SDL_Rect box = { sx - CHUGGER_RADIUS, sy - MID_UP - CHUGGER_RADIUS, 2 * CHUGGER_RADIUS + 1, 2 * CHUGGER_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, pose.wheels);
    }
    shape_begin(CHUGGER_RADIUS);
    for (int iy = -CHUGGER_RADIUS; iy <= CHUGGER_RADIUS; iy++) {
        for (int ix = -CHUGGER_RADIUS; ix <= CHUGGER_RADIUS; ix++) {
            const float a = ((float)ix + 0.5f - jitter) * (float)dir;
            const float u = (float)(MID_UP - iy) - 0.5f - lift;
            int depth;
            int group;
            const int colour = colour_at(&look, a, u, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
            }
        }
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 40);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, 7u, pose.wheels);
    }
    if (chugger->state == CHUGGER_STUNNED) {                            /* dizzy stars circling over the stack */
        for (int k = 0; k < 3; k++) {
            const float t = chugger->timer * 5.0f + (float)k * 2.0943951f;
            fill_square(renderer, 0xffe45a, sx + (int)(cosf(t) * 8.0f), sy - 24 + (int)(sinf(t) * 2.5f), 2);
        }
    }
}

void draw_chuggers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        const Chugger *chugger = &game->workshop.chuggers.items[i];
        if (!chugger->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(chugger->body.pos.x + chugger->body.size.x / 2.0f);
        if (sx < -CHUGGER_RADIUS - 2 || sx > view_w + CHUGGER_RADIUS + 2) {
            continue;
        }
        if (chugger->state == CHUGGER_DOWN) {                    /* thrown away: spinning end over end about its middle, like a penguin */
            tumble_begin(sx, to_pixel(chugger->body.pos.y + chugger->body.size.y / 2.0f), tumble_quarters(chugger->timer, chugger->body.vel.x));
        }
        draw_chugger_at(renderer, chugger, sx, to_pixel(chugger->body.pos.y + chugger->body.size.y));
        tumble_end();
    }
}
