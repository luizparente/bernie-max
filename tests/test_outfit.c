/* What Bernie wears (player/outfit.h): the lists, the lookups, and that no two garments of a piece look or are called alike. */
#include <string.h>

#include "player/outfit.h"
#include "ui/font.h"
#include "test.h"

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
    CHECK(strcmp(outfit_garment(OUTFIT_SCARF, 0)->key, "red") == 0);
}

static void test_every_garment_has_its_own_name_and_colour(void)
{
    static const int k_used[OUTFIT_PIECES] = { 4, 3, 2 };       /* the tones each piece has */
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        for (int i = 0; i < outfit_count(piece); i++) {
            const Garment *one = outfit_garment(piece, i);
            CHECK(outfit_find(piece, one->key) == i);           /* (so no key is there twice) */
            for (int tone = 0; tone < GARMENT_TONES; tone++) {
                CHECK((one->tones[tone] != 0) == (tone < k_used[piece]));
                CHECK(one->tones[tone] != 0x1b1018);            /* never the outline's own black: the finish would take it for a line */
            }
            for (int other = 0; other < i; other++) {
                CHECK(outfit_garment(piece, other)->tones[0] != one->tones[0]);
            }
        }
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

void test_outfit(void)
{
    test_the_first_of_each_piece_is_what_he_always_wore();
    test_every_garment_has_its_own_name_and_colour();
    test_what_is_not_there_is_refused();
    test_two_outfits_are_the_same_only_piece_for_piece();
}
