/*
 * room_kitchen_slider.c - The sliding glass door onto the night, the room's way out. A white aluminium frame with a track
 *   at the foot. Its fixed pane, on the left, is a mirror of the kitchen it looks out of: dark glass with the reflection
 *   of a stainless fridge, an oven and a microwave, the ceiling lights as warm spots, and a diagonal sheen across it.
 *   The sliding pane has been pushed back over it, so the right half is OPEN: the real night, snow falling, a snowy
 *   deck and its rail, the pines beyond. It is the brightest thing in the room, and where he is going.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"
#include "world/room_kitchen.h"

#define FRAME 4                 /* the side posts */
#define HEADER 5
#define TRACK 6                 /* the foot: the track the panes slide in */
#define GLASS_W 84              /* the fixed pane's width */
#define STILE 8                 /* the sliding pane's edge: its stile and the handle */

/* The open half the painter leaves, where the world map's door (housewalk.c) lets him through. */
_Static_assert(FRAME + GLASS_W + STILE == KITCHEN_SLIDER_OPEN_FROM, "the open half starts where the sliding pane ends");
_Static_assert(KITCHEN_SLIDER_W - FRAME == KITCHEN_SLIDER_OPEN_TO, "and ends at the frame's post");

/* The glass takes a tint of what is reflected in it: `amount` of `rgb` over the night. */
static uint32_t reflect(uint32_t base, uint32_t rgb, int amount)
{
    return rgb_mix(base, rgb, amount);
}

static void mirror(const RoomPen *pen, int gx, int gy, int gw, int gh)
{
    pen_ramp(pen, gx, gy, gw, gh, KG_NIGHT_HI, KG_NIGHT, 4);
    /* The stainless fridge, tall and pale, its door split and its handle. */
    pen_box(pen, gx + 6, gy + 8, 24, gh - 8, reflect(KG_NIGHT, KSS, 80));
    pen_col(pen, gx + 6, gy + 8, gy + gh - 1, reflect(KG_NIGHT, KSS_DK, 90));
    pen_col(pen, gx + 29, gy + 8, gy + gh - 1, reflect(KG_NIGHT, KSS_HI, 110));
    pen_run(pen, gx + 6, gx + 29, gy + 36, reflect(KG_NIGHT, KSS_DK, 140));
    pen_box(pen, gx + 25, gy + 16, 2, 16, reflect(KG_NIGHT, KSS_HI, 170));
    pen_box(pen, gx + 25, gy + 42, 2, 24, reflect(KG_NIGHT, KSS_HI, 170));
    /* The microwave on a shelf, and the oven under it: black with steel frames. */
    pen_box(pen, gx + 38, gy + 24, 40, 20, reflect(KG_NIGHT, BLACK_HI, 90));
    pen_box(pen, gx + 41, gy + 27, 24, 14, reflect(KG_NIGHT, BLACK_DK, 150));
    pen_run(pen, gx + 38, gx + 77, gy + 24, reflect(KG_NIGHT, KSS, 130));
    pen_box(pen, gx + 68, gy + 28, 6, 3, reflect(KG_NIGHT, KSS_HI, 140));
    pen_box(pen, gx + 38, gy + 48, 40, 34, reflect(KG_NIGHT, KSS_LO, 90));
    pen_box(pen, gx + 42, gy + 56, 32, 18, reflect(KG_NIGHT, BLACK_DK, 160));
    pen_run(pen, gx + 40, gx + 75, gy + 52, reflect(KG_NIGHT, KSS_HI, 150));
    pen_dot(pen, gx + 46, gy + 50, 0x4de3c8);
    /* The cabinets up above and the warm ceiling lights. */
    pen_box(pen, gx, gy, gw, 7, reflect(KG_NIGHT, KC, 60));
    pen_run(pen, gx, gx + gw - 1, gy + 7, reflect(KG_NIGHT, KC_LO, 80));
    for (int i = 0; i < 2; i++) {
        const int sx = gx + 28 + i * 34;
        for (int r = 4; r >= 1; r--) {
            pen_disc(pen, sx, gy + 12, r * 2, r, reflect(KG_NIGHT, LIGHT_WARM, 40 + (5 - r) * 36), reflect(KG_NIGHT, LIGHT_WARM, 40 + (5 - r) * 36));
        }
    }
    /* Two bands of sheen, slanting across the glass: a lighter pixel where the dither lets it through. */
    for (int y = 0; y < gh; y++) {
        for (int x = 0; x < gw; x++) {
            const int d = (x + y) % 50;
            const int band = d < 8 ? 1 : (d >= 12 && d < 16 ? 2 : 0);
            if (band != 0 && bayer4(pen->wx + gx + x, pen->wy + gy + y) < (band == 1 ? 5 : 3)) {
                pen_dot(pen, gx + x, gy + y, rgb_mix(pen_peek(pen, gx + x, gy + y), 0xdfe8ff, 52));
            }
        }
    }
}

static void far_pine(const RoomPen *pen, int cx, int base, int h)
{
    for (int i = 0; i < h; i++) {
        const int half = i * (h / 4 + 1) / h;
        pen_run(pen, cx - half, cx + half, base - h + i, i % 3 == 1 ? NIGHT_LO : 0x0a1646);
    }
    pen_dot(pen, cx, base - h, SNOW);
}

static void night(const RoomPen *pen, int gx, int gy, int gw, int gh)
{
    pen_ramp(pen, gx, gy, gw, gh, NIGHT_LO, NIGHT_HI, 6);
    pen_speckle(pen, gx, gy, gw, gh * 2 / 3, SNOW_HI, 4, 0x57b1u);       /* the stars, and the snow falling */
    pen_speckle(pen, gx, gy, gw, gh, SNOW, 5, 0x57b2u);
    pen_speckle(pen, gx, gy, gw, gh * 2 / 3, GOLD_HI, 2, 0x57b3u);
    const int ground = gy + gh - 14;
    far_pine(pen, gx + 10, ground - 12, 20);                             /* pines beyond the deck */
    far_pine(pen, gx + 24, ground - 10, 28);
    far_pine(pen, gx + 38, ground - 12, 16);
    pen_box(pen, gx, ground - 12, gw, 12, 0x0e1a52);                     /* a snowy hill under them */
    for (int x = 0; x < gw; x++) {
        pen_dot(pen, gx + x, ground - 12 - (x % 7 < 3 ? 1 : 0), SNOW_LO);
    }
    pen_box(pen, gx, ground, gw, 14, SNOW);                              /* the deck under snow */
    pen_run(pen, gx, gx + gw - 1, ground, SNOW_HI);
    pen_run(pen, gx, gx + gw - 1, ground + 8, SNOW_LO);
    pen_run(pen, gx, gx + gw - 1, gy + gh - 1, SNOW_LO);
    for (int i = 0; i < 5; i++) {                                        /* the deck's rail: posts and a snowy top */
        pen_box(pen, gx + 3 + i * 10, ground - 14, 2, 14, BLACK_LO);
    }
    pen_run(pen, gx, gx + gw - 1, ground - 14, SNOW_HI);
    pen_run(pen, gx, gx + gw - 1, ground - 13, BLACK);
    pen_run(pen, gx, gx + gw - 1, ground - 7, BLACK_LO);
}

void room_kitchen_slider_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, 0, 0, w, h, WHITE);                                     /* the frame */
    pen_run(pen, 0, w - 1, 0, WHITE_HI);
    pen_col(pen, w - 1, 0, h - 1, WHITE_HI);
    pen_col(pen, 0, 0, h - 1, WHITE_LO);

    const int gy = HEADER;
    const int gh = h - HEADER - TRACK;
    mirror(pen, FRAME, gy, GLASS_W, gh);
    const int open_x = FRAME + GLASS_W + STILE;
    night(pen, open_x, gy, w - FRAME - open_x, gh);

    /* The sliding pane's stile, over the fixed pane, with its handle. */
    const int sx = FRAME + GLASS_W;
    pen_box(pen, sx, gy, STILE, gh, WHITE);
    pen_col(pen, sx, gy, gy + gh - 1, WHITE_LO);
    pen_col(pen, sx + STILE - 1, gy, gy + gh - 1, WHITE_HI);
    pen_col(pen, sx + STILE - 2, gy, gy + gh - 1, WHITE_LO);
    pen_box(pen, sx + 2, gy + 34, 3, 26, KSS);
    pen_col(pen, sx + 4, gy + 34, gy + 59, KSS_HI);
    pen_col(pen, sx + 2, gy + 34, gy + 59, KSS_LO);
    /* The shadow the stile throws on the open night, and the frame's inner edges. */
    for (int y = gy; y < gy + gh; y++) {
        pen_dot(pen, open_x, y, bayer4(pen->wx + open_x, pen->wy + y) < 9 ? KG_NIGHT_LO : NIGHT_LO);
    }
    pen_col(pen, FRAME - 1, gy, gy + gh - 1, WHITE_DK);
    pen_run(pen, FRAME, w - FRAME - 1, gy - 1, WHITE_LO);
    /* The header, and the track at the foot with the threshold in front of it. */
    pen_run(pen, 0, w - 1, HEADER - 2, WHITE_LO);
    pen_run(pen, 0, w - 1, HEADER - 1, WHITE_DK);
    pen_box(pen, 0, h - TRACK, w, TRACK, WHITE_LO);
    pen_run(pen, 0, w - 1, h - TRACK, WHITE_DK);
    pen_run(pen, 0, w - 1, h - TRACK + 1, KSS_HI);
    pen_run(pen, 0, w - 1, h - TRACK + 2, KSS);
    pen_run(pen, 0, w - 1, h - 2, KSS_LO);
    pen_run(pen, 0, w - 1, h - 1, WHITE_DK);
}
