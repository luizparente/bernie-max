/*
 * test_room_upper_staircase_draw.c - The Upper Staircase, painted for real (the generic checks of every room are in test_room_draw.c).
 */
#include <stdbool.h>
#include <string.h>

#include "core/config.h"
#include "render/paint.h"
#include "render/room_art.h"
#include "render/room_painters.h"
#include "sdl_check.h"
#include "world/house.h"
#include "world/room_upper_staircase.h"

static const RoomPiece *piece_of(int kind, int variant)
{
    int count;
    const RoomPiece *pieces = house_room_pieces(HOUSE_UPPER_STAIRCASE, &count);
    for (int i = 0; i < count; i++) {
        if (pieces[i].kind == kind && pieces[i].variant == variant) {
            return &pieces[i];
        }
    }
    return NULL;
}

/* The piece painted alone on a clear surface, as big as it is in the room; NULL (after a CHECK) when it cannot be. */
static SDL_Surface *paint_alone(const RoomPiece *piece, RoomLights *lights)
{
    SDL_Surface *surface = paint_surface(piece->w, piece->h);
    CHECK(surface != NULL);
    if (surface != NULL) {
        const RoomPen pen = { surface, 0, 0, piece->dw, piece->dh, piece->x, piece->y, lights, piece->w, piece->h, false };
        room_painter(piece->kind)->paint(&pen, piece->variant);
    }
    return surface;
}

/* How many pixels of the surface are painted, and the sum of their brightness. */
static int painted(SDL_Surface *surface, long *brightness)
{
    int count = 0;
    *brightness = 0;
    for (int y = 0; y < surface->h; y++) {
        for (int x = 0; x < surface->w; x++) {
            uint32_t rgb;
            int alpha;
            if (paint_get(surface, x, y, &rgb, &alpha) && alpha != 0) {
                count++;
                *brightness += rgb_r(rgb) + rgb_g(rgb) + rgb_b(rgb);
            }
        }
    }
    return count;
}

/* A door, the picture and the wall are not see-through: each fills its whole box. */
static void test_the_door_the_picture_and_the_wall_fill_their_boxes(void)
{
    static const int k_solid[] = { UPPER_STAIRCASE_KIND_DOOR, UPPER_STAIRCASE_KIND_PICTURE, UPPER_STAIRCASE_KIND_WALL };
    for (int i = 0; i < COUNT(k_solid); i++) {
        const RoomPiece *piece = piece_of(k_solid[i], 0);
        RoomLights lights = { .count = 0 };
        CHECK(piece != NULL);
        SDL_Surface *surface = paint_alone(piece, &lights);
        long brightness;
        CHECK(surface != NULL && painted(surface, &brightness) == piece->w * piece->h);
        SDL_FreeSurface(surface);
    }
}

/* The bedroom's doorway fills its box and is a pale room (the only doorway there is). */
static void test_the_bedroom_doorway_is_a_bright_room(void)
{
    const RoomPiece *piece = piece_of(UPPER_STAIRCASE_KIND_DOORWAY, 0);
    RoomLights lights = { .count = 0 };
    CHECK(piece != NULL);
    SDL_Surface *surface = paint_alone(piece, &lights);
    long brightness = 0;
    const int count = surface != NULL ? painted(surface, &brightness) : 1;
    CHECK(count == piece->w * piece->h);
    CHECK(brightness / count > 3 * 128);                        /* the pale blue wall: bright in all three channels on average */
    SDL_FreeSurface(surface);
}

/* The three pendant lights hang at three different heights, each with a warm bulb that blinks, all inside the room and under the ceiling. */
static void test_the_pendant_lights_are_three_bulbs_at_three_heights(void)
{
    RoomLights lights;
    SDL_Surface *room = room_art_paint(HOUSE_UPPER_STAIRCASE, &lights);
    CHECK(room != NULL);
    const RoomPiece *pendants = piece_of(UPPER_STAIRCASE_KIND_PENDANTS, 0);
    CHECK(pendants != NULL && lights.count == 3);
    for (int i = 0; i < lights.count && pendants != NULL; i++) {
        const RoomLight *light = &lights.items[i];
        CHECK(!light->glow);
        CHECK(light->x > pendants->x && light->x < pendants->x + pendants->w);
        CHECK(light->y > 12 && light->y < pendants->y + pendants->h);
        CHECK(rgb_r(light->rgb) > 200 && rgb_r(light->rgb) > rgb_b(light->rgb) + 50);          /* warm */
        for (int j = i + 1; j < lights.count; j++) {
            CHECK(lights.items[j].y != light->y);                                              /* all at different heights */
        }
    }
    /* Their glow warms the wall around them: the wall beside the cluster is redder than the wall far from it. */
    if (room != NULL && pendants != NULL) {
        uint32_t near_rgb, far_rgb;
        int alpha;
        CHECK(paint_get(room, lights.items[1].x + 12, lights.items[1].y, &near_rgb, &alpha));
        CHECK(paint_get(room, 310, lights.items[1].y, &far_rgb, &alpha));
        CHECK(rgb_r(near_rgb) - rgb_b(near_rgb) > rgb_r(far_rgb) - rgb_b(far_rgb));
    }
    SDL_FreeSurface(room);
}

/* A room that is not in the house has no art: refused before any renderer is touched, the art left empty. */
static void test_a_room_that_is_not_in_the_house_has_no_art(void)
{
    RoomArt art;
    memset(&art, 0xa5, sizeof art);
    CHECK(!room_art_create(&art, NULL, HOUSE_ROOM_COUNT));
    CHECK(art.texture == NULL && art.front == NULL && art.width == 0 && art.height == 0);
}

void test_room_upper_staircase_drawn(void)
{
    test_a_room_that_is_not_in_the_house_has_no_art();
    test_the_door_the_picture_and_the_wall_fill_their_boxes();
    test_the_bedroom_doorway_is_a_bright_room();
    test_the_pendant_lights_are_three_bulbs_at_three_heights();
}
