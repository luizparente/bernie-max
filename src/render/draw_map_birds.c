#include "render/draw_map_birds.h"

#include <math.h>

#include "render/menu_style.h"

enum {
    FLOCKS = 3,
    FLOCK_BIRDS = 5,
    SHADOW_DROP = 14            /* how far below a bird its shadow falls, px */
};

#define GULL_BODY   0xf6f9ffu
#define GULL_EDGE   0x34467au
#define GULL_GROUND 0x1d2f6eu

typedef struct Flock {
    float period;               /* seconds to cross the screen and come round again */
    float phase;                /* where in the crossing it is at time 0 */
    int lane;                   /* the height it flies at, px */
    int heading;                /* +1 flies to the right, -1 to the left */
} Flock;

static const Flock k_flocks[FLOCKS] = {
    { 41.0f, 0.15f, 34, 1 },
    { 53.0f, 0.62f, 112, -1 },
    { 67.0f, 0.88f, 172, 1 },
};

/* A V: the leader, then pairs behind it (x is behind, flipped for a flock that flies left). */
static const int k_vee[FLOCK_BIRDS][2] = { { 0, 0 }, { -8, -4 }, { -8, 4 }, { -16, -8 }, { -16, 8 } };

/* One gull seen from above, nine pixels across: wings up or down, a dark edge under the white. */
static void draw_gull(SDL_Renderer *renderer, int x, int y, bool wings_up)
{
    const int lift = wings_up ? -1 : 1;
    for (int pass = 0; pass < 2; pass++) {
        const uint32_t rgb = pass == 0 ? GULL_EDGE : GULL_BODY;
        const int dy = pass == 0 ? 1 : 0;
        menu_fill(renderer, x - 4, y + 2 * lift + dy, 1, 1, rgb, 255);       /* the wing tips... */
        menu_fill(renderer, x + 4, y + 2 * lift + dy, 1, 1, rgb, 255);
        menu_fill(renderer, x - 3, y + lift + dy, 2, 1, rgb, 255);           /* ...the arms... */
        menu_fill(renderer, x + 2, y + lift + dy, 2, 1, rgb, 255);
        menu_fill(renderer, x - 1, y + dy, 3, 1, rgb, 255);                  /* ...and the body */
    }
    menu_fill(renderer, x - 1, y + SHADOW_DROP, 3, 1, GULL_GROUND, 40);
}

void draw_map_birds(SDL_Renderer *renderer, int view_w, float time)
{
    for (int f = 0; f < FLOCKS; f++) {
        const Flock *flock = &k_flocks[f];
        const float along = fmodf(time / flock->period + flock->phase, 1.0f);
        const int span = view_w + 80;
        const int lead = flock->heading > 0 ? -40 + (int)(along * (float)span) : view_w + 40 - (int)(along * (float)span);
        /* The flock rises and sinks a little as it goes. */
        const int bob = (int)lroundf(sinf(time * 0.6f + (float)f * 2.0f) * 3.0f);
        for (int b = 0; b < FLOCK_BIRDS; b++) {
            const int x = lead + flock->heading * k_vee[b][0];
            const int y = flock->lane + bob + k_vee[b][1];
            draw_gull(renderer, x, y, ((int)(time * 6.0f + (float)b * 0.7f + (float)f) & 1) != 0);
        }
    }
}
