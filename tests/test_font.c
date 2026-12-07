#include <string.h>

#include "ui/font.h"
#include "test.h"

static void test_every_glyph_is_well_formed_and_lit(void)
{
    const char *const k_all = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789$.,!?'-:/+<> ";
    for (const char *c = k_all; *c != '\0'; c++) {
        const char *const *rows = font_glyph(*c);
        CHECK(rows != NULL);
        if (rows == NULL) {
            continue;
        }
        int lit = 0;
        for (int row = 0; row < FONT_H; row++) {
            CHECK(strlen(rows[row]) == (size_t)FONT_W);
            for (int col = 0; col < FONT_W; col++) {
                CHECK(rows[row][col] == '0' || rows[row][col] == '1');
                lit += rows[row][col] == '1';
            }
        }
        CHECK((lit > 0) == (*c != ' '));            /* only the space is blank */
    }
}

static void test_no_two_characters_look_alike(void)
{
    const char *const k_all = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789$.,!?'-:/+<>";
    for (const char *a = k_all; *a != '\0'; a++) {
        for (const char *b = a + 1; *b != '\0'; b++) {
            bool same = true;
            for (int row = 0; row < FONT_H; row++) {
                same = same && strcmp(font_glyph(*a)[row], font_glyph(*b)[row]) == 0;
            }
            CHECK(!same);
        }
    }
}

static void test_lower_case_is_capitals_and_unknowns_are_refused(void)
{
    CHECK(font_glyph('a') == font_glyph('A'));
    CHECK(font_glyph('z') == font_glyph('Z'));
    CHECK(font_glyph('~') == NULL);
    CHECK(font_glyph('\n') == NULL);
    CHECK(font_can_write("Start game, 3 lives!"));
    CHECK(!font_can_write("naïve"));
}

static void test_width_counts_glyphs_and_gaps(void)
{
    CHECK(font_text_columns("") == 0);
    CHECK(font_text_columns("A") == FONT_W);
    CHECK(font_text_columns("AB") == 2 * FONT_W + 1);
    CHECK(font_text_columns("BERNIE MAX") == 10 * FONT_ADVANCE - 1);
}

void test_font(void)
{
    test_every_glyph_is_well_formed_and_lit();
    test_no_two_characters_look_alike();
    test_lower_case_is_capitals_and_unknowns_are_refused();
    test_width_counts_glyphs_and_gaps();
}
