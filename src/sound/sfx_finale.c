/*
 * sfx_finale.[ch] - The ending's own moments: the cage, Santa, the secret way, the hex stars, the sleigh and its presents, the last words.
 */
#include "sound/sfx_finale.h"

#include <stddef.h>

#include "sound/sfx_emit.h"

#define GIFT_SPREAD 0.12f
#define LAND_SPREAD 0.22f

/* His voice, his cage and the way out, each from where it stands. */
static void story(Sfx *sfx, const Game *game)
{
    const Finale *f = &game->finale;
    const struct {
        uint32_t event;
        SoundId sound;
        float x;
    } k_cues[] = {
        { FINEV_CAGE_HIT, SOUND_SANTA_CAGE_HIT, f->cage_x },    { FINEV_CAGE_BREAK, SOUND_SANTA_CAGE_BREAK, f->cage_x },
        { FINEV_SANTA, SOUND_SANTA_HO, f->santa_x },            { FINEV_SANTA_RUNS, SOUND_SANTA_DASH, f->santa_x },
        { FINEV_PASSAGE, SOUND_PASSAGE_GRIND, f->passage_x },   { FINEV_ENTER, SOUND_PASSAGE_ENTER, f->passage_x },
        { FINEV_CAUGHT, SOUND_HEX_MARK, sfx_player_x(game) },
        { FINEV_SLEIGH, SOUND_SLEIGH_ARRIVE, sfx_player_x(game) },
    };
    for (size_t k = 0; k < sizeof k_cues / sizeof k_cues[0]; k++) {
        if ((f->events & k_cues[k].event) != 0u) {
            sfx_emit(sfx, game, k_cues[k].sound, k_cues[k].x, 0.0f);
        }
    }
}

/* The ride is a screen of its own: places in it are pixels of the screen. */
static void ride(Sfx *sfx, const Game *game)
{
    const Finale *f = &game->finale;
    const float middle = game->camera.x + (float)game->view_w / 2.0f;
    if ((f->events & FINEV_TAKE_OFF) != 0u) {
        sfx_emit(sfx, game, SOUND_SLEIGH_TAKE_OFF, middle, 0.0f);
    }
    if ((f->events & FINEV_THROW) != 0u) {
        sfx_emit(sfx, game, SOUND_GIFT_THROW, game->camera.x + f->sleigh.x, GIFT_SPREAD);
    }
    for (int i = 0; i < f->landing_count && (f->events & FINEV_LAND) != 0u; i++) {
        sfx_emit(sfx, game, SOUND_GIFT_LAND, game->camera.x + f->landing[i].x, LAND_SPREAD);
    }
    if ((f->events & FINEV_THE_END) != 0u) {
        sfx_emit(sfx, game, SOUND_END_CHIME, middle, 0.0f);
    }
    if ((f->events & FINEV_DEDICATION) != 0u) {
        sfx_emit(sfx, game, SOUND_DEDICATION_BELL, middle, 0.0f);
    }
}

void sfx_observe_finale(Sfx *sfx, const Game *game)
{
    if (game->finale.kind == FINALE_NONE) {
        return;
    }
    story(sfx, game);
    ride(sfx, game);
}
