/*
 * sprite_coin.[ch] - The spinning coin.
 */
#include "render/sprite_coin.h"

#include "render/paint.h"

/*
 * ---- The gold coin --------------------------------------------------------
 * A real little cylinder, turned about its upright axis in COIN_SPIN_FRAMES
 * steps, so it reads as solid: the face with a bevel (lit from the top left)
 * and an embossed slot, which narrows as it turns; its thickness showing as a
 * milled rim (alternate light and dark rows, like the edge of a real coin);
 * and, from its back, the same face. A diagonal glint sweeps the face near
 * front-on. Everything is whole pixels, outlined in dark bronze.
 */
#define COIN_OUTLINE   0x5a3300u

#define COIN_FACE      0xf7c21fu

#define COIN_FACE_LIT  0xffe27au

#define COIN_FACE_HI   0xfff4b0u

#define COIN_BEVEL_LIT 0xffe27au

#define COIN_BEVEL_DIM 0xc4830au

#define COIN_SLOT      0xb9780au

#define COIN_SLOT_LIP  0xffe98au

#define COIN_RIM_LIGHT 0xe8ad14u

#define COIN_RIM_DARK  0xa8700au

#define COIN_GLINT     0xfffbe0u

static void paint_coin(SDL_Surface *s, int tx, int ty, int frame)
{
    enum { N = COIN_SPRITE_SIZE };
    const float angle = (float)frame * 6.2831853f / (float)COIN_SPIN_FRAMES;
    const float c = cosf(angle);
    const float sn = sinf(angle);
    const float side = c >= 0.0f ? 1.0f : -1.0f;
    const float radius = (float)N / 2.0f;
    const float half_thick = 1.25f;
    const float visible_x = radius + side * sn * half_thick;   /* the cap we see */
    const float hidden_x = radius - side * sn * half_thick;
    const float lo_x = fminf(visible_x, hidden_x);
    const float hi_x = fmaxf(visible_x, hidden_x);
    const float squash = fabsf(c);

    bool inside[N][N];
    bool on_face[N][N];
    for (int y = 0; y < N; y++) {
        const float dy = (float)y + 0.5f - radius;
        const float row = sqrtf(fmaxf(radius * radius - dy * dy, 0.0f)) * squash;
        for (int x = 0; x < N; x++) {
            const float px = (float)x + 0.5f;
            inside[y][x] = px >= lo_x - row && px <= hi_x + row;
            on_face[y][x] = fabsf(px - visible_x) <= row;
        }
    }

    /* The sweep of the glint, in the frames nearest face-on (front or back). */
    static const int k_glint_frames[6] = { 14, 15, 0, 6, 7, 8 };
    float glint = 99.0f;
    for (int i = 0; i < 6; i++) {
        if (frame == k_glint_frames[i]) {
            glint = (float)((i % 3) - 1) * 3.2f - 0.5f;
        }
    }

    for (int y = 0; y < N; y++) {
        const float dy = (float)y + 0.5f - radius;
        for (int x = 0; x < N; x++) {
            if (!inside[y][x]) {
                continue;
            }
            const bool edge = x == 0 || y == 0 || x == N - 1 || y == N - 1 ||
                              !inside[y][x - 1] || !inside[y][x + 1] ||
                              !inside[y - 1][x] || !inside[y + 1][x];
            uint32_t rgb;
            if (edge) {
                rgb = COIN_OUTLINE;
            } else if (!on_face[y][x]) {
                /* The milled rim: light and dark in turn, brighter up top. */
                rgb = ((y + (dy < 0.0f ? 0 : 1)) & 1) == 0 ? COIN_RIM_LIGHT
                                                           : COIN_RIM_DARK;
            } else {
                const float dx = (float)x + 0.5f - visible_x;
                const float u = squash > 0.2f ? dx / (radius * squash) : 0.0f;
                const float v = dy / radius;
                const float rr = u * u + v * v;
                const bool lit = (dx + dy) < 0.0f;            /* lit from the top left */
                if (rr > 0.5f) {
                    rgb = lit ? COIN_BEVEL_LIT : COIN_BEVEL_DIM;
                } else {
                    rgb = lit && (dx + dy) < -2.2f ? COIN_FACE_LIT : COIN_FACE;
                }
                /* The embossed slot: a dark groove with a bright lip below it. */
                const bool slot = fabsf(dx) <= 0.9f && fabsf(dy) <= 2.6f;
                const bool lip = fabsf(dx - 1.0f) <= 0.9f && fabsf(dy - 1.0f) <= 2.6f;
                if (squash > 0.45f) {
                    if (slot) {
                        rgb = COIN_SLOT;
                    } else if (lip && rr < 0.5f) {
                        rgb = COIN_SLOT_LIP;
                    }
                }
                if (glint < 90.0f && rr < 0.62f && fabsf((dx - dy) - glint) < 0.75f) {
                    rgb = COIN_GLINT;
                }
            }
            paint_put(s, tx + x, ty + y, rgb, 255);
        }
    }
}

SpriteId sprite_coin(float turn)
{
    int step = (int)floorf(turn * (float)COIN_SPIN_FRAMES);
    step = ((step % COIN_SPIN_FRAMES) + COIN_SPIN_FRAMES) % COIN_SPIN_FRAMES;
    return (SpriteId)(SPRITE_COIN_0 + step);
}

void coin_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < COIN_SPIN_FRAMES; i++) {
        sprite_define(defs, SPRITE_COIN_0 + i, COIN_SPRITE_SIZE, COIN_SPRITE_SIZE,
                      paint_coin, i);
    }
}
