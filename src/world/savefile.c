#include "world/savefile.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/json.h"
#include "world/unlocks.h"

#define MAX_FILE_BYTES 65536
#define KEY_BYTES 64

void save_defaults(SaveData *data)
{
    data->world_map = true;
    data->money = 0;
    data->claire = false;
    data->barney = false;
    data->outfit = outfit_default();
    data->items = (ItemBag){ 0 };
    progress_init(&data->progress);
}

static bool read_progress(JsonCursor *cursor, const StageList *stages, Progress *progress)
{
    char key[KEY_BYTES];
    if (!json_object_begin(cursor)) {
        return false;
    }
    while (json_object_next(cursor, key, sizeof key)) {
        if (strcmp(key, "cleared") == 0) {
            if (!json_array_begin(cursor)) {
                return false;
            }
            while (json_array_next(cursor)) {
                char name[KEY_BYTES];
                if (!json_read_string(cursor, name, sizeof name)) {
                    return false;
                }
                const int stage = stage_find(stages, name);
                if (stage >= 0 && stage < PROGRESS_MAX_STAGES) {
                    progress->cleared |= (uint64_t)1 << stage;
                }
            }
        } else if (strcmp(key, "last_stage") == 0) {
            char name[KEY_BYTES];
            if (!json_read_string(cursor, name, sizeof name)) {
                return false;
            }
            progress->last_stage = stage_find(stages, name);
        } else if (!json_skip(cursor)) {
            return false;
        }
    }
    return json_ok(cursor);
}

/* What he wears: { "shirt": "blue", ... }. */
static bool read_outfit(JsonCursor *cursor, Outfit *outfit)
{
    char piece_name[KEY_BYTES];
    if (!json_object_begin(cursor)) {
        return false;
    }
    while (json_object_next(cursor, piece_name, sizeof piece_name)) {
        int piece = 0;
        while (piece < OUTFIT_PIECES && strcmp(piece_name, outfit_piece_name(piece)) != 0) {
            piece++;
        }
        if (piece == OUTFIT_PIECES) {
            if (!json_skip(cursor)) {
                return false;
            }
            continue;
        }
        char garment[KEY_BYTES];
        if (!json_read_string(cursor, garment, sizeof garment)) {
            return false;
        }
        const int index = outfit_find(piece, garment);
        outfit->worn[piece] = index >= 0 ? index : 0;
    }
    return json_ok(cursor);
}

/* What he has found: { "found": ["boomerang", ...], "held": "boomerang" }, in either order. */
static bool read_items(JsonCursor *cursor, ItemBag *items)
{
    char key[KEY_BYTES];
    char name[KEY_BYTES];
    int held = STAGE_ITEM_NONE;
    if (!json_object_begin(cursor)) {
        return false;
    }
    while (json_object_next(cursor, key, sizeof key)) {
        if (strcmp(key, "found") == 0) {
            if (!json_array_begin(cursor)) {
                return false;
            }
            while (json_array_next(cursor)) {
                if (!json_read_string(cursor, name, sizeof name)) {
                    return false;
                }
                const int item = stage_item_find(name);
                if (item >= 0) {
                    item_bag_add(items, (StageItem)item);
                }
            }
        } else if (strcmp(key, "held") == 0) {
            if (!json_read_string(cursor, name, sizeof name)) {
                return false;
            }
            held = stage_item_find(name);
        } else if (!json_skip(cursor)) {
            return false;
        }
    }
    items->held = item_bag_has(items, held) ? (StageItem)held : STAGE_ITEM_NONE;
    return json_ok(cursor);
}

bool save_parse(const char *text, const StageList *stages, SaveData *data)
{
    SaveData read = *data;
    JsonCursor cursor;
    char key[KEY_BYTES];
    json_start(&cursor, text);
    if (!json_object_begin(&cursor)) {
        return false;
    }
    while (json_object_next(&cursor, key, sizeof key)) {
        if (strcmp(key, "world_map") == 0) {
            if (!json_read_bool(&cursor, &read.world_map)) {
                return false;
            }
        } else if (strcmp(key, "money") == 0) {
            double dollars;
            if (!json_read_number(&cursor, &dollars)) {
                return false;
            }
            /* (not a number at all, or out of range, is brought into range) */
            read.money = dollars >= 1.0 ? (dollars < (double)SAVE_MAX_MONEY ? (int)dollars : SAVE_MAX_MONEY) : 0;
        } else if (strcmp(key, "claire") == 0) {
            if (!json_read_bool(&cursor, &read.claire)) {
                return false;
            }
        } else if (strcmp(key, "barney") == 0) {
            if (!json_read_bool(&cursor, &read.barney)) {
                return false;
            }
        } else if (strcmp(key, "wardrobe") == 0) {
            read.outfit = outfit_default();
            if (!read_outfit(&cursor, &read.outfit)) {
                return false;
            }
        } else if (strcmp(key, "items") == 0) {
            read.items = (ItemBag){ 0 };
            if (!read_items(&cursor, &read.items)) {
                return false;
            }
        } else if (strcmp(key, "progress") == 0) {
            progress_init(&read.progress);
            if (!read_progress(&cursor, stages, &read.progress)) {
                return false;
            }
        } else if (!json_skip(&cursor)) {
            return false;
        }
    }
    if (!json_ok(&cursor) || !json_at_end(&cursor)) {
        return false;
    }
    if (!game_beaten(stages, &read.progress)) {
        read.outfit.worn[OUTFIT_COSTUME] = COSTUME_NONE;        /* (written in by hand: not his yet) */
    }
    *data = read;
    return true;
}

/* Appends to out[*length..] like snprintf, counting what would have been written. */
static void put(char *out, size_t capacity, size_t *length, const char *text)
{
    const size_t n = strlen(text);
    if (*length < capacity) {
        const size_t room = capacity - *length;
        const size_t copy = n < room ? n : room - 1;
        memcpy(out + *length, text, copy);
        out[*length + copy] = '\0';
    }
    *length += n;
}

static void put_string(char *out, size_t capacity, size_t *length, const char *text)
{
    char quoted[2 * KEY_BYTES + 4];
    (void)json_write_string(quoted, sizeof quoted, text);
    put(out, capacity, length, quoted);
}

/* The pieces that are not what he has always worn (nothing at all when none is). */
static void put_outfit(char *out, size_t capacity, size_t *length, const Outfit *outfit)
{
    bool first = true;
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        if (outfit->worn[piece] == 0) {
            continue;
        }
        put(out, capacity, length, first ? ",\n  \"wardrobe\": { " : ", ");
        put_string(out, capacity, length, outfit_piece_name(piece));
        put(out, capacity, length, ": ");
        put_string(out, capacity, length, outfit_garment(piece, outfit->worn[piece])->key);
        first = false;
    }
    put(out, capacity, length, first ? "" : " }");
}

/* What he has found, and what is in his hand (nothing at all until he has found something). */
static void put_items(char *out, size_t capacity, size_t *length, const ItemBag *items)
{
    if (items->found == 0u) {
        return;
    }
    bool first = true;
    put(out, capacity, length, ",\n  \"items\": { \"found\": [");
    for (int item = STAGE_ITEM_NONE + 1; item < STAGE_ITEM_COUNT; item++) {
        if (item_bag_has(items, item)) {
            put(out, capacity, length, first ? "" : ", ");
            put_string(out, capacity, length, stage_item_key(item));
            first = false;
        }
    }
    put(out, capacity, length, "]");
    if (items->held != STAGE_ITEM_NONE) {
        put(out, capacity, length, ", \"held\": ");
        put_string(out, capacity, length, stage_item_key((int)items->held));
    }
    put(out, capacity, length, " }");
}

size_t save_format(const SaveData *data, const StageList *stages, char *out,
                   size_t capacity)
{
    size_t length = 0;
    if (capacity > 0) {
        out[0] = '\0';
    }
    put(out, capacity, &length, "{\n  \"world_map\": ");
    put(out, capacity, &length, data->world_map ? "true" : "false");
    char money[48];
    (void)snprintf(money, sizeof money, ",\n  \"money\": %d", data->money);
    put(out, capacity, &length, money);
    if (data->claire) {
        put(out, capacity, &length, ",\n  \"claire\": true");
    }
    if (data->barney) {
        put(out, capacity, &length, ",\n  \"barney\": true");
    }
    put_outfit(out, capacity, &length, &data->outfit);
    put_items(out, capacity, &length, &data->items);
    put(out, capacity, &length, ",\n  \"progress\": {\n");
    const Stage *last = stage_at(stages, data->progress.last_stage);
    if (last != NULL) {
        put(out, capacity, &length, "    \"last_stage\": ");
        put_string(out, capacity, &length, last->key);
        put(out, capacity, &length, ",\n");
    }
    put(out, capacity, &length, "    \"cleared\": [");
    bool first = true;
    for (int i = 0; i < stages->count && i < PROGRESS_MAX_STAGES; i++) {
        if (progress_cleared(&data->progress, i)) {
            put(out, capacity, &length, first ? "" : ", ");
            put_string(out, capacity, &length, stages->stages[i].key);
            first = false;
        }
    }
    put(out, capacity, &length, "]\n  }\n}\n");
    return length;
}

SaveStatus save_load(const char *path, const StageList *stages, SaveData *data)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return SAVE_MISSING;
    }
    char *text = malloc(MAX_FILE_BYTES + 1);
    if (text == NULL) {
        fclose(file);
        return SAVE_UNREADABLE;
    }
    const size_t got = fread(text, 1, MAX_FILE_BYTES + 1, file);
    const bool failed = ferror(file) != 0;
    fclose(file);
    text[got < MAX_FILE_BYTES ? got : MAX_FILE_BYTES] = '\0';
    const bool ok = !failed && got <= MAX_FILE_BYTES && strlen(text) == got &&
                    save_parse(text, stages, data);
    free(text);
    return ok ? SAVE_LOADED : SAVE_UNREADABLE;
}

bool save_store(const char *path, const StageList *stages, const SaveData *data)
{
    char text[4096];
    const size_t length = save_format(data, stages, text, sizeof text);
    if (length >= sizeof text) {
        return false;
    }
    char temporary[1024];
    if (snprintf(temporary, sizeof temporary, "%s.tmp", path) >= (int)sizeof temporary) {
        return false;
    }
    FILE *file = fopen(temporary, "wb");
    if (file == NULL) {
        return false;
    }
    const bool written = fwrite(text, 1, length, file) == length;
    const bool closed = fclose(file) == 0;
    if (!written || !closed || rename(temporary, path) != 0) {
        (void)remove(temporary);
        return false;
    }
    return true;
}
