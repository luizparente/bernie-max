#include "render/draw_room.h"

#include <math.h>

#include "core/config.h"
#include "render/paint.h"
#include "render/room_art.h"

enum {
    LIGHT_OFF,
    LIGHT_DIM,
    LIGHT_ON,
    LIGHT_PEAK
};

/* A bulb is off for a fifth of its blink, dim for a quarter, on for a third and at its peak for the rest. */
static int light_state(const RoomLight *light, float time)
{
    const float wave = sinf(time * light->rate + light->phase);     /* -1 .. 1 */
    if (wave < -0.6f) {
        return LIGHT_OFF;
    }
    return wave < -0.1f ? LIGHT_DIM : (wave < 0.55f ? LIGHT_ON : LIGHT_PEAK);
}

static void pixel(SDL_Renderer *renderer, int x, int y, uint32_t rgb, int alpha)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb), (Uint8)alpha);
    const SDL_Rect dot = { x, y, 1, 1 };
    SDL_RenderFillRect(renderer, &dot);
}

/* A bulb: dim is a pixel, on a 2 x 2 with a faint cross, peak the same with a white-hot heart and a wider cross. */
static void draw_bulb(SDL_Renderer *renderer, int x, int y, uint32_t rgb, int state)
{
    if (state == LIGHT_DIM) {
        pixel(renderer, x, y, rgb, 150);
        return;
    }
    for (int i = 0; i < 4; i++) {
        pixel(renderer, x + i % 2, y + i / 2, state == LIGHT_PEAK && i == 0 ? 0xffffff : rgb, 255);
    }
    static const int k_cross[4][2] = { { -1, 0 }, { 2, 1 }, { 0, -1 }, { 1, 2 } };
    for (int i = 0; i < 4; i++) {
        pixel(renderer, x + k_cross[i][0], y + k_cross[i][1], rgb, state == LIGHT_PEAK ? 150 : 90);
    }
    if (state == LIGHT_PEAK) {                                      /* the wider glint of a bulb at its brightest */
        static const int k_wide[4][2] = { { -2, 0 }, { 3, 1 }, { 0, -2 }, { 1, 3 } };
        for (int i = 0; i < 4; i++) {
            pixel(renderer, x + k_wide[i][0], y + k_wide[i][1], rgb, 70);
        }
    }
}

/* The colours the star's glow runs through, one into the next. */
static const uint32_t k_hues[7] = { 0xff4a3a, 0xffb02a, 0xfff06a, 0x4aff7a, 0x4ac8ff, 0xc06aff, 0xff6ac8 };

/* The glow of the tree's star: the game's glow round a heart, and four long rays, in a colour that wanders, breathing. */
static void draw_glow(SDL_Renderer *renderer, const Lighting *lighting, int x, int y, float time)
{
    const float t = time * 0.9f;
    const int i = (int)t % 7;
    const float f = t - floorf(t);
    const uint32_t rgb = rgb_mix(k_hues[i], k_hues[(i + 1) % 7], (int)(f * 4.0f) * 64);   /* four steps between two hues */
    const float breath = 0.5f + 0.5f * sinf(time * 3.1f);                                  /* 0 .. 1 */
    lighting_glow_tinted(renderer, lighting, GLOW_STAR, x, y, rgb, 130 + (int)(70.0f * breath));
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            if (dx * dx + dy * dy <= 4) {
                pixel(renderer, x + dx, y + dy, rgb, 210);                                 /* the heart */
            }
        }
    }
    const int reach = 5 + (int)(4.0f * breath);                                            /* the rays, longest when it breathes in */
    for (int r = 3; r <= reach; r++) {
        const int alpha = 235 - r * 20;
        pixel(renderer, x - r, y, rgb, alpha);
        pixel(renderer, x + r, y, rgb, alpha);
        pixel(renderer, x, y - r, rgb, alpha);
        pixel(renderer, x, y + r, rgb, alpha);
    }
    pixel(renderer, x, y, 0xffffff, 230);
}

/*
 * A picture of the room (`texture`, `width` wide) as the camera sees it. A room narrower than the screen is centred (the
 * camera is then negative): the picture is drawn that far in from the left, and the rest of the screen is left as it is.
 */
static void copy_view(SDL_Renderer *renderer, SDL_Texture *texture, int width, int view_w, int camera_px)
{
    const int shift = camera_px < 0 ? -camera_px : 0;
    const int from = camera_px < 0 ? 0 : camera_px;
    const int w = view_w - shift < width - from ? view_w - shift : width - from;
    const SDL_Rect src = { from, 0, w, SCREEN_H };
    const SDL_Rect dst = { shift, 0, w, SCREEN_H };
    SDL_RenderCopy(renderer, texture, &src, &dst);
}

void draw_room_front(SDL_Renderer *renderer, const SpriteSheet *sheet, HouseRoom room, int camera_px)
{
    const RoomArt *art = &sheet->rooms[room];
    if (art->front != NULL) {
        copy_view(renderer, art->front, art->width, sheet->view_w, camera_px);
    }
}

void draw_room(SDL_Renderer *renderer, const SpriteSheet *sheet, HouseRoom room, int camera_px, float time)
{
    const RoomArt *art = &sheet->rooms[room];
    copy_view(renderer, art->texture, art->width, sheet->view_w, camera_px);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < art->lights.count; i++) {
        const RoomLight *light = &art->lights.items[i];
        const int x = light->x - camera_px;
        if (x < -10 || x > sheet->view_w + 10) {
            continue;
        }
        if (light->glow) {
            draw_glow(renderer, &sheet->lighting, x, light->y, time);
            continue;
        }
        if (light->rate == 0.0f) {                                  /* a lamp: it burns steadily */
            lighting_glow_tinted(renderer, &sheet->lighting, GLOW_STAR, x, light->y, light->rgb, 110);
            continue;
        }
        const int state = light_state(light, time);
        if (state == LIGHT_OFF) {
            continue;
        }
        static const int k_shed[4] = { 0, 40, 75, 110 };            /* what a bulb sheds, by its state */
        lighting_glow_tinted(renderer, &sheet->lighting, GLOW_BULB, x, light->y, light->rgb, k_shed[state]);
        draw_bulb(renderer, x, light->y, light->rgb, state);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
