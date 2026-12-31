# Crash Bash Port 1.8.2

The game keeps itself up to date from here on: this is the last version you need to download yourself on Windows and Linux.

**These downloads have no game data.** You need your own copy of Crash Bash, the USA release or the European one. On Windows and
Linux, put your disc image (a .cue with its .bin, a raw .bin or an .iso) next to the program and run it: it copies what it needs once.
On Android it asks for the disc image the first time. Your saves and settings carry over from earlier versions.

## New

- **Updates by itself**, on Windows and Linux. As the game starts it asks GitHub whether there's a newer version, fetches and checks it, and starts
  again with it. Never while you're playing: then it's put in place at the next start. Nothing about you is sent. **AUTO UPDATE**, on the
  launcher's GAME page, turns it off. A game that RecompLauncher installed is left to RecompLauncher, and on Android you still install each version yourself.
- **Game data from the European disc makes itself again** when an update needs it. The game now keeps the disc's own files for that (about 110 MB),
  so your disc image can go.

## If you play with the European disc

Data made by an older version is made again at the first start, from the disc image it came from, or one next to the program, or one with Crash Bash
in its name in your downloads, documents or on your desktop. If there's none, the launcher says so: choose **REMAKE GAME DATA**, on its DATA
page (GAME on Android), and pick your disc image, once.

## Online

Everyone in an online game needs this same version, and the same disc's data, all USA or all European. If a join is refused because your data is an
older version's, the game now says so.

## How it's been tested

Updating itself was tried on Windows and Linux with a pretend release: from the launcher and after a game, and left alone by a download that's wrong,
cut short or can't be put in place. On Windows it was tried from GitHub too, a copy taken for 1.8.0 becoming 1.8.1. Data from the European disc was made again
on all three.

On each of the three, the release build plays every game mode, and the example hero pack loads. On Windows and Linux it also goes through the
launcher's menus and its CONTROLS page, and a hero with its own ride or prop plays each of its games. On Windows every crystal level is played in
Battle, the bosses are beaten, REPLAY THIS ARENA, save states, achievements and online play pass, and the game comes out the same step by
step under every picture setting. Every game mode and online play pass with the European disc's data too, and every game mode and the bosses with the
remaster on. An update over 1.8.1 was tried in Android's emulator.

The Adventure wasn't played through for this version, and the Adventure online hasn't been played between two homes yet.

No Mac version. The Japanese version's data isn't supported.

## Licence

The port's own code is MIT. Crash Bash's code and data belong to their respective owners, and nothing here grants any right to the
game. See `LICENSE.txt` in the Windows and Linux downloads, or the repository: it includes SDL3's, zlib's, miniupnpc's, libnatpmp's,
Kenney's, Recomp Achievements', rcheevos', cJSON's, cgltf's and Dear ImGui's licences, and those of the fonts: Lilita One, Inter and Fredoka.
