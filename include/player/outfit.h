/*
 * outfit.h - What Bernie wears: a shirt, a pair of pants and a scarf, each one of the garments
 * of a list (the wardrobe of the options menu, ui/wardrobe.h, shows them all).
 *
 * Only how he looks: nothing in the game's rules ever reads it. A garment is a set of colours that
 * takes the place of the colours his pictures are drawn in (render/outfit_dye.h), so a new colour
 * is ONE LINE in the table of its piece (outfit.c), and the wardrobe, the save file and every
 * picture of him have it. The first garment of each piece is what he has always worn.
 *
 * The save file names a garment by its key ("navy"), so adding or reordering them never changes
 * what a player chose; a key, once shipped, stays. No SDL.
 */
#ifndef BERNIE_OUTFIT_H
#define BERNIE_OUTFIT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum OutfitPiece {
    OUTFIT_SHIRT,
    OUTFIT_PANTS,
    OUTFIT_SCARF,
    OUTFIT_PIECES
} OutfitPiece;

enum { GARMENT_TONES = 4 };

/*
 * The colours (0xRRGGBB) of a garment, in the order of its piece:
 *   shirt   the knit, its shade, its highlight, a stitch (a touch lighter than the knit)
 *   pants   the cloth, its shade, the far leg (a touch darker than the near one), unused
 *   scarf   the coloured stripes, their shade, unused, unused (the other stripes are always white)
 */
typedef struct Garment {
    const char *key;            /* its name in the save file, lower case */
    uint32_t tones[GARMENT_TONES];
} Garment;

typedef struct Outfit {
    int worn[OUTFIT_PIECES];    /* the garment of each piece, by its place in the list */
} Outfit;

/* What he has always worn: the first garment of each piece. */
Outfit outfit_default(void);

/* How many garments there are of `piece` (0 for no such piece). */
int outfit_count(int piece);

/* One of them; the first for a number that is not on the list, the first shirt for no such piece. */
const Garment *outfit_garment(int piece, int index);

/* The one with `key`, or -1. */
int outfit_find(int piece, const char *key);

/* The piece's own name: "shirt", "pants", "scarf" (the save file's key, and the wardrobe's heading); "" for none. */
const char *outfit_piece_name(int piece);

bool outfit_same(const Outfit *a, const Outfit *b);

#endif /* BERNIE_OUTFIT_H */
