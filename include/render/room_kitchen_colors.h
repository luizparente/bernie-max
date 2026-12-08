/*
 * room_kitchen_colors.h - The kitchen's colours, one family at a time (light, middle, shade, groove), in the same
 *   cool, slightly violet night key as the rest of the house (room_colors.h, which has the blacks, the reds,
 *   the night outside and the snow). The cabinets are painted white, the counter is quartz, the backsplash a stone
 *   mosaic in four greys, the appliances stainless steel, the floor large grey tiles.
 */
#ifndef BERNIE_ROOM_KITCHEN_COLORS_H
#define BERNIE_ROOM_KITCHEN_COLORS_H

#include "render/room_colors.h"

/* The painted wall and the white ceiling. */
#define KW_CEIL         0xe9ecf6
#define KW_CEIL_LO      0xc4cadf
#define KW_HI           0xc6cde0
#define KW              0xaeb6cd
#define KW_LO           0x939cb7
#define KW_DK           0x6f7a97

/* White painted cabinets: the face, its lit and shaded edges, the groove between doors, the dark toe kick. */
#define KC_HI           0xfbfcff
#define KC              0xe3e8f5
#define KC_LO           0xb9c1da
#define KC_DK           0x858fae
#define KC_TOE          0x4f5876

/* The white quartz counter and its grey veins. */
#define KQ_HI           0xffffff
#define KQ              0xeff2fa
#define KQ_LO           0xc9d0e5
#define KQ_VEIN         0xa6aec8

/* The backsplash: linear stone strips, white to charcoal, and the grout. */
#define KS_1            0xeef0f7
#define KS_2            0xc7ccdd
#define KS_3            0x9ea6bd
#define KS_4            0x757f9c
#define KS_GROUT        0x5b6480

/* Stainless steel. */
#define KSS_HI          0xf0f4fb
#define KSS             0xbec6d8
#define KSS_LO          0x8e97ae
#define KSS_DK          0x5f6880

/* The large grey floor tiles, with marble veins and grout. */
#define KT_HI           0xd4d8e4
#define KT              0xbfc4d3
#define KT_LO           0xa5abbe
#define KT_GROUT        0x7d839b
#define KT_VEIN_LT      0xe8ebf3
#define KT_VEIN_DK      0x9298ae

/* Maple: the child's learning tower. */
#define KM_HI           0xf1d29a
#define KM              0xdbae6e
#define KM_LO           0xb18049
#define KM_DK           0x7e5632

/* The dark of the glass door at night, and what shows in it. */
#define KG_NIGHT_HI     0x14204f
#define KG_NIGHT        0x0b1332
#define KG_NIGHT_LO     0x070b20

#endif /* BERNIE_ROOM_KITCHEN_COLORS_H */
