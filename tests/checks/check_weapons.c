/*
 * check_weapons.c - Every weapon of the lantern's slot is painted by its own painter and by no other, lying on the floor and in his hand. They all share one
 * pickup and one flag set on the player, so a painter that does not turn another's flag away paints two weapons on top of each other (the user, 2026-12-23:
 * "behind it, I saw the fire lantern... Bernie did NOT have it": the plain lantern's painter had never been told of the harpoon).
 * A new weapon gets a row in k_weapons: the check fails for a pickup of the catalogue that has none.
 */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "catalogue.h"
#include "checks.h"
#include "../foes.h"
#include "render/draw_bell_staff.h"
#include "render/draw_bow.h"
#include "render/draw_cannon.h"
#include "render/draw_chrono_watch.h"
#include "render/draw_fan.h"
#include "render/draw_fire_lantern.h"
#include "render/draw_harpoon.h"
#include "render/draw_holly_shield.h"
#include "render/draw_miner_torch.h"
#include "render/draw_reins.h"
#include "render/draw_sunlight_mirror.h"
#include "render/draw_yoyo.h"
#include "surface.h"

#define PLAIN ((size_t)-1)      /* the Fire Lantern itself: no flag set */

typedef void (*FloorPainter)(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time);
typedef void (*HeldPainter)(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game);

static void held_lantern(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_fire_lantern(r, s, &g->player, 0, 0.0f); }
static void held_cannon(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_cannon(r, s, &g->player, 0, 0.0f); }
static void held_yoyo(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_yoyo(r, s, g, 0, 0.0f); }
static void held_bell(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_bell(r, s, &g->player, 0, 0.0f); }
static void held_bow(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_bow(r, s, &g->player, 0, 0.0f); }
static void held_harpoon(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_harpoon(r, s, g, 0, 0.0f); }
static void held_torch(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_torch(r, s, &g->player, 0, 0.0f); }
static void held_shield(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_shield(r, s, &g->player, 0, 0.0f); }
static void held_reins(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_reins(r, s, &g->player, 0, 0.0f, false); }
static void held_watch(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_chrono_watch(r, s, &g->player, 0); }
static void held_fan(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_fan(r, s, g, 0, 0.0f); }
static void held_mirror(SDL_Renderer *r, const SpriteSheet *s, const Game *g) { draw_held_sunlight_mirror(r, s, g, 0, 0.0f); }

static const struct Weapon {
    const char *name;           /* as in the catalogue */
    size_t lying, carried;      /* its flag in FireLanternPickup and in Player */
    FloorPainter floor;
    HeldPainter held;
} k_weapons[] = {
    { "fire-lantern", PLAIN, PLAIN, draw_fire_lantern_item, held_lantern },
    { "cannon", offsetof(FireLanternPickup, cannon), offsetof(Player, lantern_is_cannon), draw_cannon_item, held_cannon },
    { "yoyo", offsetof(FireLanternPickup, yoyo), offsetof(Player, lantern_is_yoyo), draw_yoyo_item, held_yoyo },
    { "winter-staff", offsetof(FireLanternPickup, bell), offsetof(Player, lantern_is_bell), draw_bell_item, held_bell },
    { "bow", offsetof(FireLanternPickup, bow), offsetof(Player, lantern_is_bow), draw_bow_item, held_bow },
    { "harpoon", offsetof(FireLanternPickup, harpoon), offsetof(Player, lantern_is_harpoon), draw_harpoon_item, held_harpoon },
    { "torch", offsetof(FireLanternPickup, torch), offsetof(Player, lantern_is_torch), draw_torch_item, held_torch },
    { "shield", offsetof(FireLanternPickup, shield), offsetof(Player, lantern_is_shield), draw_shield_item, held_shield },
    { "whip", offsetof(FireLanternPickup, reins), offsetof(Player, lantern_is_reins), draw_reins_item, held_reins },
    { "chrono-watch", offsetof(FireLanternPickup, watch), offsetof(Player, lantern_is_watch), draw_chrono_watch_item, held_watch },
    { "fan", offsetof(FireLanternPickup, fan), offsetof(Player, lantern_is_fan), draw_fan_item, held_fan },
    { "sunlight-mirror", offsetof(FireLanternPickup, mirror), offsetof(Player, lantern_is_mirror), draw_sunlight_mirror_item, held_mirror },
};

#define WEAPONS ((int)(sizeof k_weapons / sizeof k_weapons[0]))

typedef struct Pair {
    int weapon, painter;        /* this weapon, asked of that weapon's painter */
} Pair;

static void paint_lying(Shot *shot, const void *context)
{
    const Pair *pair = context;
    FireLanternPickup item = { .active = true, .base = { SHOT_W / 2.0f, FOE_FLOOR_Y } };
    if (k_weapons[pair->weapon].lying != PLAIN) {
        *(bool *)((char *)&item + k_weapons[pair->weapon].lying) = true;
    }
    k_weapons[pair->painter].floor(shot->renderer, &shot->sheet, &item, 0, SHOT_W, 0.0f);
}

static void paint_carried(Shot *shot, const void *context)
{
    const Pair *pair = context;
    static Game game;
    memset(&game, 0, sizeof game);
    game.player.body = (Body){ .pos = { SHOT_W / 2.0f, FOE_FLOOR_Y - PLAYER_HEIGHT }, .size = { PLAYER_WIDTH, PLAYER_HEIGHT } };
    game.player.facing = FACING_RIGHT;
    game.player.has_lantern = true;
    if (k_weapons[pair->weapon].carried != PLAIN) {
        *(bool *)((char *)&game.player + k_weapons[pair->weapon].carried) = true;
    }
    k_weapons[pair->painter].held(shot->renderer, &shot->sheet, &game);
}

/* Paints `weapon` with every painter: its own must show it, every other must leave the picture bare. */
static void ask_of_every_painter(Shot *shot, int weapon, const char *where, PaintFn paint)
{
    static Mask mask;
    char others[128] = "painted too by:";
    bool alone = true, shown = false;
    for (int painter = 0; painter < WEAPONS; painter++) {
        const Pair pair = { weapon, painter };
        shot_mask(shot, paint, &pair, &mask);
        if (painter == weapon) {
            shown = !mask_empty(&mask);
        } else if (!mask_empty(&mask)) {
            alone = false;
            (void)snprintf(others + strlen(others), sizeof others - strlen(others), " %s", k_weapons[painter].name);
        }
    }
    char id[96];
    (void)snprintf(id, sizeof id, "weapon:%s:%s-drawn", k_weapons[weapon].name, where);
    check_rule(id, shown, "its own painter shows nothing");
    (void)snprintf(id, sizeof id, "weapon:%s:%s-alone", k_weapons[weapon].name, where);
    check_rule(id, alone, others);
}

/* Every pickup of the catalogue is asked (the boomerang has a pickup of its own, not the lantern's slot). */
static void check_none_is_left_out(void)
{
    for (int i = 0; i < catalogue_count(); i++) {
        const char *name = catalogue_entry(i)->name;
        if (strncmp(name, "pickup:", 7) != 0 || strcmp(name + 7, "boomerang") == 0) {
            continue;
        }
        bool asked = false;
        for (int w = 0; w < WEAPONS; w++) {
            asked = asked || strcmp(name + 7, k_weapons[w].name) == 0;
        }
        char id[96];
        (void)snprintf(id, sizeof id, "weapon:%s:asked", name + 7);
        check_rule(id, asked, "a weapon check_weapons.c does not ask: add its row to k_weapons");
    }
}

void check_weapons(void)
{
    check_none_is_left_out();
    static Shot shot;
    if (!shot_open(&shot)) {
        check_rule("weapon:renderer", false, SDL_GetError());
        return;
    }
    for (int i = 0; i < WEAPONS; i++) {
        ask_of_every_painter(&shot, i, "floor", paint_lying);
        ask_of_every_painter(&shot, i, "held", paint_carried);
    }
    shot_close(&shot);
}
