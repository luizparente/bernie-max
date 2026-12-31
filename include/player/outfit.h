/*
 * outfit.h - What Bernie wears: a hat, a scarf, a shirt, a pair of pants, his shoes and a costume, each one of the garments
 * of a list (the wardrobe of the options menu, ui/wardrobe.h, shows them all).
 *
 * Only how he looks: nothing in the game's rules ever reads it. A garment is a set of colours that
 * takes the place of the colours his pictures are drawn in (render/outfit_dye.h), so a new colour
 * is ONE LINE in the table of its piece (outfit.c), and the wardrobe, the save file and every
 * picture of him have it. The first garment of each piece is what he has always worn: for a hat, none.
 *
 * A hat has a shape, not only colours: its art is render/sprite_hat.c's, by its number in Hat.
 *
 * A costume is worn whole: it stands in for the hat, the shirt, the pants and the shoes (which wait under it, as they were), and only
 * his scarf goes over it. Putting one of those on takes the costume off. The costumes are for after the game: they can be put on
 * once it has been beaten (world/unlocks.h).
 *
 * The save file names a garment by its key ("navy"), so adding or reordering them never changes
 * what a player chose; a key, once shipped, stays. No SDL.
 */
#ifndef BERNIE_OUTFIT_H
#define BERNIE_OUTFIT_H

#include <stdbool.h>
#include <stdint.h>

/* In the order the wardrobe shows them, top to bottom. */
typedef enum OutfitPiece {
    OUTFIT_HAT,
    OUTFIT_SCARF,
    OUTFIT_SHIRT,
    OUTFIT_PANTS,
    OUTFIT_SHOES,
    OUTFIT_COSTUME,
    OUTFIT_PIECES
} OutfitPiece;

/* The hats, in the order of their list: what worn[OUTFIT_HAT] holds. */
typedef enum Hat {
    HAT_NONE,
    HAT_SANTA,
    HAT_BOBBLE,
    HAT_ELF,
    HAT_TRAPPER,
    HAT_CAP,
    HAT_TOP_HAT,
    HAT_COWBOY,
    HAT_VIKING,
    HAT_CROWN,
    HAT_CHOICES,                    /* as many as are in the wardrobe; the ones after it come with a costume */
    HAT_KNIGHT = HAT_CHOICES,
    HAT_COUNT
} Hat;

/* The costumes, in the order of their list: what worn[OUTFIT_COSTUME] holds. */
typedef enum Costume {
    COSTUME_NONE,
    COSTUME_KNIGHT,                 /* the shiny armor, its visor up (render/sprite_armor.h) */
    COSTUME_COUNT
} Costume;

enum { GARMENT_TONES = 5 };

/*
 * The colours (0xRRGGBB) of a garment, in the order of its piece:
 *   shirt   the knit, its shade, its highlight, a stitch (a touch lighter than the knit), unused
 *   pants   the cloth, its shade, the far leg (a touch darker than the near one), unused, unused
 *   shoes   the near boot, its sole, the far boot, its sole, a glint
 *   scarf   the coloured stripes, their shade, the rest unused (the other stripes are always white)
 *   hat     none: a hat is painted in its own colours, not dyed
 *   costume none, for the same reason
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

/* The piece's own name: "hat", "scarf", "shirt", "pants", "shoes", "costume" (the save file's key, and the wardrobe's heading); "" for none. */
const char *outfit_piece_name(int piece);

/* Puts garment `index` of `piece` on. A hat, a shirt, pants or shoes take his costume off, for they would not be seen under it. */
void outfit_wear(Outfit *outfit, int piece, int index);

/* Whether what he has on of `piece` is seen: not when a costume stands in for it. */
bool outfit_shows(const Outfit *outfit, int piece);

/* Whether a garment has to wait until the game is beaten. */
bool outfit_needs_the_end(int piece, int index);

/* What is on his head: his costume's own headpiece, or the hat he has on, or HAT_NONE. */
Hat outfit_hat(const Outfit *outfit);

/* The costume he has on, or COSTUME_NONE. */
Costume outfit_costume(const Outfit *outfit);

bool outfit_same(const Outfit *a, const Outfit *b);

#endif /* BERNIE_OUTFIT_H */
