#include "render/draw_halls_balustrade.h"
/*
 * halls_shots.h - The pictures of the Snow Queen's Halls for render_shots.c (included there: it needs its Canvas and Scene). Art round: the three scenes are hand-laid rooms (there is no level
 * generator yet), one for each of the Grand Entrance Hall, the Hall of Mirrors and the Chandelier Gallery, drawn by the game's own render path; then every creature frame and every set piece.
 *   build/render-shots DIR halls
 */
#ifndef BERNIE_HALLS_SHOTS_H
#define BERNIE_HALLS_SHOTS_H

#include "render/draw_halls_beams.h"

#define HALLS_ROWS   14
#define HALLS_COLS   40
#define HALLS_FLOOR  11         /* the floor's row */
#define HALLS_FY     ((float)(HALLS_FLOOR * TILE_SIZE))

static void halls_tiles(TileMap *map, int col0, int col1, int row0, int row1, TileType type)
{
    for (int col = col0; col <= col1; col++) {
        for (int row = row0; row <= row1; row++) {
            tilemap_set(map, col, row, type);
        }
    }
}

static HallsProp *halls_put(Game *g, HallsPropKind kind, float x, float y)
{
    static HallsProp spare;
    HallsProp *p = halls_props_add(&g->halls.props, kind, x, y);
    return p != NULL ? p : &spare;
}

static Courtier *halls_courtier(Game *g, float x, float y, int facing, int variant, CourtierState state, float timer, float walk)
{
    static Courtier spare;
    if (!courtiers_add(&g->halls.courtiers, (Vec2){ x, y }, (Facing)facing, 1u)) {
        return &spare;
    }
    int i = 0;
    while (i + 1 < MAX_COURTIERS && g->halls.courtiers.items[i + 1].active) {
        i++;
    }
    Courtier *c = &g->halls.courtiers.items[i];
    c->variant = variant;
    c->state = state;
    c->timer = timer;
    c->walk_distance = walk;
    return c;
}

static bool halls_scene(Scene *scene, int view_w)
{
    TileMap map;
    *scene = (Scene){ .view_w = view_w };
    fx_init(&scene->fx, view_w, SHOT_SEED);
    if (!tilemap_init(&map, HALLS_COLS, HALLS_ROWS)) {
        return false;
    }
    halls_tiles(&map, 0, HALLS_COLS - 1, HALLS_FLOOR, HALLS_ROWS - 1, TILE_ICE);
    game_init_blank(&scene->game, view_w, &map, (Vec2){ 40.0f, HALLS_FY });
    scene->game.params.theme = LEVEL_THEME_HALLS;
    scene->game.halls.present = true;
    canes_clear(&scene->game.canes);
    scene->game.boomerang_item.active = false;
    scene->game.lantern_item.active = false;
    return true;
}

/* Lets a little time pass for the snow and the glows, then stands him where the picture wants him. */
static void halls_settle(Scene *scene, float x, float y, Facing facing, bool mirror_in_hand)
{
    Game *g = &scene->game;
    g->claire.present = false;
    g->player.body.pos = (Vec2){ x - g->player.body.size.x / 2.0f, y - g->player.body.size.y };
    g->player.body.vel = (Vec2){ 0.0f, 0.0f };
    g->player.on_ground = true;
    g->player.facing = facing;
    g->camera.x = 0.0f;
    fx_init(&scene->fx, scene->view_w, SHOT_SEED);                      /* (after he is stood: his scarf starts where he is) */
    for (int i = 0; i < 40; i++) {
        fx_update(&scene->fx, g);
    }
    if (y >= HALLS_FY) {                                                /* on the floor: caught mid-stride, his scarf out behind him (moved by hand, so he ends exactly here) */
        const float dir = facing == FACING_RIGHT ? 1.0f : -1.0f, end = g->player.body.pos.x;
        g->player.body.pos.x = end - dir * 36.0f;
        g->player.body.vel.x = dir * 72.0f;
        fx_init(&scene->fx, scene->view_w, SHOT_SEED);
        for (int i = 0; i < 30; i++) {
            g->player.body.pos.x = end - dir * 36.0f + dir * 1.2f * (float)(i + 1);
            fx_update(&scene->fx, g);
        }
    }
    if (mirror_in_hand) {
        g->player.has_lantern = true;
        g->player.lantern_is_mirror = true;
    }
}

/* 1: the Grand Entrance Hall: a sweeping stair to a balcony either side, courtiers waltzing on the polished floor, candelabras, a true mirror, what the dancers dropped. */
static void halls_entrance(Scene *scene)
{
    Game *g = &scene->game;
    for (int step = 0; step < 4; step++) {                              /* the stair up to the left balcony */
        halls_tiles(&g->map, 5 - step, 5 - step, HALLS_FLOOR - 1 - step, HALLS_FLOOR - 1, TILE_BRICK);
    }
    halls_tiles(&g->map, 0, 1, HALLS_FLOOR - 4, HALLS_FLOOR - 1, TILE_BRICK);
    for (int step = 0; step < 3; step++) {                              /* ...and the one on the right */
        halls_tiles(&g->map, 25 + step, 25 + step, HALLS_FLOOR - 1 - step, HALLS_FLOOR - 1, TILE_BRICK);
    }
    halls_tiles(&g->map, 28, 33, HALLS_FLOOR - 3, HALLS_FLOOR - 1, TILE_BRICK);
    halls_tiles(&g->map, 7, 9, 5, 5, TILE_SHELF);                         /* the balconies stand clear of the mirror */
    halls_tiles(&g->map, 19, 22, 5, 5, TILE_SHELF);
    HallsProp *rail = halls_put(g, QPROP_BALUSTRADE, 32.0f, HALLS_FY);
    rail->w = 64.0f;
    rail->h = 64.0f;
    rail->variant = BALUSTRADE_DOWN;
    rail = halls_put(g, QPROP_BALUSTRADE, 400.0f, HALLS_FY);
    rail->w = 48.0f;
    rail->h = 48.0f;
    rail->variant = BALUSTRADE_UP;

    halls_put(g, QPROP_MIRROR, 236.0f, HALLS_FY)->w = 72.0f;
    halls_put(g, QPROP_CANDELABRA, 108.0f, HALLS_FY);
    halls_put(g, QPROP_CANDELABRA, 376.0f, HALLS_FY);
    halls_put(g, QPROP_CANDELABRA, 24.0f, HALLS_FY - 4 * TILE_SIZE);
    halls_put(g, QPROP_ANGEL, 462.0f, HALLS_FY - 3 * TILE_SIZE);
    halls_put(g, QPROP_PETALS, 160.0f, HALLS_FY);
    halls_put(g, QPROP_PETALS, 318.0f, HALLS_FY);
    halls_put(g, QPROP_MASK, 196.0f, HALLS_FY);
    halls_put(g, QPROP_FAN, 278.0f, HALLS_FY);
    halls_put(g, QPROP_GLOVE, 356.0f, HALLS_FY);
    halls_put(g, QPROP_COIN, 122.0f, 72.0f);
    halls_put(g, QPROP_COIN, 142.0f, 72.0f);
    halls_put(g, QPROP_COIN, 336.0f, 80.0f);
    halls_put(g, QPROP_ICICLES, 296.0f, 48.0f);

    halls_courtier(g, 180.0f, HALLS_FY, 1, 0, COURTIER_GLIDING, 0.0f, 6.0f);
    halls_courtier(g, 246.0f, HALLS_FY, -1, 2, COURTIER_BOWING, 0.5f, 0.0f);
    halls_courtier(g, 330.0f, HALLS_FY, -1, 1, COURTIER_RAISING, 0.4f, 0.0f);
    halls_settle(scene, 136.0f, HALLS_FY, FACING_RIGHT, false);
}

/* 2: the Hall of Mirrors: a true mirror beside a false one, the warning flash of a sliding panel, a prism sprite's beam, and the Sunlight Hand Mirror on its cushion in the alcove at the end. */
static void halls_mirrors_scene(Scene *scene)
{
    Game *g = &scene->game;
    halls_tiles(&g->map, 2, 4, 8, 8, TILE_SHELF);                        /* a real ledge before the true mirror */
    halls_tiles(&g->map, 23, 23, 6, HALLS_FLOOR - 1, TILE_BRICK);        /* the alcove's jambs and lintel */
    halls_tiles(&g->map, 29, 29, 6, HALLS_FLOOR - 1, TILE_BRICK);
    halls_tiles(&g->map, 23, 29, 5, 5, TILE_BRICK);
    tilemap_set(&g->map, 23, HALLS_FLOOR - 1, TILE_EMPTY);
    tilemap_set(&g->map, 23, HALLS_FLOOR - 2, TILE_EMPTY);
    tilemap_set(&g->map, 23, HALLS_FLOOR - 3, TILE_EMPTY);

    HallsProp *real = halls_put(g, QPROP_MIRROR, 74.0f, HALLS_FY);
    real->w = 96.0f;
    real->h = 104.0f;
    HallsProp *fake = halls_put(g, QPROP_MIRROR_DOOR, 188.0f, HALLS_FY);
    fake->w = 80.0f;
    fake->h = 104.0f;
    HallsProp *panel = halls_put(g, QPROP_SLIDING_PANEL, 286.0f, HALLS_FY);
    panel->state = 1;
    halls_put(g, QPROP_CANDELABRA, 72.0f, HALLS_FY);
    halls_put(g, QPROP_CANDELABRA, 144.0f, HALLS_FY);
    halls_put(g, QPROP_FAIRY, 244.0f, HALLS_FY)->variant = 0;
    halls_put(g, QPROP_LEVER, 326.0f, HALLS_FY);
    halls_put(g, QPROP_SHARDS, 350.0f, HALLS_FY);
    halls_put(g, QPROP_SPIKES, 208.0f, HALLS_FY);
    halls_put(g, QPROP_COIN, 48.0f, 128.0f);
    halls_put(g, QPROP_CANDELABRA, 446.0f, 80.0f);

    g->lantern_item.active = true;
    g->lantern_item.mirror = true;
    g->lantern_item.base = (Vec2){ 424.0f, HALLS_FY };

    halls_courtier(g, 34.0f, HALLS_FY, 1, 2, COURTIER_GLIDING, 0.0f, 16.0f);
    if (prism_sprites_add(&g->halls.prisms, (Vec2){ 350.0f, 58.0f }, FACING_LEFT)) {
        g->halls.prisms.items[0].state = PRISM_FIRING;
        g->halls.prisms.items[0].timer = 0.22f;
        g->halls.prisms.items[0].beam_angle = 0.62f;
    }
    if (prism_sprites_add(&g->halls.prisms, (Vec2){ 132.0f, 40.0f }, FACING_RIGHT)) {
        g->halls.prisms.items[1].anim = 0.3f;
    }
    halls_settle(scene, 96.0f, HALLS_FY, FACING_LEFT, false);
}

/* 3: the Chandelier Gallery: a chasm crossed by a swinging chandelier, a floating crystal and a glass lift; a Glass Sentinel stamping on the far side; a beam off his mirror lighting a socket. */
static void halls_gallery(Scene *scene)
{
    Game *g = &scene->game;
    halls_tiles(&g->map, 6, 18, HALLS_FLOOR, HALLS_ROWS - 1, TILE_EMPTY);        /* the chasm */
    halls_tiles(&g->map, 0, 2, 7, 7, TILE_SHELF);
    halls_tiles(&g->map, 17, 18, HALLS_FLOOR, HALLS_FLOOR, TILE_THIN_ICE);       /* a crumbling lip */
    halls_tiles(&g->map, 29, 33, 8, HALLS_FLOOR - 1, TILE_BRICK);

    HallsProp *chandelier = halls_put(g, QPROP_CHANDELIER, 138.0f, 128.0f);
    chandelier->w = 56.0f;
    chandelier->state = 1;
    halls_put(g, QPROP_PLATFORM, 218.0f, 112.0f);
    halls_put(g, QPROP_LIFT, 262.0f, 152.0f);
    HallsProp *bridge = halls_put(g, QPROP_BRIDGE, 86.0f, 80.0f);
    bridge->w = 56.0f;
    bridge->state = 1;
    halls_put(g, QPROP_ICICLES, 180.0f, 46.0f);
    halls_put(g, QPROP_SOCKET, 450.0f, HALLS_FY)->state = 3;
    halls_put(g, QPROP_SOCKET, 22.0f, 112.0f)->state = 1;
    halls_put(g, QPROP_CANDELABRA, 62.0f, HALLS_FY);
    halls_put(g, QPROP_ROSES, 462.0f, HALLS_FY - 3 * TILE_SIZE);
    halls_put(g, QPROP_SPIKES, 476.0f, 128.0f);
    halls_put(g, QPROP_FAIRY, 24.0f, HALLS_FY)->variant = 2;
    halls_put(g, QPROP_COIN, 218.0f, 92.0f);

    if (glass_sentinels_add(&g->halls.sentinels, (Vec2){ 392.0f, HALLS_FY }, FACING_LEFT)) {
        g->halls.sentinels.items[0].state = SENTINEL_STAMPING;
        g->halls.sentinels.items[0].timer = 0.2f;
        g->halls.sentinels.items[0].ripple = 74.0f;
    }
    if (prism_sprites_add(&g->halls.prisms, (Vec2){ 300.0f, 44.0f }, FACING_LEFT)) {
        g->halls.prisms.items[0].state = PRISM_CHIMING;
        g->halls.prisms.items[0].timer = 0.3f;
    }
    halls_settle(scene, 150.0f, 128.0f, FACING_RIGHT, true);
}

/* The Crystal Atrium (the last climb): mirrored stairs to the throne doors, a lift and floating crystals, a reflected ledge that is not there, a warp frame, the sleigh runner come to rest and shards raining down. */
static void halls_atrium(Scene *scene)
{
    Game *g = &scene->game;
    for (int step = 0; step < 4; step++) {
        halls_tiles(&g->map, 17 + step, 17 + step, HALLS_FLOOR - 1 - step, HALLS_FLOOR - 1, TILE_BRICK);
    }
    halls_tiles(&g->map, 21, 33, HALLS_FLOOR - 4, HALLS_FLOOR - 1, TILE_BRICK);
    halls_put(g, QPROP_THRONE_DOORS, 394.0f, HALLS_FY - 4 * TILE_SIZE);
    HallsProp *rail = halls_put(g, QPROP_BALUSTRADE, 272.0f, HALLS_FY);
    rail->w = 64.0f;
    rail->h = 64.0f;
    rail->variant = BALUSTRADE_UP;
    halls_put(g, QPROP_WARP_FRAME, 46.0f, HALLS_FY);
    HallsProp *ledge = halls_put(g, QPROP_MIRROR_LEDGE, 116.0f, HALLS_FY);
    ledge->w = 72.0f;
    ledge->h = 96.0f;
    halls_put(g, QPROP_PLATFORM, 186.0f, 80.0f);
    halls_put(g, QPROP_LIFT, 232.0f, 132.0f);
    halls_put(g, QPROP_CANDELABRA, 446.0f, HALLS_FY - 4 * TILE_SIZE);
    halls_put(g, QPROP_SWAN, 256.0f, HALLS_FY);
    halls_courtier(g, 372.0f, HALLS_FY - 4 * TILE_SIZE, -1, 0, COURTIER_BOWING, 0.6f, 0.0f);
    halls_settle(scene, 224.0f, HALLS_FY, FACING_RIGHT, true);      /* he holds the mirror, not firing: its shape is to be read */
}

/* Every frame of the three creatures, at 3x, each on the same floor line. */
static bool halls_poses(const char *dir)
{
    enum { W = 740, H = 740 };
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer *r = surface != NULL ? SDL_CreateSoftwareRenderer(surface) : NULL;
    if (r == NULL) {
        SDL_FreeSurface(surface);
        return false;
    }
    SDL_SetRenderDrawColor(r, 52, 56, 108, 255);
    SDL_RenderClear(r);
    const TextStyle style = text_style_plain(0x101018, 0xffe080, 0xffffff);
    int y = 6;
    text_draw(r, "FROST COURTIER  GLIDE 6 / BOW 3 / RAISE 3 / PIROUETTE 5 / HIT 2", 6, y, 1, &style);
    for (int f = 0; f < COURTIER_FRAME_COUNT; f++) {
        const int col = f % 10, line = f / 10;
        shape_begin(COURTIER_RADIUS);
        shape_art_stamp(&art_courtier[f], k_courtier_keys[0], 33, 1, -COURTIER_ART_MID, COURTIER_ART_H, 0.0f, 0, 0);
        shape_end(r, 36 + col * 62, y + 10 + 33 + line * 68, 0x1c1640, 24);
    }
    y += 10 + 2 * 68 + 4;
    text_draw(r, "COURTIER COATS  LILAC / SILVER / PALE BLUE", 6, y, 1, &style);
    for (int v = 0; v < COURTIER_ART_VARIANTS; v++) {
        shape_begin(COURTIER_RADIUS);
        shape_art_stamp(&art_courtier[0], k_courtier_keys[v], 33, 1, -COURTIER_ART_MID, COURTIER_ART_H, 0.0f, 0, 0);
        shape_end(r, 36 + v * 62, y + 10 + 33, 0x1c1640, 24);
    }
    y += 10 + 68 + 4;
    text_draw(r, "PRISM SPRITE  ORBIT 6 / CHIME 3 / FIRE 4 / HIT 2", 6, y, 1, &style);
    for (int f = 0; f < PRISM_FRAME_COUNT; f++) {
        shape_begin(PRISM_SPRITE_RADIUS);
        shape_art_stamp(&art_prism_sprite[f], k_prism_sprite_keys, PRISM_SPRITE_ART_H - PRISM_SPRITE_ART_MID, 1, -PRISM_SPRITE_ART_MID, PRISM_SPRITE_ART_H, 0.0f, 0, 0);
        shape_end(r, 28 + f * 48, y + 10 + 24, 0x1c1640, 24);
    }
    y += 10 + 50 + 4;
    text_draw(r, "GLASS SENTINEL  MARCH 6 / PLANT 4 / STAMP 5 / RECOVER / IDLE 2 / HIT 2", 6, y, 1, &style);
    for (int f = 0; f < SENTINEL_FRAME_COUNT; f++) {
        const int col = f % 7, line = f / 7;
        shape_begin(SENTINEL_RADIUS);
        shape_art_stamp(&art_sentinel[f], k_sentinel_keys, 50, 1, -SENTINEL_ART_MID, SENTINEL_ART_H, 0.0f, 0, 0);
        shape_end(r, 46 + col * 100, y + 10 + 58 + line * 112, 0x1c1640, 24);
    }
    y += 10 + 3 * 112 + 16;
    SDL_RenderFlush(r);
    SDL_Surface *crop = SDL_CreateRGBSurfaceWithFormat(0, W * 3, (y < H ? y : H) * 3, 32, SDL_PIXELFORMAT_RGBA32);
    const SDL_Rect from = { 0, 0, W, y < H ? y : H };
    char path[512];
    snprintf(path, sizeof path, "%s/450_halls_poses.bmp", dir);
    const bool ok = crop != NULL && SDL_BlitScaled(surface, &from, crop, NULL) == 0 && SDL_SaveBMP(crop, path) == 0;
    printf(ok ? "wrote %s\n" : "could not write %s\n", path);
    SDL_FreeSurface(crop);
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(surface);
    return ok;
}

/* The set pieces and every frame of the effects: the chandelier's eight swings, the mirror's flash, the beams, a socket's burst, the lanterns and the peek. */
static bool halls_setpieces(const char *dir)
{
    Canvas canvas;
    if (!canvas_create(&canvas, 640)) {
        return false;
    }
    SDL_Renderer *r = canvas.renderer;
    const SpriteSheet *s = &canvas.sheet;
    const TextStyle style = text_style_plain(0x101018, 0xffe080, 0xffffff);
    SDL_SetRenderDrawColor(r, 52, 56, 108, 255);
    SDL_RenderClear(r);
    text_draw(r, "CHANDELIER: 8 SWING FRAMES", 4, 2, 1, &style);
    for (int step = 0; step < CHANDELIER_SWING_FRAMES; step++) {
        draw_halls_chandelier(r, s, 40 + step * 80 - halls_chandelier_offset(step), 48, 40, step, 0.3f);
    }
    text_draw(r, "MIRROR FLASH 4", 4, 100, 1, &style);
    for (int f = 0; f < MIRROR_FLASH_FRAMES; f++) {
        draw_mirror_flash(r, s, 18 + f * 30, 128, f);
    }
    text_draw(r, "SOCKET BURST 4", 140, 100, 1, &style);
    for (int f = 0; f < 4; f++) {
        draw_halls_prop_at(r, s, QPROP_SOCKET, 2 + f, 170 + f * 66, 168, 0.3f);
    }
    text_draw(r, "BOUNCING BEAM / CHARGED", 410, 100, 1, &style);
    const SDL_Point thin[4] = { { 416, 150 }, { 460, 114 }, { 500, 150 }, { 530, 126 } };
    const SDL_Point wide[3] = { { 544, 150 }, { 590, 118 }, { 632, 146 } };
    draw_sun_beam(r, s, thin, 4, false, 0.4f);
    draw_sun_beam(r, s, wide, 3, true, 0.4f);
    draw_halls_peek(r, s, 4, 222, 0.2f);
    fill_row(r, 0, 222, 640, 0xd8ecff);
    for (int i = 0; i < FAIRY_GOWNS; i++) {
        draw_fairy_at(r, s, i, false, 108 + i * 30, 222, 0.1f * (float)i);
    }
    draw_fairy_at(r, s, 0, true, 270, 222, 0.2f);
    draw_prism_beam(r, s, 300, 190, 1, 0.3f, 90, 0.1f);
    draw_crack_ripple(r, &(TileMap){ 0 }, 0, 0, 0, 0, 1, 0);
    text_draw(r, "SHARDFALL", 344, 164, 1, &style);
    for (int f = 0; f < 4; f++) {
        draw_halls_shardfall(r, 372 + f * 62, 178, 222, (float[]){ 0.12f, 0.28f, 0.42f, 0.56f }[f]);
    }
    static Game g;                                                      /* a lantern rattling as it gives, which a played scene may not catch */
    g.villagers.items[0] = (Villager){ .active = true, .state = VILLAGER_CRACKING, .feet = { 150.0f, 320.0f } };
    draw_halls_captives(r, s, &g, 0, 640, 0.21f);
    SDL_RenderPresent(r);
    bool ok = write_scaled(canvas.target, dir, "451_halls_setpieces");
    SDL_SetRenderDrawColor(r, 0x34, 0x38, 0x6c, 255);                  /* the fixed beams' four states, side by side: steady, lit, warning, dark */
    SDL_RenderClear(r);
    static const char *const k_states[4] = { "STEADY", "LIT", "WARNING", "OFF" };
    static const float k_phase[4] = { 0.0f, 0.1f, HALLS_BEAM_ON_TIME + HALLS_BEAM_OFF_TIME - 0.2f, HALLS_BEAM_ON_TIME + 0.2f };
    g.halls.beam_count = 4;
    for (int i = 0; i < 4; i++) {
        g.halls.beams[i] = (HallsBeam){ 80.0f + (float)i * 120.0f, HALLS_BEAM_HANG_PX, 1.5707963f, 150, i > 0, k_phase[i] };
        text_draw(r, k_states[i], 60 + i * 120, 206, 1, &style);
    }
    draw_halls_beams(r, s, &g, 0, 640, 0.2f);
    SDL_RenderPresent(r);
    ok = ok && write_scaled(canvas.target, dir, "464_halls_beams");
    canvas_destroy(&canvas);
    return ok;
}

/* The real generated stage, played: he is stood at each of its set pieces in turn and the game runs a while, so every picture is what the rules make of it. */
typedef struct HallsStop {
    const char *name;
    HallsPartKind kind;
    int nth;                /* which of that kind */
    int ahead;              /* columns past the part's first he stands */
    int ticks;
    int does;               /* HALLS_DO_* */
} HallsStop;

enum { HALLS_DO_STAND, HALLS_DO_TAKE, HALLS_DO_LIGHT, HALLS_DO_BEAM, HALLS_DO_FINISH, HALLS_DO_ROOM, HALLS_DO_SWEEP };

static void halls_stand(Game *g, float x, float y)
{
    g->player.body.pos = (Vec2){ x - g->player.body.size.x / 2.0f, y - g->player.body.size.y };
    g->player.body.vel = (Vec2){ 0.0f, 0.0f };
    g->player.on_ground = true;
    g->player.invulnerable_timer = 0.0f;
    g->camera.x = x - (float)g->view_w / 2.0f;
    if (g->camera.x < 0.0f) {
        g->camera.x = 0.0f;
    }
}

static bool halls_play(Canvas *canvas, int view_w, const char *dir)
{
    static const HallsStop k_stops[] = {
        { "452_halls_play_stairs", HPART_STAIRS, 0, 5, 50, HALLS_DO_STAND },
        { "453_halls_play_panel", HPART_PANEL, 0, 2, 40, HALLS_DO_STAND },
        { "454_halls_play_coinroom", HPART_COIN_ROOM, 0, 8, 30, HALLS_DO_ROOM },
        { "455_halls_play_alcove", HPART_ALCOVE, 0, 2, 30, HALLS_DO_STAND },
        { "456_halls_play_bridge", HPART_ALCOVE, 0, 7, 24, HALLS_DO_LIGHT },
        { "457_halls_play_chandelier", HPART_CHASM, 0, -3, 75, HALLS_DO_STAND },
        { "458_halls_play_conservatory", HPART_CONSERVATORY, 0, 20, 40, HALLS_DO_ROOM },
        { "459_halls_play_lift", HPART_LIFT, 0, 1, 90, HALLS_DO_TAKE },
        { "460_halls_play_platforms", HPART_PLATFORMS, 0, -2, 66, HALLS_DO_BEAM },
        { "461_halls_play_crumble", HPART_CRUMBLE, 0, -1, 40, HALLS_DO_STAND },
        { "462_halls_play_finale", HPART_DOORS, 0, 2, 62, HALLS_DO_FINISH },
        { "463_halls_play_sweep", HPART_DOORS, 0, 0, 50, HALLS_DO_SWEEP },
    };
    const LevelParams params = level_params_for_theme(LEVEL_THEME_HALLS, 0.5f);
    bool ok = true;
    for (int i = 0; ok && i < (int)(sizeof k_stops / sizeof k_stops[0]); i++) {
        const HallsStop *stop = &k_stops[i];
        Scene scene;
        scene = (Scene){ .view_w = view_w };
        Game *g = &scene.game;
        if (!game_init(g, view_w, SHOT_SEED, &params)) {
            return false;
        }
        fx_init(&scene.fx, view_w, SHOT_SEED);
        const HallsPart *part = &g->halls.layout.parts[0];
        for (int k = g->halls.layout.part_count - 1; k >= 0; k--) {
            part = g->halls.layout.parts[k].kind == stop->kind ? &g->halls.layout.parts[k] : part;
        }
        float x = (float)((part->col + stop->ahead) * TILE_SIZE), y = (float)(part->row * TILE_SIZE);
        if (stop->kind == HPART_STAIRS) {
            y -= 2.0f * TILE_SIZE;
        }
        if (stop->does == HALLS_DO_ROOM) {
            y = 6.0f * TILE_SIZE;
            g->villagers.rewarded = stop->kind == HPART_COIN_ROOM;
        }
        if (stop->does == HALLS_DO_TAKE || stop->does == HALLS_DO_LIGHT || stop->does == HALLS_DO_BEAM) {
            g->player.has_lantern = true;
            g->player.lantern_is_mirror = true;
            g->lantern_item.active = false;
        }
        if (stop->does == HALLS_DO_SWEEP && g->halls.sweep_count > 0) {          /* by the first low chandelier */
            x = g->halls.props.items[g->halls.sweeps[0].prop].anchor - 4.0f * TILE_SIZE;
            y = g->halls.props.items[g->halls.sweeps[0].prop].y + HALLS_SWEEP_DECK_UP;
        }
        halls_stand(g, x, y);
        Input input = { 0, 0, 0 };
        if (stop->does == HALLS_DO_FINISH) {
            g->player.has_lantern = true;
            g->player.lantern_is_mirror = true;
            g->lantern_item.active = false;
            g->single_stage = true;
            halls_stand(g, (float)(g->goal_col * TILE_SIZE - 20), y);
            for (int t = 0; t < 240 && !g->halls.finale; t++) {
                input_update(&input, BUTTON_RIGHT);
                game_update(g, &input);
                fx_update(&scene.fx, g);
            }
        }
        for (int t = 0; t < stop->ticks; t++) {
            const bool fire = (stop->does == HALLS_DO_LIGHT || stop->does == HALLS_DO_BEAM) && t == stop->ticks - 6;
            input_update(&input, fire ? BUTTON_FIRE : 0u);
            game_update(g, &input);
            fx_update(&scene.fx, g);
        }
        render_game(canvas->renderer, &canvas->sheet, g, &scene.fx, false);
        SDL_RenderPresent(canvas->renderer);
        ok = write_scaled(canvas->target, dir, stop->name);
        game_free(g);
    }
    return ok;
}

static bool shoot_halls(const char *dir)
{
    const ViewSize view = view_fit(1920, 1080);
    Canvas canvas;
    if (!canvas_create(&canvas, view.width)) {
        return false;
    }
    static void (*const k_scenes[4])(Scene *) = { halls_entrance, halls_mirrors_scene, halls_gallery, halls_atrium };
    static const char *const k_names[4] = { "440_halls_entrance", "441_halls_mirrors", "442_halls_gallery", "443_halls_atrium" };
    bool ok = true;
    for (int i = 0; i < 4 && ok; i++) {
        Scene scene;
        if (!halls_scene(&scene, view.width)) {
            ok = false;
            break;
        }
        k_scenes[i](&scene);
            render_game(canvas.renderer, &canvas.sheet, &scene.game, &scene.fx, false);
        if (i == 3) {
            draw_halls_shardfall(canvas.renderer, 286, 20, (int)HALLS_FY, 0.45f);
        }
        if (i == 2) {                                                   /* (no rules yet: his beam and its flash are laid on by hand) */
            const SDL_Point beam[4] = { { 167, 108 }, { 184, 50 }, { 338, 175 }, { 450, 160 } };   /* off the icicles, off the floor, into the socket */
            draw_sun_beam(canvas.renderer, &canvas.sheet, beam, 4, false, scene.fx.time);
        }
        SDL_RenderPresent(canvas.renderer);
        ok = write_scaled(canvas.target, dir, k_names[i]);
        game_free(&scene.game);
    }
    ok = ok && halls_play(&canvas, view.width, dir);
    canvas_destroy(&canvas);
    return ok && halls_poses(dir) && halls_setpieces(dir);
}

#endif /* BERNIE_HALLS_SHOTS_H */
