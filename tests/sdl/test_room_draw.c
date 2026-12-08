/*
 * test_room_draw.c - The rooms' art, painted for real (every room of the house): every piece has its
 * painter and keeps inside its box, the lights blink (the living room's), and a game in a room is drawn as the
 * room (not as the snowy level it would be otherwise). What is particular to one room is in test_room_<name>_draw.c.
 */
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "presentation/fx.h"
#include "render/draw_room.h"
#include "render/paint.h"
#include "render/render.h"
#include "render/room_art.h"
#include "render/room_painters.h"
#include "render/sprites.h"
#include "sdl_check.h"
#include "sdl_harness.h"
#include "world/game.h"
#include "world/house.h"
#include "world/livingroom.h"

/* The screen's pixel (x, y), and a hash of all of it, from the surface the renderer draws on. */
static uint32_t screen_pixel(const SDL_Surface *screen, int x, int y)
{
    return ((const uint32_t *)screen->pixels)[y * screen->w + x];
}

static uint32_t screen_hash(const SDL_Surface *screen)
{
    uint32_t hash = 2166136261u;
    for (int i = 0; i < screen->w * screen->h; i++) {
        hash = (hash ^ ((const uint32_t *)screen->pixels)[i]) * 16777619u;
    }
    return hash;
}

/* Whether every pixel of the screen is black. */
static bool screen_is_black(const SDL_Surface *screen)
{
    for (int i = 0; i < screen->w * screen->h; i++) {
        if (((const uint32_t *)screen->pixels)[i] != 0xff000000u) {
            return false;
        }
    }
    return true;
}

static void test_a_room_is_painted_whole(HouseRoom which)
{
    const RoomDef *def = house_room(which);
    RoomLights lights;
    SDL_Surface *room = room_art_paint(which, &lights);
    CHECK(room != NULL);
    if (room == NULL) {
        return;
    }
    CHECK(room->w == def->cols * TILE_SIZE && room->h == SCREEN_H);
    CHECK(room->w >= MIN_SCREEN_W);
    int clear = 0;                                  /* a pixel nothing painted */
    for (int y = 0; y < room->h; y++) {
        for (int x = 0; x < room->w; x++) {
            uint32_t rgb;
            int alpha;
            clear += (paint_get(room, x, y, &rgb, &alpha) && alpha != 255) ? 1 : 0;
        }
    }
    CHECK(clear == 0);
    CHECK(lights.count >= 0 && lights.count <= ROOM_MAX_LIGHTS);
    if (which == HOUSE_LIVING_ROOM) {
        CHECK(lights.count > 15);                   /* the window's string and the tree's */
    }
    for (int i = 0; i < lights.count; i++) {
        CHECK(lights.items[i].x >= 0 && lights.items[i].x < room->w);
        CHECK(lights.items[i].y >= 0 && lights.items[i].y < room->h);
    }
    SDL_FreeSurface(room);
}

static void test_every_room_is_painted_whole(void)
{
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        test_a_room_is_painted_whole((HouseRoom)room);
    }
}

/* The tree's bulbs are lit behind its foot, so none may be where a present stands (they are drawn over everything). */
static void test_the_trees_lights_stay_off_the_presents(void)
{
    const RoomDef *def = house_room(HOUSE_LIVING_ROOM);
    RoomLights lights;
    SDL_Surface *room = room_art_paint(HOUSE_LIVING_ROOM, &lights);
    CHECK(room != NULL);
    const RoomPiece *tree = NULL;
    for (int i = 0; i < def->piece_count; i++) {
        tree = def->pieces[i].kind == ROOM_TREE ? &def->pieces[i] : tree;
    }
    CHECK(tree != NULL && tree->w == 72 && tree->h == 164);      /* 50% bigger than it was: drawn as designed */
    CHECK(tree->x + tree->w / 2 == 370 && tree->y + tree->h == 192);   /* its base is centred where it was, on the floor line */
    int on_tree = 0;
    for (int l = 0; l < lights.count; l++) {
        const RoomLight *light = &lights.items[l];
        on_tree += (!light->glow && light->x >= tree->x && light->x < tree->x + tree->w && light->y >= tree->y) ? 1 : 0;
        for (int i = 0; i < def->piece_count; i++) {
            const RoomPiece *gift = &def->pieces[i];
            CHECK(gift->kind != ROOM_GIFT || light->x < gift->x || light->x >= gift->x + gift->w ||
                  light->y < gift->y || light->y >= gift->y + gift->h);
        }
    }
    CHECK(on_tree > 40);                                         /* and it is still densely lit */
    SDL_FreeSurface(room);
}

/* The two barn doors are one wardrobe: no outline, gap or frame between the leaves, and one unbroken rail over both. */
static void test_the_barn_doors_are_one_piece(void)
{
    const RoomDef *def = house_room(HOUSE_LIVING_ROOM);
    RoomLights lights;
    SDL_Surface *room = room_art_paint(HOUSE_LIVING_ROOM, &lights);
    CHECK(room != NULL);
    const RoomPiece *doors = NULL;
    int count = 0;
    for (int i = 0; i < def->piece_count; i++) {
        doors = def->pieces[i].kind == ROOM_DOOR ? &def->pieces[i] : doors;
        count += def->pieces[i].kind == ROOM_DOOR ? 1 : 0;
    }
    CHECK(count == 1 && doors != NULL);
    const int seam = doors->x + doors->w / 2;
    for (int y = doors->y + 12; y < doors->y + doors->h; y++) {          /* the wood, from under the rail to the foot */
        for (int x = seam - 2; x <= seam + 1; x++) {
            uint32_t rgb;
            int alpha;
            CHECK(paint_get(room, x, y, &rgb, &alpha));
            CHECK(rgb_r(rgb) > rgb_b(rgb));                              /* wood, never the bluish outline ink */
        }
    }
    uint32_t across[6];
    for (int i = 0; i < 6; i++) {                                        /* the rail, in its plain middle row: one colour across the seam */
        int alpha;
        CHECK(paint_get(room, seam - 3 + i, doors->y + 2, &across[i], &alpha));
    }
    for (int i = 1; i < 6; i++) {
        CHECK(across[i] == across[0]);
    }
    SDL_FreeSurface(room);
}

/* Every kind of piece has a painter, and what has none is told so (and not painted). */
static void test_what_nothing_paints_is_refused(void)
{
    CHECK(room_painter(ROOM_WALL) != NULL && room_painter(ROOM_DOOR) != NULL);
    CHECK(room_painter(-1) == NULL);
    CHECK(room_painter(ROOM_PIECE_COUNT) == NULL);              /* between the shared kinds and the first room's */
    CHECK(room_painter(ROOM_KIND_STAIRCASE + 99) == NULL);      /* past the end of a room's own */
    CHECK(room_painter(ROOM_KIND_KITCHEN + ROOM_KIND_STRIDE) == NULL);      /* past the last room */
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        int count = 0;
        const RoomPiece *pieces = house_room_pieces((HouseRoom)room, &count);
        for (int i = 0; i < count; i++) {
            CHECK(room_painter(pieces[i].kind) != NULL);
        }
    }
    const RoomPiece nothing[] = { ROOM_PLAIN(ROOM_KIND_STAIRCASE + 99, 0, 0, 16, 16, 0) };
    RoomLights lights;
    CHECK(room_art_paint_pieces(nothing, 1, 64, ROOM_LAYER_ALL, &lights) == NULL);
    CHECK(room_art_paint(HOUSE_ROOM_COUNT, &lights) == NULL);
    CHECK(room_art_paint((HouseRoom)-1, &lights) == NULL);
}

/* Every painter, on a surface of its own, with a margin: nothing is painted outside its box. */
static void test_a_room_piece_never_paints_outside_its_box(HouseRoom which)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(which, &count);
    static const int margin = 10;
    for (int i = 0; i < count; i++) {
        const RoomPiece *piece = &pieces[i];
        SDL_Surface *surface = paint_surface(piece->w + 2 * margin, piece->h + 2 * margin);
        RoomLights lights = { .count = 0 };
        CHECK(surface != NULL);
        if (surface == NULL) {
            continue;
        }
        /* The painters of light read what is under them, so give them something to read. */
        paint_rect(surface, 0, 0, surface->w, surface->h, 0x808080, 0);
        paint_rect(surface, margin, margin, piece->w, piece->h, 0x808080, 255);
        const RoomPen pen = { surface, margin, margin, piece->dw, piece->dh, piece->x, piece->y, &lights,
                              piece->w, piece->h, false };
        int stray = 0;
        room_painter(piece->kind)->paint(&pen, piece->variant);
        for (int y = 0; y < surface->h; y++) {
            for (int x = 0; x < surface->w; x++) {
                const bool in_box = x >= margin && x < margin + piece->w && y >= margin && y < margin + piece->h;
                uint32_t rgb;
                int alpha;
                if (!in_box && paint_get(surface, x, y, &rgb, &alpha) && alpha != 0) {
                    stray++;
                }
            }
        }
        CHECK(stray == 0);
        SDL_FreeSurface(surface);
    }
}

/* How many pixels of the surface are painted, and whether the one at (x, y) is. */
static int painted_count(SDL_Surface *surface)
{
    int count = 0;
    for (int y = 0; y < surface->h; y++) {
        for (int x = 0; x < surface->w; x++) {
            uint32_t rgb;
            int alpha;
            count += paint_get(surface, x, y, &rgb, &alpha) && alpha != 0;
        }
    }
    return count;
}

static bool painted_at(SDL_Surface *surface, int x, int y)
{
    uint32_t rgb;
    int alpha;
    return paint_get(surface, x, y, &rgb, &alpha) && alpha != 0;
}

static void test_a_piece_never_paints_outside_its_box(void)
{
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        test_a_room_piece_never_paints_outside_its_box((HouseRoom)room);
    }
}

/* A pen designed at 20 x 20 and drawn at 10 x 10 (a margin of 3 round it): shapes go by their corners. */
static void test_a_pen_shrinks_what_it_draws(void)
{
    RoomLights lights = { .count = 0 };
    SDL_Surface *surface = paint_surface(16, 16);
    CHECK(surface != NULL);
    const RoomPen pen = { surface, 3, 3, 20, 20, 100, 50, &lights, 10, 10, false };

    pen_box(&pen, 0, 0, 20, 20, 0xff0000);                  /* the whole design is the whole box, and no more */
    CHECK(painted_count(surface) == 100);
    CHECK(painted_at(surface, 3, 3) && painted_at(surface, 12, 12));
    CHECK(!painted_at(surface, 2, 3) && !painted_at(surface, 13, 12) && !painted_at(surface, 12, 13));
    paint_rect(surface, 0, 0, 16, 16, 0, 0);

    pen_box(&pen, 5, 5, 1, 0, 0xff0000);                    /* nothing is nothing... */
    CHECK(painted_count(surface) == 0);
    pen_run(&pen, 4, 4, 9, 0xff0000);                       /* ...but a thin line of the design is a pixel, never none */
    pen_col(&pen, 15, 0, 1, 0x00ff00);
    CHECK(painted_at(surface, 3 + 2, 3 + 4) && painted_at(surface, 3 + 7, 3 + 0));
    paint_rect(surface, 0, 0, 16, 16, 0, 0);

    pen_dot(&pen, 19, 19, 0xff0000);                        /* the design's last pixel is the box's last */
    pen_dot(&pen, -1, -1, 0xff0000);                        /* what is left of the box is clipped, not wrapped onto it */
    pen_dot(&pen, -20, 5, 0xff0000);
    pen_dot(&pen, 20, 5, 0xff0000);
    CHECK(painted_count(surface) == 1 && painted_at(surface, 3 + 9, 3 + 9));
    CHECK(pen_peek(&pen, 18, 18) == 0xff0000 && pen_peek(&pen, 40, 40) == 0);
    paint_rect(surface, 0, 0, 16, 16, 0, 0);

    pen_line(&pen, 0, 0, 19, 19, 0x0000ff);                 /* a line from corner to corner */
    CHECK(painted_at(surface, 3, 3) && painted_at(surface, 12, 12) && painted_count(surface) == 10);
    paint_rect(surface, 0, 0, 16, 16, 0, 0);

    pen_stroke(&pen, 2, 10, 17, 10, 1, 0x0000ff);           /* a stroke thinner than a pixel is a pixel thick */
    CHECK(painted_count(surface) >= 8 && !painted_at(surface, 3 + 4, 3 + 3));
    paint_rect(surface, 0, 0, 16, 16, 0, 0);

    pen_disc(&pen, 10, 10, 1, 1, 0xffffff, 0x888888);       /* a disc of radius 1 is a pixel or a few, not none */
    CHECK(painted_count(surface) >= 1 && painted_count(surface) <= 5);
    paint_rect(surface, 0, 0, 16, 16, 0, 0);

    pen_light(&pen, 10, 10, 0xffffff);                      /* a light is where it is drawn, in the room */
    CHECK(lights.count == 1 && lights.items[0].x == 100 + 5 && lights.items[0].y == 50 + 5);
    SDL_FreeSurface(surface);
}

/* A mirrored pen paints the picture the other way round: pixel by pixel the mirror of the one that is not. */
static void test_a_mirrored_pen_paints_the_other_way_round(void)
{
    RoomLights lights = { .count = 0 };
    SDL_Surface *plain = paint_surface(12, 6);
    SDL_Surface *mirror = paint_surface(12, 6);
    CHECK(plain != NULL && mirror != NULL);
    const RoomPen a = { plain, 0, 0, 12, 6, 0, 0, &lights, 12, 6, false };
    const RoomPen b = { mirror, 0, 0, 12, 6, 0, 0, &lights, 12, 6, true };
    for (int i = 0; i < 2; i++) {
        const RoomPen *pen = i == 0 ? &a : &b;
        pen_box(pen, 0, 0, 3, 6, 0xff0000);
        pen_dot(pen, 5, 2, 0x00ff00);
        pen_light(pen, 1, 1, 0xffffff);
    }
    for (int y = 0; y < 6; y++) {
        for (int x = 0; x < 12; x++) {
            uint32_t one, other;
            int alpha_one, alpha_other;
            CHECK(paint_get(plain, x, y, &one, &alpha_one) && paint_get(mirror, 11 - x, y, &other, &alpha_other));
            CHECK(one == other && alpha_one == alpha_other);
        }
    }
    CHECK(pen_peek(&b, 0, 0) == 0xff0000 && pen_peek(&b, 11, 0) == 0);        /* what is read is mirrored too: as painted */
    CHECK(lights.count == 2 && lights.items[0].x == 1 && lights.items[1].x == 10);   /* the light is mirrored too */
    SDL_FreeSurface(plain);
    SDL_FreeSurface(mirror);
}

/* The pieces are drawn no bigger than they are designed, and always to a whole pixel's worth. */
static void test_every_piece_is_drawn_smaller_than_it_is_designed(void)
{
    int count = 0;
    const RoomPiece *pieces = house_room_pieces(HOUSE_LIVING_ROOM, &count);
    int shrunk = 0;
    for (int i = 0; i < count; i++) {
        CHECK(pieces[i].dw >= pieces[i].w && pieces[i].dh >= pieces[i].h);
        CHECK(pieces[i].w > 0 && pieces[i].h > 0);
        shrunk += pieces[i].dw > pieces[i].w || pieces[i].dh > pieces[i].h;
    }
    CHECK(shrunk > 20);                                     /* the furniture is, the wall and floor are not */
}

static void test_a_full_list_of_lights_takes_no_more(void)
{
    RoomLights lights = { .count = 0 };
    SDL_Surface *surface = paint_surface(8, 8);
    CHECK(surface != NULL);
    const RoomPen pen = { surface, 0, 0, 8, 8, 100, 50, &lights, 8, 8, false };
    for (int i = 0; i < ROOM_MAX_LIGHTS + 5; i++) {
        pen_light(&pen, i % 8, i % 5, 0xffffff);
    }
    CHECK(lights.count == ROOM_MAX_LIGHTS);
    CHECK(lights.items[0].x >= 100 && lights.items[0].y >= 50);         /* in the room's coordinates */
    SDL_FreeSurface(surface);
}

#define VIEW_W 480

/* The art, and a screen to draw it on: a plain surface with a software renderer, so that its
 * pixels can be read back exactly as they were drawn. */
typedef struct Rig {
    SDL_Surface *screen;
    SDL_Renderer *renderer;
    SpriteSheet sheet;
    bool open;
} Rig;

static bool rig_open(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    fault_reset();
    script_set(NULL, 0, 0);
    rig->screen = SDL_CreateRGBSurfaceWithFormat(0, VIEW_W, SCREEN_H, 32, SDL_PIXELFORMAT_ARGB8888);
    if (rig->screen != NULL) {
        rig->renderer = SDL_CreateSoftwareRenderer(rig->screen);
    }
    if (rig->renderer != NULL && sprites_create(&rig->sheet, rig->renderer, VIEW_W)) {
        rig->open = true;
        return true;
    }
    SDL_DestroyRenderer(rig->renderer);
    SDL_FreeSurface(rig->screen);
    return false;
}

static void rig_close(Rig *rig)
{
    sprites_destroy(&rig->sheet);
    SDL_DestroyRenderer(rig->renderer);
    SDL_FreeSurface(rig->screen);
    rig->open = false;
}

/* A bulb is off, dim or on in turn: watching one light over a few seconds shows three colours. */
static void test_the_lights_blink(Rig *rig)
{
    SDL_Renderer *r = rig->renderer;
    const RoomLight *light = &rig->sheet.rooms[HOUSE_LIVING_ROOM].lights.items[0];
    int camera = light->x - 40;
    camera = camera < 0 ? 0 : camera;
    const int max_camera = LIVING_ROOM_COLS * TILE_SIZE - VIEW_W;
    camera = camera > max_camera ? max_camera : camera;

    uint32_t seen[8];
    int kinds = 0;
    for (int step = 0; step < 100; step++) {
        draw_room(r, &rig->sheet, HOUSE_LIVING_ROOM, camera, (float)step * 0.07f);
        const uint32_t pixel = screen_pixel(rig->screen, light->x - camera, light->y);
        bool known = false;
        for (int i = 0; i < kinds; i++) {
            known = known || seen[i] == pixel;
        }
        if (!known && kinds < 8) {
            seen[kinds++] = pixel;
        }
    }
    CHECK(kinds >= 3);
    /* The far end of the room, where the first lights are out of the view. */
    draw_room(r, &rig->sheet, HOUSE_LIVING_ROOM, max_camera, 1.0f);
    CHECK(screen_hash(rig->screen) != 0);
}

/* The glow is recorded like a light, but is not one: it cycles through colours and is drawn a different way. */
static void test_the_star_glows_and_cycles_its_colours(Rig *rig)
{
    const RoomLights *lights = &rig->sheet.rooms[HOUSE_LIVING_ROOM].lights;
    int glows = 0;
    const RoomLight *glow = NULL;
    for (int i = 0; i < lights->count; i++) {
        if (lights->items[i].glow) {
            glows++;
            glow = &lights->items[i];
        }
    }
    CHECK(glows == 1 && glow != NULL);
    if (glow == NULL) {
        return;
    }
    int camera = glow->x - 40;
    camera = camera < 0 ? 0 : camera;
    uint32_t seen[16];
    int kinds = 0;
    for (int step = 0; step < 60; step++) {
        draw_room(rig->renderer, &rig->sheet, HOUSE_LIVING_ROOM, camera, (float)step * 0.2f);
        const uint32_t pixel = screen_pixel(rig->screen, glow->x - camera + 3, glow->y);
        bool known = false;
        for (int i = 0; i < kinds; i++) {
            known = known || seen[i] == pixel;
        }
        if (!known && kinds < 16) {
            seen[kinds++] = pixel;
        }
    }
    CHECK(kinds >= 5);                                      /* many colours, one after another */
}

/* A game in the living room is drawn as the room: no snowy level under it, and no snow falling. */
static void test_a_game_in_the_room_is_drawn_as_the_room(Rig *rig)
{
    SDL_Renderer *r = rig->renderer;
    const int view_w = VIEW_W;
    Game room;
    Game level;
    Fx fx;
    fx_init(&fx, view_w, 5);
    const LevelParams params = level_params_for_difficulty(0.5f);
    CHECK(game_init_room(&room, view_w, HOUSE_LIVING_ROOM));
    CHECK(game_init(&level, view_w, 5, &params));

    render_game(r, &rig->sheet, &room, &fx, false);
    const uint32_t in_the_room = screen_hash(rig->screen);
    render_game(r, &rig->sheet, &level, &fx, false);
    const uint32_t in_the_snow = screen_hash(rig->screen);
    CHECK(in_the_room != in_the_snow);

    /* Bernie in the room is on the screen: move him and the picture changes. */
    room.player.body.pos.x += 30.0f;
    render_game(r, &rig->sheet, &room, &fx, false);
    CHECK(screen_hash(rig->screen) != in_the_room);
    game_free(&room);
    game_free(&level);
}

/* Each room of the house is drawn as itself: no two of them make the same picture. */
static void test_every_room_is_drawn_as_itself(Rig *rig)
{
    Fx fx;
    fx_init(&fx, VIEW_W, 5);
    uint32_t seen[HOUSE_ROOM_COUNT];
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        Game game;
        CHECK(game_init_room(&game, VIEW_W, (HouseRoom)room));
        CHECK(game.indoors && game.room == (HouseRoom)room);
        render_game(rig->renderer, &rig->sheet, &game, &fx, false);
        seen[room] = screen_hash(rig->screen);
        for (int other = 0; other < room; other++) {
            CHECK(seen[other] != seen[room]);
        }
        game_free(&game);
    }
}

/* A room narrower than the screen is centred: its picture starts that far in, and the rest of the screen is left alone. */
static void test_a_room_narrower_than_the_screen_is_centred(Rig *rig)
{
    SDL_Renderer *r = rig->renderer;
    const uint32_t black = 0xff000000u;
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    draw_room(r, &rig->sheet, HOUSE_LIVING_ROOM, -40, 0.0f);            /* 40 px in from the left */
    CHECK(screen_pixel(rig->screen, 10, 100) == black && screen_pixel(rig->screen, 60, 100) != black);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);                /* the lights drawn on the way changed it */
    SDL_RenderClear(r);
    draw_room(r, &rig->sheet, HOUSE_LIVING_ROOM, rig->sheet.rooms[HOUSE_LIVING_ROOM].width - VIEW_W + 40, 0.0f);
    CHECK(screen_pixel(rig->screen, VIEW_W - 10, 100) == black && screen_pixel(rig->screen, VIEW_W - 60, 100) != black);
}

/* What is painted in front of Bernie is a picture of its own, drawn after him, over him; a room with none draws nothing. */
static void test_what_is_in_front_of_him_is_drawn_after_him(Rig *rig)
{
    SDL_Renderer *r = rig->renderer;
    CHECK(rig->sheet.rooms[HOUSE_LIVING_ROOM].front == NULL);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    draw_room_front(r, &rig->sheet, HOUSE_LIVING_ROOM, 0);
    CHECK(screen_is_black(rig->screen));

    Game game;
    CHECK(game_init_room(&game, VIEW_W, HOUSE_LIVING_ROOM));
    const int sx = (int)game.spawn.x;
    const RoomPiece pieces[] = {
        ROOM_PLAIN(ROOM_WALL, 0, 0, 1024, 192, 0),
        ROOM_PLAIN(ROOM_FLOOR, 0, 192, 1024, 32, 0),
        ROOM_FRONT(ROOM_WALL, sx - 20, 150, 40, 50, 0),             /* over where he stands */
    };
    RoomArt art;
    CHECK(room_art_create_from(&art, r, pieces, 3, 64) && art.front != NULL);
    const RoomArt keep = rig->sheet.rooms[HOUSE_LIVING_ROOM];
    rig->sheet.rooms[HOUSE_LIVING_ROOM] = art;
    SDL_RenderClear(r);
    draw_room_front(r, &rig->sheet, HOUSE_LIVING_ROOM, 0);
    const int bx = sx;
    const int by = (int)game.spawn.y - 11;
    const uint32_t front_only = screen_pixel(rig->screen, bx, by);
    Fx fx;
    fx_init(&fx, VIEW_W, 5);
    game.camera.x = 0.0f;
    fx.front_over_him = true;                                       /* he is up on something: it is over him */
    render_game(r, &rig->sheet, &game, &fx, false);
    CHECK(screen_pixel(rig->screen, bx, by) == front_only);         /* he is behind it */
    fx.front_over_him = false;                                      /* he stands on the floor: it is behind him */
    render_game(r, &rig->sheet, &game, &fx, false);
    CHECK(screen_pixel(rig->screen, bx, by) != front_only);         /* he is drawn over it */
    rig->sheet.rooms[HOUSE_LIVING_ROOM] = keep;
    room_art_destroy(&art);
    game_free(&game);

    /* a front picture that cannot be made leaves nothing behind */
    fault_reset();
    fault_arm(FAULT_TEXTURE_FROM_SURFACE, 1);
    CHECK(!room_art_create_from(&art, r, pieces, 3, 64));
    CHECK(art.texture == NULL && art.front == NULL);
    fault_reset();
}

/* The room's pictures are made with the rest of the art: a sheet made twice, freed twice. */
static void test_the_art_can_be_destroyed_twice(Rig *rig)
{
    RoomArt art;
    CHECK(room_art_create(&art, rig->renderer, HOUSE_LIVING_ROOM));
    CHECK(art.texture != NULL && art.width == LIVING_ROOM_COLS * TILE_SIZE);
    room_art_destroy(&art);
    CHECK(art.texture == NULL);
    room_art_destroy(&art);
    CHECK(!room_art_create(&art, rig->renderer, HOUSE_ROOM_COUNT) && art.texture == NULL);       /* not a room */
}

void test_the_room_drawn(void)
{
    test_every_room_is_painted_whole();
    test_the_trees_lights_stay_off_the_presents();
    test_the_barn_doors_are_one_piece();
    test_what_nothing_paints_is_refused();
    test_a_piece_never_paints_outside_its_box();
    test_a_full_list_of_lights_takes_no_more();
    test_a_pen_shrinks_what_it_draws();
    test_a_mirrored_pen_paints_the_other_way_round();
    test_every_piece_is_drawn_smaller_than_it_is_designed();
    Rig rig;
    CHECK(rig_open(&rig));
    if (rig.open) {
        test_the_lights_blink(&rig);
        test_the_star_glows_and_cycles_its_colours(&rig);
        test_a_game_in_the_room_is_drawn_as_the_room(&rig);
        test_every_room_is_drawn_as_itself(&rig);
        test_a_room_narrower_than_the_screen_is_centred(&rig);
        test_what_is_in_front_of_him_is_drawn_after_him(&rig);
        test_the_art_can_be_destroyed_twice(&rig);
        rig_close(&rig);
    }
}
