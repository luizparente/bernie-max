#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "core/json.h"
#include "world/savefile.h"
#include "world/unlocks.h"
#include "alloc_fault.h"
#include "test.h"

static const Stage k_stages[4] = {
    { "alpha", "ALPHA", 0.5f, false, LEVEL_THEME_FOREST }, { "beta", "BETA", 0.5f, false, LEVEL_THEME_FOREST },
    { "gamma", "GAMMA", 0.5f, false, LEVEL_THEME_FOREST }, { "delta", "DELTA", 0.5f, false, LEVEL_THEME_FOREST },
};
static const StageList k_list = { k_stages, 4 };

#define PATH "build/test-savefile.json"

/* ---- The JSON reader ------------------------------------------------------------- */

static void test_json_reads_what_it_is_told_to(void)
{
    JsonCursor c;
    char key[16];
    char text[16];
    double number = 0.0;
    bool flag = false;
    json_start(&c, " { \"a\" : [ 1, -2.5e1 , \"x\\n\\\"y\" ] , \"b\":true,\"c\" : { } } ");
    CHECK(json_object_begin(&c));
    CHECK(json_object_next(&c, key, sizeof key) && strcmp(key, "a") == 0);
    CHECK(json_array_begin(&c));
    CHECK(json_array_next(&c) && json_read_number(&c, &number) && number == 1.0);
    CHECK(json_array_next(&c) && json_read_number(&c, &number) && number == -25.0);
    CHECK(json_array_next(&c) && json_read_string(&c, text, sizeof text));
    CHECK(strcmp(text, "x\n\"y") == 0);
    CHECK(!json_array_next(&c));
    CHECK(json_object_next(&c, key, sizeof key) && strcmp(key, "b") == 0);
    CHECK(json_read_bool(&c, &flag) && flag);
    CHECK(json_object_next(&c, key, sizeof key) && strcmp(key, "c") == 0);
    CHECK(json_object_begin(&c) && !json_object_next(&c, key, sizeof key));
    CHECK(!json_object_next(&c, key, sizeof key));
    CHECK(json_ok(&c) && json_at_end(&c));
}

static void test_json_skips_any_value(void)
{
    JsonCursor c;
    char key[8];
    json_start(&c, "{\"x\":{\"y\":[1,[2,{\"z\":null}],\"s\",false]},\"k\":7}");
    CHECK(json_object_begin(&c));
    CHECK(json_object_next(&c, key, sizeof key));
    CHECK(json_skip(&c));
    CHECK(json_object_next(&c, key, sizeof key) && strcmp(key, "k") == 0);
    double number;
    CHECK(json_read_number(&c, &number) && number == 7.0);
    CHECK(!json_object_next(&c, key, sizeof key));
    CHECK(json_at_end(&c));
}

static bool parses_as_one_skip(const char *text)
{
    JsonCursor c;
    json_start(&c, text);
    return json_skip(&c) && json_at_end(&c);
}

static void test_json_refuses_what_is_not_json(void)
{
    CHECK(parses_as_one_skip("{\"a\":[1,2,3]}"));
    CHECK(!parses_as_one_skip(""));
    CHECK(!parses_as_one_skip("{"));
    CHECK(!parses_as_one_skip("{\"a\":1,}"));            /* a trailing comma */
    CHECK(!parses_as_one_skip("{\"a\" 1}"));
    CHECK(!parses_as_one_skip("{\"a\":1 \"b\":2}"));     /* a missing comma */
    CHECK(!parses_as_one_skip("[1,2"));
    CHECK(!parses_as_one_skip("\"unterminated"));
    CHECK(!parses_as_one_skip("tru"));
    CHECK(!parses_as_one_skip("{\"a\":1} extra"));       /* text after the value */
    CHECK(!parses_as_one_skip("nul"));
    CHECK(!parses_as_one_skip("'single'"));
    CHECK(!parses_as_one_skip("\"bad \\q escape\""));

    /* Nesting past the limit fails instead of running away. */
    char deep[256];
    memset(deep, '[', 100);
    deep[100] = '\0';
    CHECK(!parses_as_one_skip(deep));
    memset(deep, '[', 8);
    memset(deep + 8, ']', 8);
    deep[16] = '\0';
    CHECK(parses_as_one_skip(deep));

    /* Once it has failed, it stays failed. */
    JsonCursor c;
    char text[8];
    json_start(&c, "x");
    CHECK(!json_read_string(&c, text, sizeof text));
    CHECK(!json_ok(&c));
    CHECK(!json_skip(&c) && !json_at_end(&c));
}

static void test_json_writes_strings_it_can_read_back(void)
{
    char out[64];
    CHECK(json_write_string(out, sizeof out, "a\"b\\c") == 9);
    CHECK(strcmp(out, "\"a\\\"b\\\\c\"") == 0);
    JsonCursor c;
    char back[16];
    json_start(&c, out);
    CHECK(json_read_string(&c, back, sizeof back) && strcmp(back, "a\"b\\c") == 0);
    /* A short buffer is cut and terminated, and the length is what it needed. */
    char small[4];
    CHECK(json_write_string(small, sizeof small, "abcdef") == 8);
    CHECK(strlen(small) == 3);
}

/* ---- The save data ------------------------------------------------------------------ */

static void test_his_sister_is_saved_once_found_and_never_by_default(void)
{
    SaveData data;
    memset(&data, 0xAB, sizeof data);
    save_defaults(&data);
    CHECK(!data.claire);
    char text[512];
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "claire") == NULL);                                   /* not written until he has found her */
    data.claire = true;
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "\"claire\": true") != NULL);
    SaveData back;
    save_defaults(&back);
    CHECK(save_parse(text, &k_list, &back) && back.claire);
    CHECK(save_parse("{\"world_map\": true}", &k_list, &back) && back.claire);          /* a file without the key leaves it */
    CHECK(save_parse("{\"claire\": false}", &k_list, &back) && !back.claire);
    CHECK(!save_parse("{\"claire\": 3}", &k_list, &back));                            /* a wrong type spoils the file */
}

static void test_his_dog_is_saved_once_found_and_never_by_default(void)
{
    SaveData data;
    memset(&data, 0xAB, sizeof data);
    save_defaults(&data);
    CHECK(!data.barney);
    char text[512];
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "barney") == NULL);                                   /* not written until he has found him */
    data.barney = true;
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "\"barney\": true") != NULL);
    SaveData back;
    save_defaults(&back);
    CHECK(save_parse(text, &k_list, &back) && back.barney);
    CHECK(save_parse("{\"world_map\": true}", &k_list, &back) && back.barney);          /* a file without the key leaves it */
    CHECK(save_parse("{\"barney\": false}", &k_list, &back) && !back.barney);
    CHECK(!save_parse("{\"barney\": 3}", &k_list, &back));                            /* a wrong type spoils the file */
}

static void test_what_he_wears_is_saved_by_name(void)
{
    SaveData data;
    memset(&data, 0xAB, sizeof data);
    save_defaults(&data);
    const Outfit own = outfit_default();
    CHECK(outfit_same(&data.outfit, &own));
    char text[1024];
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "wardrobe") == NULL);                                /* nothing to say while he wears his own */

    /* Every garment of every piece, there and back. */
    SaveData back;
    const StageList real = stage_list();
    progress_clear_stage(&data.progress, stage_find(&real, "cold-cemetery"));       /* (the game beaten: the costumes too) */
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        for (int i = 0; i < outfit_count(piece); i++) {
            data.outfit = own;
            data.outfit.worn[piece] = i;
            data.outfit.worn[(piece + 1) % OUTFIT_PIECES] = 1;
            (void)save_format(&data, &real, text, sizeof text);
            save_defaults(&back);
            CHECK(save_parse(text, &real, &back) && outfit_same(&back.outfit, &data.outfit));
        }
    }
    progress_init(&data.progress);
    data.outfit = (Outfit){ { [OUTFIT_SHIRT] = outfit_find(OUTFIT_SHIRT, "blue"), [OUTFIT_SCARF] = outfit_find(OUTFIT_SCARF, "yellow") } };
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "\"wardrobe\": { \"scarf\": \"yellow\", \"shirt\": \"blue\" }") != NULL);

    data.outfit = own;
    data.outfit.worn[OUTFIT_HAT] = HAT_TOP_HAT;
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "\"wardrobe\": { \"hat\": \"top-hat\" }") != NULL);

    /* By hand: a garment or a piece this build does not know is passed over, a missing piece is his own. */
    back.outfit = (Outfit){ { 2, 2, 2, 2, 2 } };
    CHECK(save_parse("{\"wardrobe\": {\"gloves\": [1], \"shirt\": \"tartan\", \"pants\": \"denim\"}}", &k_list, &back));
    CHECK(back.outfit.worn[OUTFIT_SHOES] == 0);
    CHECK(back.outfit.worn[OUTFIT_SHIRT] == 0 && back.outfit.worn[OUTFIT_SCARF] == 0 && outfit_hat(&back.outfit) == HAT_NONE);
    CHECK(back.outfit.worn[OUTFIT_PANTS] == outfit_find(OUTFIT_PANTS, "denim"));
    const Outfit kept = back.outfit;
    CHECK(save_parse("{\"money\": 1}", &k_list, &back) && outfit_same(&back.outfit, &kept));     /* (no wardrobe in it: as it was) */
    static const char *const k_bad[] = { "{\"wardrobe\": 3}", "{\"wardrobe\": {\"shirt\": 3}}", "{\"wardrobe\": {\"gloves\": nul}}",
                                         "{\"wardrobe\": {\"shirt\": \"blue\"" };
    for (size_t i = 0; i < sizeof k_bad / sizeof k_bad[0]; i++) {
        CHECK(!save_parse(k_bad[i], &k_list, &back) && outfit_same(&back.outfit, &kept));       /* a bad file changes nothing */
    }
}

/* The game is beaten when its last stage is cleared, and only then can the save file put him in the armor, whatever the order of its keys. */
static void test_the_armor_is_kept_once_the_game_is_beaten(void)
{
    const StageList real = stage_list();
    Progress progress;
    progress_init(&progress);
    CHECK(!game_beaten(&real, &progress));
    for (int i = 0; i < real.count; i++) {
        if (strcmp(real.stages[i].key, "cold-cemetery") != 0) {
            progress_clear_stage(&progress, i);
        }
    }
    CHECK(!game_beaten(&real, &progress));
    CHECK(!game_beaten(&k_list, &progress));                    /* (a world without that stage) */
    progress_clear_stage(&progress, stage_find(&real, "cold-cemetery"));
    CHECK(game_beaten(&real, &progress));

    SaveData data;
    save_defaults(&data);
    data.progress = progress;
    data.outfit.worn[OUTFIT_COSTUME] = COSTUME_KNIGHT;
    char text[2048];
    CHECK(save_format(&data, &real, text, sizeof text) < sizeof text);
    CHECK(strstr(text, "\"wardrobe\": { \"costume\": \"knight\" }") != NULL);

    static const struct { const char *text; Costume worn; } k_files[] = {
        { "{\"wardrobe\": {\"costume\": \"knight\", \"shirt\": \"blue\"}, \"progress\": {\"cleared\": [\"cold-cemetery\"]}}", COSTUME_KNIGHT },
        { "{\"progress\": {\"cleared\": [\"cold-cemetery\"]}, \"wardrobe\": {\"costume\": \"knight\", \"shirt\": \"blue\"}}", COSTUME_KNIGHT },
        { "{\"wardrobe\": {\"costume\": \"knight\", \"shirt\": \"blue\"}, \"progress\": {\"cleared\": [\"catacombs\"]}}", COSTUME_NONE },
        { "{\"wardrobe\": {\"costume\": \"knight\", \"shirt\": \"blue\"}}", COSTUME_NONE },
    };
    for (size_t i = 0; i < sizeof k_files / sizeof k_files[0]; i++) {
        SaveData back;
        save_defaults(&back);
        CHECK(save_parse(k_files[i].text, &real, &back));
        CHECK(outfit_costume(&back.outfit) == k_files[i].worn && back.outfit.worn[OUTFIT_SHIRT] == outfit_find(OUTFIT_SHIRT, "blue"));
    }
}

static bool same_bag(const ItemBag *a, const ItemBag *b)
{
    return a->found == b->found && a->held == b->held;
}

static void test_what_he_has_found_is_saved_by_name(void)
{
    SaveData data;
    memset(&data, 0xAB, sizeof data);
    save_defaults(&data);
    CHECK(data.items.found == 0u && data.items.held == STAGE_ITEM_NONE);
    char text[2048];
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "items") == NULL);                                   /* nothing to say until he has found something */

    /* Each alone, in his hand and not, and all of them. */
    SaveData back;
    for (int item = STAGE_ITEM_NONE + 1; item <= STAGE_ITEM_COUNT; item++) {
        const bool all = item == STAGE_ITEM_COUNT;
        for (int held = 0; held < 2; held++) {
            data.items.found = all ? (1u << STAGE_ITEM_COUNT) - 2u : 1u << item;
            data.items.held = held == 0 ? STAGE_ITEM_NONE : all ? STAGE_ITEM_MIRROR : (StageItem)item;
            (void)save_format(&data, &k_list, text, sizeof text);
            save_defaults(&back);
            CHECK(save_parse(text, &k_list, &back) && same_bag(&back.items, &data.items));
        }
    }
    data.items = (ItemBag){ (1u << STAGE_ITEM_BOOMERANG) | (1u << STAGE_ITEM_TORCH), STAGE_ITEM_TORCH };
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "\"items\": { \"found\": [\"boomerang\", \"miners-torch\"], \"held\": \"miners-torch\" }") != NULL);

    /* By hand: an item or a key this build does not know is passed over, and he cannot hold what he has not found. */
    CHECK(save_parse("{\"items\": {\"held\": \"yo-yo\", \"since\": [1], \"found\": [\"sock\", \"none\", \"yo-yo\"]}}", &k_list, &back));
    CHECK(back.items.found == 1u << STAGE_ITEM_YOYO && back.items.held == STAGE_ITEM_YOYO);
    CHECK(save_parse("{\"items\": {\"held\": \"hand-mirror\", \"found\": [\"yo-yo\"]}}", &k_list, &back) && back.items.held == STAGE_ITEM_NONE);
    CHECK(save_parse("{\"items\": {\"held\": \"sock\", \"found\": [\"yo-yo\"]}}", &k_list, &back) && back.items.held == STAGE_ITEM_NONE);
    const ItemBag kept = back.items;
    CHECK(save_parse("{\"money\": 1}", &k_list, &back) && same_bag(&back.items, &kept));        /* (no items in it: as it was) */
    static const char *const k_bad[] = { "{\"items\": 3}", "{\"items\": {\"found\": 3}}", "{\"items\": {\"found\": [3]}}", "{\"items\": {\"held\": 3}}",
                                         "{\"items\": {\"since\": nul}}", "{\"items\": {\"found\": [\"yo-yo\"" };
    for (size_t i = 0; i < sizeof k_bad / sizeof k_bad[0]; i++) {
        CHECK(!save_parse(k_bad[i], &k_list, &back) && same_bag(&back.items, &kept));           /* a bad file changes nothing */
    }
}

static void test_the_defaults_have_the_map_on_and_nothing_cleared(void)
{
    SaveData data;
    memset(&data, 0xAB, sizeof data);
    save_defaults(&data);
    CHECK(data.world_map);
    CHECK(data.progress.cleared == 0 && data.progress.last_stage == -1);
}

static void test_what_is_written_reads_back_the_same(void)
{
    SaveData data;
    save_defaults(&data);
    data.world_map = false;
    progress_clear_stage(&data.progress, 2);
    progress_clear_stage(&data.progress, 0);                    /* the last one played */

    char text[512];
    const size_t length = save_format(&data, &k_list, text, sizeof text);
    CHECK(length > 0 && length < sizeof text && strlen(text) == length);
    CHECK(strstr(text, "\"world_map\": false") != NULL);
    CHECK(strstr(text, "\"last_stage\": \"alpha\"") != NULL);
    CHECK(strstr(text, "[\"alpha\", \"gamma\"]") != NULL);      /* by key, in table order */

    SaveData back;
    save_defaults(&back);
    CHECK(save_parse(text, &k_list, &back));
    CHECK(back.world_map == false);
    CHECK(back.progress.cleared == data.progress.cleared);
    CHECK(back.progress.last_stage == 0);

    /* Nothing cleared, nothing played, the map on. */
    save_defaults(&data);
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "last_stage") == NULL);
    CHECK(strstr(text, "\"cleared\": []") != NULL);
    CHECK(save_parse(text, &k_list, &back));
    CHECK(back.world_map && back.progress.cleared == 0 && back.progress.last_stage == -1);
}

static void test_money_is_saved_and_read_back_and_kept_in_range(void)
{
    SaveData data;
    save_defaults(&data);
    CHECK(data.money == 0);
    data.money = 1234;
    char text[512];
    (void)save_format(&data, &k_list, text, sizeof text);
    CHECK(strstr(text, "\"money\": 1234") != NULL);
    SaveData back;
    save_defaults(&back);
    CHECK(save_parse(text, &k_list, &back) && back.money == 1234);

    /* By hand: any number is brought into 0 .. SAVE_MAX_MONEY, whole dollars. */
    const struct { const char *text; int want; } cases[] = {
        { "{\"money\": 55}", 55 }, { "{\"money\": 55.9}", 55 }, { "{\"money\": -3}", 0 },
        { "{\"money\": 0.5}", 0 }, { "{\"money\": 1e30}", SAVE_MAX_MONEY },
        { "{\"money\": 99999999}", SAVE_MAX_MONEY },
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        save_defaults(&back);
        CHECK(save_parse(cases[i].text, &k_list, &back) && back.money == cases[i].want);
    }
    /* A file without the key leaves it as it was; a wrong type spoils the file. */
    back.money = 77;
    CHECK(save_parse("{\"world_map\": true}", &k_list, &back) && back.money == 77);
    CHECK(!save_parse("{\"money\": \"rich\"}", &k_list, &back) && back.money == 77);
}

static void test_a_short_buffer_gets_a_cut_but_terminated_text(void)
{
    SaveData data;
    save_defaults(&data);
    char text[16];
    const size_t needed = save_format(&data, &k_list, text, sizeof text);
    CHECK(needed > sizeof text);
    CHECK(strlen(text) == sizeof text - 1);
}

static void test_a_hand_edited_file_is_read_forgivingly(void)
{
    SaveData data;
    save_defaults(&data);
    const char *text =
        "\n\t{ \"extra\": {\"deep\": [1, 2, {\"x\": null}]},\n"
        "  \"progress\": { \"cleared\": [ \"delta\" , \"no-such-stage\", \"beta\" ],\n"
        "                  \"last_stage\": \"delta\", \"other\": 5 },\n"
        "  \"world_map\" :  false }  \n";
    CHECK(save_parse(text, &k_list, &data));
    CHECK(!data.world_map);
    CHECK(progress_cleared(&data.progress, 1) && progress_cleared(&data.progress, 3));
    CHECK(progress_cleared_count(&data.progress) == 2);          /* the unknown key is dropped */
    CHECK(data.progress.last_stage == 3);

    /* A last stage it does not know is no last stage. */
    CHECK(save_parse("{\"progress\":{\"last_stage\":\"zeta\"}}", &k_list, &data));
    CHECK(data.progress.last_stage == -1);
}

static void test_missing_keys_keep_what_was_there(void)
{
    SaveData data;
    save_defaults(&data);
    data.world_map = false;
    CHECK(save_parse("{}", &k_list, &data));
    CHECK(!data.world_map);                                      /* not mentioned: unchanged */
    CHECK(save_parse("{\"world_map\": true}", &k_list, &data));
    CHECK(data.world_map);
    progress_clear_stage(&data.progress, 1);
    CHECK(save_parse("{\"world_map\": false}", &k_list, &data));
    CHECK(progress_cleared(&data.progress, 1));
}

static void test_a_bad_file_is_refused_and_changes_nothing(void)
{
    const char *bad[] = {
        "", "not json", "[]", "{", "{\"world_map\": 1}", "{\"world_map\": \"yes\"}",
        "{\"progress\": []}", "{\"progress\": {\"cleared\": \"alpha\"}}",
        "{\"progress\": {\"cleared\": [1]}}", "{\"progress\": {\"last_stage\": 3}}",
        "{\"world_map\": false,}", "{\"world_map\": false} {}",
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        SaveData data;
        save_defaults(&data);
        data.world_map = true;
        progress_clear_stage(&data.progress, 2);
        const SaveData before = data;
        CHECK(!save_parse(bad[i], &k_list, &data));
        CHECK(memcmp(&data, &before, sizeof data) == 0);
    }
}

static void test_stage_keys_with_odd_characters_survive(void)
{
    static const Stage odd[1] = { { "a\"b\\c", "ODD", 0.5f, false, LEVEL_THEME_FOREST } };
    const StageList list = { odd, 1 };
    SaveData data;
    save_defaults(&data);
    progress_clear_stage(&data.progress, 0);
    char text[256];
    (void)save_format(&data, &list, text, sizeof text);
    SaveData back;
    save_defaults(&back);
    CHECK(save_parse(text, &list, &back));
    CHECK(progress_cleared(&back.progress, 0));
}

/* ---- The file --------------------------------------------------------------------------- */

static void test_the_file_is_kept_and_found_again(void)
{
    (void)remove(PATH);
    SaveData data;
    save_defaults(&data);
    CHECK(save_load(PATH, &k_list, &data) == SAVE_MISSING);
    CHECK(data.world_map);                                       /* untouched */

    data.world_map = false;
    progress_clear_stage(&data.progress, 1);
    CHECK(save_store(PATH, &k_list, &data));
    FILE *temporary = fopen(PATH ".tmp", "rb");
    CHECK(temporary == NULL);                                    /* no temporary left behind */
    if (temporary != NULL) {
        fclose(temporary);
    }

    SaveData back;
    save_defaults(&back);
    CHECK(save_load(PATH, &k_list, &back) == SAVE_LOADED);
    CHECK(!back.world_map && progress_cleared(&back.progress, 1));

    /* Written again, it replaces the file whole. */
    progress_clear_stage(&data.progress, 3);
    CHECK(save_store(PATH, &k_list, &data));
    save_defaults(&back);
    CHECK(save_load(PATH, &k_list, &back) == SAVE_LOADED);
    CHECK(progress_cleared_count(&back.progress) == 2);
    (void)remove(PATH);
}

static void test_a_file_that_is_not_a_save_is_reported(void)
{
    FILE *file = fopen(PATH, "wb");
    CHECK(file != NULL);
    if (file == NULL) {
        return;
    }
    fputs("this is not json at all", file);
    fclose(file);
    SaveData data;
    save_defaults(&data);
    const SaveData before = data;
    CHECK(save_load(PATH, &k_list, &data) == SAVE_UNREADABLE);
    CHECK(memcmp(&data, &before, sizeof data) == 0);

    /* So is one with a NUL in it, which no hand-edit would put there. */
    file = fopen(PATH, "wb");
    if (file != NULL) {
        fwrite("{\"world_map\":\0 false}", 1, 20, file);
        fclose(file);
        CHECK(save_load(PATH, &k_list, &data) == SAVE_UNREADABLE);
    }
    (void)remove(PATH);
}

static void test_storing_to_a_place_that_does_not_exist_fails_cleanly(void)
{
    SaveData data;
    save_defaults(&data);
    CHECK(!save_store("build/no-such-folder/x.json", &k_list, &data));
}

static void test_an_unknown_key_with_a_broken_value_spoils_the_file(void)
{
    SaveData data;
    save_defaults(&data);
    const SaveData before = data;
    CHECK(!save_parse("{\"future\": x, \"world_map\": false}", &k_list, &data));
    CHECK(!save_parse("{\"progress\": {\"future\": x}}", &k_list, &data));
    CHECK(memcmp(&data, &before, sizeof data) == 0);            /* nothing was kept */
    CHECK(save_parse("{\"future\": [1, {\"a\": null}], \"world_map\": false}", &k_list, &data));
    CHECK(!data.world_map);                                     /* and a sound unknown key is skipped */
}

static void test_the_file_that_cannot_be_put_in_place_leaves_nothing_behind(void)
{
    SaveData data;
    save_defaults(&data);
    const char *const dir = "build/test-savefile-dir";
    (void)rmdir(dir);
    CHECK(mkdir(dir, 0755) == 0);
    CHECK(!save_store(dir, &k_list, &data));                    /* a folder is in the way of the rename */
    FILE *temporary = fopen("build/test-savefile-dir.tmp", "rb");
    CHECK(temporary == NULL);                                   /* the temporary was removed */
    if (temporary != NULL) {
        fclose(temporary);
    }
    CHECK(save_load(dir, &k_list, &data) == SAVE_UNREADABLE);   /* reading a folder is no save either */
    CHECK(rmdir(dir) == 0);

    char far[1200];                                             /* a path too long for the temporary */
    memset(far, 'a', sizeof far - 1);
    far[sizeof far - 1] = '\0';
    CHECK(!save_store(far, &k_list, &data));
}

static void test_progress_too_big_for_the_file_is_not_written(void)
{
    static char keys[PROGRESS_MAX_STAGES][200];
    static Stage stages[PROGRESS_MAX_STAGES];
    for (int i = 0; i < PROGRESS_MAX_STAGES; i++) {
        memset(keys[i], 'a' + i % 26, sizeof keys[i] - 1);
        keys[i][0] = (char)('a' + i % 26);
        snprintf(keys[i] + 190, 10, "%09d", i);
        stages[i] = (Stage){ keys[i], "S", 0.5f, false, LEVEL_THEME_FOREST };
    }
    const StageList list = { stages, PROGRESS_MAX_STAGES };
    SaveData data;
    save_defaults(&data);
    for (int i = 0; i < PROGRESS_MAX_STAGES; i++) {
        progress_clear_stage(&data.progress, i);
    }
    CHECK(!save_store("build/test-savefile-big.json", &list, &data));
    FILE *file = fopen("build/test-savefile-big.json", "rb");
    CHECK(file == NULL);                                        /* nothing half-written */
    if (file != NULL) {
        fclose(file);
        (void)remove("build/test-savefile-big.json");
    }
}

static void load_under_fault(void *arg, int failed)
{
    SaveData data;
    save_defaults(&data);
    const SaveStatus status = save_load((const char *)arg, &k_list, &data);
    CHECK(failed ? status == SAVE_UNREADABLE : status == SAVE_LOADED);
}

static void test_a_file_that_cannot_be_read_for_lack_of_memory_is_unreadable(void)
{
    SaveData data;
    save_defaults(&data);
    CHECK(save_store(PATH, &k_list, &data));
    CHECK(alloc_sweep(load_under_fault, (void *)PATH, 0) >= 1);
    (void)remove(PATH);
}

void test_savefile(void)
{
    test_json_reads_what_it_is_told_to();
    test_json_skips_any_value();
    test_json_refuses_what_is_not_json();
    test_json_writes_strings_it_can_read_back();
    test_the_defaults_have_the_map_on_and_nothing_cleared();
    test_what_is_written_reads_back_the_same();
    test_money_is_saved_and_read_back_and_kept_in_range();
    test_his_sister_is_saved_once_found_and_never_by_default();
    test_his_dog_is_saved_once_found_and_never_by_default();
    test_what_he_wears_is_saved_by_name();
    test_the_armor_is_kept_once_the_game_is_beaten();
    test_what_he_has_found_is_saved_by_name();
    test_a_short_buffer_gets_a_cut_but_terminated_text();
    test_a_hand_edited_file_is_read_forgivingly();
    test_missing_keys_keep_what_was_there();
    test_a_bad_file_is_refused_and_changes_nothing();
    test_stage_keys_with_odd_characters_survive();
    test_the_file_is_kept_and_found_again();
    test_a_file_that_is_not_a_save_is_reported();
    test_storing_to_a_place_that_does_not_exist_fails_cleanly();
    test_an_unknown_key_with_a_broken_value_spoils_the_file();
    test_the_file_that_cannot_be_put_in_place_leaves_nothing_behind();
    test_progress_too_big_for_the_file_is_not_written();
    test_a_file_that_cannot_be_read_for_lack_of_memory_is_unreadable();
}
