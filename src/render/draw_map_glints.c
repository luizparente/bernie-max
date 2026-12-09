#include "render/draw_map_glints.h"

#include <math.h>

#include "render/menu_style.h"
#include "render/paint.h"

enum {
    SNOW_GLINTS = 22,
    BOARD_W = 256
};

/* A four-pointed star in the middle of (x, y): `size` 0 is nothing, 1 a dot, up to 3 points five pixels long. */
static void draw_star(SDL_Renderer *renderer, int x, int y, int size, int alpha)
{
    menu_fill(renderer, x - size, y, 2 * size + 1, 1, 0xffffff, alpha);
    menu_fill(renderer, x, y - size, 1, 2 * size + 1, 0xffffff, alpha);
    menu_fill(renderer, x, y, 1, 1, 0xffffff, 255);
}

/* How open the star is at `time`: it flashes for a fifth of its period, opening and closing. */
static int star_size(float time, float period, float phase, int biggest)
{
    const float u = fmodf(time / period + phase, 1.0f);
    return (int)lroundf((float)biggest * sinf(3.1415927f * fminf(u * 5.0f, 1.0f)) * (u < 0.2f ? 1.0f : 0.0f));
}

static bool is_ice(MapProp prop)
{
    return prop == MAP_PROP_CRYSTAL || prop == MAP_PROP_GLACIER || prop == MAP_PROP_FALLS || prop == MAP_PROP_PALACE ||
           prop == MAP_PROP_MOUNTAIN_SMALL || prop == MAP_PROP_MOUNTAIN_LARGE || prop == MAP_PROP_TOWER;
}

void draw_map_glints(SDL_Renderer *renderer, const MapPropRect props[MAP_PROP_COUNT],
                     const MapPlacement scenery[], int scenery_count, int offset_x, float time)
{
    for (int i = 0; i < scenery_count; i++) {
        const MapPlacement *place = &scenery[i];
        const uint32_t h = hash2(place->x, place->y, 0x91177u);
        const int w = props[place->prop].w - 2;
        const int tall = props[place->prop].h - 2;
        /* ice-built things flash on their upper part; the rest (a pine, a hut) have none */
        const int size = is_ice(place->prop) ? star_size(time, 2.4f + (float)(h % 7u) * 0.3f, (float)(h >> 8 & 255u) / 256.0f, 3) : 0;
        const int x = offset_x + place->x - w / 2 + 2 + (int)((h >> 16) % (uint32_t)(w > 4 ? w - 3 : 1));
        const int y = place->y - tall + 2 + (int)((h >> 4) % (uint32_t)(tall / 2 + 1));
        draw_star(renderer, x, y, size, 230);
    }
    /* and the plain snow: small stars at places fixed once and for all */
    for (int i = 0; i < SNOW_GLINTS; i++) {
        const uint32_t h = hash2(i, 7, 0x91178u);
        const int x = offset_x + 8 + (int)(h % (uint32_t)(BOARD_W - 16));
        const int y = 30 + (int)((h >> 9) % 140u);
        draw_star(renderer, x, y, star_size(time, 3.1f + (float)(h % 5u) * 0.5f, (float)(h >> 20 & 1023u) / 1024.0f, 2), 200);
    }
}
