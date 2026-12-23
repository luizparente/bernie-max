/*
 * draw_geyser_toads.[ch] - The Hot Springs' Geyser Toads (see draw_geyser_toads.h).
 */
#include "render/draw_geyser_toads.h"

#include <math.h>
#include <string.h>
#include <stdlib.h>

#include "core/mathutil.h"
#include "npc/freeze.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/frost.h"
#include "render/geyser_toad_art.h"
#include "render/hot_puff.h"
#include "render/paint.h"
#include "render/shape_canvas.h"
#include "render/tumble.h"

#define OUTLINE     0x0e1a1a
#define RIM         40
#define MID_UP      28          /* the box's middle is this far above the waterline */
#define DROP        1           /* its underside sits in the floor row, the water's skin */

/* The water's tones, lip of a wave to depth. */
#define FOAM        0xfffbe8
#define JADE_LIT    0xc4f4dc
#define JADE        0x6cd0b4
#define JADE_DEEP   0x2e8c88

static int frame_of(const GeyserToad *toad)
{
    switch (toad->state) {
    case TOAD_INFLATING:
        return TOAD_INFLATE0 + (int)clampf(toad->timer / TOAD_INFLATE_TIME * 4.0f, 0.0f, 3.0f);
    case TOAD_SPITTING:
        return TOAD_SPIT0 + (int)clampf(toad->timer / 0.11f, 0.0f, 3.0f);
    case TOAD_HOPPING:
        return TOAD_HOP0 + (int)clampf(toad->timer / TOAD_HOP_TIME * 5.0f, 0.0f, 4.0f);
    case TOAD_STRUCK:
        return toad->timer < 0.15f ? TOAD_HURT0 : TOAD_HURT1;
    case TOAD_FLUNG:
        return TOAD_HURT0;
    case TOAD_SITTING:
    default: {
        static const int k_breath[] = { TOAD_IDLE0, TOAD_IDLE1, TOAD_IDLE2, TOAD_IDLE1, TOAD_IDLE0, TOAD_IDLE1, TOAD_IDLE2, TOAD_IDLE3 };
        return k_breath[(int)(toad->timer * 4.0f) % 8];
    }
    }
}

void draw_geyser_toad_at(SDL_Renderer *renderer, const GeyserToad *toad, int sx, int sy)
{
    const float frozen = freeze_amount(toad->frozen);
    const SDL_Rect box = { sx - TOAD_RADIUS, sy - MID_UP - TOAD_RADIUS, 2 * TOAD_RADIUS + 1, 2 * TOAD_RADIUS + 1 };
    if (frozen > 0.0f) {
        frost_begin(box.x, box.y, frozen, toad->walk_distance);
    }
    shape_begin(TOAD_RADIUS);
    hot_frame_stamp(&k_geyser_toad_frames[toad->facing < 0 ? 1 : 0][frame_of(toad)], k_geyser_toad_keys, MID_UP, 0, DROP);
    shape_end(renderer, sx, sy - MID_UP - 1, OUTLINE, RIM);      /* (the ink's last row is the waterline) */
    if (frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, frozen, (uint32_t)toad->variant, toad->walk_distance);
    }
}

void draw_geyser_toads(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_TOADS; i++) {
        const GeyserToad *toad = &game->hotsprings.toads.items[i];
        if (!toad->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(toad->body.pos.x + toad->body.size.x / 2.0f);
        if (sx < -TOAD_RADIUS - 2 || sx > view_w + TOAD_RADIUS + 2) {
            continue;
        }
        int lean = 0;
        if (toad->state == TOAD_FLUNG) {
            tumble_begin(sx, to_pixel(toad->body.pos.y + toad->body.size.y / 2.0f), tumble_quarters(toad->timer, toad->body.vel.x));
        } else {                                                        /* the painting, not its box's middle, is centred in the pool: none of it is over the rock */
            const HotFrame *frame = &k_geyser_toad_frames[toad->facing < 0 ? 1 : 0][frame_of(toad)];
            lean = (int)floorf((float)-(2 * frame->x0 + frame->art.width) / 2.0f);
        }
        draw_geyser_toad_at(renderer, toad, sx + lean, to_pixel(toad->body.pos.y + toad->body.size.y));
        tumble_end();
    }
}

/* Foam along the body's waterline and two rings spreading out from it, on the row the water's skin is. */
static void rings(SDL_Renderer *renderer, int sx, int sy, float time)
{
    for (int x = -30; x <= 29; x++) {                          /* (all of it on the water: nothing over the pool's rock) */
        const unsigned h = hash2(x + 40, (int)(time * 6.0f), 0x70adu) % 5u;
        if (h < 3) {
            fill_square(renderer, h == 0 ? FOAM : JADE_LIT, sx + x, sy - (h == 0 ? 1 : 0), 1);
        }
    }
    for (int ring = 0; ring < 2; ring++) {
        const float t = fmodf(time * 0.6f + (float)ring * 0.5f, 1.0f);
        const int out = 22 + (int)(t * 6.0f);
        const int len = 6 - (int)(t * 4.0f);
        fill_row(renderer, sx - out - len, sy + 1 + ring, len, t < 0.5f ? JADE_LIT : JADE);
        fill_row(renderer, sx + out - 4, sy + 1 + ring, len, t < 0.5f ? JADE_LIT : JADE);
    }
}

/* A flat round of one colour (radius 0: a single pixel). */
static void disc(SDL_Renderer *renderer, int x, int y, int r, uint32_t rgb)
{
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r * r + r / 2) {
                fill_square(renderer, rgb, x + dx, y + dy, 1);
            }
        }
    }
}

/* One blob of scalding water, a fat drop with a hot white head. */
static void drop(SDL_Renderer *renderer, int x, int y, int r)
{
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            const int d2 = dx * dx + dy * dy;
            if (d2 > r * r + r / 2) {
                continue;
            }
            const int light = dx - dy;
            const uint32_t rgb = d2 > (r - 1) * (r - 1) ? JADE_DEEP : (light > r / 2 ? FOAM : (light > -r / 2 ? JADE_LIT : JADE));
            fill_square(renderer, rgb, x + dx, y + dy, 1);
        }
    }
}

/* Where droplet `k` of a splash is at `t`: thrown out and up from the middle, falling back. */
static void droplet_at(int k, float t, int *dx, int *dy)
{
    const float side = (float)(k - 4) / 4.0f;
    const float up = 36.0f - fabsf(side) * 14.0f + (float)(k % 3) * 5.0f;
    *dx = (int)lroundf(side * (8.0f + t * 34.0f));
    *dy = -4 - (int)lroundf(up * 4.0f * t * (1.0f - t * 0.8f));
}

#define SPLASH_WIDE 92
#define SPLASH_HIGH 18

/* The splash: round crests of water that heap up in the middle and roll outward as they sink, and drops flying off them in arcs, under a burst of peach steam. */
static void splash(SDL_Renderer *renderer, int x, int y, float age)
{
    const float t = clampf(age / TOAD_SPLASH_TIME, 0.0f, 1.0f);
    const float rise = clampf(1.0f - (t - 0.3f) * (t - 0.3f) * 2.0f, 0.0f, 1.0f);     /* up fast, down slower */
    const float roll = sqrtf(t);
    const struct { float at, half, tall; } crests[5] = {
        { 0.0f, 9.0f, 13.0f * (1.0f - t) }, { -(7.0f + roll * 13.0f), 8.0f, 11.0f * rise }, { 7.0f + roll * 13.0f, 8.0f, 11.0f * rise },
        { -(15.0f + roll * 17.0f), 5.0f, 6.0f * rise }, { 15.0f + roll * 17.0f, 5.0f, 6.0f * rise },
    };
    hot_puff(renderer, x, y - 10 - (int)(t * 14.0f), 9.0f + t * 9.0f, 0.65f, 0.95f * (1.0f - t * 0.8f), &k_hot_scald, 17u);
    uint8_t water[SPLASH_HIGH][SPLASH_WIDE];                             /* the crests' shape first, so that they share one outline */
    memset(water, 0, sizeof water);
    for (int i = 0; i < 5; i++) {
        const int tall = (int)lroundf(crests[i].tall);
        const float out = crests[i].at > 0.0f ? 1.0f : (crests[i].at < 0.0f ? -1.0f : 0.0f);
        for (int k = 0; k < tall && k < SPLASH_HIGH; k++) {
            const float v = (float)k / (float)tall;
            const float half = crests[i].half * sqrtf(1.0f - v * v) * (1.0f - 0.25f * v);   /* narrowing to a round lip... */
            const float mid = crests[i].at + out * v * v * crests[i].half * 0.7f;            /* ...that curls outward */
            for (int dx = (int)lroundf(mid - half); dx <= (int)lroundf(mid + half); dx++) {
                if (dx >= -SPLASH_WIDE / 2 && dx < SPLASH_WIDE / 2) {
                    water[k][dx + SPLASH_WIDE / 2] = (uint8_t)((float)dx > mid ? 2 : 1);         /* 2: the lit side, the light is from the upper right */
                }
            }
        }
    }
    for (int i = 0; i < SPLASH_WIDE; i++) {
        const int dx = i - SPLASH_WIDE / 2;
        for (int k = 0; k < SPLASH_HIGH; k++) {
            if (water[k][i] == 0) {
                continue;
            }
            const bool top = k + 1 >= SPLASH_HIGH || water[k + 1][i] == 0;
            const bool lip = top || k + 2 >= SPLASH_HIGH || water[k + 2][i] == 0;
            const bool under = k + 5 >= SPLASH_HIGH || water[k + 4][i] == 0;          /* just below the lip the water thins and lets the light through */
            const uint32_t rgb = lip && water[k][i] == 2 ? FOAM : (lip ? JADE_LIT : (k < 3 ? JADE_DEEP : (under && water[k][i] == 2 ? JADE_LIT : JADE)));
            fill_square(renderer, rgb, x + dx, y - k, 1);
            if (top) {
                fill_square(renderer, JADE_DEEP, x + dx, y - k - 1, 1);
            }
        }
        if (water[0][i] != 0) {
            fill_square(renderer, (hash2(i, 3, 0x5b1au) & 3u) == 0 ? FOAM : JADE_LIT, x + dx, y + 1, 1);
        }
    }
    for (int i = 0; i < 5; i++) {                                        /* a round bead of water on each lip */
        const int tall = (int)lroundf(crests[i].tall);
        const float out = crests[i].at > 0.0f ? 1.0f : (crests[i].at < 0.0f ? -1.0f : 0.0f);
        if (tall > 4) {
            drop(renderer, x + (int)lroundf(crests[i].at + out * crests[i].half * 0.75f), y - tall + 1, i == 0 || t < 0.5f ? 2 : 1);
        }
    }
    for (int k = 0; k < 9; k++) {
        int dx = 0, dy = 0;
        for (int back = 3; back >= 1 && t > 0.05f * (float)back; back--) {   /* each drop drags a short tail along its own arc */
            droplet_at(k, t - 0.035f * (float)back, &dx, &dy);
            fill_square(renderer, back == 1 ? JADE_LIT : JADE, x + dx, y + dy, 1);
        }
        droplet_at(k, t, &dx, &dy);
        drop(renderer, x + dx, y + dy, t < 0.7f && k % 2 == 0 ? 2 : 1);
    }
}

void draw_geyser_toad_water(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    const GeyserToadField *field = &game->hotsprings.toads;
    for (int i = 0; i < MAX_TOADS; i++) {
        const GeyserToad *toad = &field->items[i];
        if (!toad->active || toad->state == TOAD_HOPPING || toad->state == TOAD_FLUNG) {
            continue;
        }
        const int sx = origin_x + to_pixel(toad->body.pos.x + toad->body.size.x / 2.0f);
        if (sx >= -60 && sx <= view_w + 60) {
            rings(renderer, sx, to_pixel(toad->body.pos.y + toad->body.size.y), time);
        }
    }
    for (int i = 0; i < MAX_TOAD_GLOBS; i++) {
        const ToadGlob *glob = &field->globs[i];
        if (!glob->active) {
            continue;
        }
        for (int pass = 0; pass < 3; pass++) {                           /* where it has been: one rope of water (rim, body, bright core), breaking into beads */
            for (int k = 40; k >= 1; k--) {
                if (k > 26 && k % 5 > 1) {
                    continue;
                }
                const float ago = (float)k * 0.008f;
                const float x = glob->pos.x - glob->vel.x * ago;
                const float y = glob->pos.y - glob->vel.y * ago + 0.5f * TOAD_GLOB_GRAVITY * ago * ago;
                const int wave = (int)lroundf(sinf((float)k * 0.55f) * (float)k / 26.0f);
                const int r = k < 10 ? 4 : (k < 20 ? 3 : (k < 30 ? 2 : 1));
                const int px = origin_x + to_pixel(x), py = to_pixel(y) + wave;
                if (pass == 0) {
                    disc(renderer, px, py, r, JADE_DEEP);
                } else if (pass == 1) {
                    disc(renderer, px, py, r - 1, JADE);
                } else if (r > 1 && (k / 3) % 4 != 3) {
                    disc(renderer, px + 1, py - 1, r - 3 > 0 ? r - 3 : 0, (k & 7) < 2 ? FOAM : JADE_LIT);
                }
            }
        }
        const int x = origin_x + to_pixel(glob->pos.x), y = to_pixel(glob->pos.y);
        drop(renderer, x, y, 5);
        hot_puff(renderer, x - (glob->vel.x > 0.0f ? 7 : -7), y - 6, 5.0f, 0.8f, 0.6f, &k_hot_scald, (uint32_t)i);
    }
    for (int i = 0; i < MAX_TOAD_GLOBS; i++) {
        const ToadSplash *s = &field->splashes[i];
        if (s->active) {
            splash(renderer, origin_x + to_pixel(s->at.x), to_pixel(s->at.y), s->age);
        }
    }
}
