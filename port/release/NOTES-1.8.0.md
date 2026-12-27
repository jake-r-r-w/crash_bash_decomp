# Crash Bash Port 1.8.0

A remaster, in beta: the whole game drawn with *Crash Team Racing Nitro-Fueled*'s models, if you own that game too. And a new launcher over
the game itself, which anyone can translate.

![Jungle Bash, a line wiping between the original's look and the remaster's](https://raw.githubusercontent.com/jake-r-r-w/crash_bash_decomp/v1.8.0/docs/screenshots/remaster-compare.webp)

**These downloads have no game data.** You need your own copy of Crash Bash, the USA release or the European one. On Windows and
Linux, put your disc image (a .cue with its .bin, a raw .bin or an .iso) next to the program and run it: it copies what it needs once.
On Android it asks for the disc image the first time. Your saves and settings carry over from earlier versions.

## The remaster (beta)

**Windows only for now.** With the files of *Crash Team Racing Nitro-Fueled*, the port can draw Crash Bash with that game's models,
textures and effects. Only the picture changes: the game underneath plays exactly as before. It's off until you turn it on, and **F3**
swaps between the two looks as you play.

![Space Bash, Dante's Dash, El Pogo Loco and the opening, remastered](https://raw.githubusercontent.com/jake-r-r-w/crash_bash_decomp/v1.8.0/docs/screenshots/remaster-clip.webp)

- **The heroes.** All eight, on foot and on everything they ride or hold, moving as the original's do. Their eyes blink and look
  about, their hands hold what they carry, the steering wheels turn and the tanks' guns kick.
- **The bosses.** Papu Papu, the Bearminator, Komodo Joe and Moe, and Nitros Oxide with his ship. Ripper Roo too.
- **Every arena**, with its crystal arenas and the Tie-Breaker, and moving water, goo and lava, swaying plants and creatures about.
- **The warp rooms, the menus and the cutscenes**, the masks' speeches among them.
- **The light.** Real shadows, firelight, glow and haze.

**To turn it on** you need the PlayStation 4 game with its 1.21 update, unpacked on your PC, and a real graphics card. The part that's read is
its `archives` folder, about 23 GB, full of `.pak` files. A disc or a `.pkg` can't be read as it is.

1. In the launcher, go to **SETTINGS**, then the **GAME** page.
2. Choose **NITRO-FUELED FOLDER** and pick the `archives` folder. It can stay wherever it is. The row then says FOUND. If it says PART FOUND
   and your update is in a folder apart, choose the row again and pick that one too.
3. Turn on **REMASTER (BETA)**, and press **PLAY**. The first time it takes a quarter of a minute or more to make everything ready, and each level a
   little longer the first time it's played. After that it's quick.

None of Nitro-Fueled's files are in these downloads, and yours are only read, never changed. What's made from them is kept beside your saves
and settings, up to about a gigabyte, and is safe to delete.

**It's a beta, and some things still look rough.** Some pieces are the original's still: the flat pictures at the top of the screen, for one, and a few parts
the ball bounces off, whose shape matters. A hero pack's own hero stays as it is. Limbs that stretched like a cartoon's
stretch less, as the new models keep their lengths.

## The launcher

![The launcher's PLAY tab, over the game's demo](https://raw.githubusercontent.com/jake-r-r-w/crash_bash_decomp/v1.8.0/docs/screenshots/launcher-play.jpg)

- **Redone, over the game itself**, which plays a demo behind it. PLAY, ONLINE, SETTINGS, CREDITS and QUIT, by controller, keyboard,
  mouse or touch.
- **Settings show as you change them.** The VIDEO page zooms in on a hero, the PlayStation's picture on the left and yours on the right,
  and Square shows the original's setting in the whole game.
- **It can be translated.** Its words are a text file, `lang/en.txt` beside the program: copy it, change the words and choose it with LANGUAGE.
  [How to](https://github.com/jake-r-r-w/crash_bash_decomp/blob/main/docs/TRANSLATING.md). The game's own words are the disc's, as before.
- **Esc quits it**, unless you've set Esc to a control.
- **EXIT on the main menu goes back to the launcher** on one press.

## Online

- **BALLISTIX CAMERA**, on the GAME page: in online Ballistix, the camera can sit behind your own player instead of at the original's side. It's
  each player's own choice.
- Everyone in an online game needs this same version: 1.8.0 and 1.7.1 can't play together, and the game says so if they try. Everyone
  also needs the same disc's data, USA or European. Hero packs have to match, as before. The remaster doesn't: it's each player's own.

## Fixed

- **A crash in the warp rooms**, coming back to one before its gateways were set up.
- **Crashball's scoreboards** jumped up and down as they flashed at 60 and 120 FPS. They stay still now.
- **No window.** If the game's window can't be made, it now says so and why, where it crashed before.

## How it's been tested

On each of the three, the release build plays every game mode, and the hero packs load. On Windows and Linux it also goes through the
launcher's menus and its CONTROLS page. On Windows the bosses are beaten, save states, achievements and online play pass, and the game
comes out the same step by step under every picture setting; every game mode and online play pass with the European disc's data too. An
Adventure was played from the start to 68%, but not on to 200% as for earlier versions. With the remaster on, every game mode plays and the bosses are beaten,
and the game underneath comes out the same step by step. An update over 1.7.1 was tried in Android's emulator, where all of Android's
tests ran.

No Mac version. The Japanese version's data isn't supported.

## Thanks

To [Giuseppe209](https://github.com/Giuseppe209), for the three fixes above, and [marksam95](https://github.com/marksam95), for online Ballistix's
camera.

## Licence

The port's own code is MIT. Crash Bash's code and data belong to their respective owners, and nothing here grants any right to the
game. See `LICENSE.txt` in the Windows and Linux downloads, or the repository: it includes SDL3's, zlib's, miniupnpc's, libnatpmp's,
Kenney's, Recomp Achievements', rcheevos', cJSON's, cgltf's and Dear ImGui's licences, and those of the fonts: Lilita One, Inter and Fredoka.
