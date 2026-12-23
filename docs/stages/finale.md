# The finale: catacombs, the Evil Witch, the Cold Cemetery, the sleigh, The End

Built 2026-12-22, after the user approved the art sheets, the script and the fight design ("approved, go ahead and build it"). First round of play feedback answered the same day (below); waiting for the user to play it again.

## The user's brief, word for word (2026-12-22)

> also, let's make it so that the end of Snow Queen's Halls has a dark hole that Bernie and Claire fall into. underneath, very dark and secret catacombs that have reduced visibility, and lead to a secret chamber after ~1 minute of gameplay. this chamber is dark, have some skulls on the ground (only a few), some torches on the walls that help bring visibility up a little, and that's where Bernie and Claire find Santa Claus, locked inside a cage. when they find him, Bernie says "Santa! What happened to you?", and then Santa Claus goes on to explain he was put under a sleeping spell by the Evil Witch, who locked him up and cast a spell across the entire North Pole, causing all of his friends to go into a deep transe. you must reword the dialog in a way that the storytelling is engaging and captivating for small kids. in the end, Santa asks for help out of the cage, and just about when Bernie hits the cage, the Evil Witch appears for a semi-final boss match. She comes in laughing and tell Bernie and Claire they made a mistake to come into her secret chambers, and that they're in for a lesson they will never forget. again, reword this to make the script engaging for small kids. also, remember the which appeared once in the stage of the airplane, but you will have to redesign her to improve the visuals, those sprites suck. you should use the same sprite on both stages. you cna go creative in this boss match and define what happens, but after a long fight between the two, the Evil Witch says "Stubborn children! You really wanted to make it to the naughty list, didn't you? Well, now you've got it!" (please correct the grammar), and then she flyes away. Bernie and Claire go on and save Santa Claus, who tells them that the witch is not gone for good, and that bernie and claire still need to go after her to send her away once and for all. in the meantime, Santa says he has to go find his elves for help, and that he'll be back to help them against the witch. then santa runs away. a secret passage opens up in the secret chamber after Santa is gone, and Bernie and Claire go though it to get to the next level. the next level will be the last, and we'll rename it to be the "Cold Cemetery". the whole theme of this level is a cemetery with evil crows, ghosts, skeletal remains, tombs everywhere. it is dark and foggy. zombies that only have the upper half appear crawling out of the ground as Bernie and Claire walk around with a 20% probability. in the end, the Evil Witch appears again, for one last boss fight. this time she still attacks bernie and claire the same way as before, but she also summons skeletons and zombies from the ground to get them. after a hard struggle, she collapses onto the ground and concedes the victory to Bernie and Claire, saying something along the lines of "Okay, okay, I give up! The Christmas Spirit is way too strong to be defeated. I'm outta here, don't you ever come looking for me again!" and then she flies away. when she does, Santa flies in on his sleigh and his magic reindeer, and tells Bernie and Claire he is very proud of them for sendind the Evil Witch away. then, he says they saved Christmas, and he couldn't be more proud. he then invites them both on to the sleigh, and they fly off to the next scene. the next scene is just Santa, Bernie, and Claure, riding on Santa's sleigh pulled by his magin reindeer, and santa tells bernie and claire to throw everyone's presents, because they're waiting. so this stage is about Bernie and Claire picking up presents from Santa's bag and throwing them out of the sleigh. this goes on for about 30 seconds, and then everyone flyes off screen, and a very magical Christmasy effect appears on the screen, writing "The End". this message stays for about 10 seconds, and then the screen fades out to black, and then a ne wmessage appears in white font saying "To my dear son Bernard, and my dear daughter Claire, who are the most wonderful present I could ever ask for. I will love you forever." and at the bottom-right corner, the signature "Dad"
>
> you will need to think very deeply about EVERYTHING detailed here,  because there are no room for errors. the animations have to be top notch. you will need to play the role of an award-winning Disney animator and create the best possible animations you can in 2D, with the best possible graphics, sprites, visual effects, and everything else. make it so that every part of what is described here can be played with the `make run stage` command so i can test each part for feedback. go. please do not disappoint me. now is your chance to redeem yourself from all past mistakes.

## Requirements ledger

| # | Requirement |
| - | ----------- |
| 1 | Snow Queen's Halls ends in a dark hole; Bernie and Claire fall in |
| 2 | Catacombs below: very dark, secret, reduced visibility, about 1 minute of play |
| 3 | Secret chamber: dark, a few skulls on the ground, wall torches that lift the visibility a little |
| 4 | Santa Claus locked in a cage there |
| 5 | Bernie says "Santa! What happened to you?"; Santa explains: a sleeping spell by the Evil Witch, who locked him up and put the whole North Pole's friends in a deep trance. Reworded to captivate small children |
| 6 | Santa asks for help out; as Bernie hits the cage the Witch appears, laughing, with a threat (reworded for small children) |
| 7 | The Witch redesigned (the Aurora Ridge one "sucks"); the same sprite in both places |
| 8 | Semi-final boss fight, long; its content is Claude's choice |
| 9 | Then her line about the naughty list (grammar corrected); she flies away |
| 10 | They free Santa: she is not gone for good, they must go after her; he fetches his elves and will be back; he runs off |
| 11 | A secret passage opens after he has gone; through it to the last level |
| 12 | Last level "Cold Cemetery": evil crows, ghosts, skeletal remains, tombs everywhere, dark and foggy |
| 13 | Upper-half zombies crawl out of the ground as they walk, 20% probability |
| 14 | Final boss: the Witch attacks as before and also summons skeletons and zombies from the ground |
| 15 | She collapses and concedes (the "Christmas Spirit is way too strong" line), flies away |
| 16 | Santa flies in on sleigh and magic reindeer, is very proud, they saved Christmas, invites them aboard, they fly off |
| 17 | Sleigh scene: Bernie and Claire take presents from Santa's bag and throw them out, about 30 seconds; Santa tells them everyone is waiting |
| 18 | Everyone flies off screen; a magical Christmas effect writes "The End", about 10 seconds |
| 19 | Fade to black; white text (2026-12-23: "lovely daughter", was "dear daughter"): "To my dear son Bernard, and my lovely daughter Claire, who are the most wonderful present I could ever ask for. I will love you forever."; bottom right: "Dad" |
| 20 | Every part playable from the command line on its own (`make stage STAGE=<key>`) |
| 21 | Animation and art of the highest quality |

Text in 19 is the user's own and is used exactly as written.

## Art (approved 2026-12-22)

`make art-sheet STAGE=finale` paints six sheets into `build/art/`: `finale-witch` (old beside new, nine poses), `finale-santa` (nine poses and the cage), `finale-catacombs`
(the dark hole, the catacombs, the chamber, her arrival, the first fight, the way out), `finale-cemetery` (walking in, the last fight, the Grave Crawler, ghost, tombs),
`finale-sleigh`, `finale-ending` ("The End" and the dedication). Painters: `render/draw_toon` (the rig brush), `draw_witch_rig`, `draw_santa`, `draw_cage`, `draw_zombie`,
`draw_ghost`, `draw_tombs`, `draw_reindeer`, `draw_sleigh`, `draw_the_end`, `draw_dedication` (its own mixed-case letters: the game font has capitals only), `draw_hex`,
`draw_dark_hole`, `draw_crypt_props`, `draw_darkness` (shared with the mine), `backdrop_{catacombs,cemetery,flight}`, `sprite_{catacomb,cemetery}_tiles`. Skeletons (Blizzard Pass) and crows
(Reindeer Stables) are the existing ones.

## Script (approved; world/finale_script.c)

The game's dialog box shows capitals.

Chamber:
- BERNIE: "Santa! What happened to you?"
- SANTA: "Bernie? Claire? Oh my jingle bells... you found me!"
- SANTA: "The Evil Witch crept down my chimney with a sleepy spell, all sparkly and green."
- SANTA: "One yawn... then another... and when I woke up, I was locked in here!"
- SANTA: "Then she cast it over the whole North Pole. My elves, my reindeer, all my friends..."
- SANTA: "...are wandering about in a deep, deep trance. They don't even remember Christmas!"
- SANTA: "Please, help me out of this cage!"

Bernie hits the cage:
- WITCH: "Hee hee HEE! Well, well! Two little mice sneaking into MY secret chambers?"
- WITCH: "Big mistake, sweeties! I'm going to teach you a lesson you will never, EVER forget!"

After the fight:
- WITCH: "Stubborn children! You really wanted to make it onto the Naughty List, didn't you? Well, now you've got it!"

Santa freed:
- SANTA: "Ho ho! You did it! But listen closely, my brave friends..."
- SANTA: "She isn't gone for good. You must go after her and send her away once and for all!"
- SANTA: "I have to go and find my elves. I'll be back to help you. Be brave!"

The cemetery, when she comes back (the user, 2026-12-23; two boxes, then the fight):
- WITCH: "Ah, you again! I knew you'd come trick-or-treating again!"
- WITCH: "You won't get away so easy this time!"

The cemetery, after the last fight:
- WITCH: "Okay, okay, I give up! The Christmas Spirit is way too strong to be defeated."
- WITCH: "I'm outta here, and don't you EVER come looking for me again!"

Santa arrives:
- SANTA: "Ho ho ho! Bernie, Claire, you sent that Witch packing. I am so very proud of you!"
- SANTA: "You saved Christmas, and I couldn't be more proud. Climb aboard!"

On the sleigh:
- SANTA: "Grab the presents from my sack and toss them out. Everyone is waiting!"

The dedication is the user's own text, used exactly as written (ledger 19).

## The play (approved)

- Semi-final fight: three rounds, each faster. She throws hexes (jump them), swoops low (duck), and shakes skulls loose from the arch. After each round's tricks she sinks low and
  dizzy: three blows with any weapon, the fist or a somersault end the round. At any other time her ward rings a blow off.
- Final fight: the same, four rounds, and between her tricks she raises skeletons and Grave Crawlers.
- The 20%: each new four-tile stretch of ground walked has a 20% chance of a Grave Crawler coming up.
- Nothing of hers ever takes him: a hex, a skull or her broom only shoves him (the user, 2026-12-22: dying at her touch is not a mechanic of this game). The fight cannot be lost.
- She is hurt only while she is dizzy; the screen says so (`draw_witch_meter`: her name, one pip a blow left, "shielded - wait till she is dizzy" / "dizzy! hit her now!", an arrow over her), and a blocked blow shows two violet ward rings. All fifteen weapons hurt her (`tests/test_finale.c`).
- Measured with a bot: the catacombs walk is 40 to 65 s without stopping; a fight with no blow missed is 50 s (first) and 68 s (last).

## Play feedback, round one (2026-12-22)

| The user said | What was done |
| --- | --- |
| the torches are attached to nothing and seem to float | each stands on a wooden post on the floor (`draw_pole_torch`) |
| Santa looks sloppy, his arm goes over his head; cuter, more Disney-like | redrawn in shaped parts (`santa_art.c`); no gesture crosses his face (test) |
| Bernie dies sometimes when touching the witch | contact death removed, and her other hits with it |
| fifty hits and no damage, not clear where to hit | the meter, the arrow and the ward rings; the rule of the fight is unchanged |
| the zombies and the moon need a facelift | `zombie_art.c` / `draw_zombie.c`; `draw_moon.c` |
| the clouds look like stains, the last moon is boring | `draw_night_cloud.c`; the same moon in a warm look on the ride |
| the reindeer look terrible, their animation must be 100 times better | `reindeer_art.c` / `draw_reindeer.c`: an eight-key gallop, and breathing, blinking, pawing when landed |
| the houses, the northern lights, the whole ride scene | `backdrop_flight.c` rebuilt: `draw_night_{aurora,peaks,village,cottage}.c` |
| "this evil castle can be removed from the map art" | the Krampus Keep scenery and its purple ground removed (`map_scenery.c`, `map_land.c`, `map_props.c`) |

The night skies paint tens of thousands of pixels: they go through `render/draw_layer` (a sheet in memory, uploaded once a frame), 2 to 3 ms a frame instead of 40 in the software renderer.

## Play feedback, round two (2026-12-23)

| The user | What was done |
| --- | --- |
| "the secret catacombs can be darker in the parts there's no light" | `DARK_DEPTH` 256 (`draw_chamber.c`) |
| "let's try 50% darker than what it is now" (the catacombs) | the unlit parts measure half as bright on screen: `DARK_DEPTH` 268 and `DARK_RGB` (`draw_chamber.c`); the mine is unchanged |
| "let's see if we can improve these ghsts too" (a checkerboard tail) | redrawn: round sheet, raised mitten hands, fanged grin, one tail that fades away smoothly (`draw_ghost.c`, `toon_fade`), a faint light of its own; size and behaviour unchanged. Shown old beside new, awaiting the user's OK |
| "ALL items must also engage with ... breakable walls and blocks, levers, and ... santa's cage" | every lever, valve, switch, cage and ornament is struck through `world/game_thing_blows.[ch]` (`test_breaks.c`) |
| "I hate what you've done to help the player know they've hit the witch. remove the effects around the witch. the health bar and warnings can stay, but reduce font size by half ... also have it in the previous boss" | ward rings and arrow removed; one boss bar for both bosses (`draw_boss_meter`, `draw_witch_meter`, `draw_tank_meter`), letters half size (`render/text_small`). Her dizzy stars and hit sparks stay |
| the smaller doors behind the big ones "move left, but then snap back" | the far vault shifts by a bounded amount with the camera, no wrap (`backdrop_catacombs.c`); the cemetery moon had the same snap and now stands still |
| "look how awful this santa claus is": head one way, body the other; the far arm in front; "look at his hat" | he faces three-quarter right: near side left (`draw_santa.c`); the hat is one piece with its fold and pom (`santa_art.c`) |
| "these snowmen and pinetrees can be much improved" | the town uses the forest's own pine and snowman painters (`draw_night_pine`, `draw_night_snowman`, `draw_night_stamp`), dressed with bulbs, star and scarf |
| "the glow around the moon ... should be more faded, and have a gradient" | light added to the sky, fading smoothly to nothing over `GLOW_REACH` radii (`draw_moon.c`, now the game's shared glow, `render/soft_glow.h`, on every light) |
| "To my dear son bernard, and my lovely daughter Claire" | "dear daughter" is now "lovely daughter" |

## Play feedback, round three (2026-12-23)

| The user | What was done |
| --- | --- |
| "when the witch appears for the last fight, let's make her say something along the lines of 'ah, you again! ...'" | `TALK_RETURN`, phase `FIN_THREAT` in the cemetery too; the dead do not shove him while she talks |
| "the catacombs are a tad too dark. increase lighting only by 5%" | `DARK_DEPTH` 268 to 264 (`draw_chamber.c`): measured +4.4% over the whole picture, +6% where no light falls |

## Testing each part

`make stage STAGE=<key>`, or `./build/bernie-max --stage <key>`:

| Key | Starts at |
| --- | --- |
| `dark-hole` | the end of Snow Queen's Halls, a few steps short of the doors |
| `catacombs` | the whole level, from the fall |
| `secret-chamber` | just outside Santa's chamber |
| `witch-fight` | the first fight, talk already done |
| `cold-cemetery` | the whole last level |
| `witch-showdown` | just short of her return |
| `sleigh-ride` | the presents |
| `the-end` | "The End" and the dedication |

## Where it lives

`world/finale*.c`, `world/game_{finale,chamber,showdown,sleigh_ride,witch_fight,graveyard,dark_hole}.c`, `world/level_{finale,catacombs,cemetery}.c`, `npc/{witch_boss,zombie,ghost}.c`,
`presentation/fx_{finale,dead,witch_boss,dark_hole}.c`, `sound/sfx_{finale,witch_boss,zombies,ghosts,dark_hole}.c`, `sound/music_{finale_band,crypt,cemetery,sleigh}.c` (six tracks).
Tests: `tests/test_finale.c`, `tests/test_finale_creatures.c`, `tests/sdl/test_finale_draw.c`. Phases are one line in `world/finale.h`.

## Judgement calls (not confirmed by the user)

- The four `coming_soon` stages that stood on the world map were removed; the two finale stages took their places.
- The catacombs' dead are skeletons only (no bats or other creatures). No snow in either stage.
- The dark hole opens under them a few steps after the Halls' pole; they are scripted to stand together and drop.
- They hop back from the bursting cage and out of the landing sleigh's way.
- Claire fights the dead but does not aim at the Witch. Bernie throws a present by himself if no button is pressed.
- The extra test keys above beyond the two stage keys.
- The torches stand on posts (the user offered posts or hanging).
- The witch meter stays (the user, 2026-12-23); her dizzy stars and hit sparks were left, only the rings and arrow were "effects around the witch" that were added.
- The Halls' mirror sockets still need the Mirror's sunbeam (optional coin routes, not levers).
- Still on the map and never built as stages: the red-roofed tower in the middle ("Santa's Cell"). Not asked, so it stays.

## 2026-12-23: the whole team, and the sleigh

The user: "you're missing some reindeers at the end. especially Rudolph with the red nose at the forefront", then "can you make the sleigh prettier also?".

- Nine reindeer: eight in four pairs and Rudolph alone in front, his nose lit by `soft_glow`. Drawn at 3/4 of their old size (new small stamps); `world/sleigh_team.h` closes the pairs up on a narrow screen. Approved.
- The sleigh keeps its original drawing, only smaller (`SLEIGH_SIZE` 0.78). Every redesign was refused: scrolls and lantern, pine garland, fur and bells, and then quilted, boarded and panelled reds ("I DID NOT ask for texture... you're trying too complex"). "I'll stick to the original sleigh design, just with the new size, the children inside it instead of on top of it."
- The riders stand in it: `SLEIGH_FLOOR` / `SLEIGH_FLOOR_UP` 10, Claire `SLEIGH_CLAIRE_UP` 2 higher; a present held low is drawn behind the near side.
