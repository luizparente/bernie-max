/*
 * fx_birds.[ch] - The evil birds' effects (see fx_birds.h).
 */
#include "presentation/fx_birds.h"

#include "presentation/fx_emit.h"

/* The tint of each plumage (render/draw_birds.c has the real colours): raven, crimson, emerald, violet, amber, cobalt, bone, ember. */
static const Tint k_plumage[BIRD_PALETTES] = {
    TINT_SOOT, TINT_RED, TINT_GREEN, TINT_PLUM, TINT_FUR, TINT_ICE, TINT_FEATHER, TINT_FLAME
};

void fx_observe_birds(Fx *fx, const Game *game)
{
    for (int i = 0; i < MAX_BIRDS; i++) {
        const Bird *bird = &game->birds.items[i];
        if (!bird->active || bird->events == 0) {
            continue;
        }
        const Tint feather[3] = { k_plumage[bird->palette], TINT_FEATHER, k_plumage[bird->palette] };
        if (bird->events & BIRD_EVENT_NOTICE) {
            fx_emit_burst(fx, PARTICLE_FLECK, feather, 3, bird->pos, 4, 36.0f, 0.4f);          /* it ruffles up to scream */
        }
        if (bird->events & BIRD_EVENT_BUMP) {
            fx_emit_burst(fx, PARTICLE_FLECK, feather, 3, bird->pos, 18, 110.0f, 0.9f);        /* a cloud of feathers... */
            fx_emit_burst(fx, PARTICLE_PUFF, feather, 3, bird->pos, 3, 34.0f, 0.5f);           /* ...and a puff */
        }
    }
}
