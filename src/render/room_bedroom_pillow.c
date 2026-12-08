/*
 * room_bedroom_pillow.c - The cushions at the head of the bed, standing on the mattress: 0 a grey one with a small
 *   dotted pattern, 1 the bigger teal one (pinched in the middle), 2 a grey one with a piped border. Each is a
 *   rounded block lit on its top and right, in shade on its left and foot.
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"

typedef struct Tones {
    uint32_t hi, mid, lo, dk;
} Tones;

static const Tones k_tones[3] = {
    { GY_HI, GY, GY_LO, GY_DK },
    { TL_HI, TL, TL_LO, TL_DK },
    { GY_HI, GY, GY_LO, GY_DK },
};

void room_bedroom_pillow_paint(const RoomPen *pen, int variant)
{
    const Tones *tone = &k_tones[variant];
    const int w = pen->w;
    const int h = pen->h;

    pen_round(pen, 0, 0, w, h, tone->mid);
    pen_ramp(pen, 1, 1, w - 2, h - 2, tone->hi, tone->lo, 4);
    pen_run(pen, 2, w - 3, 0, tone->hi);                                  /* the lit top edge */
    pen_col(pen, w - 1, 2, h - 3, tone->hi);                              /* the lit right edge */
    pen_col(pen, 0, 2, h - 3, tone->dk);                                  /* the shaded left edge */
    pen_run(pen, 2, w - 3, h - 1, tone->dk);                              /* the foot */
    if (variant == 0) {                                                   /* a dotted pattern */
        for (int y = 3; y < h - 2; y += 3) {
            for (int x = 3 + (y / 3 % 2) * 2; x < w - 2; x += 4) {
                pen_dot(pen, x, y, tone->dk);
            }
        }
    } else if (variant == 1) {                                            /* pinched in the middle, creased to the corners */
        pen_col(pen, w / 2, 2, h - 3, tone->lo);
        pen_line(pen, w / 2, h / 2, 3, 3, tone->lo);
        pen_line(pen, w / 2, h / 2, w - 4, 3, tone->lo);
        pen_line(pen, w / 2, h / 2, 3, h - 4, tone->lo);
        pen_line(pen, w / 2, h / 2, w - 4, h - 4, tone->lo);
    } else {                                                              /* piped round the edge */
        pen_run(pen, 3, w - 4, 2, tone->hi);
        pen_run(pen, 3, w - 4, h - 3, tone->lo);
        pen_col(pen, 2, 3, h - 4, tone->lo);
        pen_col(pen, w - 3, 3, h - 4, tone->hi);
    }
}
