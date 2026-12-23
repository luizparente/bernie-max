/*
 * draw_halls_fairies.[ch] - The captive snow-fairies (see draw_halls_fairies.h).
 */
#include "render/draw_halls_fairies.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/lighting.h"
#include "render/wreck_art.h"

#define INK 0x1c1640

/* G g d gold, S s t silver, W white, a b c the glass from lit to deep. */
static const WreckKey k_keys[] = {
    { 'G', 0xfff0a0 }, { 'g', 0xe6ae32 }, { 'd', 0x94601a }, { 'S', 0xf6f9ff }, { 's', 0xb8c4e0 }, { 't', 0x6c76a2 }, { 'W', 0xffffff },
    { 'a', 0x86c4f0 }, { 'b', 0x4a86cc }, { 'c', 0x30589c }, { 0, 0 }
};

static const char *const k_cap[] = {
    ".........G.........",
    "........GgG........",
    ".........g.........",
    "........SSs........",
    "......SSSSsst......",
    "....SSSSSSsssst....",
    "..SSSSSSSSSsssstt..",
    ".GGGGGGGGGGgggggdd."
};

/* The glass between its silver ribs: the middle pane lit, the side panes turned away. */
static const char *const k_glass[] = {
    ".sbbbSaaaaaaaSccct.",
    ".sWbbSaaaaaaaScWct.",
    ".sWbbSaaaaaaaScWct.",
    ".sbbbSaaaaaaaScWct.",
    ".sbbbSaaaaaaaSccct.",
    ".sbbbSaaaaaaaSccct.",
    ".sbbbSaaaaaaaSccct.",
    ".sbbbSaaaaaaaSccct.",
    ".sbbbSaaaaaaaSccct.",
    ".sbbbSaaaaaaaSccct.",
    ".sbbbSaaaaaaaSccct.",
    ".sbbbSaaaaaaaSccct.",
    ".sbWbSaaaaaaaSccct.",
    ".sbWbSaaaaaaaSccct.",
    ".sbbbSaaaaaaaSccct.",
    ".sbbbSaaaaaaaSccct."
};

static const char *const k_foot[] = {
    ".GGGGGGGGGGgggggdd.",
    "..SSSSSSSSSsssstt..",
    ".....SSSSsssst.....",
    "....SSSSSssssst....",
    "..SSSSSSSSSsssstt..",
    ".tttttttttttttttt.."
};

/* The fairy: H h her hair, K skin, k skin shade, e eye, m mouth, A B C her gown from lit to deep, V v her wings. */
static const char *const k_fairy_up[] = {
    ".VV.......VV.",
    "VVVv..HH.vVVV",
    "VvVVvHHHHVVvV",
    ".VvVHKKKhVvV.",
    "..VvHeKeHvV..",
    "...VhKmKhV...",
    "....vKkKv....",
    "....KAAAK....",
    ".....AKB.....",
    ".....AAB.....",
    "....AAABB....",
    "...AAABBBC...",
    "....K...k...."
};
static const char *const k_fairy_down[] = {
    ".............",
    "......HH.....",
    ".....HHHH....",
    "..vvHKKKhvv..",
    ".VVVHeKeHVVV.",
    "VVvVhKmKhVvVV",
    "VvVVvKkKvVVvV",
    ".VVvKAAAKvVV.",
    "..V..AKB..V..",
    ".....AAB.....",
    "....AAABB....",
    "...AAABBBC...",
    "....K...k...."
};

typedef struct Gown {
    uint32_t lit, mid, deep, hair;
} Gown;

static const Gown k_gowns[FAIRY_GOWNS] = {
    { 0xffc4e0, 0xf470ac, 0xb8347c, 0xffe27a },      /* rose */
    { 0xdcc8ff, 0xa884ee, 0x6c48bc, 0xfff6e0 },      /* lilac */
    { 0xc0fff0, 0x4cd8c0, 0x1c8c88, 0xf8a860 },      /* mint */
    { 0xfff0a8, 0xf4bc38, 0xb87410, 0xc86c38 },      /* gold */
    { 0xffffff, 0xc4e4ff, 0x6ca0e0, 0x9c70d8 }       /* snow */
};

#define COUNT(a) ((int)(sizeof (a) / sizeof (a)[0]))

static void fairy(SDL_Renderer *renderer, int gown, int x, int y, bool wings_up)
{
    const Gown *g = &k_gowns[gown];
    const WreckKey keys[] = {
        { 'H', g->hair }, { 'h', g->hair }, { 'K', 0xffe0cc }, { 'k', 0xe0a890 }, { 'e', 0x2a1c5c }, { 'm', 0xd8486c }, { 'A', g->lit }, { 'B', g->mid }, { 'C', g->deep },
        { 'V', 0xf4fcff }, { 'v', 0xb4e4ff }, { 0, 0 }
    };
    wreck_art_draw(renderer, x - 6, y, wings_up ? k_fairy_up : k_fairy_down, COUNT(k_fairy_up), false, keys);
}

void draw_fairy_at(SDL_Renderer *renderer, const SpriteSheet *sheet, int gown, bool freed, int sx, int sy, float time)
{
    const int g = gown >= 0 && gown < FAIRY_GOWNS ? gown : 0;
    const int foot_top = sy - COUNT(k_foot), glass_top = foot_top - COUNT(k_glass), cap_top = glass_top - COUNT(k_cap);
    const bool up = fmodf(time * 6.0f + (float)g * 0.3f, 1.0f) < 0.5f;
    const int bob = (int)lroundf(sinf(time * 2.6f + (float)g) * 1.0f);
    lighting_glow(renderer, &sheet->lighting, GLOW_ICE, sx, glass_top + 7, (int)(90.0f + 30.0f * sinf(time * 2.2f + (float)g)));
    wreck_art_draw_inked(renderer, sx - 9, foot_top, k_foot, COUNT(k_foot), false, k_keys, INK);
    wreck_art_draw_inked(renderer, sx - 9, glass_top, k_glass, COUNT(k_glass), false, k_keys, INK);
    if (!freed) {
        wreck_art_draw_inked(renderer, sx - 9, cap_top, k_cap, COUNT(k_cap), false, k_keys, INK);
        fairy(renderer, g, sx, glass_top + 1 + bob, up);
        for (int i = 0; i < 9; i++) {                                   /* the glass over her: one slanting gleam */
            fill_square(renderer, 0xffffff, sx - 3 + i / 2, glass_top + 9 - i, 1);
        }
        return;
    }
    /* out: the cap lies by the foot, and she climbs out of the open mouth in a trail of light */
    fill_row(renderer, sx - 9, glass_top - 1, 19, INK);
    fill_row(renderer, sx - 8, glass_top, 17, 0xe6ae32);
    const int rise = glass_top - 24 + (int)lroundf(sinf(time * 3.0f + (float)g) * 2.0f);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, sx, glass_top, 150);
    for (int y = rise + 12; y < glass_top; y++) {                       /* the ribbon of light she rises on */
        const int x = sx + (int)lroundf(sinf((float)(y - rise) * 0.55f - time * 6.0f) * 2.0f);
        fill_square(renderer, (y + (int)(time * 12.0f)) % 4 == 0 ? 0xffffff : 0xfff6b0, x, y, 1);
        fill_square(renderer, k_gowns[g].lit, x + 1, y, 1);
    }
    fairy(renderer, g, sx, rise, up);
    lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, sx, rise + 6, 90);
}

void draw_halls_captives(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *fairy_of = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(fairy_of->feet.x);
        if (!fairy_of->active || sx < -16 || sx > view_w + 16) {
            continue;
        }
        const int shake = fairy_of->state == VILLAGER_CRACKING ? ((int)floorf(time * 50.0f) % 3) - 1 : 0;       /* the lantern rattles as it gives */
        draw_fairy_at(renderer, sheet, i % FAIRY_GOWNS, fairy_of->state == VILLAGER_FREE, sx + shake, to_pixel(fairy_of->feet.y), time);
    }
}

void draw_halls_fairies(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        const HallsProp *p = &game->halls.props.items[i];
        if (!p->active || p->kind != QPROP_FAIRY) {
            continue;
        }
        const int sx = origin_x + to_pixel(p->x);
        if (sx < -16 || sx > view_w + 16) {
            continue;
        }
        draw_fairy_at(renderer, sheet, p->variant, p->state != 0, sx, to_pixel(p->y), time);
    }
}
