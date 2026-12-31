#include "render/sprites.h"

#include "core/config.h"
#include "render/outfit_dye.h"
#include "render/paint.h"
#include "render/sprite_armor.h"
#include "render/sprite_barney.h"
#include "render/sprite_bernie.h"
#include "render/sprite_claire.h"
#include "render/sprite_seated.h"
#include "render/sprite_boomerang.h"
#include "render/sprite_cane.h"
#include "render/sprite_catacomb_tiles.h"
#include "render/sprite_cemetery_tiles.h"
#include "render/sprite_icy_sword.h"
#include "render/sprite_cave_tiles.h"
#include "render/sprite_mine_tiles.h"
#include "render/sprite_falls_ledge.h"
#include "render/sprite_clock_tiles.h"
#include "render/sprite_halls_tiles.h"
#include "render/sprite_village_tiles.h"
#include "render/sprite_pass_tiles.h"
#include "render/sprite_wreck_tiles.h"
#include "render/sprite_fort_tiles.h"
#include "render/sprite_hotsprings_tiles.h"
#include "render/sprite_stables_tiles.h"
#include "render/sprite_workshop_tiles.h"
#include "render/sprite_lake_tiles.h"
#include "render/sprite_coin.h"
#include "render/sprite_goal.h"
#include "render/sprite_ladder.h"
#include "render/sprite_biplane.h"
#include "render/sprite_slide.h"
#include "render/sprite_hat.h"
#include "render/sprite_penguin.h"
#include "render/sprite_present.h"
#include "render/sprite_puff.h"
#include "render/item_icons.h"
#include "render/sprite_shadow.h"
#include "render/sprite_snowball.h"
#include "render/sprite_snowman.h"
#include "render/sprite_tiles.h"
#include "render/sprite_tree.h"

#define ATLAS_WIDTH 256

static SpriteDef g_defs[SPRITE_COUNT];

static void define_sprites(void)
{
    memset(g_defs, 0, sizeof g_defs);
    bernie_sprites_define(g_defs);
    claire_sprites_define(g_defs);
    barney_sprites_define(g_defs);
    seated_sprites_define(g_defs);
    hat_sprites_define(g_defs);
    goal_sprites_define(g_defs);
    biplane_sprites_define(g_defs);
    slide_sprites_define(g_defs);
    snowball_sprites_define(g_defs);
    shadow_sprites_define(g_defs);
    tiles_sprites_define(g_defs);
    cave_tiles_sprites_define(g_defs);
    lake_tiles_sprites_define(g_defs);
    village_tiles_sprites_define(g_defs);
    workshop_tiles_sprites_define(g_defs);
    pass_tiles_sprites_define(g_defs);
    wreck_tiles_sprites_define(g_defs);
    fort_tiles_sprites_define(g_defs);
    stables_tiles_sprites_define(g_defs);
    mine_tiles_sprites_define(g_defs);
    falls_ledge_sprites_define(g_defs);
    clock_tiles_sprites_define(g_defs);
    hotsprings_tiles_sprites_define(g_defs);
    halls_tile_sprites_define(g_defs);
    catacomb_tile_sprites_define(g_defs);
    cemetery_tile_sprites_define(g_defs);
    present_sprites_define(g_defs);
    ladder_sprites_define(g_defs);
    coin_sprites_define(g_defs);
    puff_sprites_define(g_defs);
    cane_sprites_define(g_defs);
    icy_sword_sprites_define(g_defs);
    boomerang_sprites_define(g_defs);
    penguin_sprites_define(g_defs);
    tree_sprites_define(g_defs);
    snowman_sprites_define(g_defs);
}

/* Whether a sprite is hand-drawn character art that gets the moonlit finish. */
static bool wants_polish(SpriteId id)
{
    return id < SPRITE_TILE_SNOW_0 || id >= SPRITE_CLAIRE_0 ||
           (id >= SPRITE_GOAL_TOP && id <= SPRITE_BOOMERANG_STAND_LAST);
}

char sprites_swap_leg_glyph(char glyph)
{
    switch (glyph) {
    case 'T': return 'U';
    case 'U': return 'T';
    case 'B': return 'F';
    case 'F': return 'B';
    case 'b': return 'f';
    case 'f': return 'b';
    case '8': return '0';           /* (Barney's) */
    case '0': return '8';
    case '9': return '6';
    case '6': return '9';
    default: return glyph;
    }
}

bool sprites_blit_bitmap(SDL_Surface *surface, const Bitmap *bitmap,
                         int dst_x, int dst_y, bool swap_legs)
{
    const size_t width = strlen(bitmap->lines[0]);

    for (int row = 0; row < bitmap->rows; row++) {
        const char *line = bitmap->lines[row];
        if (strlen(line) != width) {
            fprintf(stderr, "sprite art error: row %d is %zu wide, expected %zu"
                    " (\"%s\")\n", row, strlen(line), width, line);
            return false;
        }
        for (size_t col = 0; col < width; col++) {
            uint32_t rgb;
            const char glyph = swap_legs ? sprites_swap_leg_glyph(line[col]) : line[col];
            if (glyph == '.') {
                continue;
            }
            if (!palette_lookup(glyph, &rgb)) {
                fprintf(stderr, "sprite art error: unknown glyph '%c'\n",
                        glyph);
                return false;
            }
            paint_put(surface, dst_x + (int)col, dst_y + row, rgb, 255);
        }
    }
    return true;
}

/*
 * The moonlit finish for hand-drawn sprites, applied to the finished pixels
 * so every pose gets it without being redrawn:
 *  - "selective outlining": the near-black outline takes a dark shade of the
 *    colour it borders (a plum line round skin, a deep green round the shirt)
 *    instead of one flat black, which is what makes old art feel modern;
 *  - rim light: edges facing the moon (upper right) catch a cool blue-white
 *    glint, and the top edge a warm one;
 *  - edges facing away sink toward violet.
 */
#define OUTLINE_RGB     0x1b1018

#define OUTLINE_FALLBACK 0x160f26

#define OUTLINE_INK     0x140c2e

#define RIM_MOON        0xcfe4ff

#define RIM_TOP         0xfff4d8

#define SHADE_SIDE      0x3a2d6e

#define SHADE_BOTTOM    0x2a2060

#define POLISH_MAX      48

typedef struct Texel {
    uint32_t rgb;
    int alpha;
} Texel;

static void polish_sprite(SDL_Surface *s, SDL_Rect r)
{
    Texel copy[POLISH_MAX][POLISH_MAX];

    r.w = r.w < POLISH_MAX ? r.w : POLISH_MAX;     /* never past the copy's end */
    r.h = r.h < POLISH_MAX ? r.h : POLISH_MAX;
    for (int y = 0; y < r.h; y++) {
        for (int x = 0; x < r.w; x++) {
            copy[y][x] = (Texel){ 0, 0 };
            (void)paint_get(s, r.x + x, r.y + y, &copy[y][x].rgb,
                            &copy[y][x].alpha);
        }
    }

    static const int k_dx[4] = { 0, 1, 0, -1 };    /* up, right, down, left */
    static const int k_dy[4] = { -1, 0, 1, 0 };

    for (int y = 0; y < r.h; y++) {
        for (int x = 0; x < r.w; x++) {
            const Texel t = copy[y][x];
            if (t.alpha == 0) {
                continue;
            }
            bool edge[4];           /* neighbour is empty or outline */
            int sum_r = 0;
            int sum_g = 0;
            int sum_b = 0;
            int fills = 0;
            for (int d = 0; d < 4; d++) {
                const int nx = x + k_dx[d];
                const int ny = y + k_dy[d];
                Texel n = { 0, 0 };
                if (nx >= 0 && ny >= 0 && nx < r.w && ny < r.h) {
                    n = copy[ny][nx];
                }
                edge[d] = n.alpha == 0 || n.rgb == OUTLINE_RGB;
                if (n.alpha != 0 && n.rgb != OUTLINE_RGB) {
                    sum_r += rgb_r(n.rgb);
                    sum_g += rgb_g(n.rgb);
                    sum_b += rgb_b(n.rgb);
                    fills++;
                }
            }

            uint32_t rgb = t.rgb;
            if (t.rgb == OUTLINE_RGB) {
                rgb = OUTLINE_FALLBACK;
                if (fills > 0) {
                    const uint32_t avg = ((uint32_t)(sum_r / fills) << 16) |
                                         ((uint32_t)(sum_g / fills) << 8) |
                                         (uint32_t)(sum_b / fills);
                    rgb = rgb_mix(avg, OUTLINE_INK, 190);
                }
            } else {
                if (edge[1]) {
                    rgb = rgb_mix(rgb, RIM_MOON, 64);
                }
                if (edge[0]) {
                    rgb = rgb_mix(rgb, RIM_TOP, 34);
                }
                if (edge[3] && !edge[1]) {
                    rgb = rgb_mix(rgb, SHADE_SIDE, 38);
                }
                if (edge[2]) {
                    rgb = rgb_mix(rgb, SHADE_BOTTOM, 44);
                }
            }
            paint_put(s, r.x + x, r.y + y, rgb, t.alpha);
        }
    }
}

/* Places every sprite left-to-right, wrapping rows; returns atlas height. */
static int layout_atlas(const SpriteDef defs[SPRITE_COUNT], SDL_Rect rects[SPRITE_COUNT])
{
    int x = 0;
    int y = 0;
    int row_height = 0;

    for (int id = 0; id < SPRITE_COUNT; id++) {
        const SpriteDef *def = &defs[id];
        if (x + def->w > ATLAS_WIDTH) {
            x = 0;
            y += row_height;
            row_height = 0;
        }
        rects[id] = (SDL_Rect){ x, y, def->w, def->h };
        x += def->w;
        row_height = def->h > row_height ? def->h : row_height;
    }
    return y + row_height;
}

/* One sprite, in `outfit` when there is one (for Bernie's own pictures). */
static bool paint_def(SDL_Surface *surface, SDL_Rect rect, SpriteId id, const SpriteDef *def, const Outfit *outfit)
{
    const bool armored = outfit != NULL && outfit_costume(outfit) == COSTUME_KNIGHT;
    if (def->paint != NULL) {
        def->paint(surface, rect.x, rect.y, def->arg + (armored ? ARMOR_ARG : 0));
    } else {
        if (def->layer_count == 0) {
            fprintf(stderr, "sprite %d has no definition\n", (int)id);
            return false;
        }
        for (int i = 0; i < def->layer_count; i++) {
            const Layer *layer = &def->layers[i];
            if (armored) {
                armor_blit_layer(surface, layer, rect.x, rect.y);
                continue;
            }
            if (!sprites_blit_bitmap(surface, layer->bitmap, rect.x + layer->x,
                                     rect.y + layer->y, layer->swap_legs)) {
                return false;
            }
        }
    }
    if (outfit != NULL) {
        outfit_dye(surface, rect, outfit);
    }
    if (wants_polish(id)) {
        polish_sprite(surface, rect);
    }
    return true;
}

bool sprites_paint_def(SDL_Surface *surface, SDL_Rect rect, SpriteId id, const SpriteDef *def)
{
    return paint_def(surface, rect, id, def, NULL);
}

SDL_Surface *sprites_build_atlas(const SpriteDef defs[SPRITE_COUNT], SDL_Rect rects[SPRITE_COUNT])
{
    SDL_Surface *surface = paint_surface(ATLAS_WIDTH, layout_atlas(defs, rects));
    if (surface == NULL) {
        return NULL;
    }

    for (int id = 0; id < SPRITE_COUNT; id++) {
        if (!sprites_paint_def(surface, rects[id], (SpriteId)id, &defs[id])) {
            SDL_FreeSurface(surface);
            return NULL;
        }
    }
    return surface;
}

/* ---- What Bernie wears ---------------------------------------------------------- */

/* The pictures with his clothes in them: his own frames, and his half of the riders on the sledge. */
static bool wears_the_outfit(int id)
{
    return id < SPRITE_PLAYER_0 + PF_COUNT ||
           (id >= SPRITE_SEATED_0 && id < SPRITE_SEATED_0 + (SEATED_BERNIE + 1) * SEATED_LOOKS * SEATED_TILTS);
}

SDL_Rect sprites_wardrobe_cell(int piece, int index)
{
    return (SDL_Rect){ index * SPRITE_PLAYER_SIZE, piece * SPRITE_PLAYER_SIZE, SPRITE_PLAYER_SIZE, SPRITE_PLAYER_SIZE };
}

/* A row for each piece: him, standing, in each of its garments with the rest of `outfit`. */
static SDL_Texture *paint_wardrobe(SDL_Renderer *renderer, const Outfit *outfit)
{
    int most = 0;
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        most = outfit_count(piece) > most ? outfit_count(piece) : most;
    }
    SDL_Surface *surface = paint_surface(most * SPRITE_PLAYER_SIZE, OUTFIT_PIECES * SPRITE_PLAYER_SIZE);
    if (surface == NULL) {
        return NULL;
    }
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        for (int i = 0; i < outfit_count(piece); i++) {
            Outfit tried = *outfit;
            outfit_wear(&tried, piece, i);
            (void)paint_def(surface, sprites_wardrobe_cell(piece, i), (SpriteId)PF_IDLE_0, &g_defs[PF_IDLE_0], &tried);
        }
    }
    return paint_texture(renderer, surface);
}

bool sprites_dress(SpriteSheet *sheet, SDL_Renderer *renderer, const Outfit *outfit)
{
    for (int id = 0; id < SPRITE_COUNT; id++) {
        if (wears_the_outfit(id)) {
            SDL_FillRect(sheet->atlas_art, &sheet->rects[id], 0);
            (void)paint_def(sheet->atlas_art, sheet->rects[id], (SpriteId)id, &g_defs[id], outfit);     /* (painted once already: its art is sound) */
        }
    }
    SDL_Texture *atlas = paint_texture_keep(renderer, sheet->atlas_art);
    SDL_Texture *wardrobe = paint_wardrobe(renderer, outfit);
    const bool done = atlas != NULL && wardrobe != NULL;
    SDL_Texture *const old_atlas = done ? sheet->atlas : atlas;
    SDL_Texture *const old_wardrobe = done ? sheet->wardrobe : wardrobe;
    if (done) {
        sheet->atlas = atlas;
        sheet->wardrobe = wardrobe;
        sheet->outfit = *outfit;
    }
    if (old_atlas != NULL) {
        SDL_DestroyTexture(old_atlas);
    }
    if (old_wardrobe != NULL) {
        SDL_DestroyTexture(old_wardrobe);
    }
    return done;
}

bool sprites_create(SpriteSheet *sheet, SDL_Renderer *renderer, int view_w)
{
    memset(sheet, 0, sizeof *sheet);
    if (view_w < MIN_SCREEN_W) {
        return false;
    }
    sheet->view_w = view_w;

    define_sprites();
    sheet->atlas_art = sprites_build_atlas(g_defs, sheet->rects);
    if (sheet->atlas_art == NULL) {
        return false;
    }
    const Outfit own = outfit_default();

    if (!sprites_dress(sheet, renderer, &own) ||
        !lighting_create(&sheet->lighting, renderer, view_w) ||
        !backdrop_create(&sheet->backdrop, renderer, view_w) ||
        !backdrop_cave_create(&sheet->cave_backdrop, renderer, view_w) ||
        !backdrop_lake_create(&sheet->lake_backdrop, renderer, view_w) ||
        !backdrop_falls_create(&sheet->falls_backdrop, renderer, view_w) ||
        !backdrop_hotsprings_create(&sheet->hotsprings_backdrop, renderer, view_w) ||
        !backdrop_pass_create(&sheet->pass_backdrop, renderer, view_w) ||
        !backdrop_wreck_create(&sheet->wreck_backdrop, renderer, view_w) ||
        !backdrop_fort_create(&sheet->fort_backdrop, renderer, view_w) ||
        !backdrop_stables_create(&sheet->stables_backdrop, renderer, view_w) ||
        !backdrop_mine_create(&sheet->mine_backdrop, renderer, view_w) ||
        !backdrop_village_create(&sheet->village_backdrop, renderer, view_w) ||
        !backdrop_workshop_create(&sheet->workshop_backdrop, renderer, view_w) ||
        !backdrop_clocktower_create(&sheet->clock_backdrop, renderer, view_w) ||
        !backdrop_sky_create(&sheet->sky_backdrop, renderer, view_w) ||
        !backdrop_slide_create(&sheet->slide_backdrop, renderer, view_w) ||
        !backdrop_halls_create(&sheet->halls_backdrop, renderer, view_w)) {
        sprites_destroy(sheet);
        return false;
    }
    sheet->halls_capture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, view_w, SCREEN_H);      /* (a renderer that cannot: the mirrors stay blank) */
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        if (!room_art_create(&sheet->rooms[room], renderer, (HouseRoom)room)) {
            sprites_destroy(sheet);
            return false;
        }
    }
    sheet->items = item_icons_create(renderer, sheet);      /* (a renderer that cannot: their squares stay bare) */
    return true;
}

void sprites_destroy(SpriteSheet *sheet)
{
    if (sheet->atlas != NULL) {
        SDL_DestroyTexture(sheet->atlas);
    }
    if (sheet->wardrobe != NULL) {
        SDL_DestroyTexture(sheet->wardrobe);
    }
    if (sheet->items != NULL) {
        SDL_DestroyTexture(sheet->items);
    }
    SDL_FreeSurface(sheet->atlas_art);
    for (int room = 0; room < HOUSE_ROOM_COUNT; room++) {
        room_art_destroy(&sheet->rooms[room]);
    }
    backdrop_destroy(&sheet->backdrop);
    backdrop_cave_destroy(&sheet->cave_backdrop);
    backdrop_lake_destroy(&sheet->lake_backdrop);
    backdrop_falls_destroy(&sheet->falls_backdrop);
    backdrop_hotsprings_destroy(&sheet->hotsprings_backdrop);
    backdrop_pass_destroy(&sheet->pass_backdrop);
    backdrop_wreck_destroy(&sheet->wreck_backdrop);
    backdrop_fort_destroy(&sheet->fort_backdrop);
    backdrop_halls_destroy(&sheet->halls_backdrop);
    if (sheet->halls_capture != NULL) {
        SDL_DestroyTexture(sheet->halls_capture);
    }
    backdrop_stables_destroy(&sheet->stables_backdrop);
    backdrop_mine_destroy(&sheet->mine_backdrop);
    backdrop_village_destroy(&sheet->village_backdrop);
    backdrop_workshop_destroy(&sheet->workshop_backdrop);
    backdrop_clocktower_destroy(&sheet->clock_backdrop);
    backdrop_sky_destroy(&sheet->sky_backdrop);
    backdrop_slide_destroy(&sheet->slide_backdrop);
    lighting_destroy(&sheet->lighting);
    memset(sheet, 0, sizeof *sheet);
}
