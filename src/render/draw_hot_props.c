/*
 * draw_hot_props.[ch] - The Hot Springs' furniture (see draw_hot_props.h).
 */
#include "render/draw_hot_props.h"

#include <math.h>
#include <stddef.h>

#include "render/draw_util.h"
#include "render/hot_house_art.h"
#include "render/hot_prop_art.h"
#include "render/hot_puff.h"
#include "render/lighting.h"

#define INK      0x0e1622
#define WATER_HI 0xe8fff0
#define WATER    0x8ae0c4
#define WATER_SH 0x3c8c94

/* The spout's thread of water: it leaves the mouth, arcs down to the floor and splashes. */
static void pour(SDL_Renderer *renderer, int x, int y, int floor_y, float time)
{
    const int fall = floor_y - y;
    for (int k = 0; k < fall; k++) {
        const int dx = (int)lroundf(sqrtf((float)k) * 1.3f);
        const bool bead = (int)(time * 40.0f - (float)k) % 7 == 0;
        fill_square(renderer, bead ? WATER_HI : WATER, x + dx, y + k, 1);
        fill_square(renderer, WATER_SH, x + dx - 1, y + k, 1);
        if (k > fall / 2) {
            fill_square(renderer, WATER_HI, x + dx + 1, y + k, 1);
        }
    }
    const int foot = x + (int)lroundf(sqrtf((float)fall) * 1.3f);
    const float t = fmodf(time * 2.4f, 1.0f);
    for (int k = 0; k < 6; k++) {
        const int side = k % 2 == 0 ? 1 : -1;
        fill_square(renderer, k < 2 ? WATER_HI : WATER, foot + side * (2 + (int)(t * (float)(2 + k))), floor_y - 1 - (int)(t * (1.0f - t) * (float)(12 + 4 * k)), 1);
    }
    fill_row(renderer, foot - 5, floor_y - 1, 11, WATER_SH);
    fill_row(renderer, foot - 3, floor_y - 2, 7, WATER);
    fill_row(renderer, foot - 1, floor_y - 3, 3, WATER_HI);
}

static void sparkle(SDL_Renderer *renderer, int x, int y, float t)
{
    if (t > 0.3f) {
        return;
    }
    const int size = t < 0.1f ? 1 : (t < 0.2f ? 3 : 2);
    fill_square(renderer, 0xffffff, x, y, 1);
    for (int k = 1; k <= size; k++) {
        const uint32_t rgb = k == size ? 0xffd47c : 0xfff6d4;
        fill_square(renderer, rgb, x + k, y, 1);
        fill_square(renderer, rgb, x - k, y, 1);
        fill_square(renderer, rgb, x, y + k, 1);
        fill_square(renderer, rgb, x, y - k, 1);
    }
}

static void light(SDL_Renderer *renderer, const SpriteSheet *sheet, HotPropKind kind, int sx, int sy, float beat)
{
    if (kind == HPROP_LANTERN) {
        lighting_glow(renderer, &sheet->lighting, GLOW_WARM, sx + 9, sy - 25, (int)(150.0f + 30.0f * sinf(beat * 2.7f)));
    } else if (kind == HPROP_BATHHOUSE) {
        lighting_glow(renderer, &sheet->lighting, GLOW_WARM, sx - 27, sy - 24, (int)(105.0f + 15.0f * sinf(beat * 2.1f)));
        lighting_glow(renderer, &sheet->lighting, GLOW_WARM, sx + 27, sy - 24, (int)(105.0f + 15.0f * sinf(beat * 2.1f + 1.7f)));
    } else if (kind == HPROP_CAVE) {
        lighting_glow(renderer, &sheet->lighting, GLOW_SPIRIT, sx, sy - 12, (int)(90.0f + 20.0f * sinf(beat * 1.6f)));
    }
}

/* The veil of steam hanging across the cave's mouth, rolling slowly: it hides what is inside without closing it. */
static void veil(SDL_Renderer *renderer, int sx, int sy, float time)
{
    for (int k = 0; k < 9; k++) {
        const float t = fmodf(time * 0.11f + (float)k * 0.111f, 1.0f);
        hot_puff(renderer, sx - 17 + (k * 13) % 35 + (int)lroundf(sinf(time + (float)k) * 2.0f), sy - 5 - (int)(t * 34.0f), 4.0f + 5.0f * sinf(t * 3.14159f), 0.8f,
                 0.66f * sinf(t * 3.14159f), &k_hot_haze, (uint32_t)k);
    }
}

/* The thing itself, standing: no water, steam, glow or bob (draw_hot_props gives it those). */
void draw_hotsprings_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const HotProp *prop, int sx, int sy, float time)
{
    static const HotArt *const k_art[HPROP_KIND_COUNT] = {
        [HPROP_BUCKET] = &art_hot_prop_bucket, [HPROP_LADLE] = &art_hot_prop_ladle, [HPROP_TOWELS] = &art_hot_prop_towels, [HPROP_CAIRN] = &art_hot_prop_cairn,
        [HPROP_FOOTPRINTS] = NULL, [HPROP_SIGN] = &art_hot_prop_sign, [HPROP_FLAG] = &art_hot_prop_flag, [HPROP_LANTERN] = &art_hot_prop_lantern, [HPROP_SPOUT] = &art_hot_prop_spout,
        [HPROP_PIPE] = &art_hot_prop_pipe, [HPROP_LEVER] = &art_hot_prop_lever_off, [HPROP_PINE] = &art_hot_house_pine, [HPROP_BAMBOO] = &art_hot_house_bamboo,
        [HPROP_BATHHOUSE] = &art_hot_house_bathhouse, [HPROP_CAVE] = &art_hot_house_cave, [HPROP_BUN] = &art_hot_prop_bun, [HPROP_CHARM] = &art_hot_prop_charm,
    };
    (void)sheet;
    (void)time;
    if (prop == NULL || (int)prop->kind < 0 || prop->kind >= HPROP_KIND_COUNT) {
        return;
    }
    if (prop->kind == HPROP_FOOTPRINTS) {                              /* wet prints trailing across the stone: a slick smear with the prints standing out of it, glinting */
        fill_row(renderer, sx - 18, sy - 1, 39, 0x2a5a74);
        for (int k = 0; k < 4; k++) {
            const int x = sx - 18 + k * 11;
            const int y = sy - 2 - (k & 1);
            fill_row(renderer, x, y, 4, 0x2a5a74);
            if ((k & 1) != 0) {
                fill_row(renderer, x + 1, y + 1, 3, 0x3c7890);
            }
            fill_square(renderer, 0xa8e8e0, x + 2, y, 1);
        }
        return;
    }
    const HotArt *art = prop->kind == HPROP_LEVER && prop->variant != 0 ? &art_hot_prop_lever_on : k_art[prop->kind];
    const bool big = prop->kind == HPROP_PINE || prop->kind == HPROP_BAMBOO || prop->kind == HPROP_BATHHOUSE || prop->kind == HPROP_CAVE;
    hot_art_draw(renderer, art, big ? k_hot_house_keys : k_hot_prop_keys, sx, sy - 1, false, INK);
}

void draw_hot_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_HOT_PROPS; i++) {
        const HotProp *prop = &game->hotsprings.props.items[i];
        if (!prop->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(prop->x);
        if (sx < -70 || sx > view_w + 70) {
            continue;
        }
        const int sy = to_pixel(prop->floor_y);
        const bool bobs = prop->kind == HPROP_BUN || prop->kind == HPROP_CHARM;
        const float beat = time + prop->x * 0.031f;
        const int y = bobs ? sy + (int)lroundf(sinf(beat * 3.0f) * 2.0f) : sy;
        light(renderer, sheet, prop->kind, sx, sy, beat);
        draw_hotsprings_prop_at(renderer, sheet, prop, sx, y, time);
        if (prop->kind == HPROP_SPOUT) {
            pour(renderer, sx + 15, sy - 15, sy, time);
        } else if (prop->kind == HPROP_CAVE) {
            veil(renderer, sx, sy, time);
        } else if (bobs) {
            sparkle(renderer, sx + 5, y - 11, fmodf(beat * 0.8f, 1.0f));
        }
    }
}
