/*
 * json.h - A small reader for the JSON the game keeps its settings and progress
 * in (savefile.h): objects, arrays, strings, numbers, true, false and null.
 *
 * It is a cursor over the text that reads one thing at a time, so the caller
 * walks the structure it expects and skips what it does not know (a newer
 * version's keys, say). Any mistake in the text, or a structure nested deeper
 * than JSON_MAX_DEPTH, puts the cursor in the failed state, where it stays: every
 * call then does nothing and returns false, so a caller can read a whole file
 * and look at json_ok() at the end. No allocation; the text must outlive it.
 */
#ifndef BERNIE_JSON_H
#define BERNIE_JSON_H

#include <stdbool.h>
#include <stddef.h>

enum { JSON_MAX_DEPTH = 16 };

typedef struct JsonCursor {
    const char *at;
    bool ok;
    bool just_opened;       /* an object or array was opened and nothing read yet */
} JsonCursor;

void json_start(JsonCursor *cursor, const char *text);

/* False once anything has gone wrong. */
bool json_ok(const JsonCursor *cursor);

/* True when only white space is left (checked by the caller after the root value). */
bool json_at_end(JsonCursor *cursor);

/* Objects: after json_object_begin(), json_object_next() gives each key (and
 * consumes the colon) until it returns false at the closing brace. The caller
 * then reads, or json_skip()s, the value. */
bool json_object_begin(JsonCursor *cursor);
bool json_object_next(JsonCursor *cursor, char *key, size_t capacity);

/* Arrays: json_array_next() returns true while there is another element to read. */
bool json_array_begin(JsonCursor *cursor);
bool json_array_next(JsonCursor *cursor);

/* Reads a string into `out` (cut to fit, always terminated). */
bool json_read_string(JsonCursor *cursor, char *out, size_t capacity);
bool json_read_number(JsonCursor *cursor, double *out);
bool json_read_bool(JsonCursor *cursor, bool *out);

/* Skips one value of any kind. */
bool json_skip(JsonCursor *cursor);

/* Writes `text` as a JSON string (with its quotes) to `out`; returns how many
 * characters it needs (as snprintf does), writing at most `capacity`. */
size_t json_write_string(char *out, size_t capacity, const char *text);

#endif /* BERNIE_JSON_H */
