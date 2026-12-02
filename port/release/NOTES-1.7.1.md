# Crash Bash Port 1.7.1

Fixes for the European disc's languages, from a Spanish player's report, and Battle's levels unlocked from your saves.

**These downloads have no game data.** You need your own copy of Crash Bash, the USA release or the European one. On Windows and
Linux, put your disc image (a .cue with its .bin, a raw .bin or an .iso) next to the program and run it: it copies what it needs once.
On Android it asks for the disc image the first time. Your saves and settings carry over from earlier versions.

**With the European disc, the game makes its copy of the data again the first time 1.7.1 starts**, from the disc image or
CRASHBSH.DAT it was made from. It takes about as long as the first time did. If it's been moved since, the game looks for a disc image next
to the program instead, and if there's none it plays on with the copy it has and tries again next time. From now on an update that reads more of the disc does this by itself.
On Android the disc image you chose the first time usually can't be opened again, so to have the new copy, put the image (or
CRASHBSH.DAT) in the app's folder, Android/data/io.github.jakerrw.crashbash/files.

## The European disc's words

- **Menus in English when the data was made from CRASHBSH.DAT alone.** 43 of the game's words, among them the pause menu, the menu
  after a battle, the EXIT ARENA? and QUIT GAME? questions, YES and NO, and the sound and controller pages, are only in the disc's
  program file, SCES_028.34. The game now looks for it next to CRASHBSH.DAT, or a folder up as on the disc. A copy made without it is made again once it's there. With a disc image it was always there.
- **¡ and ¿.** The rules' ¡ was drawn as an Á, and ¿ wasn't drawn at all (¿SALIR ARENA?). Both are the European font's own now.
- **Keg Kaboom's rules.** COLLECT SHOCKWAVE TO IGNITE POWDER KEGS AT A DISTANCE stayed in English in every language, and its EXIT showed
  that line's translation. Oxide Ride's rules are in Spanish now too, and its space mines line in Italian.

What's still in English is what the European game has only in English: the modes' and arenas' names, the credits and the cheat menu;
and the port's own settings. Every menu was gone through in French, German, Italian and Spanish to check.

## Battle

- **Levels Adventure has unlocked are Battle's from the start.** On the PS1 it took a press of Circle on the level select, and again after
  each visit to Adventure. The level select now opens with the levels of the save with the most unlocked; Circle still adds any the
  other saves have.
- **Circle unlocked only some levels** from a 200% save, and then said there were no more (Tank Wars' first and third only).

## Online

Everyone in an online game needs this same version: 1.7.1 and 1.7.0 can't play together, and the game says so if they try. Everyone
also needs the same disc's data, USA or European. Hero packs have to match, as before.

## How it's been tested

On each of the three, the release build plays every game mode, and the hero packs load. On Windows and Linux it also goes through the
launcher's menus and its CONTROLS page. On Windows a whole Adventure plays through to 200% and loads back the same, the bosses are
beaten, save states, achievements and online play pass, and the game comes out the same step by step under every picture setting; every
game mode and online play pass with the European disc's data too. Every menu was gone through in French, German, Italian and Spanish
for English (161 runs each). The data being made again after an update was tried on Windows and Android: from where it was made, from
a disc image beside the program, and with neither.

No Mac version. The Japanese version's data isn't supported.

## Licence

The port's own code is MIT. Crash Bash's code and data belong to their respective owners, and nothing here grants any right to the
game. See `LICENSE.txt` in the Windows and Linux downloads, or the repository: it includes SDL3's, zlib's, miniupnpc's, libnatpmp's,
Kenney's, Recomp Achievements', rcheevos', cJSON's and cgltf's licences, and the hero tool's Dear ImGui and Fredoka font licences.
