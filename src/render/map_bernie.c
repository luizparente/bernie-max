/*
 * map_bernie.[ch] - The little Bernie of the world map, hand-drawn.
 */
#include "render/map_bernie.h"

#include <stdio.h>
#include <string.h>

#include "render/paint.h"
#include "render/sprite_art.h"

/*
 * Glyphs are the game's palette (sprite_art.c): K outline, H/j/h hair, S/s skin, E eyes,
 * R/W scarf, N/n shirt, T/t trousers, B/b boots. The head is the big thing, as it is in
 * the real Bernie, only a third of the sprite is body and legs.
 */

/* Front: the head in the top six rows, scarf, shirt, trousers, boots. */
#define FRONT_HEAD \
    "...KKKKKK...", \
    "..KHjjHHHK..", \
    ".KHHHHHHHHK.", \
    ".KHSSSSSSHK.", \
    ".KSESSSSESK.", \
    "..KSSssSSK.."

BITMAP(k_front_idle,
       FRONT_HEAD,
       "..KRWRWRWK..",
       ".KNNNNNNNNK.",
       ".KSNNNNNNSK.",
       "..KTTLLTTK..",
       "..KBBKKBBK..");

BITMAP(k_front_step_a,
       FRONT_HEAD,
       "..KRWRWRWK..",
       ".KNNNNNNNNK.",
       ".KSNNNNNNSK.",
       "..KTTLLTTK..",
       "..KBBKTTK...");

BITMAP(k_front_step_b,
       FRONT_HEAD,
       "..KRWRWRWK..",
       ".KNNNNNNNNK.",
       ".KSNNNNNNSK.",
       "..KTTLLTTK..",
       "...KTTKBBK..");

BITMAP(k_cheer,
       "SS.KKKKKK.SS",
       "SKKHjjHHHKKS",
       "NKHHHHHHHHKN",
       "NKHSSSSSSHKN",
       "NKSESSSSESKN",
       ".NKSSppSSKN.",
       "..KRWRWRWK..",
       ".KNNNNNNNNK.",
       "..KNNNNNNK..",
       "..KTTLLTTK..",
       "..KBBKKBBK..",
       "............");

#define BACK_HEAD \
    "...KKKKKK...", \
    "..KHHjHHHK..", \
    ".KHHHHHHHHK.", \
    ".KHHHHHHHHK.", \
    ".KHhHHHHhHK.", \
    "..KHHhhHHK.."

BITMAP(k_back_idle,
       BACK_HEAD,
       "..KRWRWRWK..",
       ".KNNNNNNNNK.",
       ".KSNNRNNNSK.",
       "..KTTLLTTK..",
       "..KBBKKBBK..");

BITMAP(k_back_step_a,
       BACK_HEAD,
       "..KRWRWRWK..",
       ".KNNNNNNNNK.",
       ".KSNNRNNNSK.",
       "..KTTLLTTK..",
       "..KBBKTTK...");

BITMAP(k_back_step_b,
       BACK_HEAD,
       "..KRWRWRWK..",
       ".KNNNNNNNNK.",
       ".KSNNRNNNSK.",
       "..KTTLLTTK..",
       "...KTTKBBK..");

/* Side, facing right: hair behind, face and eye in front, the scarf's tail flying back. */
#define SIDE_HEAD \
    "....KKKKK...", \
    "...KHjjHHK..", \
    "..KHHHHHHHK.", \
    "..KHHSSSSSK.", \
    "..KHSSSESSK.", \
    "...KHSSSsK.."

BITMAP(k_side_idle,
       SIDE_HEAD,
       "..RRWRWRK...",
       "..KNNNNNNK..",
       "..KNNNNNSK..",
       "...KTTLTK...",
       "...KBBBBK...");

BITMAP(k_side_step_0,
       SIDE_HEAD,
       "..RRWRWRK...",
       "..KNNNNNNK..",
       "..KNNNNSNK..",
       "...KTTLTK...",
       "..KBBK.KBBK.");

BITMAP(k_side_step_1,
       SIDE_HEAD,
       "..RRWRWRK...",
       "..KNNNNNNK..",
       "..KNNNNNSK..",
       "...KTTLTK...",
       "...KBBBBK...");

BITMAP(k_side_step_2,
       SIDE_HEAD,
       "..RRWRWRK...",
       "..KNNNNNNK..",
       "..KSNNNNNK..",
       "...KTTLTK...",
       "..KBBK.KBBK.");

BITMAP(k_side_step_3,
       SIDE_HEAD,
       "..RRWRWRK...",
       "..KNNNNNNK..",
       "..KNNNNNSK..",
       "...KTTLTK...",
       "....KBBK....");

static const Bitmap *const k_frames[MINI_FRAMES] = {
    &k_front_idle, &k_front_step_a, &k_front_step_b,
    &k_back_idle, &k_back_step_a, &k_back_step_b,
    &k_side_idle, &k_side_step_0, &k_side_step_1, &k_side_step_2, &k_side_step_3,
    &k_cheer,
};

bool mini_bernie_paint(SDL_Surface *surface, int x, int y, MiniFrame frame)
{
    if (frame < 0 || frame >= MINI_FRAMES) {
        return false;
    }
    return mini_bernie_blit(surface, x, y, k_frames[frame]);
}

bool mini_bernie_blit(SDL_Surface *surface, int x, int y, const Bitmap *bitmap)
{
    for (int row = 0; row < bitmap->rows; row++) {
        const char *line = bitmap->lines[row];
        if ((int)strlen(line) != MINI_W) {
            fprintf(stderr, "map_bernie: row %d is %zu wide, expected %d\n",
                    row, strlen(line), MINI_W);
            return false;
        }
        for (int col = 0; col < MINI_W; col++) {
            uint32_t rgb;
            if (line[col] == '.') {
                continue;
            }
            if (!palette_lookup(line[col], &rgb)) {
                fprintf(stderr, "map_bernie: unknown glyph '%c'\n", line[col]);
                return false;
            }
            paint_put(surface, x + col, y + row, rgb, 255);
        }
    }
    return true;
}
