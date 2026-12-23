/*
 * sprite_halls_tiles.[ch] - The tiles of the halls (see sprite_halls_tiles.h). The light is from the upper right.
 */
#include "render/sprite_halls_tiles.h"

#include <string.h>

#include "core/config.h"
#include "render/paint.h"

#define INK        0x1c1640
#define GOLD_HI    0xfff0a0
#define GOLD       0xe6ae32
#define GOLD_DEEP  0x94601a

static void row(SDL_Surface *s, int x, int y, int from, int to, uint32_t rgb)
{
    for (int i = from; i < to; i++) {
        paint_put(s, x + i, y, rgb, 255);
    }
}

/* The dark rim where a block's side is open: ink, then a lit (right) or shaded (left) pixel column. */
static void sides(SDL_Surface *s, int tx, int ty, int from, int edges, uint32_t lit, uint32_t shade)
{
    for (int py = from; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + py, INK, 255);
            paint_put(s, tx + 1, ty + py, shade, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, INK, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, lit, 255);
        }
    }
}

/* Deep blue marble: two slabs' worth of veined stone, a thread of gold in some. */
static void marble(SDL_Surface *s, int tx, int ty, int py, int px, int look)
{
    static const uint32_t k_ramp[4] = { 0x2c2c6c, 0x32347a, 0x3a4088, 0x46509c };
    int tone = 1 + ((int)(hash2(px / 3 + look * 7, py / 3, 0x51u) % 5u) == 0);
    const int vein = (px + py * (look % 2 ? 1 : -1) + look * 5 + (int)(hash2(px / 4, py / 4, (uint32_t)look) % 2u) + 64) % 19;
    if (vein == 0) {
        tone = 3;
    } else if (vein == 1) {
        tone = 2;
    }
    uint32_t rgb = k_ramp[tone];
    if (look == 1 && vein == 9 && px > 4 && px < 9 && py > 3 && py < 9) {
        rgb = GOLD_DEEP;                                                /* a short thread of gold in some */
    }
    paint_put(s, tx + px, ty + py, rgb, 255);
}

/* The mirror floor: a white glaze line, clear ice over pale marble (with slanting streaks of shine), a gold inlay, the deep stone below; one look has a snowflake let into it. */
static void paint_floor(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    static const uint32_t k_glass[11] = { 0xffffff, 0xe6f2ff, 0xbcd8f8, 0xa4c4f0, 0x94b4ea, 0x86a4e2, 0x7894d8, 0x6c86cc, 0x6078c0, 0x566cb4, 0x4c5ea8 };
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            if (py >= 13) {
                marble(s, tx, ty, py, px, look);
                continue;
            }
            uint32_t rgb = k_glass[py < 11 ? py : 10];
            const int streak = (px + py + look * 6) % 16;
            if (py > 1 && py < 10 && (streak == 3 || streak == 4 || streak == 7)) {
                rgb = k_glass[py > 3 ? py - 3 : 1];
            }
            if (py == 11) {
                rgb = (px + look * 3) % 8 < 2 ? GOLD_HI : GOLD;
            } else if (py == 12) {
                rgb = GOLD_DEEP;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    if (look == 2) {                                                    /* a carved snowflake under the glaze */
        static const char *const k_flake[7] = { "...#...", ".#.#.#.", "..###..", "#######", "..###..", ".#.#.#.", "...#..." };
        for (int r = 0; r < 7; r++) {
            for (int c = 0; c < 7; c++) {
                if (k_flake[r][c] == '#') {
                    paint_put(s, tx + 4 + c, ty + 3 + r, c >= 3 ? 0xf0f8ff : 0xd0e4ff, 255);
                }
            }
        }
    }
    if (look == 1) {
        paint_put(s, tx + 11, ty + 4, 0xffffff, 255);
        paint_put(s, tx + 10, ty + 4, 0xe6f2ff, 255);
        paint_put(s, tx + 11, ty + 3, 0xe6f2ff, 255);
    }
    if (look == 3) {
        paint_put(s, tx + 5, ty + 6, 0xffc0e0, 255);                    /* a chip of prism light */
        paint_put(s, tx + 6, ty + 6, 0xfff0b0, 255);
        paint_put(s, tx + 7, ty + 6, 0xb0ffd8, 255);
    }
    row(s, tx, ty, 0, TILE_SIZE, 0xffffff);
    sides(s, tx, ty, 1, edges, 0xd0e8ff, 0x3c4890);
}

static void paint_deep(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            marble(s, tx, ty, py, px, look);
        }
    }
    row(s, tx, ty + (look % 2 ? 7 : 15), 0, TILE_SIZE, 0x1e1c50);      /* the joints between the courses */
    for (int py = 0; py < TILE_SIZE; py++) {
        if ((py < 8) == (look % 2 == 0)) {
            paint_put(s, tx + 7, ty + py, 0x1e1c50, 255);
        }
    }
    sides(s, tx, ty, 0, edges, 0x7c8cd0, 0x222058);
}

/* A stair: a gold nosing over a carved riser of white marble: an arched niche sunk in it with a snow crystal in relief (the two looks: a crystal, or two fluted bars). */
static void paint_step(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    for (int py = 0; py < TILE_SIZE; py++) {
        row(s, tx, ty + py, 0, TILE_SIZE, py < 9 ? 0xd4d6f4 : 0xbcbfe6);
    }
    row(s, tx, ty, 0, TILE_SIZE, 0xffffff);
    row(s, tx, ty + 1, 0, TILE_SIZE, GOLD_HI);
    row(s, tx, ty + 2, 0, TILE_SIZE, GOLD);
    row(s, tx, ty + 3, 0, TILE_SIZE, GOLD_DEEP);
    row(s, tx, ty + 4, 0, TILE_SIZE, 0x62639e);
    for (int py = 6; py < 14; py++) {                                   /* the niche: shaded under its arch and on its left, lit along its sill and right */
        const int from = py == 6 ? 4 : (py == 7 ? 3 : 2), to = TILE_SIZE - from;
        row(s, tx, ty + py, from, to, 0x8688bc);
        paint_put(s, tx + from, ty + py, 0x585894, 255);
        paint_put(s, tx + to - 1, ty + py, 0xf2f4ff, 255);
        if (py == 6) {
            row(s, tx, ty + py, from, to, 0x585894);
        }
    }
    row(s, tx, ty + 14, 2, TILE_SIZE - 2, 0xf2f4ff);
    row(s, tx, ty + 15, 0, TILE_SIZE, 0x62639e);
    if (look == 0) {
        static const char *const k_crystal[6] = { "..#..", "#.#.#", ".###.", ".###.", "#.#.#", "..#.." };
        for (int r = 0; r < 6; r++) {
            for (int c = 0; c < 5; c++) {
                if (k_crystal[r][c] == '#') {
                    paint_put(s, tx + 6 + c, ty + 7 + r, c >= 2 ? 0xffffff : 0xd8dcf8, 255);
                }
            }
        }
    } else {
        for (int bar = 0; bar < 2; bar++) {
            for (int py = 8; py < 13; py++) {
                paint_put(s, tx + 5 + bar * 4, ty + py, 0xd8dcf8, 255);
                paint_put(s, tx + 6 + bar * 4, ty + py, 0xffffff, 255);
                paint_put(s, tx + 7 + bar * 4, ty + py, 0x585894, 255);
            }
        }
    }
    sides(s, tx, ty, 1, edges, 0xffffff, 0x6c6cac);
}

/* White marble ashlar: two courses with their joints set off from each other, soft lilac veins running slantwise through, the upper right arris of each stone lit; the two looks set their joints differently. */
static void paint_wall(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const int course = py / 8, cy = py % 8;
            const int joint = course == 0 ? (look ? 4 : 11) : (look ? 12 : 3);
            uint32_t rgb = cy < 4 ? 0xcccff0 : 0xbcbfe6;
            const int vein = (px + py * 2 + look * 9 + course * 5 + (int)(hash2(px / 3, py / 2, 7u + (uint32_t)look) % 3u)) % 21;
            if (vein == 0) {
                rgb = 0x9c98d0;
            } else if (vein == 1) {
                rgb = 0xdcdcf8;
            }
            if (cy == 0 || px == joint - 1) {
                rgb = 0xf2f4ff;
            } else if (cy == 6 || px == joint + 1) {
                rgb = 0x9094c8;
            }
            if (cy == 7 || px == joint) {
                rgb = 0x62639e;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    sides(s, tx, ty, 0, edges, 0xffffff, 0x6c6cac);
}

/* The narrow ice balcony (one-way): a white sill, a gold moulding, a curl of bracket at each end and short icicles. */
static void paint_ledge(SDL_Surface *s, int tx, int ty, int piece)
{
    static const uint32_t k_rows[7] = { 0xffffff, 0xd8ecff, 0x9cc0f4, GOLD_HI, GOLD, GOLD_DEEP, INK };
    static const int k_drip[TILE_SIZE] = { 0, 3, 0, 1, 0, 0, 4, 0, 2, 0, 0, 3, 0, 1, 0, 0 };
    const int from = piece == 0 ? 1 : 0, to = piece == 2 ? TILE_SIZE - 1 : TILE_SIZE;
    for (int k = 0; k < 7; k++) {
        row(s, tx, ty + k, from, to, k_rows[k]);
    }
    if (piece == 0 || piece == 2) {
        const int x0 = piece == 0 ? 0 : TILE_SIZE - 1;
        for (int k = 0; k < 6; k++) {
            paint_put(s, tx + x0, ty + k, INK, 255);
        }
        static const char *const k_curl[7] = { "kGGGGk", "kGggdk", "kGgkk.", "kGgk..", "kggk..", ".kgdk.", "..kk.." };
        for (int r = 0; r < 7; r++) {
            for (int c = 0; c < 6; c++) {
                const char ch = k_curl[r][c];
                if (ch != '.') {
                    const int px = piece == 0 ? 1 + c : TILE_SIZE - 2 - c;
                    paint_put(s, tx + px, ty + 6 + r, ch == 'k' ? INK : (ch == 'G' ? GOLD_HI : (ch == 'g' ? GOLD : GOLD_DEEP)), 255);
                }
            }
        }
    }
    for (int px = 7; px < (piece == 2 ? 9 : TILE_SIZE); px++) {
        for (int k = 0; k < k_drip[(px + piece * 5) % TILE_SIZE]; k++) {
            paint_put(s, tx + px, ty + 7 + k, k == 0 ? 0x9cc0f4 : 0xd8ecff, 255);
        }
    }
    paint_put(s, tx + 9, ty + 1, 0xffffff, 255);
}

/* A crumbling ledge: a thin slab of cloudy ice, cracked right through, small pieces already hanging from it. */
static void paint_crumble(SDL_Surface *s, int tx, int ty, int piece)
{
    static const int k_under[TILE_SIZE] = { 8, 9, 9, 8, 7, 8, 10, 11, 9, 8, 8, 9, 7, 8, 9, 8 };
    for (int px = 0; px < TILE_SIZE; px++) {
        const int bottom = k_under[(px + piece * 5) % TILE_SIZE] - (((piece == 0 && px < 2) || (piece == 2 && px > 13)) ? 3 : 0);
        for (int py = 0; py < bottom; py++) {
            uint32_t rgb = py == 0 ? 0xffffff : (py == 1 ? 0xe4f4ff : (py < 4 ? 0xbcd4f4 : (py < bottom - 2 ? 0x98acdc : 0x7480bc)));
            if ((px + py * 2 + piece) % 13 == 0 && py > 1) {
                rgb = 0xd8e8fc;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
        paint_put(s, tx + px, ty + bottom, INK, 255);
    }
    static const int k_crack[9][2] = { { 5, 1 }, { 6, 2 }, { 6, 3 }, { 7, 4 }, { 8, 4 }, { 8, 5 }, { 9, 6 }, { 9, 7 }, { 10, 8 } };
    for (int i = 0; i < 9; i++) {
        const int px = (k_crack[i][0] + piece * 3) % 15;
        paint_put(s, tx + px, ty + k_crack[i][1], 0x343c7c, 255);
        paint_put(s, tx + px + 1, ty + k_crack[i][1], 0xffffff, 255);
    }
    paint_put(s, tx + 12, ty + 2, 0x343c7c, 255);
    paint_put(s, tx + 13, ty + 3, 0x343c7c, 255);
    paint_put(s, tx + 12, ty + 4, 0x343c7c, 255);
    for (int k = 0; k < 2; k++) {
        paint_put(s, tx + 3 + k, ty + 11 + piece, k ? 0xbcd4f4 : 0xffffff, 255);       /* a chip on its way down */
    }
}

/* The presents here are caskets of cut crystal: a domed lid, a gold band and clasp with a gem (rose in one look, lilac in the other), silver corners. Lit from the upper right. */
static void paint_casket(SDL_Surface *s, int tx, int ty, int look)
{
    static const char *const k_casket[TILE_SIZE] = {
        "...kkkkkkkkkk...",
        ".kkccccddddWWkk.",
        "kSbbccccddddWWSk",
        "kSbbbccccddddWSk",
        "kGGGGGGGGGGYYYYk",
        "kkkkkkGYYYkkkkkk",
        "kSaabbGPppcddWSk",
        "kSabbbGppPcccdSk",
        "kSaabbbGGccccdSk",
        "kSaabbbcccccddSk",
        "kSaaabcbbccddWSk",
        "kSaacbbbbcccbdSk",
        "kSacbbbbbbccccSk",
        "kSaabbbbbbbcccSk",
        "kGggGGGGGGGGYYYk",
        ".kkkkkkkkkkkkkk.",
    };
    static const char *const k_keys = "kSWabcdgGYpP";
    static const uint32_t k_colours[2][12] = {
        { INK, 0xc8d0f0, 0xffffff, 0x4a64b8, 0x6c90d8, 0x9cc4f0, 0xd8ecff, GOLD_DEEP, GOLD, GOLD_HI, 0xff86c4, 0xffc8e4 },
        { INK, 0xc8d0f0, 0xffffff, 0x5c4ca8, 0x8874d0, 0xb4a4ec, 0xe4dcff, GOLD_DEEP, GOLD, GOLD_HI, 0x6cd8e8, 0xd0fcff },
    };
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const char *key = strchr(k_keys, k_casket[py][px]);
            if (key != NULL) {
                paint_put(s, tx + px, ty + py, k_colours[look][key - k_keys], 255);
            }
        }
    }
}

void halls_tile_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < HALLS_FLOOR_LOOKS * 4; i++) {
        sprite_define(defs, (SpriteId)(SPRITE_HALLS_FLOOR_0 + i), TILE_SIZE, TILE_SIZE, paint_floor, i);
    }
    for (int i = 0; i < HALLS_BLOCK_LOOKS * 4; i++) {
        sprite_define(defs, (SpriteId)(SPRITE_HALLS_DEEP_0 + i), TILE_SIZE, TILE_SIZE, paint_deep, i);
        sprite_define(defs, (SpriteId)(SPRITE_HALLS_STEP_0 + i), TILE_SIZE, TILE_SIZE, paint_step, i);
        sprite_define(defs, (SpriteId)(SPRITE_HALLS_WALL_0 + i), TILE_SIZE, TILE_SIZE, paint_wall, i);
    }
    for (int i = 0; i < HALLS_CASKET_LOOKS; i++) {
        sprite_define(defs, (SpriteId)(SPRITE_HALLS_CASKET_0 + i), TILE_SIZE, TILE_SIZE, paint_casket, i);
    }
    for (int i = 0; i < HALLS_LEDGE_PIECES; i++) {
        sprite_define(defs, (SpriteId)(SPRITE_HALLS_LEDGE_0 + i), TILE_SIZE, TILE_SIZE, paint_ledge, i);
        sprite_define(defs, (SpriteId)(SPRITE_HALLS_CRUMBLE_0 + i), TILE_SIZE, TILE_SIZE, paint_crumble, i);
    }
}
