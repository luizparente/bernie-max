#include "core/json.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

void json_start(JsonCursor *cursor, const char *text)
{
    cursor->at = text;
    cursor->ok = true;
    cursor->just_opened = false;
}

bool json_ok(const JsonCursor *cursor)
{
    return cursor->ok;
}

static bool fail(JsonCursor *cursor)
{
    cursor->ok = false;
    return false;
}

static void skip_space(JsonCursor *cursor)
{
    while (*cursor->at != '\0' && isspace((unsigned char)*cursor->at)) {
        cursor->at++;
    }
}

bool json_at_end(JsonCursor *cursor)
{
    if (!cursor->ok) {
        return false;
    }
    skip_space(cursor);
    return *cursor->at == '\0';
}

/* Consumes `c` after white space, or fails. */
static bool expect(JsonCursor *cursor, char c)
{
    if (!cursor->ok) {
        return false;
    }
    skip_space(cursor);
    if (*cursor->at != c) {
        return fail(cursor);
    }
    cursor->at++;
    return true;
}

bool json_object_begin(JsonCursor *cursor)
{
    if (!expect(cursor, '{')) {
        return false;
    }
    cursor->just_opened = true;
    return true;
}

bool json_array_begin(JsonCursor *cursor)
{
    if (!expect(cursor, '[')) {
        return false;
    }
    cursor->just_opened = true;
    return true;
}

/* The separator before the next member of an object or array, or its end. */
static bool next_member(JsonCursor *cursor, char close)
{
    if (!cursor->ok) {
        return false;
    }
    skip_space(cursor);
    if (*cursor->at == close) {
        cursor->at++;
        cursor->just_opened = false;
        return false;
    }
    if (!cursor->just_opened) {
        if (*cursor->at != ',') {
            return fail(cursor);
        }
        cursor->at++;
    }
    cursor->just_opened = false;
    return true;
}

bool json_read_string(JsonCursor *cursor, char *out, size_t capacity)
{
    if (!expect(cursor, '"')) {
        return false;
    }
    size_t length = 0;
    for (;;) {
        char c = *cursor->at;
        if (c == '\0' || (unsigned char)c < 0x20u) {
            return fail(cursor);
        }
        cursor->at++;
        if (c == '"') {
            break;
        }
        if (c == '\\') {
            c = *cursor->at;
            if (c == '\0') {
                return fail(cursor);
            }
            cursor->at++;
            switch (c) {
            case 'n': c = '\n'; break;
            case 't': c = '\t'; break;
            case 'r': c = '\r'; break;
            case 'b': c = '\b'; break;
            case 'f': c = '\f'; break;
            case 'u':
                for (int i = 0; i < 4; i++) {       /* kept as a question mark */
                    if (!isxdigit((unsigned char)*cursor->at)) {
                        return fail(cursor);
                    }
                    cursor->at++;
                }
                c = '?';
                break;
            case '"': case '\\': case '/':
                break;
            default:
                return fail(cursor);
            }
        }
        if (capacity > 0 && length + 1 < capacity) {
            out[length++] = c;
        }
    }
    if (capacity > 0) {
        out[length] = '\0';
    }
    return true;
}

bool json_object_next(JsonCursor *cursor, char *key, size_t capacity)
{
    if (!next_member(cursor, '}')) {
        return false;
    }
    if (!json_read_string(cursor, key, capacity) || !expect(cursor, ':')) {
        return false;
    }
    return true;
}

bool json_array_next(JsonCursor *cursor)
{
    return next_member(cursor, ']');
}

bool json_read_number(JsonCursor *cursor, double *out)
{
    if (!cursor->ok) {
        return false;
    }
    skip_space(cursor);
    char *end = NULL;
    const char *start = cursor->at;
    if (*start != '-' && !isdigit((unsigned char)*start)) {
        return fail(cursor);
    }
    const double value = strtod(start, &end);
    if (end == start) {
        return fail(cursor);
    }
    cursor->at = end;
    *out = value;
    return true;
}

static bool read_word(JsonCursor *cursor, const char *word)
{
    skip_space(cursor);
    const size_t length = strlen(word);
    if (strncmp(cursor->at, word, length) != 0) {
        return fail(cursor);
    }
    cursor->at += length;
    return true;
}

bool json_read_bool(JsonCursor *cursor, bool *out)
{
    if (!cursor->ok) {
        return false;
    }
    skip_space(cursor);
    if (*cursor->at == 't') {
        *out = true;
        return read_word(cursor, "true");
    }
    *out = false;
    return read_word(cursor, "false");
}

static bool skip_value(JsonCursor *cursor, int depth)
{
    if (!cursor->ok) {
        return false;
    }
    if (depth > JSON_MAX_DEPTH) {
        return fail(cursor);
    }
    skip_space(cursor);
    const char c = *cursor->at;
    char text[256];
    double number;
    bool flag;
    if (c == '{') {
        (void)json_object_begin(cursor);
        while (json_object_next(cursor, text, sizeof text)) {
            if (!skip_value(cursor, depth + 1)) {
                return false;
            }
        }
        return cursor->ok;
    }
    if (c == '[') {
        (void)json_array_begin(cursor);
        while (json_array_next(cursor)) {
            if (!skip_value(cursor, depth + 1)) {
                return false;
            }
        }
        return cursor->ok;
    }
    if (c == '"') {
        return json_read_string(cursor, text, sizeof text);
    }
    if (c == 't' || c == 'f') {
        return json_read_bool(cursor, &flag);
    }
    if (c == 'n') {
        return read_word(cursor, "null");
    }
    return json_read_number(cursor, &number);
}

bool json_skip(JsonCursor *cursor)
{
    return skip_value(cursor, 0);
}

size_t json_write_string(char *out, size_t capacity, const char *text)
{
    size_t length = 0;
#define PUT(ch)                                                           \
    do {                                                                  \
        if (capacity > 0 && length + 1 < capacity) {                      \
            out[length] = (ch);                                           \
        }                                                                 \
        length++;                                                         \
    } while (0)
    PUT('"');
    for (; *text != '\0'; text++) {
        const char c = *text;
        if (c == '"' || c == '\\') {
            PUT('\\');
            PUT(c);
        } else if ((unsigned char)c < 0x20u) {
            PUT('?');                           /* a control character has no place in a key */
        } else {
            PUT(c);
        }
    }
    PUT('"');
#undef PUT
    if (capacity > 0) {
        out[length < capacity ? length : capacity - 1] = '\0';
    }
    return length;
}
