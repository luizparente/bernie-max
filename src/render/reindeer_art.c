/*
 * reindeer_art.c - See reindeer_art.h.
 */
#include "render/reindeer_art.h"

#include <stddef.h>

static const ToonInk k_near_inks[] = {
    { 'A', 0xecd094 }, { 'C', 0xb4703a }, { 'E', 0x22101a }, { 'G', 0xffffff }, { 'H', 0x3c241c }, { 'K', 0x2a1218 },
    { 'L', 0xd8985a }, { 'N', 0x24121c }, { 'P', 0xf08878 }, { 'W', 0xfdecd0 }, { 'Y', 0xffd848 }, { 'a', 0xb89058 },
    { 'c', 0x80482a }, { 'w', 0xd9bc98 }, { 'y', 0xc08a20 },
    { '\0', 0 },
};

static const ToonInk k_far_inks[] = {
    { 'A', 0xa49176 }, { 'C', 0x7e5039 }, { 'E', 0x1a0e23 }, { 'G', 0xb1b1bf }, { 'H', 0x2c1c24 }, { 'K', 0x201021 },
    { 'L', 0x966b4e }, { 'N', 0x1c1024 }, { 'P', 0xa76063 }, { 'W', 0xafa49f }, { 'Y', 0xb19642 }, { 'a', 0x80654d },
    { 'c', 0x5a342e }, { 'w', 0x978378 }, { 'y', 0x866127 },
    { '\0', 0 },
};

static const char *const k_head[] = {
    "....LLLLLL..........", "..LLLLLLLLLL........", ".LLLLLLLLLLLL.......", ".CCCCCCCCCCCC.......", "CCCCCCCCCCCCCC......", "CCCCCCCCCCCCCCCCNNN.",
    "CCCCCCCCCCCCCCCNNGNN", "cCCCCCCCCCCCCCCNNNNN", ".CCCCCCCCCCCCWWWNNN.", ".cCCCCCCCCCCWWWWWW..", "..ccCCCCCCCCwHWWWw..", "....cccccccccwHHH...",
};
static const char *const k_eye_open[] = {
    "..HHH.", "......", "..EEE.", ".EGGEE", ".EGEEE", ".EEEEE", "..EEG.", "......", "PP....",
};
static const char *const k_eye_blink[] = {
    "..HHH.", "......", "......", "......", ".E...E", "..EEE.", "......", "......", "PP....",
};
static const char *const k_eye_merry[] = {
    "..HHH.", "......", "......", "..EEE.", ".E...E", "......", "......", "......", "PP....",
};
static const char *const k_ear_up[] = {
    "CC....", "CPCC..", ".CPPC.", "..CPCC", "...CCC",
};
static const char *const k_ear_back[] = {
    "CCC...", "CPPCC.", ".CPPCC", "...CCC",
};
static const char *const k_antler[] = {
    "A........A", "A...A....A", "aA..A...Aa", ".A..aA..A.", ".aA..aaAa.", "..aA...A..", "...aA..A..", "....aAAa..", ".....Aa...", "....AA....",
    "....AA....", "....aa....",
};
static const char *const k_antler_far[] = {
    "a........a", "a...a....a", "ca..a...ac", ".a..ca..a.", ".ca..ccac.", "..ca...a..", "...ca..a..", "....caac..", ".....ac...", "....aa....",
    "....aa....", "....cc....",
};
static const char *const k_tail[] = {
    "WW....", "WWWW..", ".WWWWC", "..wWCC", "...cCC",
};
static const char *const k_bib[] = {
    ".WWWWW.", "WWWWWWW", "WWWWWw.", ".WWWw..", "..Ww...",
};
static const char *const k_bell[] = {
    ".y.", "YGY", "yYy",
};
static const char *const k_hoof[] = {
    "HHH.", "HHHH", "KKKK",
};

static const ToonStamp k_parts[2][REINDEER_PART_COUNT] = {
    {
        [REINDEER_HEAD] = { -4, -10, 12, k_head, k_near_inks },
        [REINDEER_EYE_OPEN] = { 2, -10, 9, k_eye_open, k_near_inks },
        [REINDEER_EYE_BLINK] = { 2, -10, 9, k_eye_blink, k_near_inks },
        [REINDEER_EYE_MERRY] = { 2, -10, 9, k_eye_merry, k_near_inks },
        [REINDEER_EAR_UP] = { -6, -13, 5, k_ear_up, k_near_inks },
        [REINDEER_EAR_BACK] = { -6, -12, 4, k_ear_back, k_near_inks },
        [REINDEER_ANTLER] = { -5, -24, 12, k_antler, k_near_inks },
        [REINDEER_ANTLER_FAR] = { 0, -23, 12, k_antler_far, k_near_inks },
        [REINDEER_TAIL] = { -6, -5, 5, k_tail, k_near_inks },
        [REINDEER_BIB] = { -4, -3, 5, k_bib, k_near_inks },
        [REINDEER_BELL] = { -1, -1, 3, k_bell, k_near_inks },
        [REINDEER_HOOF] = { -1, -1, 3, k_hoof, k_near_inks },
    },
    {
        [REINDEER_HEAD] = { -4, -10, 12, k_head, k_far_inks },
        [REINDEER_EYE_OPEN] = { 2, -10, 9, k_eye_open, k_far_inks },
        [REINDEER_EYE_BLINK] = { 2, -10, 9, k_eye_blink, k_far_inks },
        [REINDEER_EYE_MERRY] = { 2, -10, 9, k_eye_merry, k_far_inks },
        [REINDEER_EAR_UP] = { -6, -13, 5, k_ear_up, k_far_inks },
        [REINDEER_EAR_BACK] = { -6, -12, 4, k_ear_back, k_far_inks },
        [REINDEER_ANTLER] = { -5, -24, 12, k_antler, k_far_inks },
        [REINDEER_ANTLER_FAR] = { 0, -23, 12, k_antler_far, k_far_inks },
        [REINDEER_TAIL] = { -6, -5, 5, k_tail, k_far_inks },
        [REINDEER_BIB] = { -4, -3, 5, k_bib, k_far_inks },
        [REINDEER_BELL] = { -1, -1, 3, k_bell, k_far_inks },
        [REINDEER_HOOF] = { -1, -1, 3, k_hoof, k_far_inks },
    },
};

const ToonStamp *reindeer_art(ReindeerPart part, bool far)
{
    return (int)part < 0 || (int)part >= REINDEER_PART_COUNT ? NULL : &k_parts[far ? 1 : 0][part];
}
