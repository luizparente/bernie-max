/*
 * draw_fire_lantern.[ch] - The Fire Lantern: on its stone and on his fist.
 */
#include "render/draw_fire_lantern.h"

#include <math.h>

#include "core/config.h"
#include "player/player_boomerang.h"
#include "render/draw_util.h"

#define LANTERN_OUTLINE 0x2a160c
#define LANTERN_BRASS   0xc08a34
#define LANTERN_LIT     0xffd878
#define LANTERN_DARK    0x7a4e1c
#define GLASS_EDGE      0x8a3414
#define GLASS_MID       0xd0661e
#define GLASS_HOT       0xf0a038
#define FLAME_OUTER     0xff5a10
#define FLAME_TIP       0xff8a1e
#define FLAME_MID       0xffc040
#define FLAME_CORE      0xfff4b0

#define HANDLE_ROWS 2
#define CAP_ROWS    3
#define BASE_ROWS   2

/* How tall a lantern with `glass_h` rows of glass is, handle to foot. */
static int lantern_height(int glass_h)
{
    return HANDLE_ROWS + CAP_ROWS + glass_h + BASE_ROWS;
}

/* One row of the lantern: centred on `cx`, `half` pixels each side, the outline a pixel beyond it. */
static void lantern_row(SDL_Renderer *renderer, int cx, int y, int half, uint32_t colour)
{
    fill_row(renderer, cx - half - 1, y, 2 * half + 3, LANTERN_OUTLINE);
    fill_row(renderer, cx - half, y, 2 * half + 1, colour);
}

/* The flame in the glass: a teardrop on the floor of it, swaying and breathing, red at the edge and white in the heart. */
static void paint_flame(SDL_Renderer *renderer, int cx, int glass_bottom, int glass_h, int half, float time, float flare)
{
    const float breath = 0.5f + 0.5f * sinf(time * 10.3f);
    const int height = glass_h - 2 + (int)(0.5f + 1.2f * breath + 1.4f * flare);
    const int h = height > glass_h ? glass_h : height;
    for (int k = 0; k < h; k++) {
        const float t = h > 1 ? (float)k / (float)(h - 1) : 0.0f;
        const float body = powf(1.0f - t, 0.8f);
        const int sway = (int)floorf(sinf(time * 9.0f + (float)k * 0.7f) * 1.3f * t + 0.5f);
        const int hw = (int)floorf(body * (float)half + 0.45f + 0.4f * breath * (1.0f - t));
        const int y = glass_bottom - k;
        fill_row(renderer, cx + sway - hw, y, 2 * hw + 1, t < 0.55f ? FLAME_OUTER : FLAME_TIP);
        if (hw >= 1) {
            fill_row(renderer, cx + sway - (hw - 1), y, 2 * (hw - 1) + 1, FLAME_MID);
        }
        if (hw >= 2 || (hw >= 1 && t < 0.5f)) {
            fill_row(renderer, cx + sway - (hw >= 2 ? hw - 2 : 0), y, hw >= 2 ? 2 * (hw - 2) + 1 : 1, FLAME_CORE);
        }
    }
}

/*
 * A brass lantern standing with its foot at (cx, foot_y): a ring handle, a pointed cap, a cage of glass with a flame
 * dancing in it, a base. `glass_w` (odd) and `glass_h` are the glass's size in pixels; `flare` (0..1) lifts the flame.
 */
static void paint_lantern(SDL_Renderer *renderer, int cx, int foot_y, int glass_w, int glass_h, float time, float flare)
{
    const int half = glass_w / 2;
    int y = foot_y - lantern_height(glass_h);

    /* The handle: a small loop over the cap. */
    fill_row(renderer, cx - 2, y - 1, 5, LANTERN_OUTLINE);
    fill_row(renderer, cx - 1, y, 3, LANTERN_BRASS);
    fill_row(renderer, cx - 2, y + 1, 5, LANTERN_OUTLINE);
    fill_square(renderer, LANTERN_BRASS, cx - 1, y + 1, 1);
    fill_square(renderer, LANTERN_BRASS, cx + 1, y + 1, 1);
    y += HANDLE_ROWS;

    /* The cap: a little roof. */
    lantern_row(renderer, cx, y, 1, LANTERN_BRASS);
    lantern_row(renderer, cx, y + 1, half, LANTERN_BRASS);
    lantern_row(renderer, cx, y + 2, half + 1, LANTERN_DARK);
    fill_square(renderer, LANTERN_LIT, cx - 1, y, 1);
    fill_row(renderer, cx - half, y + 1, half, LANTERN_LIT);
    y += CAP_ROWS;

    /* The cage: a post each side, and between them the glass, glowing from the flame's own light. */
    const int glass_bottom = y + glass_h - 1;
    for (int row = 0; row < glass_h; row++) {
        lantern_row(renderer, cx, y + row, half + 1, LANTERN_BRASS);
        fill_row(renderer, cx - half, y + row, glass_w, GLASS_EDGE);
        fill_row(renderer, cx - half + 1, y + row, glass_w - 2, GLASS_MID);
        if (row > 0 && row < glass_h - 1) {
            fill_row(renderer, cx - half + 2, y + row, glass_w - 4 > 0 ? glass_w - 4 : 1, GLASS_HOT);
        }
        fill_square(renderer, LANTERN_LIT, cx - half - 1, y + row, 1);       /* the left post catches the light */
    }
    paint_flame(renderer, cx, glass_bottom, glass_h, half, time, flare);
    y += glass_h;

    /* The base: a plate and a foot. */
    lantern_row(renderer, cx, y, half + 2, LANTERN_BRASS);
    lantern_row(renderer, cx, y + 1, half + 1, LANTERN_DARK);
    fill_row(renderer, cx - half - 2, y, half + 1, LANTERN_LIT);
}

void draw_fire_lantern_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item,
                         int origin_x, int view_w, float time)
{
    if (!item->active || item->cannon || item->yoyo || item->bell || item->bow || item->torch || item->harpoon || item->shield || item->reins || item->watch || item->fan || item->mirror) {
        return;
    }
    const int x = origin_x + to_pixel(item->base.x);
    if (x > view_w + 12 || x < -12) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    const int hover = (int)floorf(1.5f + 1.5f * sinf(time * 2.4f + item->base.x));
    const int foot = floor_y - 3 - hover;
    const float shimmer = 0.5f + 0.5f * sinf(time * 3.1f);
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, x, foot - 9, (int)(150.0f + 40.0f * shimmer));
    /* The stone it hovers over. */
    fill_row(renderer, x - 4, floor_y - 2, 8, 0x4a3a30);
    fill_row(renderer, x - 3, floor_y - 3, 6, 0x6a5444);
    fill_row(renderer, x - 2, floor_y - 3, 2, 0x8a7058);
    paint_lantern(renderer, x, foot, 7, 9, time + item->base.x, 0.0f);
}

void draw_held_fire_lantern(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x,
                         float time)
{
    if (!player->has_lantern || player->lantern_is_cannon || player->lantern_is_yoyo || player->lantern_is_bell || player->lantern_is_bow || player->lantern_is_torch || player->lantern_is_shield || player->lantern_is_reins || player->lantern_is_harpoon || player->lantern_is_watch || player->lantern_is_fan || player->lantern_is_mirror) {
        return;
    }
    const Vec2 hand = player_boomerang_hand(player);
    /* A cast thrusts it forward, and it flares as the fireball leaves. */
    float thrust = 0.0f;
    float flare = 0.0f;
    if (player->lantern_cast) {
        const float elapsed = PLAYER_PUNCH_DURATION - player->punch_timer;
        thrust = 5.0f * sinf(3.14159f * fminf(elapsed / 0.2f, 1.0f));
        flare = 1.0f;
    }
    const int cx = origin_x + to_pixel(hand.x + (float)player->facing * thrust);
    const int top = to_pixel(hand.y) - 2;                                   /* hangs from his fist by its ring */
    const int glass_h = 5;
    lighting_glow(renderer, &sheet->lighting, GLOW_FIRE, cx, top + 8, player->lantern_cast ? 190 : 120);
    paint_lantern(renderer, cx, top + lantern_height(glass_h), 5, glass_h, time, flare);
}
