/*
 * tuning.h - Gameplay feel constants.
 *
 * Every value here is meant to be tweaked while play-testing.
 * Units: pixels and seconds (so speeds are px/s and accelerations px/s^2).
 */
#ifndef BERNIE_TUNING_H
#define BERNIE_TUNING_H

/* ---- Bernie: body ------------------------------------------------------ */
#define PLAYER_WIDTH            12.0f
#define PLAYER_HEIGHT           22.0f   /* standing */
#define PLAYER_DUCK_HEIGHT      16.0f   /* fits a one-tile-high gap exactly */

/* ---- Bernie: horizontal movement --------------------------------------- */
#define PLAYER_MAX_SPEED        100.0f
#define PLAYER_DUCK_SPEED        50.0f  /* ducked walking: half the top speed */
#define PLAYER_GROUND_ACCEL     650.0f
#define PLAYER_GROUND_FRICTION  750.0f
#define PLAYER_TURN_DECEL      1100.0f  /* braking while pushing the other way */
#define PLAYER_DUCK_FRICTION    300.0f  /* slowing down while ducked (a short slide) */
#define PLAYER_AIR_ACCEL        480.0f  /* steering while airborne */
#define PLAYER_AIR_DRAG           0.0f  /* none: momentum is kept in the air */

/*
 * ---- Jumping and gravity --------------------------------------------------
 * One constant gravity acts on everything, rising or falling, so a jump is a
 * symmetric parabola (h = v^2 / 2g, apex at t = v / g). Instead of picking g
 * and v by hand we choose how high and how long the jump is and derive both:
 *   g = 2h / t^2        v = 2h / t
 */
#define PLAYER_JUMP_HEIGHT       50.4f  /* px at the apex, button held (~3 tiles) */
#define PLAYER_JUMP_APEX_TIME     0.35f /* seconds from take-off to the apex */
#define GRAVITY    (2.0f * PLAYER_JUMP_HEIGHT / \
                    (PLAYER_JUMP_APEX_TIME * PLAYER_JUMP_APEX_TIME))
#define PLAYER_JUMP_SPEED  (2.0f * PLAYER_JUMP_HEIGHT / PLAYER_JUMP_APEX_TIME)

#define PLAYER_JUMP_CUT_SPEED   140.0f  /* upward speed cap once released */
#define PLAYER_MAX_FALL_SPEED   380.0f  /* terminal velocity */
#define PLAYER_COYOTE_TIME        0.08f /* grace after walking off a ledge */
#define PLAYER_JUMP_BUFFER_TIME   0.10f /* early press remembered until landing */

/*
 * ---- Bernie: somersault, and the double jump -------------------------------
 * A second jump press while airborne (once per jump) tucks him into a spinning
 * somersault until he lands, and it is a second jump (the user, 2026-12-10:
 * "double-jump capabilities ... pressing SPACE while airborne triggers a second
 * jump that allows him to go 50% higher in somersaults"; the user's correction:
 * the second jump is 50% the height of the first, 1.5x the height overall): he
 * is thrown up again, PLAYER_DOUBLE_JUMP_HEIGHT high from where he is (the button held
 * decides the height as on the ground), with the same gravity and steering.
 * It also adds a smashing landing: while he falls in a somersault, anything
 * breakable under his feet is destroyed and he carries on falling through it.
 */
#define PLAYER_DOUBLE_JUMP_SCALE  0.5f  /* the second jump is this fraction of the first: 50% of it, so 1.5x overall */
#define PLAYER_DOUBLE_JUMP_HEIGHT (PLAYER_JUMP_HEIGHT * PLAYER_DOUBLE_JUMP_SCALE)   /* px at its apex, button held (25.2: about 1.6 tiles) */
#define PLAYER_SOMERSAULT_REACH   1.5f  /* px below his feet that already count */

/* ---- Bernie: punch ------------------------------------------------------ */
#define PLAYER_PUNCH_DURATION     0.30f
#define PLAYER_PUNCH_ACTIVE_START 0.08f /* seconds after start the fist is live */
#define PLAYER_PUNCH_ACTIVE_END   0.22f
#define PLAYER_FIST_REACH         8.0f  /* beyond the body edge */
#define PLAYER_FIST_HEIGHT        8.0f
#define PLAYER_FIST_TOP_STAND    13.0f  /* top of fist above the feet */
#define PLAYER_FIST_TOP_DUCK      9.0f

/* ---- Claire, Bernie's sister (npc/claire.h) -------------------------------- */
#define CLAIRE_STATURE            0.8f  /* her height as a share of his: 20% shorter (Player.stature); his width, jump and speed are hers too */
#define CLAIRE_FOLLOW_START_PX    38.0f /* the CPU walks after him once she is this far from him (px between their middles)... */
#define CLAIRE_FOLLOW_STOP_PX     22.0f /* ...and stops when she is this close: she stays beside him, not on top of him */
#define CLAIRE_LEASH_PX           230.0f /* farther than this (or CLAIRE_LEASH_HEIGHT_PX above or below him) for CLAIRE_LEASH_TIME, she hops back in beside him */
#define CLAIRE_LEASH_HEIGHT_PX    120.0f
#define CLAIRE_LEASH_TIME         1.0f
#define CLAIRE_STUCK_TIME         1.4f  /* wanting to walk and not moving for this long: she hops in beside him too */
#define CLAIRE_SIDE_PX            20.0f /* how far from his middle she lands when she hops in */
#define CLAIRE_LOOK_PX            9.0f  /* how far ahead of her middle she looks for a wall or a gap */
#define CLAIRE_JUMP_HOLD_TIME     0.30f /* the CPU keeps the jump button down this long (a full jump, not a hop) */
#define CLAIRE_LEDGE_PX           22.0f /* he is this much higher than she is, and close: she jumps up after him */
#define CLAIRE_FOE_REACH_PX       24.0f /* a creature this close (beyond her body's edge) is in her reach: she turns and punches */
#define CLAIRE_PUNCH_GAP          0.50f /* the CPU's rest between two punches */
/* The talk (world/dialog.h): white capitals typed one by one into a black box at the top, like the old RPGs and Alex Kidd's shops. */
#define DIALOG_LETTERS_PER_SECOND 48.0f /* letters shown a second: quicker than anyone types */
#define DIALOG_ROWS               3     /* lines of text the box shows at once; a longer message is scrolled with the directionals */
#define DIALOG_SCALE              1     /* a font pixel is this many logical pixels (it was 2: "way too big", the user, 2026-12-14: half) */
#define DIALOG_ADVANCE_PX         6     /* the font's advance (ui/font.h FONT_ADVANCE: world cannot include ui; test_dialog checks they are equal) */
#define DIALOG_MARGIN_PX          8     /* the box's distance from the screen's top and sides */
#define DIALOG_PAD_PX             8     /* the text's distance from the box's edge */
#define DIALOG_LINE_GAP_PX        3     /* between two lines of text */
#define DIALOG_ARROW_PX           10    /* the strip at the box's right edge kept free of letters for its arrows */
#define DIALOG_LOCK_TIME          0.5f  /* a button that is already down as the box opens cannot skip its first message */
#define DIALOG_SCROLL_REPEAT      0.14f /* seconds between lines scrolled while a directional is held */
#define DIALOG_START_TIME         1.0f  /* the meeting with Claire starts this long after the level does (the fade-in is over, he has landed) */
#define DIALOG_BLIP_GAIN          0.45f /* the letters' blip is played this loud (of its own level): subtle, never annoying over a long talk */
#define DIALOG_NEXT_GAIN          0.6f
#define DIALOG_BLIP_PITCH_BERNIE  1.0f  /* the typing blip's pitch for each speaker: hers is higher */
#define DIALOG_BLIP_PITCH_CLAIRE  1.35f
#define DIALOG_BLIP_PITCH_SANTA   0.62f /* deep and round */
#define DIALOG_BLIP_PITCH_BARNEY  0.8f  /* gruff */
#define DIALOG_BLIP_PITCH_WITCH   1.7f  /* thin and sharp */

#define CLAIRE_DASH_SCALE         2.0f  /* left behind and out of sight, she does not pop up beside him: she comes running in from the edge of the screen, this many times his pace (Player.run_scale) */
#define CLAIRE_ENTRY_PX           12.0f /* she starts this far beyond the screen's edge, so she is seen to run in */
#define CLAIRE_ENTRY_COLS         8     /* how many columns beyond the edge she looks along for floor to start from */
#define CLAIRE_DASH_MAX_TIME      6.0f  /* a run-in that has not got her to him by now hops her in beside him, as before */
#define CLAIRE_CART_GAP_PX        34.0f /* in her minecart she keeps at least this far from his (a tub is 29 px wide), so the two carts run one behind the other */
#define CLAIRE_COIN_REACH_PX      120.0f /* a coin this near her (across) is one she runs to take, as long as it is... */
#define CLAIRE_COIN_UP_PX         48.0f /* ...no higher than this above her feet (a jump of hers), no lower than CLAIRE_COIN_DOWN_PX below them, and... */
#define CLAIRE_COIN_DOWN_PX       20.0f
#define CLAIRE_COIN_LEASH_PX      170.0f /* ...no farther than this from Bernie, so she never wanders off after one (CLAIRE_LEASH_PX is 230) */
#define CLAIRE_COIN_GRAB_PX       3.0f  /* she stops once her middle is this close to the coin's (it is touched long before) */
#define CLAIRE_COIN_PATIENCE      2.5f  /* seconds after one coin she can still not reach before she gives up on coins... */
#define CLAIRE_COIN_REST          3.0f  /* ...for this long */

/* ---- Barney, his jack russell (npc/barney.h, npc/dog_path.h) ------------- */
#define BARNEY_WIDTH              14.0f /* his box: a tile holds him, so he gets into any hole a coin can roll into */
#define BARNEY_HEIGHT             14.0f
#define BARNEY_REACH_PX           5.0f  /* his head reaches this far out of his box: what he takes a coin with */
#define BARNEY_RUN_SPEED          220.0f /* px/s, after a coin or catching up (Bernie runs at 100) */
#define BARNEY_TROT_SPEED         112.0f /* ...and going along beside him */
#define BARNEY_CLIMB_SPEED        130.0f /* up and down a ladder */
#define BARNEY_LEAP_COLS          12    /* the widest leap, in columns: over any moat or pit of the game */
#define BARNEY_LEAP_ROWS          8     /* ...and the highest: from the street to the roofs of Gingerbread Village */
#define BARNEY_LEAP_SPEED         320.0f /* px/s across: a longer leap goes higher rather than faster than this */
#define BARNEY_LEAP_COST          0.15f /* seconds a leap is held to cost beyond its time in the air: he runs where he can */
#define BARNEY_ACCEL              900.0f /* px/s2: how fast he gets up to speed */
#define BARNEY_THINK_TIME         0.25f /* seconds between two looks round (the nearest coin, the way there) */
#define BARNEY_FOLLOW_START_PX    58.0f /* with no coin about, he goes after Bernie from this far away... */
#define BARNEY_FOLLOW_STOP_PX     36.0f /* ...and stops this close: beyond Claire (CLAIRE_FOLLOW_STOP_PX) */
#define BARNEY_CLEAR_PX           14.0f /* nearer than this to Bernie's middle he cannot be seen behind him */
#define BARNEY_FOLLOW_ROWS_PX     20.0f /* Bernie is this much above or below him: he goes too, however near */
#define BARNEY_GALLOP_STEPS       7     /* a way this many steps long is run... */
#define BARNEY_TROT_STEPS         3     /* ...down to this many, which are trotted */
#define BARNEY_LOST_TIME          1.5f  /* no way to Bernie for this long: he runs in from the edge of the screen, or hops in beside him */
#define BARNEY_SIDE_PX            24.0f /* how far from Bernie's middle he keeps, and is put when he hops in */
#define BARNEY_YIP_GAP            4.0f  /* he yips at a coin he has seen at most this often */
#define BARNEY_YIP_TIME           0.24f /* ...and stands for it this long */
#define BARNEY_SIT_TIME           2.5f  /* standing about for this long, he sits */
#define BARNEY_MEET_TIME          0.45f /* his cell is open this long before the two talk */
#define BARNEY_CELL_WIDTH         30.0f /* his cell is wider than a pup's: a blow on any of it breaks it */
#define BARNEY_CELL_CLEAR_PX      24.0f /* the cell he is in is one with no lamp post this near its middle, if there is one */

/* ---- Bernie: snowballs -------------------------------------------------- */

/* ---- Bernie: scooping and throwing snow (hold Shift) ----------------------- */
/*
 * One cycle: bend down, scoop snow from the ground, stand and wind up, swing,
 * release, follow through. Times are seconds from the start of the cycle, in
 * order. Shift only works on a snowy surface (tilemap_is_snowy) and must stay
 * down until PLAYER_SNOW_RELEASE, when the snowball
 * leaves his hand; letting go earlier aborts the cycle. Afterwards Shift may
 * be released, or kept down to start the next cycle after a short rest (see
 * PLAYER_SNOW_FIRE_RATE). While Shift is
 * down on snow he is planted: he can neither walk nor jump.
 */
#define PLAYER_SNOW_BEND_END      0.10f /* leaning down toward the snow */
#define PLAYER_SNOW_SCOOP_END     0.28f /* hand in the snow, packing a ball */
#define PLAYER_SNOW_WIND_END      0.36f /* standing up, arm cocked back */
#define PLAYER_SNOW_RELEASE       0.42f /* arm swung forward: the ball leaves */
#define PLAYER_SNOW_DURATION      0.58f /* end of the follow-through */
/*
 * Rate of fire, relative to throwing back to back: 1.0 would start the next
 * cycle the moment one ends, 0.5 halves the number of throws per second. The
 * animation itself is not slowed; Bernie just rests, planted, between throws
 * (after a throw only: aborting a cycle costs nothing).
 */
#define PLAYER_SNOW_FIRE_RATE     0.5f
#define PLAYER_SNOW_COOLDOWN     (PLAYER_SNOW_DURATION * \
                                  (1.0f / PLAYER_SNOW_FIRE_RATE - 1.0f))
#define PLAYER_SNOW_HAND_TOP     15.0f  /* top of the ball above the feet */

/*
 * ---- Candy canes ----------------------------------------------------------
 * Canes stand planted in the snow here and there (see candycane.h). Standing
 * in front of one with Shift runs the snow cycle above on the cane instead:
 * he grabs it from the ground and throws it, and it shatters on whatever it
 * hits. Ducking in front of one picks it up as a sword: his punch reaches
 * further, and the cane breaks on the fifth thing it smashes. He can hold only
 * one at a time.
 */
#define MAX_CANES                160
#define CANE_HEIGHT               24.0f /* standing, above the snow */
#define CANE_GRAB_WIDTH           10.0f /* how wide it is to stand "in front" of */
#define CANE_MAX_TILT_DEGREES     15.0f /* planted canes lean up to this far either way */
#define CANE_TILT_STEP_DEGREES     3    /* ...in steps of this (one sprite each) */
#define CANE_GAP_MIN_COLS         28    /* tiles between canes... */
#define CANE_GAP_MAX_COLS         64    /* ...a few seconds' walk apart */
#define CANE_EDGE_MARGIN_COLS     10    /* none this close to the spawn or goal */
#define PLAYER_SWORD_HITS          5    /* what a sword smashes before it breaks */
#define PLAYER_SWORD_REACH        16.0f /* fist reach with a sword (8 without) */
#define CANE_THROWN_SIZE          12.0f /* hitbox of a flying cane (a cane is long) */
#define CANE_PIECE_COLS            2    /* a broken cane splits into this grid */
#define CANE_PIECE_ROWS            6    /* ...of DEBRIS_GRID-sized pieces */

/*
 * ---- Evil penguins ---------------------------------------------------------
 * They waddle about near where they stand and, once Bernie is in sight, come
 * after him, slower than he can run. Anything that strikes one (a punch, a
 * sword, a somersault landing, a snowball, a thrown cane) throws it out of the
 * screen: it does not die, it lands out of sight, shakes its head and walks
 * back. Hit again while it is still dazed it is sent flying for good. Touching
 * a walking one shoves Bernie away.
 */
#define MAX_PENGUINS               128   /* (doubled with the enemy count, 2026-12-09) */
#define PENGUIN_SIZES                7    /* random heights, shortest to tallest... */
#define PENGUIN_MIN_SCALE            0.70f /* ...as a share of Bernie's height: some */
#define PENGUIN_MAX_SCALE            1.30f /* are shorter than him, some taller */
#define PENGUIN_WIDTH_RATIO          0.64f /* box width / box height */
#define PENGUIN_PATROL_SPEED        26.0f
#define PENGUIN_CHASE_SPEED         68.0f /* he runs at PLAYER_MAX_SPEED (100) */
#define PENGUIN_ACCEL              420.0f
#define PENGUIN_SIGHT_PX           160.0f /* sees him this far to either side... */
#define PENGUIN_SIGHT_HEIGHT        64.0f /* ...and this far above or below */
#define PENGUIN_STAND_OFF            8.0f /* a chaser this close to him stops and glares */
#define PENGUIN_PATROL_RADIUS       56.0f /* how far it wanders from where it stood */
#define PENGUIN_ACTIVE_PX          640.0f /* farther from Bernie than this it waits */
#define PENGUIN_THROW_SPEED_Y      340.0f /* launch speed upward when struck */
#define PENGUIN_THROW_GRAVITY      560.0f /* floatier than Bernie's: a long flight */
#define PENGUIN_THROW_MARGIN        64.0f /* flies this far past the edge of the screen */
#define PENGUIN_LAND_SEARCH_PX     480.0f /* ...and if that would be a pit (the cave's lava), it lands on the first ground within this much farther on */
#define PENGUIN_MIN_RANGE          160.0f /* ...but at least this far */
#define PENGUIN_DEFAULT_RANGE      300.0f /* how far it flies when no screen is set */
#define PENGUIN_MAX_FLIGHT           3.0f /* seconds, then it is put back down */
/* A struck creature that is not a penguin leaves the screen the way a banished penguin does (npc/fling.h): the same arc, so none of them vanishes in the middle of it. */
#define FLING_SPEED_Y              PENGUIN_THROW_SPEED_Y
#define FLING_GRAVITY              PENGUIN_THROW_GRAVITY
#define FLING_MARGIN_PX            PENGUIN_THROW_MARGIN
#define FLING_MIN_RANGE_PX         PENGUIN_MIN_RANGE
#define FLING_DEFAULT_RANGE_PX     PENGUIN_DEFAULT_RANGE
#define FLING_MAX_TIME             PENGUIN_MAX_FLIGHT
#define FLING_TUMBLE_RATE          13.0f  /* quarter turns a second a flung creature tumbles end over end at: a thrown penguin's (render/draw_penguins.c), so every enemy that is struck away spins the same way */
#define PENGUIN_DAZE_TIME            1.8f /* shaking its head after landing: time to run up and finish it */
/* The crowd thickens as the stage goes on (npc/enemy_ramp.h): at the end of the stretch enemies are placed this much closer, i.e. this
 * share more of them to the tile (0.5 = 50% more), growing linearly from none at the start (2026-12-09; not the snowmen). */
#define ENEMY_END_GAIN              0.5f
#define PENGUIN_GAP_MIN_COLS        15    /* tiles between penguins and worms... (halved 2026-12-09: twice as many enemies; was 30..70) */
#define PENGUIN_GAP_MAX_COLS        35
#define PENGUIN_START_MARGIN_COLS   26    /* none this close to the spawn... */
#define LAKE_PENGUIN_GAP_PERCENT   200    /* the lake has the forest's penguins, half as many: their gaps are this share of the forest's */
#define PENGUIN_END_MARGIN_COLS     10    /* ...or the goal */
#define PENGUIN_BODY_INSET           2.0f /* touching Bernie needs this much overlap */
#define PLAYER_BUMP_SPEED        150.0f /* shoved sideways by a penguin */
#define PLAYER_BUMP_HOP          150.0f /* ...and up */
#define PLAYER_STAGGER_TIME        0.30f /* no steering while he reels */
#define PLAYER_INVULNERABLE_TIME   1.20f /* no second shove for this long */

/* ---- Falling into a pit ------------------------------------------------- */
#define RESPAWN_COUNTDOWN_SECONDS  5    /* the wait, counted down mid-screen */
#define RESPAWN_INVULNERABLE_TIME  2.5f /* flashing, as after a shove, once he drops in */
#define RESPAWN_SEARCH_PX        320.0f /* how far from where he last stood to look for ground */
#define RESPAWN_EDGE_MARGIN_PX    10.0f /* ground wanted past each side of him: not on an edge */

/*
 * ---- Gold coins ---------------------------------------------------------
 * A broken present throws out 0 to COIN_MAX_PER_PRESENT of them in a fan,
 * like its debris. They bounce a couple of times, lie there, then blink and go.
 */
#define MAX_COINS                  96
#define COIN_SIZE                  11.0f /* the box: half of Bernie's height */
#define COIN_MAX_PER_PRESENT        5
#define COIN_VALUE                  1    /* dollars each */
#define COIN_POP_SPEED_MIN        270.0f /* thrown up this fast... */
#define COIN_POP_SPEED_MAX        345.0f
#define COIN_FAN_DEGREES           68.0f /* ...fanned out this far either side of straight up */
#define COIN_SIDE_SPEED           105.0f /* sideways px/s at the edge of the fan */
#define COIN_UNSTICK_MAX_PX        64.0f /* a coin found inside solid ground is pushed down out of it, at most this far (the user, 2026-12-18: coins "entered" the gallery's ceiling); past that it is gone */
#define COIN_BOUNCE                 0.55f /* of the speed it lands with, thrown back up */
#define COIN_REST_SPEED            46.0f /* landing slower than this, it stays down */
#define COIN_SKID                   0.80f /* sideways speed kept at each bounce */
#define COIN_ROLL_DAMP              0.90f /* sideways speed kept each tick lying down */
#define COIN_STAY_TIME             10.0f /* seconds it lies there before blinking... */
#define COIN_BLINK_TIME             2.5f /* ...and blinks, faster and faster, until it is gone */
#define COIN_PICKUP_DELAY           0.35f /* seconds before it can be taken (to see it leave) */
#define COIN_SPIN_AIR               2.8f /* turns/s of its spin about the upright axis in the air... */
#define COIN_SPIN_REST              1.1f /* ...and lying down */

/* ---- Breaking blocks ---------------------------------------------------- */
#define PLAYER_HEAD_BUMP_REACH    1.0f  /* px above the head that count as a hit */
#define PLAYER_UPPERCUT_REACH    32.0f  /* a present this close above raises the arm */
#define PLAYER_UPPERCUT_HOLD      0.20f /* arm stays raised after breaking one (s) */
#define MAX_DEBRIS              128
#define DEBRIS_GRID               4     /* a block shatters into GRID^2 pieces */
#define DEBRIS_SPREAD            14.0f  /* sideways px/s per px from block centre */
#define DEBRIS_POP_SPEED        230.0f  /* initial upward speed */
#define DEBRIS_POP_SLOPE          8.0f  /* extra lift per px above block centre */
#define DEBRIS_JITTER_X          25.0f  /* random +/- sideways px/s */
#define DEBRIS_JITTER_Y          30.0f  /* random +/- vertical px/s */
#define DEBRIS_SPIN_MIN           4.0f  /* tumble speed, quarter turns/s */
#define DEBRIS_SPIN_MAX          12.0f
#define DEBRIS_LIFETIME           1.6f  /* long enough to fall off the screen */

/*
 * ---- Ladders and upper levels -----------------------------------------------
 * Over the flat stretches of the path hang terraces made of stone bricks and
 * presents (the same blocks as the floating ones). The first level is a row of
 * them about 5 tiles over the ground, out of reach of a jump, with a wooden
 * ladder beside one end. Sometimes a second level of stones stands further
 * along, a little higher, and Bernie jumps up to it from the end of the first.
 * Up (or W) on a ladder grabs it; he climbs with Up and Down, steps off at the
 * top toward the platform, and jumps off with Space or Z. While he hangs there
 * he cannot punch or throw.
 */
#define PLAYER_CLIMB_SPEED        58.0f /* px/s up a ladder */
#define PLAYER_CLIMB_DOWN_SPEED   80.0f /* ...and down */
#define PLAYER_CLIMB_SNAP         140.0f/* px/s he is drawn onto the ladder's middle */
#define PLAYER_CLIMB_STEP_PX       6.0f /* climbed per frame of the climbing cycle */
#define PLAYER_CLIMB_MOUNT_REACH   4.0f /* near the top by this much, a sideways press steps off */
#define PLAYER_CLIMB_MOUNT_HOP    70.0f /* the little hop that carries him onto the platform */
#define PLAYER_CLIMB_MOUNT_SPEED  80.0f
#define PLAYER_CLIMB_JUMP_SCALE    0.8f /* a jump off a ladder, as a share of a full one */
#define TERRACE_ROWS_ABOVE         5    /* a platform's top is this many tiles over the ground */
#define TERRACE_MIN_COLS           4
#define TERRACE_MAX_COLS          10
#define TERRACE_PRESENT_PERCENT   22    /* share of a platform's stones that are presents */
#define TERRACE_MARGIN_COLS        2    /* clear of the ends of its flat stretch */
#define TERRACE_EDGE_COLS          8    /* none this close to the start or the goal */
#define TERRACE_SECOND_PERCENT    55    /* a second level, where there is room for it */
#define TERRACE_STEP_ROWS          2    /* ...this many tiles higher: a jump up (see levelgen.h) */
#define TERRACE_STEP_GAP_MIN       1    /* ...with this much air between the two levels */
#define TERRACE_STEP_GAP_MAX       2
#define TERRACE_UPPER_MIN_COLS     3
#define TERRACE_UPPER_MAX_COLS     6
#define TERRACE_UPPER_PRESENT_PERCENT 35

/*
 * ---- Snowmen ------------------------------------------------------------------
 * One stands on top of every terrace platform: two snowballs, the bottom one
 * the biggest, a top hat, two stones for eyes, a carrot nose, twig arms and a
 * scarf of one random solid colour that blows in the wind like Bernie's. Their
 * height (hat included) is SNOWMAN_SCALE times the biggest penguin's.
 */
#define SNOWMAN_LOOKS              3    /* twig arm shapes */
#define SNOWMAN_SCARF_COLOURS      8
#define SNOWMAN_SCALE              1.35f /* times the biggest penguin's height */
#define SNOWMAN_BODY_SHARE         0.50f /* the bottom ball's diameter, of the height... */
#define SNOWMAN_HEAD_SHARE         0.36f /* ...and the head's */
#define SNOWMAN_SCARF_NODES        7    /* links in its scarf */
#define SNOWMAN_WIND_MEAN          0.050f /* px/tick^2 blowing toward +x, on average... */
#define SNOWMAN_WIND_GUST          0.075f /* ...rising and falling by this much */
#define SNOWMAN_FLUTTER            0.030f /* ripple at a still moment: wind is never still */

/* The same wind, much gentler, stirs Bernie's scarf and the cowlick on his crown. */
#define BERNIE_WIND_SHARE          0.40f  /* of the snowmen's wind */
#define BERNIE_BREEZE_RIPPLE       0.016f /* his scarf's ripple at a still moment */

/*
 * Each snowman has a wake distance of its own, picked at random when it is made
 * between SNOWMAN_WAKE_MIN_SHARE of SNOWMAN_WAKE_RANGE and all of it, in shares
 * of the screen's width (sideways). When it is made it also draws, with a
 * SNOWMAN_ACTIVATE_PERCENT chance (a level parameter), whether it is one that
 * wakes at all; the rest sleep for good. Neither ever changes for that snowman.
 * A waker wakes when Bernie comes within its distance. A sleeper, one that never
 * would, has a SNOWMAN_LATE_PERCENT chance (also drawn when it is made and fixed
 * for good) of being a late riser, and a late riser is one of two kinds, never
 * both (SNOWMAN_CONTACT_PERCENT of them are the second): it wakes anyway,
 * SNOWMAN_LATE_DELAY seconds after Bernie has crossed its x position (that count
 * never starts before he does), or it wakes the moment he touches it and has no
 * timer at all. Once awake it never goes back to sleep. Awake,
 * it scoops snow off its platform, packs a ball, winds up and throws it at him,
 * over and over; the times are the seconds each part of that takes.
 */
#define SNOWMAN_WAKE_RANGE         0.50f   /* the farthest any can wake: share of the screen width... */
#define SNOWMAN_WAKE_MIN_SHARE     0.10f   /* ...each picks its own, from this share of that up to all of it */
/* The chances (percent; level parameters take these as their defaults). */
#define SNOWMAN_ACTIVATE_PERCENT   50      /* Bernie coming within its range wakes it */
#define SNOWMAN_LATE_PERCENT       50      /* of the others: it wakes anyway, later (below) */
#define SNOWMAN_LATE_DELAY         10.0f   /* seconds after Bernie crosses its x position */
#define SNOWMAN_CONTACT_PERCENT    50      /* of the late risers: wake on touch, not on a timer */
#define SNOWMAN_MIRRORED_PERCENT   50      /* it starts out looking left */
#define SNOWMAN_WAKE_TIME          0.70f
#define SNOWMAN_GLARE_MIN          0.20f   /* a snarl between throws, at random... */
#define SNOWMAN_GLARE_MAX          0.55f   /* ...for this long */
#define SNOWMAN_SCOOP_TIME         0.95f
#define SNOWMAN_WINDUP_TIME        0.45f
#define SNOWMAN_THROW_TIME         0.26f
#define SNOWMAN_RELEASE_AT         0.40f   /* the ball leaves at this share of the throw */
#define SNOWMAN_RECOVER_TIME       0.55f
#define SNOWMAN_SQUASH_LEVELS      4       /* bottom ball shapes: 0 round .. 3 crouched */
#define SNOWMAN_ARM_LENGTH         8.0f    /* each of an arm's two twigs, px */
#define SNOWMAN_BALL_SIZES         4       /* balls it packs, small to full */

/* Its snowballs: heavier and slower than Bernie's, thrown in an arc at him. */
#define SNOWMAN_BALL_SIZE          8.0f    /* hitbox */
#define SNOWMAN_BALL_SPEED       150.0f    /* flight time = distance / this... */
#define SNOWMAN_BALL_TIME_MIN      0.45f   /* ...kept between these, in seconds */
#define SNOWMAN_BALL_TIME_MAX      1.25f
#define SNOWMAN_BALL_GRAVITY     300.0f
#define SNOWMAN_BALL_MAX_FALL    420.0f
#define SNOWMAN_BALL_LEAD          0.60f   /* how much of his running it aims ahead for */

/* ---- Camera ------------------------------------------------------------- */
/*
 * Bernie moves freely inside a dead zone, measured from the left edge of the
 * view as a fraction of its width; the camera only moves when he leaves it.
 * The zone sits left of centre so more of the way ahead is visible.
 */
#define CAMERA_ZONE_LEFT          0.30f
#define CAMERA_ZONE_RIGHT         0.45f

/* ---- Levels ------------------------------------------------------------- */
/*
 * Every generated level is exactly this long, whatever the difficulty. At the
 * typical pace of a player who is jumping, ducking and stopping to punch
 * presents (well under the top speed) this is two to three and a half minutes (it was five to seven at 1700).
 */
#define LEVEL_LENGTH_COLS       850   /* half of the 1700 it was (the user, 2026-12-10: "every other stage, including new stages moving forward, 50% shorter. it takes a long while to finish each level"); the house is rooms and Aurora Ridge has its own SKY_LENGTH_COLS, so neither is touched */

/* ---- Animation ---------------------------------------------------------- */
#define PLAYER_WALK_STRIDE_PX     6.0f  /* distance walked per animation step */
#define PLAYER_WALK_MIN_SPEED     1.0f  /* slower than this he is standing still */
#define PLAYER_SOMERSAULT_PERIOD  0.30f /* seconds for one full turn */

/* ---- Snowball projectile ------------------------------------------------ */
#define MAX_PROJECTILES          8
#define SNOWBALL_SIZE            6.0f
#define SNOWBALL_SPEED         170.0f
/*
 * A snowball leaves the hand at 10 degrees above the horizontal, flying at
 * SNOWBALL_SPEED sideways, and simply goes: it rises a few pixels, then sinks
 * under a gravity of its own to the ground, which it reaches after
 * SNOWBALL_FLIGHT_TIME seconds (about ten tiles) and bursts on. It never
 * bounces. The gravity is derived from those choices: over the flight time the
 * ball must climb by its launch speed and fall the height of its bottom above
 * the feet, so  g = 2 (h + vy t) / t^2.
 */
#define SNOWBALL_LAUNCH_SLOPE    0.17633f   /* tan(10 degrees): vy / vx */
#define SNOWBALL_FLIGHT_TIME     0.95f
#define SNOWBALL_GRAVITY       (2.0f * ((PLAYER_SNOW_HAND_TOP - SNOWBALL_SIZE) + \
                                SNOWBALL_SPEED * SNOWBALL_LAUNCH_SLOPE *    \
                                SNOWBALL_FLIGHT_TIME) /                     \
                                (SNOWBALL_FLIGHT_TIME * SNOWBALL_FLIGHT_TIME))
#define SNOWBALL_MAX_FALL      300.0f
#define SNOWBALL_LIFETIME        3.0f
#define SNOWBALL_BURST_TIME      0.15f

/*
 * ---- The golden boomerang ---------------------------------------------------
 * One lies stuck in the snow somewhere between a tenth and 30% of the way through every level (see
 * boomerang.h). Ducking in front of it takes it; Shift then throws it, over and
 * over, for as long as he keeps it. It flies out as far as a thrown candy cane
 * does (the snowball's range), turns up at the far end and sweeps back in a
 * wide ellipse, a little higher than it went, into his hand wherever he has
 * got to. It spins all the way, knocks penguins out of the screen, breaks the
 * presents it crosses and bursts the snowballs it meets; he walks, jumps and
 * punches meanwhile.
 */
#define BOOMERANG_RANGE        (SNOWBALL_SPEED * SNOWBALL_FLIGHT_TIME)  /* out to the far end */
#define BOOMERANG_FLIGHT_TIME     1.8f  /* seconds, out and back */
#define BOOMERANG_LIFT           44.0f  /* how high the return leg rides over the throw */
#define BOOMERANG_LIFT_SKEW       1.6f  /* >1 puts the rise late: flat going out, high coming back */
#define BOOMERANG_HOMING_POWER    3.0f  /* how late it starts to follow him: u^3 */
#define BOOMERANG_SIZE           14.0f  /* hitbox, square */
#define BOOMERANG_SPIN_DEGREES  1350.0f /* per second: 22.5 per tick, one sprite step */
#define BOOMERANG_CATCH_FROM      0.70f /* share of the flight after which it may be caught early */
#define BOOMERANG_CATCH_REACH     9.0f  /* ...when it comes this close to his hand */
#define BOOMERANG_BOUNCE_SMOOTH   0.12f /* seconds it takes to ease onto the way back after a wall */
#define BOOMERANG_STRIKE_PAD      2.0f  /* presents this close to its edge are broken */
#define BOOMERANG_GRAB_WIDTH     12.0f  /* how wide it is to stand "in front" of one stuck in the snow */
#define BOOMERANG_HEIGHT         22.0f  /* ...and how tall it stands */
#define BOOMERANG_MAX_TILT_DEGREES 10.0f /* it leans a little, to either side */
#define BOOMERANG_FIRST_SHARE     0.10f /* it lies between this share of the level's length... */
#define BOOMERANG_LAST_SHARE      0.30f /* ...and this one */
#define BOOMERANG_BESIDE_COLS     2     /* it is stuck this many tiles from its snowman (1 if there is no room) */

/* Bernie's throw: bracing, a long wind-up, the snap, a follow-through. */
#define PLAYER_BOOM_COIL_END      0.09f /* crouching into the throw, arm going back */
#define PLAYER_BOOM_RELEASE       0.20f /* the arm snaps through: it leaves his hand */
#define PLAYER_BOOM_PLANTED_END   0.30f /* feet planted until here; then he may move */
#define PLAYER_BOOM_SNAP_END      0.30f /* the sweep of the arm... */
#define PLAYER_BOOM_DURATION      0.52f /* ...then the follow-through, to here */
#define PLAYER_BOOM_CATCH_TIME    0.16f /* the hand held out as it slaps home */
#define PLAYER_BOOM_RELEASE_X     12.0f /* where it leaves his hand: ahead of his middle... */
#define PLAYER_BOOM_RELEASE_Y     18.0f /* ...and this far above his feet */
#define PLAYER_BOOM_HAND_X         7.0f /* where it comes home to */
#define PLAYER_BOOM_HAND_Y        12.0f
#define PLAYER_BOOM_HAND_DUCK_Y    8.0f

/*
 * ---- Finishing a stage -----------------------------------------------------
 * In a stage chosen from the map, touching the goal pole does not start another
 * level: he stops, hops for joy now and then, the fanfare plays, and after a
 * moment the screen fades back to the map (see game_stage_clear.h).
 */
#define STAGE_CLEAR_SECONDS         2.6f    /* from the pole to the cut back to the map */
#define STAGE_CLEAR_FADE_SECONDS    0.7f    /* ...the last of it fading to black */
#define STAGE_CLEAR_CHEER_DELAY     0.30f   /* he stops running first, then hops */
#define STAGE_CLEAR_CHEER_PERIOD    0.62f   /* a hop every so often... */
#define STAGE_CLEAR_CHEER_HOLD      0.20f   /* ...the jump key held this long (a short hop) */

/*
 * ---- The world map ------------------------------------------------------------
 * Bernie walks the paths between the nodes of a world (worlds.h, ui/worldmap.h).
 */
#define MAP_WALK_SPEED              84.0f   /* px/s along a path (a brisk walk, not his run) */
#define MAP_LEAVE_SECONDS           0.70f   /* from choosing a stage (or Esc) to the cut... */
#define MAP_FADE_SECONDS            0.38f   /* ...the last of it fading to black */
#define MAP_REVEAL_SECONDS          0.80f   /* a newly opened path draws itself in this long */
#define MAP_ARRIVE_PAUSE_SECONDS    0.55f   /* back from a stage: the pause before it opens up */

/*
 * ---- Pine trees -----------------------------------------------------------
 * Snowy pines stand here and there on the same ground Bernie walks on (see
 * tree.h). They are scenery, with no collision: he walks in front of some and
 * behind others, picked at random for each tree.
 */
#define MAX_TREES                400
#define MAX_SNOWMEN              256   /* one stands on every terrace platform */
#define TREE_SIZES                 8    /* random heights, shortest to tallest... */
#define TREE_MIN_HEIGHT           36.0f /* ...from about 1.6 times Bernie... */
#define TREE_MAX_HEIGHT           72.0f /* ...to over three times him */
#define TREE_WIDTH_RATIO          0.58f /* width over height, before the boughs droop */
#define TREE_LOOKS                 3    /* snow and bough patterns, per size */
#define TREE_GAP_MIN_COLS         10    /* tiles between trees: a random... */
#define TREE_GAP_MAX_COLS         36    /* ...stretch, scaled by the level's own density */
#define TREE_DENSITY_MIN           0.55f/* a level's trees are this much sparser... */
#define TREE_DENSITY_MAX           1.6f /* ...or denser than average */
#define TREE_CLUSTER_PERCENT      28    /* chance that the next tree is close by */
#define TREE_CLUSTER_MIN_COLS      3
#define TREE_CLUSTER_MAX_COLS      6
#define TREE_FRONT_PERCENT        45    /* chance a tree is in front of Bernie */
#define TREE_EDGE_START_COLS       6    /* none this close to the spawn... */
#define TREE_EDGE_END_COLS         6    /* ...or the goal */

/*
 * ---- Bats and burrowing worms (npc/bat.h, npc/burrower.h) ---------------------------------------------------------
 * A bat hangs from the roof of the cave, folded up, until it wakes by the snowman's rules (npc/wake.h: its own
 * distance, picked when it is made, between BAT_WAKE_MIN_SHARE of BAT_WAKE_RANGE and all of it; the same chances
 * as a snowman's). Awake it drops, flutters in a loop, dives at him along a curve, climbs back up and circles, and
 * dives again, for good. A blow (fist, boomerang, fireball) sends it out of the screen for good.
 */
#define MAX_BATS                  128    /* (96 after the doubling of 2026-12-09, more for the thickening end of a stage) */
#define BAT_WAKE_RANGE            SNOWMAN_WAKE_RANGE
#define BAT_WAKE_MIN_SHARE        SNOWMAN_WAKE_MIN_SHARE
#define BAT_ACTIVATE_PERCENT      SNOWMAN_ACTIVATE_PERCENT
#define BAT_LATE_PERCENT          SNOWMAN_LATE_PERCENT
#define BAT_CONTACT_PERCENT       SNOWMAN_CONTACT_PERCENT
#define BAT_LATE_DELAY            5.0f    /* seconds: a late riser wakes this long after he crosses it (the snowmen's is 10) */
#define BAT_GAP_MIN_COLS          18      /* tiles between bats hanging in the roof... (halved 2026-12-09; was 36..70) */
#define BAT_GAP_MAX_COLS          35
#define BAT_START_MARGIN_COLS     20      /* none this close to the spawn... */
#define BAT_END_MARGIN_COLS       8       /* ...or the goal */
#define BAT_WIDTH                 14.0f   /* hit box */
#define BAT_HEIGHT                 9.0f
#define BAT_WAKE_TIME              1.00f  /* ears flick and the eyes ignite, it pushes out of the roof, unfurls and drops */
#define BAT_ROOST_INSET_PX         5.0f   /* asleep, its middle is this far up inside the roof: only its ears show below it */
#define BAT_WAKE_EMERGE_SHARE      0.35f  /* share of the wake spent shivering in the roof before it pushes out */
#define BAT_DROP_PX               30.0f   /* how far it falls off the roof before it catches itself */
#define BAT_FLUTTER_TIME           1.30f  /* a loop in the air, to size him up */
#define BAT_FLUTTER_RADIUS        13.0f
#define BAT_DIVE_TIME              1.00f  /* the curved swoop at where he stood */
#define BAT_DIVE_OVERSHOOT_PX     56.0f   /* how far past him it sweeps before it pulls up */
#define BAT_CLIMB_TIME             0.95f  /* flapping hard back up */
#define BAT_CIRCLE_HEIGHT_PX      44.0f   /* below the roof: where it circles */
#define BAT_CIRCLE_TIME            1.50f
#define BAT_CIRCLE_RADIUS         17.0f
#define BAT_EAR_FLICK_EVERY        3.7f   /* seconds between an asleep bat's ear flicks... */
#define BAT_EAR_FLICK_TIME         0.18f  /* ...and how long one lasts */
#define BAT_FLAP_HZ                9.0f   /* wing beats a second, awake */
#define BAT_STRUCK_SPEED_X       250.0f   /* knocked out of the screen: sideways... */
#define BAT_STRUCK_SPEED_Y      -200.0f   /* ...and up */
#define BAT_STRUCK_MARGIN_PX      30.0f   /* gone once this far outside the screen */

/*
 * Burrowers: spots on the cave floor where a worm lies in the ground. When he walks into a spot's reach (and it is
 * armed) it rolls BURROWER_AMBUSH_PERCENT: on a hit the soil trembles for a moment, a worm bursts partway out and
 * snaps at him, then goes back in; on a miss it stays hidden until he has left and come back.
 */
#define MAX_BURROWERS             160    /* (96 after the doubling of 2026-12-09, more for the thickening end of a stage) */
#define BURROWER_AMBUSH_PERCENT   10
#define BURROWER_REACH_PX         26.0f   /* he sets it off this near its spot, sideways */
#define BURROWER_GAP_MIN_COLS     8       /* (halved 2026-12-09; was 16..34) */
#define BURROWER_GAP_MAX_COLS     17
#define BURROWER_START_MARGIN_COLS 12
#define BURROWER_END_MARGIN_COLS   8
#define BURROWER_TREMBLE_TIME      0.55f
#define BURROWER_RISE_TIME         0.22f
#define BURROWER_GRAB_TIME         0.45f
#define BURROWER_RETREAT_TIME      0.40f
#define BURROWER_WALKER_CLEAR_PX  80.0f   /* no burrow spot this near the middle of a walker's patrol (it walks 56 px either way): two worms never share a place */
#define BURROWER_RISE_PX          15.0f   /* how much of the worm comes out: only the upper body */
#define BURROWER_WIDTH            12.0f   /* hit box, sideways */
#define WORM_GREEN_PERCENT        65      /* % of the cave's worms (walking and in the floor) that are the usual green; the rest are orange, purple, blue, pink or yellow, evenly */

/*
 * ---- The Fire Lantern (items/fire_lantern.h, items/fireball.h, player/player_lantern.h) -------------------------
 * One lies in every cave level, between LANTERN_FIRST_SHARE and LANTERN_LAST_SHARE of the way through; ducking in front of
 * it takes it (it fills his one hand). Shift, a fresh press, then casts a fireball from his fist: a quick forward cast
 * like a punch (the same pose and timing, but nothing is struck by the fist). The fireball is about the size of a
 * snowball, flies dead level and fast, passes through presents (it burns them open) and through every enemy it meets
 * (it knocks each out), and goes on until it leaves the screen or meets something that cannot be broken. There is
 * only ever one at a time: no second cast while the first still exists.
 */
#define LANTERN_FIRST_SHARE          0.10f
#define LANTERN_LAST_SHARE           0.30f
#define LANTERN_GRAB_WIDTH          14.0f  /* how close in front of it he must be, as for the boomerang */
#define LANTERN_HEIGHT              14.0f
#define FIREBALL_SIZE             6.0f  /* hitbox, square: a snowball's */
#define FIREBALL_SPEED          240.0f  /* px/s, level, no gravity */
/* The Peppermint Pop Cannon (items/fire_lantern.h `cannon`, items/fireball.h kinds): a tap fires a spinning disc that ricochets off the first wall it meets and chains
 * through every creature on its way; holding for CANNON_CHARGE_TIME and letting go fires a big swirl that also shatters candy blocks. No ammo: it is never used up. */
#define CANNON_CHARGE_TIME        1.0f  /* seconds held to charge the swirl */
#define CANNON_SWIRL_SIZE        12.0f  /* the swirl's hitbox, square (the disc is a fireball's size) */
#define CANNON_DISC_BOUNCES       1     /* walls the disc bounces off before it is spent */
#define FIREBALL_EXIT_MARGIN_PX   6.0f  /* it is gone once it is this far outside the screen */
#define FIREBALL_BURST_TIME       0.22f /* the flare where it meets a wall (it still counts as there) */
#define LAVA_EMBER_PERCENT_PER_TICK 12  /* chance each tick (of 100) an ember lifts off a lake on screen */
#define LAVA_BUBBLE_PERCENT_PER_TICK 1  /* chance each tick (of 100) that a bubble bursts, if a lake is on screen */
#define PLAYER_LANTERN_RELEASE       0.08f /* seconds into the cast when it leaves his fist: when a punch is live */

/*
 * ---- The cave (world/level_cave.h, world/game_lava.h) ---------------------------
 * A cave level has a roof of rock CAVE_ROOF_ROWS tiles thick over its whole length, and its pits are
 * not dark but full of lava: a lake whose surface lies LAVA_SURFACE_Y down the screen (the floor's top is
 * at 192, the bottom of the screen at 224), 8 px under the floor's edge so the lava is seen beside the
 * ground, not at the bottom of a shaft. Bernie sinks into it: once his head is under the surface it is over.
 */
#define CAVE_ROOF_ROWS            2
/*
 * The lava spits (world/lava_spit.h): blobs of fire thrown up from the lakes that are on screen, up and then down
 * again; touching one shoves him like any enemy. The chance is per tick for the whole screen; each blob leaves the
 * surface at LAVA_SPIT_SPEED_MIN..MAX px/s (an apex of ~40 to ~100 px: Bernie's jump is 50) with a little sideways drift.
 */
#define MAX_LAVA_SPITS            8
#define LAVA_SPIT_PERCENT_PER_TICK 3    /* chance each tick (of 100) that a lake on screen throws one, once the wait below is over */
#define LAVA_SPIT_MIN_GAP         1.0f  /* seconds: never two throws closer than this, anywhere on screen, so there is always a window to cross */
#define LAVA_SPIT_SPEED_MIN     230.0f
#define LAVA_SPIT_SPEED_MAX     360.0f
#define LAVA_SPIT_DRIFT          24.0f  /* sideways, px/s either way */
#define LAVA_SPIT_GRAVITY       650.0f
#define LAVA_SPIT_TRAIL_PERCENT   45    /* chance each tick (of 100) that a flying spit sheds an ember */
#define LAVA_SPIT_SIZE            7.0f  /* hitbox, square */
#define LAVA_SPIT_SEED     0x5b17a9c3u  /* its own random stream: rng_hash(level seed ^ this) */
#define LAVA_STONE_COLS           2     /* a stone over a wide lava field is this many columns wide (a double, not a single) */
#define LAVA_GAP_FLOOR_COLS       2     /* and no gap between two stones (or before one) is ever narrower than this: a double too */
#define LAVA_STONE_RISE_ROWS      1     /* the stones and presents over a wide lava field stand this many rows above the floor, clear of the lava */
#define ITEM_PIT_REACH_COLS      40     /* the candy cane he loses in a pit is put back on the nearest bank within this many columns of it */
#define LAVA_SURFACE_Y          200.0f
#define LAVA_SINK_MARGIN_PX       2.0f  /* his head this far under the surface: he is gone (the waves ride a pixel or two) */

/*
 * ---- Glimmer Lake (2026-12-10: stage 3, by day, on a frozen lake) -----------------------------------------------------
 * 80% of the ground is ice he slides on: he gets going slowly, and keeps sliding after he lets go. Floating stones and presents,
 * the snowy banks (the other 20%) and the blocks of crystal rock are not slippery. Where the ice is thin it breaks 5 s after
 * anything first steps on it, cracking a little more every moment, and the water shows through the hole.
 */
#define ICE_GROUND_ACCEL         45.0f  /* px/s^2 getting going on ice (650 on firm ground; 70 at first): about 2 s to full speed ("make the ground even more slippery", 2026-12-10) */
#define ICE_GROUND_FRICTION      14.0f  /* px/s^2 slowing down on ice (750): a long slide from a full run (it was 26, and ~100 px before that) */
#define ICE_TURN_DECEL           45.0f  /* px/s^2 turning round on ice (1100; 70 before): the foot slips a very long way before it bites */
#define LAKE_FLOATER_MAX_PERCENT  35    /* floating stones and presents cover this share of the lake's columns at the most, never more (a frozen lake is flat: the stones are the exception) */
#define LAKE_FLOATER_TARGET_PERCENT 30  /* ...and the generator aims for this */
#define LAKE_FLOATER_MARGIN_COLS  14    /* none this close to the spawn or the plane at the finish */
#define LAKE_FLOATER_GAP_MIN_COLS 10    /* open ice between two clusters of them... */
#define LAKE_FLOATER_GAP_MAX_COLS 30
#define LAKE_THIN_PATCH_COLS      4     /* a field of cracking ice is patches this wide (the widest hole he can jump: a patch breaks on its own, 5 s after the first step)... */
#define LAKE_THIN_RIB_COLS        2     /* ...with this many columns of firm-looking ice between them, which never break, so a broken field is always crossable */
#define LAKE_THIN_PATCHES_MIN     3     /* patches in a field */
#define LAKE_THIN_PATCHES_MAX     6
#define LAKE_THIN_SHARE_PERCENT   50    /* about this much of the lake's ground is cracking ice (the user, 2026-12-10: "50% of the ground must crack") */
#define THIN_ICE_BREAK_SECONDS    5.0f  /* from the first step on a thin patch to the hole */
#define THIN_ICE_CRACK_STAGES     6     /* how many cracks it shows on the way (0 = whole ... this many = about to go) */
#define THIN_ICE_WEIGHT_MIN       6     /* a patch's weight among the hazards of the lake (LevelParams.thin_ice_weight at difficulty 0 and 1) */
#define THIN_ICE_WEIGHT_MAX       10
#define WATER_SURFACE_Y         200.0f  /* the lake's water: a falling Bernie goes under it here */
#define WATER_SINK_MARGIN_PX      2.0f
#define WATER_BUBBLE_PERCENT_PER_TICK 6  /* chance each tick that a bubble rises from a hole on screen */
/*
 * The seagulls (npc/gull.h): evil gulls that cruise the sky of the lake and, when he comes near, stoop on him and peck. Awake always.
 * They are placed by gaps like the bats (and thicken along the stage by the same ramp); a struck one is gone for good.
 */
#define MAX_GULLS                 128
#define GULL_GAP_MIN_COLS         16      /* tiles between the stations of two gulls... */
#define GULL_GAP_MAX_COLS         32
#define GULL_START_MARGIN_COLS    14      /* none this close to the spawn... */
#define GULL_END_MARGIN_COLS       6      /* ...or the goal */
#define GULL_WIDTH                18.0f   /* hit box */
#define GULL_HEIGHT               10.0f
#define GULL_CRUISE_Y_MIN         34.0f   /* the height it cruises at (its middle), by gull, from the top of the screen... */
#define GULL_CRUISE_Y_MAX         84.0f
#define GULL_PATROL_RADIUS_X      64.0f   /* it drifts this far either side of its station... */
#define GULL_PATROL_RADIUS_Y       7.0f   /* ...and bobs this much */
#define GULL_PATROL_SECONDS        7.5f   /* a lap of its patrol */
#define GULL_NOTICE_RANGE        150.0f   /* it takes an interest when he comes this close (along the ground) */
#define GULL_REST_TIME             1.6f   /* after a peck it cruises this long before it notices him again */
#define GULL_STALK_TIME            0.85f  /* it swings in over him, wings flared, and screams */
#define GULL_STALK_HEIGHT_PX      66.0f   /* above his head, where it hangs while it makes up its mind */
#define GULL_DIVE_TIME             0.55f  /* the stoop: fast */
#define GULL_PECK_TIME             0.40f  /* the beak jabs at his head */
#define GULL_CLIMB_TIME            0.95f  /* flapping back up to cruising height */
#define GULL_FLAP_HZ               5.5f   /* wing beats a second */
#define GULL_STRUCK_SPEED_X      240.0f   /* knocked out of the screen: sideways... */
#define GULL_STRUCK_SPEED_Y     -170.0f   /* ...and up */
#define GULL_STRUCK_MARGIN_PX     30.0f   /* gone once this far outside the screen */
/*
 * The sealions (npc/sealion.h): big, heavy, evil. They sleep on the big rocks of the lake and wake as he nears, or lie in wait under the thin ice
 * and break through it at him. They are never gone for good: a blow only sets one back on its flippers for a moment.
 */
#define MAX_SEALIONS              64
#define SEALION_WIDTH             46.0f   /* hit box: bigger than the biggest penguin (28 px) and than Bernie (22) */
#define SEALION_HEIGHT            34.0f
#define SEALION_ROCK_PERCENT      55      /* chance a big floating rock has a sleeper on it (it was 40: "just a little more sealions on top of the platforms", 2026-12-10)... */
#define SEALION_AMBUSH_PERCENT    10      /* ...and a thin-ice patch of three columns or more has one under it: 10% of the cracking ice (the user, 2026-12-10: "way too many sealions jumping out"; it was 45, then 20) */
#define SEALION_START_MARGIN_COLS 30      /* none this close to the spawn... */
#define SEALION_END_MARGIN_COLS    6      /* ...or the goal */
#define SEALION_WAKE_RANGE        SNOWMAN_WAKE_RANGE
#define SEALION_WAKE_MIN_SHARE    SNOWMAN_WAKE_MIN_SHARE
#define SEALION_ACTIVATE_PERCENT  SNOWMAN_ACTIVATE_PERCENT
#define SEALION_LATE_PERCENT      SNOWMAN_LATE_PERCENT
#define SEALION_CONTACT_PERCENT   SNOWMAN_CONTACT_PERCENT
#define SEALION_LATE_DELAY        5.0f    /* seconds: a late riser wakes this long after he crosses it */
#define SEALION_WAKE_TIME         1.20f   /* it heaves its head up, opens its jaws and roars... */
#define SEALION_ROAR_SHARE        0.45f   /* ...the roar comes this far through the wake */
#define SEALION_CHARGE_SPEED      84.0f   /* he runs at 100: it gains on him only when he stops */
#define SEALION_ACCEL            300.0f
#define SEALION_SIGHT_PX         260.0f   /* a charging one keeps after him this far... */
#define SEALION_STAND_OFF         10.0f   /* close to him it stops and glares */
#define SEALION_STEP_PX           24.0f   /* a heavy flipper step every this many pixels walked */
#define SEALION_KNOCK_SPEED      190.0f   /* a blow knocks it back at this speed... */
#define SEALION_KNOCK_LIFT       120.0f   /* ...and up a little */
#define SEALION_STUN_TIME          1.40f  /* and it shakes its head this long before it charges again */
#define SEALION_LURK_REACH_PX    120.0f   /* a sealion under the ice senses him this near (along the ice) */
#define SEALION_WARN_TIME          0.85f  /* ...the ice bulges and a dark shape slides under it this long, then it breaks through */
#define SEALION_BREACH_SPEED_Y   300.0f   /* launched up out of the water at this speed... */
#define SEALION_BREACH_SPEED_X    90.0f   /* ...and towards him at this */
#define SEALION_RETURN_TIME        2.20f  /* one that fell in the water swims about this long and breaks the surface again */
#define SEALION_SNORE_EVERY        2.6f   /* seconds between an asleep one's breaths */
/*
 * The Icy Sword (items/icy_sword.h): the special item of Glimmer Lake. It is a candy cane's sword with one difference of kind: it never wears
 * (ICY_SWORD_HITS is the "hits left" a cane carries to say it is this: more than anything can use up), it cannot be thrown, and what it strikes
 * is frozen for FREEZE_SECONDS, not thrown or knocked out. One lies in every lake level, between the first and last share of the way through.
 */
#define ICY_SWORD_HITS          1000
#define ICY_SWORD_FIRST_SHARE      0.10f
#define ICY_SWORD_LAST_SHARE       0.30f
#define FREEZE_SECONDS             5.0f   /* what the Icy Sword's blow freezes an enemy for: it is let go after this long */
/* ---- The house: from one room to the next (world/housewalk.h) --------- */
#define HOUSEWALK_FADE_SECONDS  0.32f   /* the screen going dark, and the same again coming back */
#define HOUSEWALK_EDGE_MARGIN   28.0f   /* px: how far in from a wall he appears, when he enters by the side */
#define HOUSEWALK_HIGH_FEET_Y   128.0f  /* feet above this line (y grows down): he is up on the gallery, not on the floor */
#define HOUSEWALK_GALLERY_FEET_Y 64.0f  /* the gallery's floor, where he appears when he comes back up from the landing */
#define HOUSEWALK_FLOOR_FEET_Y  192.0f  /* the floor of every room */

/*
 * The sky: Aurora Ridge, flown in the red biplane (world/plane.h, the user, 2026-12-10). A free flight: the stick gives the plane's speed in the
 * way it points and the plane eases to it (it keeps what it has while it turns round), and lets go it glides to a stop. It always faces right.
 */
#define SKY_LENGTH_COLS         1000    /* the sky stage's width in tiles: 16000 px, a little over two minutes at cruising speed */
#define PLANE_CRUISE_SPEED      120.0f  /* px/s the plane flies forward, and the scene flows by, with no key pressed: an aeroplane never stops or flies backwards (the user, 2026-12-10) */
#define PLANE_FORWARD_SPEED     180.0f  /* px/s with RIGHT held: full throttle (he runs at 100) */
#define PLANE_SLOW_SPEED         60.0f  /* px/s with LEFT held: throttled right back, the scene flows by at half the pace, still forwards */
#define PLANE_THROTTLE_ACCEL    140.0f  /* px/s^2 the speed changes at (about half a second from cruising to full throttle) */
#define PLANE_SLIDE_RIGHT_SPEED  74.0f  /* px/s the sprite slides across the screen to the right with RIGHT held (on top of the scene's flow)... */
#define PLANE_SLIDE_LEFT_SPEED   46.0f  /* ...and to the left with LEFT held: less than the slow flow (and the weave), so the sprite is still going forwards past the scenery, never back */
#define PLANE_SCREEN_RIGHT_MARGIN 64.0f /* its middle stays this far from the right edge of the screen (its nose reaches 52 px ahead); PLANE_EDGE_MARGIN is the left */
#define PLANE_CLIMB_SPEED        88.0f  /* px/s up */
#define PLANE_DIVE_SPEED        104.0f  /* px/s down: a dive is a little faster than a climb */
#define PLANE_ACCEL_X           320.0f  /* px/s^2 the sprite slides across the screen at... */
#define PLANE_DRAG_X            150.0f  /* ...and what the air takes off when nothing is pressed (turning round gets both) */
#define PLANE_ACCEL_Y           430.0f
#define PLANE_DRAG_Y            330.0f
#define PLANE_MIN_Y              42.0f  /* the highest its middle goes: the top wing stays on the screen (it reaches 36 px above) */
#define PLANE_MAX_Y             190.0f  /* the lowest: the wheel (30 px below) stays on the screen */
#define PLANE_EDGE_MARGIN        56.0f  /* its middle stays this far from the left edge of the screen (its tail reaches 50 px back) */
#define PLANE_EXIT_MARGIN       200.0f  /* once the stage is won it flies on, off the end of the sky, this far */
#define PLANE_START_X           112.0f  /* where it begins, and its height */
#define PLANE_START_Y            96.0f
#define SKY_GOAL_FROM_END_COLS    8     /* the finish gate stands this many tiles from the end of the sky */
#define PLANE_HALF_W             34.0f  /* its hitbox (for what comes next: foes): the fuselage and the wings' middle... */
#define PLANE_HALF_H             20.0f
#define PLANE_PITCH_STEP_DEGREES  3.0f  /* the picture tilts in steps of this many degrees, PLANE_PITCH_STEPS each way: nose up (counter-clockwise) rising, nose down (clockwise) sinking */
#define PLANE_PITCH_STEPS         4     /* (so the steepest dive or climb is 12 degrees; the idle float's rise and fall reach one or two steps) */
/* It never sits still (the user, 2026-12-10: "even without player input, it should feel like it's floating around in all directions a little"): the air
 * carries it round on a slow weave, added to whatever the stick does. Two sines each way with periods that never line up, so the path does not repeat. */
#define PLANE_PITCH_STIFFNESS    90.0f  /* the nose is on a spring toward where the plane is going (the user: "make sure these transitions are nicely animated"): how hard it pulls, 1/s^2... */
#define PLANE_PITCH_DAMPING      13.0f  /* ...and how much it is held back, 1/s: a damping ratio of about 0.7, so it eases in with a small overshoot, not a snap */
#define PLANE_DRIFT_SPEED_X      10.0f  /* px/s at the most, along the screen both ways (it wanders about 7 px) */
#define PLANE_DRIFT_SPEED_Y      14.0f  /* px/s at the most, up and down (about 8 px) */
#define PLANE_DRIFT_PERIOD_X_A    5.3f  /* seconds of the two sines of each axis */
#define PLANE_DRIFT_PERIOD_X_B    3.1f
#define PLANE_DRIFT_PERIOD_Y_A    3.7f
#define PLANE_DRIFT_PERIOD_Y_B    2.3f
#define PLANE_NECK_DX             4.0f  /* where the head comes out of the cockpit, from the plane's middle, level (x forward, y down) */
#define PLANE_NECK_DY           -10.0f
#define PLANE_SMOKE_DX          -49.0f  /* where the smoke leaves, from the plane's middle, level: the very tip of the tail (the user, 2026-12-10: "a faint but visible white smoke comes out of the back of the biplane") */
#define PLANE_SMOKE_DY            0.0f
#define PLANE_SMOKE_TICKS         2     /* a puff of it every this many ticks (its own knob, not the snow's) */
#define PLANE_SMOKE_SPEED_MIN    14.0f  /* px/s each puff is left behind at (the plane's own way adds to it)... */
#define PLANE_SMOKE_SPEED_MAX    32.0f
#define PLANE_PARKED_WASH        28.0f  /* the parked plane's propeller blows its smoke back this much faster (px/s) */
#define PLANE_SMOKE_RISE_MAX      7.0f  /* ...and up at, at the most */
#define PLANE_SMOKE_LIFE_MIN      1.1f  /* seconds until a puff has swelled and thinned away */
#define PLANE_SMOKE_LIFE_MAX      1.5f
#define PLANE_PARKED_MIDDLE_DX   44.0f  /* the plane parked at the end of Glimmer Lake: its middle, from the middle of the goal tile (x) and the ice (y, up negative): tail tip 4 px left of the goal line, tyres on the ice (render/sprite_biplane.h, checked by tests/sdl) */
#define PLANE_PARKED_MIDDLE_DY  -26.0f
#define LAKE_RUNWAY_COLS         14     /* the lake's plane stands this many tiles further from the end of the level than a pole would (6), so there is ice to run along to take off (96 px of runway was not enough: the plane left the world's edge) */
#define TAKEOFF_BOARD_SECONDS     0.45f /* the lake's finish (the user, 2026-12-10: the plane "takes off and carries Bernie straight into the sky stage"): he hops from where he stood into the cockpit in this long... */
#define TAKEOFF_HOP_PX           20.0f  /* ...over an arc this high */
#define TAKEOFF_ROLL_ACCEL      130.0f  /* then the plane runs along the ice, picking up this much speed a second a second (px/s^2)... */
#define TAKEOFF_LIFT_SECONDS      0.80f /* ...the wheels leave the ice this long after it starts to roll... */
#define TAKEOFF_CLIMB_ACCEL     240.0f  /* ...and it climbs, quicker and quicker (px/s^2) with the nose up (TAKEOFF_NOSE_STEPS)... */
#define TAKEOFF_NOSE_STEPS        3
#define TAKEOFF_NOSE_SECONDS      0.25f /* ...the nose coming up over this long */
#define TAKEOFF_LEAVE_SECONDS     1.80f /* from the finish to the dithered fade into the sky (it must leave before the plain fade of STAGE_CLEAR_* would begin) */
#define SLEDGE_OFF_PARKED_PX     44.0f  /* the Icebound Wreck's finish (the user, 2026-12-19: "after Bernie and Claire cross the pole, they both jump right on the sledge and slide off to the right into the next stage"): the sledge waits this far past the pole (its middle)... */
#define SLEDGE_OFF_BOARD_SECONDS  0.60f /* ...he hops from where he stood onto its seat in this long (an arc SLEDGE_OFF_HOP_PX high), she a moment later, landing together... */
#define SLEDGE_OFF_HOP_PX        18.0f
#define SLEDGE_OFF_CLAIRE_LAG     0.10f /* ...(she leaves this late and takes this much less time to land: the two arrive at once) */
#define SLEDGE_OFF_SHOVE_SECONDS  0.25f /* they sit a moment, then the sledge is shoved off to the right... */
#define SLEDGE_OFF_ACCEL        260.0f  /* ...and runs picking up this much speed a second a second (px/s^2) until it is off the screen */
#define SLEDGE_OFF_SECONDS        3.00f /* the whole finish of that stage, from the pole to the cut into Glacier Slide (the plain STAGE_CLEAR_SECONDS is too short for a ride: the fade still takes STAGE_CLEAR_FADE_SECONDS) */
#define PLANE_SCARF_WIND          0.42f /* px/tick^2 the propeller's wash and the air blow his scarf BACK, at rest (the user, 2026-12-10: "Bernie's scarf animated going backwards because of the wind")... */
#define PLANE_SCARF_WIND_FAST     0.45f /* ...and more at full throttle (throttled back it eases to about half) */
#define PLANE_SCARF_GUST          0.12f /* the gusts' share */
#define PLANE_SCARF_RIPPLE        0.10f /* how hard it flutters (his scarf's still-moment ripple is 0.016) */

/*
 * ---- Aurora Ridge: the evil birds, the plane that is knocked out of the sky, and the witch ----------------------------------------------
 * (the user, 2026-12-10: "evil birds of varying sizes and colors... pretty much just flying by, but they attack the biplane if it gets too close.
 * Being hit by a bird throws the biplane off screen (same animation as enemies when hit), but it then comes back into scene from the left (blinking
 * like when Bernie respawns). Also add a witch flying on her broom at the very end. She passes by, gives her evil laugh, and flies off, not attacking.")
 */
#define MAX_BIRDS                192
#define BIRD_START_MARGIN_COLS    30    /* none before this many tiles into the sky: a few seconds of clean air to settle into the flying (about 4 s at cruising speed) */
#define BIRD_END_MARGIN_COLS      70    /* ...and none in the last stretch before the gate: the witch has the end to herself (about 9 s at cruising speed) */
#define BIRD_GAP_MIN_COLS         26    /* tiles between the places two birds come in at (about 3.5 to 7 s at cruising speed): they thicken to 50% more at the end (enemy_ramp.h) */
#define BIRD_GAP_MAX_COLS         52
#define BIRD_GANG_PERCENT         22    /* of those places a bird comes with company: a gang of... */
#define BIRD_GANG_MIN_EXTRA        1    /* ...this many more... */
#define BIRD_GANG_MAX_EXTRA        2    /* ...to this many, each its own size and colour, a little apart */
#define BIRD_GANG_SPREAD_X        70.0f /* px a gang's birds are spread over, along the sky... */
#define BIRD_GANG_SPREAD_Y        46.0f /* ...and up and down */
#define BIRD_SIZE_MIN              0.8f  /* the size each bird is rolled once, at its making (1 is a bird about 22 px across the body and 30 tall with its wings up, the plane is 92 px long): a crow... */
#define BIRD_SIZE_MAX              1.5f  /* ...to an eagle about a third of the plane's length (the user, 2026-12-11: "some are just way too big relative to the plane"); the hit box, the wing beat and the voice follow it */
#define BIRD_Y_MIN                44.0f /* the height it comes in at (its middle), by bird: the plane's own flight range (PLANE_MIN_Y .. PLANE_MAX_Y) less a margin */
#define BIRD_Y_MAX               186.0f
#define BIRD_ATTACK_PERCENT       40    /* of the birds are the vicious kind (rolled once, at their making): they go for the plane when it comes close. The rest just fly by ("birds are pretty much just flying by") */
#define BIRD_TOWARD_PERCENT       62    /* of the birds fly towards the plane (left, with the scene rushing at them)... */
#define BIRD_SPEED_MIN            26.0f /* ...at this speed through the sky (px/s), or along with it (right), slower than the plane so it is overtaken */
#define BIRD_SPEED_MAX            72.0f
#define BIRD_ENTER_MARGIN         28.0f /* it comes in this far outside the right edge of the screen... */
#define BIRD_LEAVE_MARGIN         96.0f /* ...and is gone when it is this far outside either edge */
#define BIRD_BOB_PX                5.0f /* it rises and falls a little as it flies... */
#define BIRD_BOB_HZ                0.9f
#define BIRD_FLAP_HZ               7.0f /* wing beats a second for a bird of size 1 (a bigger bird beats slower: / size^0.6) */
#define BIRD_WIDTH                24.0f /* the hit box at size 1 */
#define BIRD_HEIGHT               12.0f
#define BIRD_NOTICE_RANGE        140.0f /* it goes for the plane when its middle comes this close to the bird's (px, both ways) */
#define BIRD_WARN_TIME             0.50f /* it hangs there, wings flared, and screams: the plane's chance to get out of the way */
#define BIRD_LUNGE_TIME            0.85f /* then it shoots at where the plane was, for this long at most */
#define BIRD_LUNGE_SPEED         215.0f /* px/s through the sky... */
#define BIRD_LUNGE_TURN          120.0f /* ...turning towards the plane at no more than this many degrees a second, so a plane that has moved away is missed */
#define BIRD_RUFFLE_TIME           0.40f /* a bird that has hit the plane squawks and is ruffled this long */
#define BIRD_ACCEL               320.0f /* px/s^2 it changes pace and way at */
#define BIRD_WARN_SLOWDOWN         0.25f /* the share of its pace it keeps while it screams */
#define PLANE_KNOCK_SPEED_X      250.0f /* a plane hit by a bird is thrown to the left of the screen at this many px/s (on top of the scene's flow)... */
#define PLANE_KNOCK_SPEED_Y     -150.0f /* ...and up... */
#define PLANE_KNOCK_SPIN         540.0f /* ...tumbling this many degrees a second (counter-clockwise): the way an enemy that is struck goes, tumbling out of the screen */
#define PLANE_KNOCK_MAX_SECONDS    1.6f /* it has left the screen by then whatever the geometry */
#define PLANE_OFF_MARGIN          70.0f /* it is gone once its middle is this far outside the screen */
#define PLANE_AWAY_SECONDS         0.7f /* it stays out of the screen this long before it comes back... */
#define PLANE_RETURN_START_MARGIN  96.0f /* ...in from this far outside the left edge... */
#define PLANE_RETURN_SECONDS       0.9f /* ...gliding in over this long... */
#define PLANE_RETURN_X            104.0f /* ...to this far from the left edge of the screen, where it is his again, at the height it was hit */
#define PLANE_INVULNERABLE_TIME    2.5f /* and it blinks, not to be hurt again, this long from the start of its return (the same 2.5 s as his respawn, RESPAWN_INVULNERABLE_TIME) */
#define PLANE_TUMBLE_STEPS        24    /* the pictures of its tumble: one every 360 / this many degrees */
#define WITCH_SECONDS              6.4f /* her whole pass, from the moment she shows at the right edge to the moment she is gone at the left */
#define WITCH_LEAD_PX            560.0f /* she comes when the screen's right edge is this far before the finish gate (about 5 s at cruising speed): "at the very end" */
#define WITCH_FROM_X_MARGIN       80.0f /* she begins this far outside the right edge of the screen and ends this far outside the left */
#define WITCH_HIGH_Y              28.0f /* she begins and ends high in the sky... */
#define WITCH_LOW_Y              122.0f /* ...and sweeps down to this height as she goes by the plane */
#define WITCH_LOOP_FROM            0.30f /* the share of the pass at which she goes into a loop... */
#define WITCH_LOOP_TO              0.62f /* ...and comes out of it */
#define WITCH_LOOP_RADIUS         30.0f /* px, at her own size */
#define WITCH_SCALE_FAR            0.62f /* her size (1 is a broom about 50 px long) as she comes in from the far side of the sky... */
#define WITCH_SCALE_NEAR           1.55f /* ...and as she flies by in front of the camera */
#define WITCH_LAUGH_FROM           0.26f /* the laugh starts at this share of the pass... */
#define WITCH_LAUGH_SECONDS        2.7f  /* ...and goes on this long (the sound is as long) */
#define WITCH_HA_HZ                5.2f  /* her shoulders heave and her head snaps back this many times a second... */
#define WITCH_HA_FROM_SECONDS      0.45f /* ...from this long into her laugh (it starts with a long "mwaaa")... */
#define WITCH_HA_TO_SECONDS        1.85f /* ...to this (then comes a long, rising screech to finish) */

/*
 * ---- Gingerbread Village (stage 5, 2026-12-11; world/level_village.h) ----------------------------------------------------------------------
 * The level is generated, never fixed, so the brief's five parts are SHARES of its length: the Frosted Gate, Main Street Rooftops, the Licorice
 * Underpass, Syrup Falls and the Baron's Foundry Gate (a short corridor into the boss arena at the very end).
 */
#define VILLAGE_ROOFTOPS_FROM_SHARE   0.18f /* the Frosted Gate is the first 18% of the level; the rooftops follow... */
#define VILLAGE_UNDERPASS_FROM_SHARE  0.45f /* ...to 45%, where the Licorice Underpass is laid on flat street... */
#define VILLAGE_FALLS_FROM_SHARE      0.60f /* ...to 60%, then Syrup Falls to the foundry's gate */
#define VILLAGE_UNDERPASS_COLS        36    /* the underpass: a roofed tunnel this long on the street... */
#define VILLAGE_TUNNEL_OPEN_ROWS       3    /* ...this many tiles tall inside (he can hop, not jump: the roof is a slab of hard candy over it, a street of rooftops above)... */
#define VILLAGE_TUNNEL_IN_COLS         3    /* ...with this many columns of open street before the roof begins and after it ends */
#define VILLAGE_GATE_COLS             14    /* the foundry's gate: a steaming corridor this long... */
#define VILLAGE_ARENA_COLS            34    /* ...into the arena the Baron's tank is fought in */
#define VILLAGE_FOUNDRY_COLS         (VILLAGE_GATE_COLS + VILLAGE_ARENA_COLS)
#define VILLAGE_DUSK_FROM_PERCENT    40     /* the day begins to go down this far along the level (of the camera's travel), and is a smoky caramel at the end */
#define VILLAGE_FOUNDRY_PARALLAX_PERCENT 12 /* the foundry on the horizon moves at this share of the camera: it climbs into view over the last third of the level */
#define VILLAGE_FOUNDRY_MUSIC_LEAD_COLS 20  /* the music goes dark this many tiles before the foundry's gate */
#define SYRUP_SURFACE_Y             200.0f  /* the village's syrup pits: a falling Bernie goes under it here */
#define SYRUP_SINK_MARGIN_PX          2.0f
#define SYRUP_BUBBLE_PERCENT_PER_TICK 5     /* chance each tick that a bubble rises from a pit on screen */

/* The Gumdrop Grunts of Gingerbread Village (npc/grunt.h). */
#define MAX_GRUNTS                 128
#define GRUNT_WIDTH                14.0f    /* px: a fat jelly gumdrop, the size of a small penguin */
#define GRUNT_HEIGHT               13.0f
#define GRUNT_PATROL_SPEED         28.0f    /* px/s: a wobbly amble */
#define GRUNT_ACCEL                220.0f
#define GRUNT_PATROL_RADIUS_PX     56.0f    /* it turns round this far from where it began */
#define GRUNT_STEP_PX              9.0f     /* a wobble (and its sound) every this many px walked */
#define GRUNT_GAP_MIN_COLS         9        /* tiles between two grunts... */
#define GRUNT_GAP_MAX_COLS         16
#define GRUNT_AIR_ROWS             2        /* rows of open air it needs above its floor */
#define GRUNT_STOMP_BOUNCE         190.0f   /* px/s up: the small bounce off a stomped grunt */
#define VILLAGE_GRUNT_START_MARGIN_COLS 10  /* no grunt this close to the start... */
#define VILLAGE_GRUNT_END_MARGIN_COLS   4   /* ...or to the foundry gate */
/* The Icing Snipers of Gingerbread Village (npc/sniper.h). */
#define MAX_SNIPERS                64
#define MAX_ICING_BLOBS            24
#define MAX_STICKY_PATCHES         24
#define SNIPER_WIDTH               12.0f    /* px: a gingerbread soldier, a little shorter than Bernie */
#define SNIPER_HEIGHT              20.0f
#define SNIPER_RANGE_PX            210.0f   /* it fires at him from this far across... */
#define SNIPER_RANGE_UP_PX         120.0f   /* ...this far above it... */
#define SNIPER_RANGE_DOWN_PX       70.0f    /* ...and this far below it */
#define SNIPER_FIRST_DELAY         1.3f     /* seconds from seeing him to the first shot */
#define SNIPER_FIRE_GAP            2.6f     /* seconds between shots, plus or minus SNIPER_GAP_SPREAD_PERCENT, rolled once for each sniper */
#define SNIPER_GAP_SPREAD_PERCENT  20
#define SNIPER_RECOIL_TIME         0.35f    /* seconds its pose kicks back after a shot */
#define SNIPER_GAP_MIN_COLS        26       /* tiles between two perches... */
#define SNIPER_GAP_MAX_COLS        44
#define SNIPER_AIR_ROWS            3        /* rows of open air it needs above its perch */
#define SNIPER_PERCH_COLS          3        /* a perch is flat for at least this many tiles */
#define SNIPER_FIRST_FROM_COL      26       /* the first Icing Sniper stands this far past the start (the Frosted Gate shows one) */
#define ICING_BLOB_SPEED_X         85.0f    /* px/s across: a slow lob, he can see it come */
#define ICING_BLOB_GRAVITY         240.0f
#define ICING_BLOB_FLIGHT_MIN      0.8f     /* seconds in the air, shortest... */
#define ICING_BLOB_FLIGHT_MAX      1.7f     /* ...and longest */
#define ICING_BLOB_LIFE            4.0f
#define ICING_BLOB_SIZE            5.0f     /* px: the blob's box */
#define STICKY_PATCH_SECONDS       7.0f     /* a patch of icing on the street lies this long */
#define STICKY_PATCH_WIDTH         20.0f
#define STICKY_SECONDS             2.0f     /* he is slowed this long after icing touches him... */
#define STICKY_SPEED_PERCENT       50       /* ...to this share of his speed */
#define VILLAGE_SNIPER_END_MARGIN_COLS 6    /* no sniper this close to the foundry gate */
#define VILLAGE_FIRST_PERCH_ROWS 2         /* the little house the first Icing Sniper may need is this many bricks high */
/* The Candy Cane Crushers of Gingerbread Village (npc/crusher.h). */
#define MAX_CRUSHERS               32
#define MAX_SHOCKWAVES             16
#define CRUSHER_WIDTH              12.0f    /* px: a giant cane, taller than Bernie... */
#define CRUSHER_HEIGHT             38.0f
#define CRUSHER_HP                 2        /* hits to break it (a fist, a somersault, the boomerang, a fireball or a swing of a sword each count one) */
#define CRUSHER_HIT_FLASH          0.5f     /* seconds it flashes and cannot be hit again after a hit */
#define CRUSHER_CROUCH_TIME        0.45f    /* seconds it crouches on its point before each hop */
#define CRUSHER_HOP_SPEED          215.0f   /* px/s up: a hop 28 px high */
#define CRUSHER_HOP_DRIFT          42.0f    /* px/s across, toward him when it sees him */
#define CRUSHER_SIGHT_PX           170.0f
#define CRUSHER_PATROL_RADIUS_PX   40.0f
#define CRUSHER_SHOCK_SPEED        130.0f   /* px/s: the shockwave that runs along the street from each landing */
#define CRUSHER_SHOCK_RANGE_PX     96.0f
#define CRUSHER_SHOCK_WIDTH        10.0f
#define CRUSHER_SHOCK_HEIGHT       8.0f     /* low: he jumps it */
#define CRUSHER_GAP_MIN_COLS       30
#define CRUSHER_GAP_MAX_COLS       50
#define CRUSHER_AIR_ROWS           4
#define CRUSHER_BANK_COLS          9        /* a crusher stands guard within this many tiles of a syrup pit */
/* The village's sky platforms (world/level_village_sky.h): waffle ledges up in the sky over a spring, with presents on them, and the Pop Cannon on one. Nearly every spring that has
 * room has one over it, made red so that it throws him up to it (the user, 2026-12-11: "I was expecting to see more platforms at the top"). */
#define SKY_PLATFORM_ROWS_UP        8        /* a ledge's height above the street, in tiles (a red spring throws him a little higher) */
#define SKY_PLATFORM_HALF_COLS      3        /* the ledge is 2 * this + 1 tiles wide, over its spring */
#define SKY_PLATFORM_CLEAR_ROWS     (SKY_PLATFORM_ROWS_UP + 3)   /* the street is at least this many rows down, so the ledge and its presents are inside the level */
#define SKY_PLATFORM_SIDE_CLEAR_ROWS 2       /* a ledge's outer tiles need open air down to this many rows under it (a house of two tiles may stand beside the street under it) */
#define SKY_PLATFORM_APART_COLS     8        /* tiles between a spring added for a ledge and any other spring */
#define SKY_PLATFORM_PERCENT        90       /* of the springs that find room get a ledge over them */
#define SKY_FILL_GAP_COLS           22       /* where the street is open and no ledge is nearer than this, a spring and a ledge are added */
#define SKY_FILL_STEP_COLS          3        /* ...looking this far apart */
#define SKY_PRESENT_PERCENT         70       /* of the ledge's outer tiles carry a present on top (the middle three stay clear to land in) */
#define SKY_STACK_PERCENT           45       /* of those carry a second one on the first */
#define SKY_CANNON_AT_COL           1        /* the Pop Cannon's gift box stands this many tiles right of the ledge's middle (he lands in the middle) */
#define VILLAGE_CRUSHER_START_MARGIN_COLS 6  /* a crusher stands this far into Syrup Falls at the soonest... */
#define VILLAGE_CRUSHER_END_MARGIN_COLS   8  /* ...and this far from the foundry gate at the latest */
/* The Sugar Plum Baron's Cannon Tank, the village's boss (npc/tank.h): it waits at the end of the foundry's arena. */
#define TANK_WIDTH                 56.0f    /* px: a big tank, a head above Bernie... */
#define TANK_HEIGHT                34.0f
#define TANK_HP                    9        /* hits to the core: three phases of TANK_HITS_PER_PHASE */
#define TANK_HITS_PER_PHASE        3
#define TANK_WAKE_COLS_IN          3        /* it wakes, and the door shuts behind him, this far into the arena */
#define TANK_MARGIN_COLS           3        /* it keeps this far from the arena's ends */
#define TANK_WAKE_TIME             1.0f     /* seconds it revs before the first volley */
#define TANK_WALK_SPEED            22.0f    /* px/s: it shuffles toward him between volleys */
#define TANK_BACKUP_TIME           0.8f     /* the telegraph of a charge: it backs away, belching, before it comes */
#define TANK_BACKUP_SPEED          45.0f
#define TANK_CHARGE_SPEED          140.0f   /* px/s: it comes at him until it meets the end of the arena */
#define TANK_VOLLEY_BASE           2        /* shells in a volley: this plus the phase (3, 4, 5) */
#define TANK_LOB_GAP_P1            1.1f     /* seconds between lobbed shells, by phase */
#define TANK_LOB_GAP_P2            0.9f
#define TANK_LOB_GAP_P3            0.7f
#define TANK_LOB_FLIGHT            1.15f    /* seconds a lobbed shell takes to come down on where he stood */
#define TANK_LOB_SCATTER_PX        28.0f    /* how far a shell may land from where he stood */
#define TANK_SHELL_GRAVITY         260.0f
#define TANK_SHELL_SIZE            6.0f
#define TANK_SHELL_BURST_TIME      0.4f     /* seconds the burst of a landed shell lingers (and shoves) */
#define TANK_SHELL_BURST_WIDTH     28.0f
#define TANK_SHELL_BURST_HEIGHT    10.0f
#define MAX_TANK_SHELLS            14
#define TANK_SWEEP_TIME            1.7f     /* the spinning cannon: a fan of shells from high to low in front... */
#define TANK_SWEEP_GAP             0.17f
#define TANK_SWEEP_SPEED           175.0f   /* px/s of each shell in the fan */
#define TANK_SWEEP_FROM_DEG        78.0f
#define TANK_SWEEP_TO_DEG          22.0f
#define TANK_EXPOSED_TIME          3.2f     /* the core stands open (venting) this long after each attack */
#define TANK_P3_VENT_LOB_GAP       1.5f     /* in the last phase it lobs even while the core is open */
#define TANK_RECOVER_TIME          1.3f     /* it closes up and backs off after a hit */
#define TANK_HIT_FLASH             0.6f
#define TANK_DEATH_TIME            2.8f     /* it shakes and blows apart */
#define TANK_CORE_WIDTH            22.0f    /* the core's hatch on its back, where a blow counts */
#define TANK_CORE_HEIGHT           14.0f
#define TANK_BOUNCE_SPEED          210.0f   /* px/s: he bounces off it after a somersault onto it */
#define TANK_FROM_END_COLS         8        /* its middle stands this many columns from the world's end */
#define TANK_ARENA_DOOR_ROWS       9        /* the iron door that grows behind him is this many tiles tall... */
#define ARENA_CAMERA_GLIDE_SPEED   150.0f   /* px/s: the camera's floor slides on to the arena's start at this pace once he is in (about 0.7 s for the gap he is in) */
#define TANK_DOOR_ROW_TIME         0.06f    /* ...and gains a row this often (about half a second to full height), starting from the ground */
/* The trapped gingerbread folk of the village (npc/villager.h): frozen in icing, freed by the Pop Cannon's swirl. */
#define MAX_VILLAGERS              8
#define VILLAGER_COUNT             5        /* a level has this many */
#define VILLAGER_WIDTH             16.0f    /* px: the block of icing round each */
#define VILLAGER_HEIGHT            24.0f
#define VILLAGER_AIR_ROWS          3
#define VILLAGER_CRACK_TIME        0.5f     /* seconds the icing cracks before it bursts */
#define VILLAGER_CHEER_GAP         1.4f     /* a freed one hops for joy this often */
#define VILLAGER_HOP_SPEED         110.0f
#define VILLAGER_VARIANTS          4        /* scarf colours */
#define VILLAGER_CLEAR_PX          44.0f    /* no grunt is left standing this close to one */
#define VILLAGER_FIRST_MARGIN_COLS 30
#define VILLAGER_END_MARGIN_COLS   14
#define VILLAGER_REWARD_BURSTS     6        /* freeing all of them rains coins: this many bursts of them */
#define VILLAGER_REWARD_SPREAD_PX  48.0f
/* Gumdrop springs (world/spring.h) and rock-candy spikes (world/spikes.h) along the village's streets. */
#define MAX_SPRINGS                64
#define SPRING_WIDTH               14.0f    /* px */
#define SPRING_HEIGHT              12.0f
#define SPRING_LOW_BOOST_PERCENT   145      /* the green one throws him up this many percent of a jump's take-off speed (~6.5 tiles)... */
#define SPRING_HIGH_BOOST_PERCENT  175      /* ...the red one this many (~9.5 tiles: the sky platforms' height) */
#define SPRING_SQUASH_TIME         0.28f    /* seconds it takes to spring back */
#define SPRING_RED_PERCENT         35       /* of springs are the red, high kind */
#define SPRING_GAP_MIN_COLS        22
#define SPRING_GAP_MAX_COLS        40
#define SPRING_AIR_ROWS            6        /* open air over a spring (a red one throws him this high) */
#define VILLAGE_SPRING_START_MARGIN_COLS 14
#define VILLAGE_SPRING_END_MARGIN_COLS   16
#define MAX_SPIKES                 24
#define SPIKE_WIDTH_TILES_MAX      2        /* a cluster is one or two tiles wide: a jump clears it */
#define SPIKE_HEIGHT               10.0f
#define SPIKE_GAP_MIN_COLS         18
#define SPIKE_GAP_MAX_COLS         34
#define SPIKE_AIR_ROWS             3
#define VILLAGE_SPIKE_START_MARGIN_COLS 24
#define VILLAGE_SPIKE_END_MARGIN_COLS   14
#define GRUNT_COLOURS              5        /* red, green, orange, purple, blue */

/* ---- THE ELF WORKSHOP (stage 6, the user's brief of 2026-12-11) ------------------------------------------------------------------------------------------ */
#define WORKSHOP_ALLEY_FROM_SHARE   0.12f   /* the Loading Dock is the first 12% of the level; Assembly Line Alley follows... */
#define WORKSHOP_LOFT_FROM_SHARE    0.38f   /* ...to 38%, then the Pipe Loft (a climb)... */
#define WORKSHOP_HALL_FROM_SHARE    0.52f   /* ...to 52%, where the Paint and Packing Hall (a gallery over a flat stretch) is laid, then the Boiler Hall Gantry (the rest), */
#define WORKSHOP_HALL_COLS          38      /* the hall's flat floor, with its gallery over it: this long */
#define WORKSHOP_GAUNTLET_SOLDIERS  25      /* the tin soldiers (in every coat) on the final belt, at random places, each marching left or right at random (the user, 2026-12-12: "500 was a typo. I only wanted 50, but now I think I only really want 25") */
#define WORKSHOP_GAUNTLET_FROM_COLS 3       /* they stand from this many columns in from the start of the final belt... */
#define WORKSHOP_GAUNTLET_POLE_COLS 3       /* ...to this many columns short of the pole */
#define WORKSHOP_GAUNTLET_TRAIN_COLS 6      /* and the train's rail begins this many columns in from the start of the final belt */
#define WORKSHOP_EXIT_COLS          46      /* and the final belt out of the boiler hall: the last stretch of the level */
#define WORKSHOP_BOILER_MUSIC_LEAD_COLS 12  /* the music turns industrial this many tiles before the boiler hall */
#define WORKSHOP_HALL_GALLERY_ROWS  6       /* the gallery over the hall hangs this many tiles over its floor (two ladders reach it) */
#define WORKSHOP_HALL_EDGE_COLS     4       /* the gallery stops this far in from each end of the hall's floor */
#define WORKSHOP_GALLERY_PRESENTS   3       /* gift boxes of coins standing on it */
#define WORKSHOP_ATTIC_HATCH_COLS   10      /* the hidden loft's hatch (and the ladder under it) is this far in from the gallery's left end: clear of every gift box and cage */
#define WORKSHOP_FLOOR_ELVES        3       /* the five caged elves: three on the hall's floor... */
#define WORKSHOP_GALLERY_ELVES      2       /* ...and two on the gallery */
#define WORKSHOP_CLEAR_PX           44.0f   /* no creature, machine or chute stands this close to a cage or to each other */
#define WORKSHOP_BOILER_STEAM_PERCENT 55    /* the boiler hall's vents stand this share (percent) of the usual gap apart: dense */
#define WORKSHOP_ALLEY_STEAM_PERCENT  180   /* the alley has a few */
#define WORKSHOP_CATWALK_BOILER_PERCENT 80  /* of the boiler hall's pits wide enough have a catwalk shuttling over them... */
#define WORKSHOP_CATWALK_ALLEY_PERCENT  35  /* ...and the alley's */
#define MAX_BELTS                   48
#define BELT_SPEED_SLOW             22.0f   /* px/s: a conveyor belt's three paces (he runs at PLAYER_MAX_SPEED, so a belt never stops him)... */
#define BELT_SPEED_MEDIUM           38.0f
#define BELT_SPEED_FAST             56.0f
#define BELT_FINAL_SPEED            85.0f   /* ...and the final belt's (the user, 2026-12-12: "going backwards, really, really fast"): it runs AGAINST him, at 85% of his own pace, so running on it gains only about 15 px/s, and a jump gains the full pace while it lasts */
#define BELT_MIN_COLS               7       /* a belt is laid on a flat run this long at the least... */
#define BELT_END_MARGIN_COLS        1       /* ...leaving this many plain tiles at each end of it */
#define BELT_SWITCH_PERIOD          5.0f    /* a switching belt reverses this often... */
#define BELT_SWITCH_WARN            0.8f    /* ...after standing still (shuddering) for this long before it does */
#define BELT_SWITCH_PERCENT         35      /* of the belts switch */

/* Moving movers (world/mover.h): catwalks on rails, lift crates on pulleys, pistons. */
#define MAX_MOVERS               40
#define MOVER_THICK              6.0f    /* px: the one-way top he lands on */
#define MOVER_CATWALK_COLS       3       /* a catwalk is this wide (tiles) and shuttles over the gap and a little more */
#define MOVER_LIFT_COLS          2
#define MOVER_CATWALK_PERIOD     7.0f    /* seconds for a there-and-back */
#define MOVER_LIFT_PERIOD        6.0f
#define MOVER_PISTON_PERIOD      3.4f
#define MOVER_LIFT_ROWS          4       /* a lift crate rises this many rows */
#define MOVER_PISTON_ROWS        2
#define MOVER_CARRY_SLACK        2.0f    /* px under a mover's top he is still standing on it */
#define MOVER_STEP_OFF_SNAP_PX   5.0f    /* walking off a slab onto a one-way shelf up to this many px above his feet he stands on it (a lift hovers a pixel or two under the shelf it serves: it is never exactly level, and he used to fall through) */
#define MOVER_LIFT_GAP_MIN_COLS  26      /* the loft puts a lift (and the shelf over it) about this often */
#define MOVER_LIFT_GAP_MAX_COLS  44
#define MOVER_SHELF_COLS         4       /* the shelf at the top of a lift's travel */
/* Steam vents (world/steam.h). */
#define MAX_STEAMS                  48
#define STEAM_PERIOD                3.6f    /* seconds from one burst to the next */
#define STEAM_HISS_TIME             0.8f    /* the warning: a hiss and little white puffs */
#define STEAM_BURST_TIME            0.9f    /* the jet */
#define STEAM_JET_ROWS              3       /* a jet is this tall (tiles) and */
#define STEAM_JET_WIDTH             14.0f   /* this wide (px) */
#define STEAM_GAP_MIN_COLS          9
#define STEAM_GAP_MAX_COLS          16
#define STEAM_AIR_ROWS             4
#define STEAM_CLOCK_PERCENT         40      /* of vents have a cuckoo clock on the wall beside them that pops out as the hiss begins */
/* Stamping presses (world/press.h). */
#define MAX_PRESSES                 24
#define PRESS_WIDTH                 28.0f
#define PRESS_PLATE_HEIGHT          12.0f
#define PRESS_WAIT_TIME             1.5f    /* up and waiting */
#define PRESS_WARN_TIME             0.6f    /* shuddering: the plate dips a little */
#define PRESS_SLAM_HOLD             0.35f   /* down on the floor */
#define PRESS_RISE_TIME             0.8f
#define PRESS_PERIOD                (PRESS_WAIT_TIME + PRESS_WARN_TIME + PRESS_SLAM_HOLD + PRESS_RISE_TIME)
#define PRESS_RAISED_ROWS           3       /* the plate waits this high over the floor */
#define PRESS_STAGGER               0.7f    /* seconds between neighbours in a line of three: they slam in sequence */
#define PRESS_LINE_SPACING_COLS     4
#define PRESS_GAP_MIN_COLS          22
#define PRESS_GAP_MAX_COLS          34
/* Valve wheels and levers (world/valve.h). */
#define MAX_VALVES                  12
#define VALVE_SHUT_TIME             8.0f    /* a turned valve shuts the vents of its group this long */
#define VALVE_SIZE                  14.0f
/* Rolling toys and the chutes that drop them (world/roller.h). */
#define MAX_ROLLERS                 24
#define MAX_CHUTES                  16
#define ROLLER_SPEED                46.0f
#define ROLLER_PERIOD               4.8f    /* a chute lets one go this often while the screen is near */
#define ROLLER_SCREEN_MARGIN_PX     48.0f
#define CHUTE_GAP_MIN_COLS          22
#define CHUTE_GAP_MAX_COLS          38
#define ROLLER_KINDS                3       /* marble, ball, wheel */
/* Tin Soldier Trundlers (npc/trundler.h). */
#define MAX_TRUNDLERS               160     /* (the final stretch's parade is WORKSHOP_GAUNTLET_SOLDIERS of them; it was 96 before the parade) */
#define TRUNDLER_WIDTH              12.0f
#define TRUNDLER_HEIGHT             17.0f
#define TRUNDLER_SPEED              22.0f
#define TRUNDLER_ACCEL              200.0f
#define TRUNDLER_STEP_PX            7.0f
#define TRUNDLER_PATROL_RADIUS_PX   56.0f   /* it turns round this far from where it began */
#define TRUNDLER_GAP_MIN_COLS       10
#define TRUNDLER_GAP_MAX_COLS       17
#define TRUNDLER_AIR_ROWS           2
#define TRUNDLER_STOMP_BOUNCE       190.0f
#define TRUNDLER_COATS              6       /* red, blue, green, gold, violet, orange: the coats the final stretch's soldiers are dressed in... */
#define TRUNDLER_STREET_COATS       2       /* ...while the soldiers along the level keep to the first two: red and blue (rolled once, at spawn) */
#define TRUNDLER_START_MARGIN_COLS  8
#define TRUNDLER_END_MARGIN_COLS    4
/* Jack-in-the-Box Jumpers (npc/jumper.h). */
#define MAX_JUMPERS                 48
#define JUMPER_BOX_WIDTH            16.0f
#define JUMPER_BOX_HEIGHT           12.0f
#define JUMPER_REACH_PX             56.0f   /* the spring's full length over the box */
#define JUMPER_HEAD_SIZE            14.0f
#define JUMPER_REST_TIME            1.5f
#define JUMPER_RATTLE_TIME          0.5f
#define JUMPER_RISE_TIME            0.28f
#define JUMPER_HOLD_TIME            0.55f
#define JUMPER_FALL_TIME            0.4f
#define JUMPER_GAP_MIN_COLS         16
#define JUMPER_GAP_MAX_COLS         26
#define JUMPER_AIR_ROWS             5
#define JUMPER_STOMP_BOUNCE         200.0f
#define JUMPER_COLOURS              4
#define JUMPER_NEAR_PX              120.0f  /* the rhythm begins when he is this near: it sleeps (and does not rattle) when far, as the snowmen do */
/* Choo-Choo Chuggers (npc/chugger.h). */
#define MAX_CHUGGERS                24
#define CHUGGER_WIDTH               30.0f
#define CHUGGER_HEIGHT              20.0f
#define CHUGGER_ROOF_PX             9.0f    /* the weak part: the roof and the smokestack, the top of the box */
#define CHUGGER_CATCHER_PX          9.0f    /* the cowcatcher's spikes: the front, harmful head-on */
#define CHUGGER_RAIL_COLS           12
#define CHUGGER_IDLE_MIN            1.4f
#define CHUGGER_IDLE_MAX            2.6f
#define CHUGGER_WHISTLE_TIME        0.7f
#define CHUGGER_SPEED               115.0f
#define CHUGGER_HITS                2
#define CHUGGER_STUN_TIME           1.3f
#define CHUGGER_GAP_MIN_COLS        34
#define CHUGGER_GAP_MAX_COLS        52
#define CHUGGER_BOUNCE              210.0f
#define CHUGGER_SPARK_EVERY_PX      10.0f
#define CHUGGER_AIR_ROWS            3
/* The Clockwork Yo-Yo (items/yoyo.h). */
#define YOYO_SIZE                   10.0f
#define YOYO_RANGE_PX               64.0f   /* about 4 tiles out on its tether, then it snaps back */
#define YOYO_OUT_SPEED              280.0f
#define YOYO_BACK_SPEED             340.0f
#define YOYO_SPIN_HOLD              0.30f   /* fire held this long after the throw: it spins round him instead */
#define YOYO_SPIN_MAX_TIME          3.0f
#define YOYO_SPIN_RADIUS_PX         26.0f
#define YOYO_SPIN_SPEED             11.0f   /* rad/s */
#define YOYO_COOLDOWN               0.30f
#define YOYO_PICKUP_FROM_END_COLS   (WORKSHOP_EXIT_COLS + 20)
/* Toy-chute warps (world/warp.h): a pipe he stands on and presses Down at; it drops him out of another pipe farther along (a skip), in a spray of coins. */
#define MAX_WARPS                   8
#define WARP_PIPE_COLS              2
#define WARP_PIPE_ROWS              2
#define WARP_AIR_ROWS               5       /* open air over a pipe's spot (and the tile each side of it) */
#define WARP_SKIP_MIN_COLS          28      /* the exit pipe stands this many columns on from the entry... */
#define WARP_SKIP_MAX_COLS          52
#define WARP_GAP_MIN_COLS           34      /* ...and the next entry no sooner than this after an exit */
#define WARP_FIRST_MARGIN_COLS      12      /* the first entry is this far past the start of the alley... */
#define WARP_BEFORE_HALL_COLS       16      /* ...and no exit is closer than this to the hall */
#define WARP_COINS                  6       /* coins that spray out of the exit pipe */
#define WARP_GLOW_TIME              0.7f    /* seconds a pipe's mouth glows after it was used */
#define WARP_MOUTH_SLACK_PX         3.0f    /* he must stand this far in from each end of the pipe's top to drop in */
/* Rotating gear platforms (world/mover.h, MOVER_GEAR): a big brass gear turns on the wall and a plank hangs off its rim, circling. */
#define MOVER_GEAR_COLS             3       /* the plank is this wide (tiles) */
#define MOVER_GEAR_PERIOD           11.0f   /* seconds for a turn */
#define MOVER_GEAR_RADIUS_PX        40.0f   /* the plank circles this far from the gear's middle: its top at the top of the turn is one hop under the shelf beside it */
#define MOVER_GEAR_FLAT_COLS        14      /* a gear station needs a floor this wide (and open air over it) */
#define MOVER_GEAR_AIR_ROWS         9
#define MOVER_GEAR_PERCENT          60      /* of the flat runs of the loft and the boiler hall wide enough, with the loft's lifts away, that get one */
#define MOVER_GEAR_GAP_MIN_COLS     30
#define MOVER_GEAR_GAP_MAX_COLS     52
#define MOVER_GEAR_TICKS_PER_TURN   8       /* the gear clicks this many times a turn */
/* Wall gear teeth (world/cog.h): a toothed gear on the face of a wall, its teeth sweeping the foot of it. */
#define MAX_COGS                    24
#define COG_RADIUS_PX               14.0f
#define COG_TEETH                   6
#define COG_SPIN                    2.6f    /* radians a second */
#define COG_TOOTH_SIZE              5.0f    /* px: a tooth's box */
#define COG_STEP_MIN_ROWS           2       /* a wall at least this tall (a step up in the floor) carries one */
#define COG_FLAT_BEFORE_COLS        3       /* with this much flat floor before it, so that nothing else is in the way */
#define COG_PERCENT                 65      /* of the walls tall enough */
/* Tangled tinsel hanging from the ceiling (world/tinsel.h): a curtain he gets tangled in when he jumps high; it slows him like icing does. */
#define MAX_TINSELS                 24
#define TINSEL_ROWS                 9       /* it hangs this many tiles from the top: only a high jump reaches it */
#define TINSEL_COLS_MIN             3
#define TINSEL_COLS_MAX             6
#define TINSEL_TANGLE_TIME          1.5f    /* seconds he stays slowed (Player.sticky_timer) after touching it */
#define TINSEL_GAP_MIN_COLS         20
#define TINSEL_GAP_MAX_COLS         36
/* The hidden loft (world/attic.h): over the Packing Hall's gallery, closed by a hatch until all five elves are free. */
#define ATTIC_FLOOR_ROWS_UP         3       /* the loft's floor is the tile row this many from the top: its floor is 48 px under the roof of the level */
#define ATTIC_COLS                  14
#define ATTIC_OPEN_TIME             0.9f    /* the hatch takes this long to swing open */
#define ATTIC_PRESENTS              3
#define WORKSHOP_YOYO_ATTIC_COLS    2       /* the Clockwork Yo-Yo's gift box stands this many columns in from the loft's hatch: clear of the ladder, the stash of presents and the chute */
#define ATTIC_EXIT_FROM_HALL_COLS   26      /* the loft's chute comes out this far past the hall */
/* The machinery winding down at the end of the stage (presentation/wind_down.h). */
#define WORKSHOP_WIND_DOWN_SECONDS  2.4f

/* ---- The USB controller (core/padmap.h) -------------------------------- */
/* How far a stick axis (-32768..32767) must be pushed to count as a direction. The cheap pads that are all
 * digital rest at a few hundred off centre (this one: about 130), a real stick drifts; half travel is firm
 * enough for both and still reached by a thumb on a stiff spring. */
#define PAD_AXIS_THRESHOLD          16000

#define PASS_BRANCH_ROWS_UP         2       /* a dead tree's one-way branch: this many rows over the floor (a hop, then stand on it)... */
#define PASS_BRANCH_COLS            3
#define PASS_BRANCH_GAP_MIN_COLS    38
#define PASS_BRANCH_GAP_MAX_COLS    64
#define PASS_SLED_COLS              2
#define PASS_WARP_END_COLS          24
#define PASS_SPIKE_START_COLS       30
/* ===== Blizzard Pass (stage 7, 2026-12-14): a mountain pass at midnight, a headwind, rolling snowballs and a skeleton garrison ===== */
/* Where its parts stand, as shares of the level (world/level_pass.h): the Moonlit Approach, Bone Ravine, the Avalanche Slope, the Frozen Graveyard (a flat laid in once), the Summit Ridge, the last stretch. */
#define PASS_RAVINE_FROM_SHARE      0.22f
#define PASS_SLOPE_FROM_SHARE       0.42f
#define PASS_GRAVEYARD_FROM_SHARE   0.64f
#define PASS_EXIT_COLS              26      /* the last flat run to the pole: the wind dies here */
#define PASS_GRAVEYARD_COLS         46      /* the graveyard's flat floor (the optional route runs over it) */
#define PASS_GRAVEYARD_EDGE_COLS    5       /* the route's ice walls stand this far in from each end of the flat */
#define PASS_GRAVEYARD_ROUTE_ROWS   4       /* the route's shelf hangs this many rows over the floor (an ice wall up to it at each end) */
#define PASS_GRAVEYARD_PRESENTS     3       /* frost-covered gift boxes standing on the route */
#define PASS_TRAVELERS              5       /* frozen travelers on the route: freeing every one rains coins (the extra life of the brief; there are no lives here) */
#define PASS_SLOPE_COLS             96      /* the Avalanche Slope: down to the valley, a flat, and up again (laid in once) */
#define PASS_SLOPE_STEP_COLS        7       /* each step of the descent and the climb is this long */
#define PASS_SLOPE_VALLEY_COLS      26
#define PASS_STAFF_FROM_END_COLS    8       /* the Winter Staff is planted this far before the end of the approach */
/* Crevasses: a wide cut in the floor (wider than any jump) crossed by a rope bridge, ice floes or crumbling ledges. */
#define PASS_CREVASSE_MIN_COLS      7
#define PASS_CREVASSE_MAX_COLS      11
#define PASS_WIND_JUMP_LOSS_COLS    1       /* the headwind costs a jump about this many columns: no pit or slab gap is as wide as the plain jump limit (level_limit_pit_cols) */
#define PASS_FLOE_COLS              2       /* a floe is this wide... */
#define PASS_FLOE_GAP_MIN_COLS      2       /* ...with gaps of this many (a jump) */
#define PASS_FLOE_GAP_MAX_COLS      3
#define PASS_LEDGE_COLS             2       /* a crumbling ledge is this wide (a walk of 0.4 s, inside CRUMBLE_SECONDS even against the wind), with gaps of two between */
#define PASS_LEDGE_GAP_COLS         2
#define CRUMBLE_SECONDS             0.6f    /* a crumbling ice ledge goes this long after the first step on it (the lake's thin ice takes 5 s) */
/* Wind (world/wind.h): a headwind that always blows him back, and gusts that come on a cycle. Pushes are px/s against his own 100: a gust never stops him (only slows) */
#define WIND_BASE_PX                16.0f   /* the steady headwind */
#define WIND_GUST_PX                46.0f   /* what a gust adds at its peak: 62 in all, he still makes 38 px/s going right */
#define WIND_GUST_PERIOD            9.0f    /* seconds between gusts... */
#define WIND_GUST_JITTER            2.4f    /* ...each up to this much early or late (of a hash of its number: never the same twice) */
#define WIND_GUST_WARN_TIME         2.0f    /* snow streaks and a rising howl this long before the push builds */
#define WIND_GUST_RISE_TIME         1.0f    /* the push builds over this... */
#define WIND_GUST_HOLD_TIME         1.0f    /* ...holds at the peak for about a second... */
#define WIND_GUST_FALL_TIME         1.4f    /* ...and eases off over this */
#define WIND_SHELTER_LEE_COLS       3       /* the calm behind a rock, an ice wall or a headstone reaches this far to its lee (the left: the wind blows from the right) */
#define MAX_SHELTERS                64
#define MAX_PASS_CREVASSES          96      /* crevasses a pass records (each is calmed of gusts: the gorge shelters the crossing) */
#define PASS_LULL_RUNUP_COLS        4       /* the gusts stay out of a crevasse and this far before it (the run-up)... */
#define PASS_LULL_LANDING_COLS      3       /* ...and this far after it (the landing): a jump is never made against the peak of a gust */
#define WIND_AIR_SHARE_PERCENT      100     /* what share of the push drifts him in the air (the same) */
#define WIND_FAR_EDGE_COLS          36      /* the wind fades out over the last of these columns before the pole */
/* Giant snowballs (world/avalanche.h): they roll in from the right along the ground, with a warning. */
#define MAX_SNOWBALLS               6
#define SNOWBALL_RADIUS_PX          15.0f
#define AVALANCHE_SPEED              88.0f   /* px/s leftward */
#define SNOWBALL_WARN_TIME          1.8f    /* rumble, a shaking slope and a shadow at the edge, before it appears */
#define SNOWBALL_GAP_MIN            4.5f    /* seconds between balls on the slope... */
#define SNOWBALL_GAP_MAX            9.0f
#define SNOWBALL_RIDGE_GAP_MIN      2.2f    /* ...and on the summit ridge: back to back */
#define SNOWBALL_RIDGE_GAP_MAX      4.0f
#define SNOWBALL_SPAWN_MARGIN_PX    24.0f   /* it enters this far past the right edge of the screen */
#define AVALANCHE_BURST_TIME         0.5f    /* a ball that breaks on a wall falls apart over this */
#define SNOWBALL_CLIMB_PX           16.0f   /* a step this high it rolls over; higher it bursts (unless a sled launches it) */
#define SLED_KICK                   320.0f  /* upward speed a sled gives a ball rolling off it */
#define SNOWBALL_BONES_ONE_IN       2       /* half of them carry skulls and bones */
#define SNOWBALL_SHAKE_PX           2.0f    /* how far the screen shakes during the warning */
#define SNOWBALL_BUMP_DIST          2       /* touching one throws him back like a blow (player_bump), twice over */
/* Skeletons (npc/wanderer.h, swordsman.h, archer.h). Wind speeds a skeleton that walks with it and slows one that walks into it by this share of its push. */
#define SKELETON_WIND_SHARE         0.32f
#define SKELETON_REVIVE_TIME        3.0f    /* a struck skeleton BREAKS into its bones where it stands, the pieces fall nearby, and it is back on its feet after this long (the user, 2026-12-14: they never leave the screen) */
#define SKELETON_REASSEMBLE_TIME    0.8f    /* ...the last part of it spent putting itself together again: the pieces fly back to their places (harmless and untouchable until the end) */
#define MAX_WANDERERS               64
#define WANDERER_WIDTH              15.0f   /* the skeletons are 40% bigger (the user, 2026-12-14): about 30 px for Bernie's 22 */
#define WANDERER_HEIGHT             34.0f
#define WANDERER_SPEED              26.0f
#define WANDERER_ACCEL              160.0f
#define WANDERER_NOTICE_PX          110.0f  /* it walks at him from this far, and shuffles about its post when he is further */
#define WANDERER_PATROL_PX          40.0f
#define WANDERER_RISE_RANGE_PX      60.0f   /* a pile of bones that holds one rises when he comes this near */
#define WANDERER_RISE_TIME          0.8f
#define WANDERER_PILE_PERCENT       45      /* of the wanderers lie in a pile of bones to begin with (rolled once, at spawn) */
#define WANDERER_GAP_MIN_COLS       11
#define WANDERER_GAP_MAX_COLS       19
#define WANDERER_STEP_PX            8.0f
#define WANDERER_AIR_ROWS           3       /* clear air over where one stands (it is 34 px tall) */
#define WANDERER_START_MARGIN_COLS  18      /* the first ones are already in sight when the approach begins, a little way off */
#define WANDERER_END_MARGIN_COLS    6
#define MAX_SWORDSMEN               48
#define SWORDSMAN_WIDTH             16.0f
#define SWORDSMAN_HEIGHT            37.0f
#define SWORDSMAN_SPEED             23.0f
#define SWORDSMAN_ACCEL             170.0f
#define SWORDSMAN_NOTICE_PX         120.0f
#define SWORDSMAN_STRIKE_RANGE_PX   34.0f   /* near enough to him and it raises the sword... */
#define SWORDSMAN_TELEGRAPH_TIME    0.5f    /* ...for this long (the outline pulses)... */
#define SWORDSMAN_LUNGE_TIME        0.18f   /* ...then lunges, for this long... */
#define SWORDSMAN_LUNGE_SPEED       150.0f  /* ...at this speed (a short way: about 27 px)... */
#define SWORDSMAN_RECOVER_TIME      0.7f    /* ...and is open to a blow, and slow, for this long after */
#define SWORDSMAN_BLADE_REACH_PX    20.0f   /* the blade reaches this far past its body during a lunge */
#define SWORDSMAN_GAP_MIN_COLS      24
#define SWORDSMAN_GAP_MAX_COLS      40
#define SWORDSMAN_AIR_ROWS          3       /* clear air over where one stands (it is 37 px tall) */
#define SWORDSMAN_START_MARGIN_COLS 60
#define SWORDSMAN_END_MARGIN_COLS   6
#define MAX_ARCHERS                 40
#define ARCHER_WIDTH                15.0f
#define ARCHER_HEIGHT               36.0f
#define ARCHER_RANGE_PX             190.0f
#define ARCHER_RANGE_UP_PX          100.0f
#define ARCHER_RANGE_DOWN_PX        70.0f
#define ARCHER_DRAW_TIME            0.5f    /* the eye sockets glow this long before the shot */
#define ARCHER_GAP                  2.8f    /* seconds between shots: its own, +-ARCHER_GAP_SPREAD_PERCENT, rolled once at spawn */
#define ARCHER_GAP_SPREAD_PERCENT   20
#define ARCHER_FIRST_DELAY          0.9f
#define ARCHER_RECOIL_TIME          0.35f
#define ARCHER_GAP_MIN_COLS         26
#define ARCHER_GAP_MAX_COLS         44
#define ARCHER_START_MARGIN_COLS    120     /* archers begin with the ravine */
#define ARCHER_END_MARGIN_COLS      8
#define ARCHER_PERCH_COLS           3
#define ARCHER_AIR_ROWS             3
#define MAX_ARROWS                  24
#define ARROW_SPEED                 135.0f
#define ARROW_GRAVITY               48.0f
#define ARROW_WIND_PULL             1.0f    /* px/s of sideways speed gained each second per px/s of wind (so a gust bends a shot by a few tiles) */
#define ARROW_LENGTH_PX             11.0f
#define ARROW_STICK_TIME            4.0f    /* an arrow that misses stays stuck in the snow this long (scenery) */
#define ARROW_MAX_AGE               4.0f
#define MAX_STUCK_ARROWS            24
#define MAX_PASS_LEDGES             48
#define PASS_LEDGE_ROWS_UP          5       /* a rocky ledge for an archer stands this many rows over the floor, with an ice wall up to it */
#define PASS_LEDGE_MIN_COLS         5
#define PASS_LEDGE_MAX_COLS         8
#define PASS_LEDGE_GAP_MIN_COLS     30
#define PASS_LEDGE_GAP_MAX_COLS     52
/* The Winter Staff (items/bell_staff.h). It fills the lantern's slot: Shift, Ctrl or Alt rings it; a ring held for BELL_CHARGE_TIME is the charged one. */
#define BELL_CHARGE_TIME            1.0f
#define BELL_RING_RANGE_PX          148.0f  /* how far the ring spreads before it is spent (doubled 2026-12-14, the user: "travel farther")... */
#define BELL_RING_SPEED             345.0f  /* (1.5x the speed, so it is there a third later, not twice as late) */
#define BELL_CHARGED_RANGE_PX       276.0f  /* ...and the charged one: larger, slower */
#define BELL_CHARGED_SPEED          225.0f
#define BELL_ARC_RISE               0.85f   /* the ring covers this much height (each way) per px it has spread: a wide arc */
#define BELL_ARC_MIN_PX             10.0f
#define BELL_BARRIER_HALF_PX        3.0f    /* the ring is stopped by a wall: solid at his fist's height (this far above and below it)... */
#define BELL_BARRIER_RISE_PX        16.0f   /* ...AND again this much higher, so a wall two tiles tall stops it but a one-tile step of the ground does not (the user, 2026-12-14: the waves do not go through barriers; but a ring that died on every bump "stopped midway and nothing came out") */
#define BELL_COOLDOWN               5.0f    /* the staff rings at most once every 5 seconds (the user, 2026-12-14) */
#define BELL_CALM_RADIUS_PX         58.0f   /* the calm bubble round him (it goes where he goes): no wind inside, and no arrow gets through it */
#define BELL_CALM_TIME              1.4f
#define BELL_CHARGED_CALM_TIME      2.6f
/* Icicle clusters (world/icicle.h): under the overhangs; some drop as he passes. */
#define MAX_ICICLES                 64
#define ICICLE_WIDTH_PX             10.0f
#define ICICLE_LENGTH_PX            12.0f
#define ICICLE_DROP_PERCENT         45      /* of the clusters fall when he passes (rolled once, at spawn) */
#define ICICLE_TRIGGER_PX           26.0f   /* he sets one off from this far to either side */
#define ICICLE_SHAKE_TIME           0.45f
#define ICICLE_FALL_GRAVITY         900.0f
#define ICICLE_GAP_MIN_COLS         9
#define ICICLE_GAP_MAX_COLS         18
#define ICICLE_MIN_ROWS_UP          4       /* hung under a brick this many rows over the floor: a standing Bernie never touches one, a jump does */
/* Deep snow drifts (world/drift.h) */
#define MAX_DRIFTS                  64
#define DRIFT_SPEED_PERCENT         52      /* his pace in a drift */
#define DRIFT_MIN_COLS              4
#define DRIFT_MAX_COLS              8
#define DRIFT_RUNUP_COLS            5       /* the floor after a drift is level for this many columns: no jump starts from wading speed */
#define DRIFT_GAP_MIN_COLS          16
#define DRIFT_GAP_MAX_COLS          30
/* Props: what is scattered on the pass (world/pass_props.h) */
#define MAX_PASS_PROPS              640
#define PASS_PROP_FIRST_COLS        6
/* The ending: the clouds part and the wind dies (presentation) */
#define PASS_CALM_FROM_END_COLS     60

/* ===== Glacier Slide (world/sledge.h, world/slide_course.h, world/game_slide.h) =====
 * One world scale: 1 tile = 1 m = 16 px, g = 9.81 m/s^2 (the user's brief, 2026-12-18). The brief's dial: if it plays too fast scale every
 * velocity by s and gravity by s^2 and every trajectory keeps its shape: SLIDE_SPEED_SCALE is s (it multiplies gravity by s^2, the hop's speed
 * by s and the rest follows: terminal speeds are s times the brief's, the ramps' ranges and apexes unchanged). */
#define SLIDE_MAP_COLS              64      /* the level's tile map is a stub: the run is not made of tiles (slide_course.h) */
#define SLIDE_PX_PER_M              16.0f
#define SLIDE_GRAVITY_M             9.81f
#define SLIDE_SPEED_SCALE           1.0f
#define SLIDE_FRICTION              0.05f   /* mu on packed snow */
#define SLIDE_DRAG                  0.02f   /* k per metre: a = g(sin - mu cos) - k v^2 */
#define SLIDE_ICE_FRICTION          0.012f  /* a blue ice patch: it cuts the friction... */
#define SLIDE_ICE_DRAG              0.018f  /* ...and a touch of the drag, so it speeds him up */
#define SLIDE_POWDER_FRICTION       0.16f   /* soft powder slows him slightly */
#define SLIDE_POWDER_DRAG           0.032f
#define SLIDE_CHUTE_FRICTION        0.01f   /* the final chute: a steep sheet of packed ice (about 25 m/s at 55 degrees) */
#define SLIDE_CHUTE_DRAG            0.013f
#define SLIDE_DISPLAY_SLOPE         0.5f    /* what is DRAWN is gentler than what is simulated: tan(shown) = this * tan(real), so the course ahead stays on a 224 px screen (a 55 degree slope drawn true would show only ~9 m of it) */
#define SLIDE_HOP_SPEED_M           4.0f    /* m/s perpendicular to the slope */
#define SLIDE_HOP_MARGIN            1.25f   /* an obstacle is authored at most 1/1.25 of the local hop's height: a well timed hop clears it with 25% to spare */
#define SLIDE_COURSE_M              3400.0f /* arc length of the run, start to finish pole */
#define SLIDE_RUNOUT_M              44.0f   /* slope that goes on past the finish pole, for the sledge to slide off on */
#define SLIDE_STEP_PX               2       /* the ground is sampled every this many px */
#define SLIDE_MAX_SAMPLES           32000
#define SLIDE_START_PX              96.0f   /* where the sledge starts along the ground */
#define SLIDE_MIN_SPEED_M           1.5f
/* The sections, as shares of the course's arc length (the brief's times 20 / 35 / 40 / 40 / 35 / 40 s of 210) */
#define SLIDE_PINE_FROM             0.095f
#define SLIDE_ICEFALL_FROM          0.262f
#define SLIDE_ALLEY_FROM            0.452f
#define SLIDE_BOULDERS_FROM         0.642f
#define SLIDE_AVALANCHE_FROM        0.809f
#define SLIDE_CHUTE_FROM            0.905f  /* the last stretch is the packed-ice chute */
/* The ramps */
#define SLIDE_RAMP_SITES            6
#define SLIDE_RAMP_MIN_PICKS        3
#define SLIDE_RAMP_MAX_PICKS        5
#define SLIDE_RAMP_MIN_APART_M      330.0f
#define SLIDE_RAMP_BENCH_M          6.0f    /* the flattened bench... */
#define SLIDE_RAMP_KICKER_M         7.0f    /* ...and the curved kicker after it */
#define SLIDE_RAMP_BENCH_ANGLE      4.0f    /* degrees the bench still falls at its end */
#define SLIDE_RAMP_LAND_LOWER       1.08f   /* the catch slope meets the path this much later than the same height as the lip (a little lower) */
#define SLIDE_RAMP_CATCH_SLOPE      0.07f   /* the crevasse's far lip rises to the flight's path at this slope (about 4 degrees), not flat */
#define SLIDE_RAMP_EASE_M           16.0f   /* the catch slope eases to the slope again over this length */
#define SLIDE_RAMP_BANNER_LEAD_M    52.0f   /* the banner and the sparkling trail stand this far before the bench */
#define SLIDE_RAMP_CLEAR_AFTER_M    46.0f   /* nothing stands this far past the catch slope's tangent point */
#define SLIDE_RAMP_WINDOW_M         150.0f  /* the most arc a module takes from its start (bench to the end of the ease) */
#define SLIDE_CREVASSE_MIN_PX       40.0f   /* how deep the crevasse is under the flight: 40 px plus... */
#define SLIDE_CREVASSE_PER_APEX     0.55f   /* ...this share of the apex */
#define SLIDE_CREVASSE_MAX_PX       150.0f
#define SLIDE_LAUNCH_EASE           9.0f    /* m/s^2: the bench brings him to the kicker's design speed (no drag on it) */
/* Hit and landing */
#define SLIDE_LAND_CLEAN_DEG        10.0f   /* a landing within this of the slope's angle is clean */
#define SLIDE_LAND_ROUGH_DEG        24.0f   /* up to this a bump; beyond it a hard one */
#define SLIDE_HIT_SPEED_STONE       0.80f   /* what a blow leaves of his speed */
#define SLIDE_HIT_SPEED_ROCK        0.58f
#define SLIDE_HIT_SPEED_ICE         0.68f
#define SLIDE_HIT_SPEED_SNOWMAN     0.66f
#define SLIDE_HIT_TIME              0.55f   /* the reaction lasts this long... */
#define SLIDE_INVULNERABLE_TIME     1.1f    /* ...and nothing hurts him again for this long */
#define SLIDE_HIT_POP_M             2.6f    /* m/s: a blow throws him up a little */
#define SLIDE_LAND_ROUGH_SPEED      0.90f
#define SLIDE_LAND_HARD_SPEED       0.78f
#define SLIDE_LAND_SQUASH_TIME      0.28f   /* the landing's compression */
/* The sledge's body, for the obstacles */
#define SLIDE_SLEDGE_HALF_M         1.0f
#define SLIDE_SLEDGE_LIFT_M         0.35f   /* the underside of the riders stands this high over the runners: low obstacles touch only the runners */
/* Obstacles (metres along the slope, heights vertical) */
#define SLIDE_STONE_H_M             0.4f
#define SLIDE_ROCK_MIN_H_M          0.8f
#define SLIDE_ROCK_MAX_H_M          1.4f
#define SLIDE_ICE_H_M               0.8f
#define SLIDE_SNOWMAN_H_M           1.75f
#define SLIDE_SNOWMAN_W_M           1.1f
#define SLIDE_MAX_OBSTACLES         768
#define SLIDE_MAX_COINS             900
#define SLIDE_MAX_PROPS             1400
#define SLIDE_MAX_ZONES             48
#define SLIDE_MAX_RAMPS             8
#define SLIDE_START_CLEAR_M         60.0f   /* nothing in the first metres: he is getting going */
#define SLIDE_END_CLEAR_M           70.0f   /* ...nor in the last before the pole */
#define SLIDE_DENSITY_PERCENT       100     /* the base: what the stage's difficulty scales */
/* Snowballs: Bernie throws them forward, over the sledge's own speed */
#define SLIDE_BALL_SPEED_M          14.0f   /* m/s added to the sledge's own along the slope */
#define SLIDE_BALL_LIFT_M           0.8f    /* it leaves his hand this far over the snow... */
#define SLIDE_BALL_UP_M             3.0f    /* ...with this much speed away from it, a lob */
#define SLIDE_BALL_COOLDOWN         0.36f
#define SLIDE_MAX_BALLS             6
/* The avalanche: scripted on his progress, so the near miss reads the same on every run */
#define SLIDE_AVALANCHE_GAP_FAR_S   1.7f    /* seconds behind its solid body when the rumble gives way to the wall... */
#define SLIDE_AVALANCHE_GAP_NEAR_S  0.5f    /* ...closing to this by the chute (the brief: "1 to 2 seconds behind"; its billows reach SLIDE_AVALANCHE_PLUME_PX further ahead, so the wall can be seen on the left of the screen) */
#define SLIDE_AVALANCHE_CRASH_LEAD  0.35f   /* seconds after the landing of the last ramp that the wall reaches its lip */
#define SLIDE_AVALANCHE_RISE_M      90.0f   /* before the last ramp the wall falls this far back (it will crash into the ramp just after he lands)... */
#define SLIDE_AVALANCHE_DECAY_M     55.0f   /* ...and closes the gap again over this much after the landing */
#define SLIDE_AVALANCHE_AFTER_M     44.0f   /* past the pole it overtakes the camera's stand over this much ground */
#define SLIDE_AVALANCHE_DUST_S      7.0f    /* the rumble's haze fills in over this long */
#define SLIDE_AVALANCHE_LEAD_PX     30.0f   /* the camera lets him stand this much further in from the left once the wall is coming, so it can be seen */
#define SLIDE_AVALANCHE_PLUME_PX    170.0f  /* the billows and dust ahead of the wall's body */
#define SLIDE_AVALANCHE_WALL_PX     96.0f
/* The camera */
#define SLIDE_LEAD_PERCENT          27      /* the sledge stands this far in from the left edge of the screen... */
#define SLIDE_LEAD_MIN_PX           52.0f   /* (never closer than this on a narrow screen) */
#define SLIDE_LEAD_AIR_PX           64.0f   /* and the camera looks this much further ahead at the top of a flight */
#define SLIDE_SCREEN_Y_PERCENT      34      /* the sledge stands this far down the screen... */
#define SLIDE_CAM_FOLLOW            7.0f    /* how fast the camera's height catches up (per second) */
#define SLIDE_CAM_PULL_BACK         0.55f   /* at the top of a flight the camera drops toward the ground below by this share */
#define SLIDE_FINISH_HOLD_PX        140.0f  /* once past the pole the camera stays where the pole shows, and the sledge slides on out of the screen */
/* The sledge's tilt follows the ground, or its path in the air, with a little lag */
#define SLIDE_TILT_FOLLOW           12.0f
/* Pickups */
#define SLIDE_COIN_RADIUS_PX        15.0f
#define SLIDE_GIFT_COINS            6
#define SLIDE_COIN_TRAIL_GAP_M      1.7f
#define SLIDE_MAX_FX                8       /* events a tick */
/* Scenery */
#define SLIDE_PINE_GAP_MIN_M        7.0f
#define SLIDE_PINE_GAP_MAX_M        26.0f
#define SLIDE_PINE_FACE_MIN         0.15f   /* a pine stands this far up the far hillside's face (0 = at the run's line, 1 = on its top edge)... */
#define SLIDE_PINE_FACE_MAX         0.85f   /* ...to this: always in the snow, never above it (the user, 2026-12-19: nothing floats) */
#define SLIDE_RIDER_LEAN            0.35f   /* the riders' bodies lean with the slope by this share of the legs' turn (the legs lie along the board; the body sits up, as in every other stage) */
#define SLIDE_RIDER_LEAN_MAX_DEG    12      /* ...and never by more than this many degrees */

/* ===== Icebound Wreck (stage 9, 2026-12-18): a pirate galleon frozen into a bay at a crooked angle; a list that slides him left, rolling barrels and cannon, a ghost crew, the Ghost Bow ===== */
/* Where its parts stand, as shares of the level (world/level_wreck.h): the Frozen Bay, the gangway and the Listing Deck, the Rigging (with the Flooded Hold laid in under it), the Captain's Stern, the last stretch to the pole. */
#define WRECK_DECK_FROM_SHARE       0.16f
#define WRECK_RIGGING_FROM_SHARE    0.40f
#define WRECK_STERN_FROM_SHARE      0.76f
#define WRECK_EXIT_COLS             26      /* the last flat run to the pole */
#define WRECK_DECK_ELEVATION        2       /* the main deck stands this many rows over the bay's ice: a gangway of two steps climbs to it */
#define WRECK_LID_ELEVATION         3       /* the rigging's deck (the hold's lid) stands this high */
#define WRECK_GANGWAY_STEP_COLS     3
#define WRECK_HOLD_COLS             104     /* the Flooded Hold under the rigging's deck (laid in once) */
#define WRECK_HOLD_FROM_SHARE       0.44f
#define WRECK_HOLD_EDGE_COLS        8       /* the lid is whole this far in from each end of the hold */
#define WRECK_HOLD_SPAN_MIN_COLS    9       /* the lid between two hatches is this long at the least... */
#define WRECK_HOLD_SPAN_MAX_COLS    14      /* ...and this long at the most */
#define WRECK_HATCH_COLS            3       /* a hatch in the lid: three columns open (a jump with the list against him), a pool of one under the middle, a plate at each side */
#define WRECK_POOL_COLS             1
#define WRECK_DECKHANDS             5       /* trapped elf deckhands in cargo nets in the hold: freeing every one rains coins (the brief's extra life; there are no lives here) */
#define WRECK_CHESTS_PER_SPAN       1       /* a treasure chest (a present) on the hold's floor in every span */
/* The list: the deck tilts to the left, so everything on it slides that way (a target-velocity offset, like the wind). */
#define MAX_LISTING_ZONES           4
#define LIST_PUSH_PX                17.0f   /* px/s: on slick planks he drifts left at this pace standing still, and going right he makes 100 - this */
#define LIST_SHIFT_FACTOR           2.1f    /* a shift of the ice steepens the list by this much for a moment */
#define LIST_SHIFT_PERIOD           12.0f   /* seconds between shifts... */
#define LIST_SHIFT_JITTER           3.0f    /* ...each up to this much early or late */
#define LIST_CREAK_TIME             1.0f    /* the hull groans this long before it shifts (the warning) */
#define LIST_SHIFT_RISE_TIME        0.5f    /* the shift builds over this... */
#define LIST_SHIFT_HOLD_TIME        1.6f    /* ...holds for this... */
#define LIST_SHIFT_FALL_TIME        0.9f    /* ...and settles over this */
#define LIST_SLIDE_SHARE            0.55f   /* how much of the list a creature on ice feels (a scuttler slides, it does not skate) */
#define LIST_JUMP_LOSS_COLS         1       /* the list costs a jump about this many columns */
/* Rolling barrels, cannonballs and crates (world/barrel.h). */
#define MAX_BARRELS                 10
#define BARREL_SPEED                70.0f   /* px/s leftward, once it is rolling */
#define BARREL_ACCEL                120.0f
#define BARREL_WARN_TIME            1.4f    /* the rumble and a shadow at the right edge before one comes */
#define BARREL_GAP_MIN              3.4f    /* seconds between barrels on the deck... */
#define BARREL_GAP_MAX              6.8f
#define BARREL_SPAWN_MARGIN_PX      20.0f   /* it enters this far past the right edge of the screen */
#define BARREL_POP_TIME             0.3f
#define BARREL_SIZE_PX              12.0f   /* a cask, and a crate; a cannonball is a little smaller */
#define BARREL_BALL_SIZE_PX         9.0f
#define BARREL_JUMP_ROWS            1       /* it rolls over a step this many rows high and bursts on a wall taller than that */
#define MAX_BARREL_ZONES            3
/* Cracked ice plates and the Frozen Bay. */
#define WRECK_CRACK_SECONDS         0.6f    /* a cracked plate falls this long after the first step on it (CRUMBLE_SECONDS' number, the brief's) */
#define WRECK_PLATE_COLS            2       /* a plate or a floe is this wide */
#define WRECK_PLATE_GAP_MIN_COLS    2
#define WRECK_PLATE_GAP_MAX_COLS    3
#define WRECK_FLOE_MIN_COLS         7
#define WRECK_FLOE_MAX_COLS         11
/* Barnacle Scuttlers (npc/scuttler.h): a crab in a cannonball shell. */
#define MAX_SCUTTLERS               96
#define SCUTTLER_WIDTH              22.0f   /* a crab under an iron shell (the user, 2026-12-18: "substantially improved"): its art is 34 x 24 with the claw out in front */
#define SCUTTLER_HEIGHT             18.0f
#define SCUTTLER_SPEED              34.0f
#define SCUTTLER_PATROL_PX          46.0f
#define SCUTTLER_TUCK_TIME          0.3f    /* it tucks its legs in and rattles this long before it turns (the brief's) */
#define SCUTTLER_GAP_MIN_COLS       9
#define SCUTTLER_GAP_MAX_COLS       16
#define SCUTTLER_START_MARGIN_COLS  14
#define SCUTTLER_END_MARGIN_COLS    4
#define SCUTTLER_AIR_ROWS           2
#define SCUTTLER_STEP_PX            7.0f
#define SCUTTLER_VARIANTS           2       /* blue and pale green, rolled once at spawn */
#define SCUTTLER_RADIUS             26
#define SCUTTLER_BURY_PERCENT       30      /* the user, 2026-12-18: "in the second half of the stage, make them come out of the ground with a 30% probability": of the crabs placed in the second half (a roll of its own, fixed at spawn) */
#define SCUTTLER_AMBUSH_REACH_PX    44.0f   /* a buried crab is set off when he stands this near it, sideways... */
#define SCUTTLER_AMBUSH_LEVEL_PX    30.0f   /* ...and no more than this above or below its floor */
#define SCUTTLER_TREMBLE_TIME       0.5f    /* the snow over it heaves this long (a warning he can use)... */
#define SCUTTLER_RISE_TIME          0.22f   /* ...then it bursts out in this long */
/* Spectral Parrots (npc/parrot.h): a ghost on a yardarm, a rail or a lantern. */
#define MAX_PARROTS                 40
#define PARROT_WIDTH                18.0f   /* a bigger, hand-pixelled bird (the user, 2026-12-18): its art is 28 x 24 */
#define PARROT_HEIGHT               16.0f
#define PARROT_NOTICE_PX            150.0f
#define PARROT_SQUAWK_TIME          0.5f    /* it squawks this long, then dives (the brief's) */
#define PARROT_DIVE_TIME            0.85f
#define PARROT_RETURN_TIME          1.1f
#define PARROT_REST_TIME            2.4f
#define PARROT_DIVE_DEPTH_PX        20.0f   /* how far under a straight line the dive's arc swings */
#define PARROT_GAP_MIN_COLS         14
#define PARROT_GAP_MAX_COLS         26
#define PARROT_START_MARGIN_COLS    60
#define PARROT_END_MARGIN_COLS      4
#define PARROT_AIR_ROWS             3
#define PARROT_RADIUS               22
/* Frozen Cannoneers (npc/cannoneer.h): a gunner in ice beside a deck cannon. */
#define MAX_CANNONEERS              24
#define CANNONEER_WIDTH             44.0f   /* the gunner and the cannon (the user, 2026-12-18: bigger, "much better visually"): a gunner 36 px tall, 1.6 x Bernie */
#define CANNONEER_HEIGHT            36.0f
#define CANNONEER_RANGE_PX          230.0f
#define CANNONEER_FUSE_TIME         0.7f    /* it lights the fuse and flashes this long before it fires (the brief's) */
#define CANNONEER_GAP               3.4f    /* seconds between shots: its own, +-CANNONEER_GAP_SPREAD_PERCENT, rolled once at spawn */
#define CANNONEER_GAP_SPREAD_PERCENT 20
#define CANNONEER_HITS              2       /* it is tough: two blows */
#define CANNONEER_KNOCK_SPEED       90.0f   /* the first blow shoves it back this fast, braking at CANNONEER_KNOCK_DRAG: ~13 px, never off its deck */
#define CANNONEER_KNOCK_DRAG        300.0f
#define CANNONEER_STAGGER_TIME      0.45f
#define CANNONEER_RECOIL_PX         9.0f    /* the cannon slides back this far on the slick deck... */
#define CANNONEER_RECOIL_TIME       0.5f    /* ...and settles over this */
#define CANNONEER_GAP_MIN_COLS      30
#define CANNONEER_GAP_MAX_COLS      46
#define CANNONEER_START_MARGIN_COLS 90
#define CANNONEER_END_MARGIN_COLS   6
#define CANNONEER_FLAT_COLS         4
#define CANNONEER_AIR_ROWS          3
#define CANNONEER_RADIUS            40
#define MAX_CANNONBALLS             12
#define CANNONBALL_SPEED            150.0f
#define CANNONBALL_GRAVITY          220.0f
#define CANNONBALL_LIST_PULL        3.6f    /* the list bends its flight: a sideways pull (px/s²) of this much per px/s of the push there (about 60 px/s²: a long shot lands a tile or two to the left)... */
#define CANNONBALL_MAX_AGE          3.0f
#define CANNONBALL_SIZE_PX          8.0f
#define CANNONBALL_SPLASH_TIME      0.35f
/* The Ghost Bow (items/fire_lantern.h `bow`, items/fireball.h FIREBALL_ARROW; the user, 2026-12-18, instead of the Captain's Grappling Hook: "a bow and arrow, both with a ghostly green glow"). It fills the lantern's slot: a cast looses ONE ghost arrow
 * at a time (the fireball's one-at-a-time rule), level, BOW_ARROW_SPEED, through every creature on its line, opening any chest in its way, and it sticks (flares) in the first wall. No ammo. */
#define BOW_ARROW_SPEED             400.0f  /* px/s: faster than the lantern's flame (FIREBALL_SPEED) */
#define BOW_ARROW_W                 12.0f   /* the arrow's hit box: long and thin, its tip at the front */
#define BOW_ARROW_H                 4.0f
#define WRECK_BOW_CLEAR_COLS        7       /* no creature stands within this many columns of the bow (the user, 2026-12-18: he missed the pickup once; one beside it hid it) */
#define WRECK_BOW_FROM_END_COLS     8       /* the ship's wheel (and the bow beside it) stands this far before the rigging */
/* The ship's bell, the props, the rest of the scenery (world/wreck_props.h). */
#define MAX_WRECK_PROPS             420
#define WRECK_PROP_VARIANTS         3
#define WRECK_PROP_FIRST_COLS       6
#define WRECK_BELL_RANG_TIME        1.4f
#define WRECK_BELL_RANGE_PX         22.0f
#define MAX_WRECK_NETS              32
#define WRECK_NET_ROWS_MIN          4       /* a rope net up to a yardarm is this many rows tall at the least... */
#define WRECK_NET_ROWS_MAX          5
#define WRECK_YARDARM_COLS_MIN      6
#define WRECK_YARDARM_COLS_MAX      9
#define WRECK_HOIST_BODY_PX         10      /* how far a hoist's crate hangs under the planks he stands on: at the bottom of its travel the crate's bottom rests ON the floor, not in it (the user, 2026-12-19) */
#define WRECK_RIGGING_GAP_MIN_COLS  34
#define WRECK_RIGGING_GAP_MAX_COLS  54
#define WRECK_LIFT_GAP_MIN_COLS     50
#define WRECK_LIFT_GAP_MAX_COLS     80
#define WRECK_WARP_END_COLS         24
#define WRECK_SPIKE_START_COLS      30
#define MAX_WRECK_SPANS             16      /* stretches of the hold's lid between its hatches */
#define MAX_WRECK_GAPS              96      /* gaps in the floor a level records (the water gaps of the bay, the hatches): rings hang over the wide ones */
#define WRECK_CHEST_GAP_MIN_COLS    26      /* a treasure chest (gift box) stands in an iced corner this often */
#define WRECK_CHEST_GAP_MAX_COLS    46
#define WRECK_STERN_BARREL_COLS     70      /* the rolling cargo comes down the first of the stern */

/* ---- Abandoned Mine (stage 8, the user's brief of 2026-12-18; world/mine.h, level_mine.h) ---------------------------------------------------------------------------------- */
/* Where its parts begin, as shares of the level, and how long each is (columns). */
#define MAX_MINE_LAMPS              96
#define MINE_LAMP_GAP_MIN_COLS      30      /* the lamps are rare: this far apart at the least... */
#define MINE_LAMP_GAP_MAX_COLS      52
#define MINE_LAMP_HANG_PX           44.0f   /* every lamp hangs from the roof on a chain (the user, 2026-12-18: "all lamps hanging from the ceiling"): its flame is this high over the floor, so its pool reaches the ground... */
#define MINE_LAMP_MIN_DROP_PX       22.0f   /* ...but never closer to the roof than this (where the floor climbs to the surface) */
#define MINE_LIGHT_RADIUS_PX        50.0f   /* how far Bernie sees without the torch: the edge of his light (a dithered falloff; the middle MINE_LIGHT_CORE of it is bright) */
#define MINE_TORCH_LIGHT_RADIUS_PX  92.0f   /* ...and once he has pulled the Miner's Torch free, for the rest of the stage ("noticeably larger") */
#define MINE_LIGHT_CORE             0.42f   /* the share of a light's radius that is full strength */
#define MINE_LIGHT_GROW_PX_PER_S    70.0f   /* the radius grows toward its target this fast when he takes the torch (a pulse, not a cut) */
#define MINE_LAMP_RADIUS_PX         46.0f
#define MINE_HEADLAMP_RADIUS_PX     58.0f   /* the cart's headlamp: a pool this big, centred MINE_HEADLAMP_AHEAD_PX in front of him */
#define MINE_HEADLAMP_AHEAD_PX      64.0f
#define MINE_FLAME_LIGHT_RADIUS_PX  40.0f   /* a fireball, and each patch of burning ground */
#define MINE_CLAIRE_LIGHT_RADIUS_PX 28.0f   /* his sister, who is small, but not in the dark */
#define MAX_MINE_LIGHTS             40
/* The Miner's Torch (items/fireball.h's torch kinds, the lantern's slot): a tap lobs a ball of flame that lands and burns on the ground; a hold of TORCH_CHARGE_TIME sends a long bright stream along the tunnel. Unlimited. */
#define TORCH_CHARGE_TIME           1.0f    /* held this long and let go: the flame stream */
#define TORCH_COOLDOWN              0.45f   /* the shortest gap between two throws (a burning patch does not stop the next one) */
#define TORCH_BALL_SPEED            118.0f  /* px/s along... */
#define TORCH_BALL_RISE             112.0f  /* ...and up at first: it flies an arc... */
#define TORCH_BALL_GRAVITY          430.0f  /* ...and comes down on the ground (about 4 tiles on) */
#define TORCH_BURN_TIME             2.8f    /* it burns where it landed this long (it lights the ground round it and burns what stands in it) */
#define TORCH_BURN_W                26.0f
#define TORCH_BURN_H                10.0f
#define TORCH_STREAM_LEN_PX         118.0f  /* the stream: a jet of fire this long from his fist, level... */
#define TORCH_STREAM_H_PX           16.0f
#define TORCH_STREAM_TIME           0.55f   /* ...for this long */
#define TORCH_STREAM_LIGHT_PX       70.0f   /* what it lights */
/* Abandoned Mine's creatures (npc/gremlin.h, swooper.h, golem.h). */
#define MAX_GREMLINS                64
#define MAX_SWOOPERS                48
#define MAX_GOLEMS                  10
#define GREMLIN_WIDTH               12.0f   /* a small, soot-black walker: hit box */
#define GREMLIN_HEIGHT              12.0f
#define GREMLIN_PATROL_SPEED        40.0f
#define GREMLIN_ACCEL               420.0f
#define GREMLIN_PATROL_RADIUS_PX    72.0f
#define GREMLIN_STEP_PX             8.0f
#define GREMLIN_AIR_ROWS            2
#define GREMLIN_GAP_MIN_COLS        16
#define GREMLIN_GAP_MAX_COLS        28
#define GREMLIN_EYE_SEEN_PX         34.0f   /* the amber eyes show this far past his light (draw_mine_glints.c) */
#define SWOOPER_WIDTH               16.0f
#define SWOOPER_HEIGHT              12.0f
#define SWOOPER_TRIGGER_PX          64.0f   /* he passes beneath within this: it wakes */
#define SWOOPER_ALERT_TIME          0.5f    /* the eyes flash this long before the dive (a squeak says so) */
#define SWOOPER_DIVE_TIME           1.25f
#define SWOOPER_DIVE_SPAN_PX        150.0f  /* the arc runs this far across, and ends back at the roof */
#define SWOOPER_DIVE_MIN_DEPTH_PX   46.0f
#define SWOOPER_DIVE_MAX_DEPTH_PX   150.0f
#define SWOOPER_REST_TIME           1.6f    /* hanging again, it will not wake for this long */
#define SWOOPER_GAP_MIN_COLS        22
#define SWOOPER_GAP_MAX_COLS        40
#define GOLEM_WIDTH                 22.0f
#define GOLEM_HEIGHT                28.0f
#define GOLEM_SPEED                 16.0f
#define GOLEM_ACCEL                 160.0f
#define GOLEM_PATROL_RADIUS_PX      40.0f
#define GOLEM_HITS                  3       /* blows that land while its cracks pulse (the weak point) before it crumbles */
#define GOLEM_WALK_TIME             2.2f    /* walks this long between slams */
#define GOLEM_PULSE_TIME            0.9f    /* the cracks pulse brighter this long: the wind-up, and the only time a blow tells */
#define GOLEM_SLAM_TIME             0.3f    /* the fist is down; the shockwave runs along the floor */
#define GOLEM_RECOVER_TIME          0.55f
#define GOLEM_SHOCK_REACH_PX        46.0f   /* the wave runs this far each way along the floor */
#define GOLEM_SHOCK_HEIGHT_PX       8.0f
#define GOLEM_STEP_PX               12.0f
#define GOLEM_GAP_MIN_COLS          46
#define GOLEM_GAP_MAX_COLS          78
#define SWOOPER_SEEN_PX             36.0f   /* its eyes show this far past his light */
#define ROCK_SEEN_PX                30.0f   /* a stalactite's wet tip shows this far past his light */
#define GOLEM_SEEN_PX               40.0f   /* its cracks show this far past his light */
#define MINE_CREATURE_START_MARGIN_COLS 14   /* nothing stands within this many columns of the start */
/* Rockfall (world/rockfall.h): stalactites that drop as he passes beneath, cave-in zones (pebbles, then rocks on a rhythm) and boulders that roll down the cavern's ramp. */
#define MAX_ROCKS                    48
#define MAX_CAVEIN_ZONES             8
#define STALACTITE_WIDTH_PX          8.0f
#define STALACTITE_LENGTH_PX         14.0f
#define STALACTITE_DROP_PERCENT      60     /* of them fall when he passes (rolled once, at spawn) */
#define STALACTITE_TRIGGER_PX        22.0f
#define STALACTITE_SHAKE_TIME        0.6f   /* it creaks and sheds dust this long before it lets go */
#define STALACTITE_GAP_MIN_COLS      11
#define STALACTITE_GAP_MAX_COLS      20
#define ROCK_GRAVITY                 820.0f
#define ROCK_SHATTER_TIME           0.9f   /* a rock that hits the ground bursts into pieces that fly, bounce and settle this long, harmless, then are gone (a pebble: at once) (the user, 2026-12-18) */
#define CAVEIN_ZONE_MIN_COLS         9
#define CAVEIN_ZONE_MAX_COLS         14
#define CAVEIN_PERCENT_OF_TUNNELS    4      /* cave-in zones: one in every this many tunnel stretches... (at most MAX_CAVEIN_ZONES) */
#define CAVEIN_PEBBLE_TIME           1.6f   /* inside a zone, pebbles patter this long (dust and a creak: the warning)... */
#define CAVEIN_PEBBLE_GAP            0.28f
#define CAVEIN_ROCK_GAP              1.5f   /* ...then a larger rock falls this often (the rhythm) */
#define CAVEIN_ROCK_WARN             0.6f   /* each is announced by dust over its column this long before it comes down */
#define ROCK_SIZE_PX                 10.0f
#define PEBBLE_SIZE_PX               3.0f
#define BOULDER_SIZE_PX              14.0f
#define BOULDER_SPEED_PX             62.0f
#define BOULDER_GAP                  3.6f   /* a boulder is let go this often while he is on the ramp's way */
#define BOULDER_TRIGGER_PX           200.0f
#define MINE_MINER_EDGE_COLS        9       /* the five trapped miners stand this far in from the gallery's ends (the drops in are at 4 and 5 columns in) */
#define MINE_MINER_LIGHT_PX         34.0f   /* the lamp on each miner's helmet lights this far */
#define MINE_LAMP_LIGHT_POWER       0.95f   /* how hard a mine lamp's flame burns (render/draw_flame_light.h; times its own flicker, about 0.9) */
#define MINE_LAMP_BLOOM             0.30f   /* how white-hot a lamp's heart is (1 = a bare flame's): its cage must stay readable */
#define MINE_LAMP_EMBERS            2       /* sparks that climb off a lamp */
#define MINE_EXIT_LIGHT_PX          120.0f  /* the surface light round the lift cage at the pole: it lifts the dark over the whole of the way out (was 96) */
#define MINE_OPENING_COLS           9       /* the way out: an arch this many columns wide behind the pole (render/draw_mine_opening.h) */
#define MINE_SPIKE_START_COLS       40      /* the first rusted spike bed is this far from the start, and none within MINE_SPIKE_END_COLS of the exit */
#define MINE_SPIKE_END_COLS         10
#define MINE_CRUMBLE_MAX_PERCENT    8       /* of the tunnels' ground, at most this many columns are crumbling timber (the user, 2026-12-18: "fewer holes"; measured 2-6%, was 8-13%; a test pins it) */
#define MINE_CART_SPEED_SCALE       1.3f    /* the cart runs this many times his pace */
#define MINE_CRACK_EVERY            6       /* about one rock tile in this many has a hairline gold crack (fixed by its place) */
#define MINE_RAIL_FROM_SHARE        0.27f   /* the Rail Run begins at the first flat after this share of the level (Timber Tunnels are what come before) */
#define MINE_RAIL_COLS              96      /* a runaway ride: this many columns of track (the torch's bay comes after it) */
#define MINE_RAIL_BOARD_COLS        8       /* the flat where the cart waits and he climbs aboard */
#define MINE_RAIL_BAY_COLS          12      /* the bay at the end where the cart stops and the Miner's Torch hangs from its bracket */
#define MINE_GILDED_AFTER_COLS      14      /* the Gilded Cavern follows the rail run after this many columns of tunnel */
#define MINE_GILDED_ELEVATION       5       /* the Gilded Cavern's raised floor, in rows over the base: the Flooded Gallery runs under it */
#define MINE_GILDED_STEP_COLS       3       /* the ramp up to it climbs a row every 3 columns (and down again after it) */
#define MINE_GILDED_COLS            60      /* its flat span (the ramps are on top) */
#define MINE_GALLERY_ROWS           3       /* the gallery's height under the raised floor (a slab of MINE_SLAB_ROWS lies over it) */
#define MINE_SLAB_ROWS              2
#define MINE_HATCH_COLS             2       /* a drop into the gallery: a hole this wide in the slab */
#define MINE_GALLERY_EDGE_COLS      3       /* solid floor this many columns at each end of the span (the gallery's walls) */
#define MINE_SHAFT_LEAD_COLS        46      /* the Deep Shaft: tiers of scaffold climb the pit from the base to the surface; it is laid when this many columns of tunnel (and no more) would be left before it */
#define MINE_SHAFT_BANK_COLS        5       /* the near bank at the base before the pit */
#define MINE_SHAFT_TIERS            6       /* one row higher each */
#define MINE_SHAFT_TIER_COLS        3
#define MINE_SHAFT_GAP_COLS         2
#define MINE_SHAFT_TOP_ROW          5       /* the surface bank's floor row: the cage and the pole stand on it */
#define MINE_EXIT_COLS              22      /* the surface bank to the end of the level (the generator stops MINE_EXIT_COLS from the end) */

/* ---- The earthquake: Abandoned Mine's surprise (the user, 2026-12-18: "every 30 seconds, make the whole screen shake like an earthquake. make it a big one. it should interfere with Bernie's movement like a real one") ---- */
#define MINE_QUAKE_INTERVAL         30.0f   /* seconds from the start of one quake to the start of the next (the first comes this long after the level begins) */
#define QUAKE_DURATION              6.0f    /* seconds a quake lasts, builds and dies away included... */
#define QUAKE_ATTACK_TIME           1.2f    /* ...it takes this long to reach its full strength (a deep rumble first, then the floor goes)... */
#define QUAKE_RELEASE_TIME          2.0f    /* ...and this long to die away */
#define QUAKE_SHAKE_X_PX            8.0f    /* the whole picture jolts this far sideways at full strength... */
#define QUAKE_SHAKE_Y_PX            6.0f    /* ...and this far up and down */
#define QUAKE_PUSH_PX               140.0f  /* the floor throws him sideways: a target-velocity offset like the wind's (his own run is 100), swinging both ways a few times a second, out of step with the heaves */
#define QUAKE_HOP_HZ                3.0f    /* the ground heaves this many times a second... */
#define QUAKE_HOP_MIN_STRENGTH      0.45f   /* ...and above this strength each heave bounces whoever stands on it... */
#define QUAKE_HOP_SPEED_PX          75.0f   /* ...this fast upward (about 3.5 px: never a jump, enough to lose his footing and his aim) */
#define QUAKE_RUMBLE_GAP            2.4f    /* seconds between one rumble sound and the next while it lasts (each sound is a little longer) */
#define QUAKE_LAMP_SWING_PX         5.0f    /* the lamps on their chains swing this far at full strength */

/* ---- The Snow Fort (stage 11 in the list: the user's "Level: Snow Fort" brief, 2026-12-20; built, and not hooked to the end of any stage yet: they will say where) ---- */
#define FORT_COURTYARD_FROM_SHARE   0.15f   /* the Outer Ramparts end and the Gatehouse Courtyard begins at this share of the level's columns... */
#define FORT_MAZE_FROM_SHARE        0.30f   /* ...the Ice Maze Corridors are laid in once from here (a roofed run over the dungeon cells)... */
#define FORT_BATTLEMENT_FROM_SHARE  0.58f   /* ...the Battlement Run from here... */
#define FORT_KEEP_FROM_SHARE        0.80f   /* ...and the Keep Ascent from here to the pole on the roof */
#define FORT_EXIT_COLS              26      /* the last flat run to the pole (the generator stops here) */
#define FORT_LID_ELEVATION          3       /* the maze's floor, its "lid" over the dungeon, and the battlements, stand this many rows over the base */
#define FORT_STAIR_STEP_COLS        3       /* a stair of one row is this wide (up into the maze, down into the inner ward) */
#define FORT_MAZE_COLS              104     /* the Ice Maze Corridors: the roofed run laid in once */
#define FORT_MAZE_EDGE_COLS         8       /* the lid is whole this far in from each end of the maze */
#define FORT_MAZE_SPAN_MIN_COLS     9       /* the lid between two hatches is this long at the least... */
#define FORT_MAZE_SPAN_MAX_COLS     14      /* ...and this long at the most */
#define FORT_HATCH_COLS             3       /* a hatch in the lid: three columns open onto the dungeon, a rope ladder up at its left edge */
#define FORT_ROOF_ABOVE_ROWS        5       /* the maze's roof row stands this many rows over its floor: four open rows, tight but he can jump under it */
#define MAX_FORT_SPANS              16      /* stretches of the maze's lid between its hatches */
#define FORT_KEEP_RISE_ROWS         2       /* each tier of the keep stands this many rows over the one before */
#define FORT_KEEP_TIERS             3       /* the keep has this many tiers: the roof stands FORT_KEEP_RISE_ROWS * FORT_KEEP_TIERS over the inner ward */
#define FORT_KEEP_TIER_COLS         14      /* a tier's landing is this wide before the next wall */
#define FORT_PLATE_COLS             2       /* a floe or a crumbling ledge is this wide */
#define FORT_PLATE_GAP_MIN_COLS     2
#define FORT_PLATE_GAP_MAX_COLS     3
#define FORT_MOAT_MIN_COLS          7       /* a moat is this wide at the least (more than a jump)... */
#define FORT_MOAT_MAX_COLS          11      /* ...and at the most */
#define FORT_CRUMBLE_SECONDS        0.6f    /* a crumbling ledge falls this long after the first step on it (the brief's number: CRUMBLE_SECONDS') */
#define FORT_GLAZE_MIN_COLS         5       /* the ice-glazed ramparts: a patch of slick walkway is this long at the least... */
#define FORT_GLAZE_MAX_COLS         10
#define FORT_GLAZE_PERCENT          45      /* ...and this share of the battlement run's stretches are glazed (of its walkway's columns, about this) */
#define FORT_GLAZE_GAP_MIN_COLS     4
#define FORT_GLAZE_GAP_MAX_COLS     12
#define MAX_FORT_GAPS               96      /* gaps in the floor a level records (moat gaps, tower gaps, hatches) */

/* ---- The Snow Fort's creatures (the user's brief, 2026-12-20) ---- */
/* Bucket-Helm Snowling: the basic walker. */
#define MAX_SNOWLINGS               80
#define SNOWLING_VARIANTS           3       /* scarf colour and bucket dents: rolled once at spawn */
#define SNOWLING_WIDTH              14.0f
#define SNOWLING_HEIGHT             16.0f
#define SNOWLING_RADIUS             28      /* the picture box covers the farthest pixel of the worst pose (the spoon at full thrust) + 2: border-tested */
#define SNOWLING_SPEED              34.0f   /* a stiff, determined march */
#define SNOWLING_ACCEL              260.0f
#define SNOWLING_PATROL_PX          64.0f   /* it marches this far either side of the place it began */
#define SNOWLING_STEP_PX            9.0f    /* a step: the bucket rattles once */
#define SNOWLING_PAUSE_TIME         0.7f    /* it stops at the end of its patrol and its bucket rattles, then it turns */
#define SNOWLING_JAB_TRIGGER_PX     30.0f   /* he is this close ahead of it (and level with it): it plants its feet and draws the spoon back... */
#define SNOWLING_JAB_LEVEL_PX       14.0f
#define SNOWLING_JAB_WINDUP         0.35f   /* ...for this long (the telegraph)... */
#define SNOWLING_JAB_THRUST         0.18f   /* ...then the spoon is out this long, reaching SNOWLING_JAB_REACH_PX past its front... */
#define SNOWLING_JAB_REACH_PX       12.0f
#define SNOWLING_JAB_COOLDOWN       1.2f    /* ...and it does not jab again before this */
#define SNOWLING_GAP_MIN_COLS       13
#define SNOWLING_GAP_MAX_COLS       24
#define SNOWLING_AIR_ROWS           3
#define SNOWLING_START_MARGIN_COLS  18
#define SNOWLING_END_MARGIN_COLS    14
/* Kite Scout: the flyer. */
#define MAX_KITE_SCOUTS             40
#define MAX_KITE_BOMBS              32
#define KITE_VARIANTS               3       /* the kite's patch colours */
#define KITE_WIDTH                  30.0f   /* the box: the kite over his head... */
#define KITE_HEIGHT                 30.0f   /* ...and the little soldier hung under it */
#define KITE_RADIUS                 34      /* the picture box (the tail ribbons at their longest and the rock's tilt included) + 2: border-tested */
#define KITE_SPEED                  38.0f   /* a smooth sweep */
#define KITE_SWEEP_PX               110.0f  /* it sweeps this far either side of its place */
#define KITE_ALTITUDE_PX            50.0f   /* the bottom of its box rides this far over the floor under its place (a jump's punch reaches it)... */
#define KITE_BOB_PX                 7.0f    /* ...and bobs this much */
#define KITE_ROCK_TIME              0.5f    /* it stops and rocks for this long (the brief's) before it drops a bomb */
#define KITE_DROP_GAP_MIN           2.6f    /* seconds between one bomb and the next, at the least... */
#define KITE_DROP_GAP_MAX           4.2f    /* ...and at the most (rolled again after every drop) */
#define KITE_DROP_REACH_PX          150.0f  /* it only drops when he is within this far across, and under it */
#define KITE_BOMB_SIZE              8.0f
#define KITE_BOMB_PUFF_TIME         0.4f    /* the puff of snow a burst bomb leaves lasts this long (it is harmless once it has burst) */
#define KITE_GAP_MIN_COLS           30
#define KITE_GAP_MAX_COLS           50
#define KITE_AIR_ROWS               6
#define KITE_START_MARGIN_COLS      24
#define KITE_END_MARGIN_COLS        10
/* Ice Knight: the tough, charging one. */
#define MAX_ICE_KNIGHTS             40
#define KNIGHT_WIDTH                20.0f
#define KNIGHT_HEIGHT               34.0f
#define KNIGHT_RADIUS               38      /* the picture box (the lance at full charge, the plume, the mist) + 2: border-tested */
#define KNIGHT_HITS                 2       /* tough: the first blow cracks its shield and staggers it, the second flings it */
#define KNIGHT_MARCH_SPEED          22.0f   /* its slow, imposing march about its post */
#define KNIGHT_PATROL_PX            48.0f
#define KNIGHT_SIGHT_PX             150.0f  /* he is this close (and level with it, KNIGHT_SIGHT_LEVEL_PX): it turns to him and plants its feet... */
#define KNIGHT_SIGHT_LEVEL_PX       36.0f
#define KNIGHT_WINDUP_TIME            0.7f    /* ...and lowers the shield for this long with a scraping sound (the brief's)... */
#define KNIGHT_CHARGE_SPEED         170.0f  /* ...then it charges in a long, powerful rush... */
#define KNIGHT_CHARGE_MAX_TIME          1.0f    /* ...for at the most this long (a wall or a ledge ends it sooner: it never charges off an edge)... */
#define KNIGHT_RECOVER_TIME         0.9f    /* ...and stands panting this long, harmless to nothing: still armoured, still shoves */
#define KNIGHT_STAGGER_TIME         0.5f    /* a first blow: it reels this long (no charge) */
#define KNIGHT_GAP_MIN_COLS         44
#define KNIGHT_GAP_MAX_COLS         70
#define KNIGHT_AIR_ROWS             4
#define KNIGHT_START_MARGIN_COLS    40
#define KNIGHT_END_MARGIN_COLS      12

/* ---- The Holly Shield (the Snow Fort's item) ---- */
#define SHIELD_DASH_TIME            0.22f   /* a dash (hold + a fresh press of forward) lasts this long... */
#define SHIELD_DASH_SPEED           250.0f  /* ...at this speed (px/s: a charge, about 2.3x his run)... */
#define SHIELD_DASH_COOLDOWN        0.45f   /* ...and he needs this long to recover before the next one (the brief's short recovery) */
#define SHIELD_DASH_REACH_PX        10.0f   /* the bash: the box in front of him during a dash (it flings what it meets and smashes cracked walls) */
#define SHIELD_GLANCE_TIME          0.18f   /* the spark of a glanced projectile shows this long */

#define FORT_SHIELD_FROM_STAIR_COLS 6       /* the Holly Shield's rack stands this far before the stair into the maze (or on the last flat floor before that)... */
#define FORT_SHIELD_CLEAR_COLS      8       /* ...and no creature has its post within this many columns of it */

#define FORT_SPIKE_START_COLS       60      /* the frozen stakes begin this far from the start (spikes.h) */

/* ---- Snow Fort hazards: drawbridges, portcullises, catapults, pups (world/drawbridge.h, portcullis.h, catapult.h) ---- */
#define MAX_DRAWBRIDGES             12
#define FORT_LEVER_W                14      /* a lever box: this wide and tall... */
#define FORT_LEVER_H                16
#define FORT_LEVER_BEFORE_COLS      2       /* ...and stands this far before the edge of the gap it works */
#define FORT_BRIDGE_LOWER_TIME      1.0f    /* seconds a drawbridge takes to come down once its lever is struck */
#define MAX_PORTCULLISES            12
#define PORTCULLIS_OPEN_TIME        3.5f    /* a portcullis stays up this long... */
#define PORTCULLIS_WARN_TIME        0.7f    /* ...then shudders (its chain rattles) this long... */
#define PORTCULLIS_SHUT_TIME        2.4f    /* ...and stays down this long (a lever box beside it holds it up for good) */
#define PORTCULLIS_RISE_TIME        0.55f   /* the shut bars slide up into the roof over this long (the user, 2026-12-20: "it shouldnt vanish, it should retract back up towards the ceiling") */
#define PORTCULLIS_CLEAR_PX         6.0f    /* it never drops while he is within this many px of its bars */
#define FORT_PORTCULLIS_PER_SPAN    60      /* percent of the maze's spans that have a portcullis across them */
#define MAX_CATAPULTS               10
#define CATAPULT_TERRACE_COLS       3       /* a catapult stands on a block of snow brick this wide... */
#define CATAPULT_TERRACE_ROWS       2       /* ...and this tall */
#define CATAPULT_GAP_COLS           34      /* catapults stand about this many columns apart along the battlement run and the keep (before the crowd's ramp) */
#define CATAPULT_RANGE_PX           260     /* it fires at him from this far before it (and not after he has passed)... */
#define CATAPULT_MIN_RANGE_PX       70      /* ...to this near */
#define CATAPULT_CREAK_TIME         0.8f    /* the arm creaks and a puff of snow shows this long before it lets go */
#define CATAPULT_FLIGHT_TIME        1.1f    /* the ball is in the air this long: the landing marker shows for all of it */
#define CATAPULT_GAP_MIN_S          3.2f    /* it fires again after this... */
#define CATAPULT_GAP_MAX_S          4.6f    /* ...to this many seconds (rolled at each shot) */
#define CATAPULT_BURST_RADIUS_PX    20      /* the burst where it lands shoves him inside this radius... */
#define CATAPULT_BURST_TIME         0.4f    /* ...for this long */
#define CATAPULT_BALL_SIZE          14      /* the ball's box: a big snowball (Bernie's, drawn at twice its size, 16 px) */
#define CATAPULT_BALL_FREE_TIME     0.15f   /* the ball ignores walls this long after it leaves the arm (it starts beside its own terrace) */
#define CATAPULT_WIDTH              34      /* the machine's box: this wide... */
#define CATAPULT_HEIGHT             20      /* ...and this tall */
#define FORT_PUPS                   5       /* sled-dog pups in ice-barred cells under the maze's lid (all five freed = the coin shower: lives were declined) */
#define FORT_SLIDER_COLS            3       /* a sliding ice block is this wide... */
#define FORT_SLIDER_BODY_PX         10      /* ...and its body hangs this far under the slab he stands on (the whole block, slab and body, stays inside the moat: it never touches the banks, the user 2026-12-20) */
#define FORT_SLIDER_PERIOD          6.5f    /* seconds for a there-and-back */
#define FORT_COIN_POCKETS           3       /* cracked-brick walls hide this many pockets of coins in the dungeon */

#define MAX_FORT_PROPS              420     /* the fort's scenery in one level (ground detail, wall hangings, torches) */
#define FORT_TORCH_CLEAR_COLS       7       /* a wall torch marks a calm stretch: no icicle cluster, catapult, spike row, pit or moat within this many columns of it */
#define FORT_TORCH_GAP_MIN_COLS     16
#define FORT_TORCH_GAP_MAX_COLS     26
#define FORT_GROUND_PROP_GAP_MIN    9       /* the ground detail (snowballs, shovels, buckets, sleds, sculptures) lies this many columns apart at the least... */
#define FORT_GROUND_PROP_GAP_MAX    22      /* ...and this many at the most, each kind from a stream of its own */
#define FORT_PROP_APART_COLS        3       /* no two props of the fort stand closer than this many columns (a flag never covers a lamp, a sled never lies on a bucket: the user, 2026-12-20) */
#define FORT_STANDARD_GAP_MIN_COLS  30
#define FORT_STANDARD_GAP_MAX_COLS  46
#define FORT_DUMMY_COUNT_MIN        3       /* the courtyard's training dummies... */
#define FORT_RACK_GAP_MIN_COLS      14      /* ...and its weapon racks */
#define FORT_RACK_GAP_MAX_COLS      24
#define FORT_TALLY_GAP_MIN_COLS     6       /* tally marks on the dungeon wall between its cells */
#define FORT_TALLY_GAP_MAX_COLS     11

/* ---- Reindeer Stables (stage 11, the user's brief of 2026-12-20): a timber stable at the edge of the North Pole, lantern-lit, with a barn's yard, hall, hayloft and paddock ---- */
#define STABLES_YARD_TO_SHARE       0.14f   /* the Stable Yard: the snowy courtyard, from the start to here... */
#define STABLES_HALL_TO_SHARE       0.58f   /* ...the Main Stall Hall to here (the barn's other great doors: the floor is timber, in the barn's lantern light, from the yard's end to here, the hayloft inside it)... */
#define STABLES_LOFT_FROM_SHARE     0.47f   /* ...the Hayloft Climb is laid in once, from here (its STABLES_LOFT_COLS follow, and the barn always has room for it before STABLES_HALL_TO_SHARE: tested)... */
#define STABLES_EXIT_COLS           24      /* ...and the last open run to the paddock gates and the pole (the generator stops this far from the end) */
#define STABLES_LOFT_COLS           44      /* the hayloft: a stretch of the hall's floor with a loft deck laid over it... */
#define STABLES_LOFT_ROWS           4       /* ...this many rows over the floor (a ladder climbs to it)... */
#define STABLES_LOFT_LADDER_GAP     14      /* ...with a ladder up every this many columns */
#define STABLES_LOFT_MARGIN_COLS    3       /* the deck starts and ends this far inside the stretch */
#define STABLES_LOFT_BALE_GAP_MIN   5       /* hay-bale stacks on the deck: a block one row high, this many to this many columns apart */
#define STABLES_LOFT_BALE_GAP_MAX   9
#define STABLES_PROP_FIRST_COLS     4       /* scenery starts this far from the spawn */

/* Stable Hand Brutes (npc/brute.h): a hulking stablehand with a hay hook on a chain; tough (BRUTE_HITS blows), slow, and it whirls the chain half a second before every swing. */
#define MAX_BRUTES                  32
#define BRUTE_WIDTH                 20.0f
#define BRUTE_HEIGHT                36.0f
#define BRUTE_SPEED                 24.0f
#define BRUTE_ACCEL                 140.0f
#define BRUTE_PATROL_RADIUS_PX      72.0f   /* it plods this far each way about the place it began... */
#define BRUTE_STEP_PX               13.0f   /* ...one heavy step this often */
#define BRUTE_NOTICE_PX             120.0f  /* it turns on him and winds up when he is this near in front of it (and within BRUTE_NOTICE_LEVEL_PX of its floor) */
#define BRUTE_NOTICE_LEVEL_PX       44.0f
#define BRUTE_COOLDOWN              1.0f    /* seconds of plodding after a swing before it will wind up again */
#define BRUTE_WINDUP_TIME           0.5f    /* the brief's half-second: the chain whirls over its head */
#define BRUTE_SWING_TIME            0.35f   /* the hook comes down in a wide overhead arc: harmful for this long */
#define BRUTE_RECOVER_TIME          0.9f    /* it pauses, the hook dragging, before the next one: his time to move in */
#define BRUTE_HOOK_REACH_PX         24.0f   /* the hook's arc covers this far ahead of its front... */
#define BRUTE_HOOK_UP_PX            44.0f   /* ...and this high above its feet */
#define BRUTE_HITS                  3       /* blows to fling it: tough */
#define BRUTE_HURT_TIME             0.35f
#define BRUTE_GAP_MIN_COLS          34
#define BRUTE_GAP_MAX_COLS          52
#define BRUTE_START_MARGIN_COLS     30      /* none in the yard's first screens: the first one is in the hall */
#define BRUTE_END_MARGIN_COLS       6
#define BRUTE_AIR_ROWS              3
#define BRUTE_RADIUS                56      /* the picture box: this far either side of its middle (border-tested) */

/* Straw Scarecrows (npc/scarecrow.h): a tall, lopsided scarecrow that shuffles along with a pitchfork held out in front; one blow flings it. */
#define MAX_SCARECROWS              96
#define SCARECROW_WIDTH             14.0f
#define SCARECROW_HEIGHT            30.0f
#define SCARECROW_SPEED             28.0f
#define SCARECROW_ACCEL             200.0f
#define SCARECROW_PATROL_RADIUS_PX  60.0f
#define SCARECROW_STEP_PX           9.0f
#define SCARECROW_NOTICE_PX         62.0f   /* it lunges when he is this near in front of it (and about its own level)... */
#define SCARECROW_NOTICE_LEVEL_PX   30.0f
#define SCARECROW_TELEGRAPH_TIME    0.4f    /* ...after raising the fork this long (the tines glint): the warning... */
#define SCARECROW_LUNGE_TIME        0.22f   /* ...then it stabs forward and lurches this long: harmful... */
#define SCARECROW_LUNGE_SPEED       110.0f
#define SCARECROW_FORK_REACH_PX     22.0f   /* ...the fork reaching this far ahead of its front */
#define SCARECROW_RECOVER_TIME      0.6f
#define SCARECROW_COOLDOWN          1.4f    /* seconds of shuffling between one lunge and the next wind-up */
#define SCARECROW_VARIANTS          3       /* hat and patches: rolled once at spawn */
#define SCARECROW_GAP_MIN_COLS      10
#define SCARECROW_GAP_MAX_COLS      17
#define SCARECROW_START_MARGIN_COLS 11      /* the first one is in sight of the first screen (the brief: "enemies in position from the first screen") */
#define SCARECROW_END_MARGIN_COLS   4
#define SCARECROW_AIR_ROWS          3
#define SCARECROW_RADIUS            38      /* the picture box (border-tested: the fork, held out, reaches 31 px from the middle) */

/* Horseshoe Crows (npc/crow.h): a glossy black crow on a rafter that ruffles, flaps along the beam above him and drops an iron horseshoe. */
#define MAX_CROWS                   64
#define CROW_WIDTH                  14.0f
#define CROW_HEIGHT                 12.0f
#define CROW_NOTICE_PX              150.0f  /* it notices him when he is this near sideways (and below it, within CROW_NOTICE_BELOW_PX)... */
#define CROW_NOTICE_BELOW_PX        120.0f
#define CROW_RUFFLE_TIME            0.5f    /* ...ruffles its feathers for this long (the brief's half second)... */
#define CROW_FLY_SPEED              70.0f   /* ...then flaps along the rafter line toward him at this speed... */
#define CROW_LIFT_PX                9.0f    /* ...a little above its perch... */
#define CROW_RANGE_PX               130.0f  /* ...never farther than this from its perch */
#define CROW_DROP_ALIGN_PX          10.0f   /* it lets the horseshoe go when it is this near over him */
#define CROW_FLIGHT_MAX_TIME        4.0f    /* a flight that finds nothing to drop on ends after this long */
#define CROW_RETURN_SPEED           80.0f
#define CROW_COOLDOWN               2.2f    /* seconds on the perch before it notices him again */
#define CROW_SHOE_GRAVITY           420.0f
#define CROW_SHOE_SIZE              7.0f
#define CROW_SHOE_SPIN_RATE         14.0f   /* radians a second (the painter) */
#define CROW_GAP_MIN_COLS           14
#define CROW_GAP_MAX_COLS           24
#define CROW_START_MARGIN_COLS      40
#define CROW_END_MARGIN_COLS        6
#define CROW_PERCH_MIN_ROWS_UP      3       /* a perch is at least this many rows over the base floor... */
#define CROW_AIR_ROWS               5       /* ...with this much open air over it */
#define CROW_RADIUS                 20      /* the picture box (border-tested) */


/* The Golden Reins (items/fire_lantern.h `reins`; Reindeer Stables, the brief: "a lasso whip... hook onto iron rings to swing across gaps... unlimited ammo with a short cooldown"). It fills the lantern's slot: a cast throws ONE lasso at a time
 * (the fireball's one-at-a-time rule: FIREBALL_LASSO), level and short, through every creature on its line, opening any present in its way. Toward an iron ring ahead and above it flies up to it and HOOKS: he swings. */
#define REINS_LASSO_SPEED         300.0f  /* px/s */
#define REINS_LASSO_RANGE_PX      120.0f  /* it is spent (and drawn back) after flying this far */
#define REINS_LASSO_W             16.0f   /* the lasso's hit box: the loop at its tip */
#define REINS_LASSO_H             8.0f
#define REINS_RING_REACH_X_PX     112.0f  /* a ring this far ahead (or nearer) draws the lasso up to it... */
#define REINS_RING_REACH_UP_PX    150.0f  /* ...and this far above his hand (or less) */
#define REINS_RING_REACH_DOWN_PX  24.0f   /* ...or this far below it */
#define MAX_RINGS                 24
#define RING_HIT_RADIUS_PX        10.0f   /* the lasso's middle this near a ring's middle hooks it */
#define RING_ROPE_MIN_PX          40.0f   /* the rope's length is how far he was from the ring when it hooked, kept between these */
#define RING_ROPE_MAX_PX          112.0f
#define SWING_GRAVITY             620.0f  /* px/s^2 along the pendulum */
#define SWING_DAMP                0.18f   /* the share of its speed a swing loses each second */
#define SWING_PUMP                2.6f    /* rad/s^2 of swing he adds by holding the way he is going */
#define SWING_MAX_ANGLE           1.30f   /* rad from straight down: the rope never goes slack */
#define SWING_RELEASE_BOOST       1.10f   /* the speed he leaves the rope at, a share of the swing's */
#define SWING_RELEASE_HOP_PX_S    80.0f   /* and a hop up on top of it */
#define SWING_HOOK_COOLDOWN       0.45f   /* seconds before any ring can be hooked again after he lets go */
#define STABLES_PIT_MIN_COLS      3       /* the stables' gaps are this wide at least... */
#define STABLES_PIT_MAX_COLS      5       /* ...and at most this (the generator clamps it to what he can jump) */
#define STABLES_RING_PIT_MIN_COLS 3       /* a ring hangs over every gap in the paddock at least this wide... */
#define STABLES_RING_HEIGHT_ROWS  9       /* ...its middle this many rows over the floor... */
#define STABLES_RING_POST_TOP_PX  8.0f    /* ...on an arm that stands this far above it */

/* The five trapped calves (the villagers' machinery, npc/villager.h: any blow opens a stall gate, the Golden Reins' lasso too; all five = the coin shower). */
#define STABLES_CALF_FIRST_MARGIN_COLS 10   /* the first one is this far into the hall... */
#define STABLES_CALF_LAST_MARGIN_COLS  8    /* ...and the last this far before the hayloft */

/* Rotted floorboards: the hall's floor always has at least STABLES_ROTTEN_MIN_COLS columns of them (the generator's roll gave some levels none): fields of the lake's patch-and-rib shape laid on flat floor in the hall. */
#define STABLES_ROTTEN_MIN_COLS    16
#define STABLES_ROTTEN_FIELD_COLS  10       /* a field: patch, rib, patch (LAKE_THIN_PATCH_COLS + LAKE_THIN_RIB_COLS + LAKE_THIN_PATCH_COLS) */
/* ---- Arctic Falls (stage 13 on the map, the user's brief of 2026-12-20): a frozen river, a tiered waterfall, a fishing camp, floes (world/level_falls.h, falls.h) ---- */
/* Where its parts stand, as shares of the level: the Ice Shelf Approach, the Fishing Camp, the Cascade Climb (laid in once, with the Falls Cave in it), the Rapids Crossing, then the last run to the pole. */
#define FALLS_CAMP_FROM_SHARE       0.22f
#define FALLS_CLIMB_FROM_SHARE      0.52f
#define FALLS_RAPIDS_FROM_SHARE     0.58f
#define FALLS_EXIT_COLS             24      /* the last flat run to the pole (the far shore of the pool) */
#define FALLS_TIER_A_ROWS           4       /* the first wall of the climb: one row more than a jump (PLAYER_JUMP_HEIGHT is ~3 tiles): a ledge of ice stands at its foot to hop up by... */
#define FALLS_TIER_B_ROWS           3       /* ...the second wall, a jump over a ledge... */
#define FALLS_DROP_ROWS             3       /* ...and the drop from the top of the falls to the rapids' level */
#define FALLS_LEDGE_COLS            10      /* a ledge of the climb (flat ice between two walls) is this wide */
#define FALLS_STEP_LEDGE_COLS       2       /* the small ice ledge hung against the foot of a wall is this wide */
#define FALLS_STEP_LEDGE_ROWS       2       /* ...and this high over the floor he stands on (a jump) */
#define FALLS_CAVE_COLS             12      /* the Falls Cave behind the first wall: a corridor this long... */
#define FALLS_CAVE_ROWS             2       /* ...and this high (he walks it upright) */
#define FALLS_CAVE_FLOOR_ROWS       2       /* the floor under the corridor is this many rows over the bottom of the map */
#define FALLS_GAP_MIN_COLS          7       /* the rapids' water gaps (crossed on floes, cracked plates and drifting floes) */
#define FALLS_GAP_MAX_COLS          11
#define FALLS_PLATE_COLS            2       /* a slab of ice or a cracked plate across a gap is this wide... */
#define FALLS_PLATE_GAP_MIN_COLS    2       /* ...with this many columns of water between two... */
#define FALLS_PLATE_GAP_MAX_COLS    3
#define FALLS_CRACK_SECONDS         0.6f    /* a cracked plate falls this long after the first step (the brief's) */
/* ---- Arctic Falls' creatures (npc/trooper.h, piranha.h, walrus.h) and hazards (world/geyser.h) ---- */
#define FALLS_START_MARGIN_COLS     16      /* no creature in the first columns of the stage */
#define FALLS_OVERHANG_COLS         3       /* a frozen rock hung over flat floor for the falling ice: this wide, this many rows over the floor (a jump never reaches it), this many columns apart */
#define FALLS_OVERHANG_AIR_ROWS     6
#define FALLS_OVERHANG_GAP_MIN_COLS 16
#define FALLS_OVERHANG_GAP_MAX_COLS 30
#define MAX_TROOPERS                64
#define TROOPER_WIDTH               16.0f   /* a Frost Penguin Trooper: a penguin's size in a tin helmet with a red armband */
#define TROOPER_HEIGHT              20.0f
#define TROOPER_SPEED               26.0f
#define TROOPER_ACCEL               400.0f
#define TROOPER_PATROL_PX           40.0f
#define TROOPER_SIGHT_PX            120.0f  /* he is seen this near, along its floor... */
#define TROOPER_SIGHT_UP_PX         30.0f   /* ...and no more than this above or below it */
#define TROOPER_LEAN_TIME           0.5f    /* the brief: it leans forward for 0.5 s (the warning)... */
#define TROOPER_SLIDE_SPEED         170.0f  /* ...belly-slides along the ice at this speed... */
#define TROOPER_SLIDE_ACCEL         1400.0f
#define TROOPER_SLIDE_TIME          0.9f    /* ...for at most this long (a wall or a ledge stops it sooner)... */
#define TROOPER_DIZZY_TIME          1.3f    /* ...and stops dizzy, harmless, this long */
#define TROOPER_GAP_MIN_COLS        14
#define TROOPER_GAP_MAX_COLS        22
#define TROOPER_AIR_ROWS            2
#define TROOPER_STEP_PX             6.0f
#define TROOPER_RADIUS              24
#define MAX_PIRANHAS                48
#define PIRANHA_WIDTH               14.0f   /* an Icefang Piranha: a fish as long as a fist and a half */
#define PIRANHA_HEIGHT              9.0f
#define PIRANHA_REACH_PX            84.0f   /* it is set off when he is this near, across the water... */
#define PIRANHA_RIPPLE_TIME         0.5f    /* ...a ripple and a shadow show for this long (the brief's 0.5 s)... */
#define PIRANHA_STAGGER_TIME        0.32f   /* ...and the second and third of a group go this much later each... */
#define PIRANHA_LEAP_SPEED          360.0f  /* ...then it leaps (px/s up)... */
#define PIRANHA_LEAP_DRIFT          34.0f   /* ...a little toward him... */
#define PIRANHA_GRAVITY             760.0f
#define PIRANHA_REST_TIME           2.4f    /* ...and is back under the water this long before it can come again */
#define PIRANHA_GROUP_MAX           3
#define PIRANHA_RADIUS              22
#define MAX_WALRUSES                20
#define WALRUS_WIDTH                34.0f   /* a Walrus Bruiser: half as long again as a crab, twice as heavy */
#define WALRUS_HEIGHT               28.0f
#define WALRUS_SPEED                12.0f
#define WALRUS_PATROL_PX            30.0f
#define WALRUS_SIGHT_PX             96.0f
#define WALRUS_SIGHT_UP_PX          28.0f
#define WALRUS_REAR_TIME            0.7f    /* the brief: it rears up with a bellow for 0.7 s, then slams */
#define WALRUS_RECOVER_TIME         0.9f
#define WALRUS_STUN_TIME            0.6f    /* the first blow only staggers it (it is tough: two blows) */
#define WALRUS_HITS                 2
#define WALRUS_KNOCK_SPEED          100.0f  /* the first blow shoves it back this fast (the user: "the first hit throws them back; sealions only a little"): ~17 px with its 300 px/s^2 braking, never off its floor */
#define WALRUS_SLAM_REACH_PX        80.0f   /* the slam shoves him, and cracks the ice, this far either side of it */
#define WALRUS_GAP_MIN_COLS         40
#define WALRUS_GAP_MAX_COLS         62
#define WALRUS_AIR_ROWS             3
#define WALRUS_STEP_PX              9.0f
#define WALRUS_RADIUS               36
#define MAX_GEYSERS                 24
#define GEYSER_REST_TIME            2.2f    /* a geyser's cycle: quiet... */
#define GEYSER_BUBBLE_TIME          1.1f    /* ...bubbling and hissing (the warning)... */
#define GEYSER_ERUPT_TIME           0.9f    /* ...then it erupts this long (a column of freezing water that shoves him away) */
#define GEYSER_HEIGHT_ROWS          4
#define GEYSER_WIDTH                14.0f
#define GEYSER_FIRST_COL_MARGIN     6       /* none in the first columns of the rapids' floor, nor the last */
/* ---- The bounce off a creature he has struck (world/game_recoil.h) ---- */
#define BLOW_RECOIL_HOP             150.0f  /* px/s up: a small hop... */
#define BLOW_RECOIL_BACK            60.0f   /* ...and a nudge back, px/s */
#define MAX_FALLS_PROPS             40
#define FALLS_PROP_GAP_MIN_COLS     2       /* the camp's huts, racks, crates, barrels and lamp posts: this many columns apart (at least), at most... */
#define FALLS_PROP_GAP_MAX_COLS     9
#define FALLS_PROP_END_MARGIN_COLS  8       /* none in the last columns before the first wall */
#define FALLS_PROP_AIR_ROWS         3       /* ...each on flat floor with this much open air over it (a hut: more) */
#define FALLS_HUT_AIR_ROWS          4
#define FALLS_HARPOON_FROM_CLIMB_COLS 6  /* the harpoon's sled stands this many columns before the first wall (on the nearest flat floor behind that) */
#define FALLS_WARP_END_COLS         40
#define FALLS_FLOE_SINK_ROWS        1       /* a floe floats this many rows under the slabs and the banks (it must not overlap them)... */
#define FALLS_FLOE_PERCENT          60      /* of the wide gaps, this many carry a drifting floe over the slabs (an extra way across, never the only one) */
#define MAX_FALLS_GAPS              64      /* water gaps a level records */

/* ---- The Narwhal Harpoon (items/harpoon.h, Arctic Falls' item: the Fire Lantern's slot) ---- */
#define HARPOON_W                   26.0f   /* its box in flight: long and thin */
#define HARPOON_H                   4.0f
#define HARPOON_SPEED               270.0f  /* a tap throws it in a flat arc (px/s)... */
#define HARPOON_GRAVITY             110.0f  /* ...that droops a little (px/s^2) */
#define HARPOON_RANGE_PX            220.0f  /* ...and it falls (it bites nothing more) once it has flown this far */
#define HARPOON_LONG_SPEED          470.0f  /* a throw charged for HARPOON_CHARGE_TIME is longer and flatter: fast, no droop... */
#define HARPOON_LONG_RANGE_PX       480.0f
#define HARPOON_CHARGE_TIME         1.0f    /* ...held this long (the brief's 1 second) */
#define HARPOON_COOLDOWN            0.25f   /* after a throw, before the next (there is no ammo: it is unlimited) */
#define HARPOON_MAX_STEPS           3       /* harpoons stuck in walls at once (each a step he can stand on) */
#define HARPOON_STEP_TIME           4.0f    /* a stuck harpoon holds this long ("a few seconds")... */
#define HARPOON_STEP_WARN           1.0f    /* ...and shows it is about to let go for the last of them */
#define HARPOON_STEP_SHAFT_PX       16.0f   /* the part that stands out of the wall: a tile, which is the step */
#define HARPOON_PICKUP_CLEAR_COLS   6       /* no creature stands within this many columns of the harpoon's sled (it must be seen) */

/* --- The Clocktower (stage 14) --------------------------------------------------------------------------------------------------------------------------------------
 * The works (world/clock_machines.h): every machine has its own clock, which the Chrono Pocket Watch slows. The painters read these too (through clock_machines.h). */
#define MAX_CLOCK_MACHINES          64
#define MAX_CLOCK_PROPS             96
#define CLOCK_GEAR_RIM_SPEED        14.0f    /* px/s the teeth run at: small wheels turn faster, as meshed gears do */
#define CLOCK_GEAR_TOOTH_PX         4.5f     /* how far a tooth stands out */
#define CLOCK_GEAR_LEDGE_UP         6.0f     /* the level ledge's top rides this far outside the rim */
#define CLOCK_GEAR_LEDGE_SHARE      0.78f    /* ...and is this share of the radius either side of its middle... */
#define CLOCK_GEAR_LEDGE_EXTRA      3.0f     /* ...plus this */
#define CLOCK_GEAR_SWAY             0.55f    /* radians a rocking wheel (the ones in a pit) swings either side of the crown... */
#define CLOCK_GEAR_SWAY_RATE        1.30f    /* ...at this many radians a second of its beat */
#define CLOCK_PENDULUM_SWING        0.62f    /* radians either side */
#define CLOCK_PENDULUM_PERIOD       2.8f     /* seconds there and back */
#define CLOCK_PENDULUM_BOB          15.0f    /* the bob's radius (the part that hurts, on a pendulum that is a wall) */
#define CLOCK_RAIL_RUN              28.0f    /* px either side of its middle a rail platform travels... */
#define CLOCK_RAIL_RATE             0.9f
#define CLOCK_LIFT_RISE             26.0f    /* ...a chain lift rises and falls... */
#define CLOCK_LIFT_RATE             0.8f
#define CLOCK_RACK_SLIDE            20.0f    /* ...and a gear rack shifts */
#define CLOCK_RACK_RATE             1.1f
#define CLOCK_HAND_SWEEP            0.35f    /* radians a second the minute hand sweeps (the hour hand a third of it) */
#define CLOCK_HAND_STEPS            3        /* places along a hand he can stand: level footholds that go round with it */
#define CLOCK_HAND_STEP_FIRST       0.42f    /* ...this share of its length from the arbor... */
#define CLOCK_HAND_STEP_APART       0.26f    /* ...and this much farther each */
#define CLOCK_HAND_STEP_PX          22.0f    /* each foothold's width */
#define CLOCK_PAWL_BEAT             2.0f     /* seconds: cocked, then the click and flash of warning, then the snap */
#define CLOCK_PAWL_WARN_AT          1.3f
#define CLOCK_PAWL_SNAP_AT          1.7f
#define CLOCK_WEIGHT_BEAT           3.0f     /* seconds: a counterweight is hauled up slowly, then let go */
#define CLOCK_WEIGHT_HAUL           2.4f
#define CLOCK_WEIGHT_HANG           8.0f     /* px under its pulley when right up */
#define CLOCK_SPIKE_HEIGHT          15.0f    /* a drum's spikes above the floor */

/* The Chrono Pocket Watch (the Fire Lantern's slot): a tap, or a hold of WATCH_CHARGE_TIME, stops time inside a ring. Unlimited. */
#define WATCH_CHARGE_TIME           1.0f
#define WATCH_COOLDOWN              4.0f     /* seconds after a pulse before the next */
#define WATCH_STOP_SECONDS          3.0f
#define WATCH_STOP_WIDE_SECONDS     5.0f
#define WATCH_RADIUS_PX             64.0f    /* the ring's size: whatever it touches stands still */
#define WATCH_RADIUS_WIDE_PX        96.0f

/* Lever boxes and winding keys (world/clock_switches.h), the Escapement Room's brass panels (world/clock_panels.h) */
#define MAX_CLOCK_SWITCHES          12
#define CLOCK_SWITCH_COOLDOWN       0.45f    /* a lever answers one blow, not every tick of it */
#define MAX_CLOCK_PANELS            4
#define CLOCK_PANEL_COLS            2
#define CLOCK_PANEL_ROWS            3
#define CLOCK_PANEL_SLIDE_TIME      0.8f     /* a struck panel slides up out of the way */

/* Cog Beetles: the walkers */
#define MAX_COG_BEETLES             32
#define COG_BEETLE_WIDTH            18.0f
#define COG_BEETLE_HEIGHT           14.0f
#define COG_BEETLE_VARIANTS         3        /* brass, verdigris, bronze */
#define COG_BEETLE_SPEED            24.0f
#define COG_BEETLE_STEP_PX          9.0f     /* a tick of its legs every so far */
#define COG_BEETLE_SIGHT_PX         34.0f    /* this near ahead of it, it rears... */
#define COG_BEETLE_REAR_TIME        0.4f
#define COG_BEETLE_NIP_TIME         0.3f     /* ...and nips */
#define COG_BEETLE_NIP_REACH        10.0f    /* px past its front the nip reaches */
#define COG_BEETLE_NIP_REST         1.2f     /* seconds before it can rear again */
#define COG_BEETLE_WALK_SECONDS     3.6f     /* it crawls this long, then stops to tick */
#define COG_BEETLE_IDLE_SECONDS     0.6f

/* Cuckoo Sentries: out of their clock doors in a diving arc */
#define MAX_CUCKOOS                 12
#define CUCKOO_WIDTH                18.0f
#define CUCKOO_HEIGHT               14.0f
#define CUCKOO_SIGHT_PX             112.0f   /* this near its door (across), it calls */
#define CUCKOO_CALL_TIME            0.5f     /* the door flaps and chimes: the warning */
#define CUCKOO_LAUNCH_TIME          0.18f
#define CUCKOO_DIVE_TIME            1.5f     /* the arc, out and down to where he was and up past it */
#define CUCKOO_RETURN_SPEED         90.0f
#define CUCKOO_PERCH_TIME           0.7f     /* clacking on the sill before the door shuts */
#define CUCKOO_REST_TIME            2.2f     /* the door stays shut this long after */
#define CUCKOO_DOOR_UP_PX           58.0f    /* its door's sill is this far above the floor it watches */

/* Chime Gargoyles: a slam on the bell sends a ring of sound along the floor */
#define MAX_GARGOYLES                8
#define GARGOYLE_WIDTH              26.0f
#define GARGOYLE_HEIGHT             40.0f
#define GARGOYLE_HITS               2        /* a heavy one: the first blow staggers it */
#define GARGOYLE_SIGHT_PX           104.0f
#define GARGOYLE_SIGHT_UP_PX        40.0f
#define GARGOYLE_REAR_TIME          0.7f     /* the brief: 0.7 s with a low bell tone */
#define GARGOYLE_SLAM_TIME          0.45f
#define GARGOYLE_RECOVER_TIME       1.6f
#define GARGOYLE_STUN_TIME          0.6f
#define GARGOYLE_KNOCK_SPEED        90.0f
#define CHIME_RING_SPEED            100.0f   /* px/s the ring spreads... */
#define CHIME_RING_FAR_PX           150.0f   /* ...and it has died away by this far */
#define CHIME_RING_HALF_PX          5.0f     /* the wavefront's half width */
#define CHIME_RING_TALL_PX          18.0f    /* a jump clears it */

/* The end of the tower: the bell tolls and the works start again */
#define CLOCK_TOLL_EVERY            0.8f     /* seconds between strokes of the midnight bell */
#define CLOCK_SHUDDER_SECONDS       1.4f     /* the tower shakes back into motion */
#define CLOCK_SHUDDER_PX            2

/* The generator (world/level_clocktower.h): where each part begins, as a share of the length */
#define CLOCK_GEAR_HALL_SHARE       0.20f
#define CLOCK_SHAFT_SHARE           0.47f
#define CLOCK_ESCAPEMENT_SHARE      0.66f
#define CLOCK_BELL_SHARE            0.74f
#define CLOCK_GOAL_FROM_END_COLS    10       /* the pole; past it flat floor for the next stage's glimpse */
#define CLOCK_PIT_COLS              4        /* the widest gap in the tower (a jump he can make) */
#define CLOCK_MICE                  5
/* ---- The Hot Springs' creatures (npc/steam_macaque.h, kettle_wisp.h, geyser_toad.h) ---- */
#define MAX_MACAQUES                48
#define MACAQUE_WIDTH               16.0f   /* its body: the art is wider (tail, towel) */
#define MACAQUE_HEIGHT              20.0f
#define MACAQUE_RADIUS              26      /* the painter's box, px from its middle */
#define MAX_WISPS                   24
#define WISP_WIDTH                  22.0f
#define WISP_HEIGHT                 20.0f
#define WISP_RADIUS                 30
#define WISP_WHISTLE_TIME           0.5f    /* the rising whistle before the steam (the brief's) */
#define WISP_BURST_TIME             0.5f
#define MAX_TOADS                   12
#define TOAD_WIDTH                  40.0f
#define TOAD_HEIGHT                 30.0f
#define TOAD_RADIUS                 42
#define TOAD_INFLATE_TIME           0.7f    /* the throat swells before it spits (the brief's) */
#define TOAD_HOP_TIME               0.8f
#define MAX_TOAD_GLOBS              4       /* scalding water in the air at once, and splashes where it lands */
#define TOAD_GLOB_GRAVITY           260.0f  /* px/s^2: a high, slow arc he can read */

/* ---- The Hot Springs' scenery and the Silver Crane Fan (world/hot_props.h, hot_pools.h, hotsprings.h) ---- */
#define MAX_HOT_PROPS               384
#define MAX_HOT_POOLS               96
#define MAX_HOT_FOGS                32
#define TOAD_SPLASH_TIME            0.45f   /* how long a splash lives */
#define WISP_CONE_PX                58.0f   /* how far the burst reaches from the spout's lip */
#define FAN_GUST_TIME               0.45f   /* a gust's life (five frames) */
#define FAN_CHARGED_TIME            0.7f    /* ...and a charged one's */
#define FAN_CHARGE_TIME             1.0f    /* held this long (the brief's 1 second) */
/* ---- The Hot Springs' behaviour ------------------------------------------------ */
#define FAN_COOLDOWN                0.45f   /* between two gusts (unlimited ammo, a short wait) */
#define FAN_STRIKE_DELAY            0.08f   /* the gust bites as the fan has snapped open: one tick of blow, so a tough creature takes one hit of it */
#define FAN_REACH_PX                96.0f   /* a tapped gust reaches this far ahead... */
#define FAN_TALL_PX                 40.0f   /* ...and is this tall; the charged one is the whole screen wide and */
#define FAN_WIDE_TALL_PX            120.0f
#define FAN_FOG_CLEAR_TIME          6.0f    /* a fog bank it blows through stays away this long... */
#define FAN_FOG_CLEAR_WIDE_TIME     10.0f   /* ...longer for the charged gust */
#define FAN_VENT_CALM_TIME          4.0f    /* a vent it blows on is quiet this long */
#define FAN_LOG_PUSH_PX             20.0f   /* how far a gust shoves a floating log on along its run */
#define FAN_GLIDE_FALL_SPEED        45.0f   /* px/s: holding jump in the air with the fan open, he sinks no faster */
#define MACAQUE_SPEED               34.0f
#define MACAQUE_STEP_PX             9.0f    /* px between two steps heard */
#define MACAQUE_HOP_EVERY_PX        52.0f   /* "every few steps it makes a short hop" */
#define MACAQUE_CROUCH_TIME         0.18f
#define MACAQUE_HOP_SPEED           170.0f  /* px/s up */
#define MACAQUE_HOP_AHEAD_PX        24.0f   /* it hops only if there is floor this far ahead */
#define MACAQUE_LAND_TIME           0.15f
#define MACAQUE_ADJUST_EVERY        3       /* after every third hop it sits and sets its towel right... */
#define MACAQUE_ADJUST_TIME         1.1f    /* ...this long */
#define MACAQUE_GAP_MIN_COLS        18
#define MACAQUE_GAP_MAX_COLS        30
#define WISP_SPEED                  20.0f
#define WISP_ROAM_PX                40.0f
#define WISP_BOB_PX                 4.0f
#define WISP_SIGHT_PX               90.0f
#define WISP_SIGHT_UP_PX            48.0f
#define WISP_COOLDOWN               2.4f
#define WISP_CONE_TALL_PX           24.0f
#define WISP_HOVER_PX               10.0f   /* the air under it where it starts: its cone takes a standing Bernie and passes over a ducking one */
#define WISP_GAP_MIN_COLS           36
#define WISP_GAP_MAX_COLS           56
#define TOAD_BLOWS                  2       /* tough: the first blow reels it, the second throws it */
#define TOAD_SIGHT_PX               130.0f
#define TOAD_SPIT_EVERY             2.6f
#define TOAD_SPIT_TIME              0.45f
#define TOAD_FLIGHT_TIME            1.1f    /* a high, slow arc */
#define TOAD_SPITS_PER_HOP          2       /* "it sometimes hops to a new pool" */
#define TOAD_HOP_HEIGHT_PX          46.0f
#define TOAD_STRUCK_TIME            0.6f
#define TOAD_SPLASH_HALF_PX         26.0f   /* the wide splash that hurts, either side of where it landed */
#define HOT_ENTRY_COLS              10
#define HOT_TERRACES_FROM_SHARE     0.18f   /* the parts, as shares of the level's length */
#define HOT_GEYSERS_FROM_SHARE      0.40f
#define HOT_CAVE_FROM_SHARE         0.62f
#define HOT_TRAIL_ROWS              3       /* the Snowy Trail starts this high and goes downhill */
#define HOT_CLIMB_MAX_ROWS          5       /* the highest floor over the valley's (every climb is inside the one screen) */
#define HOT_POOL_MIN_COLS           2       /* a gap he jumps... */
#define HOT_POOL_MAX_COLS           3
#define HOT_STONE_COLS              2       /* ...and a stepping stone he lands on */
#define HOT_TOAD_POOL_COLS          4       /* a toad's pool: the one gap wider than the others, so that its whole body is in the water (he still jumps it) */
#define TOAD_ART_HALF_PX            32      /* a sitting toad's painting stays this close to its pool's middle... */
#define HOT_DECK_THICK_PX           8.0f    /* a plank gallery's thickness: the snowmelt hangs from its underside */
#define HOT_FOG_OVERHANG_PX         32.0f   /* a bank reaches this far past the gap it hangs over, so its rounded ends are over rock */
#define HOT_EXIT_COLS               18      /* the lookout: flat, the pole */
#define HOT_GOAL_FROM_END_COLS      8       /* (128 px past the pole, flat: the Halls' glimpse stands there) */
#define HOT_LOOKOUT_ROWS            4       /* the lookout stands this high above the valley floor */
#define HOT_CAVE_ROWS               4       /* the cave spring's height... */
#define HOT_CAVE_COLS               16      /* ...its monkeys' chamber... */
#define HOT_ROOM_COLS               8       /* ...and the sealed coin room behind it */
#define HOT_CURTAIN_PART_TIME       0.7f    /* the steam curtain thins away */
#define HOT_CURTAIN_BILLOW_PX       12.0f   /* ...and its steam stands out this far either side of its column: a blow that lands in the steam parts it (a shot breaks on the column itself) */
#define HOT_GATE_TIME               0.6f    /* the bamboo gate slides up into the rock */
#define HOT_BUN_DOLLARS             1       /* a floating bun coin... */
#define HOT_CHARM_DOLLARS           5       /* ...and a charm hidden in a fog bank */
/* The Snow Queen's Halls: sizes of the creatures and furniture. */
#define MAX_COURTIERS               40
#define COURTIER_WIDTH              16.0f   /* its body box: the gown's middle... */
#define COURTIER_HEIGHT             44.0f   /* ...and up to the mask (the wig stands above it) */
#define COURTIER_VARIANT_COUNT      3       /* lilac, silver, pale blue */
#define COURTIER_RADIUS             40      /* the picture box (the gown at full swirl, the raised fan) + 2 */
#define MAX_PRISM_SPRITES           24
#define PRISM_SPRITE_SIZE           22.0f
#define PRISM_SPRITE_RADIUS         30      /* the picture box (the shards flung wide) + 2 */
#define PRISM_BEAM_LENGTH           120.0f
#define MAX_GLASS_SENTINELS         16
#define SENTINEL_WIDTH              30.0f
#define SENTINEL_HEIGHT             70.0f
#define SENTINEL_RADIUS             74      /* the picture box (the halberd held level over its head, flung out in the stamp) + 2 */
#define MAX_HALLS_PROPS             320

/* The Halls' stage: where its parts begin, as shares of its length, and the columns of its way out. */
#define HALLS_MIRRORS_FROM_SHARE    0.20f   /* the Hall of Mirrors (the Grand Entrance Hall comes before) */
#define HALLS_GALLERY_FROM_SHARE    0.42f   /* the Chandelier Gallery */
#define HALLS_ATRIUM_FROM_SHARE     0.70f   /* the Crystal Atrium ascent */
#define HALLS_EXIT_COLS             40      /* the throne terrace */
#define HALLS_TERRACE_ROWS          3       /* it stands this many rows over the floor */
#define HALLS_PIT_MIN_COLS          2       /* a pit on the polished floor is this wide... */
#define HALLS_PIT_MAX_COLS          3       /* ...to this: he cannot stop on it */
#define HALLS_CHASM_COLS            9       /* a chasm a swinging chandelier crosses: its deck is never more than a jump from either bank */

/* The polished floor: farther than any other surface (the lake's ice slows him at ICE_GROUND_FRICTION). */
#define POLISH_GROUND_ACCEL         60.0f   /* px/s^2 getting going */
#define POLISH_GROUND_FRICTION      7.0f    /* px/s^2 slowing down: twice the slide of the lake's ice */
#define POLISH_TURN_DECEL           30.0f   /* px/s^2 turning round */

/* The Frost Courtier (npc/courtier.h). */
#define COURTIER_SPEED              22.0f
#define COURTIER_ACCEL              200.0f
#define COURTIER_PATROL_PX          64.0f   /* it glides this far either side of where it was put */
#define COURTIER_BOW_EVERY_PX       56.0f   /* a small stiff bow every few steps */
#define COURTIER_BOW_TIME           1.1f
#define COURTIER_SIGHT_PX           72.0f   /* he is this close ahead, level with it: it raises its arm... */
#define COURTIER_SIGHT_UP_PX        20.0f
#define COURTIER_RAISE_TIME         0.5f    /* ...for this long (the brief's 0.5 s)... */
#define COURTIER_SPIN_TIME          0.5f    /* ...then spins... */
#define COURTIER_SPIN_SPEED         100.0f  /* ...sliding this fast (about 50 px) */
#define COURTIER_REST_TIME          1.6f    /* before it may raise the arm again */
#define COURTIER_GAP_MIN_COLS       22      /* courtiers stand this far apart at the start (closer later: enemy_ramp.h) */
#define COURTIER_GAP_MAX_COLS       38

/* The Prism Sprite (npc/prism_sprite.h). */
#define PRISM_ORBIT_PX              14.0f   /* the circle it flies about its anchor... */
#define PRISM_ORBIT_SPEED           2.0f    /* ...in radians a second */
#define PRISM_DRIFT_PX              28.0f   /* the anchor itself hovers this far either side, along the ceiling */
#define PRISM_DRIFT_SPEED           0.5f
#define PRISM_SIGHT_PX              120.0f  /* he is this close to either side, below it: it chimes */
#define PRISM_CHIME_TIME            0.5f    /* the brief's 0.5 s with the rose flash */
#define PRISM_FIRE_TIME             0.4f    /* the beam lasts this long... */
#define PRISM_SWEEP_RAD             0.5f    /* ...sweeping this short arc */
#define PRISM_REST_TIME             2.4f
#define PRISM_MUZZLE_PX             9.0f    /* the beam starts this far in front of its core */
#define PRISM_HOVER_UP_PX           58.0f   /* its anchor's height over the floor (in reach of a jumping fist) */

/* The Glass Sentinel (npc/glass_sentinel.h): tough. */
#define SENTINEL_HITS               3
#define SENTINEL_SPEED              12.0f   /* slow, heavy steps */
#define SENTINEL_PATROL_PX          48.0f
#define SENTINEL_SIGHT_PX           88.0f
#define SENTINEL_SIGHT_UP_PX        20.0f
#define SENTINEL_PLANT_TIME         0.7f    /* the halberd planted, the deep chime (the brief's 0.7 s) */
#define SENTINEL_STAMP_TIME         0.45f
#define SENTINEL_RECOVER_TIME       0.9f
#define SENTINEL_IDLE_TIME          0.9f    /* it stands at the end of its beat, its chest pulsing */
#define SENTINEL_REST_TIME          1.4f
#define SENTINEL_RIPPLE_PX          74.0f   /* the crack ripple runs this far from its foot... */
#define SENTINEL_RIPPLE_SPEED       240.0f  /* ...this fast (px/s): he jumps it */
#define SENTINEL_FOOT_PX            14.0f   /* it starts this far in front of its middle */
#define SENTINEL_HURT_TIME          0.7f
#define SENTINEL_KNOCK_SPEED        60.0f
#define SENTINEL_STEP_PX            18.0f   /* a footfall every this far */
#define SENTINEL_GAP_MIN_COLS       90
#define SENTINEL_GAP_MAX_COLS       140

/* The Sunlight Hand Mirror (items/sunbeam.h). */
#define MIRROR_CHARGE_TIME          1.0f    /* held this long, the wide charged beam (the brief's 1 s) */
#define MIRROR_COOLDOWN             0.35f   /* unlimited, with a short cooldown */
#define SUN_BEAM_SPEED              900.0f  /* px/s: the head of the light */
#define SUN_BEAM_RANGE_PX           220.0f  /* a tap's reach... */
#define SUN_BEAM_WIDE_RANGE_PX      360.0f  /* ...and the charged one's */
#define SUN_BEAM_BOUNCE_LOSS_PX     24.0f   /* a tap loses this much reach at each glance; the charged beam none ("bounces more cleanly") */
#define SUN_BEAM_BOUNCES            3       /* it glances off up to three times */
#define SUN_BEAM_THICK_PX           4.0f    /* the box of a tap... */
#define SUN_BEAM_WIDE_THICK_PX      12.0f   /* ...and of the charged beam */
#define SUN_BEAM_LINGER_TIME        0.18f   /* the whole path stays lit this long */
#define HALLS_MIRROR_CLEAR_COLS     7       /* no creature stands within this many columns of the mirror's cushion */

/* The Halls' furnishing (level_halls_furnish.c): the gaps, in columns, between one thing and the next. */
#define HALLS_MIRROR_GAP_MIN        9       /* true mirrors in the Hall of Mirrors; elsewhere twice as far apart */
#define HALLS_MIRROR_GAP_MAX        16
#define HALLS_LITTER_GAP_MIN        5
#define HALLS_LITTER_GAP_MAX        11
#define HALLS_SPIKE_GAP_MIN         34
#define HALLS_SPIKE_GAP_MAX         56
#define HALLS_ICICLE_GAP_MIN        40
#define HALLS_ICICLE_GAP_MAX        66
#define HALLS_LOFT_FLOOR_ROW        6       /* a room over the hall (a coin room, the glasshouse): its floor... */
#define HALLS_LOFT_ROOF_ROW         1       /* ...and its roof */
#define HALLS_GLASS_FROM_COL        10      /* the glasshouse, in columns from its part's first: its walls begin... */
#define HALLS_GLASS_TO_COL          44      /* ...and end (the floor runs on the same) */
#define HALLS_MIRROR_CHAIN_PX       22      /* a tall mirror across a gap hangs by two chains this far either side of its middle... */
#define HALLS_MIRROR_EYE_PX         24      /* ...ending this far under its crown, behind the frame */
#define HALLS_COLUMN_SPACING        6       /* columns between the pillars under a long balcony or loft that rests on nothing */
#define HALLS_SWEEP_COLS            9       /* the flat floor a low chandelier needs: its whole swing */
#define HALLS_SWEEP_GAP_MIN         48
#define HALLS_SWEEP_GAP_MAX         80
#define HALLS_BEAM_HANG_PX          40.0f   /* a fixed beam's lens hangs this far under what its chain is fixed to (the top of the screen, a balcony)... */
#define HALLS_BEAM_LOFT_HANG_PX     14.0f   /* ...and this far under the glasshouse's roof */
#define HALLS_BEAM_GAP_MIN          26
#define HALLS_BEAM_GAP_MAX          48
#define HALLS_STATUE_GAP_MIN        36
#define HALLS_STATUE_GAP_MAX        60
#define HALLS_PRISM_GAP_MIN         34      /* prism sprites */
#define HALLS_PRISM_GAP_MAX         54
#define HALLS_PULSE_PERCENT         60      /* this many beams pulse (the rest only shine) */
#define HALLS_FALSE_PERCENT         60      /* this many blocks and pits of the Hall of Mirrors have a false reflection before them */

/* The Halls' furniture at work. */
#define HALLS_SWEEP_PX              44.0f   /* a low chandelier swings this far either side... */
#define HALLS_SWEEP_PERIOD          3.4f    /* ...there and back in this long, a steady rhythm */
#define HALLS_SWEEP_DECK_UP         52.0f   /* its deck hangs this far over the floor */
#define HALLS_CHANDELIER_DECK_UP    16.0f   /* a riding chandelier's deck stands this far over the banks */
#define HALLS_CHANDELIER_W          56.0f
#define HALLS_ICICLES_UP            40.0f   /* an icicle chandelier's lowest point over the floor: walk under it, do not jump */
#define HALLS_BEAM_ON_TIME          1.3f    /* a pulsing prism beam burns this long... */
#define HALLS_BEAM_OFF_TIME         1.7f    /* ...rests this long... */
#define HALLS_BEAM_WARN_TIME        0.5f    /* ...the last of it flashing */
#define HALLS_SOCKET_BURST_TIME     0.5f    /* the rainbow burst as a socket lights (four drawings) */
#define HALLS_SCULPTURE_BURSTS      2       /* bursts of coins out of a struck sculpture */
#define HALLS_SHATTER_GAP_TIME      0.18f   /* the mirrors on screen break one after another, this far apart */

/* ---- The finale: the catacombs, the Witch, the Cold Cemetery, the sleigh (the user, 2026-12-22; docs/stages/finale.md) ---- */
#define FINALE_CATACOMB_COLS      260       /* the walk in the dark, the chamber included */
#define FINALE_CEMETERY_COLS      230
#define FINALE_CHAMBER_COLS        28       /* the secret chamber and the last fight's ground: the level's last columns */
#define FINALE_FOUND_COLS           5       /* this far into the chamber he has seen Santa: the talk begins */
#define FINALE_CAGE_FROM_END_COLS   9       /* the cage stands this far from the end */
#define FINALE_PASSAGE_FROM_END_COLS 3      /* ...and the secret passage this far */
#define FINALE_ARRIVE_TIME          2.6f    /* the Witch flies in */
#define FINALE_BEATEN_TIME          1.0f    /* a breath before she speaks */
#define FINALE_LEAVE_TIME           2.2f    /* she flies away */
#define FINALE_BREAK_TIME           1.0f    /* the cage bursts and he steps out */
#define FINALE_RUN_TIME             2.6f    /* Santa runs off */
#define FINALE_PASSAGE_TIME         1.6f    /* the passage grinds open */
#define FINALE_ENTER_TIME           1.4f    /* into it, and the fade */
#define SANTA_RUN_SPEED            120.0f
#define DARK_HOLE_GATHER_TIME       1.0f    /* after the pole: the two walk on a few steps... */
#define DARK_HOLE_CRACK_TIME        1.1f    /* ...the floor cracks under them... */
#define DARK_HOLE_BREAK_TIME        1.9f    /* ...gives way... */
#define DARK_HOLE_SECONDS           3.9f    /* ...and the whole finish, down to black */
#define DARK_HOLE_GRAVITY           420.0f  /* the drop, slower than a jump's fall: it is seen */
#define DARK_HOLE_COLS              5       /* the width of the hole, from the tile after the pole */

#define ZOMBIE_STRETCH_COLS         4       /* each new stretch of this many tiles walked... */
#define ZOMBIE_PERCENT             20       /* ...has this chance of a Grave Crawler coming up (the user's 20%) */
#define ZOMBIE_AHEAD_MIN_COLS       3
#define ZOMBIE_AHEAD_MAX_COLS       6
#define ZOMBIE_RISE_TIME            1.3f
#define ZOMBIE_SPEED               20.0f
#define ZOMBIE_WIDTH               16.0f
#define ZOMBIE_HEIGHT              18.0f
#define ZOMBIE_HARMFUL_RISE         0.75f   /* out this far, it can hurt him */
#define ZOMBIE_STRIKABLE_RISE       0.12f
#define ZOMBIE_GROAN_GAP            2.6f
#define ZOMBIE_SINK_TIME            0.9f

#define GHOST_WIDTH                16.0f
#define GHOST_HEIGHT               18.0f
#define GHOST_DRIFT_X              14.0f
#define GHOST_DRIFT_Y               5.0f
#define GHOST_NOTICE_PX            92.0f
#define GHOST_WARN_TIME             0.45f
#define GHOST_LUNGE_TIME            0.9f
#define GHOST_LUNGE_SPEED         105.0f
#define GHOST_RETURN_SPEED         42.0f
#define GHOST_COOLDOWN              2.4f

#define SEMI_ROUNDS                 3       /* the fight in the chamber... */
#define FINAL_ROUNDS                4       /* ...and the one in the cemetery */
#define BOSS_ROUND_HITS             3       /* blows while she is dizzy to end a round */
#define BOSS_HOVER_HEIGHT          92.0f    /* her seat above the floor, hovering */
#define BOSS_HOVER_SWAY            46.0f
#define BOSS_REST_TIME              0.9f    /* between one trick and the next */
#define BOSS_CAST_TIME              0.8f    /* the warning before a hex */
#define BOSS_HURL_TIME              0.4f
#define BOSS_ROUND_SPEEDUP          0.12f   /* each round this much faster */
#define BOSS_AIM_TIME               0.7f    /* glaring from the side before a swoop */
#define BOSS_SWOOP_TIME             1.6f
#define BOSS_SWOOP_SEAT            26.0f    /* her seat above the floor at the bottom of a swoop: he ducks under, standing is hit */
#define BOSS_SWOOP_CLEAR           18.0f    /* the underside of the swoop above the floor (ducked he is 16) */
#define BOSS_SUMMON_TIME            0.9f
#define BOSS_DIZZY_FALL_TIME        0.6f
#define BOSS_DIZZY_TIME             4.8f
#define BOSS_DIZZY_SEAT            22.0f
#define BOSS_HURT_TIME              0.5f
#define BOSS_WARD_RING_TIME         0.35f   /* a blow glancing off her ward rings it once in this long */
#define BOSS_RISE_TIME              1.7f    /* up again, cackling */
#define BOSS_FALL_TIME              1.0f    /* the last fight: down she comes */
#define HEX_SPEED                  92.0f
#define HEX_FLOOR_UP                7.0f    /* a rolling hex's middle above the floor */
#define HEX_SIZE                   10.0f
#define MAX_BOSS_HEXES              4
#define MAX_BOSS_SKULLS             6
#define SKULL_WARN_TIME             0.8f
#define SKULL_GAP_TIME              0.3f
#define SKULL_GRAVITY             340.0f
#define SKULL_TOP_Y                14.0f
#define SKULL_SIZE                 10.0f

#define CEMETERY_CROW_SPACING_COLS 26
#define CEMETERY_GHOST_SPACING_COLS 34

#define SLEIGH_CLAIRE_UP            2.0f    /* ...hers this much higher, on a present: she is smaller */
#define SLEIGH_BARNEY_X             -30.0f  /* his dog's place, from the sleigh's middle: at the back, behind him... */
#define SLEIGH_BARNEY_UP            6.0f    /* ...up on the sacks */
#define SLEIGH_FLOOR_UP            10.0f    /* the riders' feet over the runners' foot (draw_sleigh.h's SLEIGH_FLOOR) */
#define SLEIGH_RIDE_SECONDS        30.0f    /* the presents (the user: about 30 seconds) */
#define SLEIGH_IN_TIME              2.8f    /* Santa flies in and sets down */
#define SLEIGH_BOARD_TIME           1.6f    /* they hop aboard */
#define SLEIGH_OFF_TIME             2.6f    /* ...and away */
#define SLEIGH_AWAY_TIME            3.0f    /* after the last present: off the screen */
#define SLEIGH_THROW_TIME           0.55f   /* reach into the sack and toss */
#define SLEIGH_THROW_RELEASE        0.34f
#define SLEIGH_CLAIRE_EVERY         1.5f
#define SLEIGH_TEAM_PAIRS          4        /* the eight, and Rudolph in front of them (world/sleigh_team.h) */
#define SLEIGH_TEAM_FIRST          78       /* px from the sleigh's middle to the first near reindeer's */
#define SLEIGH_TEAM_STEP_MAX       42       /* from pair to pair, on a wide screen... */
#define SLEIGH_TEAM_STEP_MIN       18       /* ...and never closer than this on a narrow one */
#define SLEIGH_TEAM_AHEAD          6        /* Rudolph, this much further than a fifth pair would be */
#define SLEIGH_TEAM_NOSE           26       /* from Rudolph's middle to past the tip of the red nose */
#define SLEIGH_TEAM_EDGE           4        /* air between the nose and the screen's edge */
#define SLEIGH_STOP_MIN            94       /* the landed sleigh's middle, never nearer the screen's left edge */
#define SLEIGH_BERNIE_IDLE          2.4f    /* left alone he throws one by himself */
#define MAX_GIFTS                  48
#define GIFT_GRAVITY              150.0f
#define THE_END_SECONDS            10.0f    /* "The End" stays (the user: about 10 seconds) */
#define THE_END_FADE_SECONDS        2.2f    /* ...then to black */
#define DEDICATION_FADE_SECONDS     2.5f
#define DEDICATION_HOLD_SECONDS     6.0f    /* no button is read before this */

#endif /* BERNIE_TUNING_H */
