/*
 * draw_rollers.[ch] - The Elf Workshop's toy chutes and rolling toys (see draw_rollers.h).
 */
#include "render/draw_rollers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/shape_tone.h"

#define OUTLINE    0x1e1008
#define BRASS_DARK 0x8a5a14
#define BRASS      0xd9a22e
#define BRASS_LIT  0xf6d062
#define IRON       0x42394e
#define WOOD       0x9c6a3c
#define WOOD_DARK  0x573520
#define WOOD_LIT   0xc58f52

static void paint_chute(SDL_Renderer *renderer, int cx, int mouth_y, bool dropping)
{
    for (int py = 0; py < mouth_y - 4; py++) {                          /* the pipe from the roof, with a flange every 24 px */
        fill_square(renderer, OUTLINE, cx - 4, py, 1);
        fill_square(renderer, BRASS_DARK, cx - 3, py, 1);
        fill_square(renderer, BRASS, cx - 2, py, 3);
        fill_square(renderer, BRASS_LIT, cx + 1, py, 2);
        fill_square(renderer, OUTLINE, cx + 3, py, 1);
        if (py % 24 == 20) {
            fill_row(renderer, cx - 5, py, 10, OUTLINE);
            fill_row(renderer, cx - 4, py + 1, 8, BRASS_LIT);
            fill_row(renderer, cx - 5, py + 2, 10, OUTLINE);
        }
    }
    for (int k = 0; k < 4; k++) {                                       /* the funnel mouth flares */
        fill_row(renderer, cx - 5 - k, mouth_y - 4 + k, 10 + 2 * k, OUTLINE);
        fill_row(renderer, cx - 4 - k, mouth_y - 4 + k, 8 + 2 * k, k < 1 ? BRASS_LIT : (k < 3 ? BRASS : BRASS_DARK));
    }
    fill_row(renderer, cx - 8, mouth_y, 16, OUTLINE);
    if (dropping) {
        fill_row(renderer, cx - 3, mouth_y - 1, 6, 0x2a1418);           /* the dark mouth, as a toy comes out */
    }
}

/* A toy of `size` px across, painted round by round: marble (glossy blue), beach ball (stripes that turn with it), wheel (wood and spokes). */
static void paint_toy(SDL_Renderer *renderer, int cx, int cy, int kind, int size, float spin)
{
    const float radius = (float)size / 2.0f;
    for (int dy = -size / 2 - 1; dy <= size / 2 + 1; dy++) {
        for (int dx = -size / 2 - 1; dx <= size / 2 + 1; dx++) {
            const float r = hypotf((float)dx + 0.5f, (float)dy + 0.5f);
            if (r > radius + 0.4f) {
                continue;
            }
            const float a = atan2f((float)dy + 0.5f, (float)dx + 0.5f) - spin;
            uint32_t rgb;
            if (r > radius - 0.7f) {
                rgb = OUTLINE;
            } else if (kind == 0) {
                const float u = clampf(((float)dy + 0.5f) / radius * 0.8f - ((float)dx + 0.5f) / radius * 0.4f, -1.0f, 1.0f);
                rgb = tone(0x3a78e0, u);
                if (dx >= 0 && dy <= -1 && r < radius * 0.55f && r > radius * 0.25f) {
                    rgb = 0xffffff;                                     /* a glint */
                }
            } else if (kind == 1) {
                const int band = (int)floorf(a / 1.0472f + 60.0f) % 3;
                rgb = band == 0 ? 0xe8303c : (band == 1 ? 0xfff6ec : 0x2c5cc0);
                if (dx > 0 && dy < 0 && r < radius * 0.6f) {
                    rgb = rgb_lift(rgb);
                }
            } else {
                rgb = r > radius - 2.0f ? WOOD_LIT : WOOD;
                if (r < 1.4f) {
                    rgb = BRASS_LIT;
                } else if (r < radius - 2.0f) {
                    rgb = fabsf(sinf(a * 3.0f)) < 0.3f ? WOOD_DARK : 0;
                    if (rgb == 0) {
                        continue;
                    }
                }
            }
            fill_square(renderer, rgb, cx + dx, cy + dy, 1);
        }
    }
}

void draw_rollers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    (void)time;
    const RollerField *rollers = &game->workshop.rollers;
    for (int i = 0; i < MAX_CHUTES; i++) {
        const Chute *chute = &rollers->chutes[i];
        if (!chute->active) {
            continue;
        }
        const int cx = origin_x + to_pixel(chute->mouth.x);
        if (cx < -12 || cx > view_w + 12) {
            continue;
        }
        paint_chute(renderer, cx, to_pixel(chute->mouth.y), (chute->events & CHUTE_EVENT_DROP) != 0 || chute->timer < 0.15f);
    }
    for (int i = 0; i < MAX_ROLLERS; i++) {
        const Roller *roller = &rollers->items[i];
        if (!roller->active) {
            continue;
        }
        const int cx = origin_x + to_pixel(roller->body.pos.x + roller->body.size.x / 2.0f);
        const int cy = to_pixel(roller->body.pos.y + roller->body.size.y / 2.0f);
        if (cx < -12 || cx > view_w + 12) {
            continue;
        }
        if (roller->popped > 0.0f) {                                    /* popped: a ring of confetti flying out */
            static const uint32_t k_confetti[4] = { 0xe8303c, 0xf0c030, 0x2ee0c8, 0xfff6ec };
            for (int k = 0; k < 8; k++) {
                const float a = (float)k * 0.7854f;
                const float d = 2.0f + roller->popped * 40.0f;
                fill_square(renderer, k_confetti[k % 4], cx + (int)(cosf(a) * d), cy + (int)(sinf(a) * d), 1);
            }
            continue;
        }
        paint_toy(renderer, cx, cy, roller->kind, (int)roller->body.size.x, roller->spin);
    }
}
