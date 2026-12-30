/*
 * sprite_hat.[ch] - The hats (see sprite_hat.h).
 */
#include "render/sprite_hat.h"

#include "render/paint.h"

enum {
    HAT_TONES = 9,
    ART_W = 22,             /* a bitmap's width... */
    ART_X = 4               /* ...and where in the box it starts */
};

/* One hat: its colours (glyphs '1' to '9': '1' the lightest of its main stuff, then darker, then its trimmings; any letter is the game's palette), and its two views, each with the row of the box it starts at; `side_dx` moves the side view along his head (less than 0: back), so that the cone, without the tip that hangs behind it, is over the middle of it. */
typedef struct HatArt {
    uint32_t tones[HAT_TONES];
    const Bitmap *side, *back;
    int side_y, back_y;
    int side_dx;
} HatArt;

/* Santa's: the cone flops back and ends in its pompom. */
BITMAP(k_santa_side,
       "........KKKKK.........",
       ".....KKK21112KK.......",
       "...KK2222221112K......",
       "..K222333222211K......",
       ".K2233KK32222211K.....",
       ".K233K.K32222221K.....",
       ".KKKKK.K322222221K....",
       "KWWwK.K33222222211K...",
       "KWwcK..KKKKKKKKKKKKKK.",
       "KwccK.KwWWWwWWWwWWWwWK",
       ".KKK..KcwwwcwwwcwwwcwK",
       ".......KKKKKKKKKKKKKK.");

BITMAP(k_santa_back,
       ".........KKKKK........",
       ".......KK21112KK......",
       "......K222222112K.....",
       ".....K32222222211K....",
       ".....K32233222221K....",
       "....K3322KK322221K....",
       "....K332KWWK322221K...",
       "...K332KWWwcK222221K..",
       "...KKKKKWwccKKKKKKKK..",
       "..KwWWwWKKKKWWwWWwWK..",
       "..KcwwcwwwcwwwcwwwcwK.",
       "...KKKKKKKKKKKKKKKKK..");

/* A knitted bobble hat, one white stripe. */
BITMAP(k_bobble_side,
       ".........KKK..........",
       "........KWWwK.........",
       ".......KWWWwcK........",
       ".......KwWwwcK........",
       "........KcccK.........",
       "......KKK222KKK.......",
       ".....K322221222K......",
       "....K32232221221K.....",
       "....K55w55w55w55K.....",
       "...K3323222322122K....",
       "...K3223222322212K....",
       "..KKKKKKKKKKKKKKKKK...",
       "..K2132132132132132K..",
       "..K3243243243243243K..",
       "...KKKKKKKKKKKKKKKK...");

/* An elf's: a red band and a brass bell on the bent tip. */
BITMAP(k_elf_side,
       "......KKKKKK..........",
       "....KK221111KK........",
       "...K3322222211K.......",
       "..K33KKK3222221K......",
       "..K3K..K33222221K.....",
       "..KYK..K332222221K....",
       ".K5YYK.K3322222221K...",
       ".K6YYK.KK3322222221K..",
       "..KKK..KKKKKKKKKKKKKK.",
       "......K77777777777777K",
       "......Kr7r7r7r7r7r7r7K",
       ".......KKKKKKKKKKKKKK.");

BITMAP(k_elf_back,
       ".......KKKKKK.........",
       ".....KK222111KK.......",
       "....K3222222211K......",
       "....K32222222211K.....",
       "...K332KK22222221K....",
       "...K33K55K2222221K....",
       "...K33K5YYK222221K....",
       "..KKKKK6YYKKKKKKKKKK..",
       "..K7777KKK777777777K..",
       "..Kr7r7r7r7r7r7r7rrK..",
       "...KKKKKKKKKKKKKKKKK..");

/* A trapper hat: leather, fur turned up in front, a flap over each ear. */
BITMAP(k_trapper_side,
       ".......KKKKKKKK.......",
       ".....KK22211112KK.....",
       "....K322222KKKKKKK....",
       "....K32222K5655565K...",
       "...K332222K6565656K...",
       "..KKKKKKKKK6656566KK..",
       ".K65556555K767676655K.",
       ".K7656565667777777665K",
       ".K776666766676667667K.",
       "..K556KKKKKKKKKKKKKKK.",
       ".K65556K..............",
       ".K76556K..............",
       ".K77566K..............",
       "..K7766K..............",
       "...KKKK...............");

BITMAP(k_trapper_back,
       ".......KKKKKKKK.......",
       ".....KK22211112KK.....",
       "....K322222221112K....",
       "....K322223222212K....",
       "...K3322223222221K....",
       "..KKKKKKKKKKKKKKKKKK..",
       ".K655565556555655565K.",
       ".K765656565656565656K.",
       ".K776667666766676667K.",
       "..K556KKKKKKKKKK655K..",
       ".K65556K......K65556K.",
       ".K76556K......K76556K.",
       ".K77566K......K77566K.",
       "..K7766K......K7766K..",
       "...KKKK........KKKK...");

/* A baseball cap; from behind, his hair in the gap over the strap. */
BITMAP(k_cap_side,
       ".........KK...........",
       "......KKK23KKK........",
       ".....K322321112K......",
       "....K332232225512K....",
       "....K3222322255521K...",
       "...K33222322225521K...",
       "...K33222322222221KKK.",
       "...K33322322222221111K",
       "...KKKKKKKKKKK3333333K",
       "...............KKKKKK.");

BITMAP(k_cap_back,
       ".........KKK..........",
       "......KKK232KKK.......",
       ".....K332232211K......",
       "....K33222322211K.....",
       "....K332223222211K....",
       "...K3322223222221K....",
       "...K332KKKKKKKK221K...",
       "...K33KHHjjHHHHK21K...",
       "...KKK2222222222KKK...",
       "......KKKKKKKKKK......");

/* A top hat with a red band and a gold buckle. */
BITMAP(k_top_hat_side,
       ".....KKKKKKKKKKKK.....",
       "....K322222222211K....",
       "....K332222222211K....",
       "....K332222222211K....",
       ".....K33222222211K....",
       ".....K33222222211K....",
       ".....K33222222211K....",
       ".....K6655557755K.....",
       ".....K6655557755K.....",
       "..KKKK6655555555KKKK..",
       ".K1122222222222222111K",
       "..K33333333333333333K.",
       "...KKKKKKKKKKKKKKKKK..");

BITMAP(k_top_hat_back,
       ".....KKKKKKKKKKKK.....",
       "....K322222222211K....",
       "....K332222222211K....",
       "....K332222222211K....",
       ".....K33222222211K....",
       ".....K33222222211K....",
       ".....K33222222211K....",
       ".....K6655555555K.....",
       ".....K6655555555K.....",
       "..KKKK6655555555KKKK..",
       ".K1122222222222222111K",
       "..K33333333333333333K.",
       "...KKKKKKKKKKKKKKKKK..");

/* A cowboy hat, the brim turned up at the sides. */
BITMAP(k_cowboy_side,
       ".......KKK...KKK......",
       "......K212KKK211K.....",
       ".....K3222232211K.....",
       ".....K33222222211K....",
       ".....K33222222221K....",
       ".KKK.K33222222221K.KKK",
       "K122KK55555555565KK11K",
       "K3222K55555555555K122K",
       ".K322222222222222222K.",
       "..K3333333333333333K..",
       "...KKKKKKKKKKKKKKKK...");

BITMAP(k_cowboy_back,
       ".......KKK...KKK......",
       "......K212KKK211K.....",
       ".....K3222232211K.....",
       ".....K33222222211K....",
       ".....K33222222221K....",
       ".KKK.K33222222221K.KKK",
       "K122KK55555555555KK11K",
       "K3222K55555555555K122K",
       ".K322222222222222222K.",
       "..K3333333333333333K..",
       "...KKKKKKKKKKKKKKKK...");

/* A viking helmet: steel, brass and two horns. */
BITMAP(k_viking_side,
       ".KK................KK.",
       "K77K..............K77K",
       "K87K....KKKKKK....K77K",
       "K887K.KK221112KK.K778K",
       ".K887K322551112K7788K.",
       "..K88K322551122K788K..",
       "...K8K332551122K88K...",
       "...KKK332552222KKK....",
       "...K65555555555555K...",
       "...K66656656656656K...",
       "....KKKKKKKKKKKKKKK...");

BITMAP(k_viking_back,
       ".KK................KK.",
       "K77K..............K77K",
       "K87K....KKKKKK....K77K",
       "K887K.KK225112KK.K778K",
       ".K887K322251112K7788K.",
       "..K88K322251122K788K..",
       "...K8K332251122K88K...",
       "...KKK332252222KKK....",
       "...K65555555555555K...",
       "...K66656656656656K...",
       "....KKKKKKKKKKKKKKK...");

/* A crown: gold, with a ruby and a sapphire (an emerald behind). */
BITMAP(k_crown_side,
       "...KK.....KK.....KK...",
       "..K12K...K12K...K12K..",
       "..K32K...K32K...K32K..",
       "...K2K..K2112K..K2K...",
       "...K32KK322112KK22K...",
       "...K33232222212122K...",
       "...K33255222662212K...",
       "...K33555222666212K...",
       "...K33232222322221K...",
       "...K43333333333332K...",
       "....KKKKKKKKKKKKKK....");

BITMAP(k_crown_back,
       "...KK.....KK.....KK...",
       "..K12K...K12K...K12K..",
       "..K32K...K32K...K32K..",
       "...K2K..K2112K..K2K...",
       "...K32KK322112KK22K...",
       "...K33232222212122K...",
       "...K33222277222212K...",
       "...K33222277222212K...",
       "...K33232222322221K...",
       "...K43333333333332K...",
       "....KKKKKKKKKKKKKK....");

/* The knight's helmet, its visor up: his face shows. A mustard plume (the user, 2026-12-30) sweeps back from the crown. */
BITMAP(k_helm_side,
       "......KKKKKK..........",
       "....KK877778KK........",
       "..KK9888877778K.......",
       ".K99888KK8887KK.......",
       ".K98K.KKKKK56KK.KKKK..",
       ".K98KK32222111KK2111K.",
       ".K9KK4322221KK322K21K.",
       "..KK43321122K322K221K.",
       "...K4332112K432K222K..",
       "...K43321225K443333K..",
       "...K43322226KKKKKKK...",
       "...K433225K...........",
       "...K433225K...........",
       "...K443226K...........",
       "....K443226K..........",
       ".....K443226K.........",
       "......KK44332222KK....");

BITMAP(k_helm_back,
       ".........KKKK.........",
       "........K8778K........",
       "........K9877K........",
       "........K9887K........",
       "......KKK9887KKK......",
       "....KK433988722KK.....",
       "...K4332K9887K2211K...",
       "...K4332K9887K2221K...",
       "...K4332K9887K2221K...",
       "...K4332K9987K2221K...",
       "...K6655K9987K5555K...",
       "...K4332K9987K2221K...",
       "...K43322K98K22221K...",
       "...K433222KK222221K...",
       "....K43322222221K.....",
       ".....K433222221K......",
       "......K4332221K.......");

static const HatArt k_hats[HAT_COUNT] = {
    [HAT_SANTA] = { { 0xf0564a, 0xd42a2c, 0xa01c28, 0x701322 }, &k_santa_side, &k_santa_back, 3, 3, -3 },
    [HAT_BOBBLE] = { { 0x6ea8f0, 0x3f74cc, 0x2a4f98, 0x1c3570, 0xffffff }, &k_bobble_side, &k_bobble_side, 0, 0 },
    [HAT_ELF] = { { 0x5cc46a, 0x2f9a4a, 0x1f6a3a, 0x14472a, 0xffd23f, 0xc8922a, 0xe0352b }, &k_elf_side, &k_elf_back, 3, 4, -3 },
    [HAT_TRAPPER] = { { 0xb07a48, 0x8a5832, 0x643c22, 0x472918, 0xf3e3c8, 0xd8bd96, 0xa98660 }, &k_trapper_side, &k_trapper_back, 5, 5, 0 },
    [HAT_CAP] = { { 0xff7a5c, 0xe0432f, 0xac2a2a, 0x781c26, 0xffffff }, &k_cap_side, &k_cap_back, 5, 5, 0 },
    [HAT_TOP_HAT] = { { 0x5d5870, 0x38343f, 0x27232f, 0x18141e, 0xe0352b, 0x9c1f27, 0xffd23f }, &k_top_hat_side, &k_top_hat_back, 2, 2, 0 },
    [HAT_COWBOY] = { { 0xd79a5c, 0xb0703a, 0x845028, 0x5c351c, 0xe0352b, 0xffd23f }, &k_cowboy_side, &k_cowboy_back, 4, 4, 0 },
    [HAT_VIKING] = { { 0xdfe7f2, 0xa9b4c8, 0x76819c, 0x505a76, 0xffd23f, 0xc8922a, 0xfff4d8, 0xe0cba0, 0xa98660 }, &k_viking_side, &k_viking_back, 4, 4, 0 },
    [HAT_CROWN] = { { 0xfff3a8, 0xffd23f, 0xe0a22c, 0xa86c1c, 0xe0352b, 0x3f74cc, 0x2f9a4a }, &k_crown_side, &k_crown_back, 4, 4, 0 },
    [HAT_KNIGHT] = { { 0xffffff, 0xd0daec, 0x909ebd, 0x525d80, 0xffd23f, 0xc8922a, 0xeac552, 0xc99a22, 0x8c6516 }, &k_helm_side, &k_helm_back, 5, 5, 0 },
};

bool hat_colour(Hat hat, char glyph, uint32_t *rgb)
{
    if (glyph >= '1' && glyph <= '9') {
        *rgb = k_hats[hat].tones[glyph - '1'];
        return true;
    }
    return palette_lookup(glyph, rgb);
}

static void paint_hat(SDL_Surface *s, int x, int y, int arg)
{
    const Hat hat = (Hat)(1 + arg / HAT_VIEWS);
    const HatArt *art = &k_hats[hat];
    const bool from_behind = arg % HAT_VIEWS == HAT_BACK;
    const Bitmap *bitmap = from_behind ? art->back : art->side;
    const int top = y + (from_behind ? art->back_y : art->side_y);
    const int left = x + ART_X + (from_behind ? 0 : art->side_dx);
    for (int row = 0; row < bitmap->rows; row++) {
        for (int col = 0; col < ART_W; col++) {
            uint32_t rgb = 0;
            if (hat_colour(hat, bitmap->lines[row][col], &rgb)) {
                paint_put(s, left + col, top + row, rgb, 255);
            }
        }
    }
}

void hat_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < (HAT_COUNT - 1) * HAT_VIEWS; i++) {
        sprite_define(defs, SPRITE_HAT_0 + i, HAT_W, HAT_H, paint_hat, i);
    }
}

SpriteId sprite_hat(Hat hat, HatView view)
{
    return (SpriteId)(SPRITE_HAT_0 + ((int)hat - 1) * HAT_VIEWS + (int)view);
}
