#include "player/outfit.h"

#include <stddef.h>
#include <string.h>

/* The knit, its shade, its highlight, a stitch. */
static const Garment k_shirts[] = {
    { "green",  { 0x2e8b40, 0x1d5e2f, 0x4db562, 0x389a4c } },
    { "red",    { 0xc93a34, 0x8a2130, 0xee6a55, 0xd84a40 } },
    { "blue",   { 0x3a6fd0, 0x26458f, 0x6a9cf0, 0x4a7fde } },
    { "yellow", { 0xe8b52e, 0xa9751f, 0xffdc6a, 0xf3c445 } },
    { "purple", { 0x7d4bb8, 0x4f2d80, 0xa87be0, 0x8c5ac8 } },
    { "orange", { 0xe07a2a, 0x9c4a1e, 0xffa95a, 0xec8a3c } },
    { "teal",   { 0x1f9a9a, 0x146168, 0x55c9c2, 0x2caaa8 } },
    { "pink",   { 0xe87aa8, 0xa84a7a, 0xffaccb, 0xf08cb6 } },
    { "white",  { 0xdfe6f2, 0x9aa6c4, 0xffffff, 0xeef3fb } },
    { "black",  { 0x3c3a4a, 0x262430, 0x64627a, 0x484658 } },
};

/* The cloth, its shade, the far leg's. */
static const Garment k_pants[] = {
    { "khaki",  { 0xc8b27c, 0x9c8856, 0xb39f6c, 0 } },
    { "denim",  { 0x4a6ea8, 0x314b7c, 0x3f6097, 0 } },
    { "black",  { 0x45435a, 0x2d2b3e, 0x3a384d, 0 } },
    { "grey",   { 0x9a9eae, 0x6d7186, 0x868a9c, 0 } },
    { "brown",  { 0x8c5c38, 0x603c26, 0x7a4f30, 0 } },
    { "olive",  { 0x7d8a42, 0x55602c, 0x6c7838, 0 } },
    { "red",    { 0xb83a3c, 0x7e2432, 0xa03036, 0 } },
    { "purple", { 0x74509e, 0x4c346e, 0x64448a, 0 } },
    { "teal",   { 0x2f8a8c, 0x1f5c64, 0x28787c, 0 } },
    { "white",  { 0xe4e8f2, 0xa6b0ca, 0xccd3e4, 0 } },
};

/* The near boot, its sole, the far boot, its sole, a glint. */
static const Garment k_shoes[] = {
    { "black",  { 0x38343f, 0x1f1b25, 0x2f2b38, 0x1a1720, 0x5d5870 } },
    { "brown",  { 0x8a5230, 0x4e2c1c, 0x744328, 0x44261a, 0xc08850 } },
    { "red",    { 0xc8322c, 0x7a1c26, 0xa82a2a, 0x6a1922, 0xff7a68 } },
    { "blue",   { 0x3566c4, 0x1f3c7c, 0x2b54a4, 0x1b346c, 0x7aa8f4 } },
    { "green",  { 0x2f8a44, 0x1b5430, 0x267438, 0x17482a, 0x6cc87c } },
    { "yellow", { 0xe6b02c, 0x9a6a1e, 0xc8952a, 0x855a1c, 0xffe48a } },
    { "orange", { 0xe0742a, 0x94441c, 0xc26226, 0x803a1a, 0xffb070 } },
    { "purple", { 0x7c48b4, 0x482a74, 0x683c98, 0x3e2466, 0xb48ce8 } },
    { "pink",   { 0xe66c9e, 0x9a3e6c, 0xc85a88, 0x86365e, 0xffb4d0 } },
    { "white",  { 0xe2e7f2, 0x98a2c0, 0xc6cde0, 0x8690b0, 0xffffff } },
};

/* The coloured stripes, their shade. */
static const Garment k_scarves[] = {
    { "red",    { 0xe0352b, 0xa5232c, 0, 0 } },
    { "green",  { 0x2f9a4a, 0x1f6a3a, 0, 0 } },
    { "blue",   { 0x3f74e0, 0x294c9e, 0, 0 } },
    { "yellow", { 0xf5b829, 0xb57a20, 0, 0 } },
    { "purple", { 0x8a4fd0, 0x5a3192, 0, 0 } },
    { "orange", { 0xf07a24, 0xaa4c1c, 0, 0 } },
    { "teal",   { 0x1fa8a4, 0x15706f, 0, 0 } },
    { "pink",   { 0xf06ea0, 0xb0467a, 0, 0 } },
    { "brown",  { 0x8f5a34, 0x5f3a24, 0, 0 } },
    { "black",  { 0x3c3a4a, 0x262430, 0, 0 } },
};

static const Garment k_hats[HAT_CHOICES] = {
    [HAT_NONE] = { "none", { 0 } },
    [HAT_SANTA] = { "santa", { 0 } },
    [HAT_BOBBLE] = { "bobble", { 0 } },
    [HAT_ELF] = { "elf", { 0 } },
    [HAT_TRAPPER] = { "trapper", { 0 } },
    [HAT_CAP] = { "cap", { 0 } },
    [HAT_TOP_HAT] = { "top-hat", { 0 } },
    [HAT_COWBOY] = { "cowboy", { 0 } },
    [HAT_VIKING] = { "viking", { 0 } },
    [HAT_CROWN] = { "crown", { 0 } },
};

static const Garment k_costumes[COSTUME_COUNT] = {
    [COSTUME_NONE] = { "none", { 0 } },
    [COSTUME_KNIGHT] = { "knight", { 0 } },
};

typedef struct PieceList {
    const char *name;
    const Garment *garments;
    int count;
} PieceList;

#define LIST(name, garments) { (name), (garments), (int)(sizeof (garments) / sizeof (garments)[0]) }

static const PieceList k_pieces[OUTFIT_PIECES] = {
    [OUTFIT_HAT] = LIST("hat", k_hats),
    [OUTFIT_SCARF] = LIST("scarf", k_scarves),
    [OUTFIT_SHIRT] = LIST("shirt", k_shirts),
    [OUTFIT_PANTS] = LIST("pants", k_pants),
    [OUTFIT_SHOES] = LIST("shoes", k_shoes),
    [OUTFIT_COSTUME] = LIST("costume", k_costumes),
};

static bool is_piece(int piece)
{
    return piece >= 0 && piece < OUTFIT_PIECES;
}

Outfit outfit_default(void)
{
    return (Outfit){ { 0 } };
}

int outfit_count(int piece)
{
    return is_piece(piece) ? k_pieces[piece].count : 0;
}

const Garment *outfit_garment(int piece, int index)
{
    const PieceList *list = &k_pieces[is_piece(piece) ? piece : OUTFIT_SHIRT];
    return &list->garments[index >= 0 && index < list->count ? index : 0];
}

int outfit_find(int piece, const char *key)
{
    for (int i = 0; key != NULL && i < outfit_count(piece); i++) {
        if (strcmp(k_pieces[piece].garments[i].key, key) == 0) {
            return i;
        }
    }
    return -1;
}

const char *outfit_piece_name(int piece)
{
    return is_piece(piece) ? k_pieces[piece].name : "";
}

/* What a costume stands in for: all but itself and the scarf over it. */
static bool under_a_costume(int piece)
{
    return piece != OUTFIT_COSTUME && piece != OUTFIT_SCARF;
}

void outfit_wear(Outfit *outfit, int piece, int index)
{
    outfit->worn[piece] = index;
    if (under_a_costume(piece)) {
        outfit->worn[OUTFIT_COSTUME] = COSTUME_NONE;
    }
}

bool outfit_shows(const Outfit *outfit, int piece)
{
    return outfit_costume(outfit) == COSTUME_NONE || !under_a_costume(piece);
}

bool outfit_needs_the_end(int piece, int index)
{
    return piece == OUTFIT_COSTUME && index != COSTUME_NONE;
}

Hat outfit_hat(const Outfit *outfit)
{
    return outfit_costume(outfit) == COSTUME_KNIGHT ? HAT_KNIGHT : (Hat)outfit->worn[OUTFIT_HAT];
}

Costume outfit_costume(const Outfit *outfit)
{
    return (Costume)outfit->worn[OUTFIT_COSTUME];
}

bool outfit_same(const Outfit *a, const Outfit *b)
{
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        if (a->worn[piece] != b->worn[piece]) {
            return false;
        }
    }
    return true;
}
