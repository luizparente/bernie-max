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
    SOUND_BELT_HALT,       /* a switching conveyor belt shudders to a stop before it reverses: a grinding, slowing rumble with a dying rattle. */
    SOUND_BELT_FLIP,       /* a belt takes up the other way: a gear 'clunk' and a rising whir. */
    SOUND_STEAM_HISS,       /* a steam vent's warning: a rising 'pssssss' with a thin whistle on it. */
    SOUND_STEAM_BURST,       /* the jet: a loud rushing 'PSHHH' with a low thump of the valve. */
    SOUND_CUCKOO,       /* a cuckoo clock beside a vent pops its bird as the hiss begins: a wooden tick, then a two-note 'cu-ckoo'. */
    SOUND_PRESS_WARN,       /* a stamping press shudders before it slams: a low rattling buzz with metallic clinks. */
    SOUND_PRESS_SLAM,       /* the plate hits the floor: a huge iron 'KRONK' with a bell-ring of metal. */
    SOUND_PRESS_RISE,       /* the plate rises: a hydraulic hiss and a rattle of chain. */
    SOUND_VALVE_TURN,       /* a valve wheel is spun: squeaks that wind round, a clank of its chain and a closing hiss. */
    SOUND_MOVER_CLUNK,       /* a catwalk, lift or piston reaches the end of its travel: a soft wooden 'clunk'. */
    SOUND_ROLLER_DROP,       /* a toy falls out of a chute: a rattle down the pipe and a small thud on the floor. */
    SOUND_ROLLER_POP,       /* a rolling toy is popped by a blow: a plastic 'pok'. */
    SOUND_TRUNDLER_STEP,       /* a tin soldier's clockwork step: two tiny ticks, mild because it is frequent. */
    SOUND_TRUNDLER_TOPPLE,       /* a tin soldier is tipped over: a clatter of tin and a wind-up key running down in ratchets. */
    SOUND_TRUNDLER_CLANG,       /* a tin soldier is flung away: a bright 'tink' over a hollow 'tonk'. */
    SOUND_JUMPER_RATTLE,       /* a jack-in-the-box shakes before it bursts: a wooden rattle that quickens. */
    SOUND_JUMPER_BURST,       /* the lid flies open and the clown shoots up on its spring: a pop and a wobbling 'boi-oi-oing'. */
    SOUND_JUMPER_HIT,       /* the clown's head is knocked: a squeaky honk with a boing. */
    SOUND_JUMPER_CLOSE,       /* the spring folds back into its crate: a falling 'doing'. */
    SOUND_CHUGGER_WHISTLE,       /* a toy locomotive whistles before it charges: a two-tone 'toot-toooot' with steam. */
    SOUND_CHUGGER_CHARGE,       /* the locomotive sets off: chuffs that run faster and a rising engine rumble. */
    SOUND_CHUGGER_ARRIVE,       /* the locomotive stops hard at the end of its track: a squeal of brakes and a hiss. */
    SOUND_CHUGGER_HIT,       /* a blow lands on the locomotive's roof: a tin 'clank' and a burst of steam. */
    SOUND_CHUGGER_CLANK,       /* a blow bounces off the locomotive's body: a dull 'doink' that does nothing. */
    SOUND_CHUGGER_DOWN,       /* the locomotive is tipped off its rails: a crash, falling clanks and a long hiss. */
    SOUND_YOYO_PICKUP,       /* the Clockwork Yo-Yo comes out of its gift box: a ribbon 'ting', a winding ratchet and a rising run. */
    SOUND_YOYO_THROW,       /* the yo-yo is thrown: a clockwork whirr that zips outward. */
    SOUND_YOYO_SPIN,       /* the yo-yo begins to spin round him: a rising whirring that wobbles. */
    SOUND_YOYO_CATCH,       /* the yo-yo snaps back into his hand: a short 'tshk'. */
    SOUND_YOYO_HIT,       /* the yo-yo meets a foe: a brassy 'tonk'. */
    SOUND_CAGE_CRACK,       /* a toy-crate cage is struck: wood splinters and a latch gives with a 'krk'. */
    SOUND_ELF_FREED,       /* a locked elf is free: the crate bursts and a squeaky 'yay!' glides up. */
    SOUND_ELF_CHEER,       /* a freed elf hops for joy: a tiny squeak. */
    SOUND_ELVES_FREED,       /* the last elf is free: jingle bells and a toy xylophone run. */
    SOUND_WORKSHOP_WIND_DOWN,       /* the machinery winds down as the last belt carries him out: a falling whine, slowing clunks and a long sigh of steam. */
    SOUND_WARP_ENTER,       /* a toy chute swallows him: a hollow falling 'whoomp' down a pipe and a soft thunk. */
    SOUND_WARP_EXIT,       /* he pops out of the other pipe: a cork 'pop' and a bright rising run with a bell tick. */
    SOUND_COG_CLACK,       /* a wall gear's tooth strikes: a bright metallic 'clack' with a ring. */
    SOUND_TINSEL_JINGLE,       /* he brushes the tangled tinsel: a shimmering shiver of tiny high bells. */
    SOUND_GEAR_TICK,       /* a gear platform clicks on one notch: a tiny wooden ratchet 'tck' (mild: it repeats). */
    SOUND_ATTIC_OPEN,       /* the hidden loft's hatch swings open: a wooden creak, a rumble of dust and a hollow thud. */
    SOUND_CLAIRE_HOP,       /* Claire hops back in beside Bernie: three quick music-box pips climbing E-G-C and a glassy tail. */
    SOUND_DIALOG_BLIP,      /* a letter comes up in a talk: a tiny soft square 'bip' (the speaker's pitch is the observer's); quiet, it plays dozens of times. */
    SOUND_DIALOG_NEXT,      /* the next message of a talk begins: two soft quick pips, a page turning. */
    SOUND_PASS_WIND,       /* a LOOP: Blizzard Pass's wind, a low moaning drone with slow swells (Sfx.wind; louder as a gust comes) */
    SOUND_WIND_GUST,       /* a gust is coming: a howl that climbs and swells, then falls away */
    SOUND_SNOWBALL_RUMBLE,       /* a giant snowball is coming: a low rumble that grows, with the crackle of snow shaking loose */
    SOUND_SNOWBALL_ROLL,       /* a giant snowball rolls in: a heavy crunching roll with a deep thud under it */
    SOUND_SNOWBALL_BURST,       /* a giant snowball breaks against a rock: a thump and a long fall of snow */
    SOUND_SNOWBALL_SLED,       /* a snowball is thrown up by a wrecked sled: a hollow wooden bonk and a groaning creak */
    SOUND_SNOWBALL_LAND,       /* a snowball comes down hard: a low thud in a puff of snow */
    SOUND_ICICLE_SHAKE,       /* an icicle cluster trembles before it drops: a thin tinkling of ice */
    SOUND_ICICLE_DROP,       /* an icicle cluster falls: a short falling whistle */
    SOUND_ICICLE_SHATTER,       /* an icicle cluster shatters on the ground: a bright crash and a scatter of shards */
    SOUND_LEDGE_CRUMBLE,       /* a crumbling ice ledge gives way: a crunch of cracking ice and a low rumble of falling pieces */
    SOUND_WANDERER_STEP,       /* a Bone Wanderer's shuffle: a dry click of bone on ice, mild because it is frequent */
    SOUND_WANDERER_RISE,       /* a heap of bones rises: a clatter of bones sliding and knocking together, climbing */
    SOUND_WANDERER_GROAN,       /* a Bone Wanderer sees him: a hollow groan through a loose jaw */
    SOUND_WANDERER_HIT,       /* a Bone Wanderer is struck: a clatter of bones flying apart */
    SOUND_SWORDSMAN_STEP,       /* a Bone Swordsman's step: a clank of rusted armour scraps */
    SOUND_SWORDSMAN_RAISE,       /* a Bone Swordsman raises its sword: a scrape of rusted steel climbing, and a thin ring */
    SOUND_SWORDSMAN_LUNGE,       /* a Bone Swordsman lunges: a hard whoosh ending in a ringing clang */
    SOUND_SWORDSMAN_HIT,       /* a Bone Swordsman is struck: armour crashing apart and a dull ring of the dropped blade */
    SOUND_ARCHER_DRAW,       /* a Bone Archer draws its bow: the creak of frozen sinew, with a faint eerie hum as the eyes light */
    SOUND_ARCHER_FIRE,       /* a Bone Archer looses its arrow: the twang of the string and a quick hiss */
    SOUND_ARCHER_HIT,       /* a Bone Archer is struck: a clatter of bones and the bow clacking away */
    SOUND_ARROW_STICK,       /* an arrow sticks in the snow: a short hard 'thok' */
    SOUND_BELL_PICKUP,       /* he pulls the Winter Staff from the snow: a silvery chime, three bells falling one after another */
    SOUND_BELL_RING,       /* he rings the staff: a bright sleigh bell, a ding and a shimmer of jingles */
    SOUND_BELL_READY,       /* the staff is charged: a quick rising shimmer of chimes */
    SOUND_BELL_CHARGED,       /* the charged ring: a deep bell tolling under a wide, slow wave of chimes */
    SOUND_BELL_HIT,       /* the ring strikes a foe: a clear 'ping' of struck silver */
    SOUND_TRAVELER_CRACK,       /* the ice round a frozen traveler cracks: a long creak and a sharp crack */
    SOUND_TRAVELER_FREED,       /* a frozen traveler breaks free: ice shattering and a warm lantern 'glow' chord */
    SOUND_TRAVELER_CHEER,       /* a freed traveler raises a lantern: two warm rising notes */
    SOUND_TRAVELERS_FREED,       /* all five travelers are free: a warm, wide rising chord of bells, as coins fall */
    SOUND_SNOWBANK_ENTER,       /* he dives into a snowbank tunnel: a soft whump and a slide of snow */
    SOUND_SNOWBANK_EXIT,       /* he pops out of a snowbank in a spray of coins: a puff of snow and a bright pop */
    SOUND_BELL_DEFLECT,       /* the staff's bubble stops an arrow: a glassy 'tink' and a falling shimmer */
    SOUND_SLIDE_RUNNER,       /* a LOOP: the runners hissing over the snow (Sfx.engine; louder and higher the faster he goes, a whisper in the air) */
    SOUND_SLIDE_RUMBLE_LOOP,       /* a LOOP: the avalanche's roar, far behind and then close (Sfx.wind; grows as its haze fills the screen) */
    SOUND_SLIDE_HOP,       /* he hops the sledge: a quick rising 'whup' and a puff of snow */
    SOUND_SLIDE_LAUNCH,       /* the kicker throws the sledge into the air: a rising whoosh and a sparkle at the top */
    SOUND_SLIDE_LAND_SOFT,       /* a soft landing in the powder: a hushed 'fff-thup' */
    SOUND_SLIDE_LAND_CLEAN,       /* a clean landing, runners flat: a crisp crunch and a small bright ring */
    SOUND_SLIDE_LAND_ROUGH,       /* a rough landing: a scrape of the runners and a thud */
    SOUND_SLIDE_LAND_HARD,       /* a hard landing: a heavy crash, a boom and a spray of snow */
    SOUND_SLIDE_HIT_STONE,       /* the sledge strikes a stone: a sharp wooden 'clack' */
    SOUND_SLIDE_HIT_ROCK,       /* the sledge strikes a boulder: a deep thud with a crack in it */
    SOUND_SLIDE_ICE_SHATTER,       /* a block of ice breaks: a bright glassy shatter of falling shards */
    SOUND_SLIDE_SNOWMAN_BURST,       /* he bursts a snowman: a soft 'poof' of snow and a rattle of coal */
    SOUND_SLIDE_SNOWMAN_POPPED,       /* a snowball sets a snowman off from afar: a comic rising 'bloop' and a pop */
    SOUND_SLIDE_THROW,       /* he throws a snowball from the sledge: a crisp whish */
    SOUND_SLIDE_SPLAT,       /* a snowball comes down on the slope: a wet little 'splat' */
    SOUND_SLIDE_GIFT,       /* he catches a gift box: a warm rising chord of bells */
    SOUND_SLIDE_SURFACE_ICE,       /* the runners meet an ice patch: a glassy swish that rises */
    SOUND_SLIDE_SURFACE_POWDER,       /* the runners plough into powder: a low soft hush that drags */
    SOUND_SLIDE_BANNER,       /* he passes a ramp's banner: three rising bells, a ding-ding-dong */
    SOUND_SLIDE_RUMBLE,       /* the avalanche begins: a deep growl that swells from the far side of the mountain */
    SOUND_SLIDE_CRASH,       /* the wall of snow crashes into the ramp: a colossal boom, a roar of snow and ice coming down */
    SOUND_SLIDE_FINISH,       /* he flashes through the finish: a skidding whoosh and a two-note bell at the pole */
    SOUND_LIST_CREAK,       /* the ship groans as it settles on the ice: a long, low wooden creak with a slow wobble and a faint far crack */
    SOUND_LIST_SHIFT,       /* the ice shifts under the hull and the deck lurches: a deep thud, a grinding slide and a sharp crack of ice */
    SOUND_BARREL_RUMBLE,       /* cargo is coming loose up the deck: a low rolling rumble of hollow wood that swells, with the clack of staves */
    SOUND_BARREL_BOUNCE,       /* a cask hops a step as it rolls: a hollow wooden knock */
    SOUND_BARREL_BURST,       /* a cask, crate or cannonball bursts: a splintering crash of staves and a rattle of loose iron hoops */
    SOUND_SCUTTLER_SKITTER,       /* a barnacle scuttler scuttles along the planks: a quick run of tiny hard clicks */
    SOUND_SCUTTLER_TUCK,       /* the scuttler tucks its legs into its cannonball shell: a fast stuttering rattle of iron */
    SOUND_SCUTTLER_HIT,       /* a scuttler is struck: a clank on its iron shell and the crunch of a crab flung away */
    SOUND_PARROT_SQUAWK,       /* a ghost parrot squawks its warning: a hollow, wavering screech with an eerie echo behind it */
    SOUND_PARROT_DIVE,       /* the ghost parrot swoops: a falling whoosh that rises again, with a thin keen riding it */
    SOUND_PARROT_FLAP,       /* a ghost parrot beats its wings: a soft airy flutter */
    SOUND_PARROT_HIT,       /* a ghost parrot is struck: a startled ghostly squeak and a puff of cold air */
    SOUND_CANNONEER_FUSE,       /* the frozen gunner lights the fuse: a hissing, spitting sizzle that quickens */
    SOUND_CANNONEER_FIRE,       /* the deck cannon fires: a huge low boom, a flash of noise and the iron ringing after it */
    SOUND_CANNONEER_HURT,       /* a Frozen Cannoneer is hit once and reels: the ice on him cracks and a muffled grunt rings out of it */
    SOUND_CANNONEER_HIT,       /* a Frozen Cannoneer is thrown by the last blow: ice shattering and the clang of his cannon */
    SOUND_CANNONBALL_BURST,       /* a cannonball lands: a heavy thud, splintering planks and a spray of ice */
    SOUND_BOW_PICKUP,           /* he takes the Ghost Bow: a breathy rising shimmer of three ghostly tones */
    SOUND_BOW_LOOSE,            /* the arrow leaves the string: a low plucked twang and a thin whistle of air */
    SOUND_BOW_HIT,              /* the arrow strikes a creature: a wooden thwack and a ghostly wail that falls away */
    SOUND_BOW_THUNK,            /* the arrow sticks in a wall: a dull thud, the shaft humming */
    SOUND_SHIP_BELL,       /* a ship's bell rings as he passes: a deep brass bong that rings on for a while */
    SOUND_DECKHAND_CRACK,       /* the frozen net round a trapped deckhand cracks: a creaking of stiff rope and a sharp snap */
    SOUND_DECKHAND_FREED,       /* a deckhand breaks out of the net: ice and rope bursting and a hearty low "hoy" horn */
    SOUND_DECKHAND_CHEER,       /* a freed deckhand cheers: two warm rising brass notes */
    SOUND_SCUTTLER_TREMBLE,     /* the snow over a buried crab heaves: a low grinding rumble with small ice crackles */
    SOUND_SCUTTLER_BURST,       /* a buried crab bursts out of the floor: a crunching crack of ice and planks and an iron clack */
    SOUND_DECKHANDS_FREED,       /* all five deckhands are free: a wide, warm rising shanty chord of brass and bells, as coins fall */
    SOUND_GREMLIN_SKITTER,       /* a Coal Gremlin's scrabbling step: two quick dry claw ticks, mild because it is frequent */
    SOUND_GREMLIN_HISS,       /* a Coal Gremlin turns at a ledge and hisses: a short breath of soot */
    SOUND_GREMLIN_HIT,       /* a Coal Gremlin is knocked away: a thin squeal that climbs and flies off */
    SOUND_SWOOPER_SQUEAK,       /* a Gravebat Swooper wakes: a high, nervous squeak with a flutter, the warning of its dive */
    SOUND_SWOOPER_DIVE,       /* a Swooper lets go of the roof: a falling rush of air with a dropping whine */
    SOUND_SWOOPER_FLAP,       /* a Swooper's wingbeat: a soft leathery flap, mild because it is frequent */
    SOUND_SWOOPER_PERCH,       /* a Swooper catches hold of the roof again: a tiny claw tick and a fold of wings */
    SOUND_SWOOPER_HIT,       /* a Swooper is knocked out of the air: a squeak that falls away */
    SOUND_GOLEM_STEP,       /* a Stone Golem's plod: a heavy dull thud with a grit of gravel */
    SOUND_GOLEM_PULSE,       /* a Golem's cracks begin to glow: a low rising hum with a crackle, the warning of the slam */
    SOUND_GOLEM_SLAM,       /* the Golem's fists hit the floor: a deep boom and a rattle of stone */
    SOUND_GOLEM_CLINK,       /* a blow rings off the Golem's stone: a hard bright clink that tells him to wait for the glow */
    SOUND_GOLEM_HIT,       /* a blow lands on the glowing weak point: a crack of stone */
    SOUND_GOLEM_CRUMBLE,       /* the last blow: the Golem is thrown off in a grinding rumble of stone */
    SOUND_TORCH_PICKUP,       /* he pulls the Miner's Torch from its bracket: three warm rising notes over a crackle of flame */
    SOUND_TORCH_THROW,       /* the Torch's flame ball leaves his hand: a soft fiery whoosh */
    SOUND_TORCH_LAND,       /* the flame ball comes down and the ground catches: a whump and a crackle of embers */
    SOUND_TORCH_STREAM,       /* the held Torch sends a stream of flame: a long, low roar */
    SOUND_TORCH_HIT,       /* the Torch's fire catches an enemy: a sizzle and a pop */
    SOUND_ROCK_CREAK,       /* timber and stone complain overhead: a groan with a wobble, the warning of falling rock */
    SOUND_ROCK_LAND,       /* a rock hits the floor and breaks: a crash of stone */
    SOUND_ROCK_PATTER,       /* a pebble falls from the roof: a dry tick, mild because there are many */
    SOUND_BOULDER_ROLL,       /* a boulder is let go and rolls: a rumble that wobbles with the turn */
    SOUND_MINE_DRIP,       /* a drop of water falls somewhere in the dark: a clear 'plink' that falls in pitch */
    SOUND_TIMBER_CRACK,       /* old timber gives way under him: a snap and a long splintering creak */
    SOUND_LEVER_CLUNK,       /* a switch lever is thrown: a heavy iron clunk and a click */
    SOUND_MINER_CHEER,       /* a trapped miner is free: three rising, hearty 'hoo' notes */
    SOUND_CART_CLATTER,       /* the minecart's wheels cross a rail joint: a double knock */
    SOUND_CAGE_HAUL,       /* the lift cage hauls him up into the light: a rattle of chain that rises and a bright bell at the top */
    SOUND_SPIKE_RUST,       /* he is pricked by a rusted spike: a grating scrape and a sharp 'tchk' */
    SOUND_SWING_CREAK,       /* a lantern platform sways on its chain: a slow squeak of iron */
    SOUND_DRILL_WHINE,       /* a drill-bit platform spins up: a metallic whine with a buzz */
    SOUND_BARREL_ENTER,       /* he dives into a barrel tunnel: a hollow wooden boom and a roll */
    SOUND_CHEST_OPEN,       /* an ore chest breaks open in the wall: a crack of stone and a shower of coins */
    SOUND_MINER_HOORAY,       /* a freed miner waves his pick for joy: two quick bright 'hey' notes */
    SOUND_QUAKE_RUMBLE,       /* the earth groans under the mine: a long deep swell with stone crackling in it */
    SOUND_QUAKE_HEAVE,       /* the ground heaves under his feet: a low thud that drops, and grit */
    SOUND_MINERS_FREED,       /* all five miners are free: a warm, hearty rising chord and a shower of coin chimes */
    SOUND_SNOWLING_CLANK,       /* a snowling's bucket helm clanks on a step: a short tin ring with a tick */
    SOUND_SNOWLING_WINDUP,       /* a snowling draws its wooden spoon back: a rising creak of dry wood */
    SOUND_SNOWLING_JAB,       /* a snowling thrusts its spoon: a quick whoosh and a dry wooden knock */
    SOUND_SNOWLING_HIT,       /* a snowling is struck: its bucket flies off with three falling clanks and a puff of snow */
    SOUND_KITE_FLAP,       /* a kite scout's cloth snaps at the end of a sweep: two quick taut snaps */
    SOUND_KITE_ROCK,       /* a kite scout rocks before it drops its bomb: the kite's frame creaks and the cloth rustles */
    SOUND_KITE_DROP,       /* a kite scout lets its snowball bomb go: a rustle of the pouch, a fuse hiss and a falling whistle */
    SOUND_KITE_BOMB_BURST,       /* a snowball bomb bursts: a soft poof, a low thump and a long fine hiss of snow */
    SOUND_KITE_HIT,       /* a kite scout is struck: a rip of cloth and a thin squeal as it is flung away */
    SOUND_KNIGHT_STEP,       /* an ice knight takes a step: a heavy thud of the greaves and a clink of plate */
    SOUND_KNIGHT_SCRAPE,       /* an ice knight lowers its shield: a long rising scrape of ice on ice */
    SOUND_KNIGHT_CHARGE,       /* an ice knight charges: a deep roar of the rush with an armoured gallop under it */
    SOUND_KNIGHT_CRACK,       /* an ice knight's shield cracks on the first blow: a sharp crack, a low thump and tinkling splinters */
    SOUND_KNIGHT_HIT,       /* an ice knight falls to the second blow: a ringing clang, a heavy crash and a rain of ice shards */
    SOUND_SHIELD_PICKUP,       /* he takes up the Holly Shield: a wooden knock and a bright three-note holly-bell arpeggio */
    SOUND_SHIELD_RAISE,       /* he raises the shield: a short wooden creak and a dull thud */
    SOUND_SHIELD_GLANCE,       /* a projectile glances off the shield: a bright metallic ting with a spark of crackle */
    SOUND_SHIELD_DASH,       /* the shield dash: a rushing whoosh with a heavy wooden thump behind it */
    SOUND_FORT_LEVER,       /* a lever box thrown: an iron click, then a hollow thunk of the mechanism */
    SOUND_BRIDGE_LOWER,       /* a drawbridge lowers: a long rattle of chain links on a slowing winch, then the leaf's heavy thud and a puff of snow */
    SOUND_GATE_CHAIN,       /* a portcullis rises or drops on its chain: a quick ratchet of clanks that speeds up */
    SOUND_GATE_SLAM,       /* a portcullis slams shut: a ringing iron crash and a deep boom */
    SOUND_CATAPULT_CREAK,       /* a catapult's arm is wound back: a long wooden groan that climbs, with the click of a ratchet */
    SOUND_CATAPULT_LAUNCH,       /* a catapult lets go: a snap of the arm and a whump as the snowball leaves */
    SOUND_CATAPULT_LAND,       /* a catapulted snowball bursts: a dull thump and a hiss of snow */
    SOUND_PUP_BARK,       /* a sled-dog pup yaps twice: a high, eager bark */
    SOUND_PUP_FREE,       /* a pup's cell opens: bars clatter and a happy yip rises */
    SOUND_SLIDER_SCRAPE,       /* a sliding ice block turns at the end of its rail: a grinding scrape and a dull knock */
    SOUND_BANNER_SHATTER,       /* the Baron's banner shatters at the keep's top: a glassy crash of ice and a bright shimmer */
    SOUND_SHIELD_SMASH,       /* the shield smashes a cracked snow-brick wall: a hard crack, a deep thump and a rattle of falling bricks */
    SOUND_SCARECROW_RUSTLE,       /* the scarecrow shuffles: a dry rustle of straw, a soft scuff */
    SOUND_SCARECROW_RAISE,       /* the scarecrow cocks the pitchfork back: a rising wooden creak and a thin glint of iron */
    SOUND_SCARECROW_LUNGE,       /* the scarecrow stabs: a fast whoosh of air and a hollow wooden thud */
    SOUND_SCARECROW_HIT,       /* a scarecrow is struck: a burst of dry straw and a limp wooden clatter */
    SOUND_CROW_CAW,       /* the crow ruffles up and caws: a harsh, cocky croak falling in pitch */
    SOUND_CROW_FLAP,       /* a crow beats its wings: a soft double flutter of feathers */
    SOUND_CROW_DROP,       /* the crow lets the horseshoe go: a small iron clink and a thin whistle falling away */
    SOUND_CROW_CLANG,       /* the horseshoe lands: a bright ringing clang of iron on boards */
    SOUND_CROW_HIT,       /* a crow is struck: a startled squawk and a flutter of black feathers */
    SOUND_BRUTE_STEP,       /* the brute plods: a heavy boot on timber and the drag of a chain */
    SOUND_BRUTE_WHIRL,       /* the brute whirls the hook on its chain over its head: a rising whirring of links and air */
    SOUND_BRUTE_SWING,       /* the hook comes down: a heavy whoosh and an iron clang on the floor */
    SOUND_BRUTE_HURT,       /* a blow staggers the brute: a gruff grunt and the rattle of its chain */
    SOUND_BRUTE_HIT,       /* the brute is thrown by the last blow: a roaring bellow, a crash of iron and a long clatter */
    SOUND_REINS_PICKUP,       /* he takes the Golden Reins: a warm rising run of three golden bells and a leather creak */
    SOUND_REINS_LASH,       /* the lasso is thrown: a leather whip-crack, a quick whistle of rope and a snap at the end */
    SOUND_REINS_HOOK,       /* the lasso catches an iron ring: a bright iron clink, a rope pulling tight and a short creak */
    SOUND_REINS_LET_GO,       /* he lets go of the rope: a quick rope slither and a soft whoosh as he flies off */
    SOUND_REINS_HIT,       /* the lasso snaps round a foe: a sharp leather slap and a low thump */
    SOUND_CALF_CRACK,       /* a stall gate cracks under the blow: splintering timber and a startled little bleat */
    SOUND_CALF_FREED,       /* the stall gate bursts open: a clatter of boards and a happy rising bleat */
    SOUND_CALF_BLEAT,       /* a freed calf bleats for joy as it hops: a short, high, wobbling bleat */
    SOUND_CALVES_FREED,       /* all five calves are free: a bright jingle of sleigh bells running up and a chorus of bleats, as the coins rain */
    /* Arctic Falls: the Narwhal Harpoon, the three creatures, the geysers, the floes and the seal pups (net new, 2026-12-20) */
    SOUND_HARPOON_PICKUP,  /* he takes the Narwhal Harpoon: three icy bell tones rising, a shimmer of frost over them */
    SOUND_HARPOON_THROW,  /* the harpoon leaves his hand: a hard whoosh and a low thwip as the tether pays out */
    SOUND_HARPOON_STICK,  /* the harpoon bites into the ice: a sharp crack, a dull thunk, the shaft ringing */
    SOUND_HARPOON_PIERCE,  /* the charged harpoon goes through a cracked wall: glass shattering and bright pings that fall away */
    SOUND_HARPOON_HIT,  /* the harpoon strikes a creature: a heavy wet thwack and a ring of steel */
    SOUND_HARPOON_STEP_GONE,  /* a harpoon step lets go of the wall: a small crack and a tinkle of ice falling */
    SOUND_TROOPER_LEAN,  /* a Frost Penguin Trooper leans forward to charge: the dented tin helmet rattles and a squeak rises */
    SOUND_TROOPER_SLIDE,  /* the trooper belly-slides over the ice: a long hiss of snow and a low scrape */
    SOUND_TROOPER_DIZZY,  /* the trooper comes to a stop and wobbles: a slide-whistle "bwoo-oo-oo" that sways down */
    SOUND_TROOPER_HIT,  /* the trooper is struck: a cartoon squawk and the clang of the tin helmet */
    SOUND_TROOPER_WADDLE,  /* a waddling step of a trooper on the ice: a small flat slap */
    SOUND_PIRANHA_RIPPLE,  /* the shadow of an Icefang Piranha crosses under the water: a soft ripple that swells */
    SOUND_PIRANHA_LEAP,  /* the piranha bursts out of the water: a spray of water and a bright upward chirp */
    SOUND_PIRANHA_SPLASH,  /* the piranha drops back into the water: a plunge and a round bloop */
    SOUND_PIRANHA_HIT,  /* the piranha is struck: a thin squeal and a snap of teeth */
    SOUND_WALRUS_STEP,  /* the Walrus Bruiser shuffles forward: a heavy thump and the flap of a flipper */
    SOUND_WALRUS_BELLOW,  /* the walrus rears up and bellows: a great low honk that swells, with a rasp in it */
    SOUND_WALRUS_SLAM,  /* the walrus slams both flippers down: a huge thud and the ice splitting */
    SOUND_WALRUS_HIT,  /* the walrus is struck: a grumpy "uurgh" that falls, and a thud */
    SOUND_WALRUS_CRACK,  /* a crack races across the ice from the slam: a zip of splitting that runs away */
    SOUND_GEYSER_BUBBLE,  /* a geyser hole bubbles before it erupts: a low hiss and little plops */
    SOUND_GEYSER_ERUPT,  /* a geyser erupts: a booming rush of water and a long hiss of spray */
    SOUND_FLOE_CREAK,  /* a floe rocks under his weight: ice groaning and a slosh of water */
    SOUND_SEAL_CRACK,  /* the ice pocket round a seal pup cracks: a creak and a sharp snap, and a worried squeak */
    SOUND_SEAL_FREED,  /* a seal pup breaks free: the ice bursting, and two happy barks */
    SOUND_SEAL_CHEER,  /* a freed pup hops for joy: one small bright bark */
    SOUND_SEALS_FREED,  /* all five seal pups are free: a rising fanfare of icy bells and a happy bark */
    /* The Clocktower: its three sentries, its works, the clock-mice, the Chrono Pocket Watch and midnight (net new, 2026-12-21) */
    SOUND_COG_TICK,  /* a Cog Beetle's clockwork ticks as it walks: two tiny clicks (it repeats: mild) */
    SOUND_COG_REAR,  /* the beetle winds itself up to nip: a ratchet of clicks that quicken and climb */
    SOUND_COG_NIP,  /* its pincers snip shut: two bright clacks of brass */
    SOUND_COG_HIT,  /* the beetle is struck: a spring lets go with a sproing and its tin shell clatters */
    SOUND_SENTRY_CHIME,  /* a Cuckoo Sentry's door flaps open: two sour music-box notes, the warning */
    SOUND_SENTRY_LAUNCH,  /* it is thrown out on its spring: a rising boing and a rush of air */
    SOUND_SENTRY_CLACK,  /* its wooden wings clack like castanets */
    SOUND_SENTRY_SHUT,  /* the little door shuts behind it: a wooden knock and the latch */
    SOUND_SENTRY_HIT,  /* the cuckoo is struck: a cracked two-note squawk and splintering wood */
    SOUND_GARGOYLE_REAR,  /* the Chime Gargoyle rears: a low bell tone that swells under grinding stone */
    SOUND_GARGOYLE_SLAM,  /* the hammer strikes its bell: one great clang */
    SOUND_GARGOYLE_RING,  /* the ring of sound races out along the floor: a wavering hum falling away */
    SOUND_GARGOYLE_HURT,  /* the first blow: a stone grunt and its bell knocked askew */
    SOUND_GARGOYLE_HIT,  /* the gargoyle is thrown: stone cracking apart and the bell tumbling after */
    SOUND_PENDULUM_TOCK,  /* a great pendulum passes the bottom of its swing: a deep wooden tock */
    SOUND_PAWL_CLICK,  /* a spring pawl draws back with a click: the warning */
    SOUND_PAWL_SNAP,  /* the pawl snaps across: hard steel on steel */
    SOUND_WEIGHT_DROP,  /* a counterweight is let go: its chain runs rattling over the wheel */
    SOUND_WEIGHT_THUD,  /* it reaches the bottom: a heavy iron thud */
    SOUND_TEETH_CLANK,  /* the works catch him: a clank of teeth and a jangle */
    SOUND_CLOCK_LEVER,  /* a lever box is thrown: a brass clunk and a small bright ping */
    SOUND_CLOCK_WIND,  /* the winding key goes round: three turns of the ratchet, each higher */
    SOUND_TUBE_IN,  /* the mail tube takes him: a sucking rush of air that climbs, and a thoonk */
    SOUND_TUBE_OUT,  /* ...and spits him out: a hollow pop and a hiss */
    SOUND_BRASS_PANEL,  /* a brass panel grinds up into the roof and seats with a clunk */
    SOUND_MOUSE_CRACK,  /* a clock-mouse's glass case cracks: a sharp tick of glass and a worried squeak */
    SOUND_MOUSE_FREED,  /* the case shatters and the mouse squeaks for joy, twice */
    SOUND_MOUSE_CHEER,  /* a freed mouse hops: one small squeak */
    SOUND_MICE_FREED,  /* all five mice are free: the music box plays up its comb and they squeak along */
    SOUND_WATCH_PICKUP,  /* he takes the Chrono Pocket Watch: its lid clicks and the music box inside chimes up */
    SOUND_WATCH_CHARGED,  /* the watch is wound full: two quick ticks and a high ting */
    SOUND_WATCH_PULSE,  /* time slows: a shimmering swell that sags down, its ticks drawing apart */
    SOUND_WATCH_WIDE,  /* the charged pulse: a deep stroke under a wider, longer sag of time */
    SOUND_WATCH_END,  /* time runs true again: ticks hurrying back up */
    SOUND_MIDNIGHT_TOLL,  /* the great bell tolls midnight: one vast, slow stroke */
    SOUND_GEAR_FREE,  /* the jammed gear snaps free: a crack of metal and the whole works whirring up */
    SOUND_BLOW,         /* his blow lands on any creature: a short solid "whack" (a crack, a wooden tok, a low thump), under that creature's own cry */
    /* The Hot Springs: the Silver Crane Fan, the three creatures, the hazards, the scenery and the baby monkeys (net new, 2026-12-21) */
    SOUND_MACAQUE_STEP,    /* a macaque's paw pats the wet rock: a small soft slap */
    SOUND_MACAQUE_HOP,     /* it gathers itself and hops: a cheeky two-note 'ee-ip!' that leaps up */
    SOUND_MACAQUE_LAND,    /* it lands: a soft double thump and the flap of its towel */
    SOUND_MACAQUE_ADJUST,  /* it sits and pushes its towel back up: a grumbling little 'hrm-hm-hm' and a rustle of cloth */
    SOUND_MACAQUE_HIT,     /* a macaque is struck: a shrill screech that shoots up and cracks */
    SOUND_WISP_WHISTLE,    /* a Kettle Wisp is about to blow: its whistle rises for the whole warning, the lid starting to chatter */
    SOUND_WISP_BURST,      /* the kettle blows: a sharp cone of steam bursts from the spout and the lid rattles */
    SOUND_WISP_HIT,        /* a kettle is struck: a tin 'bong' and its whistle running out of puff */
    SOUND_TOAD_GURGLE,     /* a Geyser Toad's throat swells: a deep wet gurgle that climbs */
    SOUND_TOAD_SPIT,       /* the toad spits: a wet 'ptoo!' and the water whistling up into its arc */
    SOUND_TOAD_SPLASH,     /* the scalding arc comes down: a broad splat of water and a sizzle */
    SOUND_TOAD_HOP,        /* the toad heaves itself out of its pool: a rubbery rising croak and water sliding off */
    SOUND_TOAD_LAND,       /* it drops into another pool: a fat plunge and rings lapping */
    SOUND_TOAD_HURT,       /* the first blow only staggers it: a gruff, offended 'gronk' */
    SOUND_TOAD_HIT,        /* the toad is thrown: a great croak that tumbles away, bubbles after it */
    SOUND_SPRING_BUBBLE,   /* a hot-spring geyser stirs: fat bubbles rising quicker and quicker */
    SOUND_SPRING_ERUPT,    /* the geyser goes up: a warm roar of water, a hollow boom under it and the spray pattering back */
    SOUND_VENT_PUFF,       /* a bathhouse vent grate puffs: an iron tick and a soft breath of steam */
    SOUND_DRIP_SHAKE,      /* a snowmelt icicle loosens: a thin creak and two drips */
    SOUND_DRIP_SHATTER,    /* the icicle bursts on the wet rock: a bright splintering and a splash */
    SOUND_ROCK_SPIKE,      /* he runs onto volcanic spikes: a gritty stony crunch and a sharp stab */
    SOUND_SCALD_SPLASH,    /* he drops into the scalding water: a deep sploosh and a long angry hiss */
    SOUND_PLANK_CREAK,     /* a bamboo plank starts to give under him: a hollow creak with two little cracks */
    SOUND_PLANK_BREAK,     /* the planks give way: bamboo snapping, hollow poles knocking as they fall */
    SOUND_FAN_PICKUP,      /* he takes up the Silver Crane Fan: a silk flick opening and four high silver chimes on a rising breeze */
    SOUND_FAN_GUST,        /* one beat of the fan: the silk snaps and a puff of wind rushes off */
    SOUND_FAN_GALE,        /* the charged fan lets a gale go: a great sweep of wind across the screen, a crane's two-note cry in it */
    SOUND_FAN_GLIDE,       /* the fan opens over his head and catches the air: a soft silken flutter */
    SOUND_CURTAIN_PART,    /* the steam curtain is blown apart: a long sighing whoosh and a glassy shimmer from the cave behind */
    SOUND_BAMBOO_GATE,     /* the bamboo gate draws up into the rock: poles knocking in a quickening run, a rope creaking */
    SOUND_SPRING_LEVER,    /* a bathhouse lever is thrown: a wooden clack, then water gurgling off through its new pipe */
    SOUND_BUN_COIN,        /* a steamed bun coin: a soft warm 'pop' and a little two-note ting */
    SOUND_SPRING_CHARM,    /* a hidden charm from a fog bank: a small temple bell and three twinkles */
    SOUND_MONKEY_CRACK,    /* a monkey's bamboo cage cracks: a dry split and a worried little 'oo?' */
    SOUND_MONKEY_FREED,    /* a baby monkey is free: poles tumbling and a happy 'oo-oo-ee!' climbing */
    SOUND_MONKEY_CHEER,    /* a freed baby monkey hops for joy: one tiny bright 'eep!' */
    SOUND_MONKEYS_FREED,   /* all five baby monkeys are free: temple bells running up a five-note scale and a chatter of delight as the coins rain */
    SOUND_VENT_HISS,       /* a vent grate is about to puff: a thin hiss that swells and a ping of hot iron */
    SOUND_COURTIER_GLIDE,  /* a courtier glides: a soft swish of silk over polished ice */
    SOUND_COURTIER_BOW,  /* a courtier bows: a little porcelain creak and a polite two-note chink */
    SOUND_COURTIER_RAISE,  /* the courtier raises its arm: a thin glassy note sliding up, the warning */
    SOUND_COURTIER_SPIN,  /* the courtier pirouettes: a whirl of skirts, round and round */
    SOUND_COURTIER_HIT,  /* a courtier is struck: porcelain cracking and a startled "oh" */
    SOUND_PRISM_TINKLE,  /* a prism sprite circles: a faint tinkle of crystal */
    SOUND_PRISM_CHIME,  /* a prism sprite gathers light: a rising chime, four notes climbing with the rose flash */
    SOUND_PRISM_FIRE,  /* a prism sprite fires: a bright searing zing that falls away */
    SOUND_PRISM_HIT,  /* a prism sprite is struck: crystal shards scattering and a squeak */
    SOUND_SENTINEL_STEP,  /* a glass sentinel steps: a heavy glassy thud that rings */
    SOUND_SENTINEL_PLANT,  /* the sentinel plants its halberd: one deep bell-like chime, long and solemn */
    SOUND_SENTINEL_STAMP,  /* the sentinel stamps: a great boom and the mirror floor splitting away from it */
    SOUND_SENTINEL_HURT,  /* the sentinel is cracked but stands: a sharp split and a low groan of glass */
    SOUND_SENTINEL_BREAK,  /* the sentinel is felled: the whole statue bursting into shards */
    SOUND_MIRROR_PICKUP,  /* the Sunlight Hand Mirror is lifted: a warm rising arpeggio of light */
    SOUND_MIRROR_CHARGED,  /* the mirror has gathered its light: one high clear "ting" */
    SOUND_MIRROR_FLASH,  /* the mirror flashes: a quick bright "shwing" of sunlight */
    SOUND_MIRROR_WIDE,  /* the charged mirror: a wide blaze of light, a chord that swells and shimmers */
    SOUND_MIRROR_BOUNCE,  /* the beam glances off a mirror: a bright "pink" */
    SOUND_MIRROR_HIT,  /* sunlight strikes a creature: a sizzling flare and a chink of glass */
    SOUND_SOCKET_LIT,  /* a prism socket drinks the light: a rainbow of bells opening outward */
    SOUND_HALLS_BRIDGE,  /* a bridge of light forms: a humming swell with sparkles climbing over it */
    SOUND_HALLS_PANEL_WARN,  /* a sliding mirror panel is about to move: a clear glass chime, twice */
    SOUND_HALLS_PANEL_SLAM,  /* the mirror panel slams back: a heavy glassy clap */
    SOUND_HALLS_PANEL_OPEN,  /* the mirror panel slides aside: a long smooth glide of glass on silver */
    SOUND_HALLS_LEVER,  /* a silver lever is thrown: a clunk and a small bright latch */
    SOUND_HALLS_SWEEP,  /* a low chandelier swings through: a whoosh with its crystals jingling */
    SOUND_HALLS_BEAM_ON,  /* a fixed prism beam flashes on: a sharp snap of light */
    SOUND_HALLS_ICICLE,  /* an icicle chandelier is bumped: a sharp clink of hanging ice */
    SOUND_HALLS_SPIKES,  /* a crystal spike cluster pricks him: a brittle jab */
    SOUND_HALLS_CRUMBLE,  /* a crumbling ledge of ice gives way: a creak, then pieces falling */
    SOUND_HALLS_SHATTER,  /* an ice sculpture shatters, coins chinking out of it */
    SOUND_HALLS_COIN,  /* a silver crystal coin: two quick glassy notes */
    SOUND_HALLS_WARP,  /* a mirror takes him in: a shimmering dive through glass */
    SOUND_FAIRY_CRACK,  /* a snow-fairy's lantern cracks: a little snap and a hopeful tinkle */
    SOUND_FAIRY_FREED,  /* a snow-fairy flies free: a giggling flutter of tiny bells */
    SOUND_FAIRY_CHEER,  /* a freed fairy sings one small bright note */
    SOUND_FAIRIES_FREED,  /* all five snow-fairies are free: a choir of bells rising into a chord */
    SOUND_HALLS_MIRRORS_BREAK,  /* the palace mirrors shatter into a shower of light */
    SOUND_ZOMBIE_RISE,  /* the earth breaks and something low groans up out of it */
    SOUND_ZOMBIE_GROAN,  /* a slow, hollow "uuurgh" */
    SOUND_ZOMBIE_HAUL,  /* a hand drags it on over the grit */
    SOUND_ZOMBIE_HIT,  /* a wet squelch and it is sent flying */
    SOUND_ZOMBIE_SINK,  /* the ground takes it back */
    SOUND_GHOST_MOAN,  /* a far "ooOOoo" that swells and wavers */
    SOUND_GHOST_LUNGE,  /* it rushes him: a rising shriek of air */
    SOUND_GHOST_HIT,  /* the spirit is popped: a fluttering whistle falling away */
    SOUND_HAG_ENTER,  /* she sweeps in on the broom */
    SOUND_HAG_CACKLE,  /* "hee-hee-hee-heee!", each one higher */
    SOUND_HAG_CAST,  /* the wand gathers its light: a hum climbing */
    SOUND_HAG_HEX,  /* the hex leaps off the wand */
    SOUND_HAG_BURST,  /* a hex fizzes out on the stones */
    SOUND_HAG_SWOOP,  /* she dives flat past him */
    SOUND_HAG_SHAKE,  /* she shakes the roof: a grinding rumble */
    SOUND_SKULL_FALL,  /* a skull whistles down */
    SOUND_SKULL_BREAK,  /* old bone cracks and skitters */
    SOUND_HAG_SUMMON,  /* she calls the dead: a dark chord climbing */
    SOUND_HAG_DIZZY,  /* her head spins: little stars going round */
    SOUND_HAG_HURT,  /* a sharp "yeow!" */
    SOUND_HAG_SHIELD,  /* the blow glances off her ward */
    SOUND_HAG_SHRIEK,  /* a furious screech: the next round is worse */
    SOUND_HAG_WAIL,  /* beaten: a long wail sliding down */
    SOUND_HAG_THUD,  /* she lands in a heap */
    SOUND_HAG_FLEE,  /* off she goes, laughing into the distance */
    SOUND_SANTA_CAGE_HIT,  /* his fist rings on the iron bars */
    SOUND_SANTA_CAGE_BREAK,  /* the bars burst apart and a bright chord answers */
    SOUND_SANTA_HO,  /* "ho! ho! ho!", round and deep, with a jingle */
    SOUND_SANTA_DASH,  /* boots and jingle bells hurrying off */
    SOUND_PASSAGE_GRIND,  /* stone grinding on stone as the way opens */
    SOUND_PASSAGE_ENTER,  /* the cold night air takes them */
    SOUND_HEX_MARK,  /* a sour sting: the Witch has caught him */
    SOUND_GIFT_THROW,  /* a present swished over the side */
    SOUND_GIFT_LAND,  /* far below, a small chime: it has found its home */
    SOUND_SLEIGH_ARRIVE,  /* sleigh bells coming nearer */
    SOUND_SLEIGH_TAKE_OFF,  /* bells, a rush of air and they are up */
    SOUND_END_CHIME,  /* a shimmering chord climbing as the words are written */
    SOUND_DEDICATION_BELL,  /* one soft, warm bell */
    SOUND_FLOOR_CRACK,  /* the ice floor creaks and splits, quicker and quicker */
    SOUND_FLOOR_BREAK,  /* it gives way, and they are falling */
    SOUND_BARNEY_BARK,  /* "Woof, woof!": two round barks from the chest */
    SOUND_BARNEY_YIP,  /* he has seen a coin: one short bright yip */
    SOUND_BARNEY_HOP,  /* he hops in beside Bernie: paws pattering down and two happy pants */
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
