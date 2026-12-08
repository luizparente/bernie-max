/*
 * test_room_playroom_draw.c - The Playroom, painted for real (the generic checks of every room are in test_room_draw.c):
 *   the wall wears all four colours of decal, the rainbow's bands are where they should be, the fan's bulbs and the truck's
 *   siren are the room's lights (and nothing else is), and the carpet is the colour of carpet.
 */
#include <stdbool.h>

#include "render/paint.h"
#include "render/room_art.h"
#include "render/room_colors.h"
#include "render/room_playroom_colors.h"
#include "sdl_check.h"
#include "world/room_playroom.h"

static uint32_t pixel(SDL_Surface *room, int x, int y)
{
    uint32_t rgb = 0;
    int alpha;
    return paint_get(room, x, y, &rgb, &alpha) ? rgb : 0;
}

/* How many pixels of the box (x, y, w, h) are this colour. */
static int count_colour(SDL_Surface *room, int x, int y, int w, int h, uint32_t rgb)
{
    int n = 0;
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            n += pixel(room, px, py) == rgb ? 1 : 0;
        }
    }
    return n;
}

void test_room_playroom_drawn(void)
{
    RoomLights lights;
    SDL_Surface *room = room_art_paint(HOUSE_PLAYROOM, &lights);
    CHECK(room != NULL);
    if (room == NULL) {
        return;
    }

    /* The wall, left of the window: decals of all four colours (a pink, a mustard, a teal and a grey one), plenty of bare wall. */
    const uint32_t k_dots[4] = { DOT_PINK, DOT_MUSTARD, DOT_TEAL, DOT_GREY };
    for (int i = 0; i < 4; i++) {
        CHECK(count_colour(room, 0, 24, 1088, 150, k_dots[i]) > 40);
    }
    int decals = 0;
    for (int i = 0; i < 4; i++) {
        decals += count_colour(room, 0, 24, 1088, 150, k_dots[i]);
    }
    CHECK(decals < 1088 * 150 / 12);                            /* scattered, not a pattern that covers the wall */

    /* The rainbow, down its middle: the rim, then terracotta, mustard, sage, blue and cream, then the wall (the hole). */
    const int cx = 696;
    CHECK(pixel(room, cx, 120) == ARCH_RIM);
    CHECK(pixel(room, cx, 123) == ARCH_RED);
    CHECK(pixel(room, cx, 129) == ARCH_MUSTARD);
    CHECK(pixel(room, cx, 135) == ARCH_SAGE);
    CHECK(pixel(room, cx, 141) == ARCH_BLUE);
    CHECK(pixel(room, cx, 147) == ARCH_CREAM);
    CHECK(pixel(room, 655, 140) != ARCH_RED && pixel(room, 737, 140) != ARCH_RED);       /* nothing beside the arch */

    /* The lights: the fan's four bulbs, the truck's siren, and the window's string (15 bulbs), the cores of its 5 stars and 2 colourful glows. */
    CHECK(lights.count == 5 + 15 + 5 + 2);
    int in_fan = 0;
    int in_window = 0;
    int glows = 0;
    for (int i = 0; i < lights.count; i++) {
        const RoomLight *l = &lights.items[i];
        in_fan += (l->x >= 516 && l->x < 604 && l->y >= 11 && l->y < 45) ? 1 : 0;
        const bool here = l->x >= 320 && l->x < 448 && l->y >= 40 && l->y < 152;
        in_window += here ? 1 : 0;
        glows += (here && l->glow) ? 1 : 0;
    }
    CHECK(in_fan == 4);
    CHECK(in_window == 15 + 5 + 2 && glows == 2);

    /* The Santa sticker on the glass: a white edge round a red hat and a white beard; the stars are gold or silver, on threads. */
    CHECK(count_colour(room, 390, 90, 28, 34, RED) > 40);
    CHECK(count_colour(room, 390, 90, 28, 34, SANTA_SKIN) > 20);
    CHECK(count_colour(room, 390, 90, 28, 34, WHITE_HI) + count_colour(room, 390, 90, 28, 34, WHITE) > 60);
    CHECK(count_colour(room, 320, 40, 128, 112, 0xdfe6f2) > 60);

    /* The carpet is light grey, the door's knob is brass, the cubby has its teal, green and blue bins, the tub its light blue. */
    CHECK(count_colour(room, 0, 192, 1088, 32, CARPET_LO) + count_colour(room, 0, 192, 1088, 32, CARPET_HI) > 2000);
    CHECK(count_colour(room, 944, 130, 75, 30, BRASS) > 3);
    CHECK(count_colour(room, 624, 160, 160, 32, BIN_TEAL) > 100);
    CHECK(count_colour(room, 624, 160, 160, 32, BIN_GREEN) > 100);
    CHECK(count_colour(room, 624, 160, 160, 32, BIN_BLUE) > 100);
    CHECK(count_colour(room, 720, 144, 48, 16, TUB) > 100);
    SDL_FreeSurface(room);
}
