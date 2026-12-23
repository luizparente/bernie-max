# Bernie Max and the Rescue of Santa Claus

An 80's-arcade platformer in C11 and SDL2, with modern pixel art and Super Mario Bros / Alex Kidd style play. Santa has been taken: run, jump, punch and throw snow through the house, a frozen forest, a lava cave, a frozen lake, the sky, a candy village, the elves' toy workshop, a blizzard-swept mountain pass, an abandoned mine, a clocktower, hot springs and the Snow Queen's halls to get him back.

Everything is made by the code itself: no image, sound or music files.

## Easy Install & update

No need to download the code first: one line in a terminal builds the game into **one file**, `bernie-max` (`bernie-max.exe` on Windows), in the folder you are in. It checks what the machine is missing, builds in a temporary folder and deletes everything but that one file (details in "One-click build" below).

**Install** (Linux and macOS):

```sh
curl -fsSL https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/install/install.sh | bash
```

**Install** (Windows, PowerShell):

```powershell
irm https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/install/install.ps1 | iex
```

**Update to the latest version** (run it in the folder that holds the game):

```sh
curl -fsSL https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/update/update.sh | bash
```

```powershell
irm https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/update/update.ps1 | iex
```

- **The update removes the current program and installs the latest one; your progress and settings are kept** (`.bernie-max.json`, beside the game). The old program is only set aside until the new one is built: if the update fails (no network, a build error, Ctrl-C) it is put back, so a failed update never leaves you without the game. With no game in the folder it is a plain install.
- A game that is somewhere else: `... | bash -s -- /path/to/bernie-max` (Linux and macOS), or set `BERNIE_MAX_OUT=C:\path\bernie-max.exe` before the Windows line.
- To remove the game, see "One-click build" below (`scripts/uninstall/`; your progress is kept unless you ask for `--purge`).
- Both lines fetch what is on GitHub's `master` branch, so they give the version that has been pushed there.

## Build & run

Needs a C11 compiler, `make`, `pkg-config` and the SDL2 development files.

```sh
make run NO_TESTS=1     # build and play the current code at once
make run                # build, run every test and the coverage gate (a few minutes), then play
make stage STAGE=house  # start straight in one stage (house, frozen-forest, ember-caverns, glimmer-lake, ...)
make test               # unit tests, no display needed
make clean              # remove build/ but keep your progress (build/.bernie-max.json)
```

The game always runs fullscreen. Your progress and money are saved beside the executable in `.bernie-max.json`.

## Controls

| Action | Keyboard | USB controller |
| --- | --- | --- |
| Move | Left / Right, A / D | Direction pad |
| Jump (hold for higher, press again in the air for a somersault) | Z, Space, Up, W | B, or Up |
| Climb a ladder, duck, pick up or swap an item | Up / Down, S | Direction pad |
| Punch | X, J, Ctrl, Alt | A (see below) |
| Throw snow, a cane, the boomerang, a fireball | Shift | A |
| Pause menu | Esc | Start |
| Menus: choose | Enter, Space, Z, X | Select, Start, A or B |
| Hitbox overlay | F1 | |

Flying the biplane (Aurora Ridge): Up / Down to climb and dive, Right to speed up, Left to throttle back.

A USB controller works in any port with nothing to set up. It has one attack button, so **A** does the first thing that applies: use the item in his hand, else throw a snowball if he is on snow, else punch.

## Stages

1. **The house and the Frozen Forest**: start in the living room and walk out through the kitchen door.
2. **Ember Caverns**: a lava cave, with the Fire Lantern.
3. **Glimmer Lake**: slippery ice, thin ice that breaks, and the Icy Sword.
4. **Aurora Ridge**: Bernie flies a red biplane.
5. **Gingerbread Village**: a candy street that ends in a boss fight, with the Pop Cannon.
6. **The Elf Workshop**: a toy factory, with the Clockwork Yo-Yo. Here Bernie finds his little sister **Claire**, who joins him for good and helps him fight.
7. **Blizzard Pass**: a mountain pass at midnight, with a headwind, rolling snowballs, a skeleton garrison and the Winter Staff.
8. **Abandoned Mine**: a pitch-dark mine lit only by his own lamp, a runaway cart, falling rock, gremlins, bats and golems, with the Miner's Torch.
9. **Icebound Wreck**: a pirate galleon frozen in a bay and listing to one side, with rolling cargo, ghost parrots and cannoneers, and a ghostly bow and arrow.
10. **Glacier Slide**: Bernie and Claire ride a sledge down a snow mountain, ahead of an avalanche.
11. **Reindeer Stables**: a lantern-lit timber stable with scarecrows, crows and stablehands, rotted floorboards, five trapped reindeer calves to free, and the Golden Reins to lasso iron rings and swing across the paddock.

12. **Snow Fort**: a fortress of packed snow at twilight, with drawbridges, catapults, five caged pups and the Holly Shield.
13. **Arctic Falls**: a frozen river and a tiered waterfall, with the Narwhal Harpoon, penguin troopers, piranhas, walruses and five trapped seal pups.
14. **The Clocktower**: gears, pendulums and clock hands, with the Chrono Pocket Watch that stops time around him.
15. **Hot Springs**: steam, geysers and baby snow monkeys, with the Silver Crane Fan (hold jump in the air to glide).
16. **Snow Queen's Halls**: a palace of mirrors and chandeliers, with the Sunlight Hand Mirror.
17. **Secret Catacombs**: dark tunnels under the palace, and whoever is locked up at the bottom of them.
18. **Cold Cemetery**: fog, tombs, ghosts and the last of the Evil Witch.

Finishing a stage starts the next one at once. The map is in the pause menu.

## Credits

Made by Luiz Parente, built piece by piece with Claude.
