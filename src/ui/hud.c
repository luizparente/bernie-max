#include "ui/hud.h"

#include <math.h>

int hud_digits(int amount)
{
    int digits = 1;
    for (int value = amount; value >= 10; value /= 10) {
        digits++;
    }
    return digits;
}

static int scaled(float units, float scale)
{
    return (int)lroundf(units * scale);
}

HudMoney hud_money_layout(int view_w, int amount, float scale)
{
    HudMoney hud;
    const float advance = (float)(HUD_GLYPH_W + 1);
    const float space = 3.0f;                       /* between the "$" and the digits */

    hud.digits = hud_digits(amount);
    hud.width = scaled((1.0f + (float)hud.digits) * advance - 1.0f + space, scale);
    hud.height = scaled((float)HUD_GLYPH_H, scale);
    hud.x = view_w - HUD_MARGIN - hud.width;
    hud.y = HUD_MARGIN;
    hud.dollar_x = hud.x;
    hud.dollar_cx = hud.x + scaled((float)HUD_GLYPH_W / 2.0f, scale);
    hud.dollar_cy = hud.y + hud.height / 2;
    hud.number_x = hud.x + scaled(advance + space, scale);
    return hud;
}
