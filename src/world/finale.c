/*
 * finale.c - See finale.h.
 */
#include "world/finale.h"

#include <stddef.h>

void finale_add_prop(Finale *finale, FinalePropKind kind, int look, float x, float y, int w)
{
    if (finale->prop_count < MAX_FINALE_PROPS) {
        finale->props[finale->prop_count++] = (FinaleProp){ (uint8_t)kind, (uint8_t)look, x, y, w };
    }
}

FinaleScene finale_scene(const Finale *finale)
{
    if (finale->kind == FINALE_NONE || finale->phase < FIN_GIFT_TALK) {
        return SCENE_LEVEL;
    }
    return finale->phase < FIN_THE_END ? SCENE_SLEIGH : SCENE_END;
}

void finale_go(Finale *finale, FinalePhase phase)
{
    finale->phase = phase;
    finale->t = 0.0f;
}
