/*
 * sheet_finale.c - See sheet_finale.h. A sheet is a grid of cells; a cell is painted on a small canvas at game size and put on the page at 3x with its name under it.
 */
#include <stdio.h>

#include "npc/witch.h"
#include "core/config.h"
#include "core/tuning.h"
#include "player/player_frames.h"
#include "render/backdrop_catacombs.h"
#include "render/backdrop_cemetery.h"
#include "render/backdrop_flight.h"
#include "render/draw_reindeer.h"
#include "render/draw_sleigh.h"
#include "render/draw_sleigh_scene.h"
#include "render/draw_crows.h"
#include "render/draw_ghost.h"
#include "render/draw_tombs.h"
#include "render/draw_wanderers.h"
#include "render/draw_zombie.h"
#include "render/draw_cage.h"
#include "render/draw_dark_hole.h"
#include "render/draw_dedication.h"
#include "render/draw_hex.h"
#include "render/draw_the_end.h"
#include "render/draw_crypt_props.h"
#include "render/draw_darkness.h"
#include "render/sprite_claire.h"
#include "render/draw_santa.h"
#include "render/draw_util.h"
#include "render/draw_witch.h"
#include "render/draw_witch_rig.h"
#include "render/text.h"
#include "sheet_finale.h"

#define SCALE 3
#define SCREEN_W_WIDE 398
#define PAGE_W 1800
#define PAGE_H 4800
#define PAD 12
#define LABEL_H 18

typedef void (*CellFn)(SDL_Renderer *renderer, int w, int h, int arg);

static SpriteSheet g_sprites;      /* the game's own tiles, Bernie and Claire, for the scenes */

typedef struct Sheet {
    SDL_Surface *page;
    SDL_Renderer *renderer;
    int x, y, row_h;
} Sheet;

static bool sheet_open(Sheet *sheet)
{
    *sheet = (Sheet){ 0 };
    sheet->page = SDL_CreateRGBSurfaceWithFormat(0, PAGE_W, PAGE_H, 32, SDL_PIXELFORMAT_ARGB8888);
    sheet->renderer = sheet->page != NULL ? SDL_CreateSoftwareRenderer(sheet->page) : NULL;
    if (sheet->renderer == NULL) {
        SDL_FreeSurface(sheet->page);
        return false;
    }
    SDL_SetRenderDrawColor(sheet->renderer, 56, 60, 72, 255);
    SDL_RenderClear(sheet->renderer);
    sheet->x = PAD;
    sheet->y = PAD;
    return true;
}

static void sheet_row(Sheet *sheet, const char *title)
{
    const TextStyle style = text_style_plain(0x101018, 0xffd860, 0xffffff);
    sheet->y += sheet->row_h + PAD;
    text_draw(sheet->renderer, title, PAD, sheet->y, 2, &style);
    sheet->y += LABEL_H + PAD;
    sheet->x = PAD;
    sheet->row_h = 0;
}

static void sheet_cell(Sheet *sheet, const char *label, int w, int h, CellFn paint, int arg)
{
    SDL_Surface *cell = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *renderer = cell != NULL ? SDL_CreateSoftwareRenderer(cell) : NULL;
    if (renderer == NULL) {
        SDL_FreeSurface(cell);
        return;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    g_sprites = (SpriteSheet){ 0 };
    const bool sprites = sprites_create(&g_sprites, renderer, SCREEN_W_WIDE);
    paint(renderer, w, h, arg);
    SDL_RenderFlush(renderer);
    if (sheet->x + w * SCALE + PAD > PAGE_W) {
        sheet->x = PAD;
        sheet->y += sheet->row_h + PAD;
        sheet->row_h = 0;
    }
    SDL_Rect to = { sheet->x, sheet->y, w * SCALE, h * SCALE };
    SDL_RenderFlush(sheet->renderer);
    SDL_BlitScaled(cell, NULL, sheet->page, &to);
    const TextStyle style = text_style_plain(0x101018, 0xffffff, 0xffffff);
    text_draw(sheet->renderer, label, sheet->x, sheet->y + h * SCALE + 3, 2, &style);
    sheet->x += w * SCALE + PAD;
    const int tall = h * SCALE + LABEL_H + 4;
    sheet->row_h = tall > sheet->row_h ? tall : sheet->row_h;
    if (sprites) {
        sprites_destroy(&g_sprites);
    }
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(cell);
}

static bool sheet_save(Sheet *sheet, const char *dir, const char *name)
{
    SDL_RenderFlush(sheet->renderer);
    const int used = sheet->y + sheet->row_h + PAD;
    SDL_Surface *crop = SDL_CreateRGBSurfaceWithFormatFrom(sheet->page->pixels, PAGE_W, used < PAGE_H ? used : PAGE_H, 32, sheet->page->pitch, SDL_PIXELFORMAT_ARGB8888);
    char path[320];
    snprintf(path, sizeof path, "%s/%s.bmp", dir, name);
    const bool saved = crop != NULL && SDL_SaveBMP(crop, path) == 0;
    SDL_FreeSurface(crop);
    SDL_DestroyRenderer(sheet->renderer);
    SDL_FreeSurface(sheet->page);
    if (saved) {
        printf("art sheet: %s\n", path);
    }
    return saved;
}

static void block(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    for (int row = 0; row < h; row++) {
        fill_row(renderer, x, y + row, w, rgb);
    }
}

/* Half a cell of pale sky and half of night, so a figure is judged against both. */
static void grounds(SDL_Renderer *renderer, int w, int h)
{
    block(renderer, 0x9cc4ee, 0, 0, w / 2, h);
    block(renderer, 0x1a1636, w / 2, 0, w - w / 2, h);
}

/* ---- the witch ---------------------------------------------------------------------------- */

static void old_witch(SDL_Renderer *renderer, int w, int h, int arg)
{
    grounds(renderer, w, h);
    Witch witch = { .started = true, .time = 1.0f, .pos = { (float)w / 2.0f + 6.0f, (float)h / 2.0f + 8.0f }, .scale = 1.0f, .heading = 3.14159f };
    witch.laugh = arg != 0 ? 1.0f : 0.0f;
    witch.ha = arg != 0 ? 0.7f : 0.0f;
    draw_witch(renderer, &witch);
}

static const struct { const char *name; float t, clock; } k_witch[WITCH_ACT_COUNT] = {
    [WITCH_ACT_FLY] = { "flying", 1.0f, 0.4f },      [WITCH_ACT_CACKLE] = { "cackle", 1.0f, 0.62f }, [WITCH_ACT_CAST] = { "casting", 1.0f, 0.3f },
    [WITCH_ACT_HURL] = { "hex!", 0.2f, 0.5f },       [WITCH_ACT_SWOOP] = { "swoop", 1.0f, 0.2f },     [WITCH_ACT_HURT] = { "hurt", 0.25f, 0.1f },
    [WITCH_ACT_GLARE] = { "furious", 1.0f, 0.05f },  [WITCH_ACT_FLEE] = { "flees", 1.0f, 0.7f },     [WITCH_ACT_FALLEN] = { "gives up", 1.0f, 0.3f },
};

static void new_witch(SDL_Renderer *renderer, int w, int h, int act)
{
    grounds(renderer, w, h);
    const WitchRig rig = { .act = (WitchAct)act, .t = k_witch[act].t, .clock = k_witch[act].clock };
    const int y = act == WITCH_ACT_FALLEN ? h - 8 : h / 2 + 18;
    draw_witch_rig(renderer, &rig, w / 2 + 2, y, (ToonStance){ 1, 1.0f, 1.0f, 0.0f });
}

static bool witch_sheet(const char *dir)
{
    Sheet sheet;
    if (!sheet_open(&sheet)) {
        return false;
    }
    sheet_row(&sheet, "OLD (AURORA RIDGE TODAY)");
    sheet_cell(&sheet, "flying", 112, 96, old_witch, 0);
    sheet_cell(&sheet, "laughing", 112, 96, old_witch, 1);
    sheet_row(&sheet, "NEW - THE SAME SPRITE IN BOTH PLACES");
    for (int act = 0; act < WITCH_ACT_COUNT; act++) {
        sheet_cell(&sheet, k_witch[act].name, 112, 96, new_witch, act);
    }
    return sheet_save(&sheet, dir, "finale-witch");
}

/* ---- Santa and the cage ------------------------------------------------------------------- */

static const struct { const char *name; float t, clock; } k_santa[SANTA_ACT_COUNT] = {
    [SANTA_ACT_WEARY] = { "under the spell", 1.0f, 0.3f }, [SANTA_ACT_WAKE] = { "he sees them", 1.0f, 0.3f }, [SANTA_ACT_STAND] = { "standing", 1.0f, 0.5f },
    [SANTA_ACT_TALK] = { "talking", 1.0f, 0.42f },         [SANTA_ACT_WARN] = { "a warning", 1.0f, 0.2f },     [SANTA_ACT_JOLLY] = { "ho ho ho", 1.0f, 0.2f },
    [SANTA_ACT_RUN] = { "running", 1.0f, 0.13f },          [SANTA_ACT_WAVE] = { "waving", 1.0f, 0.18f },       [SANTA_ACT_REINS] = { "at the reins", 1.0f, 0.3f },
};

static const ToonStance k_right = { 1, 1.0f, 1.0f, 0.0f };

static void santa_cell(SDL_Renderer *renderer, int w, int h, int act)
{
    grounds(renderer, w, h);
    const SantaRig rig = { (SantaAct)act, k_santa[act].t, k_santa[act].clock };
    draw_santa(renderer, &rig, w / 2, h - 6, k_right);
}

static void cage_cell(SDL_Renderer *renderer, int w, int h, int arg)
{
    grounds(renderer, w, h);
    const float broken = arg == 2 ? 1.0f : 0.0f;
    const SantaRig rig = { arg == 0 ? SANTA_ACT_WEARY : arg == 1 ? SANTA_ACT_TALK : SANTA_ACT_JOLLY, 1.0f, 0.42f };
    const int x = w / 2 - (arg == 2 ? 12 : 0), y = h - 10;
    draw_cage_back(renderer, x, y, broken, 0);
    draw_santa(renderer, &rig, x - 4, y - 3, k_right);
    draw_cage_front(renderer, x, y, broken, 0.8f, 0);
}

static bool santa_sheet(const char *dir)
{
    Sheet sheet;
    if (!sheet_open(&sheet)) {
        return false;
    }
    sheet_row(&sheet, "SANTA CLAUS");
    for (int act = 0; act < SANTA_ACT_COUNT; act++) {
        sheet_cell(&sheet, k_santa[act].name, 80, 72, santa_cell, act);
    }
    sheet_row(&sheet, "THE WITCH'S CAGE");
    sheet_cell(&sheet, "locked", 96, 100, cage_cell, 0);
    sheet_cell(&sheet, "asking for help", 96, 100, cage_cell, 1);
    sheet_cell(&sheet, "burst open", 130, 100, cage_cell, 2);
    return sheet_save(&sheet, dir, "finale-santa");
}

/* ---- the places --------------------------------------------------------------------------- */

#define SCENE_W 398
#define SCENE_H SCREEN_H
#define GROUND (SCENE_H - 32)

/* Bernie or Claire standing with their feet at (x, floor). */
static void child(SDL_Renderer *renderer, bool claire, PlayerFrame frame, int x, int floor, bool left)
{
    const SpriteId id = claire ? claire_sprite_for(frame) : (SpriteId)((int)SPRITE_PLAYER_0 + (int)frame);
    const SDL_Rect src = g_sprites.rects[id];
    draw_sprite(renderer, &g_sprites, id, x - src.w / 2, floor - src.h, left);
}

static void floor_tiles(SDL_Renderer *renderer, SpriteId top, SpriteId deep, int w, int camera, int gap_from, int gap_to)
{
    for (int col = camera / 16; col * 16 - camera < w; col++) {
        for (int row = 0; row < 2; row++) {
            if (col >= gap_from && col < gap_to) {
                continue;
            }
            const int edges = (col == gap_to ? TILE_EDGE_LEFT : 0) | (col == gap_from - 1 ? TILE_EDGE_RIGHT : 0);
            const int look = (col * 7 + row * 3) % 3;
            draw_sprite(renderer, &g_sprites, (SpriteId)((int)(row == 0 ? top : deep) + look * 4 + edges), col * 16 - camera, GROUND + row * 16, false);
        }
    }
}

static void catacomb_scene(SDL_Renderer *renderer, int w, int h, int arg)
{
    (void)h;
    const bool chamber = arg != 0;
    const int camera = chamber ? 0 : 300;
    draw_catacomb_backdrop(renderer, camera, w, 1.3f, chamber ? w / 2 : CATACOMB_NO_ARCH);
    if (chamber) {
        draw_secret_passage(renderer, w - 34, GROUND, arg == 2 ? 1.0f : 0.0f, 2.0f);
    }
    floor_tiles(renderer, SPRITE_CATACOMB_FLOOR_0, SPRITE_CATACOMB_DEEP_0, w, camera, chamber ? 99999 : 34, chamber ? 99999 : 37);
    MineLight lights[8];
    int n = 0;
    if (!chamber) {
        for (int i = 0; i < 3; i++) {                               /* a ledge of the same stone to climb */
            draw_sprite(renderer, &g_sprites, (SpriteId)((int)SPRITE_CATACOMB_FLOOR_0 + i * 4 + (i == 0 ? (int)TILE_EDGE_LEFT : i == 2 ? (int)TILE_EDGE_RIGHT : 0)), 262 + i * 16, GROUND - 48, false);
        }
        draw_floor_skull(renderer, 92, GROUND, 1);
        child(renderer, true, PF_IDLE_0, 168, GROUND, false);
        child(renderer, false, PF_WALK_2, 196, GROUND, false);
        lights[n++] = (MineLight){ 196.0f, (float)GROUND - 14.0f, 82.0f, 0.35f, 1.0f };        /* all the light they have is their own */
        lights[n++] = (MineLight){ 168.0f, (float)GROUND - 14.0f, 46.0f, 0.3f, 0.85f };
        draw_darkness(renderer, lights, n, w, 244, DARKNESS_RGB);
        return;
    }
    const bool freed = arg == 2;
    static const int k_torch[4] = { 44, 112, 286, 354 };
    for (int i = 0; i < 4; i++) {
        if (i == 3 && freed) {
            continue;
        }
        draw_pole_torch(renderer, k_torch[i], GROUND, 1.7f, i);
        lights[n++] = (MineLight){ (float)k_torch[i], (float)(GROUND - TORCH_FLAME_UP), 74.0f, 0.25f, 0.92f };
    }
    draw_floor_skull(renderer, 24, GROUND, 0);
    draw_floor_skull(renderer, 298, GROUND, 2);
    draw_floor_skull(renderer, 160, GROUND, 1);
    const int cage = w / 2 + 12;
    const SantaRig santa = { freed ? SANTA_ACT_TALK : SANTA_ACT_WEARY, 1.0f, 0.42f };
    draw_cage_back(renderer, cage, GROUND, freed ? 1.0f : 0.0f, 0);
    if (!freed) {
        draw_santa(renderer, &santa, cage - 4, GROUND - 3, k_right);
    }
    draw_cage_front(renderer, cage, GROUND, freed ? 1.0f : 0.0f, 0.8f, 0);
    if (freed) {
        draw_santa(renderer, &santa, cage - 62, GROUND, (ToonStance){ -1, 1.0f, 1.0f, 0.0f });
    }
    child(renderer, true, PF_IDLE_0, freed ? 62 : 104, GROUND, false);
    child(renderer, false, PF_IDLE_0, freed ? 88 : 134, GROUND, false);
    lights[n++] = (MineLight){ (float)(freed ? cage - 62 : cage), (float)GROUND - 30.0f, 66.0f, 0.4f, 0.95f };
    lights[n++] = (MineLight){ freed ? 80.0f : 122.0f, (float)GROUND - 14.0f, 50.0f, 0.3f, 0.9f };
    if (freed) {
        lights[n++] = (MineLight){ (float)(w - 34), (float)GROUND - 24.0f, 60.0f, 0.3f, 1.0f };
    }
    draw_darkness(renderer, lights, n, w, 225, DARKNESS_RGB);
}

static void hole_scene(SDL_Renderer *renderer, int w, int h, int arg)
{
    (void)h;
    (void)arg;
    backdrop_halls_draw(renderer, &g_sprites.halls_backdrop, &g_sprites.lighting, 160, 2.0f);
    draw_dark_hole(renderer, 208, GROUND, 96, 1.4f);
    for (int col = 0; col * 16 < w; col++) {
        for (int row = 0; row < 2; row++) {
            if (col >= 13 && col < 19) {
                continue;
            }
            const int edges = (col == 19 ? TILE_EDGE_LEFT : 0) | (col == 12 ? TILE_EDGE_RIGHT : 0);
            draw_sprite(renderer, &g_sprites, (SpriteId)((int)(row == 0 ? SPRITE_HALLS_FLOOR_0 : SPRITE_HALLS_DEEP_0) + (col % 2) * 4 + edges), col * 16, GROUND + row * 16, false);
        }
    }
    child(renderer, false, PF_JUMP_FALL_0, 250, GROUND - 6, false);
    child(renderer, true, PF_JUMP_FALL_1, 226, GROUND - 26, false);
}

/* Her entrance, and the fight: the same chamber, the torches lit, Santa looking on from the cage. */
static void chamber_fight(SDL_Renderer *renderer, int w, int h, int arg)
{
    (void)h;
    const bool fight = arg != 0;
    draw_catacomb_backdrop(renderer, 0, w, 2.3f, w / 2);
    floor_tiles(renderer, SPRITE_CATACOMB_FLOOR_0, SPRITE_CATACOMB_DEEP_0, w, 0, 99999, 99999);
    static const int k_torch[4] = { 44, 112, 286, 354 };
    MineLight lights[10];
    int n = 0;
    for (int i = 0; i < 4; i++) {
        draw_pole_torch(renderer, k_torch[i], GROUND, 2.4f, i);
        lights[n++] = (MineLight){ (float)k_torch[i], (float)(GROUND - TORCH_FLAME_UP), 82.0f, 0.3f, 0.95f };
    }
    const int cage = w / 2 + 12;
    const SantaRig santa = { SANTA_ACT_STAND, 1.0f, 0.5f };
    draw_cage_back(renderer, cage, GROUND, 0.0f, 0);
    draw_santa(renderer, &santa, cage - 4, GROUND - 3, (ToonStance){ -1, 1.0f, 1.0f, 0.0f });
    draw_cage_front(renderer, cage, GROUND, 0.0f, 1.3f, 0);
    draw_floor_skull(renderer, 24, GROUND, 0);
    draw_floor_skull(renderer, 298, GROUND, 2);
    const int wx = fight ? 278 : 306, wy = fight ? 130 : 78;
    const WitchRig witch = { .act = fight ? WITCH_ACT_HURL : WITCH_ACT_CACKLE, .t = 0.5f, .clock = 0.62f };
    draw_witch_rig(renderer, &witch, wx, wy, (ToonStance){ -1, 1.0f, 1.0f, 0.0f });
    child(renderer, true, PF_IDLE_0, 62, GROUND, false);
    child(renderer, false, fight ? PF_JUMP_APEX : PF_IDLE_0, fight ? 150 : 100, fight ? GROUND - 40 : GROUND, false);
    if (fight) {
        draw_hex(renderer, 214, 146, 2.85f, 0.4f);
        draw_hex(renderer, 108, GROUND - 14, 3.14f, 0.9f);
        draw_floor_skull(renderer, 190, 70, 1);                      /* shaken loose from the arch */
        draw_floor_skull(renderer, 76, 112, 1);
        lights[n++] = (MineLight){ 214.0f, 146.0f, 34.0f, 0.3f, 0.9f };
        lights[n++] = (MineLight){ 108.0f, (float)GROUND - 14.0f, 34.0f, 0.3f, 0.9f };
    }
    lights[n++] = (MineLight){ (float)cage, (float)GROUND - 30.0f, 48.0f, 0.35f, 0.75f };
    lights[n++] = (MineLight){ (float)wx - 10.0f, (float)wy - 14.0f, 62.0f, 0.45f, 1.0f };
    lights[n++] = (MineLight){ fight ? 150.0f : 90.0f, (float)GROUND - 30.0f, 50.0f, 0.35f, 0.9f };
    draw_darkness(renderer, lights, n, w, 215, DARKNESS_RGB);
}

static bool catacomb_sheet(const char *dir)
{
    Sheet sheet;
    if (!sheet_open(&sheet)) {
        return false;
    }
    sheet_row(&sheet, "THE END OF THE SNOW QUEEN'S HALLS: THE DARK HOLE");
    sheet_cell(&sheet, "down they go", SCENE_W, SCENE_H, hole_scene, 0);
    sheet_row(&sheet, "THE CATACOMBS - AS PLAYED (398 x 224, AT 3X)");
    sheet_cell(&sheet, "only their own light", SCENE_W, SCENE_H, catacomb_scene, 0);
    sheet_row(&sheet, "THE SECRET CHAMBER");
    sheet_cell(&sheet, "santa, under the spell", SCENE_W, SCENE_H, catacomb_scene, 1);
    sheet_row(&sheet, "SHE COMES IN LAUGHING, AND THE FIRST FIGHT");
    sheet_cell(&sheet, "the witch arrives", SCENE_W, SCENE_H, chamber_fight, 0);
    sheet_cell(&sheet, "hexes and falling skulls", SCENE_W, SCENE_H, chamber_fight, 1);
    sheet_row(&sheet, "AFTER: FREE, AND THE SECRET PASSAGE OPEN");
    sheet_cell(&sheet, "the way out", SCENE_W, SCENE_H, catacomb_scene, 2);
    return sheet_save(&sheet, dir, "finale-catacombs");
}

/* ---- the Cold Cemetery -------------------------------------------------------------------- */

static void crow(SDL_Renderer *renderer, int x, int y, bool flying, int facing)
{
    Crow bird = { .active = true, .facing = facing };
    bird.state = flying ? CROW_FLYING : CROW_PERCHED;
    bird.flap = 0.13f;
    bird.timer = 0.5f;
    draw_crow_at(renderer, &bird, x, y);
}

static void skeleton(SDL_Renderer *renderer, int x, int y, int facing)
{
    Wanderer bones = { .active = true, .facing = facing, .walk_distance = 9.0f, .timer = 9.0f };
    bones.state = WANDERER_WALKING;
    draw_wanderer_at(renderer, &bones, x, y);
}

static void zombie_cell(SDL_Renderer *renderer, int w, int h, int stage)
{
    static const float k_rise[4] = { 0.05f, 0.2f, 0.65f, 1.0f };
    grounds(renderer, w, h);
    const ZombieRig rig = { k_rise[stage < 4 ? stage : 3], stage == 4 ? 4.3f : 1.2f, 0.4f, false };
    block(renderer, 0x241a2c, 0, h - 10, w, 10);
    draw_zombie(renderer, &rig, w / 2 + 4, h - 10, 1);
}

static void ghost_cell(SDL_Renderer *renderer, int w, int h, int lunge)
{
    grounds(renderer, w, h);
    const GhostRig rig = { 0.45f, (float)lunge };
    draw_ghost(renderer, &rig, w / 2 + 2, h / 2 + 2, 1);
}

static void tomb_cell(SDL_Renderer *renderer, int w, int h, int kind)
{
    grounds(renderer, w, h);
    draw_tomb(renderer, (TombKind)kind, w / 2, h - 4);
}

static void cemetery_scene(SDL_Renderer *renderer, int w, int h, int arg)
{
    (void)h;
    const bool boss = arg != 0;
    const int camera = boss ? 640 : 180;
    draw_cemetery_backdrop(renderer, camera, w, 2.0f);
    draw_dead_tree(renderer, 52, GROUND, 0);
    draw_railing(renderer, 84, GROUND, 92);
    if (!boss) {
        draw_mausoleum(renderer, 318, GROUND, 1.0f);
        draw_tomb(renderer, TOMB_ROUNDED, 112, GROUND);
        draw_tomb(renderer, TOMB_CROSS, 148, GROUND);
        draw_tomb(renderer, TOMB_LEANING, 222, GROUND);
        draw_tomb(renderer, TOMB_BONES, 254, GROUND);
    } else {
        draw_dead_tree(renderer, 356, GROUND, 1);
        draw_tomb(renderer, TOMB_ANGEL, 40, GROUND);
        draw_tomb(renderer, TOMB_OBELISK, 122, GROUND);
        draw_tomb(renderer, TOMB_BROKEN, 196, GROUND);
        draw_tomb(renderer, TOMB_ROUNDED, 318, GROUND);
    }
    floor_tiles(renderer, SPRITE_CEMETERY_GROUND_0, SPRITE_CEMETERY_DEEP_0, w, camera, 99999, 99999);
    draw_grave_fog(renderer, camera, w, 2.0f, 0.7f);                     /* some behind them... */
    if (!boss) {
        child(renderer, true, PF_IDLE_0, 66, GROUND, false);
        child(renderer, false, PF_WALK_2, 92, GROUND, false);
        const ZombieRig crawling = { 1.0f, 1.2f, 0.4f, false }, rising = { 0.4f, 0.0f, 0.4f, false };
        draw_zombie(renderer, &crawling, 190, GROUND, -1);
        draw_zombie(renderer, &rising, 136, GROUND, -1);
        const GhostRig drifting = { 0.45f, 0.0f };
        draw_ghost(renderer, &drifting, 258, GROUND - 62, -1);
        crow(renderer, 148, GROUND - 31, false, -1);
        crow(renderer, 214, GROUND - 92, true, -1);
    } else {
        child(renderer, true, PF_IDLE_0, 92, GROUND, false);
        child(renderer, false, PF_SNOW_THROW, 122 + 24, GROUND, false);
        skeleton(renderer, 232, GROUND, -1);
        const ZombieRig crawling = { 1.0f, 3.0f, 0.4f, false }, rising = { 0.75f, 0.0f, 0.4f, false };
        draw_zombie(renderer, &crawling, 290, GROUND, -1);
        draw_zombie(renderer, &rising, 44, GROUND, 1);
        const WitchRig witch = { .act = WITCH_ACT_CAST, .t = 1.0f, .clock = 0.3f };
        draw_witch_rig(renderer, &witch, 292, 92, (ToonStance){ -1, 1.0f, 1.0f, 0.0f });
    }
    draw_grave_fog(renderer, camera + 97, w, 3.0f, 0.45f);               /* ...and a thinner drift across their ankles */
}

static bool cemetery_sheet(const char *dir)
{
    Sheet sheet;
    if (!sheet_open(&sheet)) {
        return false;
    }
    sheet_row(&sheet, "THE COLD CEMETERY - AS PLAYED");
    sheet_cell(&sheet, "walking in: crows, a ghost, zombies out of the ground", SCENE_W, SCENE_H, cemetery_scene, 0);
    sheet_row(&sheet, "THE LAST FIGHT");
    sheet_cell(&sheet, "she raises skeletons and zombies", SCENE_W, SCENE_H, cemetery_scene, 1);
    sheet_row(&sheet, "GRAVE CRAWLER (NEW) - HOW IT COMES UP");
    static const char *const k_up[5] = { "earth heaves", "a hand", "clawing out", "crawling", "the other arm" };
    for (int i = 0; i < 5; i++) {
        sheet_cell(&sheet, k_up[i], 80, 56, zombie_cell, i);
    }
    sheet_row(&sheet, "GHOST (NEW)");
    sheet_cell(&sheet, "drifting", 72, 56, ghost_cell, 0);
    sheet_cell(&sheet, "lunging", 72, 56, ghost_cell, 1);
    sheet_row(&sheet, "TOMBS");
    static const char *const k_tomb[TOMB_KINDS] = { "headstone", "cross", "obelisk", "broken", "leaning", "angel", "bones" };
    for (int i = 0; i < TOMB_KINDS; i++) {
        sheet_cell(&sheet, k_tomb[i], 52, 52, tomb_cell, i);
    }
    return sheet_save(&sheet, dir, "finale-cemetery");
}

/* ---- the ride ----------------------------------------------------------------------------- */

/* The whole team: the reins, the nine reindeer, the sleigh and everyone in it. */
static void ride(SDL_Renderer *renderer, int x, int y, float t, bool throwing)
{
    draw_sleigh_team(renderer, x, y, false, t, SCENE_W);
    draw_sleigh_back(renderer, x, y, t);
    const int floor = y - SLEIGH_FLOOR;
    child(renderer, true, throwing ? PF_SNOW_WIND : PF_IDLE_0, x + 3, floor - (int)SLEIGH_CLAIRE_UP, false);
    child(renderer, false, throwing ? PF_SNOW_THROW : PF_IDLE_0, x - 14, floor, false);
    const SantaRig santa = { SANTA_ACT_REINS, 1.0f, t };
    draw_santa(renderer, &santa, x + 27, y - 14, k_right);
    draw_sleigh_front(renderer, x, y, t);
}

static void ride_scene(SDL_Renderer *renderer, int w, int h, int arg)
{
    (void)h;
    (void)arg;
    draw_flight_backdrop(renderer, 240, w, 1.6f);
    ride(renderer, 108, 128, 1.6f, true);
    static const struct { int x, y, look; float spin; } k_gift[5] = { { 96, 76, 0, 0.5f }, { 66, 92, 1, 1.4f }, { 42, 122, 2, 2.3f }, { 28, 160, 3, 0.9f }, { 22, 194, 4, 1.9f } };
    for (int i = 0; i < 5; i++) {
        draw_gift(renderer, k_gift[i].x, k_gift[i].y, k_gift[i].look, k_gift[i].spin);
        for (int k = 1; k < 5; k++) {                                /* each leaves a thread of stardust */
            fill_square(renderer, k < 3 ? 0xfff4b0 : 0x8cc8ff, k_gift[i].x + k * 4, k_gift[i].y - k * 5, k < 2 ? 2 : 1);
        }
    }
    draw_gift(renderer, 79, 90, 2, -0.3f);                           /* one in her raised hand */
}

/* One reindeer: eight moments of its stride, or (arg >= 8) standing. */
static void deer_cell(SDL_Renderer *renderer, int w, int h, int arg)
{
    static const float k_idle[3] = { 0.4f, 3.31f, 4.95f };            /* looking about, blinking, pawing */
    const ReindeerRig rig = { arg >= 8, (float)(arg % 8) / 8.0f, arg >= 8 ? k_idle[(arg - 8) % 3] : 1.0f, false, false };
    draw_reindeer(renderer, &rig, w / 2 - 4, h - 6);
}

static bool ride_sheet(const char *dir)
{
    Sheet sheet;
    if (!sheet_open(&sheet)) {
        return false;
    }
    sheet_row(&sheet, "THE SLEIGH RIDE - AS PLAYED");
    sheet_cell(&sheet, "throwing everyone their presents", SCENE_W, SCENE_H, ride_scene, 0);
    sheet_row(&sheet, "REINDEER (NEW) - THE GALLOP");
    for (int i = 0; i < 8; i++) {
        sheet_cell(&sheet, "stride", 72, 64, deer_cell, i);
    }
    sheet_row(&sheet, "REINDEER (NEW) - STANDING");
    static const char *const k_idle[3] = { "waiting", "a blink", "pawing" };
    for (int i = 0; i < 3; i++) {
        sheet_cell(&sheet, k_idle[i], 72, 64, deer_cell, 8 + i);
    }
    return sheet_save(&sheet, dir, "finale-sleigh");
}

/* ---- the end ------------------------------------------------------------------------------ */

static void the_end_scene(SDL_Renderer *renderer, int w, int h, int arg)
{
    (void)h;
    static const float k_at[3] = { 1.5f, 3.2f, 6.5f };
    draw_flight_backdrop(renderer, 400, w, k_at[arg]);
    draw_the_end(renderer, w, k_at[arg]);
}

static void dedication_scene(SDL_Renderer *renderer, int w, int h, int arg)
{
    (void)arg;
    block(renderer, 0x000000, 0, 0, w, h);
    draw_dedication(renderer, w, 1.0f);
}

static bool ending_sheet(const char *dir)
{
    Sheet sheet;
    if (!sheet_open(&sheet)) {
        return false;
    }
    sheet_row(&sheet, "THE END - WRITTEN BY A COMET OF STARDUST");
    sheet_cell(&sheet, "1.5 seconds in", SCENE_W, SCENE_H, the_end_scene, 0);
    sheet_cell(&sheet, "3 seconds in", SCENE_W, SCENE_H, the_end_scene, 1);
    sheet_cell(&sheet, "written: lights, snow and fireworks", SCENE_W, SCENE_H, the_end_scene, 2);
    sheet_row(&sheet, "THEN BLACK, AND YOUR WORDS");
    sheet_cell(&sheet, "the dedication", SCENE_W, SCENE_H, dedication_scene, 0);
    return sheet_save(&sheet, dir, "finale-ending");
}

bool draw_finale_sheets(const char *dir)
{
    return witch_sheet(dir) && santa_sheet(dir) && catacomb_sheet(dir) && cemetery_sheet(dir) && ride_sheet(dir) && ending_sheet(dir);
}
