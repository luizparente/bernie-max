/*
 * synth.h - The game's sound effects, painted as samples.
 *
 * Nothing is loaded from disk: every effect is built from a few oscillators
 * and noise, the way the 80's arcade and console chips did it (pulse and
 * triangle waves, a noise channel, stepped pitch slides). Rendering is
 * deterministic, so a sound is the same on every run and the unit tests can
 * check it. No SDL here; audio.c plays what this makes.
 */
#ifndef BERNIE_SYNTH_H
#define BERNIE_SYNTH_H

#include <stdbool.h>
#include <stdint.h>

/* Samples per second of every sound. */
#define SYNTH_RATE 44100

typedef enum SoundId {
    SOUND_JUMP,             /* a bright rising chirp, after Super Mario Bros */
    SOUND_DOUBLE_JUMP,      /* the second jump in the air: a higher, quicker chirp with a glassy fifth, a flip */
    SOUND_PUNCH,            /* a snappy noise "pow" over a falling blip, after Alex Kidd */
    SOUND_SNOWMAN_AWAKE,    /* eyes zap on, a cracked bell tolls, an evil growl */
    SOUND_PRESENT_BREAK,    /* paper crunch, a pop, then a sparkling arpeggio */
    SOUND_CANE_BREAK,       /* a brittle snap and a spray of glassy tinkles */
    SOUND_PICKUP,           /* a bright three-note "got it" chime, for any item taken */
    SOUND_HURT,             /* a crunch of impact and a wobbling, sagging "ow" */
    SOUND_CANE_THROW,       /* a whoosh with a spinning whistle, for a cane let fly */
    SOUND_PENGUIN_HIT,        /* the first blow, which it survives: a "bonk" and a squawk */
    SOUND_SNOW_SCOOP,       /* a mild scrape of a hand dragged through snow */
    SOUND_SNOWBALL_THROW,   /* an arcade "bwip" shot with a quiet echo */
    SOUND_SNOWBALL_HIT,     /* a mild soft "fump" as a ball bursts on anything */
    SOUND_PENGUIN_BANISH,     /* the finishing blow, off the screen for good: a whack,
                             * a yell, a whistle sailing away, a twinkle */
    SOUND_BOOMERANG_THROW,  /* the golden boomerang: a charge that climbs through the wind-up,
                             * a crack and a whoosh at the snap, a bright ring, a fading spin */
    SOUND_BOOMERANG_CATCH,  /* a leathery slap and a rising two-note chime */
    SOUND_BOOMERANG_WHIRR,  /* a LOOP: the spin of it in the air, a steady chopping hum
                             * (see synth_is_loop; it is played by audio_set_loop) */
    SOUND_COUNTDOWN,        /* a short, clean arcade bleep: one for each number counted down */
    SOUND_COIN,             /* a coin taken: a bright rising two-note "bling", after Sonic's rings */
    SOUND_STAGE_CLEAR,      /* a stage won: a rising arcade fanfare ending on a held high C */
    SOUND_ROOM_SHIFT,       /* from one room of the house into the next: a mild rising "whoosh-bip" */
    SOUND_FIREBALL_THROW,   /* the Fire Lantern lets a fireball go: a hot whoosh with a rising crackle */
    SOUND_FIREBALL_HIT,     /* a fireball meets rock, or knocks an enemy out: a sizzling pop */
    SOUND_LAVA_PLUNGE,      /* Bernie falls into the lava: a heavy "gloop" and a long hiss of steam */
    SOUND_LANTERN_PICKUP,      /* the Fire Lantern taken: a warm ignition and a rising fire-chord */
    SOUND_BAT_WAKE,         /* a bat's eyes ignite: an eerie rising squeal */
    SOUND_BAT_SCREECH,      /* a bat dives: a shrill falling shriek */
    SOUND_BAT_FLAP,         /* a bat's wings: a soft leathery flutter */
    SOUND_BAT_HIT,          /* a bat knocked out of the screen: a sharp "eek" */
    SOUND_WORM_HIT,         /* a worm struck: a wet "splut" */
    SOUND_WORM_BURST,       /* a worm bursts out of the floor: dirt crunching apart */
    SOUND_LAVA_BUBBLE,      /* a bubble bursts in the lava: a soft low "blup", now and then */
    SOUND_LAVA_SPIT,        /* a lake throws a blob of fire up: a hot, rising "fwoomp" with a crackle */
    SOUND_GULL_SCREECH,
    SOUND_GULL_FLAP,
    SOUND_GULL_PECK,
    SOUND_GULL_HIT,
    SOUND_SEALION_SNORE,
    SOUND_SEALION_ROAR,
    SOUND_SEALION_STEP,
    SOUND_SEALION_HIT,
    SOUND_SEALION_WARN,
    SOUND_ICE_BREAKTHROUGH,
    SOUND_WATER_SPLASH,
    SOUND_ICE_CRACK,
    SOUND_ICE_BREAK,
    SOUND_ICE_FREEZE,
    SOUND_ICE_THAW,
    SOUND_ICY_SWORD_PICKUP,
    SOUND_ICY_SWORD_SWING,
    SOUND_PLANE_ENGINE,     /* a LOOP: the biplane's rattling radial engine (Sfx.engine; pitch and loudness follow the throttle) */
    SOUND_PLANE_WIND,       /* a LOOP: the rush of air past the cockpit (Sfx.wind; louder the faster, and in a dive) */
    SOUND_PLANE_START,      /* the engine catching as the flight begins */
    SOUND_PLANE_CLIMB,      /* the nose lifting: the engine note sweeps up */
    SOUND_PLANE_DIVE,       /* the nose dropping: a falling whistle */
    SOUND_PLANE_BACKFIRE,   /* the throttle cut: a pop and crackles */
    SOUND_BIRD_FLAP,        /* an evil bird's wings: a quick two-part flutter */
    SOUND_BIRD_CAW,         /* it sees the plane: a harsh, rattling "kra-KRAAH" */
    SOUND_BIRD_LUNGE,       /* it strikes: a sharp rising "kyee" and a rush of air */
    SOUND_BIRD_BUMP,        /* it meets the plane: a startled "QWAK" and feathers */
    SOUND_PLANE_CRASH,      /* the plane hit by a bird: a thump and crunch, a twanging wing, the engine sputtering out as it tumbles away */
    SOUND_WITCH_WHOOSH,     /* the witch flies by on her broom: a swelling rush of air with a glitter of magic in it */
    SOUND_WITCH_LAUGH,      /* her evil laugh: a rising wail, seven "ha"s and a long wavering screech */
    SOUND_SYRUP_PLOP,       /* Bernie drops into a syrup pit: a fat rising 'bloop', a thick slow glug and a last sticky 'schlup'. */
    SOUND_SYRUP_BUBBLE,       /* a bubble bursts in the syrup: a slow, soft, sticky 'blop', now and then. */
    SOUND_GRUNT_WOBBLE,       /* a Gumdrop Grunt takes a wobbly step: a soft, rubbery 'boip', mild because it is frequent. */
    SOUND_GRUNT_SQUISH,       /* a Grunt is stomped flat: a wet 'splut' that squeezes down in pitch, then a small springy 'boing' as Bernie bounces off it. */
    SOUND_GRUNT_POP,       /* a Grunt is knocked away by a blow: a jelly 'pwip' that stretches up and flies off. */
    SOUND_SNIPER_FIRE,       /* an Icing Sniper lobs a blob: a soft pneumatic 'thwump' as the icing bag is squeezed, with a wet 'pfft' of air. */
    SOUND_BLOB_SPLAT,       /* a blob of icing bursts on the street or a wall: a soft wet 'splat' with a sticky tail. */
    SOUND_BLOB_STICK,       /* icing lands on Bernie: a thick 'schlorp' that drags down in pitch, as if he were being glued to the street. */
    SOUND_SNIPER_CRUMBLE,       /* a gingerbread soldier is struck and falls to crumbs: a brittle 'crack' and a cascade of crunchy bits. */
    SOUND_CRUSHER_HOP,       /* a Candy Cane Crusher springs off its point: a tight, springy 'boing' with a brittle candy click. */
    SOUND_CRUSHER_LAND,       /* a Crusher's point comes down: a heavy 'thud' with a ringing crack of candy and a rumble that runs away along the street. */
    SOUND_CRUSHER_HIT,       /* a blow lands on a Crusher and it does not break: a hard, hollow 'tonk' on a candy cane. */
    SOUND_CRUSHER_BREAK,       /* a Crusher breaks: a loud glassy shatter of hard candy, a cascade of tinkling bits and a falling 'sproing'. */
    SOUND_CANNON_PICKUP,       /* the Peppermint Pop Cannon taken from its gift box: a ribbon 'ting', a cheerful rising arpeggio and a little pop of confetti. */
    SOUND_CANNON_DISC,       /* the cannon fires its disc: a bright 'pop-whirr', a candy cork pop and a short spinning whistle. */
    SOUND_CANNON_SWIRL,       /* the charged swirl is let go: a big fat 'whoomp' that sweeps up into a swirling sparkle of mint. */
    SOUND_CANNON_CHARGED,       /* the cannon is fully charged: a clear, bright 'ting-ting' like a spoon on a candy jar. */
    SOUND_CANNON_BOUNCE,       /* the disc ricochets off a wall: a springy 'bwing' with a glassy ping. */
    SOUND_CANNON_POP,       /* a disc or swirl meets a foe or the end of its flight: a peppermint 'crackle-pop', like pop rocks. */
    SOUND_TANK_LOB,       /* the Cannon Tank lobs a shell: a deep 'thoomp' of the barrel with a rising whistle of the shell going up. */
    SOUND_TANK_BURST,       /* a shell bursts on the street: a thick sugary 'crump' with a scatter of sticky bits. */
    SOUND_TANK_CHARGE,       /* the tank charges: a revving diesel rumble that climbs, with clanking tracks. */
    SOUND_TANK_CRASH,       /* the tank crashes into the end of the arena: a huge iron 'KRANG' with a long, ringing rumble. */
    SOUND_TANK_CLANG,       /* a blow bounces off the tank's armour: a dull, heavy 'dang' of iron that does nothing. */
    SOUND_TANK_HIT,       /* a blow strikes the open core: a sharp crack of hard candy, a hissing burst of steam and a hurt groan of metal. */
    SOUND_TANK_VENT,       /* the tank's core opens and it vents: a long 'psssshhh' of steam with a bell-like ping as the hatch swings. */
    SOUND_TANK_EXPLODE,       /* the tank blows apart: a deafening boom, a cascade of clanking iron and candy bits and a rising chime of relief. */
    SOUND_VILLAGER_CRACK,       /* the icing round a villager cracks under the swirl: a brittle, glassy 'ksshk-tink' as the sugar splits. */
    SOUND_VILLAGER_FREED,       /* the icing bursts and the gingerbread villager is free: a shattering pop and a squeaky, delighted 'wheee!' that glides up. */
    SOUND_VILLAGER_CHEER,       /* a freed villager hops for joy: a tiny, happy squeak. */
    SOUND_VILLAGERS_FREED,       /* the last villager is free: a bright fanfare of bells, a rising run and a shower of tinkling coins. */
    SOUND_SPRING_BOING,       /* a gumdrop spring throws him: a springy 'boi-oi-oing' that wobbles up in pitch, with a soft rubbery thump. */
    SOUND_SPIKE_CLINK,       /* he runs into rock candy: a sharp glassy 'tikk' with a high chime, nasty but not loud. */
    SOUND_ARENA_DOOR_RISE,       /* the Baron's iron door grows out of the ground behind him: a low grinding rumble that climbs, stone and iron scraping, with a few clanks as each row locks. */
    SOUND_ARENA_DOOR_SHUT,       /* the door is whole: a heavy iron thud with a short low boom. */
    SOUND_COUNT
} SoundId;

/* One rendered sound: mono, signed 16-bit, SYNTH_RATE samples per second. */
typedef struct Sample {
    int16_t *data;
    int length;             /* in samples */
} Sample;

/*
 * Renders sound `id` into `out`, which then owns its memory (release it with
 * sample_free). Returns false, leaving `out` empty, for an unknown id or when
 * memory runs out.
 */
bool synth_render(SoundId id, Sample *out);

void sample_free(Sample *sample);

/* How long sound `id` lasts, in seconds (0 for an unknown id). */
float synth_duration(SoundId id);

/*
 * True for a sound made to be looped: it is not faded in or out, and its last
 * sample runs on into its first (the whole sound is rendered twice round and
 * the second pass kept, so the filters are in the same state at both ends; its
 * hums and chops are a whole number of cycles long), so repeating it is steady.
 */
bool synth_is_loop(SoundId id);

#endif /* BERNIE_SYNTH_H */
