# The PC port

A native 64-bit PC port of Crash Bash, built from this source on the best tech stack for a game that plays: no
emulation and no hacks. It plays every mode. This file is the design, the steps taken are in [ROADMAP-A.md](ROADMAP-A.md), Part 6, and what's next is in [ROADMAP-B.md](ROADMAP-B.md), Part 7.

A first attempt ran the game as a 32-bit program on the PS1's memory layout, with a software PS1 GPU. It was
deleted on 2026-10-30, and this plan starts again without any of that. Its code is in git
at `7115b3b8`, as a reference only. What it taught is at the end of this file.

## The rules

1. **The port has its own copy of the game's C** (decided 2026-10-30): `port/game/`, taken once from `src/main/`,
   `src/overlays/` and `include/`. It doesn't have to match anything, so it can be refactored freely.
2. **The decomp is left alone.** `src/`, `include/` and the Makefile don't change for the port, and `make check`
   stays the proof that the source is the game. The Makefile never sees `port/`.
3. **Everything PC-only goes in `port/`**, and the port never builds from `src/` or `include/`. A fix found in one
   copy goes to the other by hand, if it applies.
4. **The port is tested by playing it.** Disc to disc is byte matching; this isn't. The user plays it and says what's wrong.
5. **No Sony code in `port/`.** The game calls plain functions (`platform/`, `bash/draw.h`), not PsyQ's.
6. **No emulation and no hacks.** No PS1 GPU, VRAM or SPU model, no fixed low addresses, no linker lists that
   recreate the PS1's layout, no crash handlers that patch up bad accesses, no `-O0` to hide undefined
   behaviour. If the C relies on the PS1, the C gets fixed.

## Tooling

| What | Choice |
|---|---|
| Language | C. The game's C has to stay C to match, and `port/` stays with it |
| Build | CMake with presets, and Ninja |
| Compilers | Clang on both systems, GCC as a second check on Linux |
| Window, sound, input | SDL3 |
| Drawing | SDL3's GPU API: Direct3D 12 on Windows, Vulkan on Linux and Android |
| Checking | CTest, ASan and UBSan builds, optimised release builds |

There are no GitHub workflows: all of this runs by hand, on a machine with the game's data. Playing the
game in tests needs that data, which can't go on a public server.

## The design

**The copy.** `port/game/` starts as the decomp's C and gets cleaned up: code written only to steer the old compiler goes
back to natural C, K&R calls get prototypes, and `src/ps1/` stays out. The names and types recovered in the decomp
stay.

**Addresses in integers.** The game keeps addresses in `s32`s (about 430 casts, and more in data tables). They become
real pointers. The compiler's truncation warnings are the to-do list, and they end up as errors.

**Real structs.** The game reads some globals through others: `GameState` over `GameInfo` and the names after
it, arrays that run on into the next object, about 400 casts to byte pointers. These only work on the PS1's
layout, and they stop an optimiser being safe, so each becomes a real struct, array or field.

**Files aren't memory.** The game lays structs straight over the files it loads, and even carves heap block headers out of a
loaded file's bytes, so those headers stay 0x18 bytes and a file's 4-byte pointer slots stay 4 bytes. Self-relative offsets
(`SELF_REL`, `FILE_AT`) work anywhere. A slot that needs a pointer is a `ref32`, an offset from the heap arena: the arena is
static, so every heap and static address the game holds is within 2 GB of it. Mode text's absolute addresses are translated
when it loads (`modetext.c`), into real records and pointer tables. The saves are the port's own files (`platform/saves.c`), with no memory card: `GameState` has no
pointers, and a compile-time check holds it at the PS1's 0x18C bytes.

**What touches the hardware is small.** Of about 116,000 lines of game C, the drawing commands, VRAM calls and sound
calls come to a few hundred lines. Most of the projecting and the primitive code are in one file,
`src/main/prims.c`. The game's logic never sees the hardware, so the port replaces that layer, and the game above
it is unchanged.

**Overlays.** They all link into the program. A loaded overlay's data has to go back to its starting values,
so each overlay's data goes in a section of its own, saved at startup and restored on load. Their global
names have one clash, `XZBoxToSphere`. How a section's ends are found is each system's linker's own
(`platform/ovlsection.h`): Windows sorts a section's `$a`, `$b` and `$c` parts by name, so marks go either side;
Linux's linkers don't (the marks ended up side by side, around nothing, and the warp room stuck the second time it
loaded), but mark a section named as a C identifier with `__start_` and `__stop_` symbols; the Mac's give
`section$start$` and `section$end$` ones. GCC has no pragma to put a file's data in a section, so a GCC build links
but stops at startup.

**Null pointers.** The PS1 has RAM at address 0, so the game's null reads and writes just work there. Each one
gets a real check, found by running under the sanitizers.

**Calls that rely on the caller's registers.** On the PS1, `f()` can hand on the caller's own `a0` without
saying so. With real prototypes, these calls just pass the argument.

**The game's maths.** The fixed-point maths in the game's logic stays, because it decides how the game plays:
camera, collision and sound positions come out the same. It's plain C functions (`platform/maths.c`), with no registers,
and the same integer rules as the PS1.

**Drawing.** The port doesn't write PS1 drawing commands. The game calls `bash/draw.h` directly (`main/draw.c`), which sends vertices to the
GPU with real 3D transforms, depth and perspective-correct textures. A place in the frame's order is just a number (a layer), and a model keeps
its faces' look as plain `DrawFace` records. Widescreen leaves the game's own 512-wide screen and logic alone: the renderer shows more past each side of it (`gfx_view_extra`), and the game's culling (`clipX0`, `clipX1`) knows about it. The player panel keeps the place the 4:3 screen gives it, so the heroes' pictures stay in the middle, at the user's word: it used to go out to the sides. A menu's panel that reaches a side of the 4:3 screen ran off the screen there, as the menus' title bars and the hero select's bars do, so in a wide view it carries on past that side too (`wide_panel_sides` in `main/prims.c`), and its end never shows. It goes by where the panel is drawn, as some screens place their panels from the middle and the hero select from the left. A full-screen picture whose edge is one colour all the way down, as the Universal logo's white is, has that edge carried on across the sides (`draw_back`), just in front of the black a viewport puts there; one with more at its edge keeps black sides. Anti-aliasing, filtering, widescreen and upscaling are settings, off by default, and with them off the frames are what they always were. Upscaling (`platform/upscale.c`) is a texture made bigger as it's first drawn, by a Scale2x rule with near colours counted as the same: not AI, it adds no detail, and it never blends, so a texel's clear, semi or opaque alpha survives. No art ships: it's all from the player's own data. Widescreen shows further than some levels were built to be seen. `main/widescenery.c` has a table of extra scenery for those: copies of the level's own map pieces, moved and turned, which only a wide view draws, behind everything (`draw_behind`). The port ships positions, no art. Copies looked doubled in Dante's Dash, so it has a ring instead, a curved wall of the level's own panorama. Beach Ball's backdrop is carried on past its ends along its own curve, in its own tiles and colours (`BeachWall`), and up past the screen's top. Its sand (`main/widesand.c`) is one surface, a grid made as the level loads from its real floor's faces: the floor's own values under the floor and its edge's just past it, so there's no line where they meet, then the smoothest thing out to a height given for each column of the wall, with bumps and patches of light at the size the floor's own have. The level's kelp and coral stand on that, in the level's own draw order. Its tiles mirror from each cell to the next, as the level's own floor does, or their joins show. The real floor stops short of the wall at both back corners, where the wall would paint over the sand, so the foot of each end of the wall goes with the backdrop instead (`draw_face_list`), in real depth with the sand. The backdrop's depth has its own near (`DEPTH_NEAR_BEHIND`): with a near of 1, a float depth's steps are hundreds of units apart at a far wall, which shows as saw teeth where two surfaces cross. N.Ballism's round wall is carried on round the arena in mirror-image copies of its own last stretch, end to end (`BallismRoundRight`, `BallismRoundLeft`; `draw_mirrored`, as a mirror image's faces wind the other way), with a black plate under the floor, whose see-through texels would show them. Dante's Dash copies its swamp grass on round the lava. N.Ballism's front radars are edge on to this camera, so a wide view shows what was never meant to be seen. They're in the level's main mesh, painted before their bases and rings, which cover them, so in a wide view they all go in real depth (`draw_ballism_radars`). They stop at the back of their rims with nothing there, so they get a back, as an old television has, made of rows out from the rim in the radar's own colours (`BallismBackRows`). While a radar's firing the game swaps its rings for a lit model, with a shaft of light down the spike. Its shaft is only lit on the side the back radars show the camera, and the front ones are turned copies, so a wide view turns it a third of the way round the spike (`draw_ballism_shaft`). The front radars' rings are flat, and this view is all but edge on to them, so they'd only be needles, and a wide view makes them solid from the same hexagons, idle or lit (`draw_ballism_ring`). The flat floor under the bases goes with the backdrop, as in the level's order it sorts over them in places. Ring Ding's brick wall carries on round the sides of the tower, along the turn its ends make and then straight towards the camera, in its own tile and the colours of its ends (`draw_ring_ding_wall`), starting a little behind the wall's own ends so no crack shows where they meet. It has a copy of the grey gear under its platform on the left on the right too, in the level's own order so the platform stays in front. A shadow over its turning right cog, made by taking light away from what's drawn before it, is left out of a wide view: the cog's faces come before or after it as each one turns, so they flickered in and out of it. Pogo Painter's garden has a wall only at the back, with stone blocks for sides and nothing past them, so the wall carries on down each side from its ends, straight towards the camera, in its own tiles and row colours, with a row more on top, as the view looks out over the blocks almost level at the top of the screen (`draw_pogo_painter_backdrop`). Its grass carries on out to the walls' foot (widesand.c), and a little past the front, so the strip of black along the bottom is grass too in a wide view. Its crystal version is another map, and isn't changed. El Pogo Loco's far wall of mesas and its sky carry on at the sides as copies of themselves, side by side, as each one's two ends are alike. Its sand carries on out past the forecourt and the road at its edges (widesand.c), dipping away to the far wall's foot, so the wall's own band shows above it as in the middle. Its sand's edges are shaded dark beside the asphalt, so the new sand has a warm shade of its own a little way out (`WideSand.colour`). Far out its tile's detail fades away to its plainest texel (`WideSand.plain_far`; `draw_texture_plain` in `main/draw.c` finds the texel nearest the tile's average colour), as a textured floor seen almost side on, at the sides of a very wide view, is only stripes when its texels are sampled sharply. Its crystal version is another map, and isn't changed either. Sky Balls' wall of sky and the fields under it carry on at the sides as their mirror images across each end of the sky, a little inside it, so the sky's shading meets its own and the level's own covers the join, and beyond those the level's own moved twice as far (`WideExtra.mirror`, drawn with `draw_mirrored`). The fields' far edge is the sky's foot, the same points, so the copies of both have to move as one, or a dotted crack shows along the horizon. A copy is drawn whatever its bounding box says (the game's own flag 0x1000000, `DRAW_UNCULLED`), as the box's test goes by a sphere round its middle, and the near fields moved out to the side have their middle off the screen while their near end is on it. Papu Pummel's sunset is a wall on part of a circle, seen from above, and its far hills reach round it as far: both carry on round that circle, as their mirror images across each end of the sunset, a mirror line through the circle's middle so they stay on it, and beyond those the level's own turned on round. Desert Fox's arena is on an island of sand, with a panorama of far dunes and sky on part of a circle round it, far off, and nothing between them. Its sand is carried on out to just behind the panorama's foot all round (widesand.c), from all of its ground, of many tiles (`WIDE_SAND_ANY_TILE`), in its plain sand at the size the ground has it (`WideSand.tile_cells`). The panorama's two ends are each other's mirror image across the line through its circle's middle, so its copies turned by the span between them carry it on round, its tiles going on in their order, as they loop. Drawn as quads of their own they met it with a dotted crack and a slightly different shade, so they're copies of the level's own mesh, turned a little less than the span so it covers the join. The Bearminator's arena is in a bay of sea in a box of ice floes, with the mountains round the back of it and a wall of sky behind them, and a wide view sees out past the floes at the sides. The sky's two ends are each other's mirror image across the line through the arena's middle, so the sea, the mountains and the sky, turned round the arena by the span between those ends, carry it all on round at the sides, the sea at the mountains' foot as at the back. A face missing from the ice cliff of the floe on the right, out where a 4:3 view doesn't reach, is drawn again from its neighbours' tile and colours (`RING_IN_ORDER`, in the level's own order, with the floes' own place in it). The sniper's binoculars are a model that covers a 4:3 view, black round their two eyes, so a wide view is black past them at the sides too (`wide_scenery_cover_sides`, in their place in the order, under the HUD). Toxic Dash's room is round, with its wall round the back half and a floor of toxic waste round the track, open at the front for the camera, which is outside it, so a wide view looks out past the wall's two ends. The wall is carried on from each end straight towards the camera, as Pogo Painter's is (`SideWall`, now for any level: its rows, tiles and colours), in its own tiles in their turn and the colours of its rows, and the waste on out to the new walls' foot (widesand.c), as bright as it is where it lights the wall. The waste is a flipbook, a new frame of its tile each frame, and the sand has it too. Polar Panic's sea is only as wide as a 4:3 view sees, with steps at its sides, under a black night sky, and the misty band along its horizon stops at the sea's ends. The sea is carried on out at the sides and behind the band (widesand.c), shading on out to the band's foot as it does at the back, its far texels fading to its plain one; the band goes on as its mirror image across each end. Its eight stars are spread only as wide as a 4:3 view sees, so the sky past them was plain black: copies of them all, moved a little more than they spread each way, carry them on (mirror images would pair off across the line between, there being so few). At 1920x1000 the sea already reaches the sides, and only a copied star shows at the left edge; at 21:9 and wider the sea and stars both carry on. Tilt Panic's sea is Polar Panic's again by day, with a gradient sky wall at the back whose two ends are alike: the sea is carried on the same way (`draw_sea_backdrop`, for both), shading out to the haze at the sky's foot, and the sky goes on as its mirror image across each end. At 1920x1000 it shows when the round ends and the camera moves over to the right. Oxide's fight is in two parts. The first is a flight through asteroids over a purple haze, a backdrop model the game draws the same in front of the camera every frame (a scene mark, `DrawSceneMarks`), which stops a little past where a 4:3 view does: it's carried on at each side in the colours of its edge, fading out (`wide_scenery_mark`). The second is an arena in his ship under a camera that doesn't move, its towers round the back out of the dark: copies of the towers, without the floor (`WideExtra.faces`, the faces a copy keeps), stand on out at each side. A crystal challenge plays on a map of the level's own (its level record's other variant, `levelRecAlt`, by the 0x80 level flag); gem and relic challenges play on the normal map, so they have its fixes. Eleven of the 28 crystal maps are carried on too, at the user's choice: where a crystal map shares its normal map's scenery (Desert Fox, Ring Ding, N.Ballism's front radars) it gets the same fix, in its own colours where they differ (`BallismRadarLook`, Ring Ding's wall shade), and the rest get the same kinds of fix as the normal maps: a backdrop's mirror images across its ends (Jungle Bash, Pogo Painter, Beach Ball, Sky Balls, Polar and Tilt Panic), a turned copy (Dot Dash, the Bearminator's sky), copies of a wall panel (Pogo Padlock) and a floor carried on (widesand.c). Tilt Panic's crystal map's white block was the level's white clear colour showing under the foot of its storm dome, where its sea and horizon stopped. Jungle Fox's canopy carries on into the top corners with copies of its own leaf clusters, out past the floor's edge, where the floor can't paint over them; the rest of its dark is its own, a lit clearing that fades into the night. Crashball has nothing added, as its black is its own: a lit arena in the dark, in 4:3 too, with its far ends painted black. Its crowd's camera flashes (`Plot_ArkCameraFlash`) stay out of sight in a wide view, at the user's word, as they looked like blue sparks: they still run, so the game's random numbers and objects are as they were. But a corner of its right pipe's end was left lit past where a 4:3 view stops, so a wide view has the mirror image of the left one's end there (`draw_crashball_pipe_end`). Its comment says how to place more. A level that fills all of a 4:3 screen doesn't clear what's behind it, so past its sides old pictures stayed, and blended colours built up: `draw_viewport` starts a wide view's margins black, at the very back of the frame. Filtered (SMOOTH), the art's tile cuts would show as lines, as its tiles don't quite meet and square texels were hiding that. So `draw.c` notes which tile edges land on the same place on the screen (`note_tile_edges`), in the frame's faces, whichever mesh they're from, and `relax_edge` in `gfx.c` eases both sides of a join to the colour between them over their last 4 texels. SHARP isn't touched. Text and the panel's digits are never upscaled or filtered (`is_text` in `main/draw.c`): the user tried it, and the scaler spoils their small hand-placed pixels. ICONS: CRISP (`settings.icons`, off by default) makes the heroes' and bosses' icons sharp instead. They're 64x32, shown at about 5 screen pixels a texel at 4K, already sampled sharp: their fuzziness is the art's own soft edges. So `upscale_texels_sharp` in `platform/upscale.c` enlarges them 4x smoothly (Catmull-Rom), then takes away a blur of that (an unsharp mask), with the outline where the smooth enlargement is half covered, and a square corner, as a portrait's, kept square. Each texel keeps the kind of the one it's in: clear, semi-transparent or opaque. It's its own texture (`gfx_texture_icon`, an id of its own), and only for a flat sprite (`draw_face_quad`): the panel's frames for each hero (`IconImage`), the hero select's portraits, and a boss's own icon, which `SetPanelHeroIconB` marks (`draw_mark_icon`); a set's marks go when it's loaded again or released. A texture pack's art wins over it. The game's own lettering stays: a fan font in the Crash style was tried over the main menu, and the user preferred the original. A mod's textures (`platform/texpack.c`, from `platform/mods.c`) are PNGs, each named after the 64-bit hash of the pixels and palette it replaces: the port ships none, and they can replace text too, the one way to sharper letters. A replacement's alpha is read as the game's clear, semi or opaque. Scrolling textures are named and saved as they are at rest, and the PNG scrolls as they did. Colours painted on a model's vertices aren't textures, so a mod can't change them. Textures go from the game's indexed files to
GPU textures at load, and palettes and animated or scrolling textures use GPU resources, not a VRAM allocator. Blend
modes, fades and draw order are kept, so it looks like the game, sharper. The few effects that draw into VRAM
become render targets.

**Sound.** The sound banks and music are game assets, so they're played directly (`platform/audio.c`): ADPCM samples decoded by a
native mixer, and the SEQ music by a native sequencer. The sound device asks for samples on its own thread and the music is timed by
them, so its speed doesn't depend on the frame rate. Effects and music have 24 voices each. Reverb is a delay network with the game's own presets, fed by the tones marked for it. Checked by
ear and with `--wav`, not against Sony's code in an interpreter as first planned.

**Mods.** A mod (`platform/mods.c`; how to make one is in [MODDING.md](MODDING.md)) is a zip in a `mods` folder beside the program or in
the user's folder, or a folder there while it's being made: PNGs in place of textures, and files in place of the archive's, `files/NNN.bin`
by the entry's hex number. A zip is read where it is (`platform/zipread.c`: stored or deflated, by zlib, with every number checked against
the zip's size and every file against its CRC), so nothing is unpacked. The launcher's Mods page lists them, new ones first and on, to turn
on and off and put in order: where two have the same texture or file, the higher one wins. It looks again while it's open, so a zip put in
the folder shows up in a second. Textures change as they're chosen (the renderer starts its atlas again when `texpack_generation` changes),
and files at PLAY, for what the game reads from then on. A file can be bigger than the one it replaces: `platform/archive.c` lays the
archive out again, moving every later file on and growing its group's size, and finds each sector of a read where it is now. The code
entries are left out, as the program has its own, and a mode text file can't be bigger than its buffer (`mode_text_room`). A mod's file
can be a BPS patch to the game's own instead (`files/NNN.bps`, `platform/bps.c`), with only what it changes and the CRCs of both, so a
mod that changes the game's files needn't have them; one that isn't for the player's copy is left out. `port/mods/bps.mjs` makes them. Texture packs
from before mods, folders in `packs/`, are mods too, and the setting that chose one turns that one on. With no mods, the archive's tables
are the game's own and a read is a plain read. Test runs look in no mods folder but `--mods-dir`. The demo mod, `port/mods/gift-boxes/`,
is new art and patches (`port/mods/gift_boxes.mjs` makes it), as a mod made of the game's own files, even recoloured, can't be in git.

**Keeping it the same game.** The user plays each stage next to retail and says what's wrong. All 33 modes also play to the
end by themselves on every build, optimised and under ASan and UBSan, which catches crashes and bad memory but not a
game that plays differently.

## Building

It needs CMake, Ninja, a 64-bit Clang and SDL3. On Windows that's [llvm-mingw](https://github.com/mstorsjo/llvm-mingw).
From `port/`, with `CMAKE_PREFIX_PATH` pointing at SDL3 (or `-DBASH_FETCH_SDL3=ON` to download and build it):

```sh
cmake --preset windows-clang
cmake --build --preset windows-clang
ctest --preset windows-clang
```

The presets are `windows-clang`, `linux-clang`, `linux-gcc` and `linux-asan`, and the output is under `build/port/`.
`port/` holds `game/` (the copy of the game's C), `platform/` (the host: window, renderer, sound, maths, files), `tests/` (the play tests) and `main.c`.

The game's C isn't in the default build until it compiles. To see what's left:

```sh
cmake --build --preset windows-clang --target game -- -k 0
```

### Linux

Linux builds in a container, `tools/dl` (Docker, as `tools/dk` is for the decomp; `tools/docker/port-linux/Dockerfile`): Debian 12,
for its glibc (a program needs the glibc it was built with or newer, and this one's 2.36 makes a release that needs 2.34), with Clang
and GCC, SDL3 built in as a static library, glslang and SPIRV-Cross, and for the play tests a virtual screen (Xvfb) and Mesa's software
Vulkan (lavapipe). From the repo's root:

```sh
tools/dl sh -c "cd port && cmake --preset linux-clang && cmake --build --preset linux-clang"
tools/dl sh -c 'xvfb-run -a -s "-screen 0 1920x1080x24" node port/tests/playtest.mjs modes'
```

(xvfb-run through `sh`: run straight by `tools/dl` it can wait for ever for its screen.)

The play tests take `build/port/linux-clang/crashbash` there by default. Linux draws with Vulkan, whose shaders are GLSL compiled ahead
to SPIR-V (`port/platform/shaders/`): a change to the HLSL in `gfx.c` gets made in `gfx.vert` or `gfx.frag` too, and
`tools/dl sh port/platform/shaders/make.sh` makes the headers `gfx.c` includes again. The container's pictures are lavapipe's, a pixel
here and there from Direct3D's, so `same` keeps a baseline per system.

### The Mac

Not built, and off the roadmap: that needs a Mac, as Apple's SDK is licensed for Apple's own computers only, and the user has none
(2026-11-10). The code stays ready for it as far as it can be from here: the renderer runs on Metal there (`gfx.c`, `GPU_DRIVER`), with the MSL that SPIRV-Cross makes from the Vulkan shaders
(`make.sh`, so all three systems draw with one shader source; the Linux build compiles the Metal path too, but can't run it), and the
`macos-clang` preset. On a Mac with Xcode's command-line tools, CMake and Ninja (SDL3 from Homebrew, or fetched):

```sh
cd port && cmake --preset macos-clang -DBASH_FETCH_SDL3=ON && cmake --build --preset macos-clang
```

What's left for it: building and playing it there, then a release (one program for Apple silicon and Intel, signed if it's to open
without macOS's warning) and the README's Mac parts in `package.mjs`.

### Android

Android builds in a container of its own, `tools/da` (`tools/docker/port-android/Dockerfile`: Debian 12, Google's SDK command-line tools,
then with them a platform to build against, the build tools and the NDK, a JDK, and SDL3 built with the NDK for arm64 and x86_64).
`tools/da sh port/android/build.sh` makes `build/port/android/crashbash.apk` with the SDK's own tools, no Gradle: the game as
`libmain.so` beside SDL's `libSDL3.so` for each processor, SDL's Java side with the port's activity (`port/android/java/`, which runs the
game's `main` with the arguments a launch gives it), the manifest and icon, signed with a debug key unless `$ANDROID_KEYSTORE` names
another.

What's Android's own:
- It draws with Vulkan, as Linux does, and turns with the phone: the picture fits either way round.
- Unless told not to, SDL asks a Vulkan device for four features many phones haven't got, and turns down one without them: the first
  real phone said "Crash Bash needs a graphics card with Vulkan" (2026-11-10). The renderer turns off the three it doesn't use (clip
  distances, indirect draws' first instance, anisotropic filtering) everywhere, and if no device has the fourth, depth clamping, it
  takes one without and clips depth instead (gfx.c, `make_device`; `--depth-clip` draws that way on any device). Every mode's shots
  are the same either way on Windows and Linux. With still no device, the message and `log.txt` name each GPU and what it lacks of what
  SDL still needs (`vulkan_lacks`).
- The program's folder (`platform_base_path`) is the app's in shared storage, `Android/data/io.github.jakerrw.crashbash/files/`, which a
  PC reaches over USB: `CRASHBSH.DAT`, a disc image, `discs/` and `mods/` go there, and the game writes its logs to `logs/` there (a test
  run's to `log.txt`; The log).
  The game makes `discs/` and `mods/` itself at startup: Android doesn't let an app look in a folder something else made in its own
  storage (one adb made was "No such directory" to it), though it can read the files in it. Saves and settings are in the app's private
  storage. No example mods come in the APK: Bobby comes only with the PC's hero tool, in its `herotool/heroes/` (the user's word,
  2026-11-24), and a hero made on a PC plays here once its mod is copied into `mods/`. One an earlier build put there stays.
- The first run asks for the disc image with Android's file chooser: the .bin, or an .iso (a .cue's .bin can't be found from it there).
- WIDESCREEN is on by default, so a phone held sideways is filled (the user's word, 2026-11-09).
- On-screen buttons (`platform/touch.c`), drawn over the picture on the window itself, so never in a test run's shots: a d-pad, the face
  buttons, the shoulders, Select and Start, thin and see-through as phones' games have them (the user's word: "they should not get in
  the way of the game"), fading to under half after 4 seconds untouched. What a finger presses is bigger than what's drawn. Upright
  they sit below the picture. They're sized by the screen's short side up to a phone's (420 dp, by the screen's scale), so a tablet's
  or a folding phone's inside screen has buttons a phone's size, and a screen nearer square than 4:3 is laid out as one held sideways,
  with the shoulder buttons a phone's height above the bottom, in reach. MOBILE FOLD in the video options, which only Android's
  menus show, in the place of WINDOW SIZE, as a phone has no window to size (`main/videomenu.c`), sets them apart from the picture (the user's
  word and name for it, 2026-11-12, for a folding phone's inside screen; `settings.buttons_apart`, `--buttons-apart`). On, the picture has one
  part of the screen and the buttons the rest (`touch_picture_area`, which `gfx.c` fits the picture in and sizes it by, so a wide
  view fills its part): the buttons all below the picture, in a band 0.66 of their size with the shoulder buttons over the d-pad
  and clear of its reach, or at its sides, the d-pad's width each, whichever leaves a 4:3 picture more room. That's below on the
  inside screen and on a phone held upright, and at the sides on one held sideways. There they're plain to see and don't fade, with
  no picture under them, and when a controller hides them the picture has the whole screen again. They show from the start, go when a controller or keyboard is used, and come back at a touch (anywhere, a
  PC's touch screen too).
- The back button is Triangle.
- Phones that fold (roadmap 7.15): Android moves the app between the outside screen and the inside one as the phone's closed or
  opened. The manifest takes the change itself (`configChanges`), so the game isn't started again; it comes as a new window size, or
  as the surface taken away and another given, as when the app's left and come back to. SDL makes its swapchain again by itself in both,
  except when making one is what fails on the lost surface: then it never asks for a new surface, and the screen stays black with
  Android's Vulkan saying "BufferQueue has been abandoned" every frame (seen once). After eight frames running with no picture from
  the window, the renderer claims the window again, surface and all (`gfx.c`, `reclaim_window`).
- Started with the phone asleep or locked, or as something else comes to the front, the app has no window yet: Android stops it and
  takes its surface in its first tenth of a second. The game used to carry on with a device and no window, and crashed drawing its
  first frame (found 2026-11-12, started by adb on a sleeping emulator). Now it waits for the window (`gfx.c`, `claim_window`: SDL holds
  the game in its events while the app's stopped) and comes up when the phone's woken; and a renderer that can't be set up at all
  leaves no device behind, so nothing's drawn rather than crashing.
- The game ends its process at once (`_exit`): an `exit()` crashed in Android's UI thread on a lock it had torn down, and Android may
  start the app again in a process it kept, with all of the game's state as it was.

Testing is in Android's emulator on Windows: the SDK in `%LOCALAPPDATA%\Android\Sdk`, which needs Windows Hypervisor Platform turned
on, and its virtual device `crashbash` (a 2400x1080 phone, the AOSP Android 15 x86_64 image), started with `-no-metrics`. Then:

```sh
adb install -r build/port/android/crashbash.apk
adb push CRASHBSH.DAT /sdcard/Android/data/io.github.jakerrw.crashbash/files/
adb shell am start -n io.github.jakerrw.crashbash/.CrashBashActivity --esa args --mode,1,--frames,900,--shot,600,/sdcard/Android/data/io.github.jakerrw.crashbash/files/m1.png
```

In Git Bash `MSYS_NO_PATHCONV=1` has to be set, or it turns the `/sdcard` paths into Windows ones.

A phone that folds is the virtual device `crashbash_fold36`, a Pixel Fold on the Android 16 Google APIs image (`sdkmanager
"system-images/android-36/google_apis/x86_64"`, then `avdmanager create avd -n crashbash_fold36 -k
"system-images;android-36;google_apis;x86_64" -d pixel_fold`, and `hw.gpu.enabled=yes`, `hw.gpu.mode=host` and `hw.ramSize=4096` in its
`config.ini`, as `crashbash` has): 2208x1840 inside and 1080x2092 outside, closed and opened with `adb emu fold` and `adb emu unfold`.
It has two displays, so a screenshot names one: `adb exec-out screencap -d ID -p` (ids from `adb shell dumpsys SurfaceFlinger
--display-id`); without `-d` a warning comes out in front of the PNG. Keep it awake (`adb shell svc power stayon true`, and `adb shell
input keyevent KEYCODE_WAKEUP` if it's gone to sleep): asleep, its screenshots are black and an app started on it is stopped at once.
On this image 49 switches, on the home screen, in the launcher and in a minigame, left no black screen (2026-11-12). The first one
tried, `crashbash_fold` on the bare AOSP Android 15 image the phone `crashbash` uses (deleted since), wasn't dependable: about a third
of its switches left a black screen, Android's home screen as often as the game, and a fold sometimes didn't happen, so a black shot there said
nothing about the game. What does, on any of them: the game's own `log.txt`, and logcat's lines from its process.

A release is signed with the release key, which signs every Android release after it too, as Android only installs an update over an
app signed by the same key. It lives outside the repo (on the user's PC, `.android-keys/crash-bash/` in their home folder: `release.jks`,
alias `crashbash`, and its password in `release.pass`; its certificate's SHA-256 begins `8DE18A0A`), and `tools/da` mounts it only when
asked: `CRASH_BASH_ANDROID_KEY=FOLDER tools/da node port/package.mjs --android` makes `crash-bash-port-VERSION-android.apk` in
`build/port/release/`, checks each processor's `libmain.so` as the other downloads' programs are checked, and says which certificate
signed it. A test build is signed with a debug key instead, so going from one to the other in the emulator needs an uninstall first.

Online play runs there too: `node port/tests/playtest.mjs online --android` plays the online test's Battle between this PC, hosting
on 127.0.0.1, and the emulator, joining it at 10.0.2.2 (the emulator's way to the PC). The first time (2026-11-10), Windows and the
emulator played the same game, 4,450 steps by fingerprint. The emulator is x86_64, as the PC is; a phone is arm64, which hasn't
played online yet.

The play tests run there too, with `--android` (`node port/tests/playtest.mjs modes --android`): one run at a time, each launched by adb
with its arguments, its shots fetched from the app's folder and its result read from its `log.txt` and Android's crash log, as an app has
no exit code to give. The emulator can run without a window for them (`-no-window`), out of the way.

Phones are arm64, where a function returning a small type (u8, u16, bool) needn't clear the rest of its register, and the emulator is
x86_64, so it can't show a call through a pointer of the wrong type. The game's C turns off Clang's function-pointer warnings, so a
check builds it for arm64 with them on (`tools/da sh port/android/check-fnptrs.sh`): the calls that read such a result
go through wrappers of the right type now (the grab hooks, which returned a pointer read as an s32, and two of Polar's AI tests, a bool
read as an s32), and what's left differs only in arguments of the same size, or results nobody reads.

## Updating itself

A release for Windows or Linux keeps itself up to date (`platform/update.c`; the user's word, 2026-12-31: a player should only have to
play). As a player's game starts it asks GitHub for the latest release, in the background. A newer one is fetched to `update/` in the
user's folder, checked against the SHA-256 GitHub gives for it, and put in place from the launcher, which says so as it goes, or as the game
next starts if the player was already playing: never under a game or in an online lobby. Then the program starts again.

- **So publishing a release sends it to every player** who has 1.8.2 or later: a tag `vX.Y.Z`, the assets named as `package.mjs` names them, not
  a draft or a prerelease. One that's wrong goes to everyone too, and an update can't be taken back but by a newer version.
- **What's changed**: every file in the download, but for the hero tool's own heroes that are there (Bobby may have been changed). Nothing's
  deleted. Each new file is written beside the old, then all are swapped, and all go back if one can't be. On Windows the old program, still
  running, goes at the next start.
- **When it doesn't**: offline, a download that's wrong, or one with no hash: the game plays as it is, and it's tried at the next start. A
  folder that can't be written: the launcher says which version is out.
- **What's sent**: a plain request to GitHub, as a browser's; nothing about the player. Windows' own WinHTTP, or on Linux the system's curl or
  wget (only curl has been tried).
- **Turned off** by AUTO UPDATE on the launcher's GAME page. Never in a build of one's own, nor under RecompLauncher, which does this itself
  (`--portable`, or `RECOMPLAUNCHER_MODE`). Not on Android, where only the system installs an app.

`playtest.mjs update` checks it against a pretend release on this PC. `--update-as VERSION` has any build take itself for that version, and
update: with no more it's from GitHub, for real, so only in a copy of the program's folder.

## Making the data again

An update can read more of the European disc, or put its files elsewhere (`pal_table_hash`): data made before it is old, and online its
player is refused. A player should only have to play (the user's word, 2026-12-31), so it's made again as the game starts, with nothing
asked, from the first of these there is (`port/main.c`):

1. The disc's own files, kept beside the data in `disc/` as it's made from an image (`keep_disc`, `discimage.c`): its `CRASHBSH.DAT` and
   `SCES_028.34`, 110 MB. Data made before they were kept has them copied as the game starts, while its image is still where it was. They
   make the data again if it's deleted, too.
2. Where its `.source` note says it was made from.
3. An image beside the program, in the current folder or where the data is.
4. An image in the player's downloads, desktop or documents, or a folder there, with "crash" then "bash" in its name (`disc_find_usual`;
   nothing else there is looked at). Not on Android. It's looked for before the first start's question as well.

With none, it plays on as it is, the launcher says so, and an online join that's refused for it says why. **REMAKE GAME DATA** (the DATA
page, on Android the GAME page; `remake.c`) then asks for the image, reads it in the background into `CRASHBSH.DAT.new`, as the game has
its data open, and starts the game again, which puts it in place. The USA disc's data never goes old, but can be made again there too.

`playtest.mjs remake --disc IMAGE` checks all of it. `--pick-disc FILE` picks a file as the chooser would, and
`CRASHBASH_USUAL_FOLDER` stands in for the player's folders. A test run never starts itself again.

## A release

Publishing one updates players' games by itself (Updating itself, above).

`node port/package.mjs`, with `TC` set to the toolchain, builds `build/port/release/crash-bash-port-VERSION-windows-x64.zip` (up to
0.3.2 they were `crash-bash-pc-...`; renamed at the user's word, 2026-11-09, the published ones left as they are): the program
with no console window or debug information (its symbol table stays, for a crash's report: The log), its README (`port/release/README.txt`), `recomplauncher.json` (RecompLauncher) and the licences, zipped by Windows' own `tar.exe` so the paths in the zip have `/` (PowerShell's `Compress-Archive`, used up to 1.3.0, wrote `mods\README.txt`). The version is the `project()` one in
`port/CMakeLists.txt`. It fails if the program holds a sample of the game's archive or this machine's paths, or if the program or the hero tool needs a
library a player's system hasn't got (`check_imports`: on Windows any DLL the toolchain has, as 1.5.0 and 1.5.1's tool needed libc++.dll and
libunwind.dll and started on no PC but this one; on Linux anything past glibc's own), and it publishes nothing. The tool links its C++ runtime
in (`-static` on Windows, `-static-libstdc++` on Linux, herotool/CMakeLists.txt), and is built with its own release presets
(`windows-release`, `linux-release` in herotool/CMakePresets.json: no debug information), as 1.5.0 and 1.5.1's, built with the everyday
preset, held this PC's paths and the user's name; `check_program` reads the tool for them now as well as the game. A test here can't see such a gap, as the toolchain is on
this PC's PATH: run a program with only `C:\Windows\System32` on it to see what a player's PC does. Try
the zip with `playtest.mjs ... --exe`, and unzipped by itself, with and without `CRASHBSH.DAT`. The release's notes are in `port/release/`,
`NOTES-VERSION.md`; the release commit goes in by a PR like any change (CONTRIBUTING.md), and the release is made from `main` after it is merged. A GitHub release is called "Crash Bash Port VERSION", as its notes' heading (the user's name, 2026-11-09; the
first six were "Crash Bash for PC", and were renamed): `gh release create vVERSION ZIP TAR.GZ --title "Crash Bash Port VERSION"
--notes-file port/release/NOTES-VERSION.md`.

**Icons.** The window's icon is the PS1 game's memory card icon, the first of its two 16x16 frames in the font's textures, made from the
player's own data as the game starts (`game/main/saveicon.c`) and scaled pixel for pixel to the size the system asks for (`host_set_icon`).
What a download carries itself, the Windows program's icon (`platform/crashbash.rc`) and Android's launcher icon, is a drawn one
(`port/release/icons.ps1` makes both), as the save icon is the game's art (the user's word, 2026-11-09).

`tools/dl node port/package.mjs` builds the Linux one, `crash-bash-port-VERSION-linux-x64.tar.gz` (preset `linux-release`): the program
with SDL3 and zlib in it, so it needs only what every Linux has, as SDL opens the system's own window, sound and Vulkan libraries as it
runs. Its README says the oldest glibc it runs on, from what the program imports. The README is one for both, with `@NAME@` parts that
`package.mjs` fills for each system.

## Running it

**Where its files go** (`platform/folders.c`; the user's word, 2026-11-13): the saves, the settings and the copy of the game's data made
from a disc image are in the user's folder (`%APPDATA%\CrashBash\CrashBash`, or `~/.local/share/CrashBash/CrashBash`), as they always
were: that's the default, at the user's word, so nobody's saves from before are left behind. The launcher's SETTINGS has a DATA page
(`platform/launcher.cpp`, not on Android) with a row for each: USER FOLDER; GAME FOLDER, a folder of its own beside the program (`saves/`,
`settings/`, `data/`); or YOUR FOLDER, once one's been picked with the row under them that opens the system's folder chooser
(`SDL_ShowOpenFolderDialog`). The choices are in `folders.ini` beside the program, or in the user's folder where the program's
can't be written to, when GAME FOLDER isn't offered. A move copies what the new place hasn't got and never writes over or deletes
anything; the saves and settings are used there at once, and the game's data from the next start (a copy in the user's folder is
still found, `platform_data_path`). A test run reads no `folders.ini`. Mods and discs are looked for beside the program and in the
user's folder, as before. Tried on Windows in a copy of the program (2026-11-13): a first run, and a change in the page; the folder
chooser by the user, who called it fine.

**A copy that keeps everything beside it** (GAME FOLDER for all three, with `logs/` there too) writes nothing outside its folder. It
still looks in the user's folder for discs, mods and an old `CRASHBSH.DAT`, but doesn't make it: SDL's `SDL_GetPrefPath` makes the
folder it names, so until 2026-11-19 every start left an empty `%APPDATA%\CrashBash\CrashBash` on any PC a copy ran on.
`folders_user` (`folders.c`) works out the same path (checked equal to SDL's on Windows) without making it, and `folders_path`
makes it when something's kept there. `CRASHBASH_USER_FOLDER` points it elsewhere, for a test: a portable copy on Windows and Linux
left one that didn't exist alone, and one with no `folders.ini` made it and found its data there (2026-11-19).

**`portable.txt`** beside the program, with no `folders.ini` there, keeps all three beside it, without a visit to the DATA page (the
user's word, 2026-11-19, from RecompLauncher's Recomp Standards: what launchers and players expect of a recomp). As a move on the page
does, each start copies what the user's folder has that the program's hasn't (saves, `settings.ini`, `CRASHBSH.DAT`), never over
anything and taking nothing, so a player's saves come along the first time. A choice made on the DATA page writes `folders.ini`
beside the program, and wins from then on. The log's `folders:` line says where each is, and `(portable.txt)`. Tried on Windows
(2026-11-19): a copy with only the program and `portable.txt` took the user folder's save, settings and data beside itself.

**`settings.ini` is commented**: a line before each setting saying what it does and what it takes, as RecompLauncher's standards ask
("every option written out and commented"). The game writes the whole file again when a setting changes, so a line added by hand goes
then, but a value changed by hand stays. Reading it, `;` and `#` lines are skipped (as they always were: they match no setting),
`key = value` is `key=value`, and a key or controller button can have another program's name for it (`controls_key_from_id`,
`controls_button_from_id`): a browser's (`Enter`, `ArrowUp`, `KeyZ`, `ShiftLeft`, `Numpad1`), short ones (`Esc`, `LShift`, `LMB`,
`Mouse1`) and a pad's by its shape or place (`Cross`, `South`, `LB`, `L1`, `RT`, `Options`, `DPad Up`), as well as SDL's. The file's
always written with SDL's. A name it doesn't know (`WheelUp`) leaves that button as it was.

Run `build/port/windows-clang/crashbash.exe` from the repo's root, where it finds the game's data in `build/disc/`. It also looks for `CRASHBSH.DAT` in the current folder, next to the program and in the user's folder, where a disc image's copy goes the first time it runs (`platform/discimage.c`): an image next to the program or in the current folder is used with no questions, and otherwise it asks. The
launcher opens first (The launcher, below), and what's chosen is kept in the user's folder (`platform/settings.c`).
Keys at first: arrows, Z = Cross, X = Circle, A = Square, S = Triangle, Enter = Start, Right Shift = Select, Q and W = L1 and R1, 1 and 2 = L2 and R2.
SETTINGS has a CONTROLS page to change them, and a controller's buttons (the same for every controller), at the user's word
(2026-11-10; as simple as it can be, also theirs): a row for each of the game's buttons, showing what plays it on what the player's
using, its key or, once a controller's had the last press, its controller button (`host_using_gamepad`), as modern games' prompts
follow the controller. A row, Cross, then whichever's pressed first, a key or a controller's button, is its new one; one another button
had swaps with it, so each has one; Esc, or a few seconds with nothing, keeps it; RESET TO DEFAULTS puts them all back. A key's place can hold a mouse button instead (the user's ask,
2026-11-18): a click while a row waits is that button for it (left, right, middle and the two side ones), kept as `key_cross=Mouse Right`
(`KEY_MOUSE` in `controls.h`). In the game it plays its control as a key does, through player 1's pad, so online it goes to the others
as any press; but not while a menu has the mouse (the game's own menus, `menumouse.c`, and the launcher's: `host_mouse_for_menus`), where a
click chooses a row. Unbound, a click does nothing to the game: the game's fingerprints with and without one are the same, and with Cross
on the right button they part at the click. They're kept in
the settings file by SDL's names (`key_cross=Z`, `pad_cross=a`; `platform/controls.c`). The face buttons show as the font's pictures of
them (`\xFC` Cross, `\xFD` Circle, `\xFF` Square, `\xFE` Triangle), and so do a PlayStation controller's. Two columns, keys and
buttons, were tried first and dropped by the user: the game's letters aren't one width, so a second column needs text records of its
own, and slot 0's 32 are all taken. `playtest.mjs controls` checks it with pretend keys.

**The mouse** works the launcher (the user's word, 2026-11-10: "we should be able to click around the menu"): Dear ImGui's own
mouse, a tab, a page or a row clicked, a value's arrows clicked, a right click Triangle (back) and the wheel up and down the rows.
What a click does is kept from the drawing and done at the launcher's next step (`act`, `do_acts`), as a press is. Where a screen's
only press is START (HOST GAME's), it's the PLAY pill at the foot that's clicked. Touches that SDL turns into a mouse aren't it, as
touch has buttons of its own. `playtest.mjs controls` drives it with `--mouse`.

**The cursor is for the menus** (a player's request, 2026-11-19: in fullscreen with a keyboard and mouse, a nudge brought it back
over the game). It shows as soon as a menu has the mouse (`host_mouse_for_menus`: the game's own menus, the rules' pages, the pause
menu and the launcher), and hides once none has had it for half a second, so it doesn't flicker between one menu and the next; in
play a moved mouse leaves it hidden. A test run logs each change (`cursor: hidden at vblank N`), and the `mouse` suite's Battle checks
it hides in play and comes back for the pause menu. A pretend mouse can't see the system's own cursor, so that it really goes is the
player's to see.

**The mouse in the game's own menus** (the user's word, 2026-11-10: "the menu should be clickable in game too";
`game/main/menumouse.c`). Online, every machine plays the same game from the same presses, so the mouse can't choose a row itself as
the launcher's does: it presses this machine's first pad, as the keyboard does (`platform_mouse_buttons`, held with its own in
`platform_local_pad`), and those presses go to the others like any. Pointing at a row presses up or down (left and right for rows side
by side) till the menu's own cursor is on it; a click does that and then presses Cross, or on a row with a value (SOUND's, VIDEO's) left
or right by the half clicked, as Cross leaves those pages; a right click is Triangle, and the wheel up and down. Some things are buttons
with no cursor: an arrow, a line saying what Cross does (PRESS X BUTTON TO SELECT, START BATTLE), the game options' panels by their
halves, the rules' pages anywhere. One press at a time, held a step and let go a step, and the next waits till the cursor's moved, or
long enough that it won't (40 steps online, where it's played late): a row it can't reach is given up on. Only a menu this machine's
first player chooses in takes it, so a joiner's mouse works their own pause menu and not the host's title screens. Each menu tells it
its rows every frame (`menu_mouse_list`, then `menu_mouse_row`, `menu_mouse_text` or `menu_mouse_sub`): the pause menu's from
`DrawHudEntries` as it draws them, the title screens' (main menu, players, NEW/LOAD, OPTIONS and its pages, character select, level
select, battle type, game options), the tournament select's and the memory card's from their text objects' boxes as last drawn
(`menu_mouse_drawn`, from `draw_text_nas`). A Battle's results menus are the pause menu's lists. Not done: the warp room's door picker
and save computer, the name entry's keys, the cheat menu. The launcher takes the mouse as it is, through `menu_mouse_take`, so nothing's
read twice. A test's pretend mouse shuts the real one out. `playtest.mjs mouse` plays a Battle and a Tournament through by it, and
`online` has the host's mouse in the menus, quitting by it.

**The sticks' deadzone** (GitHub issue 1, 2026-11-10: "Currently I feel it's bit high"). The game takes a stick for a d-pad direction,
which is what moves a hero, only once one axis is past 0x24 or 0xDB, nearly three quarters of the way out (`pad_read`), as on the
PlayStation; on a diagonal that's all the way. STICK DEADZONE, first on the CONTROLS page with a line under it (the user's word on
where), is ORIGINAL, that, or 10% to 60%: with one, a stick is pushed further out along its own angle by as much as puts the game's
line at the deadzone, the same distance out every way round, never past the square the game reads (`controls_stick`,
`platform/controls.c`). It's done to each player's own controller before the game has it, so online each machine's players have their
own and every machine sees the same presses. While it's chosen, a box of its own in the panel's empty right-hand side (the user's
word, so nothing else moves) shows a ring for the stick's reach, the deadzone in it (ORIGINAL's a square, as it's each axis on its
own), and a dot for where player 1's stick is, green once it'd move a hero (`draw_deadzone`). On that row the stick is only for
trying out there: the d-pad and the keys change it and move off it. It's kept as `stick_deadzone=N`. `--check-sticks` (a `ctest`)
checks the line's at the deadzone at every angle, through the game's own averaging of a stick, and that ORIGINAL is as it was;
`playtest.mjs pads` has a Battle where a stick a third of the way out moves the hero at 20% and not at ORIGINAL.

**Button prompts** (the user's word, 2026-11-18: modern prompts for Xbox, PlayStation and Nintendo controllers and the keyboard and
mouse, following player 1's controller). The game's pictures of its buttons are images in its font: the face buttons (`\xFC` to `\xFF`
in its text), and the d-pad (0x63), L1 and R1 (0x67, 0x68), which the minigames' rules pages draw by number, as they do the face buttons
and the arrows. So they're swapped where the renderer picks their texture (`prompt_texture` in `main/draw.c`), whatever draws them, in
text, on a rules page or in 3D: every game's rules pages were checked with XBOX (2026-11-18, modes 0 to 32 as a trophy challenge,
`--mode N --level-flags 1`, which opens on them), and nothing of the original's was left. The font has no L2 or R2. Each is drawn as what plays that
button now, by the player's own keys and buttons (`platform/prompts.c`). The pictures are [Kenney](https://www.kenney.nl)'s
[Input Prompts](https://kenney.nl/assets/input-prompts) 1.5a, CC0, at the user's word (2026-11-18: "use Kenney's", in place of ones first
drawn in code): the first art the port ships, the 128-pixel ones it uses kept in `port/assets/prompts/` with Kenney's `License.txt`, and
built into the program as data (`embed.cmake`, run by CMake), so every build has them with nothing to package. Credited in the READMEs.
A controller's is its button in that kind's own look, by its place (SDL's south, east, west and north): an Xbox's coloured A, B, X, Y, a
PlayStation's coloured shapes, a Nintendo's B, A, Y, X (its A is on the right), a Steam Deck's; and its shoulders, triggers, d-pad and the
rest. A key is its cap; the keyboard's d-pad is the four keys bound to up, down, left and right, Kenney's own caps cut to their edges
and set as an upside-down T (`load_keys`), as his picture of the arrow keys is blank caps, which at their size were white blocks (the
user's ask). With the mouse in hand Cross and Triangle are its left and right buttons, as they are in the menus (not on the
CONTROLS page, where keys are chosen). A key or button Kenney has no picture of keeps the game's own. Kenney's are white with the letter
cut out, so as each is loaded the letter's hole is filled dark and a dark rim put round it, as the game's own letters have (`ink_in`),
every one at the same scale, so keys and buttons are one size wherever they are (`TILE_ROWS`; a controller's d-pad, a picture of
the whole pad, the original's), and it's made the size it's shown and given the original's 32 x 16 texels, so no text moves. PROMPTS, on the CONTROLS page under STICK
DEADZONE, is AUTO (the default; AUTO DETECT in the launcher), ORIGINAL (ORIGINAL ICONS there, with the preview showing the font's
own pictures, `launcher_game_prompt` in `draw.c`: the user's words, 2026-12-20), XBOX, PLAYSTATION, NINTENDO, STEAM DECK or KEYBOARD, kept as `button_prompts=auto`. AUTO goes
by what player 1 pressed last (`host_prompt_device`, `sdl.c`): a key, the mouse (clicked, or moved a little way), or player 1's own
controller, whose kind is what SDL calls its bottom button (A, Cross or B; `host_pad_prompts`), a Steam Deck by its USB ids, and others
an Xbox's; before any press, a controller if player 1 has one; touch has the original's. The CONTROLS page always names the
face buttons in words, CROSS to TRIANGLE, and shows their pictures as their values, ORIGINAL too (the user's word). Only drawing changes, so online play is untouched: each
machine shows its own player 1's. Test runs have ORIGINAL unless `--prompts` says, so their pictures are as they were; `--prompt-sheet FILE`
draws every style's on one PNG. Not changed: words in the game's text (START, L1), and pictures of a controller that aren't the font's.

**A controller's buttons in the game's own look** (the user's word, 2027-01-01: Kenney's "looked a bit out of place with the overall PS1
aesthetic"). CRASHARKI drew an Xbox's A, B, X and Y in their colours, the same four in white, LB and RB, L and R, and d-pads, as the
font's own pictures are: 19 PNGs. Each is the font's own picture of a button with other colours and another letter, its outline and
shading pixel for pixel (a face button's 30 x 15 disc, L1's and R1's 36 x 13, the d-pad's 60 x 30), so the PNGs can't be in the
repo. They're kept as patches from the font's picture to CRASHARKI's, as a mod's files are (`port/assets/prompts/pixel/*.bps`, made by
`make.mjs` there against the pictures `--dump-prompts DIR` writes, and built in by `embed.cmake`), and the game makes each picture from
its own font as it runs (`pixel_picture` in `platform/prompts.c`, by `bps_apply`; `launcher_game_prompt` in `draw.c` gives the font's).
A patch's checksum says whether the font's picture is the one it was made for: if it isn't, Kenney's is shown and the log says so.
The picture is the texture's own size, texel for texel, so it's drawn as the font's own is, TEXTURES and all. Which is shown is by
Kenney's picture's name (`Pixels`): XBOX has the coloured four, LB, RB and the dark d-pad with white arrows; NINTENDO the white four by
their places, L, R and the light d-pad with dark arrows; STEAM DECK the white four, the font's own L1 and R1 and the light d-pad;
PLAYSTATION the font's own, whichever button plays the control. What has no picture keeps Kenney's: a trigger or another button that
plays a control, every key, and the mouse. The other five d-pads are kept as patches, and not shown. The launcher's own pictures stay
Kenney's, but the PROMPTS row's preview, which shows what the game will. Checked on the rules pages of Jungle Bash and Crashball with
XBOX, NINTENDO, STEAM DECK and PLAYSTATION.

The launcher's tabs are PLAY, ONLINE, SETTINGS, CREDITS and QUIT (The launcher, below); a new setting is a row in its page's
`build_rows` and a case in `change` and `row_value` (`platform/launcher.cpp`), with its words in `assets/lang/en.txt`. The main
menu's EXIT comes back to it.

**Controllers.** Each controller is a player's, as each was plugged into a port on the PlayStation: player 1 has the keyboard, the
first controller and on a phone the touch buttons, and each other controller is the next player, a third or fourth making the game
see a multitap (`pads_read`). The game's own players menus offer as many players as there are controllers in a row from player 1, as
the PlayStation's did. A controller pulled out leaves its player with none and nobody else's changes; plugged in again it's that
player's again, and a new one takes the first player with none (`platform/sdl.c`, by each controller's GUID, name and serial). With two
or more, PLAY opens the players screen first (the user's idea, 2026-11-10): each controller's name in its player's row, moved up or
down by pressing up or down on that controller, its row lit and the controller buzzed so its player sees which it is; START plays and
Triangle goes back (`update_players` in `launcher.cpp`, `controllers.h`). `playtest.mjs pads` checks all of it with pretend controllers.

For testing, any run with `--frames N` ignores the saved settings and skips the menu, and its window opens on a second monitor if there is one.
On Windows `CRASHBASH_DESKTOP=N` opens the window on virtual desktop N (1 is the first; Win+Tab shows them), without taking the
keyboard, so tests stay out of the way of someone working on another desktop (the user's word, 2026-12-31; `platform/desktop.c`, the hero
tool's window too). A window on a chosen desktop is never maximised, as Windows would change to its desktop. Test windows on desktop 1
still came up in front of the user now and then, and fenced their mouse in (their word, 2027-01-01), so the play tests and the
remaster's check set `CRASHBASH_DESKTOP=hidden` themselves: the game starts itself again on a desktop of a window station of its own
and waits for that copy (`desktop_hidden`, first thing in `main`), which is never seen and has no keyboard or mouse to take; it draws
and takes its shots as anywhere, and its output and exit code are the run's. Set it for a run by hand too. To watch a test, `CRASHBASH_TEST_DESKTOP` is what the two tools pass on
instead: a number, or nothing for the desktop that's up. RetroArch and Android's emulator are other programs, whose
windows it can't move (the emulator has `-no-window`).

The options:

| Option | What it does |
|---|---|
| `--image FILE` | copy the game's data from this disc image first, to `--data`'s path if it's given, and otherwise the user's folder |
| `--antialias N`, `--smooth`, `--widescreen`, `--upscale N`, `--sharp-icons`, `--buttons-apart` | those settings, for this run (`--sharp-icons` is ICONS: CRISP, `--buttons-apart` Android's MOBILE FOLD) |
| `--level-flags HEX` | with `--mode`, a challenge's flags as a door would set them, as a one-player game: `80` is a crystal's, on the level's other map, and `81` a crystal Battle's. The other three are the computer's. It opens on the rules, so press through them; `--bot` plays it |
| `--mods-dir DIR`, `--mod NAME` | look for mods only in DIR, and turn one on (its zip's or folder's name), for this run |
| `--texture-pack DIR` | a folder of PNGs as a mod that's on, a path or a name under `packs/`, for this run |
| `--dump-textures DIR` | save each texture as it's first drawn, named as a mod needs it |
| `--dump-files DIR` | save the archive's files, all but its code, named as a mod's `files/` has them, and stop |
| `--log-files` | print which archive files each read is of |
| `--frames N` | stop after N vblanks |
| `--skip-intro`, `--skip-loading` | the menu's two skips, for this run |
| `--fps 30\|60\|120\|unlimited` | the frame rate, for this run |
| `--vsync 0\|1` | V-Sync off or on, for this run |
| `--turbo` | don't wait for the clock, to reach late moments quickly |
| `--pretend-pads N` | plug in N pretend controllers (SDL's virtual gamepads, "Pretend pad 1" on), and use no real ones; up to four can come and go |
| `--pad-press P N BUTTONS` | hold pretend controller P's buttons (1 to 4; hex, `platform.h`) from vblank N for a few vblanks |
| `--pad-stick P N X Y` | put pretend controller P's left stick at X, Y (percent of the way out, -100 to 100) from vblank N, till it's moved again |
| `--prompts STYLE` | the button prompts, for this run: `auto`, `original` (a test run's own), `xbox`, `playstation`, `nintendo`, `steamdeck` or `keyboard` |
| `--prompt-sheet FILE` | draw every style's button prompts on one PNG, and stop |
| `--key-bind CONTROL NAME` | a control's key or mouse button for this run, as the settings file has them: `--key-bind cross "Mouse Right"` |
| `--stick-deadzone N` | the sticks' deadzone, in percent (0: the game's own) |
| `--mouse N X Y WHAT` | a pretend mouse at vblank N: to X, Y, and there `move`, `click`, `right` (a right click), `up` or `down` (the wheel). In the launcher X and Y are its own units, 720 high from its top left (a 1280 x 720 window's pixels); in the game's own menus a 640 x 480 picture's units from its middle. The real mouse is left out |
| `--check-sticks` | check the deadzone's line is where it should be at every angle (a `ctest`) |
| `--pad-unplug P N`, `--pad-plug P N` | pull pretend controller P out, or plug it in, at vblank N |
| `--key-press N KEY` | hold a pretend key (SDL's name: `J`, `Escape`, `Right Shift`) from vblank N for a few vblanks, through the CONTROLS page's keys as a real one is |
| `--depth-clip` | draw as a device without depth clamping does (some phones): a point outside the depth range is clipped, not drawn at its edge (gfx.c, `make_device`) |
| `--draw-every N` | draw one frame in N, and any a shot needs, so a long test runs as fast as the game's logic can |
| `--heroes A B C D` | with `--mode`, the four players' heroes, 1 to 8 (0: the demo's own): 1 Crash, 2 Coco, 3 Cortex, 4 Brio, 5 Tiny, 6 Koala Kong, 7 Dingodile, 8 Rilla Roo |
| `--mode N` | go from the main menu straight to game mode N, played by the computer, with TESTING on screen and no time limit. It's the game's demo, whose pause bit stops what waits on a pause; Polar Push's tilt doesn't wait on that bit (the game never demos its tilting levels). Mode 43, the tournament's podium, is as at a tournament's end: Crash, Coco, Cortex and Brio (or extra heroes in their places), player 1 first. 100 and up are the cutscenes: 100 the adventure's opening, 101 to 103 the endings (good, evil, a mixed team's), 104 to 115 what the masks say after each warp room (good, evil and mixed of the first, then the next). **Esc** closes it, as it does a boss or Adventure test (`--aim`, `--adventure`): anything with TESTING on screen, as the hero tool's Preview starts (the user's word, 2026-11-23; sdl.c's `EscClosing`, a pretend Esc, `--key-press N Escape`, too) |
| `--tile I N` | put this window in slot I of a grid of N on the screen, to watch several test runs at once |
| `--wav FILE` | record a test run's sound (test runs are silent otherwise) |
| `--sound` | play a test run's sound, for one that's being watched |
| `--game-clock-sound` | mix the sound a vblank at a time by the game's clock, as online play does (Online play, below), not as the sound device asks |
| `--fingerprints N` | print the game's fingerprint every N steps (`game/main/fingerprint.c`; Online play, below) |
| `--host [ADDRESS:]PORT`, `--join ADDRESS:PORT` | host an online game, or join one (Online play, below); `--net-joiners N` is how many machines the host waits for (1) |
| `--net-delay N`, `--net-patience MS` | an online game's delay in steps, and how long the host waits for a machine that's stopped answering |
| `--net-lag MS`, `--net-loss N`, `--net-differ STEP`, `--net-vanish STEP`, `--net-stall STEP MS` | tests of online play: late and lost packets, a machine that disagrees, vanishes or stalls |
| `--net-record FILE`, `--replay FILE` | keep an online game's presses, step by step, and play them again with nobody else |
| `--macro-until N` | `--macro`'s pattern stops at vblank N |
| `--then` | what follows is for the game's next start (an online game from the launcher starts it again): presses, shots, `--frames` and `--turbo` |
| `--online-local`, `--online-port N` | the launcher's online games are this PC's alone, and on that port |
| `--online-pretend-router open\|refused\|none\|shared` | hosting asks no router for a port, and is told that |
| `--check-router` | list this PC's network adapters and what each is taken for, then ask the router for a port as HOST GAME does, a step at a time, saying what each step found, and close it again: for when hosting says the router won't, or doesn't offer a virtual network's address |
| `--check-save FILE` | whether a save file is one the game could have made, as an online game's host's has to be (`card_check`; Online play, Hardening) |
| `--online-pretend-network "NAME=ADDRESS"` | a test: this PC has one more network adapter, called that, with that address |
| `--make-code ADDRESS N`, `--check-codes` | print the join code for an address and port N of the eight; check codes are made and read right |
| `--controllers none|N`, `--no-sound` | for several copies of the game on one PC: this copy uses no controller, or only the Nth found (from 1), read even when its window isn't in front; and plays no sound |
| `--shot N FILE` | save vblank N as a PNG |
| `--pretend-cap N` | hold each picture back to the next of N a second, as a frame limiter outside the game (RivaTuner's) does |
| `--pace-log` | log how evenly UNLIMITED's pictures follow the game's clock: how far the game's time from one picture to the next is off the real time, and how many pictures showed no movement |
| `--press N BUTTONS` | hold pad 1's buttons (hex, `platform.h`) from vblank N for a moment |
| `--no-launcher` | start with the saved settings, without the menu |
| `--launcher` | open the menu in a test run too (drive it with `--press`) |
| `--window W H`, `--render W H` | the window's size and what the game draws at, for this run (`--render 0 0`: match the window). A size the screen can't hold, title bar and all, opens maximised |
| `--cheat-menu` | the cheat menu on, for this run |
| `--save-states` | save states on, for this run (Save states): with `--key-press N F1` and `F2` |
| `--macro N HEX:VBLANKS,...` | a repeating pattern of buttons on pad 1 from vblank N (`;` between steps does too, for Android, whose launch splits arguments at commas). A test run logs a boss fight's health |
| `--stall N FILE` | stops a boss fight that's made no progress in N vblanks, with a shot in FILE; the log, written as it goes, says where it stuck |
| `--aim` | a test run's player for the boss fights (`port/tests/bossbot.c`): it looks where things are and only presses the pad's buttons |
| `--bot`, `--cheats HEX` | the game's own AI plays pad 1 and its fight's state is logged; cheat flags kept on (`shell.h`, `cheatflags`: 2 is no death) |
| `--boss-beat N` | marks the boss beaten at vblank N, to test what follows. A test run also prints each change of game mode |
| `--stick N LX LY` | a test's analog pad with motors on pad 1: its left stick at these (hex, centre 80) from vblank N for a few vblanks. A test run prints the rumble it asks for |
| `--no-window`, `--data`, `--saves` | no window (nothing's drawn and no shots are taken, but the game plays as it would; a player's game whose window can't be made says so and stops, and a test run's plays on without one), and where the game's data and the saves are (a test run keeps no saves without `--saves`) |

**Play tests.** `port/tests/playtest.mjs` plays the real game through its pad, by Node on the host, with your own game data, and says what passed:

```sh
node port/tests/playtest.mjs bosses
node port/tests/playtest.mjs modes
node port/tests/playtest.mjs adventure
node port/tests/playtest.mjs same
node port/tests/playtest.mjs menu
node port/tests/playtest.mjs mods
node port/tests/playtest.mjs heroes
node port/tests/playtest.mjs hero roo
node port/tests/playtest.mjs identical
```

`bosses` beats every boss from a real Adventure, by each fight's own rules, and back to the warp room; `--watch` shows them at normal speed with sound, and `--hero bobby` plays them as a hero pack's hero (`--extra-hero 0 bobby`, the repo's mods on). `modes` runs every game mode, played by the
computer, with `--asan` for the AddressSanitizer build. `adventure` plays a new Adventure with no cheat flags, door by door, until there's nothing left to win, saves at the computer, loads that save in a new run, and passes at 200%. A challenge it keeps losing gets weaker computer heroes and in the end ones that stand still, and the log says which. `--resume` carries on from its last save, and `challenges` plays any challenge alone. `menu` goes from the title screen into a game by the pad alone. `packs` and `mods` check textures and files from mods by the pictures of one mode: zips stored and deflated, a zipped folder, which of two wins, broken zips, and archive files at the same size, bigger and moving the rest. `shots FROM STEP COUNT` makes a contact sheet of one run. `heroes` checks in a few seconds that the hero packs load: one short game
with them as the players, each made from its disc and drawn as itself. That's all a release or a change elsewhere checks of them (the
user's word, 2026-11-09). `hero ID`, for work on that hero, plays it in every game, four of it at once, and checks from the log that each game draws it in a model of its own of that game's kind, with a contact sheet of them (docs/EXTRA_HEROES.md, the checklist); `same --hero ID` compares its pictures and sound with a baseline of its own. `identical` checks that the game repeats itself exactly, for online play (Online play, below): the same presses under each picture setting, by the game's fingerprint after every step, in about two minutes, with `--all` for every game mode too and `--against FILE` for another system's fingerprints. `online` plays whole online games with every machine a copy of the game on this PC (Online play, below). What they leave is in
`build/port/playtest/`.

**Frame rates.** The game's logic runs at about 30 frames a second (2 vblanks a frame) and stays there, because its movement is per frame. At 60 and 120 the renderer keeps the game's last two frames and draws steps between them, so what's shown is one game frame behind. Triangles are matched by name: `draw_owner` says which object is drawing, and a face number or the order within that object does the rest (`gfx_mark`). What has no owner, like some 2D, just appears. A triangle that jumps more than a quarter of the screen isn't moved. An object that draws another of its meshes this frame, a flipbook (the bash modes' falling wumpa fruit turn by 14 meshes, a new one every other frame), has none of its triangles found, and they were drawn where they are now while the frames between were drawn one frame behind: it went ahead and back every frame as it fell (a player's report, 2026-11-30). Each triangle also knows its object whichever mesh (`gfx_mark_owner`), and an object none of whose triangles were found moves as all its triangles' middle did (`follow_owners`): in Jungle Bash's first 600 frames, objects whose drawing jumped as a frame began went from 641 to none. The window keeps being maximised as `maximized=1` in the settings, not as its size, and the menu's WINDOW SIZE goes through the sizes that fit on the screen, then MAXIMISED (`step_window`). With vsync on, a picture past the screen's rate would wait for the screen and hold up the game's clock, which ran the game at half speed at 120 on a 60 Hz screen, so well above its rate a share of the pictures is left out (`picture_fits`). UNLIMITED (`fps=0`, players' ask, 2026-11-28) times its pictures by the clock instead of by a count: as many as the screen takes with vsync on (its refresh rate, as 144 or 240 Hz, where 120 would judder), else up to 500 a second (`GFX_UNLIMITED_CAP`: more is only heat), each drawn as far between the two frames as the time since the last frame says (`gfx_unlimited_rate`, `host_wait_vblank`). That time is the game's own clock, when each step was due (`gfx_step_at`), not when a frame got done; with vsync off a picture is of when it'll show, a gap after the last one if presenting's being held up (`ShownAt`, `ShownGap`); and the next picture starts from when a held-up present let go. A frame limiter outside the game (RivaTuner's, a player's report, 2026-11-30) holds each present back: going by when frames got done and when a picture was begun, at a 60 cap the game's time was off the real time by 16.5 ms a picture and a third of the pictures showed no movement, and held-up presents followed each other through a whole step, holding up the game. Now 0.8 ms and none (a 144 cap 0.4 ms; no cap 0.1 ms at 500 a second; vsync on 0.3 ms), measured by `--pretend-cap N` and `--pace-log`. Drawn half a gap before it shows, so a cap adds as little delay as it can and stays smooth (1.3 ms at a 60 cap). `--pace-log` says how far behind the game the pictures are too: above 30 a picture is one game frame behind (it's drawn between two frames, so it waits for the second), 34 ms with vsync on or off, and a 60 cap 42 ms (50 drawn a whole gap before). That frame is why 60, 120 and UNLIMITED feel a little slower to answer than 30 (a player felt it, 2026-11-30): 30 draws each frame as it's made. While stepping, a picture the screen has no room for is dropped, so running free with vsync on would only draw pictures nobody sees. The game is the same at every rate: a run's fingerprints at 30 and UNLIMITED match.

**Depth.** The game sorts by bucket, as a PS1 must. Solid parts of `draw_object`'s models also test real depth against each other, so a moving model's faces don't swap. The map, effects and anything semi-transparent or with a layer of its own stay in the game's order alone.

## The launcher

The menu the port opens on (the user's design B, 2026-12-05, after the old one in the game's own menus grew too big for its screen;
`platform/launcher.cpp`). It's drawn with [Dear ImGui](https://github.com/ocornut/imgui) (CMake fetches it, by hash) over the game,
in its own fonts, Lilita One and Inter (SIL Open Font License, fetched by CMake with their licences and built into the program,
`launcher_fonts.c`), and laid out in its own units, 720 high (or 1000 wide in a narrower window), so it's the same at any size.

- **Behind it is the game**, playing a demo of Crashball over and over (`settingsmenu.c`, now only the launcher's driver, starts it as
  the title screen's own idle demo is started; `DEMO_MODE`), dimmed. It was Pogo Painter, the title screen's first demo, till the
  user's word (2026-12-20): the examples below look at a hero from close, and one bouncing on a pogo stick made them feel sick,
  where Crashball's heroes stay at their goals under a camera that doesn't move. So the VIDEO page's settings show as they change, in the game itself, and the row's
  preview on the right is the game's own picture (its top left, the heroes' pictures, for ICONS). Square compares a row with the
  original's setting in the game, putting it back till Square's pressed again or the row's left (`compare_start`: a copy of the
  settings, `settings_apply`). The CONTROLS page's previews are the stick's deadzone, drawn over the game, and the button pictures the
  game will show.
- **Examples** for the VIDEO rows whose change is hard to see in a moving game (the user's ask, 2026-12-05: antialiasing zoomed in
  was hard to see; and in the game's own models, not made-up ones, the user's word): RESOLUTION, FRAME RATE, VSYNC, ANTIALIAS,
  TEXTURES, UPSCALE and ICONS split the preview, zoomed in on the same place, the player's picture on the right and on the left the
  same with only that setting as the PlayStation had it (not all of them at once: a 240-line picture blown up as squares is no
  fairer to the game than to the setting, the user's word), following the value as it changes (`draw_example`). The left is a
  second picture `gfx.c` draws only while the launcher asks for it (`gfx_want_psx(GFX_PSX_*)`, `gfx_psx_picture`) from the same
  frame's triangles at the same step, one sample a pixel: at 240 lines for RESOLUTION, shown smoothed as a television did; once a
  game frame for FRAME RATE; with square texels for TEXTURES; and for UPSCALE and ICONS with each upscaled or crisp texture's
  `plain` twin, the game's own made beside it in the atlas (ICONS takes a hero's picture's twin whichever way it's set, so the
  left, labelled PSX, stays as it is while the value's changed: with ORIGINAL it had shown UPSCALE's, the user saw, 2026-12-20). Each looks where its setting shows (the user asked whether AA and UPSCALE did anything: on the
  arena's flat floor they hardly showed): ANTIALIAS, TEXTURES and UPSCALE at a player's hero, followed as a camera would
  (`gfx_psx_model`), and ICONS, and UPSCALE with ICONS ORIGINAL, at a hero's picture (`gfx_psx_icon`). The game says which
  triangles those are (`gfx_mark_shows`, from `draw.c`: `draw_owner` for a subengine that is one of `Heroes[]`' own or a later
  part of its engine, so in any game and whatever the hero rides; `draw_face_quad` for a sprite `is_icon` knows, whether or not
  ICONS makes it sharp), not a guess from the picture: the model with the most faces was often a tree (the user saw it), and the
  first icon-textured triangle wasn't a picture on screen with ICONS CRISP, while ORIGINAL only looked right by a fixed top left
  guess. The hero is the one furthest up the screen whose middle's on it, which in Crashball is the top player (the user's word), and
  stays the same one till another's well above it; its box is its solid faces (its shadow is drawn with it); the picture is the biggest all on screen, the top left of those as big. The view follows a hero's place
  closely (a jump is fast: a slow follow cut its head off) and its size gently, and goes straight there when the row changes what
  it looks at. VSYNC off tears the right half at a wandering line, as a screen would. To look at them: `--launcher --skip-intro
  --press` to the row and `--shot`, one window at a time and with the user's own settings as flags (`--widescreen --sharp-icons
  --antialias 8 --fps 120`); at more than 30 FPS a shot can miss the launcher (a picture the card had no room for), so take a few.
- **Esc quits** the launcher (as QUIT does: settings saved), unless a control is set to Esc, a key is being set, or the JOIN code
  is being typed.
- **PLAY starts the game again from its beginning** (`platform_restart`, as an online game does: Online play, The start), without
  the demo that played behind and with the settings as they are, so the game's the same a fresh start gives (`playtest.mjs
  identical`). With two or more controllers it opens the players screen first.
- **Tabs**: PLAY, ONLINE, SETTINGS (pages GAME, VIDEO, CONTROLS, MODS and, not on Android, DATA), CREDITS and QUIT. Left and right, or
  L1 and R1, go along the tabs, and down or Cross into one; L1 and R1 change SETTINGS' page inside it; up and down go through the
  rows, past their headings; left and right change a value, Cross chooses, Triangle goes back, START plays from anywhere. A held
  direction repeats after two thirds of a second, five times a second. The left stick is the d-pad, but on STICK DEADZONE. While the
  launcher's open the game sees no pads (`platform_pad`), and nothing buzzes.
- **The pictures of the buttons** are Kenney's, as the game's prompts are (`platform/prompts.c`): the hints at the foot and the
  CONTROLS page's values follow PROMPTS, and player 1's device is named at the top right with its Cross.
- **CREDITS**: the project, the tools it's made with, the game's owners, Kenney's prompts and the fonts, and the languages there are,
  each with how much of it is done (a click chooses it). THE PROJECT'S PAGE opens the repo in the browser (`platform_open_url`; a
  test run only says so).
- **Its words are in files**, so a player can translate it: `assets/lang/en.txt`, built into the program (`assets/lang/embed.cmake`),
  and copied beside it as `lang/en.txt` to be copied and translated. Every other `.txt` in `assets/lang/` goes with it, in a build
  (CMake), a release (`package.mjs`) and the APK's assets (`android/build.sh`; one in the app's folder's `lang/` is read before
  the APK's), so a translation ships by being added there. A file `lang/<code>.txt` beside the
  program is a language (`--launcher-language CODE` for a test run in one); a row's words longer than the English fit by the value taking
  more of the row (its left arrow moves, to `VALUE_MOST`), then smaller letters, and the label smaller letters, then two lines, in the row's
  middle (`list_row`; a translator's notes, 2027-01-01). The memory card's import and export say theirs from it too (`card.*`, `cardimport.c`:
  the window EXPORT TO A CARD asks in, the file chooser's kinds, and what's said after). LANGUAGE on the GAME page (shown once there's a choice) and CREDITS choose it, kept as
  `launcher_language` in `settings.ini`. A line a file hasn't got is English. How to make one is
  [docs/TRANSLATING.md](TRANSLATING.md). Only people translate it (the user's word, 2026-12-05): the repo has English, and
  what people have sent: Spanish, by CRASHARKI (2027-01-01). The game's own words are the disc's: a launcher language that's one of the European disc's (en, fr, de, it,
  es) chooses the game's too, with that data.

A test run logs where it goes: `launcher: open`, `launcher: tab NAME`, `launcher: page NAME`, `launcher: play at vblank N`, `launcher:
compare on|off`, `launcher: language CODE`, and the CONTROLS page's `controls:` lines. `playtest.mjs controls` drives it by keys, a
pretend controller and the mouse; `pads` its players screen; `online` its ONLINE tab; `identical` its PLAY.

## The log

A player's run writes everything it says to a file of its own in `logs/` beside the program, `crashbash-DATE-TIME.log` (the
user's word, 2026-11-19), or in the settings folder's `logs/` where the program's folder can't be written (`platform/crashlog.c`). Two
copies started in the same second get `-2` and on. As a run starts, the logs there not written to in 14 days are deleted: only
`crashbash-*.log`, nothing else in the folder. It's unbuffered, so what's there when the program dies is all it said, and the game
says little: a line a level. Output sent to a file or a pipe already (`crashbash > out.txt`) stays there, and a test run's
(`--frames`, `--no-window`) stays where it was, so play tests never make logs. Android is the same, with `logs/` in the app's folder
that a PC reaches over USB, from the very start of `main`; its test runs still write `log.txt` there, which `playtest.mjs` reads. Its
library keeps its symbols too, and the crash report reads them from it. Tried on Windows, in `tools/dl` and in Android's emulator
(2026-11-19): a player's run's file, a crash's report (`--check-crash`), and a 20-day-old log deleted while a 9-day-old one and
another file stayed.

What it says, so that a report needs nothing else (added after two reports of 1.3.0 crashing, 2026-11-19, whose log had none of it):

- First, the version, the commit it was built from (`+` for changes not committed, from CMake's configure), the system and its build,
  the CPU, the memory, and the GPU with its driver (`gfx:`).
- Every setting a player can change (`settings (start):`, `platform/settings.c`, `settings_log`): picture, frame rate, the intro and
  loading, the cheat menu, save states, button prompts, the stick's deadzone, online sound, every key and controller button, and the mods on and
  off. Again as `settings (play):` when the launcher's PLAY starts the game, and `settings (online):` when an online game does, as
  the launcher may have changed them (added for a report of an online game parting, 2026-11-24).
- Which disc's game it is (`game:`, in `main.c` once the data's open): `the USA disc (SCUS-94570)`, or `the European disc
  (SCES-02834), in fr` with the language it shows and plays; and when the European data was made before its languages, that it needs
  making again (the user's word, 2026-11-28).
- The controllers (`controller:`, in `platform/sdl.c`): each as it's plugged in or pulled out, by its name, SDL's kind for it (xbox360,
  ps5, switchpro...), its USB ids, wired or wireless, and the player it is; `none plugged in` at the start if there are none. And
  `input:` whenever player 1 changes what they play with: the keyboard, the mouse, the touch buttons or a controller (which).
- Online, each machine tells the others what it is (`host_about`, in the join and the welcome, 250 characters at most, and only what
  prints is kept of what arrives): its system, what player 1 plays with, and every controller by player. The host's log says it of
  each joiner (`online: machine 2 is ...`), and a joiner's of the host (`online: the host, machine 1, is ...`).
- A line as each level starts: its name and mode, the time, how many players and in teams, who the computer has, the heroes,
  Adventure, online.
- A crash (`crash:` lines): what it was (an access violation, a stack overflow, a signal) and whether it was reading, writing or
  running an address; what's at the address that crashed and at the one it touched, as a module, a section (code, read-only data,
  data) and the nearest symbol, so that a write into `const` data names the data; the thread; the memory in use; the stack, once as raw
  addresses on the `stack:` line (`playtest.mjs` symbolizes those with llvm-symbolizer) and once a frame a line, each by its module, so a
  crash in a GPU driver or a system DLL shows as one (those by their nearest export); the registers; and last the game's state
  (`game_log_state` in `game/main/main.c`: its mode, flags, players and heroes), as reading that is what's likeliest to crash again. A
  player then gets a message saying where the log is.
- A run that gets no new picture for 20 seconds (`stuck:`) writes where the game's thread is, once each time it sticks, and carries
  on; a test run stops there, as before (`crash: stuck`).

The release keeps its symbol table for the names (`--strip-debug`, not `-s`: about 1.3 MB more on Windows), and a crash reads it from
the program's own file (the COFF table on Windows, ELF's `.symtab` on Linux), so it costs nothing until then. `--check-crash` crashes on
purpose as the game starts, writing to `const` data, to see the report on any system: tried on Windows, as a release and as a player's
run (the message and its log file), and in `tools/dl` (2026-11-19). The original's debug lines that filled the log (`empty prims`, `load
file start`, `done loading`, `mode2`) are gone from the port's copy.

A release from before 1.4.0 has only the crash's first line and raw addresses. Those are the release's own build: `cmake --preset
windows-release` at its tag, linked again with `-Wl,-Map=FILE` (the same bytes, but for the timestamp), maps them to functions.

## The European disc

The port plays the USA game's C, and reads its data from the European disc too (SCES-02834, GitHub issue 3; 2026-11-26), in English.
The USA game reads `CRASHBSH.DAT` through the USA disc's table of its files (`DatIndex`), so the European archive is made into one in
the USA's order, once, where a USA disc's copy would go: from a disc image (`discimage.c`, the first run's chooser, an image beside the
program, `--image`/`--game` and RecompLauncher's `--prepare`), or from a European `CRASHBSH.DAT` put where the game looks for its data
(`main.c`, made into the data folder, which is used from then on). `platform/paldata.c` makes it; its table, `platform/paltable.c`,
is made by `node port/pal_table.mjs` from both discs here (`disc/` and `protos/PAL_retail/`) and holds only where each file is: none
of either game's data is in the port.

What's in the European archive: the same files, in its own order (1,349 of them to the USA's 992), 844 of the 977 the port reads
byte for byte; most of the rest its own versions, as long or a little longer (a texture redrawn, a model whose numbers point at its
texture's own order, the warp rooms' signs); and five languages where the USA has one, in the order Spanish, Italian, German, French,
English: the mode text (`08D`..`098`) and the cutscene speech. `pal_table.mjs` lines the two up by the files that are the same (the
longest run in the same order on both), takes the files between two of those one for one where both have as many, the last of the
five texts, and the one overlay group whose order differs by hand. The USA's cutscene speech `0E2`..`0F4` has none there and nothing
reads it; the code files (the overlays and the engine) are the port's own C and are left out.

Two files the code picks pictures from by number, so their pictures are put in the USA's order as they're copied: the font
(`SysFontLookUp` gives a picture's number; the European one has the accented letters too, so the USA's letters were 3 to 11 places
later, and the game's words came out wrong: TESTING read QBPQFKD), and the interface, whose pause and rules words follow four places
earlier, as the European one hasn't the USA's P1 to P4 tags (those are clear pictures of their size). Both are matched by each
picture's colours, every USA one found.

A third, the main menu's pictures (082), with the hero select's faces and P1 to P4 tags, is put right as it's read instead
(`archive.c`, `put_right`; `pal_put_right`), so data made before this was found is right too: it's as long either way. Its tags are
pictures with frames (flags 3: the tag and the next, P1 and 1P, shown in turn), and the European ones have seven, the USA's two and then
one for each language (P1, J1, S1, G1, J1). The loader took seven, the faces after them with them, and the hero select's boxes were black
(2026-11-26). The pictures stay in the European order, as the main menu's models (083, laid out otherwise than the USA's) name them
by it: put in the USA's order, the hero select's heroes had other pictures on them. Only the tags' frames are the USA's, and their first
frame is this machine's language's: what's drawn only, so the game is the same in any. The game's code names these pictures by the USA's
numbers, so a sprite from this bank (`prims.c`) and the portrait checks (`draw.c`) go through `pal_mainmenu_picture` and
`pal_mainmenu_usa`. `pal_table.mjs` finds any texture set whose pictures are in another order (only this one) and stops if there's a
second.

The made file ends with its table: the 992 files' sectors and sizes, then the count, 1, and `CBUSAIDX`. `archive_open` reads it in
place of the game's table (`read_own_table`, before anything else reads the archive: `main.c` opens it first, before the mods and the
start's saved sections), and each file group's size changes as its span does. The whole European file is checked by its CRC first, so
another pressing or a damaged copy is said and not made into something wrong.

Checked (2026-11-26): every mode plays, its pictures at two moments the USA's but for slight differences in 4 of the 39 (a light's
shade, an animation's phase); the bosses beaten; online play, two European machines; the hero packs in every game; the loading,
menu and title screens the USA's but for the European disc's own logo. A European machine and a USA one can't play together online:
their data differs, and joining says so. The fix the European data showed up was the hero packs' banks, which a level's load didn't
clear (`dbase_init_all`).

### Languages

RecompLauncher's Game settings have a Language too,  in settings.ini, English by default. With the European disc's data the launcher's GAME page has a LANGUAGE row (English, French, German, Italian, Spanish; `settings.ini`
`language=`, `--language ID` for a test run), and so does the main menu's Options page, between VIDEO and EXIT, as the European game's
has it: the language by its own name, left and right to change it, and the page in the new language at once (`titles.c`,
`options_place`; the USA's data keeps the game's own four rows). It's each machine's own, never the game's (`GAME->language` stays 0), so
online players can each have theirs: online only a machine's own player changes its own (`own_press`), while the move's sound plays on
every machine (the same presses from English and from French give the same fingerprints, 2026-11-26). The game reads every file in English on every machine (`archive_read` never gives a language's copy), and only
what's drawn and heard comes from the language's (`archive_language_copy`): `--fingerprints 1` is the same in every language, every step,
through the menus, the hero select, the warp room, the rules and a game (Adventure's start, 3981 steps, 2026-11-26).

- **The mode text** (each mode's rules, objectives and pause menus, 08D to 098). The European files are another format than the USA's:
  loaded 0x50 later (0x800AECB0), their panel records 7 words where the USA's are 9 (type, flags and x in the first; `modetext.c` reads
  both, every field checked against the USA's English by `pal_table.mjs`), with some model banks numbered otherwise (`PalModeTextModels`)
  and the font's glyphs in the European order, and the roots of each mode's menus from the European engine's own table, one for each
  language (`PalModeTextRoots`). Read with the USA's layout, the European rules never showed, in any language (fixed 2026-11-26). The game
  reads the English. For drawing, `ModeTextLanguage` reads the language's copy beside it and pairs their strings set by set (a mode's
  menus are 9 sets of pages): each set's strings in order, each once, aligned by how they're drawn (the record's font and whether it's
  centred), as a language can have a wording more or lay a set out on more pages: the best run of pairs in order, a pair drawn the same
  way worth 3 and one in the same font but centred otherwise 2 (`pair_worth`). Until 2026-12-02 only the same way counted, and Keg
  Kaboom's COLLECT SHOCKWAVE TO IGNITE..., centred in English and not in the others, stayed English while its EXIT drew the line's
  translation, in all four (and Oxide Ride's rules in Spanish, its mines line in Italian). `DrawSysText` and `SysGetLen` draw and measure the
  pair (`ModeTextHeard`). The layout stays the English's, so a translation with more lines than its English is drawn smaller, to fit
  (at most to half): the European game gives it a page more, which would change the game.
- **Words in the code** (menus, the pause menu, the hero select's title...): the European code's five-language sets, found by
  `pal_table.mjs` and written into the made file, then `pal_text` gives `DrawSysText` and `SysGetLen` the language's in place of the
  English. A word only the disc's program has (43 of them: the pause and battle-win menus, their questions, YES and NO, the options' sound and controller pages) needs the program file, `SCES_028.34`: from a disc image it's there; with a `CRASHBSH.DAT` alone it's looked for beside it and a folder up, as on the disc, and taken if its size and CRC are the ones `pal_table.mjs` recorded (`PalExeSize`, `PalExeCrc`). Without it those words stay English, which the log says (a Spanish player's report, GitHub issue 21, 2026-12-02: made from the DAT alone, they saw them English and didn't know why); the READMEs say to copy it, and there's no pop-up (the user's word, 2026-12-02). Data made so is made again when the program file turns up beside the DAT (`pal_missing_words`: a word with its five strings all empty), and the log says how many stay English. Data made by another build is made again by itself (2026-12-02, the user's word: an update's changes to it shouldn't need the player). Made data keeps a hash of what `pal_convert` took from `paltable.c` (`pal_table_hash`: the files' places, the font's and interface's orders, the language files, the words), so any change to the tables makes it stale with no version to remember; only what's read as the game plays (the font's letters, the warp rooms' screens, the mode text's roots) is left out, as it needs nothing made again. A change to how `pal_convert` makes it raises `PAL_TABLE_VERSION`, which the hash has too. Where it was made from, the disc image or the DAT, is kept beside it in `CRASHBSH.DAT.source` (`pal_remember_source`); on the first start after an update it's made again from there (`main.c`), and if that's gone (moved, or an Android chooser's file that can't be opened again) from a disc image beside the program, as at the first start (`disc_find_beside`); with neither it plays on as it is, says so in the log, and tries again at the next start. Nothing's asked (the user's word, 2026-12-02). Older data still plays as it is till then (`read_own_table`). The sets
  come four ways: five strings in a row with a table of pointers to them; five arrays of strings; a table of five pointers to strings
  apart; and, for the title menus (the main menu, players, Adventure, battle), a table of five pointers to a copy of the menu's panel
  records for each language, whose strings in the same places are one word. That last is surest, and takes a word's place from a run of
  five strings (a menu's English list looks like one); it was missing until 2026-11-27, and the main menu stayed English. A USA word with PRESS before the European English is the same word (PRESS LEFT - RIGHT TO CHANGE ARENA, the European
  LEFT - RIGHT TO CHANGE ARENA: the level select's hints, 2026-11-28). The modes' and arenas' names stay English, as the European game
  has them: its program has them once.
- **Voices and speech** (the heroes' voices 0B6 to 0E1 and 110 to 116, the cutscenes' 0F5 to 10F): the game's banks are the English
  ones, so its voices, their timing and what it sees of them (the fingerprint's sound) are the same everywhere. When a bank loads,
  `sound.c` gives the mixer the language's copy of the same file (`audio_bank_heard`), the same programs and tones with that language's
  samples. A note on it plays its English voice unheard and a heard voice beside it, outside the game's 24, with the language's sample:
  it follows the English voice's volume, pitch and key-off, and plays on to its own end (`audio.c`, Heard).
- **Letters**: the European font's accented letters, ¡ and ¿ (`PalGlyphs`, from its `InitSysFont`, codes as Latin-1: ¡ 0xA1, ¿ 0xBF, both cases of each accented letter with the capital's picture), with its flags: 4 for an accent above, a
  taller picture, which `DrawSysText` draws 6 lines higher on the big page and 2 on the small, as the European one does (Ç's cedilla is
  below and has none on the big page). Until 2026-12-02 every code was 0x20 low: the program stores A's picture for both A and a, and
  `pal_table.mjs` took a's store for A's, so ¡ drew as Á and ¿ as nothing (issue 21). The lowest store is A's; 0xFC to 0xFF stay the
  button icons, which the European game stores over its ü.
- **The hero select's player tags**: P1 in English, J1 in French and Spanish, S1 in German, G1 in Italian (the main menu's pictures,
  above).
- **The pause frame's words** (PAUSED and RULES, pictures in the interface): the European disc has the interface once more for each
  other language, the same 42 pictures with those redrawn (PAUSE, PAUSA, REGLES, SPIELREGELN...; its files 649, 653, 657 and 661,
  Spanish to French, before the English's). The converter keeps them as the interface's (0x138's) language copies (`PAL_WORDS`), and
  every interface file the game reads is the language's, put in the USA's order as the English's is (`archive.c` put_right,
  `pal_put_right`): what's drawn only, so the fingerprints stay the same (2981 steps of Adventure with a pause, 2026-11-26). Data made
  before this hasn't those copies and keeps the English words. Each interface's textures say at 0x14 how big its models are, which the
  game loads them by (`dbase_textures_loaded`): the language's are given the English's size, so nothing loads otherwise.
- **LOADING and the countdown** (3 2 1 GO: LADE and LOS in German...): models, the LOADING screen's (DB_Loading) and the panel's
  (DB_Interface, the countdown's mesh 4 among them). The European disc has each language's beside its interface (Spanish 647 and 648
  before 649, its panel models 650 after; English 671 to 674, USA 0x136 to 0x139): the same meshes, as many, and the same pictures,
  but the words' shapes, so the files are other sizes. The game loads the English ones, as every machine must (the heap would differ),
  and `draw_object` gives the bank the language's model for as long as it draws (`prims.c`, `language_model`; `PAL_MODEL`, the
  converter keeping the four languages' of 0x137 and 0x139). The countdown's timing is the game's code's, not the model's. The copy's
  meshes have prim sets of their own, from the pool outside what the game goes by: let go when the copy changes, and forgotten when the
  pool's made again as a level loads. Fingerprints the same in English, French and German through Adventure's start, its loading and
  countdown included (3981 steps, 2026-11-27).

A change of language in the launcher shows in what's read after it: the next mode's text, interface and sound banks, and the main menu's
tags when the title screens next load.

Translations are longer than the English the menus were laid out for, so they're fitted, drawing only (2026-11-28, the user saw words
over the yellow frames):
- **Panels widen round them.** `DrawSysText` keeps each translation's box for the frame (`text_fit_note`, in `nascalls.c`); a
  screen-space panel, plain or framed (`draw_panel_rect`, `draw_panel_frame`), takes the last frame's boxes whose middle is in its height
  and that reach into it, and is drawn wide enough to hold them with a margin (`text_fit_panel`). English is never noted, so the
  English's layout is the game's own.
- **A line wider than the screen is drawn smaller** to fit 620 of its 640, as well as one with more lines than its English.
- **The LOADING word**: a language's that's wider than the English's (CARICAMENTO, CHARGEMENT) swung its ends out of the picture as it
  turned. Each of the copy's meshes wider than the English's is scaled to its width, vertices to the mesh's next block (its UVs, not
  its `end`: textures and colours lie between) and box with them (`model_fit_width`, `prims.c`).
- Checked by shots of every menu in French, German, Italian and Spanish: the main, players, Adventure, battle type, battle options,
  options and its sound, controller and video pages, the hero and level selects, the pause menu and the rules. On the sound page the
  Italian and Spanish labels come up to their values (the game's places for both), within the frame.

The same sweep found two pairings the generator had wrong: MEDIUM's "translations" were the animations' names DIE, ATTACK, HOLD... (a
run of pointers that happened to start with EASY MEDIUM HARD), and the sound page's `<090%>` (the volume the game writes in) took a
prompt. Arrays of each language's few words now have to be one of the USA code's own (`TextDifficulties`, `TextBattleKinds`), in order;
and a string with no letters is never translated.

What's still English, and why (a pass over the game on 2026-11-28, `CRASHBASH_LOG_UNTRANSLATED=1`: each string drawn in English while
another language is set, once, as `untranslated:` in the log; the Adventure bot, every mode with its pause, and the Battle and
Tournament menus, in French): the modes' and arenas' names, the credits, VS and YOU ALREADY HAVE A TROPHY..., which the European disc has
in English only; and the port's own (TESTING, the VIDEO row). (The warp rooms' words were thought not to be on the disc then: they are,
scrambled, below.) That pass found and fixed: the save and load prompts (the generator read `\374` in the C as text), the difficulties and
the start line (arrays of each language's few words: `TextDifficulties[lang][3]`, `TextBattleKinds[lang][2]`, the tournament's the second
of two with the same English, `pal_text_second`), and SysPrintAt3d's text, which hadn't gone through `pal_text`. It also found a
fingerprint fault: while a level loads the main heap is emptied and `NASActiveHead` points into whatever's loaded there next, another
language's file on another machine, so a French and an English Tournament were told apart for 65 steps though the games were the same.
The objects are now counted only from `ResetNasLists` until the main heap is next emptied (`NasHeapLive`).

Again on 2026-12-02 (issue 21, the user's ask: every menu), in all four, 161 runs each (`scratch/english_sweep.mjs`, not kept in git:
the Adventure bot, every challenge's start, every mode through the level selector with its rules, pause, the pause options' pages and
the exit question, a Battle and a Tournament played out by `--bot`, and the title menus' rows): beyond the above only the cheat menu
(LEVEL SELECTOR, CHEAT FLAGS, TWEAK AWARDS and their prompts; the European disc's pause sets all point at one English CHEAT MENU), the
port's VIDEO rows and launcher words, each language's own name on its row, and the Italian Bearminator's PRESS TO FIRE MISSILE, whose
record on the disc is empty. The mode text's pairing was fixed for it (above). The log's runs need a window: with `--no-window` nothing
is drawn, so nothing is logged.

A Spanish player's report (GitHub issue 18, 2026-11-29) found the warp rooms English, their Save Game sign too, and the warp room
selection screen empty. From it:
- **The hub's words are scrambled on the disc.** The first 0x2000 bytes of five European overlays (848 and 1085 to 1087, and the hub's,
  1082) are each XORed with 0x28 at an even offset and 0xE7 at an odd one (zeros read 28 E7), so no search of the disc found ENTER NAME,
  the challenge and warp room prompts, YOU MUST DEFEAT PAPU PAPU..., the bosses' trophy counts or DONE and CANCEL. `pal_table.mjs` reads
  those overlays unscrambled and marks their words (`PalString.scrambled`), and `paldata.c`'s `read_word` unscrambles them as it copies
  them: 147 words where there were 126. The hub's lock message (COMPLETE ALL CHALLENGES TO UNLOCK THIS LEVEL) is a word out on the
  disc itself: its English runs into the French with no zero between, and its table of five starts at the English, so the European
  game draws the German in French, the English again in German, "SP COMPLETE ALL CHALLENGES" in Italian and nothing in Spanish. The
  port gives it the French and German and the English for the other two, which the disc has no words for.
- **A word is the one drawn where it's drawn.** The same English can be two words (PRESS ü BUTTON TO START is a battle's in the title
  menus and a challenge's in the hub: PULSA ü PARA INICIAR COMBATE and PULSA ü PARA EMPEZAR), so a set is kept by its file and its
  English, each with its home, the USA archive entry of the overlay its file is (the program -1, the engine 991), and `pal_text` gives
  the loaded overlay's first (`best_word`, `overlay_loaded`). Every C file of `port/game` gives the game's words now, not the title
  menus', flow's and pause's only.
- **Matching the European English.** Its layout codes (`\r` and two digits: `\r11UNLOCK LOCKED LEVELS`) are left out of a string's
  letters, and a question mark is kept in them, as a question is another word than its menu row (QUIT GAME? is ¿SALIR DEL JUEGO?, QUIT
  GAME SALIR DEL JUEGO; the ¿ was missing). Where the European English words a USA string otherwise (complete each hub to unlock further
  levels for COMPLETE EACH WARP ROOM TO UNLOCK FURTHER LEVELS), the generator pairs it with the set whose English has most of its words
  (three in five of them all, and the same numbers): `PalAliases`, tried last.
- **The warp rooms' pictures and screens.** The European warp room textures (USA 180 to 188) have the Save Game sign's halves and the
  WARP ROOM 1 to 5 screens as pictures with seven frames, English, Japanese, then English, French, German, Italian and Spanish, where the
  USA's have two; and their models have each screen's mesh seven times, 48 meshes to the USA's 23. The game uploads a framed picture's
  frame by its language, English on every machine, and the port takes the machine's language's for one of seven frames (`nascalls.c`,
  `texture_upload_anim`): only what's drawn, so the sign says Guardar Juego in Spanish. The hub chose a room's screen by the USA's mesh
  numbers, which are other meshes in the European model (a blank map entity among them), and the screen was empty: the European engine's
  own warp room table gives the numbers (`PalWarpFrames`, found by `pal_table.mjs`; `pal_warp_frame` in `hubcore.c`). The level signs
  (CRASHBALL, POLAR PANIC) are English in the European game too.
- Made data says its words' version at its end (`PAL_TABLE_VERSION`, 6 since the tables' hash, above); a CRASHBSH.DAT made with older words
  keeps working, with what it has (`read_own_table`), until it's made again. Some of the report's PS1 lines aren't on this disc (SCES-02834) in any form, so it was likely another release's.
- Checked (2026-11-30): the Adventure bot in Spanish, French, German and Italian to 20% (warp rooms 1 and 2, Papu Papu beaten),
  `untranslated:` only TESTING in each; the warp room's prompt and sign in Spanish by shots; the warp pad's screen as the USA data's,
  where it was empty before; fingerprints the same in English and Spanish for 9981 steps; `identical` and `menu` pass. Then by shots
  against the report's PS1 ones: the warp screen's SALA GUERRA 2 and the name entry screen. That found the name entry's J, N, S and Z
  drawn as rubbish: a byte or two in the program and overlays that read as one letter (;z, N´) had been kept as words and matched the
  keys, so a word has two letters or digits at least now (P1 the shortest), 139 words.

## Saves from a PS1 memory card

The DATA page (the user's pick of three drawn layouts, 2026-11-28): a row for each folder, its place by left and right and Cross for a
folder of one's own (the CHOOSE ... FOLDER rows it had were folded in), then a PS1 MEMORY CARD line and the card's two rows.

The launcher's DATA page has, under its PS1 MEMORY CARD line, IMPORT FROM A CARD (a player's ask, 2026-11-28: a save with every game won, from an emulator): the
system's file chooser, then the card's Crash Bash saves into the port's slots, and what happened in the page's help (`platform/cardimport.c`;
`--import-card FILE` does it and stops, `--pick-card FILE` is a test run's pick as if chosen). It reads a 128 KB card image (RetroArch's
`.srm`, `.mcd`, `.mcr`: "MC", 15 directory frames, 15 blocks) or the save alone (one 8 KB block, "SC"), the USA disc's (BASCUS-94570)
or the European disc's (BESCES-02834), whichever data the port plays.

The port's slot files hold what the game keeps on the card (`CardSlot`, 0x194 bytes: 8 of summary, then the game's 0x18C of state), so a
USA slot comes across as it is. The European game's slots are 0x19C: its options are 0x18 bytes to the USA's 0x10, two more words after
the vibration's (its options block at 0x8005C3D8, before its game state at 0x8005C3F0: the code reads words at both), so everything
after the saved options sits 8 later (the awards at 0xEC, not 0xE4, in both engines' LevelRequirementMet; the slot size 0x19C and their
end 0x870 in its card code, where the USA's has 0x194 and 0x850). Those two words are dropped, the language is set to 0 and the frame
rate to 60 (the European's 50).

Every slot that's used must pass `card_check`, as a save from another machine does, before any is written; then each one written over
is copied first to `before-import/` beside the saves. Checked (2026-11-28) with a USA card's save, which the game then loaded with its
awards, and with the European game itself (the European disc in RetroArch): it loaded that save converted to its layout (the
flags word at 0x870 has to be 2 there, the USA's 1, or it says there's no Crash Bash data: its card code at 0x8002CD3C), played
it and saved it back with only the play time, name and level fields changed, and the port imported that card to the same slot to the
byte. Not on Android, which has no DATA page.

And EXPORT TO A CARD, the other way (the user's ask, 2026-11-28): a message box asks which game the card is for, USA or EUROPE (the
user's ask, the same day), then the system's save chooser, then the slots, read fresh from their files, as that game's save onto that card if it's one (its other games' saves stay: the game's own entry is written over, or the first
free one taken) or onto a new formatted card (`card_export`; `--pick-export FILE` or `--pick-export-europe FILE` a test run's pick,
which skips the message box). The save block is built as
`src/main/card.c` builds it (`card_export_block`, `game/main/card.c`): the PsyQ header, the title with each slot's completion in
Shift-JIS, the icon's frames and colours from the font (`save_icon_frames`), the slots, the flags and the sum. A save the PS1 game made,
imported and exported again, is the same block to the byte. For the European game each slot gets its two extra option words as 0 and
the frame rate 50, the flags word at 0x870 is 2 and the sum at 0x87C, and the header says one icon frame (0x11) as that game's does: a
save the European game wrote (in RetroArch), imported and exported again for it, is the same block to the byte too. And the European game
loads such a card, the port's own formatting and all, into the warp room.

**Battle's levels from your saves.** On the PS1 a level Adventure unlocks is Battle's only once Circle is pressed on the level select
("PRESS O BUTTON TO UNLOCK LEVELS", `UnlockCardLevels`), and again after each visit to Adventure, which clears them. The port opens the
level select with those of the save that has the most of them already unlocked (`UnlockBestSaveLevels`, `titles.c`; the user's ask,
2026-12-02, from GitHub issue 20). Circle still adds any the other saves have. Online every machine has the host's saves, so each
unlocks the same (`online` passes). The same report found `UnlockCardLevels` stepping through the levels by the PS1's 16-byte records,
where the port's are 24, so Circle unlocked every other level (Tank Wars' first and third); it reads them by their fields now.

**Battle's crystal levels.** Square on Battle's level select changes NORMAL to CRYSTAL (the user's ask, 2026-12-31): the level's crystal
map with its crystal challenge's rules, for up to four players and in teams, the same rules for everyone in it, the computer's players too
(the user's word). All 28 levels have it; the bosses have no crystal map, and a Tournament has only the normal ones. What had to change
for it, where the Adventure's rule was for player 1, a teammate or people only:

| Level | Its crystal rule in a Battle |
|---|---|
| Jungle Bash | the idol throws boulders at anyone still in, by chance |
| Space Bash | nobody picks crates up, and there's more TNT and Nitro |
| Snow Bash | slippery shoes for everyone |
| Drain Bash | a power-up crate anyone kicks blows up: pick it up and throw it |
| Pogo Painter | a poisonous mushroom puts whoever touches it out |
| Pogo-a-Gogo | your best single go is your score (as in the Adventure) |
| El Pogo Loco | Ripper Roo hunts everyone, and a Nitro square's blast puts out whoever's by it. The fuses are the challenge's (`nitro_fuse`), not the shorter ones of the Battle's difficulty |
| Pogo Padlock | the only squares you can colour are the others': landing on one takes it, and a rocket takes all of whoever it hits (in the Adventure a person has only the rocket, as on the PS1). There'd be none to take at the start, so each player starts with their corner's 16; only squares from outside your corner score, and once banked they go back to their corners. A padlock keeps yours from being taken |
| Crashball | nobody has the kick |
| Beach Ball | the shields come and go for everyone |
| N.Ballism | N.Gin attacks one player's goal each visit, by chance (one word of its rules is changed for it: "ONE GOAL", `ModeTextTranslate`) |
| Sky Balls | everyone has the special kick (Circle), one at a time, and its red ball puts out whoever it touches |
| Tilt Panic | the storm tilts it, and so does where everyone is between them; everyone slides as people do |
| Polar Panic | the energy bolts knock anyone |
| Melt Panic | nobody can save themselves from falling |
| Manic Panic | everyone starts on foot |
| Swamp Fox | a torpedo each. The players' own mines take their usual damage: in the Adventure one is enough for a person, which the rules don't say |
| Desert Fox | the submarine in its pool fires at anyone |
| Jungle Fox | the totem pole attacks anyone |
| Metal Fox | mines fall on anyone who hangs about, and one is enough |
| Dot Dash | a missile puts out the racer it hits, and the rest race on |
| Dante's Dash | the pterodactyl goes for anyone |
| Toxic Dash | sludge for everyone; the same laps when the time's up goes by who's further round |
| Splash Dash | the arms go round eight times as fast (as in the Adventure) |
| Ring Ding | bursting a balloon that isn't your colour puts you out |
| Dragon Drop | only the flashing zone scores, for everyone |
| Mallet Mash | everyone's hammer makes shock waves |
| Keg Kaboom | the roaming bomb goes for anyone and puts out who it hits; other hits don't |

Where a player can be put out of a game that's scored by points, it's won by the last player or team with anyone still in, or by the points
of those who are when the time's up (`crystal_choose_winner`, `heroes.c`; Crash Dash's own is `race_update_out`). A player who's out is soon gone from
the level. With no person left in, the computer's play on, and PRESS X TO FORCE VICTORY comes up as in the other games
(`crystal_people_out`): ending the round there and then looked like a fault.

It's Battle's level flag, 1, with a crystal challenge's, 0x80 (`crystal_battle`, `nas.h`), in the game's state, so online it's the same for
all; it lasts between games and through CHANGE ARENA, until the main menu. What asks which kind of
challenge a level is, how it's won or what comes after it asks `challenge_flags`, which says a crystal Battle is a Battle: a challenge
is won by a person or lost, and a round nobody won takes everyone's rounds away. A rule for player 1 and a teammate asks
`crystal_rules_for`, and one for people and not the computer `crystal_rules_for_person`. The rules pages are the challenge's own. The
computer's players know the rules that change how a crate's used (`bash_ai_take`, `bash_ai_open`), keep off a Nitro square's reach and off
mushrooms, and otherwise play as they always do: they don't aim for Dragon Drop's flashing zone, or dodge a red ball. `playtest.mjs crystal`
checks it, each rule too: the game logs it as it happens to a player (`crystal_note`), and `--mode N --level-flags 81` starts one, and `10081` one in teams. With `--pretend-pads 4`, `60081` is
one for four people (0x20000 for each more than one). `online` has two crystal Battles, and `savestates` five.

## RecompLauncher

[RecompLauncher](https://recomplauncher.com) installs PC recomps from their GitHub releases and keeps them up to date; the port is listed
there as `crash-bash-decomp`, and players already run it from there (a crash report on 2026-11-19 came through it). Its file,
`port/release/recomplauncher.json`, goes at the top of the Windows zip and the Linux tarball (`package.mjs`), next to the program. It
follows RecompLauncher's agent guide (`https://recomplauncher.com/sdk-files/recomplauncher-agent.md`), all three of its levels:

- **Setup.** The player picks their disc image; the launcher checks it's the USA or the European disc, by its serial (SCUS-94570 or SCES-02834: `iso9660`
  names only one program, so it's by serial since the European disc, 2026-11-26), and reads all of it, with a "verified" badge for Redump's dump (disc 512: 178,220,448 bytes, CRC-32 `69a6cd83`, the Original, Greatest
  Hits and Collector's editions alike). Then it runs `crashbash --prepare --portable --game IMAGE`, which copies `CRASHBSH.DAT` out of it to
  where the game's own first run puts it (`own_data_path`), printing `progress 0.42 ...` lines, with no window, and exits 0 (2: no
  `--game`, 4: not a disc image it reads). `--game` is `--image` by another name. Play starts the program with `--portable`.
- **One place for everything.** `--portable` is `portable.txt` from the launcher (Running it), and leaves one there: a launcher's
  install keeps its saves, settings, data and logs in its own folder on every system, and a start from outside the launcher finds them
  there too. So `prepare.done` can name the data, `{install}/data/CRASHBSH.DAT`: a player who already set the game up in that folder
  (the game's own first run, or a build added in Developer tools) isn't asked for the disc again. A launcher player from before has
  their saves, settings and data copied in from the user's folder at the first start, never over anything, and the user's folder is
  left as it was. A player who had the game set up only outside the launcher (in the user's folder) is still asked for the disc once,
  as `done` can only name files in one place on every system. A DATA page choice (`folders.ini` beside the program) still wins.
- **Settings.** The launcher edits `settings.ini` line by line before each start: window, frame rate, V-Sync, widescreen,
  anti-aliasing, textures, upscaling, icons, the logos, the loading screens, button prompts, the stick's deadzone, the cheat menu and save states,
  with the game's own defaults (`settings_defaults`). "Start in" passes `--no-launcher` to skip the port's own menu. Keys and
  Controller buttons are its key bindings, a key or button for each of the PlayStation's 14 (`key_*`, `pad_*`): RecompLauncher's
  names for them aren't documented, so the game takes the usual ones as well as SDL's (Running it, `settings.ini` is commented). The
  file is beside the program (`settings/`) once the setup's left `portable.txt` there, on every system. Before that, or for a folder
  set otherwise on the DATA page, it's looked for in `{local}/CrashBash/CrashBash` if that's there (Linux's `~/.local/share`), then
  `{config}/CrashBash/CrashBash` (Windows' `%APPDATA%`).
- **Folders.** The saves (for its backups and cloud saves), the logs (it sends the newest `.log` in `logs/` with a crash report, which
  is why they're `.log`), buttons to open both, and exit code 1 (a start-up failure, which showed its own message) explained.
- **Big Picture.** A start with `RECOMPLAUNCHER_MODE=bigpicture` (the launcher's full-screen view for a controller) is full screen.
  `RECOMPLAUNCHER_PAD` isn't read: the AUTO prompts already follow the controller SDL sees.

Without the new arguments and the launcher's variable, nothing's different. Checked (2026-11-19): the file against the guide's schema;
`--prepare` on Windows (the release's program too, whose lines reach a pipe though it has no console) and Linux, giving the same data;
a `settings.ini` written as the launcher writes it, read back; the start with and without `RECOMPLAUNCHER_MODE`; and `same`. Not yet
tried in RecompLauncher itself: its Developer tools (Settings, Developers) have "Add a build" for a folder with the program and the
file, to see what it makes of it.

## Achievements

[Recomp Achievements](https://github.com/elripalda/RecompAchievements), RecompLauncher's: achievements for a game started from it,
Beaten and Mastered on the player's profile, and leaderboards by points (the user's word, 2026-11-19). Its small C library is fetched
at one commit and checked by its hash (`CMakeLists.txt`), with the rcheevos and cJSON it carries; its licence is free for any game, with
its notice in the release's `LICENSE.txt` (`package.mjs`). It isn't built for Android, which has no RecompLauncher.

It's the events kind, the one for decomps: the port's code fires a named event and a list RecompLauncher hosts maps each to an
achievement. The game never talks to accounts or servers, only to the launcher over the local pipe it names in `RL_SESSION` (a socket
on Linux); started any other way, every call does nothing (`platform/achievements.c`).

- **The events** come from `game/main/achievements.c`, which runs after each step of the game (`shell_update`) and only reads it, so
  the game plays the same, online on every machine alike: from the Adventure's awards (`AdventureState.won`): the first, 10, 20 and
  all 28 trophies, gems, crystals, gold relics and platinum relics, counted over the 28 levels with doors (the user's word, 2026-11-19:
  some along the way to 28 of a thing); each level's trophy; each warp room cleared, every trophy in it and its boss (gameflow.c's
  `WarpRoom1Items`..`WarpRoom5Items`; the secret room has no boss); each of the four bosses (Papu Pummel, Bearminator, Big Bad Fox,
  and Oxide Ride, the win); and 100% and 200% (worked out as `count_completion` does, without setting its `CompletionBcd`). Each is
  fired once a run when reached, and again after a save's loaded; the launcher unlocks each once.
- **Fair play.** A loaded save (`gameflow.c`'s two `*GAME = ...state`) is told to the launcher, so a burst of unlocks after it counts
  as Casual by its rules. The cheat menu (which can set awards), any cheat flag, or a replayed online game (`--replay`) makes the
  session Casual, and the list voids `cheat_menu`. Save states (Save states) are stricter, at the user's word ("people using save
  states cannot get achievements", 2026-11-29): once SAVE STATES has been on at any time in a run, even unused, no event is sent for
  the rest of that run, only Casual once (`save states`) and the presence line; the list voids `save_states` too. Earning them again
  takes the option off and the game started again.
- **Now playing**: the level or warp room and the Adventure's percentage, a Battle's level, or online.
- **The list** is `port/release/achievements.json` (SPEC.md's format, 59 achievements, 5 to 50 points, 855 in all, each award climbing 5, 10, 25, 50 for 1, 10, 20 and all 28; Beaten is the
  three bosses, the first trophy and Oxide). Its titles and descriptions are the port's own: Recomp Achievements takes no set copied from
  another service, so RetroAchievements' Crash Bash set wasn't used (the user asked, 2026-11-19). RecompLauncher hosts it: it goes in through its developer hub (recompstore.com/hub, PC recomps,
  Achievements) once the recomp's claimed, and isn't in the download. Its `versions` is `>=1.4.0`, the first release with this.

`playtest.mjs achievements` plays the launcher's side: from an Adventure with everything won but one award, every event in the list but
the ones it holds back (Pogo Painter's trophy: its own, all the trophies' and Warp Room 1's; Jungle Bash's platinum: all the platinums'),
and none of those; the presence line; Casual
with the cheat menu on; no events at all with save states on, and the game's fingerprint step for step the same with the launcher there as without. Passed on Windows and in
`tools/dl` (2026-11-19). Not yet tried in RecompLauncher itself, nor the save-load path, nor a real Adventure's first unlock.

## Save states

A cheat of the port's own, off by default: SAVE STATES on the launcher's GAME page (`save_states` in `settings.ini`, RecompLauncher's
Game group, `--save-states` for a run). With it on, in a level, **F1** saves the game as it is and **F2** puts it back; a few words at
the foot of the screen say what happened (STATE SAVED, STATE LOADED, NO STATE SAVED IN THIS LEVEL, SAVE STATES ARE FOR LEVELS). One
state, kept in memory: a second F1 replaces it, and F2 can load it as often as wanted. The keys are fixed, F1 and F2, on a keyboard
(Android has them only with one plugged in), and with the option off they're ordinary keys. Kept simple at first (the user's "etc."
left room for more slots or keys; none were asked for).

- **What a state is** (`platform/savestate.c`). The game's whole state is its data, in the sections the program saves at startup
  (`platform/overlays.c`), and its heap arena, as an online game's start already counts on (`platform_restart`); so a state is a copy
  of every section and the arena (`overlays_state_save`, about 70 MB), and of the sound (`audio_state_save`: the banks with copies of
  their samples, every voice by its bank and place, the songs, and the part of a sample the game's clock had over). It's made and put
  back at the end of a step of the game (`shell_update`), where the game has nothing of its own on the stack, as `RunModules` only
  calls its update and render. A load also has the renderer look at the game's textures again and stops a rumble.
- **For the level it was made in.** The port keeps copies of a level's files and things made of them outside the game's data (the
  wide view's sand, the language's mode text and models, the custom heroes' models, the back picture), which the game's data points
  to. They're made as a level loads, so a state's dropped whenever a level loads (`InitLevelLoad`), the game starts again, or the port
  frees one of them (`savestate_drop`). A warp room is a level too. Not in the menus, nor while a level loads.
- **Never online, nor in a replay**: a machine's own setting mustn't reach the game's state there, so the keys do nothing but say so
  in the log (`save state: none online`), and nothing's drawn that the other machines haven't.
- **No achievements** for a run that's had it on (Achievements, Fair play).

`playtest.mjs savestates` saves part way into six kinds of level, two bosses and an Adventure challenge in a wide view, each played by
the computer, loads twice, and checks that after each load the game plays on step for step as it did after the save, by the whole
fingerprint (whose step count is in the state too); that F2 before a save, and either key in the menus, only say so; and that the
menus' game is the same as without. `identical` has the option on and unused give the same game, `online` has both machines press F1
and F2 in the round with nothing done, and `achievements` has no events with it on. All passed on Windows (2026-11-29); a state made
in a warp room was refused once the challenge had loaded (by hand). Not yet tried on Linux or Android.

## Starting a level again

An Adventure level's pause menu has REPLAY THIS ARENA, between OPTIONS and EXIT ARENA (a player's request, 2026-12-31: while grinding for
crystals and relics you often know a try's lost before it ends). It's in every trophy, gem, crystal and relic level and the boss fights,
starts at once with no question, and takes about two seconds, as nothing's loaded again.

- **The game's own retry** (`pause_replay`, `pause.c`). After a lost challenge the game offers REPLAY THIS ARENA itself, which clears the
  rounds won and sets `exitFlags` 0x8200: `QuitGame`, then `RetryProcess` in place of a load, as between any two rounds. The row does the
  same from a pause. Oxide's second phase starts again at that phase, by the same rule (`N2OBallPhase` is kept through a retry).
- **The game's own words**: the row is that menu's text (`PauseTexts` 0xB), so the European disc has it in its five languages.
- **What it counts** (`pause_count_leaving`) is what EXIT ARENA counts: in a trophy level where anyone has two rounds, and the trophy's not
  won, one lost try (`modeSkill`, which sets the computer players, as losing it does); nothing in a challenge or a boss fight. The rounds
  won so far go, and nothing's won or saved by it.
- **Not there** in the warp rooms, once a round's decided, in the tie-breaker (mode 0x20: losing it is one of the game's endings, with no
  second go), nor in Battle and Tournament, whose menu has CHANGE ARENA in that place.
- **Online** it's there, for whoever paused: it's only presses and the game's state, so every machine does it alike. Two copies' Adventure
  with a level started again had the same fingerprints all 2981 steps (2026-12-31, by hand).

`playtest.mjs replay` checks it, with `--all` for every level (each one's trophy and a challenge). Not tried by touch, on Linux or on Android.

## Online play

Roadmap 7.9, begun 2026-11-10. The user's choices: one player hosts and the others join with a join code, with no servers of our own,
as plug and play as it can be. The first version is the simple kind: every machine runs the whole game, only presses travel, and each
press is used a few of the game's steps late (it steps 30 times a second, whatever the FPS), so that it reaches everyone in time.
Rollback can come later.

That only works if the game repeats itself exactly from the same presses, on every machine, whatever that machine's own settings.
Step 1 was making sure of it, and it does (`playtest.mjs identical`).

**The fingerprint** (`game/main/fingerprint.c`). After every step (`shell_update`), the game's own values are folded into a number:
the random numbers' state, the game's record (`GameState`) and frame counts, each hero's numbers, every object in play (which, what
kind, its state, where), the heap's free room, the pads as the game read them, and which voices are playing. Not raw memory, whose
addresses differ between machines: nothing in it is a pointer, and what's in the heap goes in by its place in the heap. A test run
prints it with `--fingerprints N`, a line of parts, so the first part to differ says where to look; `all` is every step's so far,
which is what machines will compare online.

**What stays each player's own**, as it doesn't change the game: FPS, widescreen, bigger textures, smoothing, anti-aliasing, sharp
icons, the window's and the picture's size, and whether it runs in real time or behind. `identical` plays the same presses from two
pretend controllers through the menus into a Battle under each, and its `--all` plays every game mode under all of them at once, in
real time with the sound played: every step's fingerprint matches. Windows's and Linux's match each other too (`--against`).

**What has to be the same for everyone**, as it does change the game (the test says what each does): the cheat menu
(`GameState.cheats`), SKIP LOADING and SKIP INTRO (the steps a load or the logos take), the custom heroes (a third row of cards, and what's loaded: on when a hero mod is, online only those every
machine has) and mods that change the game's files. Online these are the host's. Mods and hero packs are files, so they're
compared at joining, not sent: a hero pack by a hash of all its files (HERO_PACKS.md, Online).

Two things had to change for it:

- **Sound by the game's clock** (`settings.h`, `game_clock_sound`; `audio.c`, `snd_vblank`). The game reads back which voices are
  still playing (`audio_voice_states`, read by `sfx_update_voice`), and a new sound takes the first free voice. Offline the sound
  device's thread mixes, at the sound card's pace, so a voice ends a step sooner on one machine than another: the test's run mixed
  that way parts from the others within a thousand steps. Online the game mixes a vblank's worth at each vblank, as a test's
  recording (`--wav`) always has, and the device plays from a queue of it (`sdl.c`, `host_audio_queue`): about 50 ms deep, held
  there by playing a touch faster or slower (up to 1%), as the game's clock and the sound card's never quite agree. Offline play
  is as it was. A silent test run mixes nothing at all, so its voices never end: fingerprints are only comparable between runs that
  mix (`--game-clock-sound` or `--wav`).
- **The draw heap** (`common.h`, `DRAW_HEAP_BYTES`; `prims.c`, `face_prim_alloc`). The PS1 game allocates each mesh's faces from its
  one heap as the mesh is first drawn, and frees them when it hasn't been for a while. A wide view draws more, so the heap was a
  different shape with widescreen on, which the fingerprint caught. Those faces have a heap of their own now, the last 16 MB of the
  arena, and the game's heap is the same whatever is drawn. Frames and sound didn't change (`same`).

### ONLINE in the launcher (step 4)

The launcher's ONLINE tab (`platform/launcher.cpp`) has HOST GAME and JOIN GAME:

- **HOST GAME** opens a game on port 47000 (`NET_PORT`) and lists who's here: this PC's players, and each machine that's joined, by
  its address and ping. Under it is the address for the others to join at, this machine's on its network. START (or Cross) begins
  the game once someone's joined; Triangle stops hosting. The first time, Windows asks whether to let the game through its
  firewall, and it has to be allowed.
- **JOIN GAME** lists the games being hosted on this network, which show by themselves: every second it asks the whole network who's
  hosting (`T_FIND`, a broadcast), and each host with its lobby open answers. Cross joins one. Under them is ADDRESS, for a host
  that isn't on this network or didn't show: digits and dots from the keyboard, or with a controller up and down for the last
  character, right for another and left to take one off. It starts with this machine's own address as far as its last dot, as the
  host's is most likely beside it. Joined, it shows who's here as the host's screen does, and waits for the host's START: the host
  says who with every ping (`send_ping`: how many machines, which this one is, and the players each brings). This PC is said as
  that, the host by its address, and the others only as other players, as their addresses are the host's to know.
- What goes wrong is said under the menu: nobody hosting at that address, another version of the game, different game data, a full
  game, the host gone.

**The start.** A game played on from the launcher differs the longer the launcher was open: it's one of the game's own menus, and
the random numbers step in it too (`shell_update`). So START starts the game again from its very beginning on every machine, in the
same window (`platform_online_start`, `platform_restart` in `main.c`):

- All of the game's own data is in a section (`ovl_game`: main's and the engine's; each minigame overlay already had its own),
  saved as the program starts and put back (`platform/overlays.c`, `overlays_restart`), and the heap arena, which is the platform's
  and outside that data (`arena.h`), is emptied. That's everything the game has: its C has no other state.
- What the platform keeps for the game is put back as it was at the start: the sound (`audio_restart`: nothing open or playing, the
  mix's counts at nought), the clock's vblank counts, the pads' motors, and the textures it has seen. The sound device changes to
  being fed by the game's clock, and back afterwards (`host_audio_by_clock`).
- Then the game's first function is called again (a `longjmp` back to `main`).

`playtest.mjs identical` checks it's the same game a fresh start gives, step for step, however long the launcher was open
(the launcher's PLAY always starts the game again so). The same sections and arena are what a snapshot of the whole game
would be made of, for rollback later.

**The end.** The main menu's EXIT, in an online game, takes each machine back to its own launcher, offline: the game starts again
from its beginning once more, with the player's own settings, saves and mods back (`platform_online_stop`). So does the host
leaving or stopping answering, a mismatch, or falling too far behind, and the launcher says which under its menu. A game from the
command line ends the program instead.

**The ping** that sets the delay is timed as the host presses START, for a quarter of a second in which the host and the joiners
do nothing else (`time_pings`): in the lobby each side only looks at what's come once a vblank, which would add up to two of them
to every ping and a step to the delay.

**A test's presses** are for one start of the game or another: those after `--then` on the command line are for the next start,
whose vblanks count from 0 again. `--turbo` after `--then` is flat out from that start on, so a test can go through the launcher
in real time, as finding and joining need, and then play fast. `--online-local` keeps the launcher's games to this PC (hosted at
127.0.0.1 and looked for there, so Windows doesn't ask about the firewall), and `--online-port N` puts them on another port.

### In the game: what's a machine's own, and who's there

`game/main/online.c`. Every machine runs the same game from the same presses, so whatever a press changes, changes on all of
them. That's wrong for a player's own options, and the game itself says nothing of anyone else being there.

**The sound options** (the pause menu's and the main menu's: stereo or mono, music and effects volume) are each machine's own
online: one player turning the music down mustn't turn it down for everyone (the user's word, 2026-11-10). They're kept in the
settings file (`online_music`, `online_sfx`, `online_stereo`), shown on that machine, and changed only by presses of its own
players (`own_sound_change`, by the pad that pressed: the pausing player's, or player 1's in the main menu). What the sound plays
by is `heard_music` and its like: the game's own options offline, the machine's own online. The game's own (`GameOptions`) are
left alone for as long as the game's online, as they're in its saves and its fingerprint. Machines can differ in what volume a
voice sounds at because the game never reads that back, only which voices have ended. The moves on those pages make their sounds
on every machine alike, whoever's they are, so the same voices are in use everywhere; that takes the blip a volume makes at its
limit too, where offline there's none. The credits' fade of the effects, which is done on the game's own option, isn't heard
online. The video options in the same menus were a machine's own settings already; online only the machine whose player pressed
changes its own (`own_press`). `playtest.mjs online` has a joiner's player change all three in the pause menu: that machine's
change, the host's don't, and the games stay the same.

**Who's there.** Each player who's connected carries a small, faint tag over their icon on the game's own panel (`DrawLevelHud`
calls `online_tag_draw` where it draws each player's icon, so it's right in every game): a dot and which player they are, or
YOU. The dot is green while that player's connection keeps up; orange for three seconds after the game has had to wait a tenth
of a second for it; red when it's stopped answering (blinking, as the others play on without it) or gone. The host knows each
machine's state and sends it with every step's record (a byte of who's not answering and who's left, and one of who's slow); a
joiner knows for itself when the host's packets stop coming (the host still sends while it waits for someone else). Where the
game has no panel, in its menus and the warp rooms, the same tags are in a row at the foot of the screen. Words come only for
six seconds at a time: as the game starts (ONLINE, how many players, and which this machine's is), and when a player stops
answering, is back, or leaves. It's drawn with the game's own text and reads only the network's state, so it changes nothing the
game goes by. How it looks is the user's choice of three designs drawn for them (2026-11-10), after a line of text that stayed
was "abit in your face" and dots alone didn't say how many were connected; they asked for it fainter than drawn, and for the
dot's three colours.

### Hardening

Done 2026-11-10, at the user's word, after they'd put it off till the rest was written. While a machine hosts or joins it has a UDP
port open, and anything can come to it from anyone who can reach it. A lobby has no password, a join code is the host's address in
another form, and nothing is encrypted. The aim is that whatever arrives can't make a machine read or write outside what's meant, or
stop its window answering. A machine in the game can still spoil the game: it chooses its own presses, so it can pause everyone by
"pulling out" its pad, or end the game by disagreeing. That's no worse than a player who won't play.

**The packets** (`platform/net.c`). Every handler reads through `Reader`, which reads nothing past a packet's end, and every count
and index in a packet is checked before it's used. A packet from an address that isn't one of the game's machines can only ask who's
hosting or ask to join. Going through every handler turned up five things, now put right:
- A forged ping reply could make the delay less than one step. A ping back that says it took less than nothing or over 10 seconds
  is dropped now (`RTT_MOST_MS`), and the delay is at least 1.
- Stray bits in a joiner's "ready" byte could stop the game from ever starting. Only the start's bits count now.
- A host that kept timing pings could keep a joiner doing nothing but answer them, its window frozen. Timed pings only count in the
  lobby now, and for 0.4 seconds at most at a time (`ANSWER_MOST_MS`).
- `net_pad` worked out a pad's place before checking its number. That's undefined in C, though the game only asks for 0 to 3.
- `wait_packet` put "no socket" in a set of sockets, which is undefined on Linux. It doesn't wait at all with no socket now.

**The fuzzer** (`tests/netfuzz.c`) throws packets at a machine in each of its seven states:
- looking for games;
- hosting, with the lobby open, while starting, and in the game;
- joining, while asking, in the lobby, and in the game.

Each packet comes from the host, from a joiner, or from a stranger. It's framed (the fuzzer writes the magic number, and the session
or nonce after the type, so that most of what's tried gets past them) or raw, and the machine plays frames and steps between packets.
It starts from seeds made of the packets a real game sends in each state. It's libFuzzer with ASan and UBSan, coverage-guided, and
reaches about 70% of the packet handlers.

It builds on Windows (`cmake --build --preset windows-clang --target netfuzz`), as the toolchain's clang has libFuzzer. Its driver
won't take `-fsanitize=fuzzer` for Windows, so `CMakeLists.txt` asks for the coverage and links libFuzzer by hand. The Linux
container's clang 14 has no sanitizer runtimes at all. `playtest.mjs fuzz [--seconds N]` runs it and keeps what it's learnt in
`build/port/playtest/fuzz/corpus`. Its first two seconds found the `net_pad` one. After the fix, ten minutes and 2.2 million inputs
found nothing.

**The host's saves.** A joiner plays with the host's save slots, and that was the real way in. Loading a slot copies it over the
whole game state (`*GAME = state`), and the card screen draws every slot's name and heroes, so every number in a save is one the
game takes as it is. A genuine save with only its game mode changed crashed the ASan build the moment it was loaded. The check is
`card_check` (`game/main/card.c`). It comes from an audit of every field's uses: each number the game looks something up by has to
be within the tables it's used for. Fields the game only adds up, compares, tests the bits of, or sets again as it loads aren't
checked. Beyond that:
- a name is the font's letters and ends (a 13 in it is a line break that reads on past the end);
- the mode is a warp room's, as a save is only ever made in one;
- the gateway the hero stands at is one that warp room has, or it would follow a null pointer.

Where it's checked:
- The host checks its own slots before it hosts. A slot that fails is said under the menu ("SAVE SLOT N CAN'T BE PLAYED ONLINE").
- A joiner checks each slot it's sent, and leaves if one fails.
- A recording's saves are checked as it's played again.

`--check-save FILE` says what the check makes of a save file. Every genuine save on the user's PC passes: theirs, the Adventure
test's, the end of the Adventure's, and two more. Then 36 saves that the check takes, a genuine one with its fields set at
random, were loaded in the ASan build and played on into the Adventure, and none was reported. The checked fields were within the
check's ranges, and the rest were anything at all. `playtest.mjs online` has a host with a save the game couldn't have made, which
it refuses.

One the audit found that the game does in genuine play: `HealthPickupAmounts[3 - aiSkill[0]]` (`heroes.c`) reads before the table
when `aiSkill` is over 3. A save can hold that, as a warp room sets it from the byte past `modeSkill`'s end, which in the fifth is
the music's volume. The PS1 read the bytes next to it. It's left as it is (AGENT_LOG.md, Open leads).

Not done: a lobby password, and any check on who joins (anyone who can reach the port while a lobby is open can join it). The session
number is no secret, as a host gives it to anyone who asks who's hosting, so it's no defence. Nothing is encrypted or signed. Reading
the router's answers is miniupnpc's (2.3.3) and libnatpmp's.

### Join codes (step 3)

For a game between homes. A home's router lets nothing in from outside that wasn't asked for from inside, so a game hosted at
home can't be joined from another home until the router passes a port on to the host's machine.

**The router's port** (`platform/portmap.c`). HOST GAME asks the router for it, by UPnP (most home routers, where it's turned
on) and, failing that, NAT-PMP (Apple's and some others), through miniupnpc and libnatpmp: small BSD-licensed libraries, fetched
at one version each and checked by hash as the build is set up (`CMakeLists.txt`), and built into the program. It asks on a
thread of its own, as finding the router takes a couple of seconds and the launcher is still drawing. The port outside is the
first free of eight in a row from 47000, for two hours, so a game that ends badly doesn't leave it open for good; it's closed
when the game's over or the host backs out. The router says what its own address is, and that's the one the others join at.

**The code** (`net_code_make`, `net_code_read`). The host's address and which of the eight ports are 35 bits, and with 5 more
to catch a slip they're eight characters of 32, written `XXXX-XXXX`: the digits and the letters without I, L, O and U, so none
is read as another (an O typed is taken as 0, an I or L as 1). Every one-character slip is caught. The bits are stirred first,
so the codes of addresses that start alike don't. The host's screen shows it once the port's open, and JOIN GAME's CODE row
takes it, typed, or picked with a controller (up and down for the last character, right for another, left to take one off). While
it's typed a key is a character and not the button it's set to: START joins and Esc goes back. That row takes an address too. A
code is the host's address in another form, so it's for people the host would give that to.

**When it can't work**, the host's screen says which, and what can be done, a page of each in turn:

- Nothing answered: there's no router that takes such requests, as on a phone's hotspot or a shared network, or it's turned off
  on it. Players on the host's network can still join, at the address shown; the host can still join a game someone else hosts;
  or everyone can use a virtual network such as Tailscale.
- A router answered and wouldn't: the same, and UDP port 47000 can be opened on it by hand (the others then type the host's
  address as the world sees it).
- The router's own address isn't one the world can reach (a private one): the provider shares one address between homes, as
  phone networks and some broadband do, or there's a second router beyond this one. No port opened here would help, so someone
  else has to host, or everyone uses a virtual network.

**No servers** is the user's choice, made at the start and again (2026-11-10) once they'd met the case it costs: other games' codes
work from any network because everything goes through servers their makers run or rent, and here a host on a phone's hotspot or
a shared address can't be reached at all. A relay of our own would fix that and was turned down; such a player joins, and someone
else hosts.

**Virtual networks** (Hamachi, Radmin VPN, ZeroTier, Tailscale) are the way round a network that can't host: each player installs
one and joins the same network in it, and their machines are then on one network as far as the game can tell, through that
tool's own servers. The host hosts as ever; nothing is asked of any router that matters. JOIN GAME asks who's hosting on every
network the machine is on, each adapter's by name (`everyone_on_each`), not only the main one's, so a game on a virtual network
shows by itself like one at home: tried here with a game hosted only on a Hyper-V adapter's address, which was found, joined and
played. That needs the tool to carry broadcasts, which Hamachi, Radmin VPN and ZeroTier do; Tailscale doesn't, and there the
host's address in it is typed in the CODE row. Windows treats such a network as a public one, so its firewall question has to be
allowed for public networks too.

The host's screen says the address to join at on each virtual network the PC is on, "ON HAMACHI, THEY JOIN AT 25.17.9.118", with
the one for its own network; when the router can't help, that's said in place of what else could be done, as such a network is
the answer to it (`net_lobby_network`, `router_lines`). An adapter is taken for a virtual network by its name (`virtual_network`:
Hamachi, Radmin, ZeroTier, Tailscale), or by its address for the two whose addresses nobody else has (Hamachi's start 25, Radmin
VPN's 26). A PC's other adapters, a virtual machine's or a work VPN's, are no use to players and can't be told apart by name, so
they aren't offered. `--check-router` lists every adapter and what it's taken for; on the user's PC it finds their Hamachi
(2026-11-10). No game has been played over one of these tools yet: that's the user's to try.

**For tests** no router is ever asked: `--online-local` games don't, and `--online-pretend-router open|refused|none|shared` gives
that answer after a moment. `--make-code ADDRESS N` prints the code for an address and port N of the eight, and `--check-codes`
(a `ctest`) makes and reads codes and tries every slip in some.

### By address, from the command line (step 2)

`platform/net.c`, plain UDP sockets. One machine hosts and the others join it by its address:

```sh
crashbash --host 47000 --net-joiners 2      # waits for two machines to join, then starts
crashbash --join 192.168.1.20:47000         # on each of the others
```

The launcher's ONLINE does the same with screens (above); this way is for tests, and the window stays black till everyone's there,
with what's happening in the program's output. `--host ADDRESS:PORT` hosts on one address only (`127.0.0.1` for games on one PC,
which Windows doesn't ask about its firewall for).

**On one PC.** `node port/tests/playtest.mjs online --play` starts two copies of the game (or `3` or `4`) side by side, each at its
launcher with the player's own settings, to host in one and join in the others: the first has the keyboard and the sound, and each
other a controller (`--controllers`), so with the first window in front the keyboard is one player and a controller another, both
at once; another copy's window, clicked, takes the keyboard. Their games are this PC's alone (`--online-local`). `--delay STEPS`,
`--lag MS` and `--loss N` are for feeling what a game over the internet would be like. The host keeps the game's presses in
`build/port/playtest/online-play/game.txt`.

**Players.** Each machine brings its own: the keyboard's, and one for each controller after the first, as offline. The host's are
the first players, then each machine's in the order they joined, up to four. Player 1 drives the menus, as on the PlayStation.
The game's own players menu (SELECT NUMBER OF PLAYERS) offers only the number there are, or as many of them as that kind of
game takes (Adventure's two): an online game is for everyone in it (the user's word, 2026-11-10; `PlayersMenuUpdate`,
`platform_online_players`). A recording says how many its game had, so playing it again does the same.

**Adventure online** (the user's ask, 2026-12-31). Two play it, each on their own machine, with the host's saves: a new one, one two
players made, or one the host made alone. That last says one player, and as loading a save is the whole game's state
(`*GAME = state`), the joiner had nobody to play as. So one player's save loaded in an online game (`guest_for`, `gameflow.c`) goes by
the character select first, with the host's hero already on their card, and the joiner picks theirs; the two opponents are the
computer's pick, as in any two players' Adventure. Then the save's loaded with the joiner in it as player 2 (`guest_join`). As on the
PlayStation, two players are a team in the levels, and in the warp rooms only player 1 walks. Saved, it's still the host's own save,
one player's with their opponents and with what the two have won, so the host can go on with it alone or online again with anyone.
The joiner's own files are left alone, as ever. Everyone's data has to be the same disc's, as in any online game, and the European disc's
made by the same tables: an older version's differs from a new one's in 37 files, so the join is refused till it's made again from the
disc image. Triangle at the pick goes back to the main menu. A new Adventure started by two is a
two players' save, which offline asks for a second controller. `playtest.mjs online` has it, a trophy won and saved, played by the Adventure test's player on both machines; played by it between
Linux, hosting, and Windows too, in real time at 80 ms there and back with 5% of packets lost (2026-12-31).

**Steps.** A step is one read of the pads by the game (`pads_update`, 30 a second; `platform_pad_step`). At each, a machine takes
its own pads as they are, all of what the game reads of a pad (`pad_poll`: whether it's there, its buttons, its sticks if it has
any, whether it rumbles), and sends them for the step DELAY steps on. The host puts every machine's together into that step's
record, the four pads as the game will read them, and sends it to everyone; a machine plays a step once it has its record, and
waits if it must. So the host decides what each step's presses were, and nobody can disagree. A machine only ever talks to the host,
so the host's is the one address anyone needs. Every packet carries all that the other side hasn't said it has, up to 32 steps, so
a lost one is made up by the next; and what's arrived is looked at every vblank, not only when the game wants it.

**The delay** is set once, by the host, from the longest ping to a joiner (`start_host`: the ping and a fifth, 25 ms, and a step
over), and is the same for everyone, the host too: 1 step on one PC or a home network, about 3 at 60 ms there and back.
`--net-delay N` sets it by hand.

**The start.** Every machine starts the game at its very beginning, as a test run does, and the first step can't be played till
everyone's first pads are in, so they start together. Before it, a joiner is checked (the same version of the program, the same
game data, by its size and first part) and sent the host's four save slots, which it plays with in memory, its own files left alone
(`saves_in_memory`), and the host's settings that change the game, for this game only (`settings_borrow`: the player's own are still
what's saved). Mods' files are off for everyone online, as there's no telling yet that everyone has them; mods' textures are each
player's own. Hero packs are played where every machine has the same (HERO_PACKS.md, Online): a joiner's ask says which it has,
by a hash of each, and the host's start which are played, the first four of its own that everyone has, in its order.

**Checking.** Once a second the machines swap the game's fingerprint, and if a joiner's and the host's differ the game stops on
every machine and says so, as from then on they'd be playing different games.

**A machine that stops answering.** The host waits 5 seconds for it (`--net-patience MS`), then plays on without waiting: that
machine's pads are as they last were, with nothing held, so its hero stands there, and its player's tag goes red on everyone's
screen. (Pulled out, the game would pause for the
controller to come back, as it does offline, and everyone would wait on a machine that may never.) If the machine was only stalled,
as when its window's dragged, it plays the steps it missed flat out, and once its pads arrive in time again the host waits for it as
before. A machine more than a minute behind is told it's out. A joiner that leaves says so, and the others play on at once. If the
host leaves or stops answering (10 seconds), the game ends for everyone: a joiner plays out the steps the host had sent, then says
so.

**Keeping close.** Each machine plays by its own clock. A joiner a whole step behind the host plays on without waiting for its
clock till it's caught up (`net_behind`), as its pads would arrive that much later and the host would wait for them.

**Every game's presses are kept** (`net_record`), beside the saves, in `last-online-game.txt`: the last game's only, each over the one
before, about 7 MB an hour. So a game that stopped because the machines differed can be played again to see why (`--replay`), on
any machine that was in it, as each keeps the same. A test run keeps it in its `--saves` folder, and none without one.

**For tests.** `--net-lag MS` and `--net-loss N` make this machine's packets late and lose N in a hundred; `--net-record FILE` keeps
a game's records where it's told, with its saves and settings, and `--replay FILE` plays them again with nobody else, which has to
give the same game; `--net-differ STEP` makes this machine's fingerprints wrong from a step, `--net-vanish STEP` ends it without a word, and
`--net-stall STEP MS` stops it for a while. `playtest.mjs online` plays whole games with every machine a copy on this PC: two and
four machines from the menus through a Battle's rounds and back to the title by the pause menu, flat out with packets late and
lost, matched step for step by fingerprint; a recorded game played again, and a joiner's own kept one; a machine that disagrees;
and in real time, late and lost packets, a machine that vanishes and one that stalls and is back. Through the launcher it also has
the host's code typed with a controller (right for another character, up and down to it, Cross to join), and a second game hosted
and joined after the first, in the same run.

The steps: 1, staying identical (done); 2, online by address from the command line (done on one PC and between Windows and Linux);
4, ONLINE in the launcher (done before 3, at the user's word: hosting and joining need nothing but the launcher, on one network);
3, join codes (written, and tested with a pretend router: no real router has been asked for a port yet, which is the user's to
try, with two machines on different networks). Not in the first version: rollback, joining a game already running,
spectators, hosting from behind a shared address, IPv6 codes, chat.

## What a pointer's size breaks

Giving a struct a real pointer makes it bigger, so anything that assumed the old size is now wrong, and the compiler can't
always see it. `node tools/port/views.mjs` finds every struct read as another by Clang's AST and checks it against the layouts
at 32 and 64 bits. Most of what it still reports is casts back to the real type, mistyped locals, or code that 6.4 and 6.6 replace. Two aren't proven: `script_control_info` and `HubSparkSet` lie over the end of a `subengine`, so check them when they first run.

- Byte strides: `* 0x38` for a model bank entry, `<< 4` for a `BattleLevel`, offsets like `[0x6C / 4]`. Use the array or field.
- Views: a pad written `u8 pad0[0x74]` is the PS1's. Write it `u8 pad0[offsetof(subengine, entity)]`, which holds at any size.
- Word views of a struct, such as `st[0x12]` and `hero[40]`. Use the field, or `EXT_W(ext, i)` for an extension of plain words.
- Fixed sizes: `AllocExtension` and `AddExt` now take `sizeof`, and its heap aligns to 8 and has a header of `EXT_HEADER` bytes. The
  sizes the game asks for its heaps are still the PS1's, so 6.4 has to scale them.
- Tables split across two labels: the PS1 read on from one to the next (`DefaultArenaDef`, `TitlesBackdropAtable`). Make them one array.
- Words that were next to each other: `ScreenLabelState` and the four after it are one array now. `p[1]` from a single global reads whatever Clang put next.
- Views over an `EXTobject` with `sizeof(EXT) + 8`: its two pointers count for more now. Name the field with `offsetof`.
- Views of one extension that place their fields by the PS1's offsets past a pointer of the real struct: a Polar Push hero's
  (`PolarAi`, the prototype's `EXTpolardata`) has two at 0xA0 and 0xA4, so `Ext20`'s push effect at 0xA4 lay over
  `PolarHitExt`'s fall flag at 0xA8, and a hero who'd pushed with an effect (Cortex, Brio, Dingodile, Rilla Roo) fell straight
  off the ice ever after. The views' pads are `offsetof(PolarAi, ...)` now, with a `_Static_assert` each. `views.mjs` doesn't
  see these: `FindExtension` returns `void *`.
- Hooks: a function stored in `subengine.hook` takes a view of the subengine, which the view check can't see through the pointer (`PosDst`, `TextNAS`, `ModelObj`).
- A view indexed as an array has to be the struct's size: `PanelPrim` has a size check now.
- A slot that holds a number in some uses and an address in others is an `iptr` (`NAS.UserInfo`). Otherwise it gets its
  real pointer type.

## What the first attempt taught

Each of these cost time to find, and they all still apply:

- **Clang keeps data in first-use order, not source order**, and has no `-fno-toplevel-reorder`. Anything that
  relies on neighbouring globals breaks, which is why the real structs come first.
- **An optimiser believes a global's declared size.** `GameInfo` is declared as 4 bytes, and Clang deleted a write to
  it because a later write further on "covered" the object. Dead-store elimination is enough to do it.
- **Pass-through arguments are everywhere.** 44 direct calls, plus calls through function pointers:
  `HeroActionTable[].fn`, `HeroHooks.HeroSetIdle`, `UpdateShadow`, `HeroFacing`, `HeroKickCollision`, Tank's
  `SetMoeJoe*`.
- **Known null accesses.** `SetHeroIdle` and the games' own versions (`SetTankHeroIdle`, `SetHeroPogoIdle`,
  `SetDinoHeroIdle`, `SetChaseHeroIdle`, `SetNoxHeroFly`), which run before a hero has `hero_move`;
  `HubPreMoveHero`; `InitPolarBomb`; `InitBashHomer` and `InitLoadingScreen`, past the last subengine; the debug
  font's `ScreenRect` at boot.
- **Known overruns.** `PolarAIFlags` is 7 words, not 4. `VramAreas` and `HeroSide` are labels inside larger arrays.
  `LevelUnused` is defined in both the exe and the engine. `N2OCameraFollow` redeclares its parameter.
  `N2OSpawnFirstMissile` spawns at whatever is on the stack.
- **The game writes to `const` data**: the completion figures, into `CardSaveTitleFormat`, and the team scores' digits, into `PanelDigits123` and `PanelDigits456` (`UpdateBigScore`), which crashed every team game with the big team score (the Pogo games, Mallet Mash and Keg Kaboom: an Adventure with two players, or a Battle in teams) at its first round's end, in every release up to 1.3.0 (fixed 2026-11-19). Every other cast that drops a `const` in `port/game` (clang's `-Wcast-qual`: 436 of them, 2026-11-19) only reads: menu and credits text, animation names, the keyboard's keys.
- **`SsInit` has to close every sound bank**: the game never closes its music banks.
- **The tables can be computed**, exactly as a retail exe has them: `rcossin_tbl` is `round(4096 sin)` and `round(4096
  cos)` over 4096 steps; `VectorNormal`'s is `floor(4096 sqrt(64 / (i + 64)))` for 192 entries; libsnd's pitch tables
  are `floor(0x8000 * 2^(i / 12))` and `floor(0x8000 * 2^(i / 1536))`.
- **GTE opcodes decide `sf`.** `VectorNormal`'s GPF is `0x190003D`, with `sf` clear, so it doesn't shift by 12.
  Getting this wrong made every model posed by a script key vanish.
- **libsnd.** A tick's timing, volumes and voice allocation were read from the linked code and can be read again:
  `_SsSeqPlay`, `_SsGetSeqData`, `_SsVmKeyOn`, `_SsVmKeyOnNow`, `_SsVmSetVol`, `_SsVmAlloc`, `SsPitchFromNote`.
  The music uses notes, program changes, pitch bends, controllers 6, 7, 10, 98 and 99, and the end marker.
  99 picks what 6 means: 16 the reverb's depth, 20 a loop's start (127: for ever). 99 being 30 ends the loop, with no 6.
- **Reverb is the song's.** The game sets the depth to 0 at every music load, and the song then sets it: read from the real game's RAM,
  `_svm_rattr` holds mode 2 and depth 0x1428 (20 of 127) once a song plays.
- **`SsSetVoiceMask` matters.** It's the voices the effects still hold: one whose sample ended stays theirs until they let it go. Giving it
  out sooner means the old effect's clean-up stops the new one.
- **The sound wandered between slow and fast** in a real window, in the first port, which mixed once a vblank. The mix now runs when the
  device asks for it.
- **A tone's sample**: sample n is from the end of n - 1 to the end of n in the bank's size table; the first port played n - 1.
