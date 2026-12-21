/*
 * draw_falls_peek.c - The way into Arctic Falls (see draw_falls_peek.h).
 */
#include "render/draw_falls_peek.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/text.h"

#define INK        0x0a2438
#define SNOW_HI    0xfaffff
#define SNOW       0xe6f6fa
#define SNOW_SH    0xb4d8e6
#define WOOD_LIT   0x9c6a44
#define WOOD       0x7a5034
#define WOOD_DEEP  0x3a2418
#define ICE_PALE   0xe4f8ff
#define ICE_MID    0xb8ecf6
#define ICE_BODY   0x8cd6e4
#define ICE_DEEP   0x58b2cf

#define HALF            (FALLS_PEEK_WIDTH / 2)
#define TIERS           3
#define TIER_H          22          /* each tier of the falls is this tall... */
#define TIER_FOOT       20          /* ...the lowest begins this far over the floor (the pool and the mist are under it) */
#define LEDGE_H         3

/* The glacier's ramp, from the deep teal of a shaded facet to the pale blue of a lit one (backdrop_falls.c's own). */
static const uint32_t k_facet[6] = { 0x123f58, 0x1a5774, 0x26729a, 0x3790b6, 0x58b2cf, 0x8cd6e4 };

static unsigned grain(int x, int y)
{
    unsigned h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    return h ^ (h >> 15);
}

static void rect(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    for (int dy = 0; dy < h; dy++) {
        fill_row(renderer, x, y + dy, w, rgb);
    }
}

/* The half width of the cliff `dy` rows over the floor: a broad foot narrowing to a flat crown. */
static int cliff_half(int dy)
{
    const float v = (float)dy / (float)FALLS_PEEK_HEIGHT;
    return (int)((float)(HALF - 1) * (1.0f - 0.36f * v * v * v));
}

/* The cliff: facets of blue ice in cells that lean with the slope, lit on the right and shaded on the left, a snow crown, a bright rim on the lit edge, inked round. */
static void cliff(SDL_Renderer *renderer, int mid, int floor_y)
{
    for (int dy = 0; dy < FALLS_PEEK_HEIGHT; dy++) {
        const int half = cliff_half(dy);
        const int y = floor_y - 1 - dy;
        for (int x = mid - half; x <= mid + half; x++) {
            const unsigned g = grain(x, y);
            const int u = x - mid + 200 + dy / 2;                                                 /* parallelogram facets: cells that lean with the slope */
            const int v = dy - (x - mid + 200) / 3 + 100;
            const float side = (float)(x - (mid - half)) / (float)(2 * half);                    /* 0 on the shaded left, 1 on the lit right */
            int idx = (int)(grain(u / 9, v / 9) % 3u) + (int)(side * 3.0f);
            if ((g & 15u) == 4u) {
                idx += 1;
            }
            idx = idx < 0 ? 0 : (idx > 5 ? 5 : idx);
            uint32_t colour = k_facet[idx];
            if (mid + half - x < 2) {
                colour = k_facet[5];                                                             /* the lit edge */
            }
            if (dy > FALLS_PEEK_HEIGHT - 9 - (int)(g & 3u) || (dy > 52 && (g & 31u) == 5u && side > 0.4f)) {
                colour = (g & 1u) != 0u ? SNOW_HI : SNOW;                                        /* the crown, and a patch or two lower down */
            }
            if (x == mid - half || x == mid + half || dy == FALLS_PEEK_HEIGHT - 1) {
                colour = INK;
            }
            fill_square(renderer, colour, x, y, 1);
        }
    }
}

/* One tier of the frozen falls: a ribbon of pale ice from `top` rows over the floor down `TIER_H` rows, `w` wide at the middle `cx`, with streaks, a glint running down it and a ledge with
 * icicles at its foot. */
static void tier(SDL_Renderer *renderer, int cx, int w, int top, int floor_y, float time, int index)
{
    for (int dy = top - TIER_H; dy < top; dy++) {
        const int y = floor_y - 1 - dy;
        const float spread = (float)(top - 1 - dy) / (float)TIER_H;                              /* the ribbon opens as it falls */
        const int half = (w + (int)(spread * 5.0f)) / 2;
        for (int x = cx - half; x <= cx + half; x++) {
            const int rel = x - (cx - half);
            uint32_t colour = rel < 3 ? ICE_MID : (rel > 2 * half - 3 ? ICE_PALE : ((rel + index) % 4 == 0 ? ICE_DEEP : ICE_BODY));
            if (x == cx - half || x == cx + half) {
                colour = INK;
            }
            fill_square(renderer, colour, x, y, 1);
        }
    }
    for (int streak = 0; streak < 3; streak++) {                                                  /* a glint sliding down three of the streaks */
        const int at = (int)fmodf(time * 26.0f + (float)(streak * 11 + index * 7), (float)TIER_H);
        const int x = cx - w / 2 + 2 + streak * (w - 4) / 3;
        rect(renderer, SNOW_HI, x, floor_y - 1 - (top - 1 - at), 1, 3);
    }
    const int ledge_half = (w + 5) / 2 + 3;                                                       /* the ledge it spills over: a snowy lip with a fringe of icicles under it */
    const int foot_y = floor_y - 1 - (top - TIER_H);
    rect(renderer, INK, cx - ledge_half - 1, foot_y - 1, 2 * ledge_half + 3, LEDGE_H + 2);
    rect(renderer, SNOW, cx - ledge_half, foot_y, 2 * ledge_half + 1, LEDGE_H);
    rect(renderer, SNOW_HI, cx - ledge_half, foot_y, 2 * ledge_half + 1, 1);
    rect(renderer, SNOW_SH, cx - ledge_half, foot_y + LEDGE_H - 1, 2 * ledge_half + 1, 1);
    for (int x = cx - ledge_half + 1; x < cx + ledge_half; x += 3) {
        const int len = 2 + (int)(grain(x, index) % 4u);
        rect(renderer, ICE_PALE, x, foot_y + LEDGE_H, 1, len - 1);
        fill_square(renderer, ICE_DEEP, x, foot_y + LEDGE_H + len - 1, 1);
    }
}

/* The falls: three tiers, each a little to one side of the one above. */
static void falls(SDL_Renderer *renderer, int mid, int floor_y, float time)
{
    static const int k_shift[TIERS] = { -5, 4, -2 };
    static const int k_width[TIERS] = { 11, 15, 19 };
    for (int t = 0; t < TIERS; t++) {
        const int top = TIER_FOOT + TIER_H * (TIERS - t);
        tier(renderer, mid + k_shift[t], k_width[t], top, floor_y, time, t);
    }
}

/* Drifts along the foot and the mist the falls throw up: soft squares of white rising and thinning, a pure function of time. */
static void foot(SDL_Renderer *renderer, int mid, int floor_y, float time)
{
    for (int x = mid - HALF + 2; x < mid + HALF - 2; x++) {
        const int h = 2 + (int)(grain(x, 5) % 3u);
        fill_square(renderer, SNOW_HI, x, floor_y - h, 1);
        fill_square(renderer, SNOW_SH, x, floor_y - h + 1, 1);
    }
    for (int puff = 0; puff < 9; puff++) {
        const float age = fmodf(time * 0.5f + (float)puff * 0.111f, 1.0f);                       /* 0 at the foot, 1 at the top of its rise */
        const int x = mid - 14 + puff * 4 + (int)lroundf(sinf(time * 1.7f + (float)puff) * 2.0f);
        const int y = floor_y - TIER_FOOT - (int)(age * 12.0f);
        if (age < 0.8f) {
            rect(renderer, (puff & 1) != 0 ? SNOW : SNOW_SH, x, y, 2, 2);
        } else {
            fill_square(renderer, SNOW_SH, x, y, 1);
        }
    }
}

/* The signpost: two posts in the snow and a board hung between them, ARCTIC FALLS in pale capitals. */
static void sign(SDL_Renderer *renderer, int mid, int floor_y)
{
    const int tw = text_width("ARCTIC FALLS", 1);
    const int w = tw + 6;
    const int y = floor_y - 17;
    const int x0 = mid - w / 2;
    rect(renderer, INK, x0 + 2, y + 9, 4, 8);                                                    /* the posts, inked and lit on the right */
    rect(renderer, INK, x0 + w - 6, y + 9, 4, 8);
    rect(renderer, WOOD, x0 + 3, y + 9, 2, 8);
    rect(renderer, WOOD, x0 + w - 5, y + 9, 2, 8);
    rect(renderer, WOOD_LIT, x0 + 4, y + 9, 1, 8);
    rect(renderer, WOOD_LIT, x0 + w - 4, y + 9, 1, 8);
    rect(renderer, INK, x0 - 1, y - 1, w + 2, 12);                                               /* the board */
    rect(renderer, WOOD, x0, y, w, 10);
    rect(renderer, WOOD_LIT, x0, y, w, 1);
    rect(renderer, WOOD_DEEP, x0, y + 9, w, 1);
    rect(renderer, SNOW_HI, x0 + 1, y - 2, w - 2, 1);                                            /* snow along its top */
    rect(renderer, SNOW, x0 + 1, y - 1, w - 2, 1);
    const TextStyle style = text_style_plain(WOOD_DEEP, 0xe6f6fa, 0xffffff);
    text_draw(renderer, "ARCTIC FALLS", mid - tw / 2, y + 2, 1, &style);
}

void draw_falls_peek(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    const int left = origin_x + (game->goal_col + FALLS_PEEK_COLS_AFTER_POLE) * TILE_SIZE;
    if (left > view_w + 8 || left + FALLS_PEEK_WIDTH < -8) {
        return;
    }
    const int floor_y = game->goal_row * TILE_SIZE;
    const int mid = left + FALLS_PEEK_WIDTH / 2;
    cliff(renderer, mid, floor_y);
    falls(renderer, mid, floor_y, time);
    foot(renderer, mid, floor_y, time);
    sign(renderer, mid, floor_y);
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, mid, floor_y - 70, 90 + (int)(10.0f * sinf(time * 2.0f)));
}
