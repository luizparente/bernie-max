#include "render/room_art.h"

#include <stdio.h>
#include <string.h>

#include "core/config.h"
#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_painters.h"
#include "world/house.h"

/* The shared kinds: one row for every RoomPieceKind. */
static const RoomPainter k_painters[ROOM_PIECE_COUNT] = {
    [ROOM_WALL] = { room_wall_paint, false },
    [ROOM_FLOOR] = { room_floor_paint, false },
    [ROOM_CEILING_LIGHT] = { room_ceiling_light_paint, false },
    [ROOM_WINDOW] = { room_window_paint, true },
    [ROOM_WREATH] = { room_wreath_paint, true },
    [ROOM_PICTURE] = { room_picture_paint, true },
    [ROOM_PLATE] = { room_plate_paint, true },
    [ROOM_LAMP] = { room_lamp_paint, true },
    [ROOM_RUG] = { room_rug_paint, false },
    [ROOM_SHADOW] = { room_shadow_paint, false },
    [ROOM_CHAIR_FRONT] = { room_chair_front_paint, true },
    [ROOM_TREE] = { room_tree_paint, true },
    [ROOM_SOFA] = { room_sofa_paint, true },
    [ROOM_PILLOW] = { room_pillow_paint, true },
    [ROOM_PLUSH] = { room_plush_paint, true },
    [ROOM_BASKET] = { room_basket_paint, true },
    [ROOM_GIFT] = { room_gift_paint, true },
    [ROOM_CHAIR_SIDE] = { room_chair_side_paint, true },
    [ROOM_TABLE] = { room_table_paint, true },
    [ROOM_RUNNER] = { room_runner_paint, true },
    [ROOM_CUP] = { room_cup_paint, true },
    [ROOM_PAPERS] = { room_papers_paint, false },
    [ROOM_VASE] = { room_vase_paint, true },
    [ROOM_BENCH] = { room_bench_paint, true },
    [ROOM_DOOR] = { room_door_paint, true },
};

/* Each room's own kinds: one set per room, in the order of the ranges (ROOM_KIND_STAIRCASE, ...). */
static const RoomPainterSet *(*const k_sets[])(void) = {
    room_staircase_painters,
    room_upper_staircase_painters,
    room_bedroom_painters,
    room_playroom_painters,
    room_kitchen_painters,
};

const RoomPainter *room_painter(int kind)
{
    if (kind >= 0 && kind < ROOM_PIECE_COUNT) {
        return &k_painters[kind];
    }
    const int set = kind / ROOM_KIND_STRIDE - 1;
    const int index = kind % ROOM_KIND_STRIDE;
    if (kind < ROOM_KIND_STRIDE || set >= (int)(sizeof k_sets / sizeof k_sets[0]) || index >= k_sets[set]()->count) {
        return NULL;
    }
    return &k_sets[set]()->painters[index];
}

#define OUTLINE_STRENGTH 200            /* how much of the ink an outline takes, of 256 */

/* One piece, painted onto the room (`room`). False when the piece's own surface cannot be made. */
static bool paint_piece(SDL_Surface *room, RoomLights *lights, const RoomPiece *piece)
{
    const RoomPainter *painter = room_painter(piece->kind);
    if (painter == NULL) {
        fprintf(stderr, "room: nothing paints a piece of kind %d\n", piece->kind);
        return false;
    }
    if (!painter->outlined) {
        const RoomPen pen = { room, piece->x, piece->y, piece->dw, piece->dh, piece->x, piece->y, lights,
                              piece->w, piece->h, false };
        painter->paint(&pen, piece->variant);
        return true;
    }
    /* On a surface of its own with a margin, so that the outline has somewhere to go. */
    SDL_Surface *own = paint_surface(piece->w + 2, piece->h + 2);
    if (own == NULL) {
        return false;
    }
    const RoomPen pen = { own, 1, 1, piece->dw, piece->dh, piece->x, piece->y, lights, piece->w, piece->h, false };
    painter->paint(&pen, piece->variant);
    paint_outline(own, (SDL_Rect){ 0, 0, own->w, own->h }, ROOM_INK, OUTLINE_STRENGTH);
    SDL_Rect at = { piece->x - 1, piece->y - 1, own->w, own->h };
    SDL_BlitSurface(own, NULL, room, &at);
    SDL_FreeSurface(own);
    return true;
}

SDL_Surface *room_art_paint_pieces(const RoomPiece *pieces, int count, int cols, RoomLayer layer, RoomLights *lights)
{
    SDL_Surface *room = paint_surface(cols * TILE_SIZE, SCREEN_H);
    if (room == NULL) {
        return NULL;
    }
    lights->count = 0;
    for (int i = 0; i < count; i++) {
        const bool wanted = layer == ROOM_LAYER_ALL || (layer == ROOM_LAYER_FRONT) == (pieces[i].front != 0);
        if (wanted && !paint_piece(room, lights, &pieces[i])) {
            SDL_FreeSurface(room);
            return NULL;
        }
    }
    return room;
}

SDL_Surface *room_art_paint(HouseRoom which, RoomLights *lights)
{
    const RoomDef *def = house_room(which);
    return def == NULL ? NULL : room_art_paint_pieces(def->pieces, def->piece_count, def->cols, ROOM_LAYER_ALL, lights);
}

bool room_art_create_from(RoomArt *art, SDL_Renderer *renderer, const RoomPiece *pieces, int count, int cols)
{
    memset(art, 0, sizeof *art);
    bool has_front = false;
    for (int i = 0; i < count; i++) {
        has_front = has_front || pieces[i].front != 0;
    }
    SDL_Surface *room = room_art_paint_pieces(pieces, count, cols, has_front ? ROOM_LAYER_BACK : ROOM_LAYER_ALL, &art->lights);
    art->width = room != NULL ? room->w : 0;
    art->height = room != NULL ? room->h : 0;
    art->texture = paint_texture(renderer, room);
    if (art->texture != NULL && has_front) {
        RoomLights unused;                      /* what blinks is told by the back picture only */
        art->front = paint_texture(renderer, room_art_paint_pieces(pieces, count, cols, ROOM_LAYER_FRONT, &unused));
    }
    if (art->texture == NULL || (has_front && art->front == NULL)) {
        room_art_destroy(art);
        return false;
    }
    return true;
}

bool room_art_create(RoomArt *art, SDL_Renderer *renderer, HouseRoom which)
{
    const RoomDef *def = house_room(which);
    if (def == NULL) {
        memset(art, 0, sizeof *art);
        return false;
    }
    return room_art_create_from(art, renderer, def->pieces, def->piece_count, def->cols);
}

void room_art_destroy(RoomArt *art)
{
    if (art->texture != NULL) {
        SDL_DestroyTexture(art->texture);
    }
    if (art->front != NULL) {
        SDL_DestroyTexture(art->front);
    }
    memset(art, 0, sizeof *art);
}
