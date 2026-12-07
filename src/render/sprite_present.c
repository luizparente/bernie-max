/*
 * sprite_present.[ch] - Presents: one template box, recoloured per wrapping.
 */
#include "render/sprite_present.h"

#include "core/config.h"
#include "render/paint.h"

/* ---- Present: a template, recoloured per variant ------------------------ */
/*
 * o outline   L box light   b box   d box shade
 * Q ribbon light   R ribbon   P ribbon shade
 */
BITMAP(k_present,
       "oooooooooooooooo",
       "oLLLLLQQQQLLLLdo",
       "oLbbbQRPPRQbbbdo",
       "oLbbbbQRRPbbbbdo",
       "oLbbbbQRRPbbbbdo",
       "oLbbbbQRRPbbbbdo",
       "oLbbbbQRRPbbbbdo",
       "oQQQQQQQQQQQQQQo",
       "oRRRRRRRRRRRRRRo",
       "oLbbbbQRRPbbbbdo",
       "oLbbbbQRRPbbbbdo",
       "oLbbbbQRRPbbbbdo",
       "oLbbbbQRRPbbbbdo",
       "oLddddQRRPdddddo",
       "oddddddRRPdddddo",
       "oooooooooooooooo");

typedef struct Wrapping {
    uint32_t outline, light, box, shade;
    uint32_t ribbon_light, ribbon, ribbon_shade;
} Wrapping;

static const Wrapping k_wrappings[PRESENT_VARIANTS] = {
    { 0x5a1226, 0xff6f60, 0xe0352b, 0xa3212f, 0xfff0a0, 0xffd23f, 0xc8922a },
    { 0x0f3a2a, 0x62d67c, 0x2f9a4a, 0x1f6a3a, 0xff8272, 0xe0352b, 0x9c1f27 },
    { 0x1a2a6a, 0x86b6ff, 0x4a7de0, 0x2f4fa8, 0xffffff, 0xe6eeff, 0xaebfe8 },
    /* the box colours here must stay equal to present_box_rgb() (tilestyle.h) */
};

static void paint_present(SDL_Surface *s, int tx, int ty, int arg)
{
    const Wrapping *w = &k_wrappings[arg];

    for (int y = 0; y < k_present.rows; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            uint32_t rgb = w->box;
            switch (k_present.lines[y][x]) {
            case 'o': rgb = w->outline; break;
            case 'L': rgb = w->light; break;
            case 'd': rgb = w->shade; break;
            case 'Q': rgb = w->ribbon_light; break;
            case 'R': rgb = w->ribbon; break;
            case 'P': rgb = w->ribbon_shade; break;
            default: break;
            }
            paint_put(s, tx + x, ty + y, rgb, 255);
        }
    }
    paint_put(s, tx + 2, ty + 2, 0xffffff, 255);    /* a point of shine */
    paint_put(s, tx + 3, ty + 2, w->light, 255);
}

void present_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < PRESENT_VARIANTS; i++) {
        sprite_define(defs, SPRITE_TILE_PRESENT_0 + i, TILE_SIZE, TILE_SIZE,
                      paint_present, i);
    }
}
