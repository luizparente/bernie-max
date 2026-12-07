/*
 * draw_money.[ch] - The money counter in the top-right corner and the coins
 *   flying to it.
 */
#include "render/draw_money.h"

#include "render/draw_digits.h"
#include "render/draw_util.h"
#include "ui/hud.h"

void draw_money(SDL_Renderer *renderer, const SpriteSheet *sheet,
                const Fx *fx, int view_w)
{
    /* The counter swells as each coin lands, and flashes white. */
    const float scale = fx->money_pop > 0.55f ? HUD_SWELL : HUD_SCALE;
    const bool flash = fx->money_pop > 0.3f;
    const uint32_t face = flash ? 0xffffffu : 0xffc83au;
    const uint32_t top = flash ? 0xffffffu : 0xfff3a8u;
    const HudMoney hud = hud_money_layout(view_w, fx->money_shown, scale);

    draw_digit(renderer, GLYPH_DOLLAR, hud.dollar_x, hud.y, scale, 0x1a1033u, face, top);
    char text[16];
    (void)SDL_snprintf(text, sizeof text, "%d", fx->money_shown);
    for (int i = 0; text[i] != '\0'; i++) {
        draw_digit(renderer, text[i] - '0', hud.number_x + (int)lroundf((float)(i * (HUD_GLYPH_W + 1)) * scale),
                   hud.y, scale, 0x1a1033u, face, top);
    }

    /* Glints orbiting the "$" as a coin lands. */
    if (fx->money_pop > 0.15f) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        SDL_SetRenderDrawColor(renderer, 255, 244, 190, (Uint8)(fx->money_pop * 255.0f));
        for (int k = 0; k < 4; k++) {
            const float angle = fx->time * 9.0f + (float)k * 1.5707963f;
            const float reach = 4.0f + 3.0f * (1.0f - fx->money_pop);
            put_dot(renderer, hud.dollar_cx + (int)(cosf(angle) * reach),
                    hud.dollar_cy + (int)(sinf(angle) * reach), 1);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    /* The coins on their way: spinning, with a streak of gold behind each. */
    for (int i = 0; i < FX_MAX_FLYERS; i++) {
        const MoneyFlyer *flyer = &fx->flyers[i];
        Vec2 at;
        if (!fx_flyer_position(fx, flyer, &at)) {
            continue;
        }
        for (int k = 4; k >= 1; k--) {
            MoneyFlyer earlier = *flyer;
            earlier.age -= (float)k * 0.022f;
            Vec2 back;
            if (!fx_flyer_position(fx, &earlier, &back)) {
                continue;
            }
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(renderer, 255, 200, 60, (Uint8)(200 - k * 40));
            put_dot(renderer, (int)back.x - (k < 3 ? 1 : 0), (int)back.y - (k < 3 ? 1 : 0),
                    k < 3 ? 3 : 2);
        }
        lighting_glow(renderer, &sheet->lighting, GLOW_GOLD, (int)at.x, (int)at.y, 90);
        draw_sprite(renderer, sheet, sprite_coin(flyer->age * 3.4f + (float)i * 0.37f),
                    (int)at.x - COIN_SPRITE_SIZE / 2, (int)at.y - COIN_SPRITE_SIZE / 2,
                    false);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
