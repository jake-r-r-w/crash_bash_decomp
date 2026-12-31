# Notes for agents

Read [docs/AGENT_LOG.md](docs/AGENT_LOG.md) first (latest state and next
steps), then [CONTRIBUTING.md](CONTRIBUTING.md) and
[docs/CONVENTIONS.md](docs/CONVENTIONS.md).

- Every game function matches (2026-10-26), and the source is complete: named, typed, all data
  in C (2026-10-29). What is left is in docs/ROADMAP-B.md (Part 7, more for the PC port; done work
  in ROADMAP-A.md). A change to the C is an ordinary commit once `tools/dk make check`
  prints `OK`. The matching tools below stay for reworking a function.
- **Every change goes in by a pull request, squash-merged into `main`** (since 2026-12-02; CONTRIBUTING.md).
  Never push to `main`: work on a branch, push it, open a PR with `gh pr create` (title = the commit message on
  `main`, body from `.github/pull_request_template.md`), one topic per PR. Merging is the user's call.
- Everything runs through `tools/dk` (Docker); the host has no Python.
- This repo follows the `psx-matching-decomp` skill with different paths:
  `tools/scripts/decomp.py` (not `tools/decomp.py`), `configs/USA/` (not
  `config/`), symbols in `configs/USA/sym.main.txt`, exe target `build/main.exe`.
- Never commit game data or `ext/`; never commit a match except via
  `decomp.py done NAME --commit`.
- Only C: no inline asm of any kind (the gate refuses it, in macros and inlines
  too; the SDK's `gte_*` macros are the exception, and `draw_verts`'s original
  register pins the one recorded exception, CONVENTIONS.md). Natural C first; C that only
  steers the compiler (a `do { } while (0)`, an extra temporary) is fine when
  nothing natural matches.
- Matching is by hand, one function per commit, through the validation gate
  `decomp.py done NAME --commit` ([docs/MATCHING.md](docs/MATCHING.md); skill
  `/match-function`). The bulk matcher (`decomp.py auto`) is removed.
- The boundary with the PC port ([docs/PORT.md](docs/PORT.md)): `src/` and `include/` are the decomp and
  must always match, `src/ps1/` is PS1 only, and the port has its own copy of the game's C in `port/game/`,
  which doesn't have to match. Nothing in `port/` reaches the matching build. It builds with CMake on the host
  (PORT.md, Building).
- Parallel matching: `node tools/swarm/swarm.mjs` (host Node; see
  [tools/swarm/README.md](tools/swarm/README.md)). Stop it with
  `node tools/swarm/swarm.mjs stop` (`--now` to kill). It commits only through
  the same gate. Functions >= `--big-bytes` (600) go to resumable big-mode
  workers; `swarm.mjs stats` shows match rates by size to tune that. `--seg`
  is a prefix (`main/` covers every main.exe unit).
- The port's play tests: `node port/tests/playtest.mjs bosses|modes|adventure|challenges|hero|menu|mouse|pads|controls|identical|online|fuzz|shots|achievements|savestates|replay|crystal|update|remake` (host Node; `update` for a change to `platform/update.c`, `remake` for one to how the game's data is made; `crystal` for a change to Battle's crystal levels, PORT.md; PORT.md, Running it; `replay` for a change to the Adventure's pause menu or how a level starts again; `achievements` for a change to `game/main/achievements.c` or `platform/achievements.c`; `savestates` for one to `platform/savestate.c` or to what the port keeps outside the game's data that the game's data points to, which has to call `savestate_drop` where it's freed: PORT.md, Save states).
  `fuzz` is online play's packet fuzzer, for a change to `platform/net.c` (built apart: `cmake --build --preset windows-clang --target netfuzz`);
  a change to what the game reads from a save slot needs `card_check` (`game/main/card.c`) looked at too (PORT.md, Online play, Hardening).
- The remaster (docs/REMASTER.md; Windows only) is checked in motion: `node port/tests/remasterqa.mjs check SCENE...|--all` plays
  scenes at 60 pictures a second and scores flashing, strobing and stutter against the game's own look, and fails if a scene is
  worse than `port/tests/remasterqa-baseline.json` (`follow` for the heroes close up, `strip` for one thing over consecutive
  pictures). A still can't show a flash: run it for any change to `port/remaster` or the renderer's stepping.
  [docs/REMASTER_QA.md](docs/REMASTER_QA.md) is what's wrong with the remaster, in packages, and how sessions share them out.
- Online play (roadmap 7.9, in steps: PORT.md, Online play) needs the same presses to give the same game on every machine:
  `playtest.mjs identical [--all]` checks it by the game's fingerprint after every step (`port/game/main/fingerprint.c`), for a change
  to the game's logic, sound, heap or pads. Nothing a machine's own settings or timing decide may reach the game's state.
  `playtest.mjs online` plays whole online games with every machine a copy on this PC (`port/platform/net.c`: `--host PORT`,
  `--join ADDRESS:PORT`), and through the launcher's ONLINE screens, for a change to the network layer, the launcher or how the game
  reads its pads. Whatever a press changes, changes on every machine: an option that should be a player's own goes through
  `port/game/main/online.c`, as the sound options do, and the players' connection tags are drawn from there.
  An online game starts the game again from its beginning in the same window (`platform_restart`): all the game's
  data is in sections saved at the start (`port/platform/overlays.c`), so a new global in `port/game` needs nothing, but state the
  game reads from `port/platform` has to be put back there too.
- The port on Linux: `tools/dl` runs a command in its Docker container (Debian 12, SDL3, Xvfb and software Vulkan): builds with the
  `linux-clang` preset, play tests under `xvfb-run`, and `tools/dl node port/package.mjs` for its release (PORT.md, Linux). The Mac isn't
  built, nor planned: the user has none (PORT.md, The Mac). The renderer's shaders are GLSL in `port/platform/shaders/` for Vulkan and Metal, `make.sh` in `tools/dl`
  after a change, and HLSL in `gfx.c` for Direct3D: a change goes in both.
- The port on Android: `tools/da sh port/android/build.sh` makes the APK in its own container, and it's tested in Android's emulator on
  Windows with adb (PORT.md, Android; `MSYS_NO_PATHCONV=1` in Git Bash). Touch buttons are `port/platform/touch.c`.
- The port's launcher is `port/platform/launcher.cpp` (Dear ImGui over the game's demo; PORT.md, The launcher). Its words are
  `port/assets/lang/en.txt`, and other languages are files people translate ([docs/TRANSLATING.md](docs/TRANSLATING.md)): write English
  only (the user's word). `playtest.mjs controls` drives it, `pads` its players screen, `online` its ONLINE tab.
- The port's custom heroes are hero packs ([docs/HERO_PACKS.md](docs/HERO_PACKS.md)): a glTF model in a mod's `heroes/<id>/`, made
  into the game's models as it loads (`port/game/main/packheroes.c`, `packfollow.c`), from a pack the hero tool writes (`herotool/`,
  its own CMake project, opened from the launcher's HERO TOOL). Bobby, the example, is `port/mods/bobby/`, exported by the tool from
  `port/mods/bobby-model.glb`. Fixes go in the loader or the tool, for any model, never one hero's; 1365 triangles is a hard limit
  (the user's word). Ripper Roo and Pinstripe, from the Crash Bandicoot disc, were removed for them (2026-11-21; EXTRA_HEROES.md
  is their record). `playtest.mjs hero ID` checks a pack in every game, for work on that hero or the packs' code, and `online --heroes`
  online play with them (packs compared by hash, HERO_PACKS.md, Online); releases and other changes only check that they load,
  `playtest.mjs heroes` (a few seconds; the user's word, 2026-11-09). A pack can have rides and props of its own, `prop_KIND.glb`
  (HERO_PACKS.md, Props of its own): `playtest.mjs props`, for a change to those.
- Playing/testing a build: `tools/dk make disc` (bootable `build/CrashBash.cue`),
  `make disc-check` (byte-identical to retail), `make shift OVL=tank PAD=0x40`
  (a disc with that overlay's addresses all moved, `build/shift/CrashBash.cue`), `make shift-all PAD=0x40`
  (the exe, the engine and every overlay moved at once, `build/shiftall/CrashBash.cue`; `--pad-main`/
  `--pad-engine`/`--pad-slot` of shift_all.py bisect a crash). To show the user, launch the
  `.cue` in RetroArch with the PCSX ReARMed core on the host ([docs/PLAYING.md](docs/PLAYING.md),
  Playing it). `node tools/playtest/playtest.mjs --build build/shiftall`
  (host Node) plays every minigame to a win by RetroArch RAM reads and writes (PLAYING.md, Playing
  every minigame automatically).
- Game data: `assets/` (ignored) holds the archive's files as editable formats
  (`dat.py extract`, run by `decomp.py extract`; formats in
  [docs/ASSETS.md](docs/ASSETS.md)); `make disc` builds `CRASHBSH.DAT` from it. The save on a
  memory card: `tools/scripts/card.py unpack CARD` / `pack DIR CARD OUT`.
  `build/` is disposable (`make clean` deletes it all); notes and drafts go in
  `scratch/`.
- `make diff` / `decomp.py try` end with `STAGE NAME structure|instructions|registers n/total`:
  fix the stages in that order. Check the asm's style fits the file's compiler
  first (gcc 2.7.2 units: `ps1/modchip`, `ps1/modchip_msg`; per-unit settings
  in the Makefile). For a tie in instruction order, register choice or a
  merged tail, read the deciding pass in `tools/reference/gcc-2.8.1/` (FSF base of our
  2.8.1-psx; `gcc-2.7.2.3/` for the 2.7.2 units) before the permuter. Work the rule through by hand against the
  `-dS`/`-dR`/`-dl`/`-dJ` dumps (MATCHING.md, Reading the compiler's rules).
  The real cc1 is in the container: dump any pass (`-dr`/`-ds`/`-dc` too) and
  try C shapes in small test files before rebuilding the function
  (MATCHING.md, Using the compiler directly). `tools/cc1/` rebuilds it from
  source byte for byte, for analysis variants only (`build.sh NAME --patch F
  --cflags ...`, `with.sh NAME CMD`, `check.sh NAME`, and `cc1_compare.py
  FUNC [FILE...]` under `with.sh` for which builds a variant changes;
  tools/cc1/README.md);
  matches always use `/opt/gcc`. `try NAME --file F.c` diffs a
  test copy of the whole function with its unit's settings in about 2 s, and
  `--file A.c B.c ...` compiles several in parallel and ranks them by the
  regions score; `orders NAME --lines A-B` searches random dependency-keeping
  orders of those statements the same way (for sched1 luid ties;
  `--free-memory` lets stores to different places swap).
  For a big function, `decomp.py regions NAME` aligns the code and scores it
  block by block with C lines (MATCHING.md, Big functions); the swarm's big
  mode works and ranks checkpoints by it. Also: `similar NAME` (matched
  functions with the same code), `idiom 'PATTERN'` (matched functions with an
  instruction pattern, e.g. `'move A, B; sll B, A, N'`, and the C lines behind
  each hit), `vars NAME` (the variable behind a register
  swap), `sched NAME` (why cc1 allocated and scheduled it so: priorities, each
  block's memory-insn count, and the rule that took each insn off the ready
  list: priority, birthing, class, potential hazard or luid), `jtrace NAME`
  (jump2's cross-jumping step by step: which copy of a repeated tail is
  kept, and why the others gave theirs up), `trace NAME --insn UID|--var V`
  (one insn, or every insn of a variable's pseudo, through every pass dump:
  which pass moved, rewrote or deleted it, and where a deleted insn went),
  `protos NAME` (the function's
  earlier compiles on the prototype and demo discs; `--diff DISC` aligns
  one copy with retail and prints the hunks that differ, `--file F.c` with
  a test copy's build instead, `--words` prints the copy), `splitvars NAME VAR` (search splits of a variable), `permute NAME
  --differing` (permute only the differing blocks' C), `permstats` (every
  permuter run: speed, improvements, matches), `units [SEG]` (evidence
  for file boundaries: switch-table parity proves a file start in any
  segment; `--data` adds data blocks, inversions and call ties for any
  exe or slot overlay unit, `--why` the symbol pairs behind each inversion;
  `tools/scripts/leak_order.py OVL HEADER` the climb/fall fit against a
  leaked header's order).
  `tools/scripts/rename_unit.py OLD NEW PREFIX` renames an overlay unit everywhere and
  `rename_file.py SEG NEW` one of its files (no byte
  changes); `field_uses.py STRUCT` every use of a struct's fields (by cc1, for naming them), `unk_fields.py` every struct's unk fields sorted unused / stored only / read, `field_rename.py OLD NEW` a struct field's uses after its struct (by cc1's
  missing-member errors, so shared names like `unk6C` are safe); `bytes_ptrs.py` data arrays of
  plain numbers holding an address, a symbol's or one inside a data object (pointers a shift would leave behind). `struct_layout.py TYPE` a
  struct's members by cc1's own layout, `retype.py FILE FUNC VAR TYPE` a byte pointer's offsets as fields,
  `fold_views.py CANON VIEW...` view structs folded into one, `diff_funcs.py` every function that differs,
  `raw_offsets.py [--src DIR]` byte-pointer reads the typed check misses (the exe by default),
  `splat_quiet.py` (the Makefile pipes splat through it: it drops the lost-symbol notices for
  other binaries' symbols an overlay's yaml reads, and keeps anything else), `hidden.py` (`make hidden`) the final test's nothing-hidden scan (every linked object from src/,
  PsyQ or a listed exception; no asm include, parked draft or address name), `decl_dups.py` declarations a header repeats (kept at zero by its test; `--views` lists the overlays' views)
  (docs/CONVENTIONS.md, Names). `tools/scripts/model_slots.py` lists each exe model slot with the archive files
  every game loads into it. `tools/scripts/data2c.py OVL [--rodata SYM ...] [--strings-only]` writes an overlay's asm data as C
  (OVL `engine` or `main` for main.exe too; `--strings-only` for just the string blocks)
  definitions (docs/CONVENTIONS.md, Data as C). The engine's link gets the slot
  overlays' symbols its AST table names from their ELFs (`slot_syms.py`, run by
  the Makefile), so the overlays link before the engine.
  `sched`, `jtrace`, `trace`, `regions` and `vars` read a parked function's C under
  `#ifdef NON_MATCHING` (built apart, with `-DNON_MATCHING`).
- Taking an overlay to source-only (Phase 4): follow
  [docs/OVERLAY_RECIPE.md](docs/OVERLAY_RECIPE.md), written from the Tank pilot.
- At the end of every session, update `docs/AGENT_LOG.md`: Current state,
  Next and Open leads, any new gotcha, and one short entry at the top of its
  Session log. Matching idioms go in the Diff patterns table in
  `docs/MATCHING.md`, game facts in `docs/ARCHITECTURE.md`.
