#include "hud.h"

int hud_digits(int amount)
{
    int digits = 1;
    for (int value = amount; value >= 10; value /= 10) {
        digits++;
    }
    return digits;
}

HudMoney hud_money_layout(int view_w, int amount, int scale)
{
    HudMoney hud;
    const int advance = (HUD_GLYPH_W + 1) * scale;
    const int space = 3 * scale;                    /* between the "$" and the digits */

    hud.digits = hud_digits(amount);
    hud.width = (1 + hud.digits) * advance - scale + space;
    hud.height = HUD_GLYPH_H * scale;
    hud.x = view_w - HUD_MARGIN - hud.width;
    hud.y = HUD_MARGIN;
    hud.dollar_x = hud.x;
    hud.dollar_cx = hud.x + (HUD_GLYPH_W * scale) / 2;
    hud.dollar_cy = hud.y + hud.height / 2;
    hud.number_x = hud.x + advance + space;
    return hud;
}
