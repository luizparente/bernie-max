/*
 * draw_belts.[ch] - The Elf Workshop's conveyor belts (see draw_belts.h).
 */
#include "render/draw_belts.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define OUTLINE   0x1e1008
#define TREAD     0x2c2a34
#define TREAD_LIT 0x58546a
#define CHEVRON   0xe8a830
#define CHEVRON_STOP 0xe83a30
#define IRON_DEEP 0x1a1822
#define IRON_DARK 0x2a2634
#define IRON      0x42394e
#define IRON_LIT  0x645874
#define IRON_HI   0x8e82a0
#define BRASS     0xd9a22e
#define BRASS_LIT 0xf6d062
#define BRASS_DARK 0x8a5a14
#define CHEVRON_PERIOD 8

float belt_tread_offset(const Belt *belt, float time)
{
    if (!belt->switching) {
        return (float)belt->dir * belt->speed * time;
    }
    const float run = BELT_SWITCH_PERIOD - BELT_SWITCH_WARN;                    /* seconds a stretch of the belt really runs */
    const float before = belt->flips % 2 == 1 ? run : 0.0f;                     /* the stretches already run cancel in pairs */
    return (float)belt->dir * belt->speed * (before + (float)belt_direction(belt) * (float)belt->dir * fminf(belt->timer, run));
}

/* The cog at the end of a belt: a brass wheel with six spokes that turns with the tread. */
static void paint_cog(SDL_Renderer *renderer, int cx, int cy, float turn)
{
    for (int dy = -7; dy <= 7; dy++) {
        for (int dx = -7; dx <= 7; dx++) {
            const float r = hypotf((float)dx, (float)dy);
            if (r > 7.4f) {
                continue;
            }
            const float a = atan2f((float)dy, (float)dx) - turn;
            const float tooth = fmodf(fmodf(a * 8.0f / 6.2831853f, 1.0f) + 1.0f, 1.0f);
            if (r > 6.2f && tooth > 0.5f) {
                continue;
            }
            uint32_t rgb = r > 5.2f ? (dx - dy > 0 ? BRASS_LIT : BRASS) : (r < 1.6f ? BRASS_LIT : IRON);
            if (r < 5.2f && r > 1.6f && fabsf(sinf(a * 3.0f)) > 0.78f) {
                rgb = BRASS_DARK;                                               /* the spokes */
            }
            if (r > 6.6f) {
                rgb = OUTLINE;
            }
            fill_square(renderer, rgb, cx + dx, cy + dy, 1);
        }
    }
}

static void paint_tile(SDL_Renderer *renderer, int x, int y, int offset, int dir, bool stopped, float time)
{
    for (int px = 0; px < TILE_SIZE; px++) {                    /* the tread: four rows, chevrons running along it */
        for (int r = 0; r < 4; r++) {
            const int lean = dir > 0 ? (r < 2 ? r : 3 - r) : (r < 2 ? 1 - r : r - 2);
            const bool mark = ((px + x - offset - lean * 2) % CHEVRON_PERIOD + CHEVRON_PERIOD) % CHEVRON_PERIOD < 2;      /* (it runs the way the belt carries him, apex first) */
            uint32_t rgb = r == 0 ? TREAD_LIT : TREAD;
            if (mark) {
                rgb = stopped ? (((int)(time * 8.0f) & 1) ? CHEVRON_STOP : 0x8a2420) : CHEVRON;
            }
            fill_square(renderer, rgb, x + px, y + r, 1);
        }
        fill_square(renderer, OUTLINE, x + px, y + 4, 1);       /* under the tread */
    }
    for (int py = 5; py < TILE_SIZE; py++) {                    /* the housing */
        const uint32_t rgb = py < 7 ? IRON_LIT : (py < 12 ? IRON : (py < 15 ? IRON_DARK : IRON_DEEP));
        fill_row(renderer, x, y + py, TILE_SIZE, rgb);
    }
    fill_row(renderer, x, y + 5, TILE_SIZE, IRON_HI);
    fill_square(renderer, IRON_HI, x + 4, y + 9, 1);            /* rivets */
    fill_square(renderer, IRON_HI, x + 11, y + 9, 1);
    fill_square(renderer, IRON_DEEP, x + 5, y + 10, 1);
    fill_square(renderer, IRON_DEEP, x + 12, y + 10, 1);
}

void draw_belts(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    const BeltField *belts = &game->workshop.belts;
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE) - 1;
    int last = (int)floorf((float)(view_w - origin_x) / (float)TILE_SIZE) + 1;
    first = first < 0 ? 0 : first;
    last = last >= game->map.cols ? game->map.cols - 1 : last;
    for (int col = first; col <= last; col++) {
        const int index = belts_at(belts, col);
        if (index < 0) {
            continue;
        }
        const Belt *belt = &belts->items[index];
        const float tread = belt_tread_offset(belt, time);
        const int offset = (int)floorf(tread);
        for (int row = 0; row < game->map.rows; row++) {
            if (tilemap_get(&game->map, col, row) != TILE_BELT) {
                continue;
            }
            const int x = origin_x + col * TILE_SIZE;
            const int y = row * TILE_SIZE;
            paint_tile(renderer, x, y, offset, belt_direction(belt), belt_stopped(belt), time);
            if (col == belt->first_col) {
                paint_cog(renderer, x + 5, y + 9, tread / 7.0f);
            }
            if (col == belt->last_col) {
                paint_cog(renderer, x + TILE_SIZE - 6, y + 9, tread / 7.0f);
            }
        }
    }
}
