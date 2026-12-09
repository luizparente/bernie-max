#include "render/draw_map_sea_life.h"

#include <math.h>

#include "render/menu_style.h"

enum {
    RIPPLE_DOTS = 22
};

#define WHALE_CYCLE 13.0f           /* seconds from one surfacing to the next */
#define DOLPHIN_CYCLE 6.5f          /* ...and from one leap to the next */
#define WHALE_BACK  0x12214bu
#define WHALE_LIGHT 0x7fb2e8u
#define WHALE_BELLY 0xe3f1ffu
#define SPRAY       0xeef8ffu
#define RIPPLE      0xdcefffu
#define FLOE_TOP    0xeef7ffu
#define FLOE_SIDE   0x9ec6eau
#define PENGUIN_INK 0x1a1f3cu
#define PENGUIN_BEAK 0xff9a2eu
#define BEAR_FUR    0xf8fcffu
#define BEAR_SHADE  0xc5d9eeu
#define BEAR_OUTLINE 0x5c7faeu
#define DOLPHIN     0x8fbff0u

/* A ring of ripples `age` (0..1) of the way out from (x, y): `rx` wide at most, a third as tall, broken into dots, fading as it widens. */
static void draw_ripple(SDL_Renderer *renderer, int x, int y, float rx, float age)
{
    const int alpha = (int)(170.0f * (1.0f - age));
    const float reach = 3.0f + rx * age;
    for (int i = 0; i < RIPPLE_DOTS; i++) {
        const float angle = 6.2831853f * (float)i / (float)RIPPLE_DOTS;
        menu_fill(renderer, x + (int)lroundf(cosf(angle) * reach), y + (int)lroundf(sinf(angle) * reach * 0.34f), 1, 1, RIPPLE, alpha);
    }
}

/* A whale: surfaces (u 0 .. 0.5), spouts, then dives and shows its tail (0.5 .. 0.62), then is gone. */
static void draw_whale(SDL_Renderer *renderer, int x, int y, float u)
{
    const float up = sinf(3.1415927f * fminf(u / 0.5f, 1.0f));              /* how far its back has come out */
    const int back = (int)lroundf(up * 5.0f);
    /* the back: a dome, a row at a time (21, 17, 13, 9, 5 wide), dark with a bright rim along its top and foam at the waterline */
    for (int row = 0; row < 5; row++) {
        const int half = 10 - 2 * row;
        menu_fill(renderer, x - half, y - row, 2 * half + 1, back > row ? 1 : 0, WHALE_BACK, 255);
        menu_fill(renderer, x - half + 1, y - row, 2, back > row ? 1 : 0, WHALE_LIGHT, 255);              /* lit from the upper left */
    }
    menu_fill(renderer, x - 3, y - back + 1, 7, back > 0 ? 1 : 0, WHALE_LIGHT, 200);                      /* the crown */
    for (int foam = 0; foam < 7; foam++) {
        menu_fill(renderer, x - 11 + 3 * foam, y + 1 - (foam & 1), 2, 1, SPRAY, (int)(210.0f * up));
    }
    menu_fill(renderer, x + 5, y - back - 1, 3, back > 1 ? 1 : 0, WHALE_BACK, 255);                       /* the blowhole's bump */
    /* the spout: drops thrown up and out, a few at a time */
    const float spout = fmaxf(0.0f, 1.0f - fabsf(u - 0.22f) / 0.14f);
    for (int d = 0; d < 7; d++) {
        const float t = fminf(1.0f, spout * 1.4f) * (0.5f + 0.08f * (float)d);
        const int dx = (int)lroundf(((float)d - 3.0f) * 1.7f * t) + 7;
        const int dy = -back - (int)lroundf(12.0f * t - 7.0f * t * t * (0.7f + 0.1f * (float)(d % 3)));
        menu_fill(renderer, x + dx, y + dy - 2, 1, 2, SPRAY, (int)(230.0f * spout));
    }
    /* the tail, as it goes under */
    const float tail = sinf(3.1415927f * fminf(fmaxf((u - 0.5f) / 0.12f, 0.0f), 1.0f));
    const int fluke = (int)lroundf(tail * 7.0f);
    menu_fill(renderer, x - 14, y - fluke + 1, 2, fluke, WHALE_BACK, 255);
    menu_fill(renderer, x - 17, y - fluke, 8, fluke > 0 ? 2 : 0, WHALE_BACK, 255);
    menu_fill(renderer, x - 16, y - fluke, 6, fluke > 0 ? 1 : 0, WHALE_LIGHT, 255);
}

/* A dolphin leaping in an arc from the left to the right of its spot, a splash where it goes in and where it comes out. */
static void draw_dolphin(SDL_Renderer *renderer, int x, int y, float u)
{
    const float leap = fminf(u / 0.3f, 1.0f);                                  /* 0 .. 1 while it is in the air */
    const bool in_air = u < 0.3f;
    for (int k = 0; k < 5; k++) {                                               /* five pieces of its body, nose first */
        const float s = fmaxf(leap - (float)k * 0.045f, 0.0f);
        const int px = x - 14 + (int)lroundf(28.0f * s);
        const int py = y - (int)lroundf(16.0f * 4.0f * s * (1.0f - s));
        const int width = k == 0 ? 2 : 3;
        menu_fill(renderer, px, py - 1, width, 2, DOLPHIN, in_air ? 255 : 0);
        menu_fill(renderer, px, py, width, 1, WHALE_BELLY, in_air ? 255 : 0);
    }
    /* the splashes, opening and fading as the dolphin is gone again */
    const float after = fminf(fmaxf((u - 0.02f) / 0.4f, 0.0f), 1.0f);
    const float out = fminf(fmaxf((u - 0.28f) / 0.4f, 0.0f), 1.0f);
    draw_ripple(renderer, x - 14, y, 9.0f, after);
    draw_ripple(renderer, x + 14, y, 9.0f, out);
    menu_fill(renderer, x + 13, y - (int)(4.0f * sinf(3.1415927f * out)), 1, 2, SPRAY, (int)(220.0f * (1.0f - out)));
    menu_fill(renderer, x + 16, y - (int)(3.0f * sinf(3.1415927f * out)), 1, 1, SPRAY, (int)(220.0f * (1.0f - out)));
}

/* The floe: bobbing and drifting a little, and the ripples it makes. Returns where the top of it is, for what rides on it. */
static void draw_floe_ice(SDL_Renderer *renderer, int fx, int fy, int half)
{
    menu_fill(renderer, fx - half, fy, 2 * half + 1, 3, FLOE_TOP, 255);
    menu_fill(renderer, fx - half + 2, fy - 1, 2 * half - 3, 1, FLOE_TOP, 255);
    menu_fill(renderer, fx - half + 1, fy + 3, 2 * half - 1, 1, FLOE_SIDE, 255);
    menu_fill(renderer, fx - half + 4, fy + 4, 2 * half - 7, 1, FLOE_SIDE, 120);
}

/* A penguin on a floe, waddling to and fro on it. */
static void draw_penguin_floe(SDL_Renderer *renderer, int x, int y, float time, float phase)
{
    const int fx = x + (int)lroundf(sinf(time * 0.3f + phase * 6.2831853f) * 4.0f);
    const int fy = y + (int)lroundf(sinf(time * 1.1f + phase * 9.0f));
    draw_floe_ice(renderer, fx, fy, 8);
    const float walk = sinf(time * 0.8f + phase * 5.0f);
    const int px = fx + (int)lroundf(walk * 4.0f);
    const int step = ((int)(time * 4.0f) & 1);
    menu_fill(renderer, px - 1, fy - 6, 3, 5, PENGUIN_INK, 255);
    menu_fill(renderer, px - 1, fy - 5, 1, 3, 0xffffff, 255);
    menu_fill(renderer, px + (walk > 0.0f ? 1 : -1), fy - 5, 1, 1, PENGUIN_BEAK, 255);
    menu_fill(renderer, px - 1 + step, fy - 1, 1, 1, PENGUIN_BEAK, 255);
    menu_fill(renderer, px + 1 - step, fy - 1, 1, 1, PENGUIN_BEAK, 255);
    draw_ripple(renderer, fx, fy + 4, 14.0f, fmodf(time * 0.25f + phase, 1.0f));
}

/* A polar bear on a bigger floe, pacing it and now and then lowering its head to sniff the ice. */
static void draw_bear_floe(SDL_Renderer *renderer, int x, int y, float time, float phase)
{
    const int fx = x + (int)lroundf(sinf(time * 0.25f + phase * 6.2831853f) * 3.0f);
    const int fy = y + (int)lroundf(sinf(time * 0.9f + phase * 7.0f));
    draw_floe_ice(renderer, fx, fy, 12);
    const float pace = sinf(time * 0.5f + phase * 4.0f);
    const int dir = cosf(time * 0.5f + phase * 4.0f) >= 0.0f ? 1 : -1;
    const int bx = fx + (int)lroundf(pace * 5.0f);
    const int sniff = (int)(time * 0.7f + phase * 3.0f) % 3 == 0 ? 1 : 0;            /* one pace in three the head goes down */
    const int stride = ((int)(time * 3.0f) & 1);
    const int head = bx + dir * 4 - (dir > 0 ? 0 : 2);
    menu_fill(renderer, bx - 5, fy - 6, 11, 6, BEAR_OUTLINE, 255);                  /* a blue-grey outline so white reads on white */
    menu_fill(renderer, head - 1, fy - 8 + sniff * 2, 5, 5, BEAR_OUTLINE, 255);
    menu_fill(renderer, bx - 4, fy - 5, 9, 4, BEAR_FUR, 255);                       /* body */
    menu_fill(renderer, bx - 4, fy - 2, 9, 1, BEAR_SHADE, 255);
    menu_fill(renderer, head, fy - 6 + sniff * 2, 3, 3, BEAR_FUR, 255);              /* head */
    menu_fill(renderer, head + (dir > 0 ? 2 : 0), fy - 5 + sniff * 2, 1, 1, PENGUIN_INK, 255);        /* nose */
    menu_fill(renderer, head + (dir > 0 ? 0 : 2), fy - 7 + sniff * 2, 1, 1, PENGUIN_INK, 255);        /* an ear */
    menu_fill(renderer, bx - 3 + stride, fy - 1, 2, 1, BEAR_SHADE, 255);            /* paws */
    menu_fill(renderer, bx + 2 - stride, fy - 1, 2, 1, BEAR_SHADE, 255);
    draw_ripple(renderer, fx, fy + 4, 18.0f, fmodf(time * 0.2f + phase, 1.0f));
}

void draw_map_sea_life(SDL_Renderer *renderer, const MapSeaSpot spots[MAP_SEA_SPOTS], float time)
{
    for (int i = 0; i < MAP_SEA_SPOTS; i++) {
        const MapSeaSpot *spot = &spots[i];
        const float u = fmodf(time / (i % 4 == 2 ? DOLPHIN_CYCLE : WHALE_CYCLE) + spot->phase, 1.0f);
        switch (i % 4) {
        case 0:
            draw_ripple(renderer, spot->x, spot->y + 1, 22.0f, fmodf(u * 2.0f, 1.0f));
            draw_whale(renderer, spot->x, spot->y, u);
            break;
        case 1:
            draw_penguin_floe(renderer, spot->x, spot->y, time, spot->phase);
            break;
        case 2:
            draw_dolphin(renderer, spot->x, spot->y, u);
            break;
        case 3:
        default:
            draw_bear_floe(renderer, spot->x, spot->y, time, spot->phase);
            break;
        }
    }
}
