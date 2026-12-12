/*
 * fx_snipers.[ch] - The Icing Snipers (see fx_snipers.h).
 */
#include "presentation/fx_snipers.h"

#include "presentation/fx_emit.h"

void fx_observe_snipers(Fx *fx, const Game *game)
{
    static const Tint sugar[3] = { TINT_CREAM, TINT_SNOW, TINT_CREAM };
    static const Tint crumbs[3] = { TINT_COCOA, TINT_CREAM, TINT_COCOA };
    static const Tint ice[3] = { TINT_ICE, TINT_SNOW, TINT_ICE };
    for (int i = 0; i < MAX_SNIPERS; i++) {
        const Sniper *sniper = &game->snipers.items[i];
        if (sniper->events == 0) {
            continue;
        }
        const Vec2 middle = { sniper->feet.x, sniper->feet.y - 10.0f };
        if (sniper->events & SNIPER_EVENT_FIRE) {
            const Vec2 muzzle = { sniper->feet.x + (float)sniper->facing * 10.0f, sniper->feet.y - 15.0f };
            fx_emit_burst(fx, PARTICLE_PUFF, sugar, 3, muzzle, 3, 30.0f, 0.3f);
        }
        if (sniper->events & SNIPER_EVENT_CRUMBLED) {
            fx_emit_burst(fx, PARTICLE_FLECK, crumbs, 3, middle, 14, 90.0f, 0.8f);
            fx_emit_burst(fx, PARTICLE_PUFF, sugar, 3, middle, 3, 30.0f, 0.5f);
        }
        if (sniper->events & SNIPER_EVENT_FROZEN) {
            fx_emit_burst(fx, PARTICLE_SPARKLE, ice, 3, middle, 10, 90.0f, 0.5f);
        }
        if (sniper->events & SNIPER_EVENT_THAWED) {
            fx_emit_burst(fx, PARTICLE_FLECK, ice, 3, middle, 10, 60.0f, 0.5f);
        }
    }
    for (int i = 0; i < MAX_ICING_BLOBS; i++) {
        const IcingBlob *blob = &game->snipers.blobs[i];
        if (blob->events & (BLOB_EVENT_SPLAT | BLOB_EVENT_STUCK)) {
            fx_emit_burst(fx, PARTICLE_FLECK, sugar, 3, blob->pos, 8, 60.0f, 0.5f);
        }
    }
}
