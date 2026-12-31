/* What Bernie wears (player/outfit.h): the lists, the lookups, and that no two garments of a piece look or are called alike. */
#include <string.h>

#include "player/outfit.h"
#include "ui/font.h"
#include "test.h"

/* The wardrobe's order, top to bottom (the user, 2026-12-29). */
static void test_the_pieces_are_in_the_order_they_are_shown(void)
{
    static const char *const k_order[OUTFIT_PIECES] = { "hat", "scarf", "shirt", "pants", "shoes", "costume" };
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        CHECK(strcmp(outfit_piece_name(piece), k_order[piece]) == 0);
    }
}

static void test_the_first_of_each_piece_is_what_he_always_wore(void)
{
    const Outfit own = outfit_default();
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        CHECK(own.worn[piece] == 0);
        CHECK(outfit_count(piece) >= 2);
        CHECK(font_can_write(outfit_piece_name(piece)) && outfit_piece_name(piece)[0] != '\0');
    }
    CHECK(strcmp(outfit_garment(OUTFIT_SHIRT, 0)->key, "green") == 0);
    CHECK(strcmp(outfit_garment(OUTFIT_PANTS, 0)->key, "khaki") == 0);
    CHECK(strcmp(outfit_garment(OUTFIT_SHOES, 0)->key, "black") == 0);
    CHECK(strcmp(outfit_garment(OUTFIT_SCARF, 0)->key, "red") == 0);
    CHECK(strcmp(outfit_garment(OUTFIT_HAT, 0)->key, "none") == 0);
    CHECK(outfit_hat(&own) == HAT_NONE);
}

static void test_every_garment_has_its_own_name_and_colour(void)
{
    static const int k_used[OUTFIT_PIECES] = { [OUTFIT_SCARF] = 2, [OUTFIT_SHIRT] = 4, [OUTFIT_PANTS] = 3, [OUTFIT_SHOES] = 5 };    /* the tones each piece has (a hat is not dyed) */
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        for (int i = 0; i < outfit_count(piece); i++) {
            const Garment *one = outfit_garment(piece, i);
            CHECK(outfit_find(piece, one->key) == i);           /* (so no key is there twice) */
            for (int tone = 0; tone < GARMENT_TONES; tone++) {
                CHECK((one->tones[tone] != 0) == (tone < k_used[piece]));
                CHECK(one->tones[tone] != 0x1b1018);            /* never the outline's own black: the finish would take it for a line */
            }
            for (int other = 0; other < i; other++) {
                CHECK(k_used[piece] == 0 || outfit_garment(piece, other)->tones[0] != one->tones[0]);
            }
        }
    }
}

/* The list is in the order of the enum his hats are painted by. */
static void test_a_hat_is_the_one_of_its_name(void)
{
    static const struct { const char *key; Hat hat; } k_hats[] = {
        { "santa", HAT_SANTA }, { "bobble", HAT_BOBBLE }, { "elf", HAT_ELF }, { "trapper", HAT_TRAPPER }, { "cap", HAT_CAP },
        { "top-hat", HAT_TOP_HAT }, { "cowboy", HAT_COWBOY }, { "viking", HAT_VIKING }, { "crown", HAT_CROWN }
    };
    CHECK(outfit_count(OUTFIT_HAT) == HAT_CHOICES);
    for (size_t i = 0; i < sizeof k_hats / sizeof k_hats[0]; i++) {
        Outfit outfit = outfit_default();
        outfit.worn[OUTFIT_HAT] = outfit_find(OUTFIT_HAT, k_hats[i].key);
        CHECK(outfit_hat(&outfit) == k_hats[i].hat);
    }
}

static void test_what_is_not_there_is_refused(void)
{
    CHECK(outfit_count(-1) == 0 && outfit_count(OUTFIT_PIECES) == 0);
    CHECK(outfit_garment(OUTFIT_SCARF, -1) == outfit_garment(OUTFIT_SCARF, 0));
    CHECK(outfit_garment(OUTFIT_SCARF, outfit_count(OUTFIT_SCARF)) == outfit_garment(OUTFIT_SCARF, 0));
    CHECK(outfit_garment(OUTFIT_PIECES, 3) == outfit_garment(OUTFIT_SHIRT, 3));
    CHECK(outfit_find(OUTFIT_SHIRT, "tartan") == -1);
    CHECK(outfit_find(OUTFIT_SHIRT, NULL) == -1);
    CHECK(outfit_find(OUTFIT_PIECES, "green") == -1);
    CHECK(outfit_piece_name(-1)[0] == '\0' && outfit_piece_name(OUTFIT_PIECES)[0] == '\0');
}

static void test_two_outfits_are_the_same_only_piece_for_piece(void)
{
    const Outfit own = outfit_default();
    CHECK(outfit_same(&own, &own));
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        Outfit other = own;
        other.worn[piece] = 1;
        CHECK(!outfit_same(&own, &other));
    }
}

/* The armor: it stands in for all but the scarf, and what is under it is kept for when it comes off. */
static void test_a_costume_goes_over_his_clothes(void)
{
    CHECK(outfit_count(OUTFIT_COSTUME) == COSTUME_COUNT);
    CHECK(strcmp(outfit_garment(OUTFIT_COSTUME, COSTUME_KNIGHT)->key, "knight") == 0);
    Outfit outfit = outfit_default();
    CHECK(outfit_costume(&outfit) == COSTUME_NONE);
    outfit_wear(&outfit, OUTFIT_HAT, HAT_CROWN);
    outfit_wear(&outfit, OUTFIT_SHIRT, 3);
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        CHECK(outfit_shows(&outfit, piece));
    }
    const Outfit under = outfit;
    outfit_wear(&outfit, OUTFIT_COSTUME, COSTUME_KNIGHT);
    CHECK(outfit_costume(&outfit) == COSTUME_KNIGHT && outfit_hat(&outfit) == HAT_KNIGHT);
    CHECK(!outfit_shows(&outfit, OUTFIT_HAT) && !outfit_shows(&outfit, OUTFIT_SHIRT) && !outfit_shows(&outfit, OUTFIT_PANTS) && !outfit_shows(&outfit, OUTFIT_SHOES));
    CHECK(outfit_shows(&outfit, OUTFIT_SCARF) && outfit_shows(&outfit, OUTFIT_COSTUME));
    outfit_wear(&outfit, OUTFIT_COSTUME, COSTUME_NONE);
    CHECK(outfit_same(&outfit, &under) && outfit_hat(&outfit) == HAT_CROWN);

    static const int k_pieces[] = { OUTFIT_HAT, OUTFIT_SHIRT, OUTFIT_PANTS, OUTFIT_SHOES };
    for (int i = 0; i < 4; i++) {
        outfit_wear(&outfit, OUTFIT_COSTUME, COSTUME_KNIGHT);
        outfit_wear(&outfit, OUTFIT_SCARF, 4);
        CHECK(outfit_costume(&outfit) == COSTUME_KNIGHT && outfit.worn[OUTFIT_SCARF] == 4);
        outfit_wear(&outfit, k_pieces[i], 1);
        CHECK(outfit_costume(&outfit) == COSTUME_NONE && outfit.worn[k_pieces[i]] == 1);
    }
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        for (int i = 0; i < outfit_count(piece); i++) {
            CHECK(outfit_needs_the_end(piece, i) == (piece == OUTFIT_COSTUME && i == COSTUME_KNIGHT));
        }
    }
}

void test_outfit(void)
{
    test_the_pieces_are_in_the_order_they_are_shown();
    test_the_first_of_each_piece_is_what_he_always_wore();
    test_every_garment_has_its_own_name_and_colour();
    test_a_hat_is_the_one_of_its_name();
    test_what_is_not_there_is_refused();
    test_two_outfits_are_the_same_only_piece_for_piece();
    test_a_costume_goes_over_his_clothes();
}
