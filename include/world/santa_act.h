/*
 * santa_act.h - What Santa is doing, as the finale's rules say it (world/finale.h) and his picture shows it (render/draw_santa.h). No SDL.
 */
#ifndef BERNIE_SANTA_ACT_H
#define BERNIE_SANTA_ACT_H

typedef enum SantaAct {
    SANTA_ACT_WEARY,        /* sat on the floor of the cage, chin on his chest, hat slipped: the spell's doing */
    SANTA_ACT_WAKE,         /* still sat, head up, eyes wide: he has seen them */
    SANTA_ACT_STAND,        /* on his feet, breathing, blinking */
    SANTA_ACT_TALK,         /* his hands going as he tells it */
    SANTA_ACT_WARN,         /* grave, one finger up */
    SANTA_ACT_JOLLY,        /* ho ho ho: head back, belly shaking */
    SANTA_ACT_RUN,          /* off to find his elves */
    SANTA_ACT_WAVE,         /* an arm up, waving */
    SANTA_ACT_REINS,        /* sat at the front of the sleigh, the reins in his mittens (no legs: the sleigh hides them) */
    SANTA_ACT_COUNT
} SantaAct;

#endif /* BERNIE_SANTA_ACT_H */
