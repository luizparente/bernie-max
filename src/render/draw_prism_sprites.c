/*
 * draw_prism_sprites.[ch] - The Prism Sprites (see draw_prism_sprites.h).
 */
#include "render/draw_prism_sprites.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/lighting.h"
#include "render/prism_sprite_art.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE   0x1c1640
#define MID_UP    (PRISM_SPRITE_ART_H - PRISM_SPRITE_ART_MID)      /* the core is this far above the art's bottom row */

static void dot(SDL_Renderer *renderer, int x, int y, uint32_t rgb, int alpha)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, (Uint8)alpha);
    const SDL_Rect r = { x, y, 1, 1 };
    SDL_RenderFillRect(renderer, &r);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/* A four-point twinkle, `arm` px each way. */
static void star(SDL_Renderer *renderer, int x, int y, int arm, uint32_t rgb, int alpha)
{
    dot(renderer, x, y, 0xffffff, alpha);
    for (int i = 1; i <= arm; i++) {
        const int a = alpha - (i - 1) * alpha / (arm + 1);
        dot(renderer, x - i, y, rgb, a);
        dot(renderer, x + i, y, rgb, a);
        dot(renderer, x, y - i, rgb, a);
        dot(renderer, x, y + i, rgb, a);
    }
}

/* The faint tinkling halo: three twinkles circling it and dust between them; on the telegraph, a rose ring that closes in on it. */
static void draw_halo(SDL_Renderer *renderer, const PrismSprite *s, int sx, int sy)
{
    static const uint32_t k_tints[3] = { 0xffc0e0, 0xbfe8ff, 0xfff0b0 };
    for (int i = 0; i < 3; i++) {
        const float a = s->anim * 2.1f + (float)i * 2.094f;
        const int x = sx + (int)lroundf(cosf(a) * 19.0f), y = sy + (int)lroundf(sinf(a) * 14.0f);
        const bool bright = ((int)(s->anim * 8.0f) + i) % 3 == 0;
        star(renderer, x, y, bright ? 2 : 1, k_tints[i], bright ? 230 : 160);
        dot(renderer, sx + (int)lroundf(cosf(a - 0.5f) * 19.0f), sy + (int)lroundf(sinf(a - 0.5f) * 14.0f), k_tints[i], 110);
    }
    if (s->state == PRISM_CHIMING) {
        const float t = fminf(1.0f, s->timer / 0.5f);
        const float radius = 27.0f - 8.0f * t;
        for (int i = 0; i < 28; i++) {
            const float a = (float)i * (6.2832f / 28.0f) + s->anim;
            dot(renderer, sx + (int)lroundf(cosf(a) * radius), sy + (int)lroundf(sinf(a) * radius), i % 2 ? 0xff70b0 : 0xffd8ec, 210);
        }
        for (int i = 0; i < 4; i++) {
            const float a = (float)i * 1.5708f + 0.785f;
            star(renderer, sx + (int)lroundf(cosf(a) * radius), sy + (int)lroundf(sinf(a) * radius), 2, 0xff70b0, 240);
        }
    }
}

void draw_prism_beam(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int dir, float angle, int length, float time)
{
    const float dx = cosf(angle) * (float)dir, dy = sinf(angle);
    for (int i = 0; i < length; i++) {
        const int px = x + (int)lroundf(dx * (float)i), py = y + (int)lroundf(dy * (float)i);
        const int pulse = ((i - (int)(time * 90.0f)) % 14 + 14) % 14;
        dot(renderer, px, py, 0xffffff, 255);
        dot(renderer, px, py + 1, pulse < 4 ? 0xffffff : 0xe8fbff, 255);
        dot(renderer, px, py - 1, pulse < 7 ? 0xff86c4 : 0xffb0dc, 235);
        dot(renderer, px, py + 2, pulse < 7 ? 0x7ad8ff : 0xa8b8ff, 235);
        if ((i + py) % 2 == 0) {                                    /* the dithered halo */
            dot(renderer, px, py - 2, 0xff5ca8, 130);
            dot(renderer, px, py + 3, 0x5ca8ff, 130);
        }
        if (pulse == 0 && i > 6) {
            dot(renderer, px, py - 3, 0xfff4b0, 200);
            dot(renderer, px, py + 4, 0xb0ffe0, 200);
        }
    }
    const int ex = x + (int)lroundf(dx * (float)length), ey = y + (int)lroundf(dy * (float)length);
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, ex, ey, 190);
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x, y, 140);
    const int flick = (int)(time * 14.0f) % 2;
    star(renderer, ex, ey, 6 - flick * 2, 0xffa0d0, 255);
    for (int i = 1; i <= 3 + flick; i++) {                          /* the diagonal rays */
        dot(renderer, ex - i, ey - i, 0x9ce0ff, 220);
        dot(renderer, ex + i, ey - i, 0xffe890, 220);
        dot(renderer, ex - i, ey + i, 0xffe890, 220);
        dot(renderer, ex + i, ey + i, 0x9ce0ff, 220);
    }
}

void draw_prism_sprite_at(SDL_Renderer *renderer, const PrismSprite *sprite, int sx, int sy)
{
    const SDL_Rect box = { sx - PRISM_SPRITE_RADIUS, sy - PRISM_SPRITE_RADIUS, 2 * PRISM_SPRITE_RADIUS + 1, 2 * PRISM_SPRITE_RADIUS + 1 };
    if (sprite->frozen > 0.0f) {
        frost_begin(box.x, box.y, sprite->frozen, sprite->anim);
    }
    shape_begin(PRISM_SPRITE_RADIUS);
    shape_art_stamp(&art_prism_sprite[prism_sprite_frame(sprite)], k_prism_sprite_keys, MID_UP, sprite->facing, -PRISM_SPRITE_ART_MID, PRISM_SPRITE_ART_H, 0.0f, 0, 0);
    /* the canvas's middle is MID_UP above the art's foot line, which is the core */
    shape_end(renderer, sx, sy, OUTLINE, 24);
    if (sprite->frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, sprite->frozen, 13u, sprite->anim);
    }
}

void draw_prism_sprites(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_PRISM_SPRITES; i++) {
        const PrismSprite *s = &game->halls.prisms.items[i];
        if (!s->active) {
            continue;
        }
        const float cx = s->body.pos.x + s->body.size.x / 2.0f, cy = s->body.pos.y + s->body.size.y / 2.0f;
        const int sx = origin_x + to_pixel(cx), sy = to_pixel(cy);
        if (sx < -(int)PRISM_BEAM_LENGTH - PRISM_SPRITE_RADIUS || sx > view_w + (int)PRISM_BEAM_LENGTH + PRISM_SPRITE_RADIUS) {
            continue;
        }
        if (s->state == PRISM_FIRING) {
            Vec2 from, dir;
            (void)prism_sprite_beam(s, &from, &dir);
            draw_prism_beam(renderer, sheet, origin_x + to_pixel(from.x), to_pixel(from.y), s->facing, s->beam_angle, prism_beam_reach(&game->map, from.x, from.y, dir), s->anim);
        }
        if (s->state != PRISM_FLUNG && s->frozen <= 0.0f) {
            lighting_glow(renderer, &sheet->lighting, s->state == PRISM_CHIMING || s->state == PRISM_FIRING ? GLOW_PRESENT_0 : GLOW_ICE, sx, sy, 110);
            draw_halo(renderer, s, sx, sy);
        }
        if (s->state == PRISM_FLUNG) {
            tumble_begin(sx, sy, tumble_quarters(s->timer, s->body.vel.x));
        }
        draw_prism_sprite_at(renderer, s, sx, sy);
        tumble_end();
    }
}
