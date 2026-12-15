/*
 * draw_bell_staff.[ch] - The Winter Staff (see draw_bell_staff.h).
 */
#include "render/draw_bell_staff.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "player/player_boomerang.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/paint.h"
#include "render/shape_canvas.h"

#define OUTLINE    0x10163a
#define IV_LIT     0xfffaf0
#define IV         0xebe5d2
#define IV_SHADE   0xb4b9cf
#define IV_DEEP    0x6e769c
#define CORE       0xeaffff
#define GLOW_HOT   0x9ef8ff
#define GLOW_MID   0x3cd6ea
#define GLOW_LOW   0x1b7898
#define GLOW_DIM   0x0d2c4a
#define VOID       0x08122a
#define TEAL       0x62f0e0
#define HEAD_H     9.0f            /* the lattice head, collar to tip: an apple, about 7 px across (the user, 2026-12-14: "the size of an apple"; Bernie is 22 px tall) */
#define HEAD_W     3.7f            /* its half width at the widest */
#define SHAFT_LENGTH 22.0f         /* the shaft, foot to collar: the same planted and in his hand (it must not change when he picks it up) */
#define FIT        (6.8f / HEAD_W)  /* the head's inner light and bell were drawn for a head this many times larger */
#define COLLAR_UP  1.6f            /* the collar is this tall */

typedef struct Staff {
    float length;       /* the shaft's, from the foot to the collar */
    float scale;        /* the head's size (1: the one planted in the snow) */
    float tilt;         /* the head's lean (px at the tip) */
    float time;
    float charge;       /* 0 .. 1: how far the light is charged */
    float ring;         /* 0 .. 1: the bell has just rung: the light flares */
} Staff;

/* The head's half width at height t (0 the collar, 1 the tip): a teardrop, widest a little under the middle, ending in a point. */
static float head_half_width(float t)
{
    const float c = clampf(t, 0.0f, 1.0f);
    return HEAD_W * sinf(3.14159265f * powf(c, 0.78f)) * (1.0f - 0.18f * c);
}

/* The rib pattern of the lattice at (u across the axis, t up the head), in px: 0 none, 1 an outer rib, 2 an inner one that crosses. */
static int rib_at(float u, float t, float scale)
{
    const float w = head_half_width(t) * scale;
    const float au = fabsf(u);
    const float thick = 0.5f;
    if (fabsf(au - w) < thick && w > 0.3f) {
        return 1;
    }
    if (t > 0.3f && t < 0.36f && au < w) {
        return 2;                                                                      /* one thin band across the cage, like a hoop */
    }
    return 0;
}

/* The glow behind the ribs: a hot core, banded to dark at the edges, with smouldering speckle (embers that come and go). */
static int glow_at(const Staff *staff, float u, float v_in_head)
{
    const float cu = u / staff->scale * FIT;
    const float cv = (v_in_head - HEAD_H * 0.44f * staff->scale) / staff->scale * FIT;
    const float flick = 0.5f + 0.5f * sinf(staff->time * 5.3f) * sinf(staff->time * 3.1f + 1.0f);
    const float reach = 6.4f + 1.4f * flick + 3.0f * staff->charge + 4.0f * staff->ring;
    const float r = sqrtf(cu * cu * 0.75f + cv * cv * 0.22f) * 1.15f;
    const uint32_t noise = hash2((int)floorf(u * 1.5f + 40.0f), (int)floorf(v_in_head * 1.5f + 40.0f), (uint32_t)(staff->time * 9.0f) + 0x5e1d);
    const float g = 1.0f - r / reach + ((float)(noise % 100u) / 100.0f - 0.5f) * 0.32f;
    if (g > 0.80f) {
        return CORE;
    }
    if (g > 0.52f) {
        return GLOW_HOT;
    }
    if (g > 0.26f) {
        return GLOW_MID;
    }
    if (g > 0.06f) {
        return GLOW_LOW;
    }
    return g > -0.35f ? GLOW_DIM : VOID;
}

/* One pixel of the staff at (u across the axis, v up from the foot): the lattice head with its light, the collar, the shaft with its runes. Colour or SHAPE_NO_COLOUR. */
static int staff_at(const Staff *staff, float u0, float v, int *depth, int *group)
{
    const float u = u0 - staff->tilt * clampf((v - staff->length) / (HEAD_H * staff->scale), 0.0f, 1.0f);       /* the head leans, the shaft stands */
    const float head0 = staff->length + COLLAR_UP;
    const float head_h = HEAD_H * staff->scale;
    *depth = 0;
    *group = 1;
    if (v > head0 + head_h + 1.5f) {
        return SHAPE_NO_COLOUR;
    }
    if (v >= head0 - 0.4f) {
        const float t = (v - head0) / head_h;
        if (t > 0.96f) {                                                               /* the finial: two little prongs */
            if (fabsf(fabsf(u) - 0.5f - (t - 0.96f) * 18.0f) < 0.5f && t < 1.09f) {
                return IV_LIT;
            }
            return SHAPE_NO_COLOUR;
        }
        const float w = head_half_width(t) * staff->scale;
        if (fabsf(u) > w + 0.9f) {
            return SHAPE_NO_COLOUR;
        }
        const int rib = rib_at(u, t, staff->scale);
        if (rib == 1 || rib == 2) {
            *depth = rib == 1 ? 0 : 1;
            *group = 2;
            const float lit = u * 0.6f + (t - 0.5f) * 3.0f * 0.8f;                      /* lit on the upper right */
            return lit > 0.9f ? IV_LIT : (lit > -0.8f ? IV : (lit > -2.2f ? IV_SHADE : IV_DEEP));
        }
        /* The bell hung in the middle of the cage, a silhouette against the light. */
        const float bu = u / staff->scale * FIT;
        const float bv = ((v - head0) / staff->scale - HEAD_H * 0.44f) * FIT + 1.2f;
        if (fabsf(bu) < 1.9f - bv * 0.22f && bv > -1.6f && bv < 2.4f) {
            *depth = 2;
            *group = 2;
            return bv < -0.4f ? (int)IV_DEEP : (bu > 0.2f ? (int)IV_LIT : (int)IV);
        }
        *depth = 6;
        *group = 2;
        return glow_at(staff, u, v - head0);
    }
    /* The collar: a flared socket with three prongs that grow into the cage. */
    if (v >= staff->length - 1.6f) {
        const float flare = 1.0f + 1.5f * clampf((v - (staff->length - 1.6f)) / (COLLAR_UP + 1.2f), 0.0f, 1.0f);
        if (fabsf(u) < flare * staff->scale + 0.2f) {
            const bool ring = v > staff->length - 0.6f;
            return u > 0.4f ? (int)IV_LIT : (ring ? (int)IV : (u < -0.8f ? (int)IV_SHADE : (int)IV));
        }
        return SHAPE_NO_COLOUR;
    }
    /* The shaft: slender, a little thicker at the grip, with bands and glowing runes. */
    if (v < 0.0f) {
        return SHAPE_NO_COLOUR;
    }
    const float half = 0.95f + (v > staff->length * 0.32f && v < staff->length * 0.55f ? 0.35f : 0.0f);
    if (fabsf(u) > half) {
        return SHAPE_NO_COLOUR;
    }
    const int band = (int)floorf(v);
    if (band == (int)floorf(staff->length * 0.3f) || band == (int)floorf(staff->length * 0.58f)) {
        return IV_DEEP;                                                                /* a carved band */
    }
    if ((band == (int)floorf(staff->length * 0.72f) || band == (int)floorf(staff->length * 0.86f)) && u > -0.6f) {
        const float pulse = 0.5f + 0.5f * sinf(staff->time * 3.0f + v * 0.5f);         /* a rune that smoulders */
        return (int)rgb_mix(IV_SHADE, GLOW_HOT, (int)((0.35f + 0.5f * pulse + 0.4f * staff->charge) * 255.0f > 255.0f ? 255.0f : (0.35f + 0.5f * pulse + 0.4f * staff->charge) * 255.0f));
    }
    return u > 0.15f ? (int)IV_LIT : (u < -0.45f ? (int)IV_SHADE : (int)IV);
}

/* Paints the staff with its foot at screen (fx, fy). */
static void paint_staff(SDL_Renderer *renderer, const Staff *staff, int fx, int fy)
{
    const int top = (int)ceilf(staff->length + COLLAR_UP + HEAD_H * staff->scale + 2.0f);
    const int radius = top / 2 + 5;
    const int mid = top / 2;                                                           /* the box's middle, in px above the foot */
    shape_begin(radius);
    for (int iy = -radius; iy <= radius; iy++) {
        for (int ix = -radius; ix <= radius; ix++) {
            const float u = (float)ix + 0.5f;
            const float v = (float)(mid - iy) - 0.5f;
            int depth;
            int group;
            const int colour = staff_at(staff, u, v, &depth, &group);
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
            }
        }
    }
    shape_end(renderer, fx, fy - mid, OUTLINE, 90);
}

/* Wisps of cyan smoke that curl up off the head and fade: one pixel each, the same for the same time (no random numbers kept). */
static void paint_wisps(SDL_Renderer *renderer, int hx, int hy, float time, float strength, float scale)
{
    for (int i = 0; i < 6; i++) {
        const float phase = fmodf(time * 0.55f + (float)i * 0.17f + (float)(i * i) * 0.031f, 1.0f);
        const float rise = phase * 13.0f * scale;
        const float sway = sinf(phase * 6.0f + (float)i * 2.1f) * (1.0f + 2.0f * phase) * scale;
        const int level = (int)((1.0f - phase) * (1.0f - phase) * 255.0f * strength);
        if (level > 40) {
            fill_square(renderer, rgb_mix(VOID, level > 170 ? GLOW_HOT : GLOW_MID, level), hx + (int)floorf(sway + 0.5f), hy - (int)floorf(rise), 1);
        }
    }
}

void draw_bell_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->bell) {
        return;
    }
    const int cx = origin_x + to_pixel(item->base.x);
    if (cx > view_w + 20 || cx < -20) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    const Staff staff = { .length = SHAFT_LENGTH, .scale = 1.0f, .tilt = sinf(time * 1.4f) * 0.6f, .time = time };
    const int head_y = floor_y - (int)(staff.length + COLLAR_UP + HEAD_H * 0.44f);
    const float shimmer = 0.5f + 0.5f * sinf(time * 3.0f);
    lighting_glow(renderer, &sheet->lighting, GLOW_SPIRIT, cx, head_y, (int)(150.0f + 60.0f * shimmer));
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, cx, head_y, 70);
    paint_staff(renderer, &staff, cx, floor_y - 1);                                    /* planted in a little drift */
    fill_row(renderer, cx - 5, floor_y - 1, 10, 0xffffff);
    fill_row(renderer, cx - 4, floor_y - 2, 8, 0xd8e6ff);
    fill_row(renderer, cx - 3, floor_y - 3, 6, 0xffffff);
    paint_wisps(renderer, cx, floor_y - (int)(staff.length + COLLAR_UP + HEAD_H) - 1, time, 1.0f, 1.0f);
}

void draw_held_bell(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time)
{
    if (!player->has_lantern || !player->lantern_is_bell) {
        return;
    }
    const Vec2 hand = player_boomerang_hand(player);
    const int dir = (int)player->facing;
    const int hx = origin_x + to_pixel(hand.x);
    const int hy = to_pixel(hand.y);
    const float charge = player->cannon_charging ? clampf(player->cannon_charge / BELL_CHARGE_TIME, 0.0f, 1.0f) : 0.0f;
    float swing = 0.0f;                                                                                          /* a cast swings the head forward and back */
    float ring = 0.0f;
    if (player->lantern_cast) {
        const float elapsed = PLAYER_PUNCH_DURATION - player->punch_timer;
        swing = sinf(3.14159f * fminf(elapsed / 0.2f, 1.0f)) * 2.2f;
        ring = sinf(3.14159f * fminf(elapsed / 0.2f, 1.0f));
    } else if (charge > 0.0f) {
        swing = sinf(time * 60.0f) * charge * 0.9f;                                                              /* the head trembles as it charges */
    }
    const Staff staff = { .length = SHAFT_LENGTH, .scale = 1.0f, .tilt = swing * (float)dir, .time = time, .charge = charge, .ring = ring };
    const int foot_x = hx + dir * 3;
    const int foot_y = hy + 7;
    const int head_x = foot_x + (int)floorf(staff.tilt * 0.5f + 0.5f);
    const int head_y = foot_y - (int)(staff.length + COLLAR_UP + HEAD_H * 0.44f * staff.scale);
    const int glow = player->lantern_cast ? 200 : 90 + (int)(110.0f * charge);
    lighting_glow(renderer, &sheet->lighting, GLOW_SPIRIT, head_x, head_y, glow);
    paint_staff(renderer, &staff, foot_x, foot_y);
    paint_wisps(renderer, head_x, foot_y - (int)(staff.length + COLLAR_UP + HEAD_H * staff.scale) - 1, time, 0.6f + 0.4f * charge, staff.scale);
    if (charge >= 1.0f) {                                                                                        /* fully charged: a ring of light round the head */
        const int r = 9 + (int)floorf(1.5f * sinf(time * 14.0f) + 0.5f);
        for (int k = 0; k < 24; k++) {
            const float a = (float)k * 6.2831853f / 24.0f;
            fill_square(renderer, k % 2 ? TEAL : IV_LIT, head_x + (int)floorf(cosf(a) * (float)r + 0.5f), head_y + (int)floorf(sinf(a) * (float)r + 0.5f), 1);
        }
    }
}
