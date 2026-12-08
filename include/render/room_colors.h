/*
 * room_colors.h - The living room's colours, one family at a time: light (towards the
 *   upper right, where the ceiling lights and the moon are), middle, shade and a dark for
 *   the cast edge. They are the game's own colours where there is one (the pine greens, the
 *   present reds, the gold, the map's purple) and the same kind of colour elsewhere: cool
 *   and a little violet in the shade, warm in the light.
 */
#ifndef BERNIE_ROOM_COLORS_H
#define BERNIE_ROOM_COLORS_H

/* The dark every outline is mixed with (the one the map's props use). */
#define ROOM_INK        0x0b1232u

/* The grey wall, lit warm under the ceiling lights, and the ceiling and skirting board. */
#define WALL_HI         0x9aa3ba
#define WALL            0x838da6
#define WALL_LO         0x6c7792
#define WALL_DK         0x555f7a
#define CEIL            0x2d3453
#define CEIL_HI         0x424b6e
#define CEIL_DK         0x1d2342
#define LIGHT_HOT       0xfff6cc
#define LIGHT_WARM      0xffe38f
#define LIGHT_PEACH     0xf5b866
#define BOARD_HI        0xe9edf7
#define BOARD           0xc5cce0
#define BOARD_LO        0x9aa3be

/* The grey planks of the floor. */
#define FLOOR_HI        0xa7a2ab
#define FLOOR           0x8a8493
#define FLOOR_LO        0x6f6a7d
#define FLOOR_DK        0x4e4a5f

/* Dark leather: the sofa. */
#define LEATHER_HI      0x846259
#define LEATHER         0x5a413c
#define LEATHER_LO      0x3d2b29
#define LEATHER_DK      0x261b1d

/* Dark wood: the table and the bench. */
#define WOOD_HI         0x946541
#define WOOD            0x6a452d
#define WOOD_LO         0x472b1d
#define WOOD_DK         0x2f1c15

/* Black paint: the chairs, the lamp, the rail of the door, the picture's frame. */
#define BLACK_HI        0x66627a
#define BLACK           0x3d3a50
#define BLACK_LO        0x27242f
#define BLACK_DK        0x17151e

/* Barn wood: the door. */
#define BARN_HI         0xa1744b
#define BARN            0x7c5733
#define BARN_LO         0x583c25
#define BARN_DK         0x3b281a

/* Cream: the knitted pillows. White: the gifts and the window's frame. */
#define CREAM_HI        0xf6eed9
#define CREAM           0xe3d8be
#define CREAM_LO        0xbcae8f
#define CREAM_DK        0x8e8066
#define WHITE_HI        0xf8faff
#define WHITE           0xd9e0f2
#define WHITE_LO        0xa8b3d1
#define WHITE_DK        0x7886ab

/* The game's own pine greens, reds, gold and purple. */
#define PINE_HI         0x4db56f
#define PINE            0x2f8d56
#define PINE_LO         0x1c5f3e
#define PINE_DK         0x103b2b
#define RED_HI          0xf2493b
#define RED             0xc82e31
#define RED_LO          0x8c1c2b
#define GOLD_HI         0xffe58a
#define GOLD            0xffd23f
#define GOLD_LO         0xc8922a
#define PLUM_HI         0x7a5c89
#define PLUM            0x553b66
#define PLUM_LO         0x372543

/* Wicker. */
#define WICKER_HI       0xcfa263
#define WICKER          0xa07541
#define WICKER_LO       0x714d2b
#define WICKER_DK       0x4a321d

/* The shag rug and the patterned one. */
#define SHAG_HI         0xcdd0dc
#define SHAG            0xa3a8ba
#define SHAG_LO         0x7d849b
#define SHAG_DK         0x5d647f

/* The grey shag rug by the sofa, far lighter than the floor and with tufts far darker than its body, so it stands out. */
#define TUFT_HI         0xf4f4fa
#define TUFT            0xd6d8e6
#define TUFT_LO         0x9a9db5
#define TUFT_DK         0x4a4d66

/* The night outside the window. */
#define NIGHT_HI        0x2e56a4
#define NIGHT           0x173577
#define NIGHT_LO        0x0b1a4c
#define SNOW_HI         0xf6f9ff
#define SNOW            0xcadbf6
#define SNOW_LO         0x9db2e0

#endif /* BERNIE_ROOM_COLORS_H */
