/*
 * voice_snow_scoop.[ch] - SOUND_SNOW_SCOOP: a mild scrape of a hand dragged
 *   through snow.
 */
#ifndef BERNIE_VOICE_SNOW_SCOOP_H
#define BERNIE_VOICE_SNOW_SCOOP_H

#include "sound/chip.h"

/*
 * Snow scoop: a hand dragged through snow, kept mild. Band-passed noise (a fast
 * low-pass minus a slow one) swells and fades over about a fifth of a second,
 * chopped into grains by a slow noise so it crunches and scrapes rather than
 * hisses.
 */
float voice_snow_scoop(Chip *chip, float t);

#endif /* BERNIE_VOICE_SNOW_SCOOP_H */
