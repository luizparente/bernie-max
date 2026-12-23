/*
 * santa_art.[ch] - Santa Claus, pixel by pixel: the parts draw_santa.c puts together (hat, face, beard, the eyes, brows and mouths of his moods, coat, boots, white gloves).
 * Each part knows where it sits: its corner from his origin (the floor between his boots), facing right. Its lower edges are the shaded ones, so a part mirrored is still lit rightly.
 */
#ifndef BERNIE_SANTA_ART_H
#define BERNIE_SANTA_ART_H

#include "render/draw_toon.h"

typedef enum SantaPart {
    SANTA_POM,
    SANTA_HAIR,
    SANTA_FACE,
    SANTA_EAR,
    SANTA_BEARD,
    SANTA_MOUSTACHE,
    SANTA_NOSE,
    SANTA_CAP,
    SANTA_BRIM,
    SANTA_COAT,
    SANTA_HEM,
    SANTA_BROWS_CALM,
    SANTA_BROWS_RAISED,
    SANTA_BROWS_KNIT,
    SANTA_BROWS_LOW,
    SANTA_EYES_OPEN,
    SANTA_EYES_WIDE,
    SANTA_EYES_SHUT,
    SANTA_EYES_MERRY,
    SANTA_MOUTH_SMALL,
    SANTA_MOUTH_SMILE,
    SANTA_MOUTH_OPEN,
    SANTA_MOUTH_LAUGH,
    SANTA_THIGH,
    SANTA_THIGH_FAR,
    SANTA_BOOT,
    SANTA_SIT_THIGH,
    SANTA_SIT_THIGH_FAR,
    SANTA_SIT_CUFF,
    SANTA_SOLE,
    SANTA_CUFF,
    SANTA_GLOVE_OPEN,
    SANTA_GLOVE_WAVE,
    SANTA_GLOVE_POINT,
    SANTA_GLOVE_FIST,
    SANTA_PART_COUNT
} SantaPart;

/* The part to stamp; NULL for a part that does not exist. */
const ToonStamp *santa_art(SantaPart part);

#endif /* BERNIE_SANTA_ART_H */
