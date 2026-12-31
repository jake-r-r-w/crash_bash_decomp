# Crash Bash Port 1.8.1

The crystal levels in Battle, the Adventure online from your own save, and custom heroes with their own cars and pogo sticks.

**These downloads have no game data.** You need your own copy of Crash Bash, the USA release or the European one. On Windows and
Linux, put your disc image (a .cue with its .bin, a raw .bin or an .iso) next to the program and run it: it copies what it needs once.
On Android it asks for the disc image the first time. Your saves and settings carry over from earlier versions.

## New

- **Crystal levels in Battle.** On Battle's level select, Square changes NORMAL to CRYSTAL: the level's crystal map with its crystal challenge's
  rules, the same for every player and the computer. All 28 levels have one, for up to four players and in teams.
- **The Adventure online from a save made alone.** The host loads their save, the other player picks a hero, and both play the levels as a
  team. It stays the host's own one-player save, with everything won together in it. As in the original's two-player Adventure, only player 1
  walks about in the warp rooms.
- **REPLAY THIS ARENA**, in the Adventure's pause menu, starts a level again at once.
- **Custom heroes with their own rides and props.** In the hero tool, a hero can have its own pogo stick, Ballistix car, race cart, fish,
  mallet, dino or keg, from a 3D model (`.glb`). [How to](https://github.com/jake-r-r-w/crash_bash_decomp/blob/main/herotool/README.md).

## Fixed

- **A lap gained or lost** when another car pushed a racer over the line. The original has this fault too.
- **A custom hero took an original hero's card**: with Bobby picked, nobody could be Crash.
- **A custom hero's mallet**, in Mallet Mash, hit at the hero's head and not at the mallet's.
- **A translation of the launcher** wasn't packed into the downloads. There's none yet, but one that's sent in now will be
  ([how to translate it](https://github.com/jake-r-r-w/crash_bash_decomp/blob/main/docs/TRANSLATING.md)).

## Online

Everyone in an online game needs this same version: 1.8.1 and 1.8.0 can't play together, and the game says so if they try. Everyone also
needs the same disc's data, all USA or all European. If yours was made from the European disc by an older version, and the game says the host's
game data isn't the same, start the game once with your disc image in the same folder as the program, and it makes it again.

## How it's been tested

On each of the three, the release build plays every game mode, and the example hero pack loads. On Windows and Linux it also goes through the
launcher's menus and its CONTROLS page, and a hero with its own ride or prop plays each of its games. On Windows every crystal level is played in
Battle, the bosses are beaten, REPLAY THIS ARENA, save states, achievements and online play pass, and the game comes out the same step by
step under every picture setting. Every game mode and online play pass with the European disc's data too, and every game mode and the bosses with the
remaster on. An update over 1.8.0 was tried in Android's emulator.

Not everything was: the Adventure was played from the start to 31% only, and the Adventure online between copies on one PC, and between Windows and
Linux on it, not yet between two homes.

No Mac version. The Japanese version's data isn't supported.

## Thanks

To [Giuseppe209](https://github.com/Giuseppe209), who found the lap that was gained or lost.

## Licence

The port's own code is MIT. Crash Bash's code and data belong to their respective owners, and nothing here grants any right to the
game. See `LICENSE.txt` in the Windows and Linux downloads, or the repository: it includes SDL3's, zlib's, miniupnpc's, libnatpmp's,
Kenney's, Recomp Achievements', rcheevos', cJSON's, cgltf's and Dear ImGui's licences, and those of the fonts: Lilita One, Inter and Fredoka.
