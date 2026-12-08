/*
 * test_room_kitchen_draw.c - The Kitchen, painted for real (the generic checks of every room are in test_room_draw.c): the
 *   things that make it the kitchen are where and what they should be in the finished picture.
 */
#include <stdbool.h>

#include "render/paint.h"
#include "render/room_art.h"
#include "render/room_kitchen_colors.h"
#include "sdl_check.h"
#include "world/house.h"

static uint32_t pixel(SDL_Surface *room, int x, int y)
{
    uint32_t rgb = 0;
    int alpha = 0;
    CHECK(paint_get(room, x, y, &rgb, &alpha) && alpha == 255);
    return rgb;
}

static int luma(uint32_t rgb)
{
    return (rgb_r(rgb) * 3 + rgb_g(rgb) * 6 + rgb_b(rgb)) / 10;
}

/* The average brightness of a box of the room. */
static int average_luma(SDL_Surface *room, int x, int y, int w, int h)
{
    int sum = 0;
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            sum += luma(pixel(room, px, py));
        }
    }
    return sum / (w * h);
}

/* How many different colours a box of the room has. */
static int colours_in(SDL_Surface *room, int x, int y, int w, int h)
{
    uint32_t seen[256];
    int count = 0;
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            const uint32_t rgb = pixel(room, px, py);
            bool known = false;
            for (int i = 0; i < count; i++) {
                known = known || seen[i] == rgb;
            }
            if (!known && count < 256) {
                seen[count++] = rgb;
            }
        }
    }
    return count;
}

void test_room_kitchen_drawn(void)
{
    RoomLights lights;
    SDL_Surface *room = room_art_paint(HOUSE_KITCHEN, &lights);
    CHECK(room != NULL);
    if (room == NULL) {
        return;
    }
    CHECK(lights.count == 0);                                   /* a kitchen with nothing that blinks */

    /* The counter's top is lit quartz, near white, along the whole of the run; the sink is cut away in black. */
    CHECK(pixel(room, 60, 144) == KQ_HI && pixel(room, 300, 144) == KQ_HI);
    CHECK(average_luma(room, 136, 145, 32, 3) < 80);            /* the sink: a flat black strip in the top, nothing to see into */
    CHECK(luma(pixel(room, 150, 156)) > 170);   /* the counter under it is as white as anywhere */
    CHECK(luma(pixel(room, 30, 180)) > 170);                    /* a white door under the counter */
    /* The backsplash is a mosaic: many greys, light and dark. */
    CHECK(colours_in(room, 20, 108, 300, 32) >= 8);
    CHECK(average_luma(room, 20, 108, 300, 32) > 120 && average_luma(room, 20, 108, 300, 32) < 230);
    /* The wall cabinets: white doors with an arched panel (the corner of the panel's groove is cut at the top). */
    CHECK(luma(pixel(room, 60, 50)) > 170);
    CHECK(pixel(room, 14, 32) != pixel(room, 14, 44));
    for (int x = 0; x + 16 <= 400; x += 8) {                    /* no gaps in the run: a white door face in every 16 px of it */
        bool white = false;
        for (int dx = 0; dx < 16; dx++) {
            white = white || luma(pixel(room, x + dx, 60)) >= 225;
        }
        CHECK(white);
    }
    /* The floor is large tiles with grout between them, to the end of the room. */
    CHECK(pixel(room, 64, 200) == KT_GROUT && luma(pixel(room, 30, 200)) > luma(KT_GROUT));
    CHECK(luma(pixel(room, 650, 210)) > luma(KT_GROUT) && luma(pixel(room, 650, 200)) > luma(KT_GROUT));
    /* The dishwasher is steel under a black panel. */
    CHECK(average_luma(room, 260, 161, 56, 5) < 80 && average_luma(room, 260, 172, 56, 8) > 110);

    /* The glass door: the left of it is dark glass with a reflection, the right of it is the open night, with snow
     * (so the two halves are different, and the open half has its own sky, stars and snow on the deck). */
    const int door_x = 492;
    const int door_y = 89;
    CHECK(colours_in(room, door_x + 6, door_y + 6, 80, 90) >= 20);          /* the reflected kitchen: fridge, oven, lights */
    CHECK(colours_in(room, door_x + 100, door_y + 6, 40, 90) >= 12);
    CHECK(average_luma(room, door_x + 6, door_y + 6, 80, 90) < 60);          /* dark glass */
    CHECK(luma(pixel(room, door_x + 110, door_y + 88)) > 170);               /* snow on the deck */
    CHECK(luma(pixel(room, door_x + 100, door_y + 10)) < 70);                /* night above it */
    CHECK(luma(pixel(room, door_x + 4, door_y - 0)) > 170);                  /* the white frame round the glass */

    /* The pantry is white, its two doors parted by a groove, and the mat is black, the tower maple. */
    CHECK(luma(pixel(room, 415, 140)) > 170 && luma(pixel(room, 415, 60)) > 170);
    CHECK(pixel(room, 415, 103) == KC_DK);
    CHECK(average_luma(room, 520, 200, 80, 6) < 60);
    const uint32_t wood = pixel(room, 440, 166);
    CHECK(rgb_r(wood) > 180 && rgb_r(wood) > rgb_b(wood) + 40);
    SDL_FreeSurface(room);
}
