/*
 * draw_cave_exit.[ch] - The bright opening at the end of the cave (see draw_cave_exit.h).
 */
#include "render/draw_cave_exit.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/backdrop_lake.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define EXIT_BAND_PX    2           /* the arch is cut out of the cave wall in bands this tall */
#define LIP_PX          5           /* the rock lip round the opening */
#define SNOW_LIT        0xf1f6ff
#define SNOW_SHADE      0xb4cdee
#define SNOW_DEEP       0x8fb0dc
#define ROCK_OUTLINE    0x1c120c
#define ROCK_BODY       0x5e4230
#define ROCK_LIT        0x82604a
#define ROCK_DARK       0x3c281c
#define FLAKES          16
#define FANGS           11

/* Half the opening's width at row `y`: a round arch over straight sides. */
static int half_width_at(int y, int top, int half_w)
{
    const int arch = half_w;                              /* the arch is a half circle */
    if (y >= top + arch) {
        return half_w;
    }
    const float v = (float)(top + arch - y) / (float)arch;
    return (int)((float)half_w * sqrtf(fmaxf(1.0f - v * v, 0.0f)));
}

/* A fleck of the rock's grain, the same every frame. */
static uint32_t rock_at(int x, int y, int depth, bool lit_side)
{
    const uint32_t g = hash2(x, y, 0xe417u);
    if (depth == 0) {
        return ROCK_OUTLINE;
    }
    if (depth <= 1) {
        return lit_side ? ROCK_LIT : ROCK_BODY;
    }
    return (g & 7u) == 0 ? ROCK_DARK : ((g & 15u) == 5 ? ROCK_LIT : ROCK_BODY);
}

void draw_cave_exit(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int camera_px, float time)
{
    const int mid = origin_x + game->goal_col * TILE_SIZE + TILE_SIZE / 2;
    const int half_w = CAVE_EXIT_COLS * TILE_SIZE / 2;
    if (mid + half_w + LIP_PX < 0 || mid - half_w - LIP_PX > sheet->view_w) {
        return;
    }
    const int top = CAVE_ROOF_ROWS * TILE_SIZE + 4;
    const int bottom = game->goal_row * TILE_SIZE;

    /* The day outside, in bands: each is the next stage's own backdrop shown through the arch's width at that height. */
    for (int y = top; y < bottom; y += EXIT_BAND_PX) {
        const int half = half_width_at(y + EXIT_BAND_PX / 2, top, half_w);
        const SDL_Rect band = { mid - half, y, 2 * half, bottom - y < EXIT_BAND_PX ? bottom - y : EXIT_BAND_PX };
        SDL_RenderSetClipRect(renderer, &band);
        backdrop_lake_draw(renderer, &sheet->lake_backdrop, &sheet->lighting, camera_px, time);
    }
    SDL_RenderSetClipRect(renderer, NULL);

    /* The sun-warmed haze at the top of the arch and the sill's bright light. */
    lighting_glow(renderer, &sheet->lighting, GLOW_MOON, mid, top + half_w, 230);

    /* Flakes drifting through the light, only inside the opening. */
    for (int i = 0; i < FLAKES; i++) {
        const uint32_t h = hash2(i, 7, 0xf1a4u);
        const float fall = fmodf(time * (14.0f + (float)(h & 7u) * 2.0f) + (float)(h >> 8 & 255u), (float)(bottom - top));
        const int y = top + (int)fall;
        const int x = mid - half_w + (int)(h >> 4) % (2 * half_w) + (int)(3.0f * sinf(time * 1.4f + (float)i));
        if (abs(x - mid) < half_width_at(y, top, half_w) - 2) {
            fill_square(renderer, SNOW_LIT, x, y, (h & 3u) == 0 ? 2 : 1);
        }
    }

    /* Drifts blown in over the sill: a low rolling heap of snow, lit on top, shaded under. */
    for (int x = mid - half_w; x < mid + half_w; x++) {
        const float u = (float)(x - (mid - half_w)) / (float)(2 * half_w);
        const int heap = 4 + (int)(5.0f * sinf(u * 9.0f + 1.0f) + 3.0f * sinf(u * 23.0f)) + (int)(hash2(x, 3, 0x5a0u) % 2u);
        for (int d = 0; d < heap && d < 12; d++) {
            fill_square(renderer, d == heap - 1 ? SNOW_LIT : (d > heap - 4 ? SNOW_SHADE : SNOW_DEEP), x, bottom - 1 - d, 1);
        }
    }

    /* The rock lip: LIP_PX of grained rock hugging the arch on both sides, lit on its left, with a dark outline against the day; a cap over the apex. */
    for (int y = top - LIP_PX; y < bottom; y++) {
        const int half = y < top ? 0 : half_width_at(y, top, half_w);
        for (int depth = 0; depth < LIP_PX; depth++) {
            const int left_x = mid - half - 1 - depth;
            const int right_x = mid + half + depth;
            fill_square(renderer, rock_at(left_x, y, y < top ? depth + 1 : depth, true), left_x, y, 1);
            fill_square(renderer, rock_at(right_x, y, y < top ? depth + 1 : depth, false), right_x, y, 1);
        }
        if (y < top) {                                       /* over the apex the two lips meet */
            for (int x = mid - 1; x <= mid; x++) {
                fill_square(renderer, y == top - LIP_PX ? ROCK_OUTLINE : ROCK_BODY, x, y, 1);
            }
        }
    }

    /* Fangs of rock hanging from the top of the arch, longer toward the middle. */
    for (int i = 0; i < FANGS; i++) {
        const uint32_t h = hash2(i, 11, 0xfa49u);
        const float u = ((float)i + 0.5f) / (float)FANGS;
        const int x = mid - half_w + (int)(u * (float)(2 * half_w));
        const int base = top + (int)((float)half_w * (1.0f - sqrtf(fmaxf(1.0f - (2.0f * u - 1.0f) * (2.0f * u - 1.0f), 0.0f))));
        const int len = 4 + (int)(h % 10u);
        for (int d = 0; d < len; d++) {
            const int w = (len - d) / 3;
            for (int dx = -w; dx <= w; dx++) {
                fill_square(renderer, d == len - 1 || dx == -w ? ROCK_OUTLINE : (dx < 0 ? ROCK_LIT : ROCK_BODY), x + dx, base + d, 1);
            }
        }
    }
}
