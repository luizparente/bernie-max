/*
 * outfit_dye.[ch] - Puts an outfit on a picture of Bernie (see outfit_dye.h).
 */
#include "render/outfit_dye.h"

#include "render/paint.h"

/* The colour that `rgb` turns into: itself, unless it is a colour of his own clothes. */
static uint32_t dyed(uint32_t rgb, const Outfit *outfit)
{
    for (int piece = 0; piece < OUTFIT_PIECES; piece++) {
        const Garment *own = outfit_garment(piece, 0);
        for (int tone = 0; tone < GARMENT_TONES; tone++) {
            if (own->tones[tone] == rgb && rgb != 0) {      /* (0: a tone the piece does not use) */
                return outfit_garment(piece, outfit->worn[piece])->tones[tone];
            }
        }
    }
    return rgb;
}

void outfit_dye(SDL_Surface *surface, SDL_Rect rect, const Outfit *outfit)
{
    for (int y = rect.y; y < rect.y + rect.h; y++) {
        for (int x = rect.x; x < rect.x + rect.w; x++) {
            uint32_t rgb = 0;
            int alpha = 0;
            if (paint_get(surface, x, y, &rgb, &alpha) && alpha > 0) {
                paint_put(surface, x, y, dyed(rgb, outfit), alpha);
            }
        }
    }
}
