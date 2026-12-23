/*
 * sfx_witch_boss.[ch] - The Witch in her two fights: every trick has its own sound.
 */
#include "sound/sfx_witch_boss.h"

#include <stddef.h>

#include "sound/sfx_emit.h"

#define SPREAD 0.04f

void sfx_observe_witch_boss(Sfx *sfx, const Game *game)
{
    static const struct {
        uint32_t event;
        SoundId sound;
    } k_cues[] = {
        { BOSS_EVENT_ENTER, SOUND_HAG_ENTER },          { BOSS_EVENT_LAUGH, SOUND_HAG_CACKLE },      { BOSS_EVENT_CAST, SOUND_HAG_CAST },
        { BOSS_EVENT_HEX, SOUND_HAG_HEX },              { BOSS_EVENT_HEX_BURST, SOUND_HAG_BURST },   { BOSS_EVENT_SWOOP, SOUND_HAG_SWOOP },
        { BOSS_EVENT_SHAKE, SOUND_HAG_SHAKE },          { BOSS_EVENT_SKULL_FALL, SOUND_SKULL_FALL }, { BOSS_EVENT_SKULL_BREAK, SOUND_SKULL_BREAK },
        { BOSS_EVENT_SUMMON, SOUND_HAG_SUMMON },        { BOSS_EVENT_DIZZY, SOUND_HAG_DIZZY },       { BOSS_EVENT_HIT, SOUND_HAG_HURT },
        { BOSS_EVENT_SHIELD, SOUND_HAG_SHIELD },        { BOSS_EVENT_ROUND_WON, SOUND_HAG_SHRIEK },  { BOSS_EVENT_DEFEATED, SOUND_HAG_WAIL },
        { BOSS_EVENT_FELL, SOUND_HAG_THUD },            { BOSS_EVENT_FLEE, SOUND_HAG_FLEE },
    };
    const WitchBoss *witch = &game->finale.witch;
    for (size_t k = 0; k < sizeof k_cues / sizeof k_cues[0]; k++) {
        if ((witch->events & k_cues[k].event) != 0u) {
            sfx_emit(sfx, game, k_cues[k].sound, witch->pos.x, SPREAD);
        }
    }
}
