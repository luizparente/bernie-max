/*
 * sfx_zombies.[ch] - The Grave Crawlers: the earth heaving, their groans, the drag of their hands, the blow that sends one flying, the ground taking one back.
 */
#include "sound/sfx_zombies.h"

#include <stddef.h>

#include "sound/sfx_emit.h"

#define SPREAD 0.1f

void sfx_observe_zombies(Sfx *sfx, const Game *game)
{
    static const struct {
        uint8_t event;
        SoundId sound;
    } k_cues[] = {
        { ZOMBIE_EVENT_RISE, SOUND_ZOMBIE_RISE },   { ZOMBIE_EVENT_GROAN, SOUND_ZOMBIE_GROAN }, { ZOMBIE_EVENT_HAUL, SOUND_ZOMBIE_HAUL },
        { ZOMBIE_EVENT_STRUCK, SOUND_ZOMBIE_HIT },  { ZOMBIE_EVENT_SINK, SOUND_ZOMBIE_SINK },
    };
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        const Zombie *z = &game->finale.zombies.items[i];
        for (size_t k = 0; k < sizeof k_cues / sizeof k_cues[0]; k++) {
            if ((z->events & k_cues[k].event) != 0) {
                sfx_emit(sfx, game, k_cues[k].sound, z->body.pos.x + z->body.size.x / 2.0f, SPREAD);
            }
        }
    }
}
