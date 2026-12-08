/*
 * room_staircase_door.c - The two white six-panel doors of the hall. Variant 0 is the front door at the left, with a
 *   tall narrow sidelight of frosted, ribbed glass in six panes on each side of it (one frame, the door in the middle;
 *   and a black lever at the left of the door); variant 1 is the big door at the
 *   right with its black round knob. Both slabs are 75 px wide and 103 tall, in a white casing: the same size as the living
 *   room's doors.
 */
#include "render/room_staircase_painters.h"

#include "render/paint.h"
#include "render/room_staircase_colors.h"

#define CASING 4                /* the casing's width, all round */
#define SLAB_W 75
#define SLAB_H 103
#define STILE 9                 /* the door's side stiles */
#define CENTRE 7                /* and the one between the two columns of panels */
#define TOP_RAIL 10
#define GAP 7                   /* the rails between the rows of panels */
#define SIDELIGHT_W 22
#define MULLION 3
#define PANES 6
#define PANE_H 12

/* A recessed panel: lit on its left and its foot, shaded on its top and its right (the light is from the upper right). */
static void panel(const RoomPen *pen, int x, int y, int w, int h)
{
    pen_box(pen, x, y, w, h, DOOR);
    pen_run(pen, x, x + w - 1, y, DOOR_DK);
    pen_col(pen, x + w - 1, y, y + h - 1, DOOR_LO);
    pen_col(pen, x, y + 1, y + h - 1, DOOR_HI);
    pen_run(pen, x + 1, x + w - 2, y + h - 1, DOOR_HI);
    pen_run(pen, x + 1, x + w - 2, y + 1, DOOR_LO);
}

/* The slab: white, with six recessed panels in two columns, the middle row the tallest. */
static void slab(const RoomPen *pen, int x, int y)
{
    static const int k_panel_h[3] = { 20, 28, 22 };
    pen_box(pen, x, y, SLAB_W, SLAB_H, DOOR);
    pen_col(pen, x, y, y + SLAB_H - 1, DOOR_LO);
    pen_run(pen, x, x + SLAB_W - 1, y, DOOR_LO);
    pen_col(pen, x + SLAB_W - 1, y, y + SLAB_H - 1, DOOR_DK);
    const int panel_w = (SLAB_W - 2 * STILE - CENTRE) / 2;
    int top = y + TOP_RAIL;
    for (int row = 0; row < 3; row++) {
        panel(pen, x + STILE, top, panel_w, k_panel_h[row]);
        panel(pen, x + STILE + panel_w + CENTRE, top, panel_w, k_panel_h[row]);
        top += k_panel_h[row] + GAP;
    }
}

/* One pane of frosted, ribbed glass: fine vertical reeds, a lit and a shaded one for each pale one. */
static void pane(const RoomPen *pen, int x, int y, int w, int h)
{
    static const uint32_t k_reed[3] = { GLASS_HI, GLASS, GLASS_LO };
    for (int dx = 0; dx < w; dx++) {
        pen_col(pen, x + dx, y, y + h - 1, k_reed[dx % 3]);
    }
    pen_run(pen, x, x + w - 1, y + h - 1, GLASS_LO);
}

static void sidelight(const RoomPen *pen, int x)
{
    pen_box(pen, x, CASING, SIDELIGHT_W, SLAB_H, DOOR);
    pen_col(pen, x, CASING, CASING + SLAB_H - 1, DOOR_LO);
    pen_col(pen, x + SIDELIGHT_W - 1, CASING, CASING + SLAB_H - 1, DOOR_DK);
    int y = CASING + 3;
    for (int i = 0; i < PANES; i++) {
        pane(pen, x + 3, y, SIDELIGHT_W - 6, PANE_H);
        y += PANE_H;
        if (i < PANES - 1) {
            pen_run(pen, x + 3, x + SIDELIGHT_W - 4, y, DOOR_LO);                 /* the muntin between two panes */
            y++;
        }
    }
    panel(pen, x + 3, y + 5, SIDELIGHT_W - 6, CASING + SLAB_H - (y + 5) - 3);       /* the panel under the glass */
}

void room_staircase_door_paint(const RoomPen *pen, int variant)
{
    pen_box(pen, 0, 0, pen->w, pen->h, DOOR);                                      /* the casing */
    pen_run(pen, 0, pen->w - 1, 0, DOOR_HI);
    pen_run(pen, 0, pen->w - 1, CASING - 1, DOOR_LO);
    pen_col(pen, 0, 0, pen->h - 1, DOOR_HI);
    pen_col(pen, pen->w - 1, 0, pen->h - 1, DOOR_DK);
    if (variant == 0) {
        const int slab_x = CASING + SIDELIGHT_W + MULLION;
        sidelight(pen, CASING);                                                    /* the same sidelight on both sides */
        slab(pen, slab_x, CASING);
        sidelight(pen, slab_x + SLAB_W + MULLION);
        pen_box(pen, slab_x + 5, CASING + 54, 3, 12, BLACK_LO);                   /* the plate, and the lever (at the left, 2026-12-08) */
        pen_box(pen, slab_x + 5, CASING + 56, 9, 3, BLACK);
        pen_run(pen, slab_x + 5, slab_x + 13, CASING + 56, BLACK_HI);
    } else {
        slab(pen, CASING, CASING);
        pen_disc(pen, CASING + 11, CASING + 56, 4, 4, BLACK_LO, BLACK_DK);         /* the rose, and the black round knob */
        pen_disc(pen, CASING + 11, CASING + 56, 3, 3, BLACK_HI, BLACK_LO);
        pen_dot(pen, CASING + 12, CASING + 55, DOOR_HI);
    }
}
