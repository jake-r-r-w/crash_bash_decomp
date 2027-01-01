# Crash Bash Port 1.9.0

The launcher in Spanish, controller buttons drawn in the game's own style, and a steadier remaster.

**These downloads have no game data.** You need your own copy of Crash Bash, the USA release or the European one. On Windows and
Linux, put your disc image (a .cue with its .bin, a raw .bin or an .iso) next to the program and run it: it copies what it needs once.
On Android it asks for the disc image the first time. Your saves and settings carry over from earlier versions.

If you have 1.8.2 on Windows or Linux, the game fetches this version by itself.

## New

- **The launcher in Spanish**, translated by CRASHARKI. Choose it with **LANGUAGE** on the launcher's GAME page, or on the CREDITS tab.
  Anyone can add a language: the CREDITS tab says how.
- **Controller buttons in the game's own style**, drawn by CRASHARKI. With an Xbox, Nintendo or Steam Deck controller, the buttons the
  game shows you (on each game's controls page, for one) are that controller's, in the look of the PlayStation ones the game always had, in place of
  the smooth modern ones. Keys and the mouse keep theirs.
- **The launcher fits longer words.** A setting's long name or value gets the room it needs, so a translation doesn't have to be cut short.
- **The memory card's import and export can be translated**: the export's window and everything said after.

## The remaster (beta)

Still Windows only, and still a beta. It flashes and jumps much less:

- Scenery near a moving camera no longer throws a shadow over half the picture for a moment: the first cutscene's room went bright and
  dim, and the shadows in Sky Balls went faint all at once.
- Several of the same thing on screen (balloons, barrels, asteroids, a floor's panels) each move smoothly from where they were.
- Fires change in every picture and stand in their bowls, and sparks, snow and lights move smoothly.
- What the heroes ride is the game's size and seats its rider, and the heroes fall, stand and hold their arms as the original's do.

## Fixed

- The main menu's **EXIT** went back to the launcher and then straight into the game again, if the remaster had been making its models
  ready when you pressed PLAY.
- On the CREDITS tab, a translator's name could hang out of its language's card.

## Online

Everyone in an online game needs this same version, and the same disc's data, all USA or all European.

## How it's been tested

On Windows, the release build plays every game mode, every crystal level in Battle and the bosses, and goes through the launcher's menus, its
CONTROLS page and the mouse. REPLAY THIS ARENA, save states, achievements, the players screen, a hero's own rides and props, updating itself and
online play pass, and the game comes out the same step by step on every machine. On Linux it plays every game mode, goes through the launcher's
menus and its CONTROLS page, and updates itself, and the example hero pack and a hero's own rides and props pass. On Android it was installed over
1.8.2 in the emulator.

Not tried on these downloads: the European disc's data, the remaster (its changes were checked in motion, scene by scene, as they were made),
the game coming out the same under every picture setting, and the game modes on Android. The Adventure wasn't played through for this version,
and the Adventure online hasn't been played between two homes yet.

No Mac version. The Japanese version's data isn't supported.

## Licence

The port's own code is MIT. Crash Bash's code and data belong to their respective owners, and nothing here grants any right to the
game. See `LICENSE.txt` in the Windows and Linux downloads, or the repository: it includes SDL3's, zlib's, miniupnpc's, libnatpmp's,
Kenney's, Recomp Achievements', rcheevos', cJSON's, cgltf's and Dear ImGui's licences, and those of the fonts: Lilita One, Inter and Fredoka.
