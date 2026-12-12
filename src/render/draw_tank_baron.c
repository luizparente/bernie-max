/*
 * draw_tank_baron.c - The Sugar Plum Baron (see draw_tank_baron.h): bitmaps of his hat, face and coat, a table of faces drawn over the face, and a colour per letter.
 */
#include "render/draw_tank_baron.h"

#define COLS      17
#define HAT_ROWS  7
#define FACE_ROWS 8
#define BODY_ROWS 5
#define ROWS      (HAT_ROWS + FACE_ROWS + BODY_ROWS)

/* The letters: y/Y grey hair (lit, shade); h skin highlight; H/L/D hat (mid, light, dark); B/b hatband, G buckle; F/f plume; S/s skin (lit, shade); c blush; K brow and pupil; E eye white; R red iris; M/m moustache and goatee
 * (lit, shade); O mouth; T teeth; t tongue; W/w cravat (lit, shade); N high collar; Q/q coat (mid, lit); U gold; A/a sweat; z the Z of sleep; u bruise; x/X plaster. */
static const uint32_t k_colour[128] = {
    ['H'] = 0x5c3380, ['L'] = 0x8a58b4, ['D'] = 0x3a1e52,
    ['B'] = 0xe0a040, ['b'] = 0xa8702a, ['G'] = 0xfff0b0,
    ['F'] = 0xff8aa8, ['f'] = 0xc2527a,
    ['S'] = 0xf1c9a0, ['s'] = 0xcf9a78, ['h'] = 0xffe2c0, ['y'] = 0xe6dff0, ['Y'] = 0xa89cc0, ['c'] = 0xe88a8a,
    ['K'] = 0x2a1018, ['E'] = 0xfff6ea, ['R'] = 0xe0303a,
    ['M'] = 0xf2e6f2, ['m'] = 0xb09cc0,
    ['O'] = 0x3a1020, ['T'] = 0xfff6ea, ['t'] = 0xff6a8a,
    ['W'] = 0xfff6ea, ['w'] = 0xcfc0d4,
    ['N'] = 0x5a1a40, ['Q'] = 0xa8325e, ['q'] = 0xd05a86, ['U'] = 0xf6cf78,
    ['A'] = 0xcfefff, ['a'] = 0x6ec0f0, ['z'] = 0xfff6ea,
    ['u'] = 0xa86090, ['x'] = 0xfff0e0, ['X'] = 0xf0a0b0
};

static const char *const k_hat[HAT_ROWS] = {
    ".....DHHHHLL.....",
    "....DHHHHHLLL....",
    ".F..DHHHHHLLL....",
    "..F.DHHHHHLLL....",
    "...FDDHHHHHLL....",
    "....bBBBBBGGb....",
    "..DDDHHHHHHHLLLL."
};

static const char *const k_face[FACE_ROWS] = {
    "....Yyyssssss....",
    "....YyySSSSSh....",
    "....YyySSSSSSh...",
    "....YysSSSSSSShm.",
    "....sSSMMMMMMMmm.",
    "....sSSSMMMMMm...",
    ".....sSSSSSSSm...",
    "......sSSSSmm...."
};

static const char *const k_body[BODY_ROWS] = {
    "...NNWWWWWWWw....",
    "..NNQQWWWWWQQq...",
    "..NQQQQQUQQQQQqq.",
    "..NQQQQQQQQQUQqq.",
    "..NQQQQQQQQQQWWW."
};

/* What each face changes: three rows of the face (the brow and eyes), two further down (the mouth), over columns EXPR_FROM.. */
#define EXPR_FROM    8
#define EXPR_COLS    5
#define EYES_FIRST   1
#define EYES_ROWS    3
#define MOUTH_FIRST  6
#define MOUTH_ROWS   2

typedef struct Face {
    const char *eyes[EYES_ROWS];
    const char *mouth[MOUTH_ROWS];
} Face;

static const Face k_faces[TANK_FACE_COUNT] = {
    [TANK_FACE_SCOWL] = { { ".KKKK", "..ERK", "..ER." }, { "..OOO", "....." } },
    [TANK_FACE_BLINK] = { { ".KKKK", "....K", "..KK." }, { "..OOO", "....." } },
    [TANK_FACE_ROAR]  = { { "KKKKK", "..RRK", ".KKK." }, { ".TTTT", ".OOO." } },
    [TANK_FACE_ALARM] = { { "..KK.", ".EEEE", ".EEKE" }, { "..OO.", "..OO." } },
    [TANK_FACE_PAIN]  = { { ".KKKK", "..KK.", "..KK." }, { ".OTOT", "....." } },
    [TANK_FACE_DIZZY] = { { "..K.K", "...K.", "..K.K" }, { ".OOOO", "...tt" } },
    [TANK_FACE_SLEEP] = { { "..KK.", ".....", "..KK." }, { "..OO.", "....." } }
};

/* The Z he dreams (three rows of three), beside his hat; it rises and falls with the look's blink. */
static const char *const k_z[3] = { "zzz", ".z.", "zzz" };

/* The letter at (col, row) of his bitmap with the face over it and the damage on it ('.' where there is nothing). */
static char glyph(const TankLook *look, int col, int row)
{
    if (col < 0 || col >= COLS || row < 0 || row >= ROWS) {
        return '.';
    }
    if (row < HAT_ROWS) {
        char g = k_hat[row][col];
        if (look->phase >= 3 && row == 1 && col == 8) {
            g = 'D';                                                            /* the dent in his hat */
        }
        if (look->phase >= 3 && g == 'F') {
            g = 'f';                                                            /* the plume is broken */
        }
        if (look->face == TANK_FACE_SLEEP && row < 3 + ((look->blink >> 1) & 1) && row >= ((look->blink >> 1) & 1) && col >= 13 && col <= 15) {
            const char z = k_z[row - ((look->blink >> 1) & 1)][col - 13];
            return z != '.' ? z : g;
        }
        return g;
    }
    const int r = row - HAT_ROWS;
    if (r >= FACE_ROWS) {
        return k_body[r - FACE_ROWS][col];
    }
    char g = k_face[r][col];
    const Face *face = &k_faces[look->face];
    if (col >= EXPR_FROM && col < EXPR_FROM + EXPR_COLS) {
        char over = '.';
        if (r >= EYES_FIRST && r < EYES_FIRST + EYES_ROWS) {
            over = face->eyes[r - EYES_FIRST][col - EXPR_FROM];
        } else if (r >= MOUTH_FIRST && r < MOUTH_FIRST + MOUTH_ROWS) {
            over = face->mouth[r - MOUTH_FIRST][col - EXPR_FROM];
        }
        if (over != '.') {
            g = over;
        }
    }
    if (look->face == TANK_FACE_ALARM && col == 14 && (r == 1 || r == 2)) {
        g = r == 1 ? 'A' : 'a';                                                 /* a drop of sweat */
    }
    if (look->phase >= 2 && r == 4 && col == 5) {
        g = 'u';                                                                /* a bruise */
    }
    if (look->phase >= 3 && r == 3 && col >= 7 && col <= 9) {
        g = col == 8 ? 'X' : 'x';                                               /* a plaster */
    }
    return g;
}

uint32_t tank_baron_pixel(const TankLook *look, int x, int up)
{
    const int col = x - BARON_X0 - look->lean;
    const int row = BARON_TOP_UP + look->bob - up;
    /* The hat may have jumped: its rows are read lower down than where the head's are. */
    const int hat_row = row + look->hat_lift;
    if (hat_row >= 0 && hat_row < HAT_ROWS) {
        return k_colour[(int)glyph(look, col, hat_row)];
    }
    if (row >= HAT_ROWS) {
        return k_colour[(int)glyph(look, col, row)];
    }
    return TANK_NONE;
}
