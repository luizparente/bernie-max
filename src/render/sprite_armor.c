/*
 * sprite_armor.[ch] - Bernie's knight armor (see sprite_armor.h).
 */
#include "render/sprite_armor.h"

#include <string.h>

#include "render/sprite_bernie.h"

/* 14 wide: a pixel wider than his own on each side, for the shoulder plates. */
BITMAP_PUBLIC(k_armor_idle,
       "..KRRWRRWRRK..",
       "KaAKCaAWAaKaAK",
       "KCaKCaAWAaKCaK",
       ".KYKXCaAaXKYK.",
       ".KaKLLYYLLKaK.",
       "..KKXCKXCaKK..");

BITMAP_PUBLIC(k_armor_swing_a,
       "..KRRWRRWRRK..",
       "KaAKCaAWAaKaAK",
       "KYYKCaAWAaKCaK",
       ".KaKXCaAaXKaK.",
       ".KKKLLYYLLKYK.",
       "....KXCXCKCaK.",
       "..........KK..");

BITMAP_PUBLIC(k_armor_swing_b,
       "..KRRWRRWRRK..",
       "KaAKCaAWAaKaAK",
       "KCaKCaAWAaKYYK",
       ".KaKXCaAaXKaK.",
       ".KYKLLYYLLKKK.",
       ".KCaKXCXCK....",
       "..KK..........");

BITMAP_PUBLIC(k_armor_jump,
       "..KRRWRRWRRK..",
       "KCaKCaAWAaKaAK",
       "KYYKCaAWAaKYYK",
       "..KXCaAaaCXK..",
       "..KLLLYYLLLK..",
       "..KXCaCXCaXK..");

BITMAP_PUBLIC(k_armor_up,
       "..KRRWRRWRRK..",
       "KCaKCaAWAaAaAK",
       "KYYKCaAWAaCaaK",
       "..KXCaAaaCXK..",
       "..KLLLYYLLLK..",
       "..KXCaCXCaXK..");

BITMAP_PUBLIC(k_armor_punch,
       "..KRRWRRWRRK..",
       ".KCaaAWWAaaAK.",
       ".KXCaaAWAaaCK.",
       "..KXCaAaaCXK..",
       "..KLLLYYLLLK..",
       "..KXCaCXCaXK..");

BITMAP_PUBLIC(k_armor_back,
       "..KRRWRRWRRK..",
       "KaAKCaRRaCKaAK",
       "KCaKCaAaaCKCaK",
       "..KXCaaaaCXK..",
       "..KLLLLLLLLK..",
       "..KXCaCXCaXK..");

BITMAP_PUBLIC(k_armor_duck,
       "..KRRWRRWRRK..",
       "KaAKCaAWAaKaAK",
       "KCaKLLYYLLKCaK",
       ".KXaaCaaACaAK.",
       ".KyYYYKKyYYYK.",
       ".KXXXXKKXXXXK.");

BITMAP_PUBLIC(k_armor_duck_a,
       "..KRRWRRWRRK..",
       "KaAKCaAWAaKaAK",
       "KCaKLLYYLLKCaK",
       ".KXaaCaaACaAK.",
       ".KyYYYKKyYYYK.",
       ".......KXXXXK.");

BITMAP_PUBLIC(k_armor_duck_b,
       "..KRRWRRWRRK..",
       "KaAKCaAWAaKaAK",
       "KCaKLLYYLLKCaK",
       ".KXaaCaaACaAK.",
       ".KyYYYKKyYYYK.",
       ".KXXXXK.......");

/* ---- His own bitmaps, turned into plate ------------------------------------------ */

typedef enum Stuff { STUFF_NONE, STUFF_SLEEVE, STUFF_SKIN, STUFF_LEG, STUFF_BOOT, STUFF_SOLE } Stuff;

static Stuff stuff_of(char glyph)
{
    switch (glyph) {
    case 'N': case 'n': case 'm': case 'q': return STUFF_SLEEVE;
    case 'S': case 's': return STUFF_SKIN;
    case 'T': case 't': case 'U': return STUFF_LEG;
    case 'B': case 'F': case 'u': return STUFF_BOOT;
    case 'b': case 'f': return STUFF_SOLE;
    default: return STUFF_NONE;
    }
}

/* The shade of a colour his art has: the plate made from it is a tone darker too. */
static bool is_shade(char glyph)
{
    return glyph != '\0' && strchr("sntUF", glyph) != NULL;
}

/* A grid as it was before it was plated. */
typedef struct Before {
    char glyphs[ARMOR_GRID_MAX][ARMOR_GRID_MAX];
    int w, h;
} Before;

static Stuff before_at(const Before *before, int x, int y)
{
    return x >= 0 && y >= 0 && x < before->w && y < before->h ? stuff_of(before->glyphs[y][x]) : STUFF_NONE;
}

/* The gold band: the top of a boot, and the end of a sleeve. */
static bool is_band(const Before *before, int x, int y, Stuff stuff)
{
    const Stuff over = before_at(before, x, y - 1), under = before_at(before, x, y + 1);
    if (stuff == STUFF_BOOT) {
        return over == STUFF_LEG && under == STUFF_BOOT;
    }
    return stuff == STUFF_SKIN && (over == STUFF_SLEEVE || under == STUFF_SLEEVE || before_at(before, x - 1, y) == STUFF_SLEEVE || before_at(before, x + 1, y) == STUFF_SLEEVE);
}

void armor_plate(char *grid, int stride, int w, int h)
{
    Before before = { .w = w, .h = h };
    for (int y = 0; y < h; y++) {
        memcpy(before.glyphs[y], grid + y * stride, (size_t)w);
    }
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const char glyph = before.glyphs[y][x];
            const Stuff stuff = stuff_of(glyph);
            if (stuff == STUFF_NONE) {
                continue;
            }
            /* A run of one stuff is a rounded plate: dark on its left, bright on its right, where the light is. */
            static const char k_tones[] = { 'A', 'a', 'C', 'X' };
            const bool first = before_at(&before, x - 1, y) != stuff, last = before_at(&before, x + 1, y) != stuff;
            const int tone = (last && !first ? 0 : first && !last ? 2 : 1) + (is_shade(glyph) ? 1 : 0);
            char plate = k_tones[tone];
            if (stuff == STUFF_SOLE) {
                plate = glyph == 'b' ? 'X' : 'x';
            } else if (is_band(&before, x, y, stuff)) {
                plate = first || is_shade(glyph) ? 'y' : 'Y';
            }
            grid[y * stride + x] = plate;
        }
    }
}

void armor_blit_layer(SDL_Surface *surface, const Layer *layer, int x, int y)
{
    int dx = 0;
    const Bitmap *plate = bernie_armored(layer->bitmap, &dx);
    char grid[ARMOR_GRID_MAX][ARMOR_GRID_MAX];
    const char *lines[ARMOR_GRID_MAX];
    const Bitmap made = { layer->bitmap->rows, lines };
    if (plate == NULL) {
        const int w = (int)strlen(layer->bitmap->lines[0]);
        for (int row = 0; row < made.rows; row++) {
            for (int col = 0; col < w; col++) {
                const char glyph = layer->bitmap->lines[row][col];
                grid[row][col] = layer->swap_legs ? sprites_swap_leg_glyph(glyph) : glyph;
            }
            grid[row][w] = '\0';
            lines[row] = grid[row];
        }
        armor_plate(&grid[0][0], ARMOR_GRID_MAX, w, made.rows);
        plate = &made;
    }
    (void)sprites_blit_bitmap(surface, plate, x + layer->x + dx, y + layer->y, false);      /* (his own art, painted once already: it is sound) */
}
