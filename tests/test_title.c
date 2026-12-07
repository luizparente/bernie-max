#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "test.h"
#include "ui/title.h"

static int lit_pixels(const TitleLetter *letter, uint32_t colour_mask_alpha)
{
    int count = 0;
    for (int i = 0; i < letter->w * letter->h; i++) {
        count += (letter->argb[i] >> 24) == colour_mask_alpha;
    }
    return count;
}

static void test_the_logo_builds_at_every_size_and_fits_the_narrowest_screen(void)
{
    for (int height = TITLE_MIN_HEIGHT; height <= TITLE_MAX_HEIGHT; height += 4) {
        Title title;
        CHECK(title_build(&title, height));
        CHECK(title.count == 9);                          /* B E R N I E M A X */
        CHECK(title.height == height);
        for (int i = 0; i < title.count; i++) {
            const TitleLetter *letter = &title.letters[i];
            CHECK(letter->w > 0 && letter->h > height);
            CHECK(letter->argb != NULL && letter->shine != NULL);
            CHECK(lit_pixels(letter, 255) > height * 3);   /* solid pixels: a real letter */
        }
        title_free(&title);
    }
    Title title;
    CHECK(title_build(&title, 28));                       /* what the narrowest screen gets */
    CHECK(title.width + 8 <= MIN_SCREEN_W);
    title_free(&title);
}

static void test_out_of_range_heights_are_clamped(void)
{
    Title title;
    CHECK(title_build(&title, 1));
    CHECK(title.height == TITLE_MIN_HEIGHT);
    title_free(&title);
    CHECK(title_build(&title, 5000));
    CHECK(title.height == TITLE_MAX_HEIGHT);
    title_free(&title);
}

/* The letters are in order, left to right, with room between them. */
static void test_letters_are_spaced_and_in_order(void)
{
    Title title;
    CHECK(title_build(&title, 30));
    const char *const k_text = "BERNIEMAX";
    for (int i = 0; i < title.count; i++) {
        CHECK(title.letters[i].glyph == k_text[i]);
        CHECK(title.letters[i].word == (i >= 6 ? 1 : 0));
        if (i > 0) {
            const TitleLetter *a = &title.letters[i - 1];
            const TitleLetter *b = &title.letters[i];
            const int a_right = a->x + a->face_x + (a->w - 2 * a->face_x);
            const int b_left = b->x + b->face_x;
            CHECK(b_left > a_right);                      /* faces never touch */
        }
    }
    /* A wider gap between the two words than between letters. */
    const int word_gap = title.letters[6].x - title.letters[5].x;
    const int letter_gap = title.letters[5].x - title.letters[4].x;
    CHECK(word_gap > letter_gap || word_gap > 20);
    title_free(&title);
}

/* Every letter looks different, and the same size always looks the same. */
static void test_letters_differ_and_the_look_is_deterministic(void)
{
    Title a;
    Title b;
    CHECK(title_build(&a, 30) && title_build(&b, 30));
    for (int i = 0; i < a.count; i++) {
        CHECK(a.letters[i].w == b.letters[i].w);
        CHECK(memcmp(a.letters[i].argb, b.letters[i].argb,
                     (size_t)(a.letters[i].w * a.letters[i].h) * 4u) == 0);
        for (int j = i + 1; j < a.count; j++) {
            if (a.letters[i].w == a.letters[j].w && a.letters[i].h == a.letters[j].h) {
                CHECK(memcmp(a.letters[i].argb, a.letters[j].argb,
                             (size_t)(a.letters[i].w * a.letters[i].h) * 4u) != 0);
            }
        }
    }
    title_free(&a);
    title_free(&b);
}

/* BERNIE is ice (blue ends of the ramp), MAX is fire (red above blue in each pixel). */
static void test_the_two_words_have_their_own_colours(void)
{
    Title title;
    CHECK(title_build(&title, 30));
    long ice_blue = 0;
    long fire_blue = 0;
    long ice_red = 0;
    long fire_red = 0;
    for (int i = 0; i < title.count; i++) {
        const TitleLetter *letter = &title.letters[i];
        for (int k = 0; k < letter->w * letter->h; k++) {
            const uint32_t p = letter->argb[k];
            if ((p >> 24) != 255u || letter->shine[k] != 255) {
                continue;                                 /* face pixels only */
            }
            const int r = (int)((p >> 16) & 255u);
            const int b = (int)(p & 255u);
            if (letter->word == 0) {
                ice_blue += b > r + 40;
                ice_red += r > b + 40;
            } else {
                fire_blue += b > r + 40;
                fire_red += r > b + 40;
            }
        }
    }
    CHECK(ice_blue > 10 * (ice_red + 1));
    CHECK(fire_red > 10 * (fire_blue + 1));
    title_free(&title);
}

/* The shine: nothing before the entrance is over or between sweeps, a stripe in one. */
static void test_the_shine_sweeps_now_and_then(void)
{
    Title title;
    CHECK(title_build(&title, 30));
    CHECK(title_shine(&title, 0.5f, 100, 10) == 0.0f);    /* during the entrance */
    float best = 0.0f;
    int lit_columns = 0;
    for (int x = -40; x < title.width + 80; x++) {
        const float v = title_shine(&title, 2.4f + 0.5f, x, 10);
        best = v > best ? v : best;
        lit_columns += v > 0.0f;
    }
    CHECK(best > 0.9f);                                   /* a bright stripe... */
    CHECK(lit_columns > 4 && lit_columns < 40);           /* ...a narrow one */
    CHECK(title_shine(&title, 2.4f + 3.0f, 100, 10) == 0.0f);   /* between sweeps */
    CHECK(title_shine(&title, 2.4f + 5.5f, 100, 10) >= 0.0f);   /* and again later */
    float again = 0.0f;
    for (int x = -40; x < title.width + 80; x++) {
        const float v = title_shine(&title, 2.4f + 5.5f, x, 10);
        again = v > again ? v : again;
    }
    CHECK(again > 0.9f);

    /* title_letter_at: plain when untouched, brighter where it passes. */
    uint32_t *out = malloc((size_t)(title.letters[0].w * title.letters[0].h) * 4u);
    CHECK(out != NULL);
    if (out != NULL) {
        CHECK(!title_letter_at(&title, 0, 0.5f, out));
        CHECK(memcmp(out, title.letters[0].argb,
                     (size_t)(title.letters[0].w * title.letters[0].h) * 4u) == 0);
        bool touched = false;
        for (float t = 2.4f; t < 3.5f && !touched; t += 0.05f) {
            touched = title_letter_at(&title, 0, t, out);
        }
        CHECK(touched);
        free(out);
    }
    title_free(&title);
}

static void test_any_text_builds_skipping_letters_without_a_glyph(void)
{
    Title title;
    CHECK(title_build_text(&title, 60, "BE#RNIE MAX"));
    CHECK(title.count == 9);                            /* the # has no glyph: it is left out */
    title_free(&title);

    CHECK(title_build_text(&title, 60, "BERNIE MAX BERNIE MAX"));
    CHECK(title.count == TITLE_MAX_LETTERS);            /* and no more than fit */
    title_free(&title);

    CHECK(title_build_text(&title, 60, ""));
    CHECK(title.count == 0);
    title_free(&title);

    CHECK(!title_build_text(&title, 60, NULL));
    CHECK(!title_build_text(NULL, 60, "A"));
}

void test_title(void)
{
    test_the_logo_builds_at_every_size_and_fits_the_narrowest_screen();
    test_out_of_range_heights_are_clamped();
    test_letters_are_spaced_and_in_order();
    test_letters_differ_and_the_look_is_deterministic();
    test_the_two_words_have_their_own_colours();
    test_the_shine_sweeps_now_and_then();
    test_any_text_builds_skipping_letters_without_a_glyph();
}
