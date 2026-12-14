/*
 * test_claire_draw.c - Claire's sprites (render/sprite_claire.c): her shoes are red in every pose, in every frame (the user, 2026-12-14: "make sure they're always red, no matter
 * when, where, or the position she's in"; her first shoes kept Bernie's black soles), nothing of Bernie's khaki or boots is left in any of her frames, her frames fit their cell,
 * and every pose of his (PlayerFrame) has a frame of hers.
 */
#include <stdbool.h>
#include <string.h>

#include "core/config.h"
#include "render/sprite_art.h"
#include "render/sprite_claire.h"
#include "render/sprites.h"
#include "sdl_check.h"

static SpriteDef g_defs[SPRITE_COUNT];

/* Bernie's trousers, boots, soles and glint: none of them belongs on her. */
#define HIS_GLYPHS "BbFfTtUu"
#define SHOE_GLYPHS "RrgvK."

static void test_her_frames_have_none_of_his_black_boots_and_always_red_shoes(void)
{
    memset(g_defs, 0, sizeof g_defs);
    claire_sprites_define(g_defs);
    for (int i = 0; i < CLAIRE_FRAMES; i++) {
        const SpriteDef *def = &g_defs[SPRITE_CLAIRE_0 + i];
        CHECK(def->w == SPRITE_PLAYER_SIZE && def->h == SPRITE_PLAYER_SIZE && def->layer_count > 0);
        int bottom = -1;                                           /* the lowest row with a colour in it that is not the outline */
        for (int l = 0; l < def->layer_count; l++) {
            const Layer *layer = &def->layers[l];
            for (int row = 0; row < layer->bitmap->rows; row++) {
                const char *line = layer->bitmap->lines[row];
                CHECK(layer->x >= 0 && layer->y + row < def->h && layer->x + (int)strlen(line) <= def->w);    /* inside its cell */
                for (const char *c = line; *c != '\0'; c++) {
                    CHECK(strchr(HIS_GLYPHS, *c) == NULL);
                    uint32_t rgb = 0;
                    CHECK(*c == '.' || palette_lookup(*c, &rgb));
                    if (*c != '.' && *c != 'K' && layer->y + row > bottom) {
                        bottom = layer->y + row;
                    }
                }
            }
        }
        CHECK(bottom >= def->h - 3);                               /* her feet are on the floor of the cell, as his are */
        int shoe_pixels = 0;
        for (int l = 0; l < def->layer_count; l++) {
            const Layer *layer = &def->layers[l];
            for (int row = 0; row < layer->bitmap->rows; row++) {
                if (layer->y + row != bottom) {
                    continue;
                }
                for (const char *c = layer->bitmap->lines[row]; *c != '\0'; c++) {
                    CHECK(strchr(SHOE_GLYPHS, *c) != NULL);           /* the lowest row is shoe, and the shoe is red */
                    shoe_pixels += (*c == 'R' || *c == 'r' || *c == 'g') ? 1 : 0;
                }
            }
        }
        CHECK(shoe_pixels >= 3);
    }
}

static void test_every_pose_of_his_has_a_frame_of_hers(void)
{
    for (int frame = 0; frame < PF_COUNT; frame++) {
        const SpriteId id = claire_sprite_for((PlayerFrame)frame);
        CHECK(id >= SPRITE_CLAIRE_0 && id < SPRITE_CLAIRE_0 + CLAIRE_FRAMES);
    }
    CHECK(claire_sprite_for((PlayerFrame)-1) == SPRITE_CLAIRE_0);                        /* nonsense: standing */
    CHECK(claire_sprite_for((PlayerFrame)PF_COUNT) == SPRITE_CLAIRE_0);
    CHECK(claire_sprite_for(PF_IDLE_0) == SPRITE_CLAIRE_0);
    CHECK(claire_sprite_for(PF_WALK_3) != claire_sprite_for(PF_IDLE_0) && claire_sprite_for(PF_PUNCH) != claire_sprite_for(PF_IDLE_0));
}

void test_claire_drawn(void)
{
    test_her_frames_have_none_of_his_black_boots_and_always_red_shoes();
    test_every_pose_of_his_has_a_frame_of_hers();
}
