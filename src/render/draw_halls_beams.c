/*
 * draw_halls_beams.[ch] - The fixed prism beams (see draw_halls_beams.h). Each comes out of a lamp of silver and gold hung on a chain, its cut lens below: a steady one gives a soft column of
 * dithered light that only shines; a pulsing one is dark, then warns (a flickering thread, the lens and the floor flashing), then stands as a solid shaft that shoves him.
 */
#include "render/draw_halls_beams.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "world/game_halls_beams.h"

#define INK        0x1c1640
#define GLINT      0xffffff
#define ROSE       0xff86c4
#define ROSE_PALE  0xffc8e4
#define ICE_BLUE   0x7ac8ff
#define ICE_PALE   0xd8f0ff
#define LILAC      0xb8a0f0
#define SILVER_HI  0xf4f8ff
#define SILVER     0xb4bce4
#define SILVER_LO  0x6870a8
#define GOLD_HI    0xfff0a0
#define GOLD       0xe6ae32
#define GOLD_DEEP  0x94601a
#define LENS_OFF   0x343c7c
#define FIXTURE_H  12           /* the lamp, above its lens */

/* One pixel of dithered light: `level` of 16 (the pattern holds to the world, not the screen, so it does not crawl as the view scrolls). */
static void mote(SDL_Renderer *renderer, uint32_t colour, int x, int y, int origin_x, int level)
{
    if (bayer4(x - origin_x, y) < level) {
        fill_square(renderer, colour, x, y, 1);
    }
}

/* A small four-pointed star. */
static void star(SDL_Renderer *renderer, int x, int y, int arm, uint32_t colour)
{
    fill_row(renderer, x - arm, y, 2 * arm + 1, colour);
    for (int dy = -arm; dy <= arm; dy++) {
        fill_square(renderer, colour, x, y + dy, 1);
    }
    fill_row(renderer, x - 1, y - 1, 3, colour);
    fill_row(renderer, x - 1, y + 1, 3, colour);
    fill_square(renderer, GLINT, x, y, 1);
}

/* Where a beam falls: a flat pool of light on the floor. */
static void pool(SDL_Renderer *renderer, int x, int y, int half, int origin_x, uint32_t colour, int level)
{
    for (int dy = -3; dy < 0; dy++) {
        const int wide = half * (dy + 4) / 3;
        for (int dx = -wide; dx <= wide; dx++) {
            mote(renderer, colour, x + dx, y + dy, origin_x, level);
        }
    }
}

/* The shaft, row by row from the lens down (a beam is never far from upright), so that it has its full width whatever its slant. */
static void shaft(SDL_Renderer *renderer, int x, int y, float angle, int drop, HallsBeamState state, bool pulsing, int origin_x, float time)
{
    const float lean = cosf(angle) / sinf(angle);
    for (int dy = 2; dy < drop; dy++) {
        const int cx = x + (int)lroundf((float)dy * lean), py = y + dy;
        const bool flow = ((dy - (int)(time * (pulsing ? 90.0f : 16.0f))) % 16 + 16) % 16 < 4;
        if (!pulsing) {                                                     /* light, and no more: a soft column */
            const int half = 4;
            for (int dx = -half - 1; dx <= half + 1; dx++) {
                const int off = dx < 0 ? -dx : dx;
                const uint32_t colour = off <= 1 ? (flow ? GLINT : ICE_PALE) : (off <= half - 1 ? (dx < 0 ? LILAC : ICE_PALE) : (dx < 0 ? ROSE : ICE_BLUE));
                mote(renderer, colour, cx + dx, py, origin_x, off <= 1 ? 9 : (off <= half - 1 ? 5 : 3));
            }
        } else if (state == HALLS_BEAM_LIT) {                               /* solid: it shoves */
            fill_row(renderer, cx - 1, py, 3, GLINT);
            fill_row(renderer, cx - 3, py, 2, flow ? ROSE_PALE : ROSE);
            fill_row(renderer, cx + 2, py, 2, flow ? ICE_PALE : ICE_BLUE);
            for (int out = 4; out <= 6; out++) {
                mote(renderer, ROSE, cx - out, py, origin_x, 14 - out * 2);
                mote(renderer, ICE_BLUE, cx + out, py, origin_x, 14 - out * 2);
            }
        } else if (state == HALLS_BEAM_WARNING) {                           /* a flickering thread of rose where the shaft will stand */
            if ((dy + (int)(time * 40.0f)) % 8 < 5) {                       /* broken into dashes: it is not yet a beam */
                fill_row(renderer, cx - 1, py, 3, ROSE);
                fill_square(renderer, ROSE_PALE, cx, py, 1);
            }
            for (int out = 2; out <= 4; out++) {
                mote(renderer, ROSE, cx - out, py, origin_x, 7 - out);
                mote(renderer, ROSE, cx + out, py, origin_x, 7 - out);
            }
        }
    }
}

/* The lamp: its chain up to whatever is over it, a gold cap, a bell of silver, a gold rim and the cut lens, lit in `lens` (with a paler top, `shine`). */
static void fixture(SDL_Renderer *renderer, const TileMap *map, int x, int world_x, int y, uint32_t lens, uint32_t shine)
{
    int row = (y - FIXTURE_H - 1) / TILE_SIZE;
    while (row >= 0 && tilemap_get(map, world_x / TILE_SIZE, row) == TILE_EMPTY) {
        row--;
    }
    const int top = y - FIXTURE_H;
    for (int py = (row + 1) * TILE_SIZE; py < top; py++) {                  /* links: seen face on, then edge on */
        if (py % 4 < 2) {
            fill_square(renderer, INK, x - 2, py, 1);
            fill_square(renderer, SILVER_LO, x - 1, py, 1);
            fill_square(renderer, SILVER_HI, x + 1, py, 1);
            fill_square(renderer, INK, x + 2, py, 1);
        } else {
            fill_square(renderer, SILVER, x, py, 1);
        }
    }
    fill_row(renderer, x - 3, top, 7, INK);
    fill_row(renderer, x - 3, top + 1, 7, GOLD);
    fill_square(renderer, GOLD_HI, x + 2, top + 1, 1);
    static const int k_half[6] = { 3, 4, 4, 5, 6, 6 };
    for (int r = 0; r < 6; r++) {
        const int half = k_half[r], py = top + 2 + r;
        fill_row(renderer, x - half - 1, py, 2 * half + 3, INK);
        fill_row(renderer, x - half, py, 2 * half + 1, SILVER);
        fill_row(renderer, x - half, py, 2, SILVER_LO);
        fill_row(renderer, x + half - 2, py, 2, SILVER_HI);
    }
    fill_row(renderer, x - 8, y - 4, 17, INK);
    fill_row(renderer, x - 7, y - 3, 15, GOLD);
    fill_row(renderer, x + 2, y - 3, 5, GOLD_HI);
    fill_row(renderer, x - 7, y - 2, 15, GOLD_DEEP);
    for (int r = 0; r < 4; r++) {
        const int half = 4 - r, py = y - 1 + r;
        fill_row(renderer, x - half - 1, py, 2 * half + 3, INK);
        fill_row(renderer, x - half, py, 2 * half + 1, r == 0 ? shine : lens);
    }
    fill_row(renderer, x - 1, y + 3, 3, INK);
    fill_square(renderer, shine, x + 2, y, 1);
}

void draw_halls_beams(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    const Halls *halls = &game->halls;
    for (int i = 0; i < halls->beam_count; i++) {
        const HallsBeam *beam = &halls->beams[i];
        const int x = origin_x + to_pixel(beam->x), y = to_pixel(beam->y);
        if (x < -beam->length || x > view_w + beam->length) {
            continue;
        }
        const int drop = (int)lroundf(sinf(beam->angle) * (float)beam->length);
        const int end_x = x + (int)lroundf(cosf(beam->angle) * (float)beam->length), end_y = y + drop;
        const HallsBeamState state = game_halls_beam_state(beam, halls->clock);
        const bool flash = (int)(time * 14.0f) % 2 != 0;
        shaft(renderer, x, y, beam->angle, drop, state, beam->pulsing, origin_x, time);
        uint32_t lens = LILAC, shine = GLINT;                                   /* a steady lamp */
        if (!beam->pulsing) {
            pool(renderer, end_x, end_y, 9, origin_x, ICE_PALE, 7);
            lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x, y + 1, 110);
        } else if (state == HALLS_BEAM_LIT) {
            lens = ROSE;
            pool(renderer, end_x, end_y, 13, origin_x, ROSE_PALE, 12);
            lighting_glow(renderer, &sheet->lighting, GLOW_ICE, x, y + 1, 220);
            lighting_glow(renderer, &sheet->lighting, GLOW_ICE, end_x, end_y - 3, 220);
            star(renderer, end_x, end_y - 3, flash ? 6 : 4, ROSE_PALE);
        } else if (state == HALLS_BEAM_WARNING) {                               /* the sharp flash that comes before it */
            lens = flash ? GLINT : ROSE;
            pool(renderer, end_x, end_y, 7, origin_x, ROSE, 6);
            star(renderer, end_x, end_y - 3, flash ? 5 : 3, ROSE);
        } else {
            lens = LENS_OFF;                                                    /* off: a dark lamp, nothing under it */
            shine = SILVER_LO;
        }
        fixture(renderer, &game->map, x, (int)beam->x, y, lens, shine);
        if (beam->pulsing && state == HALLS_BEAM_WARNING && flash) {
            star(renderer, x, y, 6, ROSE_PALE);
        }
    }
}
