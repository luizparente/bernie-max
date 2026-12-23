/*
 * draw_hot_fog.[ch] - The fog banks (see draw_hot_fog.h).
 */
#include "render/draw_hot_fog.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define FOG_LAYERS 3
#define FOG_SPAN   320          /* the widest a bank's columns are kept for */
#define FOG_NONE   10000        /* a column the layer does not reach */
#define EDGE    0x54587c
#define EDGE_HI 0x8a86a8

typedef struct Layer {
    int from, width;            /* the screen columns it spans */
    int top[FOG_SPAN], bottom[FOG_SPAN];
} Layer;

static int larger(int a, int b)
{
    return a > b ? a : b;
}

/* Whether world point (x, y) is under a pool's skin: the bed down there is no platform. */
static bool drowned(const HotPoolField *field, float x, float y)
{
    for (int i = 0; i < MAX_HOT_POOLS; i++) {
        const Rect *pool = &field->pools[i];
        if (pool->w > 0.0f && x >= pool->x && x < pool->x + pool->w && y > pool->y) {
            return true;
        }
    }
    return false;
}

/* How far the gust has cleared by now, in px ahead of the fan (0: no gust). */
static float cleared(const FanGust *gust)
{
    if (!gust->active) {
        return 0.0f;
    }
    const float t = gust->age / (gust->charged ? FAN_CHARGED_TIME : FAN_GUST_TIME);
    return (gust->charged ? 260.0f : 100.0f) * clampf(0.3f + t, 0.0f, 1.0f);
}

/* How much of the fog is left at world point (wx, wy), 0..16: the gust opens a clean wedge with a rounded head and a dithered lip. */
static int left_by_gust(const FanGust *gust, float wx, float wy)
{
    const float reach = cleared(gust);
    const float ahead = (wx - gust->pos.x) * (float)gust->dir;
    if (reach <= 0.0f || ahead <= -14.0f || ahead >= reach) {
        return 16;
    }
    float wide = (gust->charged ? 28.0f : 16.0f) + maxf(ahead, 0.0f) * 0.12f;
    const float head = clampf((ahead - (reach - wide)) / wide, 0.0f, 1.0f);            /* round at the far end... */
    const float tail = clampf(-ahead / 14.0f, 0.0f, 1.0f);                              /* ...and behind the fan */
    wide *= sqrtf(maxf(1.0f - head * head - tail * tail, 0.0f));
    return (int)(clampf((fabsf(wy - gust->pos.y) - wide) / 7.0f, 0.0f, 1.0f) * 16.0f);
}

/* One layer of a bank as the rows each screen column of it covers: the union of a row of overlapping round billows, so every side of it is a curve. */
static void shape_layer(Layer *out, int bank, int layer, SDL_Rect box, float time)
{
    const float deep = (float)box.h;
    const float base = (float)box.y + deep * (0.68f + 0.11f * (float)layer);
    const float big = clampf(deep * (0.23f - 0.035f * (float)layer), 5.0f, 19.0f);
    const float stand = deep * (0.40f - 0.13f * (float)layer);                          /* how high the billows' middles ride over the base */
    const float drift = sinf(time * (0.35f + 0.12f * (float)layer) + (float)(bank + layer)) * 5.0f;
    const int count = 2 + (int)((float)box.w / (big * 1.2f));
    out->from = box.x - 32;
    out->width = mini(box.w + 64, FOG_SPAN);
    for (int i = 0; i < out->width; i++) {
        out->top[i] = FOG_NONE;
        out->bottom[i] = -FOG_NONE;
    }
    for (int k = 0; k < count; k++) {
        const uint32_t h = hash2(bank * 8 + layer, k, 0xf06fu);
        const float u = ((float)k + 0.25f + (float)(h & 63u) / 128.0f) / (float)count;
        const float ends = clampf(minf(u, 1.0f - u) * 3.2f + 0.3f, 0.0f, 1.0f);         /* small and low at its two ends, heaped within */
        const float r = big * (0.7f + (float)((h >> 8) & 63u) / 90.0f) * (0.55f + 0.45f * ends);
        const float cx = (float)box.x + u * (float)box.w + drift;
        const float cy = base - stand * ends * (0.5f + (float)((h >> 16) & 63u) / 120.0f);
        const float belly = base - cy + r * 0.3f;                                       /* how far the same billow hangs under its middle */
        for (int x = (int)ceilf(cx - r * 1.2f); x <= (int)(cx + r * 1.2f); x++) {
            const int i = x - out->from;
            if (i < 0 || i >= out->width) {
                continue;
            }
            const float dx = ((float)x - cx) / r;
            if (fabsf(dx) < 1.0f) {                                                     /* a round crest... */
                out->top[i] = mini(out->top[i], (int)lroundf(cy - r * sqrtf(1.0f - dx * dx)));
            }
            const float low = dx / 1.2f;                                                /* ...over a wider, shallower round belly */
            if (fabsf(low) < 1.0f) {
                const int bottom = (int)lroundf(cy + belly * sqrtf(1.0f - low * low));
                out->bottom[i] = larger(out->bottom[i], bottom);
                out->top[i] = mini(out->top[i], fabsf(dx) < 1.0f ? out->top[i] : (int)lroundf(cy + (fabsf(dx) - 1.0f) * r * 0.9f));
            }
        }
    }
}

static int top_at(const Layer *layer, int x)
{
    const int i = x - layer->from;
    return i >= 0 && i < layer->width ? layer->top[i] : FOG_NONE;
}

static int bottom_at(const Layer *layer, int x)
{
    const int i = x - layer->from;
    return i >= 0 && i < layer->width ? layer->bottom[i] : -FOG_NONE;
}

/* Whether (x, y) is well inside a layer, past its soft rim. */
static bool inside(const Layer *layer, int x, int y)
{
    return y >= top_at(layer, x) + 2 && y <= bottom_at(layer, x) - 3;
}

/* The tone of the layer's pixel (x, y) as an index (lit lip, its second step, body, thinner underside), or -1 where it has none. The crest is crisp (one dithered pixel), so each billow
 * reads; the underside and the two ends thin away through the dither. */
static int tone_at(const Layer *layer, int x, int y)
{
    const int top = top_at(layer, x), bottom = bottom_at(layer, x);
    if (y < top || y > bottom) {
        return -1;
    }
    const int under = y - top, over = bottom - y;
    int cover = over < 5 ? (over + 1) * 3 : 16;
    if (under == 0) {
        cover = mini(cover, 9);
    }
    if (top_at(layer, x - 2) == FOG_NONE || top_at(layer, x + 2) == FOG_NONE) {
        cover = mini(cover, 8);
    }
    const int grain = bayer4(x, y);
    if (grain >= cover) {
        return -1;
    }
    if (under < 3) {
        return 0;
    }
    if (under < 6 || (under < 9 && grain < 8)) {
        return 1;
    }
    return over < 7 ? 3 : 2;
}

/* A row at a time, pixels of one tone run together into one fill. */
static void fill_layer(SDL_Renderer *renderer, const FanGust *gust, const Layer *layer, int index, int origin_x, int view_w, float there)
{
    static const uint32_t k_lip[FOG_LAYERS] = { 0xd4c4e0, 0xeadcea, 0xfff4ee };
    static const uint32_t k_body[FOG_LAYERS] = { 0x9c8cb8, 0xc0aecc, 0xe4d4e2 };
    static const int k_alpha[FOG_LAYERS] = { 104, 92, 96 };
    const int alpha[4] = { k_alpha[index] + 66, k_alpha[index] + 14, k_alpha[index], k_alpha[index] * 2 / 3 };
    const uint32_t rgb[4] = { k_lip[index], k_lip[index], k_body[index], k_body[index] };
    const int from = larger(layer->from, 0), to = mini(layer->from + layer->width, view_w);
    int first = FOG_NONE, last = -FOG_NONE;
    for (int i = 0; i < layer->width; i++) {
        first = mini(first, layer->top[i]);
        last = larger(last, layer->bottom[i]);
    }
    for (int y = larger(first, 0); y <= mini(last, SCREEN_H - 1); y++) {
        int run = -1, start = from;
        for (int x = from; x <= to; x++) {
            int tone = x < to ? tone_at(layer, x, y) : -1;
            if (tone >= 0 && bayer4(x + 2, y + 1) >= left_by_gust(gust, (float)(x - origin_x), (float)y)) {
                tone = -1;
            }
            if (tone == run) {
                continue;
            }
            if (run >= 0) {
                SDL_SetRenderDrawColor(renderer, (uint8_t)(rgb[run] >> 16), (uint8_t)(rgb[run] >> 8), (uint8_t)rgb[run], (uint8_t)((float)alpha[run] * there));
                const SDL_Rect span = { start, y, x - start, 1 };
                SDL_RenderFillRect(renderer, &span);
            }
            run = tone;
            start = x;
        }
    }
}

/* One pixel of an edge showing through: only where the fog really lies, so no line ever runs on into clear air. */
static void hint(SDL_Renderer *renderer, const Layer *layers, uint32_t rgb, int x, int y)
{
    for (int i = 0; i < FOG_LAYERS; i++) {
        if (inside(&layers[i], x, y)) {
            fill_square(renderer, rgb, x, y, 1);
            return;
        }
    }
}

/* ...and the faint lip of what moves or cuts inside a bank: rafts, logs, decks and the rock points. */
static void outline_hazards(SDL_Renderer *renderer, const Hotsprings *springs, const Layer *layers, const Rect *bank, int origin_x)
{
    for (int i = 0; i < MAX_MOVERS; i++) {
        const Mover *mover = &springs->movers.items[i];
        if (!mover->active || mover->pos.x + mover->width < bank->x || mover->pos.x > bank->x + bank->w || mover->pos.y < bank->y - 8.0f || mover->pos.y > bank->y + bank->h + 8.0f) {
            continue;
        }
        for (int px = 0; px < to_pixel(mover->width); px++) {
            hint(renderer, layers, (px & 3) == 3 ? EDGE_HI : EDGE, origin_x + to_pixel(mover->pos.x) + px, to_pixel(mover->pos.y));
        }
    }
    for (int i = 0; i < MAX_SPIKES; i++) {
        const Spike *spike = &springs->spikes.items[i];
        const float width = (float)(spike->tiles * TILE_SIZE);
        if (!spike->active || spike->feet.x + width < bank->x || spike->feet.x > bank->x + bank->w || spike->feet.y < bank->y || spike->feet.y > bank->y + bank->h + 16.0f) {
            continue;
        }
        for (int px = 4; px < to_pixel(width); px += 4) {
            hint(renderer, layers, EDGE, origin_x + to_pixel(spike->feet.x) + px, to_pixel(spike->feet.y) - 14 + (px & 4) / 2);
        }
    }
}

/* Inside the bank the lips of floors and ledges keep a faint, broken outline. */
static void outline_floors(SDL_Renderer *renderer, const Game *game, const Layer *layers, const Rect *bank, int origin_x)
{
    const int col0 = to_pixel(bank->x - 24.0f) / TILE_SIZE, col1 = to_pixel(bank->x + bank->w + 24.0f) / TILE_SIZE;
    for (int col = col0; col <= col1; col++) {
        for (int row = 1; row < game->map.rows; row++) {
            const TileType tile = tilemap_get(&game->map, col, row);
            const bool floor = (tilemap_is_solid(&game->map, col, row) && !tilemap_is_solid(&game->map, col, row - 1)) || tile == TILE_SHELF;
            const int y = row * TILE_SIZE;
            if (!floor || drowned(&game->hotsprings.pools, (float)(col * TILE_SIZE) + 8.0f, (float)y)) {
                continue;
            }
            const int x = origin_x + col * TILE_SIZE;
            for (int px = 1; px < TILE_SIZE; px += 4) {
                hint(renderer, layers, (px & 8) != 0 ? EDGE_HI : EDGE, x + px, y);
            }
            for (int side = 0; side < 2; side++) {                          /* a ledge's end drops a few pixels */
                const int next = side == 0 ? col - 1 : col + 1;
                if (!tilemap_is_solid(&game->map, next, row) && tilemap_get(&game->map, next, row) != TILE_SHELF) {
                    for (int py = 2; py < 7; py += 2) {
                        hint(renderer, layers, EDGE, x + side * (TILE_SIZE - 1), y + py);
                    }
                }
            }
        }
    }
}

void draw_hot_fog(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    const FanGust *gust = &game->hotsprings.gust;
    for (int i = 0; i < MAX_HOT_FOGS; i++) {
        const Rect *bank = &game->hotsprings.pools.fogs[i];
        if (bank->w <= 0.0f) {
            continue;
        }
        const int left = origin_x + to_pixel(bank->x);
        const int width = to_pixel(bank->w);
        if (left > view_w + 32 || left + width < -32) {
            continue;
        }
        const float there = 1.0f - clampf(game->hotsprings.fog_clear[i], 0.0f, 1.0f);       /* a bank the fan has blown away drifts back over its last second */
        if (there <= 0.0f) {
            continue;
        }
        static Layer layers[FOG_LAYERS];
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (int layer = 0; layer < FOG_LAYERS; layer++) {
            shape_layer(&layers[layer], i, layer, (SDL_Rect){ left, to_pixel(bank->y), width, to_pixel(bank->h) }, time);
            fill_layer(renderer, gust, &layers[layer], layer, origin_x, view_w, there);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        outline_hazards(renderer, &game->hotsprings, layers, bank, origin_x);
        outline_floors(renderer, game, layers, bank, origin_x);
    }
}
