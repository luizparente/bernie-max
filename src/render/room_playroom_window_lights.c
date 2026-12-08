/*
 * room_playroom_window_lights.c - The Christmas lights on the playroom's window (a piece drawn over it, the same
 *   128 x 112): a cord in a swag across each half of the frame with a bulb every seven pixels (they blink in waves,
 *   pen_light), and from it, on thin silver threads, five shiny stars  of different sizes, each with a bright core
 *   that glows and two of them with the colourful glow (pen_glow) of the tree's star.
 */
#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define LEFT_X 14               /* where the cord starts and ends, in the piece (over the curtains' inner edges) */
#define RIGHT_X 114
#define MID_X 64                /* the mullion, where the two swags meet */
#define TOP_Y 17                /* the cord at the frame's top */
#define SAG 11                  /* how far a swag hangs in its middle */
#define BULB_EVERY 7

typedef struct Star {
    int x;                      /* the thread, in the piece */
    int length;                 /* from the cord to the star's top */
    int big;                    /* 1: the 9 px star, 0: the 7 px one */
    bool silver;
    bool glow;                  /* the colourful glow, too */
} Star;

static const Star k_stars[] = {
    { 36, 30, 1, false, true },
    { 50, 14, 0, true, false },
    { 58, 24, 1, false, false },
    { 78, 8, 1, true, true },
    { 92, 10, 0, false, false },
};

/* The star's shape, 9 and 7 wide: one char a pixel. */
static const char *const k_big[9] = {
    "....o....", "...ooo...", "ooooooooo", ".ooooooo.", "..ooooo..",
    "..ooooo..", ".ooo.ooo.", ".oo...oo.", ".o.....o.",
};
static const char *const k_small[7] = {
    "...o...", "..ooo..", "ooooooo", ".ooooo.", "..ooo..", ".oo.oo.", ".o...o.",
};

/* A star, its top at (cx, top): lit in its upper right, shaded in its lower left, a white-hot core. */
static void star(const RoomPen *pen, int cx, int top, bool big, bool silver)
{
    const char *const *rows = big ? k_big : k_small;
    const int n = big ? 9 : 7;
    const uint32_t hi = silver ? WHITE_HI : GOLD_HI;
    const uint32_t mid = silver ? 0xc9d6e8 : GOLD;
    const uint32_t lo = silver ? 0x8c9ab4 : GOLD_LO;
    for (int y = 0; y < n; y++) {
        for (int x = 0; x < n; x++) {
            if (rows[y][x] != 'o') {
                continue;
            }
            const int dx = x - n / 2;
            const int dy = y - n / 2;
            pen_dot(pen, cx - n / 2 + x, top + y, dx - dy > 1 ? hi : (dx - dy < -1 ? lo : mid));
        }
    }
    pen_dot(pen, cx, top + n / 2, LIGHT_HOT);
    pen_light(pen, cx, top + n / 2, LIGHT_HOT);
}

/* The cord's height at x: a swag over each half. */
static int sag_at(int x)
{
    const int mid = x < MID_X ? (LEFT_X + MID_X) / 2 : (MID_X + RIGHT_X) / 2;
    const int half = (MID_X - LEFT_X) / 2;
    const int d = x - mid;
    return TOP_Y + SAG - SAG * d * d / (half * half);
}

void room_playroom_window_lights_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    static const uint32_t k_bulb[5] = { 0xff5a4e, 0xffd23f, 0x5be08a, 0x5fb4ff, 0xff8fd0 };
    for (int x = LEFT_X; x <= RIGHT_X; x++) {
        pen_dot(pen, x, sag_at(x), BLACK_LO);
        if ((x - LEFT_X) % BULB_EVERY == 0) {
            const uint32_t bulb = k_bulb[((x - LEFT_X) / BULB_EVERY) % 5];
            const int y = sag_at(x);
            pen_dot(pen, x, y + 1, BLACK_LO);                                   /* the socket */
            pen_box(pen, x - 1, y + 2, 3, 3, rgb_mix(bulb, BLACK_LO, 85));     /* dim: the light blinks on it */
            pen_dot(pen, x, y + 2, rgb_mix(bulb, WHITE_HI, 140));               /* the glint on its glass */
            pen_light(pen, x, y + 3, bulb);
        }
    }
    for (int i = 0; i < (int)(sizeof k_stars / sizeof k_stars[0]); i++) {
        const Star *s = &k_stars[i];
        const int y = sag_at(s->x) + 1;
        pen_col(pen, s->x, y, y + s->length, 0xdfe6f2);                          /* the thread */
        star(pen, s->x, y + s->length + 1, s->big != 0, s->silver);
        if (s->glow) {
            pen_glow(pen, s->x, y + s->length + 1 + (s->big != 0 ? 4 : 3));
        }
    }
}
