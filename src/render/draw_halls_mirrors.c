/*
 * draw_halls_mirrors.[ch] - The mirrors of the Snow Queen's Halls (see draw_halls_mirrors.h).
 */
#include "render/draw_halls_mirrors.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "render/draw_halls_shardfall.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/paint.h"
#include "world/tilemap.h"

#define INK        0x1c1640
#define GOLD_HI    0xfff0a0
#define GOLD       0xe6ae32
#define GOLD_DEEP  0x94601a
#define SILVER_HI  0xf6f9ff
#define SILVER     0xb8c4e0
#define SILVER_SH  0x6c76a2
#define RIM        4
#define REFLECT_DX 13       /* the picture in a mirror stands a little aside and well up: behind him, on the floor that goes back into the glass */
#define REFLECT_DY 9
#define GLASS_FLOOR 10      /* rows of floor seen at the foot of a glass */
#define FLOOR_DEPTH 14

static SDL_Texture *g_before;      /* what the renderer drew on before the capture began */

bool halls_capture_begin(SDL_Renderer *renderer, const SpriteSheet *sheet)
{
    if (sheet->halls_capture == NULL) {
        return false;
    }
    g_before = SDL_GetRenderTarget(renderer);
    if (SDL_SetRenderTarget(renderer, sheet->halls_capture) != 0) {
        return false;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    return true;
}

void halls_capture_end(SDL_Renderer *renderer)
{
    SDL_SetRenderTarget(renderer, g_before);
}

static void rect(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    for (int dy = 0; dy < h; dy++) {
        fill_row(renderer, x, y + dy, w, rgb);
    }
}

static void tint(SDL_Renderer *renderer, uint32_t rgb, int alpha, int x, int y, int w, int h)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, (Uint8)alpha);
    const SDL_Rect r = { x, y, w, h };
    SDL_RenderFillRect(renderer, &r);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

/* How far in from the side row `dy` of an arched glass `w` wide begins (the top is a half ellipse). */
static int arch_inset(int w, int dy)
{
    const int arch = w / 3;
    if (dy >= arch) {
        return 0;
    }
    const float v = 1.0f - ((float)dy + 0.5f) / (float)arch;
    return (int)lroundf((float)w * 0.5f * (1.0f - sqrtf(1.0f - v * v)));
}

/* One row of what stands before the glass, seen in it. */
static void reflect_row(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int w, int shift, int alpha, uint32_t mod)
{
    if (sheet->halls_capture == NULL || y + REFLECT_DY < 0 || y + REFLECT_DY >= SCREEN_H) {
        return;
    }
    int left = x, right = x + w;
    int src = left - REFLECT_DX + shift;
    if (src < 0) {
        left -= src;
        src = 0;
    }
    if (src + (right - left) > sheet->view_w) {
        right = left + sheet->view_w - src;
    }
    if (right <= left) {
        return;
    }
    const SDL_Rect from = { src, y + REFLECT_DY, right - left, 1 }, to = { left, y, right - left, 1 };
    SDL_SetTextureBlendMode(sheet->halls_capture, SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(sheet->halls_capture, (Uint8)alpha);
    SDL_SetTextureColorMod(sheet->halls_capture, (Uint8)(mod >> 16), (Uint8)(mod >> 8), (Uint8)mod);
    SDL_RenderCopy(renderer, sheet->halls_capture, &from, &to);
}

/* The bare glass: the far wall of the hall seen back, deep blue at the top paling to lilac at the foot, with two pillars and their candles, and two slanting gleams. */
static void glass(SDL_Renderer *renderer, int x, int y, int w, int h, bool true_one)
{
    static const uint32_t k_true[6] = { 0x3a4a9c, 0x4a62b4, 0x5e7cc8, 0x769ad8, 0x94b6e8, 0xb4d0f4 };
    static const uint32_t k_false[6] = { 0x2c2c68, 0x34387a, 0x3e468c, 0x4a569c, 0x5868ac, 0x667abc };
    const uint32_t *ramp = true_one ? k_true : k_false;
    for (int dy = 0; dy < h; dy++) {
        const int in = arch_inset(w, dy);
        const float t = (float)dy / (float)h * 5.0f;
        const int band = (int)t;
        for (int dx = in; dx < w - in; dx++) {
            const bool next = (t - (float)band) * 16.0f > (float)bayer4(x + dx, y + dy);
            uint32_t colour = ramp[band + (next && band < 5 ? 1 : 0)];
            const int pillar = (dx + w / 8) % (w / 2);
            if (pillar < 6 && dy > h / 4) {
                colour = ramp[pillar < 2 ? 1 : (pillar < 4 ? 4 : 2)];
            }
            const int gleam = dx + dy / 2;
            if ((gleam > w / 3 && gleam < w / 3 + 5) || (gleam > w / 3 + 8 && gleam < w / 3 + 11)) {
                if (true_one || bayer4(x + dx, y + dy) < 6) {
                    colour = true_one ? 0xd8ecff : 0x8894cc;
                }
            }
            fill_square(renderer, colour, x + dx, y + dy, 1);
        }
    }
}

/* The floor as it goes back into the glass: the images stand on it, farther off than what throws them. */
static void glass_floor(SDL_Renderer *renderer, int x, int y, int w, int h, bool true_one)
{
    for (int dy = h - GLASS_FLOOR; dy < h; dy++) {
        const int k = dy - (h - GLASS_FLOOR);
        for (int dx = 0; dx < w; dx++) {
            const bool gleam = (dx + dy * 2) % 19 < 2;
            uint32_t colour = k == 0 ? 0xdcecff : (k < 3 ? (gleam ? 0xc4dcfc : 0x7c9cd8) : (gleam ? 0x8cace4 : 0x5874bc));
            if (!true_one) {
                colour = k == 0 ? 0x7c74b8 : (k < 3 ? 0x4c4c90 : 0x3a3a7c);
            }
            fill_square(renderer, colour, x + dx, y + dy, 1);
        }
    }
}

/* The glass laid over what it shows: a thin dithered veil of its own colour, soft bright bands that creep down it, and the slanting gleams of the polish: nothing seen through these can be taken for a thing
 * standing in the room. */
static void glaze(SDL_Renderer *renderer, int x, int y, int w, int h, bool true_one, float time)
{
    const int creep = (int)(time * 5.0f);
    for (int dy = 0; dy < h; dy++) {
        const int in = arch_inset(w, dy);
        const bool band = (dy + creep) % 13 < 2;
        for (int dx = in; dx < w - in; dx++) {
            const int at = bayer4(x + dx, y + dy);
            if (band && at < (true_one ? 7 : 4)) {
                fill_square(renderer, true_one ? 0xc8e0ff : 0x8c84c8, x + dx, y + dy, 1);
            } else if (at < (true_one ? 2 : 6)) {
                fill_square(renderer, true_one ? 0x6c8cd0 : 0x2c2c68, x + dx, y + dy, 1);
            }
            const int gleam = dx + dy / 2;
            if ((gleam > w / 3 && gleam < w / 3 + 4) || (gleam > w / 3 + 7 && gleam < w / 3 + 9)) {
                if (at < (true_one ? 9 : 3)) {
                    fill_square(renderer, true_one ? 0xf0f8ff : 0x9c98d0, x + dx, y + dy, 1);
                }
            }
        }
    }
}

/* The gold frame round an arched glass at (x, y), w x h, with a snowflake crest and two feet on the wall's skirting. */
static void frame(SDL_Renderer *renderer, int x, int y, int w, int h)
{
    for (int dy = -RIM; dy < h + RIM; dy++) {
        const int in = arch_inset(w + 2 * RIM, dy + RIM);
        const int hole = dy >= 0 && dy < h ? arch_inset(w, dy) : -1;
        for (int dx = -RIM + in; dx < w + RIM - in; dx++) {
            if (hole >= 0 && dx >= hole && dx < w - hole) {
                continue;
            }
            const bool outer = dy == -RIM || dy == h + RIM - 1 || dx == -RIM + in || dx == w + RIM - in - 1;
            const bool inner = hole >= 0 && (dx == hole - 1 || dx == w - hole);
            const int bead = (dx + dy + 64) % 6;
            uint32_t colour = dx > w / 2 || dy < 2 ? GOLD : GOLD_DEEP;
            if (bead == 0) {
                colour = GOLD_HI;
            } else if (bead == 3) {
                colour = GOLD_DEEP;
            }
            if (outer || inner) {
                colour = INK;
            }
            fill_square(renderer, colour, x + dx, y + dy, 1);
        }
    }
    static const char *const k_flake[11] = {
        ".....k.....", "..k.kGk.k..", ".kGkkGkkGk.", "..kGkGkGk..", ".kkkGWGkkk.", "kGGGWWWGGGk", ".kkkGWGkkk.", "..kGkGkGk..", ".kGkkGkkGk.", "..k.kGk.k..", ".....k....."
    };
    const int cx = x + w / 2 - 5, cy = y - RIM - 6;
    for (int row = 0; row < 11; row++) {
        for (int col = 0; col < 11; col++) {
            const char c = k_flake[row][col];
            if (c != '.') {
                fill_square(renderer, c == 'k' ? INK : (c == 'W' ? 0xffffff : GOLD_HI), cx + col, cy + row, 1);
            }
        }
    }
    for (int side = 0; side < 2; side++) {                              /* carved corner knots at the foot */
        const int bx = side == 0 ? x - RIM - 1 : x + w - 2;
        rect(renderer, INK, bx, y + h - 3, 7, 9);
        rect(renderer, side == 0 ? GOLD_DEEP : GOLD, bx + 1, y + h - 2, 5, 7);
        rect(renderer, GOLD_HI, bx + 3, y + h - 1, 2, 2);
    }
}

/* What a false mirror shows that is not there: an arched doorway with a gold ring, or a ledge of snow-capped ice. Drawn row by row with the ripple, inside the glass. */
static void false_thing(SDL_Renderer *renderer, HallsPropKind kind, int x, int dy, int y, int w, int h, int shift)
{
    if (kind == QPROP_MIRROR_DOOR) {
        const int top = h - 66, dw = 36, left = w / 2 - dw / 2;
        if (dy < top) {
            return;
        }
        const int k = dy - top;
        const int in = arch_inset(dw, k);
        const int x0 = x + left + in + shift, x1 = x + left + dw - in + shift;
        if (x1 - x0 < 2) {
            return;
        }
        fill_row(renderer, x0, y, x1 - x0, 0xc8a860);                    /* its gilt frame... */
        if (k < 3 || x1 - x0 < 8) {
            return;
        }
        fill_row(renderer, x0 + 3, y, x1 - x0 - 6, 0x1c1848);            /* ...standing ajar on a warm light that is not there */
        const int mid = x + left + dw / 2 + shift;
        const int leaf = x0 + 3;
        if (mid - 2 > leaf) {
            fill_row(renderer, leaf, y, mid - 2 - leaf, (k % 18 == 16 || k % 18 == 4) ? 0xa894d0 : 0x7464ac);
        }
        fill_row(renderer, mid - 2, y, 1, 0xe0d0ff);
        fill_row(renderer, mid, y, 5 + (k > 30 ? 2 : 0), k % 2 ? 0xffe4a0 : 0xfff2c8);
        if (dy >= h - 30 && dy < h - 26) {
            fill_row(renderer, mid - 7, y, 3, 0xffe080);                 /* the handle */
        }
        return;
    }
    const int ledge = h - 40;
    if (dy < ledge || dy >= ledge + 9) {
        return;
    }
    const int k = dy - ledge;
    const int x0 = x + 10 + shift + (k > 6 ? k - 6 : 0), lw = w - 20 - (k > 6 ? 2 * (k - 6) : 0);
    fill_row(renderer, x0, y, lw, k == 0 ? 0xe8f0ff : (k < 3 ? 0xb0c4ec : (k == 3 ? 0xd0a850 : 0x7c88c0)));
}

/* The crawling edge of a false mirror: pink and cyan sparks running round the inside of the glass. */
static void shimmer_edge(SDL_Renderer *renderer, int x, int y, int w, int h, float time)
{
    for (int dy = 0; dy < h; dy++) {
        const int in = arch_inset(w, dy);
        const int wave = (int)lroundf(sinf((float)dy * 0.45f + time * 5.0f) * 1.5f);
        const int run = ((dy + (int)(time * 24.0f)) % 9 + 9) % 9;
        const uint32_t left = run < 3 ? 0xff86c4 : (run < 5 ? 0xffffff : 0x70d0f0);
        const uint32_t right = run < 3 ? 0x70d0f0 : (run < 5 ? 0xffffff : 0xff86c4);
        if (run != 8) {
            fill_square(renderer, left, x + in + 2 + wave, y + dy, 2);
            fill_square(renderer, right, x + w - in - 4 + wave, y + dy, 2);
        }
    }
    for (int i = 0; i < 6; i++) {
        const float phase = fmodf(time * 0.7f + (float)i * 0.37f, 1.0f);
        const int sy = y + 8 + (int)(fmodf((float)i * 0.61f, 1.0f) * (float)(h - 16));
        const int sx = x + (i % 2 ? 3 : w - 4);
        if (phase < 0.5f) {
            const int arm = phase < 0.25f ? 2 : 1;
            for (int a = -arm; a <= arm; a++) {
                fill_square(renderer, 0xffd8f0, sx + a, sy, 1);
                fill_square(renderer, 0xffd8f0, sx, sy + a, 1);
            }
            fill_square(renderer, 0xffffff, sx, sy, 1);
        }
    }
}

static void mirror(SDL_Renderer *renderer, const SpriteSheet *sheet, HallsPropKind kind, int x, int y, int w, int h, float time)
{
    const bool true_one = kind == QPROP_MIRROR || kind == QPROP_SLIDING_PANEL;
    glass(renderer, x, y, w, h, true_one);
    glass_floor(renderer, x, y, w, h, true_one);
    for (int dy = 0; dy < h - 3; dy++) {
        const int in = arch_inset(w, dy);
        if (true_one) {
            reflect_row(renderer, sheet, x + in, y + dy, w - 2 * in, 0, 215, 0xacc8ff);
        } else {
            const int shift = (int)lroundf(sinf((float)dy * 0.55f + time * 3.6f) * 3.0f);
            if ((dy + (int)(time * 10.0f)) % 5 != 0) {                  /* whole rows are missing from a false one */
                reflect_row(renderer, sheet, x + in, y + dy, w - 2 * in, shift, 130, 0x8c70d8);
            }
        }
    }
    glaze(renderer, x, y, w, h, true_one, time);
    if (!true_one) {
        for (int dy = 0; dy < h; dy++) {
            false_thing(renderer, kind, x, dy, y + dy, w, h, (int)lroundf(sinf((float)dy * 0.3f + time * 3.6f)));
        }
        shimmer_edge(renderer, x, y, w, h, time);
    } else {
        for (int i = 0; i < 16; i++) {                                  /* the polish: a crisp glint where the light strikes it, upper right */
            fill_square(renderer, 0xffffff, x + w - 6 - i / 2, y + w / 4 + i, 1);
        }
    }
    frame(renderer, x, y, w, h);
}

/* A mirror panel on a silver rail: `state` 1 the warning (it flashes and rings), 2 slid aside off the dark doorway it covered. */
static void sliding_panel(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int w, int h, int state, int open, float time)
{
    if (open > 0) {
        rect(renderer, INK, x, y, w, h);
        for (int i = 0; i < 14; i++) {
            fill_square(renderer, i % 3 ? 0x5e7cc8 : 0xd8ecff, x + 4 + (i * 13) % (w - 8), y + 6 + (i * 29) % (h - 12), 1);
        }
    }
    const int px = x + open;
    glass(renderer, px, y + 2, w, h - 2, true);
    for (int dy = w / 3; dy < h - 2; dy++) {
        reflect_row(renderer, sheet, px, y + 2 + dy, w, 0, 215, 0xacc8ff);
    }
    for (int dy = 2; dy < h; dy++) {                                    /* the same creeping bands as the standing mirrors */
        if ((dy + (int)(time * 5.0f)) % 13 < 2) {
            for (int dx = 0; dx < w; dx++) {
                if (bayer4(px + dx, y + dy) < 7) {
                    fill_square(renderer, 0xc8e0ff, px + dx, y + dy, 1);
                }
            }
        }
    }
    for (int dy = 0; dy < h; dy++) {                                   /* its silver stiles */
        for (int k = 0; k < 3; k++) {
            fill_square(renderer, k == 0 ? INK : (k == 1 ? SILVER_SH : SILVER), px - 3 + k, y + dy, 1);
            fill_square(renderer, k == 0 ? SILVER_HI : (k == 1 ? SILVER : INK), px + w + k, y + dy, 1);
        }
    }
    for (int rail = 0; rail < 2; rail++) {
        const int ry = rail == 0 ? y - 5 : y + h - 1;
        rect(renderer, INK, x - 8, ry, 2 * w + 8, 6);
        rect(renderer, SILVER, x - 7, ry + 1, 2 * w + 6, 2);
        rect(renderer, SILVER_SH, x - 7, ry + 3, 2 * w + 6, 2);
        rect(renderer, SILVER_HI, x - 7, ry + 1, 2 * w + 6, 1);
        for (int k = x - 4; k < x + 2 * w - 4; k += 12) {
            rect(renderer, GOLD_HI, k, ry + 2, 2, 2);
        }
    }
    for (int i = 0; i < h - 14; i++) {                                  /* two slanting gleams across it: glass, not a door */
        const int gx = w - 6 - i * 2 / 3;
        if (gx < 2) {
            break;
        }
        fill_row(renderer, px + gx, y + 8 + i, 3, 0xf4fbff);
        if (gx > 9) {
            fill_square(renderer, 0xd0e8ff, px + gx - 6, y + 8 + i, 1);
        }
    }
    if (state == 1) {
        const bool beat = (int)(time * 10.0f) % 2 == 0;
        tint(renderer, 0xffc0e8, beat ? 80 : 30, px, y + 2, w, h - 2);
        for (int dy = 2; dy < h - 2; dy += 2) {                         /* its edges flash white */
            fill_square(renderer, 0xffffff, px + (beat ? 1 : 2), y + dy, 1);
            fill_square(renderer, 0xffffff, px + w - (beat ? 2 : 3), y + dy, 1);
        }
        for (int ring = 0; ring < 2; ring++) {                         /* the chime: rings leaving its corners */
            const int r = 6 + ring * 6 + (int)(fmodf(time * 14.0f, 6.0f));
            for (int i = 0; i < 24; i++) {
                const float a = 3.1416f + (float)i * 0.0682f;
                fill_square(renderer, ring ? 0xff86c4 : 0xffffff, px + (int)lroundf(cosf(a) * (float)r), y - 4 + (int)lroundf(sinf(a) * (float)r), 1);
                fill_square(renderer, ring ? 0xff86c4 : 0xffffff, px + w - (int)lroundf(cosf(a) * (float)r), y - 4 + (int)lroundf(sinf(a) * (float)r), 1);
            }
        }
    }
}

/* A mirror that has broken (the end of the stage): the dark board behind it, a few long splinters still caught in the rim, and the glass coming down to the floor. */
static void broken_mirror(SDL_Renderer *renderer, int x, int y, int w, int h, float age)
{
    static const int k_left[8] = { 13, 4, 9, 3, 17, 6, 11, 2 }, k_right[8] = { 5, 16, 3, 10, 4, 12, 2, 8 };   /* how far each splinter reaches in */
    static const int k_top[7] = { 7, 19, 5, 11, 23, 4, 9 }, k_foot[7] = { 14, 3, 21, 6, 9, 17, 4 };
    for (int dy = 0; dy < h; dy++) {
        const int in = arch_inset(w, dy);
        for (int dx = in; dx < w - in; dx++) {
            const int left = dx - in, right = w - in - 1 - dx;
            const int part_w = w / 7;
            const int lane = dx * 7 / w, lean = abs(dx - lane * w / 7 - part_w / 2);        /* a splinter is a long triangle: it narrows to its point */
            const int reach_top = k_top[lane] - lean * 3, reach_foot = k_foot[lane] - lean * 3;
            const int row = dy * 8 / h, off = abs(dy - row * h / 8 - h / 16);
            const bool splinter = left < k_left[row] - off * 2 || right < k_right[row] - off * 2 || dy < reach_top || h - 1 - dy < reach_foot;
            uint32_t colour = bayer4(x + dx, y + dy) < 4 ? 0x2a2458 : INK;
            if (splinter) {
                const int gleam = (dx * 2 + dy) % 23;
                colour = gleam < 2 ? 0xf6f9ff : (gleam < 9 ? 0x94b6e8 : 0x5e7cc8);
            }
            fill_square(renderer, colour, x + dx, y + dy, 1);
        }
    }
    frame(renderer, x, y, w, h);
    draw_halls_shardfall(renderer, x + w / 2, y + h / 3, y + h + RIM, age);
}

/* The way into a coin room: an oval of starlight in a gold filigree rim, on two claw feet. */
static void warp_frame(SDL_Renderer *renderer, const SpriteSheet *sheet, int cx, int floor_y, int w, int h, float time)
{
    const int cy = floor_y - 5 - h / 2;
    const float rx = (float)w / 2.0f, ry = (float)h / 2.0f;
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, cx, cy, (int)(130.0f + 30.0f * sinf(time * 2.0f)));
    for (int dy = -h / 2 - 1; dy <= h / 2 + 1; dy++) {
        for (int dx = -w / 2 - 1; dx <= w / 2 + 1; dx++) {
            const float d = sqrtf(((float)dx / rx) * ((float)dx / rx) + ((float)dy / ry) * ((float)dy / ry));
            if (d > 1.07f) {
                continue;
            }
            uint32_t colour;
            if (d > 0.99f) {
                colour = INK;
            } else if (d > 0.76f) {
                const float a = atan2f((float)dy, (float)dx);
                const int curl = (int)floorf((a + 3.1416f) * 6.0f + d * 9.0f) % 3;
                colour = curl == 0 ? GOLD_HI : (curl == 1 ? GOLD : GOLD_DEEP);
            } else if (d > 0.70f) {
                colour = INK;
            } else {
                const float swirl = atan2f((float)dy, (float)dx) * 2.0f + d * 9.0f - time * 3.0f;
                const float s = sinf(swirl);
                colour = s > 0.6f ? 0xd8f6ff : (s > 0.0f ? 0x78b4f0 : (s > -0.6f ? 0x5868c8 : 0x34307c));
                if (d < 0.18f) {
                    colour = 0xffffff;
                }
            }
            fill_square(renderer, colour, cx + dx, cy + dy, 1);
        }
    }
    static const char *const k_claw[7] = { "..kGGGk..", "..kGgGk..", ".kGGgGGk.", "kGGgggGGk", "kGkgGgkGk", "kGkkGkkGk", "kk..k..kk" };
    for (int side = 0; side < 2; side++) {
        const int x0 = cx + (side == 0 ? -w / 2 + 1 : w / 2 - 10);
        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 9; col++) {
                const char c = k_claw[row][col];
                if (c != '.') {
                    fill_square(renderer, c == 'k' ? INK : (c == 'G' ? GOLD : GOLD_DEEP), x0 + col, floor_y - 7 + row, 1);
                }
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        const float a = time * 1.4f + (float)i * 1.5708f;
        const int x = cx + (int)lroundf(cosf(a) * (rx + 4.0f)), y = cy + (int)lroundf(sinf(a) * (ry + 2.0f));
        fill_square(renderer, 0xffffff, x, y, 1);
        fill_square(renderer, 0xa8e0ff, x + 1, y, 1);
        fill_square(renderer, 0xa8e0ff, x - 1, y, 1);
        fill_square(renderer, 0xa8e0ff, x, y + 1, 1);
        fill_square(renderer, 0xa8e0ff, x, y - 1, 1);
    }
}

void draw_halls_mirrors(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &game->halls.props.items[i];
        if (!p->active) {
            continue;
        }
        const int cx = origin_x + to_pixel(p->x), foot = to_pixel(p->y);
        const int w = (int)p->w, h = (int)p->h;
        if (cx < -2 * w || cx > view_w + 2 * w) {
            continue;
        }
        switch (p->kind) {
        case QPROP_MIRROR:
        case QPROP_MIRROR_DOOR:
        case QPROP_MIRROR_LEDGE:
            if (p->state == 9) {
                broken_mirror(renderer, cx - w / 2, foot - RIM - h, w, h, p->age);
            } else {
                mirror(renderer, sheet, p->kind, cx - w / 2, foot - RIM - h, w, h, time);
            }
            break;
        case QPROP_SLIDING_PANEL:
            sliding_panel(renderer, sheet, cx - w / 2, foot - h - 5, w, h, p->state,
                          p->anchor > 0.0f ? (int)lroundf((1.0f - p->age) * (float)(w - 8)) : (p->state == 2 ? w - 8 : 0), time);       /* in play it slides with its bars */
            break;
        case QPROP_WARP_FRAME:
            warp_frame(renderer, sheet, cx, foot, w, h, time);
            break;
        default:
            break;
        }
    }
}

void draw_halls_floor_reflection(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    if (sheet->halls_capture == NULL) {
        return;
    }
    const TileMap *map = &game->map;
    SDL_SetTextureBlendMode(sheet->halls_capture, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(sheet->halls_capture, 170, 200, 255);
    for (int row = 1; row < map->rows; row++) {
        const int floor_y = row * TILE_SIZE;
        int start = -1;
        const int first = -origin_x / TILE_SIZE - 1;
        const int last = first + view_w / TILE_SIZE + 3;
        for (int col = first; col <= last + 1; col++) {
            const bool floor_here = col <= last && tilemap_get(map, col, row) == TILE_ICE && !tilemap_is_solid(map, col, row - 1);
            if (floor_here && start < 0) {
                start = col;
            }
            if (floor_here || start < 0) {
                continue;
            }
            int x0 = origin_x + start * TILE_SIZE, x1 = origin_x + col * TILE_SIZE;
            start = -1;
            x0 = x0 < 0 ? 0 : x0;
            x1 = x1 > view_w ? view_w : x1;
            for (int dy = 1; dy < FLOOR_DEPTH && floor_y + dy < SCREEN_H && x1 > x0; dy++) {
                if (dy % 5 == 4) {
                    continue;                                           /* the joints of the polish break the picture up */
                }
                const int shift = dy > 3 ? (int)lroundf(sinf((float)dy * 1.3f + time * 2.4f)) : 0;
                const SDL_Rect from = { x0, floor_y - dy, x1 - x0, 1 }, to = { x0 + shift, floor_y + dy, x1 - x0, 1 };
                SDL_SetTextureAlphaMod(sheet->halls_capture, (Uint8)(dy < 5 ? 130 : (dy < 9 ? 85 : 48)));
                SDL_RenderCopy(renderer, sheet->halls_capture, &from, &to);
            }
        }
    }
}
