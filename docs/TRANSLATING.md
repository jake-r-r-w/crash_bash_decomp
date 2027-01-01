# Translating the launcher

The menu the PC port opens with (the launcher: [PORT.md](PORT.md), The launcher) has all its words in one text file, so anyone can
put it in their language without building anything. The game's own words aren't in it: they're the disc's, and the European disc
already has English, French, German, Italian and Spanish.

Translations are made by people who speak the language. None is machine-written. The repo has English, and what people have sent in:

| Language | File | Translator |
|---|---|---|
| Spanish (Español) | `es.txt` | CRASHARKI |

## Making one

1. Beside the game (`crashbash.exe`, or `crashbash` on Linux) is a `lang` folder with `en.txt` in it. Copy it in the same folder,
   named for your language: a two-letter code, with the country after it where that matters (`fr.txt`, `es.txt`, `pt-BR.txt`,
   `zh-TW.txt`).
2. Open it in any text editor and save it as UTF-8 (most do by default).
3. Change the words after each `=`. Leave the name before it as it is.
4. Start the game. Your language is on the CREDITS tab, with how much of it is done, and on the SETTINGS tab's GAME page as
   LANGUAGE: choose it there. Change the file and choose it again to see the change.

## The file

```
# a note for you, which the game skips
tab.play = PLAY
online.players = {1}, {2} players
router.open = Players elsewhere join with the code {1}.\n\nOn your network, the game shows by itself.
```

- `language` is your language's name for itself (Français, Español), and `translator` your name, as you want it on the CREDITS tab.
- `{1}` and `{2}` are filled in by the game: a number, a name or an address. Keep them, in the place your language needs them.
- `\n` starts a new line.
- A line you leave out, or leave empty after the `=`, shows in English, so a file can be sent half done.
- Lines starting with `#` are notes, about the lines under them.
- The menu's fonts have the Latin, Greek and Cyrillic letters; other scripts show as boxes for now. Say so when you send it, and the
  fonts can be added to.
- Words in capitals are capitals in English because the menu's style has them so. Do what reads right in your language.
- Keep a line about as long as the English where you can: the rows are a set width. A row's value that's longer gets more of the row, then
  smaller letters; its title gets smaller letters, then a second line.

## Sending it in

Open an issue at [github.com/jake-r-r-w/crash_bash_decomp](https://github.com/jake-r-r-w/crash_bash_decomp/issues) with the file,
or a pull request adding it as `port/assets/lang/<code>.txt`. Once it's in, every release carries it: in its `lang` folder on
Windows and Linux, inside the app on Android.

When the launcher gets new words, they're added to `en.txt`, and show in English in every other file until its translator adds them.

## For the code

The words are looked up by name (`text("tab.play")` in `port/platform/launcher.cpp`; `port/platform/launchertext.cpp` reads the
files). A new word is a line in `port/assets/lang/en.txt`, which is built into the program (`port/assets/lang/embed.cmake`), so
English is always all there. The language chosen is `launcher_language` in `settings.ini`.
