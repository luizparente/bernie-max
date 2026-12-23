/*
 * zombie_art.c - See zombie_art.h.
 */
#include "render/zombie_art.h"

#include <stddef.h>

static const ToonInk k_inks[] = {
    { 'A', 0xbfe39a }, { 'D', 0xb0303c }, { 'E', 0xfff6c8 }, { 'F', 0xf2eccc }, { 'H', 0x2c2434 }, { 'J', 0x8a5a3c },
    { 'K', 0x14101c }, { 'M', 0x3a0e28 }, { 'O', 0xe4dcc4 }, { 'Q', 0xb4805a }, { 'R', 0xff3a30 }, { 'S', 0xd8d0c0 },
    { 'T', 0xb0507c }, { 'W', 0xffffff }, { 'Z', 0x3c5e50 }, { 'a', 0x8fc47a }, { 'd', 0x701c30 }, { 'e', 0xd8c884 },
    { 'h', 0x54465e }, { 'j', 0x60382c }, { 'o', 0xa89c94 }, { 's', 0xa8a0a0 }, { 'z', 0x5c8a62 },
    { '\0', 0 },
};

static const char *const k_tatters[] = {
    "........jJJJ", ".....jJJJJJJ", ".oO.jJJJJJJJ", "oOOjJjJJjJJ.", ".oj.jj.jj.j.", "j...j...j...",
};
static const char *const k_trunk[] = {
    ".............JJ......", "..........JJJJJJJJ...", "........JJJQQQJJJJJJ.", ".......JJQQJJJJJJJJJ.", "......JQQJJJJJjQSSSJ.",
    ".....JQJJJJJJJJjQDSJ.", "....JJJJJJJJJJJJjDdJJ", "...JJJJJJJJJJJJJjsDdJ", "..JJKQQQJJJJJJJJJjsDd", "..MMMMMMMJJJJJJJJJjsD",
    ".JMOOMOOMJJJJJJJJJJj.", ".JMoMMoMMJJJJJJJJJj..", ".JOOMOOMjJJJJJJJJjj..", "jjjjjjjjjjjjjjjjjj...", "jjjjjjjjjjjjjjjjj....",
};
static const char *const k_skull[] = {
    ".....AAAAAAAA.......", "...AAAAAAAAAAaa.....", "..AAAAAZAAZaaaaa....", ".AAAZAZZZZZZaaaaa...", ".AAZZZAZaaZaaaaaa...", "AAAAZAaaaaaaaaaaaa..",
    "AAAAAaaaaaaaaaaaaa..", "AAAaaaaaaaaaaaaaaa..", "Aaaaaaaaaaaaaaaaaaa.", "aaaaaaaaaaaaaaaaaaa.", "zaaaaaaaaaaaaaaaaaaa", ".aaaaaaaaaaaaaaaaaaz",
    ".zaaaaaaaaaaaaaaaaa.", "..zzzzzzzzzzaaaaaaz.", "...zzzzzzzzzaaaaaz..", ".....zzzzzzzazzzz...", "...........zz.......",
};
static const char *const k_jaw_shut[] = {
    "KKKKKKKKKKK", "KFKMFKMKFKa", ".aaaaaaaaaa", "..zzzzzzz..",
};
static const char *const k_jaw_open[] = {
    "MFFMMFMMFFM", "MMMMMMMMMMM", "aMMTTTTMFMa", ".aaFTTFaaa.", "..zzzzzzz..",
};
static const char *const k_jaw_gape[] = {
    "MFFMMFMMFFM", "MMMMMMMMMMM", "aMMMMMMMMMa", "aMMTTTTMMMa", ".aFTTTTTFa.", "..aaaTTaa..", "...zzzzz...",
};
static const char *const k_eyes[] = {
    "..zzzz........", ".zEEEEz...ZZZ.", "zEEEEEEz.ZKKKZ", "zEERRREz.ZKRWZ", "zEERKRez.ZKRRZ", ".eERRRe...ZZZ.", "..zeez........",
};
static const char *const k_eyes_blink[] = {
    "..zzzz....ZZZ.", ".zaaaaz..ZKKKZ", "zaaaaaaz.ZKRWZ", "zZZZZZZz.ZKRRZ", ".zaaaaz...ZZZ.", "..zzzz........",
};
static const char *const k_brow[] = {
    "ZZ............", "ZZZZZ.......ZZ", "...ZZZZ...ZZZ.", "......ZZ.ZZ...",
};
static const char *const k_nose[] = {
    ".AA", "aaA", "ZaZ",
};
static const char *const k_ear[] = {
    ".aa.", "aZza", "aZz.", ".aza",
};
static const char *const k_hair[] = {
    "......H.....H", "..H...HH...HH", "..HH..hH..hH.", "...hHHHHHHH..", ".HHHHHHH.....", "HHHh.........",
};
static const char *const k_hand[] = {
    ".aAAa.....", "aAAAAAa...", "aaaaAaAAa.", "zaaazaaaAA", ".zz.zz.zOz",
};
static const char *const k_hand_far[] = {
    ".zaaz.....", "zaaaaaz...", "zzzzazaaz.", "ZzzzZzzzaa", ".ZZ.ZZ.ZOZ",
};
static const char *const k_hand_up[] = {
    "O...O.....", "A..AA..O..", "AA.AA.AA..", ".A.AA.A..O", ".AaAAaA.AA", ".aAAAAAaA.", ".aaAAAaa..", "..aaaaa...", "...aaz....", "...aaz....",
};

static const ToonStamp k_parts[ZOMBIE_PART_COUNT] = {
    [ZOMBIE_TATTERS] = { -21, -6, 6, k_tatters, k_inks },
    [ZOMBIE_TRUNK] = { -15, -17, 15, k_trunk, k_inks },
    [ZOMBIE_SKULL] = { -9, -19, 17, k_skull, k_inks },
    [ZOMBIE_JAW_SHUT] = { -1, -6, 4, k_jaw_shut, k_inks },
    [ZOMBIE_JAW_OPEN] = { -1, -6, 5, k_jaw_open, k_inks },
    [ZOMBIE_JAW_GAPE] = { -1, -6, 7, k_jaw_gape, k_inks },
    [ZOMBIE_EYES] = { -2, -15, 7, k_eyes, k_inks },
    [ZOMBIE_EYES_BLINK] = { -2, -14, 6, k_eyes_blink, k_inks },
    [ZOMBIE_BROW] = { -3, -18, 4, k_brow, k_inks },
    [ZOMBIE_NOSE] = { 5, -9, 3, k_nose, k_inks },
    [ZOMBIE_EAR] = { -10, -13, 4, k_ear, k_inks },
    [ZOMBIE_HAIR] = { -9, -23, 6, k_hair, k_inks },
    [ZOMBIE_HAND] = { -2, -3, 5, k_hand, k_inks },
    [ZOMBIE_HAND_FAR] = { -2, -3, 5, k_hand_far, k_inks },
    [ZOMBIE_HAND_UP] = { -5, -10, 10, k_hand_up, k_inks },
};

const ToonStamp *zombie_art(ZombiePart part)
{
    return (int)part < 0 || (int)part >= ZOMBIE_PART_COUNT ? NULL : &k_parts[part];
}
