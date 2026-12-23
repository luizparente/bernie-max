/*
 * reindeer_art.c - See reindeer_art.h.
 */
#include "render/reindeer_art.h"

#include <stddef.h>

static const ToonInk k_near_inks[] = {
    { 'A', 0xecd094 }, { 'C', 0xb4703a }, { 'E', 0x22101a }, { 'G', 0xffffff }, { 'H', 0x3c241c }, { 'K', 0x2a1218 },
    { 'L', 0xd8985a }, { 'N', 0x24121c }, { 'P', 0xf08878 }, { 'W', 0xfdecd0 }, { 'Y', 0xffd848 }, { 'a', 0xb89058 },
    { 'c', 0x80482a }, { 'w', 0xd9bc98 }, { 'y', 0xc08a20 }, { 'R', 0xff2c1c }, { 'r', 0xb8101c }, { 'O', 0xff9a6c },
    { '\0', 0 },
};

static const ToonInk k_far_inks[] = {
    { 'A', 0xa49176 }, { 'C', 0x7e5039 }, { 'E', 0x1a0e23 }, { 'G', 0xb1b1bf }, { 'H', 0x2c1c24 }, { 'K', 0x201021 },
    { 'L', 0x966b4e }, { 'N', 0x1c1024 }, { 'P', 0xa76063 }, { 'W', 0xafa49f }, { 'Y', 0xb19642 }, { 'a', 0x80654d },
    { 'c', 0x5a342e }, { 'w', 0x978378 }, { 'y', 0x866127 }, { 'R', 0xb02028 }, { 'r', 0x800c20 }, { 'O', 0xb06858 },
    { '\0', 0 },
};

static const char *const k_head[] = {
    "...LLLLL.......", ".LLLLLLLLL.....", ".CCCCCCCCC.....", "CCCCCCCCCCC....", "CCCCCCCCCCCCNN.", "CCCCCCCCCCCNGNN", "cCCCCCCCCCCNNNN", ".cCCCCCCCWWWNN.", "..cccCCCCHWWW..",
    "....cccccHH....",
};
static const char *const k_eye_open[] = {
    ".HH..", ".....", ".EE..", "EGEE.", "EEEE.", ".EG..", "PP...",
};
static const char *const k_eye_blink[] = {
    ".HH..", ".....", ".....", "E..E.", ".EE..", ".....", "PP...",
};
static const char *const k_eye_merry[] = {
    ".HH..", ".....", ".EE..", "E..E.", ".....", ".....", "PP...",
};
static const char *const k_ear_up[] = {
    "C...", "CPC.", ".CPC", "..CC",
};
static const char *const k_ear_back[] = {
    "CC..", "CPC.", ".CCC",
};
static const char *const k_antler[] = {
    "A......A", "A..A...A", "aA.A..Aa", ".A.aA.A.", ".aA.aAa.", "..aA.A..", "...aAA..", "...Aa...", "...aa...",
};
static const char *const k_antler_far[] = {
    "a......a", "a..a...a", "ca.a..ac", ".a.ca.a.", ".ca.cac.", "..ca.a..", "...caa..", "...ac...", "...cc...",
};
static const char *const k_tail[] = {
    "WW..", "WWW.", ".wWC", "..cC",
};
static const char *const k_bib[] = {
    ".WWW.", "WWWWW", ".WWw.", "..w..",
};
static const char *const k_bell[] = {
    "GY", "Yy",
};
static const char *const k_hoof[] = {
    "HH.", "HHH", "KKK",
};
static const char *const k_red_nose[] = {
    ".RRR.", "RROGR", "rRRRR", ".rrr.",
};

static const ToonStamp k_parts[2][REINDEER_PART_COUNT] = {
    {
        [REINDEER_HEAD] = { -3, -8, 10, k_head, k_near_inks },
        [REINDEER_EYE_OPEN] = { 2, -8, 7, k_eye_open, k_near_inks },
        [REINDEER_EYE_BLINK] = { 2, -8, 7, k_eye_blink, k_near_inks },
        [REINDEER_EYE_MERRY] = { 2, -8, 7, k_eye_merry, k_near_inks },
        [REINDEER_EAR_UP] = { -4, -10, 4, k_ear_up, k_near_inks },
        [REINDEER_EAR_BACK] = { -4, -9, 3, k_ear_back, k_near_inks },
        [REINDEER_ANTLER] = { -4, -17, 9, k_antler, k_near_inks },
        [REINDEER_ANTLER_FAR] = { 0, -16, 9, k_antler_far, k_near_inks },
        [REINDEER_TAIL] = { -4, -4, 4, k_tail, k_near_inks },
        [REINDEER_BIB] = { -3, -2, 4, k_bib, k_near_inks },
        [REINDEER_BELL] = { -1, -1, 2, k_bell, k_near_inks },
        [REINDEER_HOOF] = { -1, -1, 3, k_hoof, k_near_inks },
        [REINDEER_RED_NOSE] = { 8, -5, 4, k_red_nose, k_near_inks },
    },
    {
        [REINDEER_HEAD] = { -3, -8, 10, k_head, k_far_inks },
        [REINDEER_EYE_OPEN] = { 2, -8, 7, k_eye_open, k_far_inks },
        [REINDEER_EYE_BLINK] = { 2, -8, 7, k_eye_blink, k_far_inks },
        [REINDEER_EYE_MERRY] = { 2, -8, 7, k_eye_merry, k_far_inks },
        [REINDEER_EAR_UP] = { -4, -10, 4, k_ear_up, k_far_inks },
        [REINDEER_EAR_BACK] = { -4, -9, 3, k_ear_back, k_far_inks },
        [REINDEER_ANTLER] = { -4, -17, 9, k_antler, k_far_inks },
        [REINDEER_ANTLER_FAR] = { 0, -16, 9, k_antler_far, k_far_inks },
        [REINDEER_TAIL] = { -4, -4, 4, k_tail, k_far_inks },
        [REINDEER_BIB] = { -3, -2, 4, k_bib, k_far_inks },
        [REINDEER_BELL] = { -1, -1, 2, k_bell, k_far_inks },
        [REINDEER_HOOF] = { -1, -1, 3, k_hoof, k_far_inks },
        [REINDEER_RED_NOSE] = { 8, -5, 4, k_red_nose, k_far_inks },
    },
};

const ToonStamp *reindeer_art(ReindeerPart part, bool far)
{
    return (int)part < 0 || (int)part >= REINDEER_PART_COUNT ? NULL : &k_parts[far ? 1 : 0][part];
}
