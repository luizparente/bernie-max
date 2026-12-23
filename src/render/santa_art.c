/*
 * santa_art.c - See santa_art.h.
 */
#include "render/santa_art.h"

#include <stddef.h>

static const ToonInk k_inks[] = {
    { 'K', 0x2a1018 }, { 'R', 0xe22b30 }, { 'r', 0xac1a2c }, { 'H', 0xf7605a }, { 'W', 0xfffaf0 }, { 'w', 0xd8d4ea },
    { 'v', 0xaca6cc }, { 'S', 0xf8c298 }, { 's', 0xdc936e }, { 'P', 0xf27c70 }, { 'n', 0xf4a184 }, { 'B', 0x4e2a1a },
    { 'E', 0x2a1610 }, { 'G', 0xffffff }, { 'M', 0x78182a }, { 'T', 0xf2707a }, { 'L', 0x96522a }, { 'l', 0x623018 },
    { 'Y', 0xf4f2ee }, { 'y', 0xb4b8cc }, { 'C', 0x935228 }, { 'c', 0x5c2e16 }, { 'h', 0xbc7640 },
    { '\0', 0 },
};

static const char *const k_pom[] = {
    "..WWW..", ".WWWWW.", "WWWWWWW", "wWWWWWw", "wwWWWww", ".wwwww.", "..www..",
};
static const char *const k_hair[] = {
    "...www......................", "..wwwww.....................", ".wwwwwww.................ww.", ".wwwwwww................wwww",
    ".wwwwwww................wwww", ".wwwwwwv................wwww", ".wwwwww.................wwww", "wwwwwww.................wwww",
    "wwwwwww.................vwwv", "wwwwwww..................vv.", "vwwwwwv.....................", ".vwwwv......................",
    "..vvv.......................",
};
static const char *const k_face[] = {
    ".......SSSSSSSS.......", ".....SSSSSSSSSSSS.....", "...SSSSSSSSSSSSSSSS...", "..SSSSSSSSSSSSSSSSSS..", "..SSSSSSSSSSSSSSSSSS..",
    ".SSSSSSSSSSSSSSSSSSSS.", ".SSSSSSSSSSSSSSSSSSSS.", "SSSSSSSSSSSSSSSSSSSSSS", "SSSSSSSSSSSSSSSSSSSSSS", "SSSSSSSSSSSSSSSSSSSSSS",
    ".SSSSSSSSSSSSSSSSSSSS.", ".SSPPPSSSSSSSSSSSSPPP.", "..SPPPSSSSSSSSSSSSPP..", "..SSSSSSSSSSSSSSSSSS..", "...SSSSSSSSSSSSSSSS...",
    ".....SSSSSSSSSSSS.....", ".......SSSSSSSS.......",
};
static const char *const k_ear[] = {
    ".SSSS.", ".SSSS.", "SSSsSS", ".SssS.", ".SSSS.",
};
static const char *const k_beard[] = {
    ".WWWW................WWWW.", "WWWWWW.WWWWWWWWWWWW.WWWWWW", "WWWWWWWWWWWWWWWWWWWWWWWWWW", "WWWWWWWWWWWWWWWWWWWWWWWWWW",
    "wWWwWWWWWWWWWWWWWWWWWWWwWw", "wWWWwWWWWWWWWWWWWWWWWWwWWw", ".WWWWWWWWWWWWWWWWWWWWWWWW.", ".WWWWWWWWWWWWWWWWWWWWWWWW.",
    ".wWWWwWWWWWWWWWWWWWWWwWWw.", ".wWWWWwwWWWWWWWWWWWwwWWWw.", "..wwwwWWWWWWWWWWWWWWwwww..", "..wwwwwWWWWWwwWWWWWwwwww..",
    "......wwWWWwwwwWWWww......", ".......wwwww..wwwww.......", "........www....www........",
};
static const char *const k_moustache[] = {
    "WW.......WWWW........WW", "wWW......WWWWW......WWw", ".wWWW.WWWWWWWWWWW.WWWw.", "..wWWWWWWWWWWWWWWWWWw..", "...wwWWWWWwwwWWWWWww...",
    ".....wwwww...wwwww.....",
};
static const char *const k_nose[] = {
    ".nnn.", "nWSnn", "nSnnn", "nnnnn", "sssss",
};
/* One piece: the cone and the tail folded back behind his ear, with no ink between them (a second piece inked off from the first read as an arm over his head; the user, 2026-12-23). */
static const char *const k_cap[] = {
    ".........RRRRRRRr.................",
    "........RRRHHHHHHRr...............",
    "......RRHHHHHHHRHHHRr.............",
    ".....RRHHRRRRRRRRRHHHRr...........",
    "....RRHHRRRrrrrRRRRRHRRr..........",
    "...RRHHRRRrrRRRRRRRRRRRRr.........",
    "...RHHRRRrrRRRRRRRRRRRRRRr........",
    "..RHHRRRrrRRRRRRRRRRRRRRRrr.......",
    "..RHHRRRrRRRRRRRRRRRRRRRRRrr......",
    ".RRRRrr...RRRRRRRRRRRRRRRRRrr.....",
    ".RRRrr....RRRRRRRRRRRRRRRRRRrr....",
    ".RRRrr....RRRRRRRRRRRRRRRRRRRrr...",
    ".RRrr.....RRRRRRRRRRRRRRRRRRRRrr..",
    ".RRrr.....rrrrrrrrrrrrrrrrrrrrrrr.",
    ".RRrr.............................",
    ".RRrr.............................",
    ".RRrr.............................",
};
static const char *const k_brim[] = {
    ".WWWWWWWWWWWWWWWWWWWWWWWW.", "WWWWWWWWWWWWWWWWWWWWWWWWWW", "WWWWWWWWWWWWWWWWWWWWWWWWWW", "WWWWWWWWWWWWWWWWWWWWWWWWWW",
    "wWWWWWWwwwwwwwwwwwwwWWWWWw", ".wwwwwwwwwwwwwwwwwwwwwwww.",
};
static const char *const k_coat[] = {
    ".........RRRRRKWW.........", ".......RRRRRRRKWWWw.......", ".....RRRRRRRRRKWWWwKR.....", "....RRRRRRRRRRKWWWwKRR....",
    "...RRRRRRRRRRRKWWWwKRRR...", "...RRRRRRRRRRRKWWWwKRRR...", "...RRHRRRRRRRRKWWWwKRRR...", "..RRHRRRRRRRRRKWWWwKRRRR..",
    ".RRHRRRRRRRRRRKrrWwKRRRRR.", ".RHRRRRRRRRRRRKrrWwKRRRRR.", "RRHRRRRRRRRRRRKWWWwKRRRRRR", "RRRRRRRRRRRRRRKKKKKKRRRRRR",
    "KKKKKKKKKKKKKKYYYYYYKKKKKK", "LLLLLLLLLLLLLKYllllYKLLLLL", "LLLLLLLLLLLLLKYlYYlYKLLLLL", ".llllllllllllKYllllyKllll.",
    ".KKKKKKKKKKKKKyyyyyyKKKKK.", "..rrrRRRRRRRRRKKKKKKRrrr..", "...rrrrrRRRRRRKWWWwKrrr...", ".....rrrrrrrrrKWWWwKr.....",
    "........rrrrrrKWWW........",
};
static const char *const k_hem[] = {
    ".WWWWWWWWWWWWWWWWWWWWWWW.", "WWWWWWWWWWWWWWWWWWWWWWWWW", "wWWWWWWWWWWWWWWWWWWWWWWWw", ".wwwwwwwwwwwwwwwwwwwwwww.",
};
static const char *const k_brows_calm[] = {
    ".BBBB....BBBB.", "BBBBBB..BBBBBB",
};
static const char *const k_brows_raised[] = {
    "..BB......BB..", ".BBBB....BBBB.", "BB..........BB",
};
static const char *const k_brows_knit[] = {
    "BBB........BBB", ".BBBB....BBBB.", "...BB....BB...",
};
static const char *const k_brows_low[] = {
    "BBBBBB..BBBBBB",
};
static const char *const k_eyes_open[] = {
    ".KK......KK.", "WEGW....WEGW", "WEEW....WEEW", "WEEW....WEEW", ".WW......WW.",
};
static const char *const k_eyes_wide[] = {
    ".WW......WW.", "WWWW....WWWW", "WEGW....WEGW", "WEEW....WEEW", ".WW......WW.",
};
static const char *const k_eyes_shut[] = {
    "K..K....K..K", ".KK......KK.",
};
static const char *const k_eyes_merry[] = {
    ".KK......KK.", "K..K....K..K",
};
static const char *const k_mouth_small[] = {
    ".KKK.", "KMMMK", ".KKK.",
};
static const char *const k_mouth_smile[] = {
    "K.......K", ".KMMMMMK.", "..KTTTK..", "...KKK...",
};
static const char *const k_mouth_open[] = {
    "KMMMMMMMK", "KMMMMMMMK", "KMMTTTMMK", ".KTTTTTK.", "..KKKKK..",
};
static const char *const k_mouth_laugh[] = {
    "KMMMMMMMMMK", "KMMMMMMMMMK", "KMMMMMMMMMK", "KMMMTTTMMMK", ".KMTTTTTMK.", "..KTTTTTK..", "...KKKKK...",
};
static const char *const k_thigh[] = {
    "RRRRRR", "RRRRRR", "RRRRRR", "RRRRRR", "RRRRRR",
};
static const char *const k_thigh_far[] = {
    "rrrrrr", "rrrrrr", "rrrrrr", "rrrrrr", "rrrrrr",
};
static const char *const k_boot[] = {
    ".WWWWWW...", "KwwwwwwK..", ".CCCCCChh.", ".CCCCCCCCh", ".cCCCCCCCC", ".ccccccccc",
};
static const char *const k_sit_thigh[] = {
    "...RRRR..........", "..RRRRRRRR.......", ".RRRRRRRRRRRR....", "RRRRRRRRRRRRRRRR.", "RRRRRRRRRRRRRRRRR", "RRRRRRRRRRRRRRRRR", "RRRRRRRRRRRRRRRRR",
    ".RRRRRRRRRRRRRRRR", "..RRRRRRRRRRRRRRR", "...RRRRRRRRRRRRRR", "........RRRRRRRR.",
};
static const char *const k_sit_thigh_far[] = {
    "...rrrr..........", "..rrrrrrrr.......", ".rrrrrrrrrrrr....", "rrrrrrrrrrrrrrrr.", "rrrrrrrrrrrrrrrrr", "rrrrrrrrrrrrrrrrr", "rrrrrrrrrrrrrrrrr",
    ".rrrrrrrrrrrrrrrr", "..rrrrrrrrrrrrrrr", "...rrrrrrrrrrrrrr", "........rrrrrrrr.",
};
static const char *const k_sit_cuff[] = {
    "..WWWWWW..", ".WWWWWWWW.", "WWWWWWWWWW", "wWWWWWWWWw", ".wWWWWWWw.", "..wwwwww..",
};
static const char *const k_sole[] = {
    "..hhhh..", ".hCCCCc.", "hCCCCCCc", "cCCCCCCc", "cccccccc", "cCCCCCCc", ".cccccc.",
};
static const char *const k_cuff[] = {
    ".WWWW.", "WWWWWW", "WWWWWW", "WWWWWW", "wWWWWw", ".wwww.",
};
static const char *const k_glove_open[] = {
    "..WW....", "..WW....", ".WWWWWWW", "WWWWWw..", "WWWWWWWW", ".WWWWw..", "..wwwww.",
};
static const char *const k_glove_wave[] = {
    "..W.W...", ".WW.WW..", ".WW.WW.W", ".WWWWWWW", "WWWWWWW.", ".WWWWW..", ".wwwww..", "..www...",
};
static const char *const k_glove_point[] = {
    "...WW..", "...WW..", "...WW..", "...WW..", ".WWWWW.", "WWWWwWW", "WWWwwWW", ".wwwww.",
};
static const char *const k_glove_fist[] = {
    ".WWWW..", "WWWWWW.", "WWWwWWW", "WWWWWWW", ".WWwwW.", "..www..",
};

static const ToonStamp k_parts[SANTA_PART_COUNT] = {
    [SANTA_POM] = { -21, -49, 7, k_pom, k_inks },
    [SANTA_HAIR] = { -13, -44, 13, k_hair, k_inks },
    [SANTA_FACE] = { -9, -46, 17, k_face, k_inks },
    [SANTA_EAR] = { -11, -40, 5, k_ear, k_inks },
    [SANTA_BEARD] = { -11, -34, 15, k_beard, k_inks },
    [SANTA_MOUSTACHE] = { -8, -33, 6, k_moustache, k_inks },
    [SANTA_NOSE] = { 1, -36, 5, k_nose, k_inks },
    [SANTA_CAP] = { -20, -63, 17, k_cap, k_inks },
    [SANTA_BRIM] = { -11, -50, 6, k_brim, k_inks },
    [SANTA_COAT] = { -13, -28, 21, k_coat, k_inks },
    [SANTA_HEM] = { -12, -11, 4, k_hem, k_inks },
    [SANTA_BROWS_CALM] = { -3, -43, 2, k_brows_calm, k_inks },
    [SANTA_BROWS_RAISED] = { -3, -44, 3, k_brows_raised, k_inks },
    [SANTA_BROWS_KNIT] = { -3, -43, 3, k_brows_knit, k_inks },
    [SANTA_BROWS_LOW] = { -3, -42, 1, k_brows_low, k_inks },
    [SANTA_EYES_OPEN] = { -2, -40, 5, k_eyes_open, k_inks },
    [SANTA_EYES_WIDE] = { -2, -40, 5, k_eyes_wide, k_inks },
    [SANTA_EYES_SHUT] = { -2, -38, 2, k_eyes_shut, k_inks },
    [SANTA_EYES_MERRY] = { -2, -39, 2, k_eyes_merry, k_inks },
    [SANTA_MOUTH_SMALL] = { 1, -28, 3, k_mouth_small, k_inks },
    [SANTA_MOUTH_SMILE] = { -1, -29, 4, k_mouth_smile, k_inks },
    [SANTA_MOUTH_OPEN] = { -1, -29, 5, k_mouth_open, k_inks },
    [SANTA_MOUTH_LAUGH] = { -2, -29, 7, k_mouth_laugh, k_inks },
    [SANTA_THIGH] = { -3, -9, 5, k_thigh, k_inks },
    [SANTA_THIGH_FAR] = { -3, -9, 5, k_thigh_far, k_inks },
    [SANTA_BOOT] = { -5, -6, 6, k_boot, k_inks },
    [SANTA_SIT_THIGH] = { -1, -13, 11, k_sit_thigh, k_inks },
    [SANTA_SIT_THIGH_FAR] = { -1, -13, 11, k_sit_thigh_far, k_inks },
    [SANTA_SIT_CUFF] = { 8, -11, 6, k_sit_cuff, k_inks },
    [SANTA_SOLE] = { 9, -7, 7, k_sole, k_inks },
    [SANTA_CUFF] = { -3, -3, 6, k_cuff, k_inks },
    [SANTA_GLOVE_OPEN] = { -3, -3, 7, k_glove_open, k_inks },
    [SANTA_GLOVE_WAVE] = { -3, -5, 8, k_glove_wave, k_inks },
    [SANTA_GLOVE_POINT] = { -3, -7, 8, k_glove_point, k_inks },
    [SANTA_GLOVE_FIST] = { -3, -3, 6, k_glove_fist, k_inks },
};

const ToonStamp *santa_art(SantaPart part)
{
    return (int)part < 0 || (int)part >= SANTA_PART_COUNT ? NULL : &k_parts[part];
}
