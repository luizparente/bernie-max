/*
 * test_room_staircase_draw.c - The Staircase, painted for real (the generic checks of every room are in test_room_draw.c):
 *   the signature things are where they should be and have their colours: the carpet on the steps, the oak banister, the
 *   glass of the two sidelights, the knob of the big door, the tiles and the planks.
 */
#include <stdbool.h>

#include "render/paint.h"
#include "render/room_art.h"
#include "render/room_staircase_colors.h"
#include "sdl_check.h"
#include "world/room_staircase.h"

/* The colour of the room's pixel (x, y), or 0xffffffff when it cannot be read. */
static uint32_t at(SDL_Surface *room, int x, int y)
{
    uint32_t rgb;
    int alpha;
    return paint_get(room, x, y, &rgb, &alpha) && alpha == 255 ? rgb : 0xffffffffu;
}

static int channel(uint32_t rgb, int shift)
{
    return (int)((rgb >> shift) & 0xffu);
}

/* A warm colour: red over green over blue. */
static bool warm(uint32_t rgb)
{
    return channel(rgb, 16) > channel(rgb, 8) && channel(rgb, 8) > channel(rgb, 0);
}

static bool dark(uint32_t rgb)
{
    return channel(rgb, 16) < 0x50 && channel(rgb, 8) < 0x50 && channel(rgb, 0) < 0x60;
}

void test_room_staircase_drawn(void)
{
    RoomLights lights;
    SDL_Surface *room = room_art_paint(HOUSE_STAIRCASE, &lights);
    CHECK(room != NULL);
    if (room == NULL) {
        return;
    }
    CHECK(lights.count == 0);                                           /* nothing in this hall blinks */

    /* The steps: a light grey carpet on top of each, whatever its height (the first one rises from the bare floor). */
    for (int step = 0; step < STAIRCASE_STEPS; step++) {
        const int x = STAIRCASE_FOOT_X + step * STAIRCASE_STEP + 8;
        const int top = STAIRCASE_FLOOR_Y - (step + 1) * STAIRCASE_STEP;
        CHECK(at(room, x, top) == CARPET_HI);
        CHECK(at(room, x, top + 5) == CARPET_LO);
    }
    CHECK(at(room, STAIRCASE_FOOT_X + 3 * STAIRCASE_STEP + 8, STAIRCASE_FLOOR_Y - 4 * STAIRCASE_STEP - 3) != 0xffffffffu);

    /* The handrail climbs from the foot to the head of the flight, and runs on level along the gallery. */
    const int rail_foot = STAIRCASE_FLOOR_Y - STAIRCASE_STEP - STAIRCASE_RAIL_H;
    CHECK(at(room, STAIRCASE_FOOT_X + 48, rail_foot - 48) == OAK);
    CHECK(at(room, STAIRCASE_FOOT_X + 96, rail_foot - 96 - 2) == OAK_HI);        /* lit above, shaded below */
    CHECK(at(room, STAIRCASE_FOOT_X + 96, rail_foot - 96 + 2) == OAK_DK);
    CHECK(at(room, 480, STAIRCASE_TOP_Y - STAIRCASE_RAIL_H) == OAK);
    int balusters = 0;                                                   /* the turned balusters, one every 8 pixels along the gallery */
    for (int x = 448; x < 606; x++) {
        balusters += at(room, x, STAIRCASE_TOP_Y - 12) != at(room, x + 1, STAIRCASE_TOP_Y - 12) && warm(at(room, x, STAIRCASE_TOP_Y - 12));
    }
    CHECK(balusters >= 36);                                              /* all the way to the edge, not stopping at a post */
    CHECK(at(room, 607, STAIRCASE_TOP_Y - STAIRCASE_RAIL_H) == OAK);    /* the rail goes off the scene... */
    for (int x = 560; x < 608; x++) {
        CHECK(!warm(at(room, x, STAIRCASE_TOP_Y - STAIRCASE_RAIL_H - 5)));       /* ...with no end post, and no doorway behind it */
    }

    /* The doors: the sidelight's ribbed glass, the lever; the big door's black knob. */
    const int glass_y = 85 + 4 + 3 + 2;
    const int left_x = 44 + 4 + 3;                                       /* the reeds of the left sidelight... */
    const int right_x = 44 + 4 + 22 + 3 + 75 + 3 + 3;                    /* ...and of the right one: the same glass */
    for (int side = 0; side < 2; side++) {
        const int x = side == 0 ? left_x : right_x;
        CHECK(at(room, x, glass_y) == GLASS_HI);
        CHECK(at(room, x + 1, glass_y) == GLASS);
        CHECK(at(room, x + 2, glass_y) == GLASS_LO);
    }
    CHECK(at(room, 44 + 4 + 22 + 3 + 9, 85 + 4 + 57) == BLACK);                /* the lever, on the door between them: at its left (2026-12-08) */
    CHECK(at(room, 44 + 4 + 22 + 3 + 75 - 10, 85 + 4 + 57) != BLACK);           /* and nothing at the right any more */
    CHECK(at(room, (STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP + 25) + 4 + 11, 85 + 4 + 56) == BLACK_HI);
    CHECK(at(room, (STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP + 25) + 4 + 37, 85 + 4 + 60) != at(room, (STAIRCASE_FOOT_X + STAIRCASE_STEPS * STAIRCASE_STEP + 25) + 4 + 11, 85 + 4 + 56));

    /* The floor: light tiles by the door, a metal strip, dark planks beyond. */
    CHECK(channel(at(room, 100, 200), 0) > 0x90 && channel(at(room, 100, 200), 8) > 0x90);
    CHECK(at(room, STAIRCASE_TILE_END + 1, 200) == 0xb4b9c8);
    CHECK(channel(at(room, 500, 200), 8) < 0x70);
    CHECK(dark(at(room, 110, 214)));                                     /* the one black mat on the tiles, before the door */
    CHECK(!dark(at(room, 110, 200)));                                    /* with tiles between it and the door */

    /* The dresser's top, the pinwheel's heart, the bare wall past the gallery. */
    CHECK(at(room, 224 + 2, 160) == 0xc8a47a);
    CHECK(at(room, 236 + 12, 104 + 12) == DOOR_HI);
    SDL_FreeSurface(room);
}
