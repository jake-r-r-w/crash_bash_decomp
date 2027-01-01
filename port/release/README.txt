CRASH BASH PORT - version @VERSION@

A native 64-bit @SYSTEM@ version of Crash Bash, built from the decompiled source
at https://github.com/jake-r-r-w/crash_bash_decomp. It isn't an emulator.

This download has no game data. You need your own copy of Crash Bash, the USA
release (SCUS-94570) or the European one (SCES-02834). With the European disc
it plays in English, French, German, Italian or Spanish, with that disc's own
art, logos and speech: pick the language on the main menu's Options page, or
on the Game page under Settings in the menu the game opens with.


GETTING STARTED

1. Put your disc image (a .cue with its .bin, a raw .bin or an .iso) in the same
   folder as @PROGRAM@.
2. Run @PROGRAM@. It copies what it needs the first time, so you won't need
   the image again.

If there's no image there, it asks you where yours is. Or copy CRASHBSH.DAT from
the CRASHBSH folder on your copy of the game next to @PROGRAM@. With the
European disc, copy SCES_028.34 from it there too: some of the menus' words are
only in that file, and without it they stay in English.

After an update that reads more of the European disc, the game makes its copy
again by itself the first time it starts. It keeps the disc's own files for that,
in the disc folder beside its copy (about 110 MB), so your image can go. A copy
made by 1.8.1 or earlier is made again from the image it came from, or one in
the same folder as @PROGRAM@ or, with Crash Bash in its name, in your downloads,
documents or on your desktop. If there's none, the menu the game opens with says
so, and REMAKE GAME DATA, on the Data page under Settings, asks for it once.

@NEEDS@


UPDATES

The game keeps itself up to date: as it starts it asks GitHub whether there's a
newer version, fetches it and starts again with it, never while you're playing.
Nothing about you is sent. AUTO UPDATE, on the Game page under Settings in the
menu the game opens with, turns it off. RecompLauncher does this itself for a game
it installed.


CONTROLS

A controller just works, with its sticks and rumble. If the stick has to go
too far before you move, set STICK DEADZONE on the CONTROLS page, under
Settings in the menu the game opens with: ORIGINAL is the PlayStation's, nearly
three quarters of the way out, and 10% to 60% are less. The box beside it shows
where your stick is, green once it would move you. The game's button pictures
show what you're playing with: an Xbox, PlayStation, Nintendo or Steam Deck
controller's buttons, or your keys, changing as you pick up the other. PROMPTS,
under STICK DEADZONE, can keep them to one, or the game's own. On the keyboard:

  Arrows        Move
  Z             Cross
  X             Circle
  A             Square
  S             Triangle
  Enter         Start
  Q / W         L1 / R1
  1 / 2         L2 / R2


ONLINE

ONLINE, in the menu the game opens with, plays the game with others on their own
machines, up to four players in all. Everyone needs the same version of this
program and their own copy of the same disc, all USA or all European.

In the Adventure, the save is the host's. One made alone can be played online by
two: the host loads it, the other player picks a hero, and it stays the host's.

  HOST GAME     Opens a game, and shows who's joined. Press START when they're
                all there. The first time, Windows asks whether to let the game
                through its firewall: say yes.
  JOIN GAME     A game hosted on your own network shows up by itself. For one
                anywhere else, choose CODE and type the code the host reads out
                (eight letters and digits, as 94FM-4B2B), then press Start.

To let players elsewhere in, the game asks the host's router to open a port for
it, and shows the join code once it has. A code is the host's internet address
in another form, so give it only to people you'd give that to.

Some routers won't (the setting is called UPnP, and can be off), and some
internet providers share one address between many homes, as phone networks do.
The game says so if it meets either. Then someone else can host (you can still
join); or the host can open UDP port 47000 on the router by hand, and the others
type the host's internet address where the code goes; or everyone can use a
virtual network.

In an online game each connected player has a small tag over their picture at
the top of the screen: which player they are (YOU on yours), and a dot that is
green while their connection keeps up, orange when the game has had to wait for
it, and red when it has stopped answering. The pause menu's sound options, and
its video options, are your own there: changing them changes them for you only.

A virtual network puts everyone's machines on one network over the internet,
whatever their own is like: Hamachi, Radmin VPN and ZeroTier are three, free for
a few players. Each player installs the same one and joins the same network in
it. Then host as usual, and the game shows up in the others' JOIN GAME by
itself. If it doesn't (Tailscale is one that won't), type the host's address on
that network where the code goes: the host's screen shows it. When Windows asks
about its firewall, allow the game on public networks too, as that's what it
takes these for.

Each player's own machine runs the whole game, and only the button presses
travel, each used a moment late so it reaches everyone in time. The last online
game's presses are kept beside your saves, in last-online-game.txt: if a game
stops because the players' games are no longer the same, that file is what
shows why. Player 1, the host, drives the menus. Picture settings are each
player's own. Cheats, the two skips and the save are the host's. Mods that change the game's files are off online, and a custom hero is
played only if every player has the same mod for it.


SETTINGS

The menu the game opens with has its settings, and the pause menu has the Video
ones too. Behind the menu the game plays a demo, so a Video setting shows as
you change it, and the picture beside it shows it close up; Square shows the
original's setting for comparison. The menus work with the mouse too, the
game's own as well as the one it opens with: click a tab, a page or a row,
right-click to go back, and turn the wheel to go up and down. In the game's own,
on a setting with a value, click its left half for less and its right half for
more. Online, the mouse is your first player's, as the keyboard is. The new looks are all off at first, so the game looks as it
always did until you turn them on:

  WIDESCREEN    A wide window shows more of the world, with each level's own
                scenery carried on at the sides
  ANTIALIAS     Smooths the edges of things
  TEXTURES      SMOOTH blends the textures' pixels
  UPSCALE       Rounds off textures on your PC, from your own data
  ICONS         CRISP sharpens the hero and boss pictures
  FRAME RATE    30 is the original, 60 and 120 are smoother, and UNLIMITED
                is your screen's own rate with VSYNC on, or up to 500 without.
                A frame limiter of your own (RivaTuner's) works with it too.
                Above 30 the picture is a game frame behind, so 30 answers
                quickest

THE REMASTER (BETA)

Windows only for now. If you own Crash Team Racing Nitro-Fueled, the game can be
drawn with that game's models and textures: the heroes and bosses, the arenas,
the warp rooms, the menus and the cutscenes. Only the picture changes: the game
underneath plays the same. It's off at first.

You need the PlayStation 4 game with its 1.21 update, unpacked on your PC, and a
real graphics card. The part that's read is its archives folder, the one full of
.pak files. It can stay wherever it is.

1. On the Game page, under Settings in the menu the game opens with, choose
   NITRO-FUELED FOLDER and pick the archives folder. The row then says FOUND. If
   it says PART FOUND and your update is in a folder apart, pick that one too.
2. Turn on REMASTER (BETA).
3. Press PLAY. It takes longer the first time, as everything is made ready.

F3 swaps between the original and the remaster as you play. None of that game's
files come with this one, and yours are only read. What's made from them is kept
in remaster/prepared where your saves are, about a gigabyte in the end, and is
safe to delete.


SAVE STATES

SAVE STATES, on the Game page under Settings in the menu the game opens with,
is a cheat and off at first. With it on, F1 saves the game where you are in a
level and F2 puts it back. A state is for the level it was made in. A game with
save states on earns no achievements, and they're never used online.


CUSTOM HEROES

Heroes of your own can play, made from a 3D model. Each is in a mod, as a hero
pack, made with the hero tool. A hero mod that's on puts its hero in the
character select: turn it on or off on the Mods page, under Settings in the menu
the game opens with. Up to 50 have a card each in the character select, in a
third row under the others that shows four at a time and scrolls, with arrows
that say how many more are that way. The computer players can pick them too. Each
plays in every game, doing as Crash does: riding the polar bear, bouncing on the
pogo stick, in the Ballistix car, the tank and the race cart, riding the dolphin
and the dino, swinging the mallet and carrying a keg.

To make one, open HERO TOOL on the Mods page (or run @TOOL@ in the herotool
folder). Give it a model as a .glb (glTF's one-file form): a standing two-legged
character of up to 1365 triangles, rigged or not. Pick who it's based on, drag
the dots onto its joints if it hasn't a skeleton, look at its moves, give it a
name, a card (a photo of it, or a .png) and sounds (.wav) if you like. Save
keeps it in the heroes folder in the herotool folder; Add to game puts it in the
mods folder and turns it on, and Preview starts the game with it. Esc closes a
preview.

Bobby, a dachshund, comes in the hero tool as an example. He isn't in the game
until you add him: open him in the hero tool and press Add to game.

Mods with heroes can be shared like any other: every player online needs the
same one to play its hero.


MODS

Mods change the game's textures, and its files too. To add one, put its zip in
the mods folder next to @PROGRAM@, with no need to unzip it. It shows up on
the Mods page, under Settings in the menu the game opens with, and it's on.
OPEN MODS FOLDER at the top of that page opens the folder.

On the Mods page, Cross turns the chosen mod on or off, and L1 and R1 (Q and W)
move it up and down: where two mods change the same thing, the higher one wins.
Textures change at once, and files when you press PLAY. None come with the game.

Texture packs made for earlier versions, folders of PNGs in the packs folder,
are on the Mods page too, off until you turn them on.

Mods are files the game loads, so only use ones from people you trust.


MAKING MODS

A mod is a zip, or a folder in the mods folder while you make it, of PNGs
named after the textures they replace and of the game's own files in a folder
called files. A file called mod.json can give its name, author, version and
description:

    { "name": "Pink Crates", "author": "You", "version": "1.0",
      "description": "Every crate is pink" }

For textures, run the game once with
    @RUN@ --dump-textures mytextures
and play: each texture is saved to mytextures as it first appears, named as a
mod needs it. Edit the PNGs, at any size up to 2048 x 2048, and put the ones
you've changed in your mod. A texture with no PNG stays as it was. A PNG's clear
parts stay clear. The same picture in other colours counts as another texture
with its own PNG. Only what's seen gets saved, so play everything you want to
change. Some faces of a model have no texture, only colours painted on them, and
no mod can change those.

For the game's files,
    @RUN@ --dump-files myfiles
saves them all, named by number, and
    @RUN@ --log-files > files.txt
lists which ones the game reads as you play. Put a changed one in your mod's
files folder with the same name. Or, to share your mod without the game's own
files in it, put a patch there instead, NNN.bps, made with any maker of BPS
patches: it holds only what you changed. The guide is docs/MODDING.md at the
address above.


YOUR SAVES AND SETTINGS

@SAVES@
There's no memory card to set up: save at the computer in a warp room, as in
the game. To bring saves over from an emulator, or take them to one, the DATA
page (under Settings in the menu the game opens with) has IMPORT FROM A CARD
and EXPORT TO A CARD: a PS1 memory card's file (.srm, .mcd or .mcr), from the
USA game or the European one. An import keeps a copy of the saves it replaces.

To keep everything beside the game instead (on a USB stick, say), put an empty
file called portable.txt next to it. The saves, the settings and the game's
data then go in saves, settings and data folders here, and the first time,
whatever was in the folder above is copied over. A choice made on the DATA page
(under Settings in the menu the game opens with) wins over portable.txt.

The settings are in settings.ini, each with a line saying what it does.


IF IT CRASHES

Each time it runs, the game writes a log in the logs folder beside it, named by
the date and time it started. Logs older than 14 days are deleted. If it
crashes, please send the newest log with your report (on Windows a message
names it), and say what you were doing.


KNOWN LIMITS

- The USA and European versions' data are supported; the Japanese isn't.
- The whole Adventure has been played through to 200% by a test player, but that
  player needed weakened opponents for many of the challenges, so the hardest
  ones have had less testing at full strength.
- Playing with several controllers hasn't been tested.
- Online play has been tested between copies on one PC, between Windows and
  Linux, and with Android's emulator, but not yet between two homes over the
  internet.


CREDITS

The button prompts are Kenney's Input Prompts (www.kenney.nl), CC0, and a
controller's in the game's own style are by CRASHARKI, who also translated the
menu into Spanish (lang/es.txt). The menu's fonts are Lilita One, by Juan
Montoreano, and Inter, by Rasmus Andersson, under the SIL Open Font License (in
LICENSE.txt). The menu's own CREDITS tab has more.


TRANSLATING THE LAUNCHER

The words of the menu the game opens with are in lang/en.txt. To translate them,
copy it in the lang folder, named for your language (fr.txt, pt-BR.txt...),
change the words after each "=", and choose it with LANGUAGE on the Game page or
on the CREDITS tab. A line you leave out shows in English. Send it in at the
address above and it goes in the game for everyone. The game's own words are
the disc's: the European disc has English, French, German, Italian and Spanish.


LICENCE

See LICENSE.txt. Crash Bash's code and data belong to their respective owners,
and nothing here grants any right to the game.
