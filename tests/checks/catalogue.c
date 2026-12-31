/*
 * catalogue.c - See catalogue.h.
 */
#include <stdio.h>
#include <string.h>

#include "../foes.h"
#include "catalogue.h"
#include "render/draw_bell_staff.h"
#include "render/draw_boomerang.h"
#include "render/draw_bow.h"
#include "render/draw_calves.h"
#include "render/draw_cannon.h"
#include "render/draw_catapults.h"
#include "render/draw_chrono_watch.h"
#include "render/draw_clock_doors.h"
#include "render/draw_clock_mice.h"
#include "render/draw_clock_props.h"
#include "render/draw_deckhands.h"
#include "render/draw_elves.h"
#include "render/draw_falls_props.h"
#include "render/draw_fan.h"
#include "render/draw_fire_lantern.h"
#include "render/draw_fort_props.h"
#include "render/draw_harpoon.h"
#include "render/draw_hot_props.h"
#include "render/draw_halls_fairies.h"
#include "render/draw_halls_props.h"
#include "render/draw_sunlight_mirror.h"
#include "render/draw_miners.h"
#include "render/draw_pass_props.h"
#include "render/draw_barney.h"
#include "render/draw_pups.h"
#include "render/draw_reins.h"
#include "render/draw_snow_monkeys.h"
#include "render/draw_holly_shield.h"
#include "render/draw_miner_torch.h"
#include "render/draw_villagers.h"
#include "render/draw_wreck_props.h"
#include "render/draw_yoyo.h"

enum { G_FORT, G_PASS, G_WRECK, G_FALLS, G_ITEM, G_CAPTIVE, G_CATAPULT, G_CLOCK, G_DOOR, G_SPRINGS, G_HALLS, G_HALLS_FAIRY, G_BARNEY, GROUPS };

static const char *const k_fort[FORT_PROP_KIND_COUNT] = { "snowballs", "shovel", "bucket", "sled", "keep-out", "tally", "standard", "footprints", "dummy", "rack", "torch" };
static const char *const k_pass[PROP_KIND_COUNT] = { "skull", "ribcage", "femurs", "spine", "sword", "shield", "footprints", "drag", "bone-pile", "wreck",
                                                     "dead-tree", "banner", "shelter-rock", "lantern-post", "headstone", "grave-marker" };
static const char *const k_wreck[WPROP_KIND_COUNT] = { "coins", "goblet", "cutlass", "pistol", "sail", "rope", "cask", "map", "chest", "flag", "lantern", "bell", "cannon", "wheel" };
/* The Snow Queen's Halls' standing things (the hung ones and the mirrors on the wall are not floor props). */
static const struct { const char *name; HallsPropKind kind; int state; } k_halls[] = {
    { "candelabra", QPROP_CANDELABRA, 0 }, { "crystal-spikes", QPROP_SPIKES, 0 }, { "rose-petals", QPROP_PETALS, 0 }, { "shards", QPROP_SHARDS, 0 },
    { "dropped-mask", QPROP_MASK, 0 }, { "dropped-fan", QPROP_FAN, 0 }, { "dropped-glove", QPROP_GLOVE, 0 }, { "ice-swan", QPROP_SWAN, 0 },
    { "ice-angel", QPROP_ANGEL, 0 }, { "frozen-roses", QPROP_ROSES, 0 }, { "lever-off", QPROP_LEVER, 0 }, { "lever-on", QPROP_LEVER, 1 },
    { "socket-dark", QPROP_SOCKET, 0 }, { "socket-lit", QPROP_SOCKET, 1 }, { "crystal-coin", QPROP_COIN, 0 },
    { "balustrade", QPROP_BALUSTRADE, 0 },
};

static const char *const k_falls[FPROP_KIND_COUNT] = { "hut", "rack", "crates", "barrel", "lamp" };
static const char *const k_springs[HPROP_KIND_COUNT] = { "bucket", "ladle", "towels", "cairn", "footprints", "sign", "flag", "lantern", "spout", "pipe", "lever", "pine", "bamboo",
                                                         "bathhouse", "cave", "bun", "charm" };

static const char *const k_clock[CPROP_KIND_COUNT] = { "cogs", "spring", "screws", "sprocket", "oil-can", "wrench", "hammer", "spare-hand", "valve", "lever-box", "winding-key",
                                                      "mail-tube", "brass-panel", "great-bell", "cog-coin" };

typedef struct Named {
    const char *name, *painter;
    LevelTheme theme;
} Named;

static const Named k_items[] = {
    { "fire-lantern", "fire_lantern_item", LEVEL_THEME_CAVE }, { "cannon", "cannon_item", LEVEL_THEME_VILLAGE }, { "yoyo", "yoyo_item", LEVEL_THEME_WORKSHOP },
    { "winter-staff", "bell_item", LEVEL_THEME_PASS }, { "bow", "bow_item", LEVEL_THEME_WRECK }, { "harpoon", "harpoon_item", LEVEL_THEME_FALLS },
    { "torch", "torch_item", LEVEL_THEME_MINE }, { "shield", "shield_item", LEVEL_THEME_FORT }, { "whip", "reins_item", LEVEL_THEME_STABLES },
    { "boomerang", "boomerang_item", LEVEL_THEME_FOREST },
    { "chrono-watch", "chrono_watch_item", LEVEL_THEME_CLOCKTOWER },
    { "fan", "fan_item", LEVEL_THEME_HOTSPRINGS },
    { "sunlight-mirror", "sunlight_mirror_item", LEVEL_THEME_HALLS },
};
static const Named k_captives[] = {
    { "gingerbread-villager", "villager_at", LEVEL_THEME_VILLAGE }, { "elf", "elf_at", LEVEL_THEME_WORKSHOP }, { "calf", "calf_at", LEVEL_THEME_STABLES },
    { "deckhand", "deckhand_at", LEVEL_THEME_WRECK }, { "miner", "miner_at", LEVEL_THEME_MINE }, { "pup", "pup_at", LEVEL_THEME_FORT },
    { "clock-mouse", "mouse_at", LEVEL_THEME_CLOCKTOWER },
    { "snow-monkey", "snow_monkey_at", LEVEL_THEME_HOTSPRINGS },
};

#define LEN(a) ((int)(sizeof (a) / sizeof (a)[0]))
#define MAX_ENTRIES 128

static Entry g_entries[MAX_ENTRIES];
static int g_count;

static void add(const char *group, const char *name, LevelTheme theme, int painter, int kind)
{
    if (g_count < MAX_ENTRIES) {
        Entry *entry = &g_entries[g_count++];
        snprintf(entry->name, sizeof entry->name, "%s:%s", group, name);
        entry->theme = theme;
        entry->group = painter;
        entry->kind = kind;
    }
}

int catalogue_count(void)
{
    if (g_count == 0) {
        for (int i = 0; i < FORT_PROP_KIND_COUNT; i++) {
            add("fort", k_fort[i], LEVEL_THEME_FORT, G_FORT, i);
        }
        for (int i = 0; i < PROP_KIND_COUNT; i++) {
            add("pass", k_pass[i], LEVEL_THEME_PASS, G_PASS, i);
        }
        for (int i = 0; i < WPROP_KIND_COUNT; i++) {
            add("wreck", k_wreck[i], LEVEL_THEME_WRECK, G_WRECK, i);
        }
        for (int i = 0; i < FPROP_KIND_COUNT; i++) {
            add("falls", k_falls[i], LEVEL_THEME_FALLS, G_FALLS, i);
        }
        for (int i = 0; i < LEN(k_items); i++) {
            add("pickup", k_items[i].name, k_items[i].theme, G_ITEM, i);
        }
        for (int i = 0; i < LEN(k_captives); i++) {
            add("captive", k_captives[i].name, k_captives[i].theme, G_CAPTIVE, i);
        }
        add("fort", "catapult", LEVEL_THEME_FORT, G_CATAPULT, 0);
        for (int i = 0; i < CPROP_KIND_COUNT; i++) {
            add("clock", k_clock[i], LEVEL_THEME_CLOCKTOWER, G_CLOCK, i);
        }
        add("clock", "door-shut", LEVEL_THEME_CLOCKTOWER, G_DOOR, 0);
        add("clock", "door-open", LEVEL_THEME_CLOCKTOWER, G_DOOR, 2);
        for (int i = 0; i < HPROP_KIND_COUNT; i++) {
            add("springs", k_springs[i], LEVEL_THEME_HOTSPRINGS, G_SPRINGS, i);
        }
        for (int i = 0; i < LEN(k_halls); i++) {
            add("halls", k_halls[i].name, LEVEL_THEME_HALLS, G_HALLS, i);
        }
        add("captive", "barney", LEVEL_THEME_FORT, G_BARNEY, 0);
        add("captive", "snow-fairy", LEVEL_THEME_HALLS, G_HALLS_FAIRY, 0);
        add("captive", "snow-fairy-freed", LEVEL_THEME_HALLS, G_HALLS_FAIRY, 1);
    }
    return g_count;
}

const Entry *catalogue_entry(int index)
{
    return index >= 0 && index < catalogue_count() ? &g_entries[index] : NULL;
}

bool catalogue_covers(const char *painter)
{
    for (int i = 0; i < LEN(k_items); i++) {
        if (strcmp(k_items[i].painter, painter) == 0) {
            return true;
        }
    }
    for (int i = 0; i < LEN(k_captives); i++) {
        if (strcmp(k_captives[i].painter, painter) == 0) {
            return true;
        }
    }
    static const char *const k_others[] = { "fort_prop_at", "pass_prop_at", "wreck_prop_at", "falls_props", "catapult_at", "clock_prop_at", "hotsprings_prop_at", "halls_prop_at" };
    for (int i = 0; i < LEN(k_others); i++) {
        if (strcmp(k_others[i], painter) == 0) {
            return true;
        }
    }
    return false;
}

static void paint_item(Shot *shot, int kind, int sx)
{
    const SpriteSheet *s = &shot->sheet;
    SDL_Renderer *r = shot->renderer;
    FireLanternPickup item = { .active = true, .base = { (float)sx, FOE_FLOOR_Y } };
    switch (kind) {
    case 0: draw_fire_lantern_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 1: item.cannon = true; draw_cannon_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 2: item.yoyo = true; draw_yoyo_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 3: item.bell = true; draw_bell_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 4: item.bow = true; draw_bow_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 5: item.harpoon = true; draw_harpoon_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 6: item.torch = true; draw_torch_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 7: item.shield = true; draw_shield_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 8: item.reins = true; draw_reins_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 10: item.watch = true; draw_chrono_watch_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 11: item.fan = true; draw_fan_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    case 12: item.mirror = true; draw_sunlight_mirror_item(r, s, &item, 0, SHOT_W, 0.0f); break;
    default: {
        const BoomerangPickup boomerang = { .active = true, .base = item.base };
        draw_boomerang_item(r, s, &boomerang, 0, SHOT_W, 0.0f);
        break;
    }
    }
}

static void paint_entry(Shot *shot, const void *context)
{
    const Entry *entry = context;
    const SpriteSheet *s = &shot->sheet;
    SDL_Renderer *r = shot->renderer;
    const int sx = SHOT_W / 2, floor = (int)FOE_FLOOR_Y;
    const Villager captive = { .active = true, .feet = { (float)sx, FOE_FLOOR_Y } };
    switch (entry->group) {
    case G_FORT: draw_fort_prop_at(r, s, (FortPropKind)entry->kind, 0, sx, floor, 0.0f); break;
    case G_PASS: draw_pass_prop_at(r, s, (PassPropKind)entry->kind, 0, sx, floor, 0.0f, 0.0f); break;
    case G_WRECK: {
        const WreckProp prop = { .active = true, .kind = (WreckPropKind)entry->kind, .x = (float)sx, .y = FOE_FLOOR_Y };
        draw_wreck_prop_at(r, s, &prop, sx, floor, 0.0f);
        break;
    }
    case G_FALLS: {
        static Game game;                                   /* (the falls' painter reads the field: a game with that one prop) */
        memset(&game, 0, sizeof game);
        game.falls.present = true;
        (void)falls_props_add(&game.falls.props, (FallsPropKind)entry->kind, (float)sx, FOE_FLOOR_Y);
        draw_falls_props(r, s, &game, 0, SHOT_W, 0.0f);
        break;
    }
    case G_ITEM: paint_item(shot, entry->kind, sx); break;
    case G_CAPTIVE:
        switch (entry->kind) {
        case 0: draw_villager_at(r, &captive, sx, floor, 0.0f); break;
        case 1: draw_elf_at(r, &captive, sx, floor, 0.0f); break;
        case 2: draw_calf_at(r, &captive, sx, floor, 0.0f); break;
        case 3: draw_deckhand_at(r, &captive, sx, floor, 0.0f); break;
        case 4: draw_miner_at(r, s, &captive, sx, floor, 0.0f); break;
        case 5: draw_pup_at(r, villager_pose(&captive), sx, floor, 0.0f); break;
        case 6: draw_mouse_at(r, &captive, sx, floor, 0.0f); break;
        default: draw_snow_monkey_at(r, &captive, sx, floor, 0.0f); break;
        }
        break;
    case G_CLOCK: {
        const ClockProp prop = { .active = true, .kind = (ClockPropKind)entry->kind, .x = (float)sx, .floor_y = FOE_FLOOR_Y };
        draw_clock_prop_at(r, &prop, sx, floor, 0.0f);
        break;
    }
    case G_DOOR: draw_clock_door_at(r, entry->kind, sx, floor); break;
    case G_SPRINGS: {
        const HotProp prop = { .active = true, .kind = (HotPropKind)entry->kind, .x = (float)sx, .floor_y = FOE_FLOOR_Y };
        draw_hotsprings_prop_at(r, s, &prop, sx, floor, 0.0f);
        break;
    }
    case G_HALLS: draw_halls_prop_at(r, s, k_halls[entry->kind].kind, k_halls[entry->kind].state, sx, floor, 0.0f); break;
    case G_HALLS_FAIRY: draw_fairy_at(r, s, entry->kind, entry->kind != 0, sx, floor, 0.0f); break;
    case G_BARNEY: draw_barney_captive_at(r, s, sx, floor, 0.0f, 0.0f); break;
    default: draw_catapult_at(r, s, sx, floor, 0.0f, false, true); break;
    }
}

void catalogue_mask(Shot *shot, const Entry *entry, Mask *mask)
{
    shot_mask(shot, paint_entry, entry, mask);
}
