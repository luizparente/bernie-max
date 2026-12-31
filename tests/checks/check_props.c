/*
 * check_props.c - Every prop, pickup and captive of the catalogue, painted alone: it shows, it rests on the floor (nothing floats, nothing sinks) and is one
 * connected piece (no snow cap hovering over its crate). The two children's frames are one piece too. And every item and prop painter in include/render/ is
 * in the catalogue.
 *
 * A thing that is meant to be several pieces or to hang or hover is not silenced here: its failure goes in known_failures.txt with the word "meant".
 */
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>

#include "../foes.h"
#include "catalogue.h"
#include "checks.h"
#include "render/draw_util.h"
#include "render/sprites.h"

static Mask g_mask;

static void ask(const char *group, const char *name, const char *rule, bool ok, const char *why)
{
    char id[96];
    snprintf(id, sizeof id, "%s:%s:%s", group, name, rule);
    if (!ok) {
        mask_save(&g_mask, id);
    }
    check_rule(id, ok, why);
}

typedef struct Frame {
    SpriteId id;
} Frame;

static void paint_frame(Shot *shot, const void *context)
{
    const Frame *frame = context;
    draw_sprite(shot->renderer, &shot->sheet, frame->id, SHOT_W / 2, SHOT_H / 2, false);
}

static void check_frames(Shot *shot, const char *who, SpriteId first, int count)
{
    for (int i = 0; i < count; i++) {
        const Frame frame = { (SpriteId)((int)first + i) };
        shot_mask(shot, paint_frame, &frame, &g_mask);
        char number[16], why[64];
        snprintf(number, sizeof number, "%d", i);
        snprintf(why, sizeof why, "%d pixel(s) come loose from the figure", mask_stray(&g_mask));
        ask(who, number, "one-piece", mask_stray(&g_mask) == 0, why);
    }
}

/* A painter's name read from a header line `void draw_<name>(`: items, captives and props must be in the catalogue. */
static void check_header(const char *path)
{
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return;
    }
    char line[512];
    while (fgets(line, sizeof line, file) != NULL) {
        if (strncmp(line, "void draw_", 10) != 0) {
            continue;
        }
        char name[64];
        size_t length = 0;
        for (const char *c = line + 10; (isalnum((unsigned char)*c) || *c == '_') && length + 1 < sizeof name; c++) {
            name[length++] = *c;
        }
        name[length] = '\0';
        const bool item = length > 5 && strcmp(name + length - 5, "_item") == 0;
        const bool prop = strstr(name, "_prop_at") != NULL;
        if (item || prop) {
            char id[96];
            snprintf(id, sizeof id, "completeness:painter:%s", name);
            check_rule(id, catalogue_covers(name), "a prop or pickup no check paints: add it to tests/checks/catalogue.c");
        }
    }
    fclose(file);
}

static void check_nothing_is_left_out(void)
{
    DIR *dir = opendir("include/render");
    check_rule("completeness:render-folder", dir != NULL, "include/render cannot be read: run from the repository's root");
    if (dir == NULL) {
        return;
    }
    const struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strncmp(entry->d_name, "draw_", 5) == 0) {
            char path[320];
            snprintf(path, sizeof path, "include/render/%s", entry->d_name);
            check_header(path);
        }
    }
    closedir(dir);
}

void check_props(void)
{
    check_nothing_is_left_out();
    static Shot shot;
    if (!shot_open(&shot)) {
        check_rule("prop:renderer", false, SDL_GetError());
        return;
    }
    for (int i = 0; i < catalogue_count(); i++) {
        const Entry *entry = catalogue_entry(i);
        catalogue_mask(&shot, entry, &g_mask);
        const bool drawn = !mask_empty(&g_mask);
        ask("prop", entry->name, "drawn", drawn, "nothing is painted");
        if (!drawn) {
            continue;
        }
        char why[128];
        snprintf(why, sizeof why, "%d pixel(s) come loose from it", mask_stray(&g_mask));
        ask("prop", entry->name, "one-piece", mask_stray(&g_mask) == 0, why);
        const SDL_Rect bounds = mask_bounds(&g_mask);
        const int low = bounds.y + bounds.h - 1 - (int)FOE_FLOOR_Y;
        snprintf(why, sizeof why, "its lowest row is %+d from the floor (-1 or +0 stands on it)", low);
        ask("prop", entry->name, "floor", low == -1 || low == 0, why);
    }
    check_frames(&shot, "bernie", SPRITE_PLAYER_0, PF_COUNT);
    check_frames(&shot, "claire", SPRITE_CLAIRE_0, CLAIRE_FRAMES);
    check_frames(&shot, "barney", SPRITE_BARNEY_0, BARNEY_FRAMES);
    check_frames(&shot, "seated", SPRITE_SEATED_0, SEATED_RIDERS * SEATED_LOOKS * SEATED_TILTS);
    check_frames(&shot, "hat", SPRITE_HAT_0, (HAT_COUNT - 1) * HAT_VIEWS);
    shot_close(&shot);
}
