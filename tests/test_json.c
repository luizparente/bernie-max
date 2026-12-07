#include <string.h>

#include "core/json.h"
#include "test.h"

/* ---- The cursor stays failed ------------------------------------------------------------- */

static void test_once_failed_every_call_does_nothing(void)
{
    JsonCursor cursor;
    char text[16] = "kept";
    double number = 7.0;
    bool flag = true;

    json_start(&cursor, "@");
    CHECK(!json_read_number(&cursor, &number));                /* "@" is no value: the cursor fails */
    CHECK(!json_ok(&cursor));

    CHECK(!json_object_begin(&cursor));
    CHECK(!json_object_next(&cursor, text, sizeof text));
    CHECK(!json_array_begin(&cursor));
    CHECK(!json_array_next(&cursor));
    CHECK(!json_read_string(&cursor, text, sizeof text));
    CHECK(!json_read_number(&cursor, &number));
    CHECK(!json_read_bool(&cursor, &flag));
    CHECK(!json_skip(&cursor));
    CHECK(strcmp(text, "kept") == 0 && number == 7.0 && flag == true);   /* nothing was written */
}

/* ---- Strings -------------------------------------------------------------------------------- */

static void test_string_escapes_are_decoded(void)
{
    JsonCursor cursor;
    char text[32];
    json_start(&cursor, "\"a\\tb\\rc\\bd\\fe\\nf\\\"g\\\\h\\/i\"");
    CHECK(json_read_string(&cursor, text, sizeof text));
    CHECK(strcmp(text, "a\tb\rc\bd\fe\nf\"g\\h/i") == 0);
    CHECK(json_ok(&cursor) && json_at_end(&cursor));
}

static void test_a_unicode_escape_is_kept_as_a_question_mark(void)
{
    JsonCursor cursor;
    char text[16];
    json_start(&cursor, "\"x\\u00e9y\"");
    CHECK(json_read_string(&cursor, text, sizeof text));
    CHECK(strcmp(text, "x?y") == 0);

    json_start(&cursor, "\"x\\u00zzy\"");                       /* four hex digits are required */
    CHECK(!json_read_string(&cursor, text, sizeof text));
    CHECK(!json_ok(&cursor));
}

static void test_a_string_that_ends_inside_an_escape_fails(void)
{
    JsonCursor cursor;
    char text[16];
    json_start(&cursor, "\"abc\\");
    CHECK(!json_read_string(&cursor, text, sizeof text));
    CHECK(!json_ok(&cursor));
}

static void test_a_string_is_cut_to_fit_and_still_ends(void)
{
    JsonCursor cursor;
    char text[4];
    json_start(&cursor, "\"abcdefgh\"");
    CHECK(json_read_string(&cursor, text, sizeof text));
    CHECK(strcmp(text, "abc") == 0);
    CHECK(json_at_end(&cursor));
}

/* ---- Numbers and words ------------------------------------------------------------------------ */

static void test_numbers_and_what_is_not_one(void)
{
    JsonCursor cursor;
    double number = 0.0;
    json_start(&cursor, " -12.5e1 ");
    CHECK(json_read_number(&cursor, &number));
    CHECK(number == -125.0);

    json_start(&cursor, "-x");                                  /* a minus with no number after it */
    CHECK(!json_read_number(&cursor, &number));
    CHECK(!json_ok(&cursor));

    json_start(&cursor, "abc");
    CHECK(!json_read_number(&cursor, &number));
    CHECK(!json_ok(&cursor));
}

static void test_booleans_and_null(void)
{
    JsonCursor cursor;
    bool flag = false;
    json_start(&cursor, "[true, false, null]");
    CHECK(json_array_begin(&cursor));
    CHECK(json_array_next(&cursor) && json_read_bool(&cursor, &flag) && flag);
    CHECK(json_array_next(&cursor) && json_read_bool(&cursor, &flag) && !flag);
    CHECK(json_array_next(&cursor) && json_skip(&cursor));
    CHECK(!json_array_next(&cursor) && json_ok(&cursor));

    json_start(&cursor, "tru");
    CHECK(!json_read_bool(&cursor, &flag));
    CHECK(!json_ok(&cursor));
}

/* ---- Skipping ---------------------------------------------------------------------------------- */

static void test_skipping_a_value_that_is_broken_inside_fails(void)
{
    JsonCursor cursor;
    json_start(&cursor, "{\"a\": 1, \"b\": [1, 2, {\"c\": x}]}");
    CHECK(!json_skip(&cursor));                                 /* the bad value is deep inside */
    CHECK(!json_ok(&cursor));

    json_start(&cursor, "{\"a\": x}");
    CHECK(!json_skip(&cursor));

    json_start(&cursor, "[1, x]");
    CHECK(!json_skip(&cursor));

    json_start(&cursor, "{\"a\": [1, {\"b\": \"c\"}, true, null], \"d\": 2.5}");
    CHECK(json_skip(&cursor) && json_at_end(&cursor));          /* and the sound one is skipped whole */
}

static void test_nesting_deeper_than_the_limit_fails(void)
{
    JsonCursor cursor;
    char deep[64];
    memset(deep, '[', JSON_MAX_DEPTH + 4);
    deep[JSON_MAX_DEPTH + 4] = '\0';
    json_start(&cursor, deep);
    CHECK(!json_skip(&cursor));
}

static void test_a_missing_separator_fails(void)
{
    JsonCursor cursor;
    char key[8];
    json_start(&cursor, "{\"a\" 1}");                           /* no colon */
    CHECK(json_object_begin(&cursor));
    CHECK(!json_object_next(&cursor, key, sizeof key));
    CHECK(!json_ok(&cursor));

    json_start(&cursor, "[1 2]");                               /* no comma */
    CHECK(json_array_begin(&cursor));
    CHECK(json_array_next(&cursor) && json_skip(&cursor));
    CHECK(!json_array_next(&cursor));
    CHECK(!json_ok(&cursor));
}

/* ---- Writing ----------------------------------------------------------------------------------- */

static void test_writing_a_string_escapes_and_measures(void)
{
    char out[32];
    CHECK(json_write_string(out, sizeof out, "a\"b\\c") == 9);
    CHECK(strcmp(out, "\"a\\\"b\\\\c\"") == 0);

    CHECK(json_write_string(out, sizeof out, "x\ny") == 5);     /* a control character becomes ? */
    CHECK(strcmp(out, "\"x?y\"") == 0);

    char small[4];
    CHECK(json_write_string(small, sizeof small, "abcdef") == 8);   /* the length it needs... */
    CHECK(strcmp(small, "\"ab") == 0);                              /* ...but only what fits is written */
    CHECK(json_write_string(NULL, 0, "abc") == 5);
}

void test_json(void)
{
    test_once_failed_every_call_does_nothing();
    test_string_escapes_are_decoded();
    test_a_unicode_escape_is_kept_as_a_question_mark();
    test_a_string_that_ends_inside_an_escape_fails();
    test_a_string_is_cut_to_fit_and_still_ends();
    test_numbers_and_what_is_not_one();
    test_booleans_and_null();
    test_skipping_a_value_that_is_broken_inside_fails();
    test_nesting_deeper_than_the_limit_fails();
    test_a_missing_separator_fails();
    test_writing_a_string_escapes_and_measures();
}
