/*
 * draw_sunlight_mirror.[ch] - The Sunlight Hand Mirror (see draw_sunlight_mirror.h).
 */
#include "render/draw_sunlight_mirror.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "player/player_lantern.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/paint.h"
#include "render/wreck_art.h"

#define ITEM_BEAM_HEIGHT 70
#define INK        0x1c1640
#define SUN_CORE   0xffffff
#define SUN_HOT    0xfff6b0
#define SUN        0xffd848
#define SUN_DEEP   0xf09820

/* G g d: gold leaf; S s t: silver; W l m n: the lens from glint to deep; y: a warm reflection; R r q: the ribbon; P v u: velvet; k: ink. */
static const WreckKey k_keys[] = {
    { 'G', 0xfff0a0 }, { 'g', 0xe6ae32 }, { 'd', 0x94601a }, { 'S', 0xf6f9ff }, { 's', 0xb8c4e0 }, { 't', 0x6c76a2 }, { 'W', 0xffffff }, { 'l', 0xd4f4ff },
    { 'm', 0x8cc8f4 }, { 'n', 0x5082cc }, { 'y', 0xfff2a8 }, { 'R', 0xff7468 }, { 'r', 0xd41e36 }, { 'q', 0x800c26 }, { 'P', 0xf684b4 }, { 'v', 0xbc3e7a },
    { 'u', 0x701e54 }, { 'k', INK }, { 0, 0 }
};

/* The mirror as it waits: a snowflake of gold at the crown and at either side, the oval frame, the lens with its two bright streaks, the ribboned handle. */
static const char *const k_world[] = {
    "..........G..........",
    ".......G..g..G.......",
    "........G.g.G........",
    "......ddGGgGGdd......",
    "....dGGgSSSSSgGGd....",
    "...dGgSllllllWSgGd...",
    "..dGgSllllllWWlSgGd..",
    "..dGSllllllWWlllSGd..",
    "G.dgSlllllWWllllSgd.G",
    "gGGgSllllWWllllmSgGGg",
    "G.dgSllllWlllllmSgd.G",
    "..dGSllllllllmmnSGd..",
    "..dGgSyllllllmnSgGd..",
    "...dGgSyylmmmnSgGd...",
    "....dGGgSSmmSgGGd....",
    "......ddGGgGGdd......",
    ".........dGd.........",
    "........dGGGd........",
    ".......RrdGdrR.......",
    "......RrrqGqrrr......",
    "......qr.sRr.rq......",
    ".........SrR.........",
    ".........Rrq.........",
    ".........sRr.........",
    ".........rsq.........",
    "........dGgGd........",
    ".........dgd........."
};

/* As he holds it: a tall oval in gold round a blue lens with one streak across it, a narrow neck, the long silver handle, and the red ribbon tied at the neck with its two tails flying back. */
static const char *const k_held[] = {
    "........G......",
    ".....dGGGGGd...",
    "....GGmmmmmGG..",
    "...dGmmllmmmGd.",
    "...GmmllWWmmmG.",
    "..GGmllWWlmmmGG",
    "...GmlWWllmmnG.",
    "...GmWWllmmnnG.",
    "...GmWllmmmnnG.",
    "...dGmmmmmnnGd.",
    "....GGnnnnnGG..",
    ".....dGGGGGd...",
    ".......dGd.....",
    ".RR...rRGRr....",
    "rRRRRRRrGrRr...",
    ".qrrRRr.SrrRr..",
    "..qqrr..Ssq.rr.",
    ".rrq....Ss...q.",
    "qq......Ss.....",
    ".......dGGd....",
    "........dd....."
};

static const char *const k_cushion[] = {
    "......PPPPPPPPPPPPPPPPP......",
    "..PPPPPPPPvvvvvvvPPPPPPPPP...",
    ".PPPPPvvvvvvvvvvvvvvvvvPPPPP.",
    "GPvvvvvvvvvvvvvvvvvvvvvvvvPPG",
    "gvvvvvvvvvvvvvvvvvvvvvvvvvvvg",
    "ddGgggggggggggggggggggggggGdd",
    "g.uuuuuuuuuuuuuuuuuuuuuuuuu.g"
};

static const char *const k_pedestal[] = {
    "tsssSSSSSSSSSSSSSsstt",
    "ttssssssSSSSSSSsssttt",
    "....tsSsSsSSsst......",
    "....tsSsSsSSsst......",
    "....tsSsSsSSsst......",
    "..dGgggGGGGGGGgd.....",
    "ttssssSSSSSSSSSsstt.."
};

#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

/* A pixel of light: a little short of solid, so it reads as light over whatever is behind (and is not taken for a part of the mirror). */
static void light(SDL_Renderer *renderer, uint32_t rgb, int x, int y)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, 225);
    const SDL_Rect r = { x, y, 1, 1 };
    SDL_RenderFillRect(renderer, &r);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

static void beacon(SDL_Renderer *renderer, int cx, int base_y, float time)
{
    for (int dy = 0; dy < ITEM_BEAM_HEIGHT; dy++) {
        const float t = (float)dy / (float)ITEM_BEAM_HEIGHT;
        const int half = 8 - (int)(t * 3.0f);
        const float strength = (1.0f - t) * (0.55f + 0.18f * sinf(time * 3.1f + t * 7.0f));
        for (int dx = -half; dx <= half; dx++) {
            const float edge = 1.0f - (float)abs(dx) / (float)(half + 1);
            if ((float)bayer4(cx + dx, base_y - dy) < strength * edge * 16.0f * 1.5f) {
                light(renderer, ((dx + dy) & 3) == 0 ? SUN_HOT : SUN, cx + dx, base_y - dy);
            }
        }
    }
}

/* A four-point sparkle, `arm` px each way. */
static void sparkle(SDL_Renderer *renderer, int x, int y, int arm, uint32_t tip)
{
    for (int i = arm; i >= 1; i--) {
        const uint32_t colour = i > arm / 2 ? tip : SUN_HOT;
        fill_square(renderer, colour, x - i, y, 1);
        fill_square(renderer, colour, x + i, y, 1);
        fill_square(renderer, colour, x, y - i, 1);
        fill_square(renderer, colour, x, y + i, 1);
    }
    fill_square(renderer, SUN_CORE, x, y, 1);
}

void draw_sunlight_mirror_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    if (!item->active || !item->mirror) {
        return;
    }
    const int cx = origin_x + to_pixel(item->base.x);
    if (cx > view_w + 24 || cx < -24) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    const int pedestal_top = floor_y - COUNT(k_pedestal);
    const int cushion_top = pedestal_top - COUNT(k_cushion);
    const int top = cushion_top - COUNT(k_world) + 3;                   /* its foot sunk into the velvet */
    beacon(renderer, cx, cushion_top + 2, time);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, cx, top + 10, (int)(105.0f + 25.0f * sinf(time * 1.9f)));
    const SDL_Rect above = { cx - 24, 0, 48, floor_y };                    /* (inked on every side but underneath) */
    SDL_RenderSetClipRect(renderer, &above);
    wreck_art_draw_inked(renderer, cx - 10, pedestal_top, k_pedestal, COUNT(k_pedestal), false, k_keys, INK);
    SDL_RenderSetClipRect(renderer, NULL);
    wreck_art_draw_inked(renderer, cx - 14, cushion_top, k_cushion, COUNT(k_cushion), false, k_keys, INK);
    wreck_art_draw_inked(renderer, cx - 10, top, k_world, COUNT(k_world), false, k_keys, INK);
    const int sweep = (int)fmodf(time * 9.0f, 26.0f);                   /* a glint crosses the lens now and then */
    for (int i = 0; i < 4 && sweep < 8; i++) {
        fill_square(renderer, SUN_CORE, cx - 4 + sweep - i / 2, top + 6 + i, 1);
    }
    static const struct { int dx, dy; } k_at[4] = { { -13, 8 }, { 12, 3 }, { 14, 17 }, { -12, 22 } };
    for (int k = 0; k < 4; k++) {
        const int beat = (int)floorf(time * 5.0f + (float)k * 1.7f) % 4;
        for (int i = beat < 3 ? (beat == 1 ? 3 : 1) : -1; i >= 0; i--) {
            const int x = cx + k_at[k].dx, y = top + k_at[k].dy;
            const uint32_t colour = i == 0 ? SUN_CORE : (i > 1 ? SUN : SUN_HOT);
            light(renderer, colour, x - i, y);
            light(renderer, colour, x + i, y);
            light(renderer, colour, x, y - i);
            light(renderer, colour, x, y + i);
        }
    }
    static const char *const k_marker[6] = { ".NNNNNNN.", "NTTTTTTTN", ".NgggggN.", "..NgggN..", "...NgN...", "....N...." };
    const int bob = (int)floorf(1.5f + 1.5f * sinf(time * 4.2f));
    for (int row = 0; row < 6; row++) {                                  /* a bobbing arrow: take it */
        for (int col = 0; k_marker[row][col] != '\0'; col++) {
            const char c = k_marker[row][col];
            if (c != '.') {
                light(renderer, c == 'N' ? 0x4a2a08 : (c == 'T' ? 0xfff6b0 : 0xffc838), cx - 4 + col, top - 10 - bob + row);
            }
        }
    }
}

void draw_held_sunlight_mirror(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time)
{
    const Player *player = &game->player;
    if (!player->has_lantern || !player->lantern_is_mirror) {
        return;
    }
    const Vec2 hand = player_lantern_hand(player);
    (void)sheet;
    const int x = origin_x + to_pixel(hand.x) + player->facing * 4;
    const int y = to_pixel(hand.y);
    const bool left = player->facing < 0;
    const int top = y - 17;                                             /* his fist is on the handle, the oval clear of his face */
    wreck_art_draw_inked(renderer, left ? x - 5 : x - 9, top, k_held, COUNT(k_held), left, k_keys, INK);
    if ((int)(time * 3.0f) % 4 == 0) {
        sparkle(renderer, x + player->facing * 2, top + 3, 2, SUN);      /* (no glow round it: it is a mirror, not a lamp) */
    }
}

void draw_mirror_flash(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int frame)
{
    const int f = frame < 0 ? 0 : (frame >= MIRROR_FLASH_FRAMES ? MIRROR_FLASH_FRAMES - 1 : frame);
    static const int k_arm[MIRROR_FLASH_FRAMES] = { 4, 11, 8, 4 };
    static const int k_ring[MIRROR_FLASH_FRAMES] = { 2, 5, 8, 11 };
    static const int k_glow[MIRROR_FLASH_FRAMES] = { 180, 255, 170, 90 };
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, x, y, k_glow[f]);
    for (int i = 0; i < 24; i++) {
        const float a = (float)i * 0.2618f;
        if (f < 2 || i % (f == 2 ? 2 : 3) == 0) {
            fill_square(renderer, i % 2 ? SUN : SUN_DEEP, x + (int)lroundf(cosf(a) * (float)k_ring[f]), y + (int)lroundf(sinf(a) * (float)k_ring[f]), 1);
        }
    }
    if (f == 3) {
        sparkle(renderer, x + 6, y - 5, 2, SUN);
        sparkle(renderer, x - 4, y + 6, 2, SUN_DEEP);
        sparkle(renderer, x + 2, y + 2, 1, SUN);
        return;
    }
    sparkle(renderer, x, y, k_arm[f], SUN_DEEP);
    for (int i = 1; i <= k_arm[f] / 2; i++) {
        fill_square(renderer, SUN_HOT, x - i, y - i, 1);
        fill_square(renderer, SUN_HOT, x + i, y - i, 1);
        fill_square(renderer, SUN_HOT, x - i, y + i, 1);
        fill_square(renderer, SUN_HOT, x + i, y + i, 1);
    }
    for (int dy = -2; dy <= 2; dy++) {
        const int half = 2 - abs(dy) / 2 - (f == 0);
        fill_row(renderer, x - half, y + dy, 2 * half + 1, SUN_CORE);
    }
}

/* One straight run of the beam. */
static void run(SDL_Renderer *renderer, SDL_Point a, SDL_Point b, bool charged, float time)
{
    const int dx = b.x - a.x, dy = b.y - a.y;
    const int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    const bool flat = abs(dx) >= abs(dy);                               /* thicken across the run */
    const int core = charged ? 2 : 0, halo = charged ? 6 : 3;
    for (int i = 0; i <= steps; i++) {
        const int x = a.x + (steps ? dx * i / steps : 0), y = a.y + (steps ? dy * i / steps : 0);
        const int flow = ((i - (int)(time * 110.0f)) % 16 + 16) % 16;
        const int swell = charged && flow < 6 ? 1 : 0;
        for (int w = -halo - swell; w <= halo + swell; w++) {
            const int px = flat ? x : x + w, py = flat ? y + w : y;
            const int d = abs(w);
            if (d <= core + swell) {
                fill_square(renderer, SUN_CORE, px, py, 1);
            } else if (d == core + swell + 1) {
                fill_square(renderer, flow < 8 ? SUN_HOT : SUN, px, py, 1);
            } else if (charged && d <= core + swell + 3) {
                fill_square(renderer, d == core + swell + 2 ? SUN : SUN_DEEP, px, py, 1);
            } else if (bayer4(px, py) < 9 - 2 * (d - core - swell)) {
                fill_square(renderer, SUN_DEEP, px, py, 1);
            }
        }
        if (flow == 0) {
            const int off = halo + 2;
            fill_square(renderer, SUN_HOT, flat ? x : x - off, flat ? y - off : y, 1);
            fill_square(renderer, SUN_HOT, flat ? x + 5 : x + off, flat ? y + off : y + 5, 1);
        }
    }
}

void draw_sun_beam(SDL_Renderer *renderer, const SpriteSheet *sheet, const SDL_Point *points, int count, bool charged, float time)
{
    if (points == NULL || count < 2) {
        return;
    }
    for (int i = 0; i + 1 < count; i++) {
        run(renderer, points[i], points[i + 1], charged, time);
    }
    const int flick = (int)(time * 16.0f) % 2;
    for (int i = 1; i < count; i++) {
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, points[i].x, points[i].y, charged ? 220 : 160);
        sparkle(renderer, points[i].x, points[i].y, (charged ? 10 : 7) - 2 * flick, i + 1 < count ? SUN_DEEP : SUN);
        for (int k = 1; k <= (charged ? 5 : 3) + flick; k++) {
            fill_square(renderer, SUN_HOT, points[i].x - k, points[i].y - k, 1);
            fill_square(renderer, SUN_HOT, points[i].x + k, points[i].y - k, 1);
            fill_square(renderer, SUN_HOT, points[i].x - k, points[i].y + k, 1);
            fill_square(renderer, SUN_HOT, points[i].x + k, points[i].y + k, 1);
        }
    }
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, points[0].x, points[0].y, 150);
    sparkle(renderer, points[0].x, points[0].y, charged ? 7 : 5, SUN);
}

void draw_sunbeam_cast(SDL_Renderer *renderer, const SpriteSheet *sheet, const Fireball *ball, int origin_x, float time)
{
    SDL_Point points[SUN_TRAIL_POINTS];
    for (int i = 0; i < ball->sun.count; i++) {
        points[i] = (SDL_Point){ origin_x + to_pixel(ball->sun.point[i].x), to_pixel(ball->sun.point[i].y) };
    }
    draw_sun_beam(renderer, sheet, points, ball->sun.count, ball->kind == FIREBALL_SUNBEAM_WIDE, time);
    if (ball->state == FIREBALL_FLYING && ball->age < 0.04f * (float)MIRROR_FLASH_FRAMES) {
        draw_mirror_flash(renderer, sheet, points[0].x, points[0].y, (int)(ball->age / 0.04f));
    }
}

void draw_prism_burst(SDL_Renderer *renderer, const SpriteSheet *sheet, int x, int y, int step)
{
    static const uint32_t k_rainbow[6] = { 0xff5c8c, 0xff9c48, 0xffe458, 0x6cf0a0, 0x60c8ff, 0xc08cff };
    const int s = step < 0 ? 0 : (step > 3 ? 3 : step);
    const int reach = 12 + s * 7;
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x, y, 230 - s * 40);
    for (int ray = 0; ray < 12; ray++) {
        const float a = (float)ray * 0.5236f - 1.5708f + (float)s * 0.09f;
        const uint32_t colour = k_rainbow[ray % 6];
        for (int i = 7 + s * 3; i < reach + (ray % 2 ? 0 : 6); i++) {
            const int px = x + (int)lroundf(cosf(a) * (float)i), py = y + (int)lroundf(sinf(a) * (float)i);
            if (s < 3 || (i & 1)) {
                fill_square(renderer, colour, px, py, i < reach - 4 && s < 2 ? 2 : 1);
            }
        }
    }
    for (int i = 0; i < 30; i++) {                                      /* the ring of light running out */
        const float a = (float)i * 0.2094f;
        fill_square(renderer, i % 2 ? 0xffffff : k_rainbow[(i / 5) % 6], x + (int)lroundf(cosf(a) * (float)(reach + 4)), y + (int)lroundf(sinf(a) * (float)(reach + 4)), 1);
    }
    if (s < 2) {
        sparkle(renderer, x, y, 9 - s * 2, 0xffffff);
    }
}
