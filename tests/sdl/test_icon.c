/*
 * test_icon.c - Bernie as the game's icon (render/draw_icon.h): the picture at every size the .ico holds, rounded and transparent at the corners, his head
 * drawn at a whole-number scale (no half pixels), the smallest size enforced.
 */
#include <stdbool.h>
#include <stdint.h>

#include "render/draw_icon.h"
#include "sdl_check.h"

static uint32_t pixel_at(const SDL_Surface *s, int x, int y)
{
    return ((const uint32_t *)((const uint8_t *)s->pixels + (size_t)y * (size_t)s->pitch))[x];
}

static Uint8 alpha_at(const SDL_Surface *s, int x, int y)
{
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 a;
    SDL_GetRGBA(pixel_at(s, x, y), s->format, &r, &g, &b, &a);
    return a;
}

static int distinct_colours(const SDL_Surface *s)
{
    uint32_t seen[64];
    int count = 0;
    for (int y = 0; y < s->h; y++) {
        for (int x = 0; x < s->w; x++) {
            const uint32_t p = pixel_at(s, x, y);
            bool known = false;
            for (int i = 0; i < count; i++) {
                known = known || seen[i] == p;
            }
            if (!known && count < 64) {
                seen[count++] = p;
            }
        }
    }
    return count;
}

void test_bernie_as_the_icon(void)
{
    static const int sizes[] = { 16, 32, 48, 64, 128, 256 };
    for (int i = 0; i < (int)(sizeof sizes / sizeof sizes[0]); i++) {
        const int size = sizes[i];
        SDL_Surface *icon = draw_icon_create(size);
        CHECK(icon != NULL);
        if (icon == NULL) {
            continue;
        }
        CHECK(icon->w == size && icon->h == size);
        CHECK(alpha_at(icon, 0, 0) == 0);                              /* rounded: the corners are clear */
        CHECK(alpha_at(icon, size - 1, size - 1) == 0);
        CHECK(alpha_at(icon, size / 2, 0) == 255);                     /* the plate fills the middle of every side */
        CHECK(alpha_at(icon, 0, size / 2) == 255);
        CHECK(alpha_at(icon, size / 2, size / 2) == 255);              /* and Bernie sits in the middle */
        CHECK(distinct_colours(icon) >= 6);                            /* the plate's bands and rim, his hair, skin, ink and eye */
        /* every pixel is opaque or clear: nothing is blended */
        bool whole = true;
        for (int y = 0; y < size; y++) {
            for (int x = 0; x < size; x++) {
                const Uint8 a = alpha_at(icon, x, y);
                whole = whole && (a == 0 || a == 255);
            }
        }
        CHECK(whole);
        SDL_FreeSurface(icon);
    }
}

void test_the_icons_head_is_scaled_in_whole_pixels(void)
{
    SDL_Surface *icon = draw_icon_create(64);
    CHECK(icon != NULL);
    if (icon == NULL) {
        return;
    }
    /* the head is 14 x 12, drawn 4 times as big, its corner at (4, 8): each 4 x 4 block of it is one colour */
    bool blocks = true;
    for (int by = 0; by < 12; by++) {
        for (int bx = 0; bx < 14; bx++) {
            const uint32_t first = pixel_at(icon, 4 + bx * 4, 8 + by * 4);
            for (int k = 0; k < 16; k++) {
                blocks = blocks && pixel_at(icon, 4 + bx * 4 + k % 4, 8 + by * 4 + k / 4) == first;
            }
        }
    }
    CHECK(blocks);
    SDL_FreeSurface(icon);

    SDL_Surface *tiny = draw_icon_create(1);        /* too small to be an icon: made at the smallest size */
    CHECK(tiny != NULL && tiny->w == ICON_MIN_SIZE && tiny->h == ICON_MIN_SIZE);
    SDL_FreeSurface(tiny);
}
