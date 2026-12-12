/*
 * draw_tank.[ch] - The Sugar Plum Baron's Cannon Tank (see draw_tank.h).
 */
#include "render/draw_tank.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/freeze.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"

#define NONE 0u         /* (no colour: 0 is not used by any part, they are all lighter than black) */

#define PLUM         0x6b3a7a
#define PLUM_LIGHT   0x9a62a8
#define PLUM_DARK    0x452456
#define CARAMEL      0xe0a040
#define CARAMEL_LO   0xa8702a
#define STEEL        0x6a6480
#define STEEL_LIGHT  0x9c96b4
#define STEEL_DARK   0x3e3a52
#define LICORICE     0x2a1f2e
#define LICORICE_HI  0x4c3d55
#define CANE_RED     0xe0303a
#define CANE_WHITE   0xfff6ea
#define MINT         0x8fe3b0
#define MINT_DARK    0x3fae78
#define CORE_HOT     0xfff0b0
#define CORE_MID     0xff9a3a
#define CORE_EDGE    0xff4a6a
#define SKIN         0xf1c9a0
#define EYE          0x2a1018
#define OUTLINE      0x23102c
#define SHELL_BODY   0xe0a040
#define SHELL_DARK   0x8a4f20
#define GOO          0xffc4e2
#define GOO_SHADE    0xe58ab6
#define GOO_DARK     0xa8487a

typedef struct Look {
    bool open;          /* the core is open */
    float glow;         /* 0..1: how bright the core flickers */
    int phase;          /* the tracks' tread offset */
    float flash;
} Look;

static bool in_ellipse(int x, int up, int cx, int cy, int rx, int ry)
{
    const float a = (float)(x - cx) / (float)rx;
    const float b = (float)(up - cy) / (float)ry;
    return a * a + b * b <= 1.0f;
}

/* A wheel: a gumdrop on the track. */
static uint32_t wheel_at(int x, int up, int cx, int index)
{
    static const uint32_t k_wheel[3] = { MINT, CARAMEL, 0xff8aa8 };
    if (!in_ellipse(x, up, cx, 4, 4, 4)) {
        return NONE;
    }
    if (x == cx && up == 4) {
        return LICORICE;                                    /* the hub */
    }
    return (x > cx && up > 4) ? 0xfff6ea : k_wheel[index % 3];
}

/* The colour of the picture's pixel (x right of the middle, up from its feet); NONE outside. The picture faces right. */
static uint32_t pixel_at(const Look *look, int x, int up)
{
    /* The barrel, a candy cane. */
    if (x >= 12 && x <= 37 && up >= 25 && up <= 31) {
        if (x >= 34) {
            return up == 25 || up == 31 ? MINT_DARK : (up >= 29 ? 0xd8ffe8 : MINT);
        }
        if (up == 31) {
            return ((x + up) / 3) % 2 == 0 ? 0xff6b6e : CANE_WHITE;       /* lit from above */
        }
        if (up == 25) {
            return ((x + up) / 3) % 2 == 0 ? 0x9c1c2e : 0xd9c4bd;
        }
        return ((x + up) / 3) % 2 == 0 ? CANE_RED : CANE_WHITE;
    }
    /* The Baron: a top hat and a stern little face in the turret's cupola. */
    if (x >= 3 && x <= 9 && up >= 38 && up <= 43) {
        return up == 39 ? CARAMEL : (x >= 8 ? PLUM_LIGHT : PLUM_DARK);
    }
    if (x >= 2 && x <= 10 && up == 37) {
        return PLUM;                                                       /* the brim */
    }
    if (x >= 4 && x <= 9 && up >= 32 && up <= 36) {
        return (up == 35 && (x == 5 || x == 8)) ? EYE : SKIN;
    }
    /* The turret: a dome. */
    if (up >= 24 && in_ellipse(x, up, 6, 24, 12, 9)) {
        if (up <= 25) {
            return CARAMEL_LO;
        }
        return (x >= 9 || up >= 30) ? PLUM_LIGHT : (x <= -3 ? PLUM_DARK : PLUM);
    }
    /* The hatch of the core, on its back. */
    if (x >= -20 && x <= -3 && up >= 24 && up <= 31) {
        const bool frame = x == -20 || x == -3 || up == 31;
        if (frame) {
            return look->open ? CARAMEL : STEEL_LIGHT;
        }
        if (look->open) {
            const int d = abs(x + 11) / 2 + (up < 27 ? 1 : 0);
            if (look->glow > 0.5f) {
                return d <= 1 ? CORE_HOT : (d <= 3 ? CORE_MID : CORE_EDGE);
            }
            return d <= 0 ? CORE_HOT : (d <= 2 ? CORE_MID : CORE_EDGE);
        }
        if (((x + 20) % 6 == 3) && (up == 25 || up == 29)) {
            return STEEL_LIGHT;                                            /* rivets */
        }
        return up >= 29 ? STEEL : STEEL_DARK;
    }
    /* The hull: a hood sloping down at the front. */
    const int right = 24 - (up - 8) * 6 / 16;
    if (up >= 8 && up < 24 && x >= -26 && x <= right) {
        if (up == 23) {
            return PLUM_LIGHT;
        }
        if (up == 16 || up == 9) {
            return CARAMEL;                                                /* the trim */
        }
        if (x >= right - 1) {
            return PLUM_LIGHT;                                             /* the lit front edge */
        }
        if (x == -10 || x == 6) {
            return PLUM_DARK;                                              /* panel seams */
        }
        if ((x + 26) % 8 == 4 && (up == 12 || up == 20)) {
            return CARAMEL_LO;                                             /* rivets */
        }
        return up < 12 ? PLUM_DARK : PLUM;
    }
    /* The tracks and their wheels. */
    if (up >= 0 && up < 9) {
        const bool round_end = (x < -22 || x > 22) ? in_ellipse(x, up, x < 0 ? -22 : 22, 4, 5, 5) : true;
        if (x >= -27 && x <= 27 && round_end) {
            for (int i = 0; i < 4; i++) {
                const uint32_t wheel = wheel_at(x, up, -20 + i * 13, i);
                if (wheel != NONE) {
                    return wheel;
                }
            }
            if (up == 8) {
                return LICORICE_HI;
            }
            return ((x + look->phase) & 3) < 2 ? LICORICE : LICORICE_HI;     /* the tread */
        }
    }
    return NONE;
}

static uint32_t mix_white(uint32_t rgb, float t)
{
    const float r = (float)((rgb >> 16) & 0xff);
    const float g = (float)((rgb >> 8) & 0xff);
    const float b = (float)(rgb & 0xff);
    return ((uint32_t)(r + (255.0f - r) * t) << 16) | ((uint32_t)(g + (255.0f - g) * t) << 8) | (uint32_t)(b + (255.0f - b) * t);
}

void draw_tank_at(SDL_Renderer *renderer, const Tank *tank, int sx, int sy, float time)
{
    Look look = { .open = tank->mode == TANK_VENTING, .glow = 0.5f + 0.5f * sinf(time * 14.0f), .phase = (int)floorf(tank->pos.x / 3.0f) };
    look.flash = tank->flash > 0.0f && ((int)(tank->flash * 16.0f) & 1) ? 0.75f : 0.0f;
    const int dir = tank->facing < 0 ? -1 : 1;
    int shake_x = 0;
    int shake_y = 0;
    if (tank->mode == TANK_DYING) {
        const int s = (int)floorf(time * 40.0f);
        shake_x = (s % 3) - 1;
        shake_y = ((s / 2) % 2);
        look.flash = (s % 4 < 2) ? 0.5f : 0.0f;
    }
    const float frozen = freeze_amount(tank->frozen);
    const SDL_Rect box = { sx - TANK_REACH_X, sy - TANK_REACH_UP, 2 * TANK_REACH_X + 1, TANK_REACH_UP + 3 };
    if (frozen > 0.0f) {
        frost_begin(box.x, box.y, frozen, (float)sx);
    }
    const int lean = tank->mode == TANK_CHARGING ? 0 : (tank->mode == TANK_BACKING ? (int)floorf(0.5f + sinf(time * 30.0f)) : 0);
    for (int dy = -TANK_REACH_UP; dy <= 0; dy++) {
        for (int dx = -TANK_REACH_X; dx <= TANK_REACH_X; dx++) {
            const int x = dx * dir;
            const int up = -dy;
            const uint32_t body = pixel_at(&look, x, up);
            uint32_t colour = body;
            if (body == NONE) {
                const bool edge = pixel_at(&look, x - 1, up) != NONE || pixel_at(&look, x + 1, up) != NONE || pixel_at(&look, x, up - 1) != NONE || pixel_at(&look, x, up + 1) != NONE;
                if (!edge) {
                    continue;
                }
                colour = OUTLINE;
            } else if (look.flash > 0.0f) {
                colour = mix_white(colour, look.flash);
            }
            fill_square(renderer, colour, sx + dx + shake_x, sy + dy + shake_y + lean, 1);
        }
    }
    frost_end();
    if (frozen > 0.0f) {
        draw_frozen(renderer, box, frozen, (uint32_t)sx, (float)sy);
    }
}

/* A shell: a gumball bomb with a sooty trail and a spark on its fuse. */
static void draw_shell(SDL_Renderer *renderer, const TankShell *shell, int sx, int sy, float time)
{
    const float len = hypotf(shell->vel.x, shell->vel.y);
    const float ux = len > 0.0f ? shell->vel.x / len : 0.0f;
    const float uy = len > 0.0f ? shell->vel.y / len : 0.0f;
    for (int i = 4; i >= 1; i--) {
        fill_square(renderer, i % 2 == 0 ? STEEL : LICORICE_HI, sx - (int)lroundf(ux * (float)i * 3.0f), sy - (int)lroundf(uy * (float)i * 3.0f), i > 2 ? 1 : 2);
    }
    fill_square(renderer, OUTLINE, sx - 4, sy - 3, 8);
    fill_square(renderer, OUTLINE, sx - 3, sy - 4, 6);
    fill_square(renderer, SHELL_BODY, sx - 3, sy - 3, 6);
    fill_square(renderer, SHELL_DARK, sx - 3, sy + 1, 6);
    fill_square(renderer, 0xfff0b0, sx - 1, sy - 2, 2);
    fill_square(renderer, ((int)(time * 20.0f) & 1) ? CORE_HOT : CORE_MID, sx + (ux > 0.0f ? -4 : 3), sy - 5, 2);      /* the fuse's spark */
}

/* A burst: a splash of syrupy goo that sinks and thins. */
static void draw_burst(SDL_Renderer *renderer, const TankShell *shell, int sx, int sy)
{
    const float life = 1.0f - shell->age / TANK_SHELL_BURST_TIME;
    const int half = (int)(TANK_SHELL_BURST_WIDTH / 2.0f * (1.0f - 0.2f * life));
    const int height = 2 + (int)(7.0f * life);
    for (int row = 0; row < height; row++) {
        const int w = half - row * 2;
        if (w <= 0) {
            break;
        }
        fill_row(renderer, sx - w, sy - 1 - row, 2 * w, row == height - 1 ? GOO : (row % 2 == 0 ? GOO_SHADE : GOO));
        fill_square(renderer, GOO_DARK, sx - w, sy - 1 - row, 1);
        fill_square(renderer, GOO_DARK, sx + w - 1, sy - 1 - row, 1);
    }
}

void draw_tank(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    const Tank *tank = &game->tank;
    if (!tank->present) {
        return;
    }
    const int sx = origin_x + to_pixel(tank->pos.x + TANK_WIDTH / 2.0f);
    if (tank->mode != TANK_GONE && sx > -TANK_REACH_X - 2 && sx < view_w + TANK_REACH_X + 2) {
        draw_tank_at(renderer, tank, sx, to_pixel(tank->pos.y + TANK_HEIGHT), time);
    }
    for (int i = 0; i < MAX_TANK_SHELLS; i++) {
        const TankShell *shell = &tank->shells[i];
        const int x = origin_x + to_pixel(shell->pos.x);
        if (!shell->active || x < -30 || x > view_w + 30) {
            continue;
        }
        if (shell->bursting) {
            draw_burst(renderer, shell, x, to_pixel(shell->pos.y + TANK_SHELL_SIZE / 2.0f));
        } else {
            draw_shell(renderer, shell, x, to_pixel(shell->pos.y), time);
        }
    }
}
