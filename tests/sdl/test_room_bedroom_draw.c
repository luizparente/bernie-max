/*
 * test_room_bedroom_draw.c - The Bedroom, painted for real (the generic checks of every room are in test_room_draw.c):
 *   that what is painted on the top of each thing he stands on is that thing, and what is particular to the art.
 */
#include <stdbool.h>

#include "core/config.h"
#include "render/paint.h"
#include "render/room_art.h"
#include "sdl_check.h"
#include "world/house.h"
#include "world/room_bedroom.h"

static uint32_t pixel(SDL_Surface *room, int x, int y)
{
    uint32_t rgb = 0;
    int alpha = 0;
    (void)paint_get(room, x, y, &rgb, &alpha);
    return rgb;
}

static int brightness(uint32_t rgb)
{
    return rgb_r(rgb) + rgb_g(rgb) + rgb_b(rgb);
}

/* The surface he walks on is painted: the first pixel at or under the line y that is not the wall's grey is the furniture's own. */
static void test_the_tops_he_walks_on_are_painted_as_what_they_are(SDL_Surface *room)
{
    const int white = 3 * 0xd0;
    CHECK(brightness(pixel(room, 524, 144 + 6)) < 3 * 0x50);                          /* the table's top: black */
    CHECK(rgb_b(pixel(room, 344, 160 + 6)) > rgb_r(pixel(room, 344, 160 + 6)) + 8);   /* the mattress: the pale blue duvet */
    CHECK(brightness(pixel(room, 244, 160)) > white);                                 /* the crib's rail: white */
    CHECK(brightness(pixel(room, 424, 112)) > white);                                 /* the shelf: white */
    CHECK(brightness(pixel(room, 469, 112 - 8)) < white);                             /* and above it, the wall */
}

/* Nothing stands under the window (the white cover that was there is gone): its sill is a ledge on the wall, the wall below it. */
static void test_nothing_stands_under_the_window(SDL_Surface *room)
{
    const int white = 3 * 0xd0;
    CHECK(brightness(pixel(room, BEDROOM_EXIT_X, 128 + 2)) > white);                  /* the sill itself is painted: white */
    for (int y = 128 + 12; y < 176; y += 6) {
        CHECK(brightness(pixel(room, BEDROOM_EXIT_X, y)) < white);                    /* and under it only the wall (down to the skirting board) */
    }
}

/* A sheer white curtain at each side of the window, down to the floor: the wall beside the window is darker. */
static void test_a_curtain_hangs_at_each_side_of_the_window(SDL_Surface *room)
{
    const int white = 3 * 0xc8;
    for (int y = 40; y < 180; y += 20) {
        int left = 0;
        int right = 0;
        for (int x = 548; x < 570; x++) {
            left += brightness(pixel(room, x, y)) > white ? 1 : 0;
            right += brightness(pixel(room, 544 + 160 - 1 - (x - 544), y)) > white ? 1 : 0;
        }
        CHECK(left > 8 && right > 8);
        CHECK(left - right < 8 && right - left < 8);                                   /* a mirrored pair */
    }
    CHECK(brightness(pixel(room, 566, 120)) > white && brightness(pixel(room, 544 + 160 - 1 - 22, 120)) > white);
    /* Sharp and straight (2026-12-08): the free edge is the same column on every row, with the glass right beside it, never a dither or a wobble. */
    const uint32_t edge = pixel(room, 544 + 33, 60);
    for (int y = 40; y < 180; y++) {
        CHECK(pixel(room, 544 + 33, y) == edge);                                       /* one straight line, all the way down */
        CHECK(pixel(room, 544 + 34, y) != edge);                                       /* and nothing of the curtain beyond it */
        CHECK(pixel(room, 544 + 160 - 1 - 33, y) == edge);                             /* the same on the mirrored one */
    }
}

/* The double door: both leaves are open, each towards the side it is on, so the knobs (gold) are on the outer edges. */
static void test_the_double_door_opens_both_ways(SDL_Surface *room)
{
    const int leaves[2][2] = { { 28, 0 }, { 124, 1 } };               /* x of the leaf, whether it is the right one */
    for (int i = 0; i < 2; i++) {
        long sum = 0;
        int count = 0;
        for (int y = 89; y < 192; y++) {
            for (int x = leaves[i][0]; x < leaves[i][0] + 40; x++) {
                const uint32_t rgb = pixel(room, x, y);
                if (rgb_r(rgb) > rgb_b(rgb) + 60 && rgb_r(rgb) > 0xa0) {
                    sum += x - leaves[i][0];
                    count++;
                }
            }
        }
        CHECK(count > 0);
        const long mean = sum / (count > 0 ? count : 1);
        CHECK(leaves[i][1] != 0 ? mean > 20 : mean < 20);
        CHECK(brightness(pixel(room, leaves[i][0] + 20, 150)) > 3 * 0xc0);          /* the white slab */
    }
    CHECK(brightness(pixel(room, 96, 150)) < 3 * 0xe0);                          /* between the leaves, the landing, not a door */
}

/* The duvet's diamonds: its lattice is a different colour from its field, and repeats every 8 pixels. */
static void test_the_duvet_has_its_diamonds(SDL_Surface *room)
{
    const int y = 168;
    int lattice = 0;
    int field = 0;
    for (int x = 344; x < 364; x++) {
        lattice += pixel(room, x, y) != pixel(room, 344, y) ? 1 : 0;
        field += pixel(room, x, y) == pixel(room, 344, y) ? 1 : 0;
    }
    CHECK(lattice > 0 && field > 0);
    CHECK(pixel(room, 344, y) == pixel(room, 352, y) || pixel(room, 344, y + 1) == pixel(room, 352, y + 1));
}

/* The ceiling light's pool warms the wall under it: the wall under the light is lighter than the wall as far from it. */
static void test_the_ceiling_light_lights_the_wall_under_it(SDL_Surface *room)
{
    int under = 0;
    int away = 0;
    for (int y = 20; y < 60; y++) {
        for (int x = 404; x < 428; x++) {
            under += brightness(pixel(room, x, y));
            away += brightness(pixel(room, x - 400, y));
        }
    }
    CHECK(under > away);
    CHECK(brightness(pixel(room, 416, 12)) > 3 * 0xe0);                               /* the disc itself: white */
}

/* The night outside is dark blue, and a few of its lights twinkle. */
static void test_the_window_shows_the_night(SDL_Surface *room, const RoomLights *lights)
{
    const uint32_t sky = pixel(room, 624, 24 + 20);
    CHECK(rgb_b(sky) > rgb_r(sky) + 10 && brightness(sky) < 3 * 0x60);
    int twinkling = 0, lamps = 0;
    for (int i = 0; i < lights->count; i++) {
        if (lights->items[i].rate == 0.0f) {                /* the two table lamps, which burn steadily */
            lamps++;
            continue;
        }
        twinkling++;
        CHECK(lights->items[i].x >= 564 && lights->items[i].x < 704 && lights->items[i].y >= 40 && lights->items[i].y < 128);
    }
    CHECK(twinkling >= 3);
    CHECK(lamps == 2);
}

/* A room that is not in the house has no picture (the renderer is never touched): the one gap the generic room tests leave in room_art.c. */
static void test_a_room_that_is_not_in_the_house_has_no_picture(void)
{
    RoomArt art;
    CHECK(!room_art_create(&art, NULL, HOUSE_ROOM_COUNT));
    CHECK(art.texture == NULL && art.front == NULL && art.width == 0);
}

void test_room_bedroom_drawn(void)
{
    test_a_room_that_is_not_in_the_house_has_no_picture();
    RoomLights lights;
    SDL_Surface *room = room_art_paint(HOUSE_BEDROOM, &lights);
    CHECK(room != NULL);
    if (room == NULL) {
        return;
    }
    test_the_tops_he_walks_on_are_painted_as_what_they_are(room);
    test_nothing_stands_under_the_window(room);
    test_a_curtain_hangs_at_each_side_of_the_window(room);
    test_the_double_door_opens_both_ways(room);
    test_the_duvet_has_its_diamonds(room);
    test_the_ceiling_light_lights_the_wall_under_it(room);
    test_the_window_shows_the_night(room, &lights);
    SDL_FreeSurface(room);
}
