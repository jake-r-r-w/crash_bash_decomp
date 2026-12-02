# Contributing

Thanks for helping. Every change goes in through a pull request, which is
squash-merged into `main`: one PR becomes one commit on `main`. Nobody, the
owner included, pushes to `main` directly.

## How to send a change

1. Fork the repo (or, with write access, make a branch in it). Branch from
   an up-to-date `main`.
2. Set up the build: [README.md](README.md) for the decomp,
   [docs/PORT.md](docs/PORT.md) (Building) for the PC port. Enable the
   hook once: `git config core.hooksPath tools/hooks`.
3. Make the change. Keep a PR to **one topic**: a fix, a feature, a rename.
   Two unrelated fixes are two PRs.
4. Run the checks for what you touched (below).
5. Open the PR and fill in the template. Its title becomes the commit
   message on `main`, so write it as one: short, plain words, the area first
   when it helps (`Port: ...`, `Docs: ...`).
6. Answer review by pushing more commits to the same branch. They are
   squashed at merge, so there's no need to tidy them. If `main` moves on,
   merge it into your branch.

For a big or unclear change, open an issue first, so nobody does work that
can't be taken.

## Checks

| You changed | Run |
| --- | --- |
| `src/`, `include/`, `configs/` | `tools/dk make check` prints `OK` (`make verify` after config, header or file-layout changes) |
| A tool in `tools/scripts/` | `tools/dk make test-tools`, with a case in `tools/scripts/tests/` |
| The swarm (`tools/swarm/`) | `node --test tools/swarm/swarm.test.mjs` |
| The port (`port/`) | It builds (`cmake --build --preset windows-clang`, or `linux-clang` in `tools/dl`) and you played what you changed. The play test that covers it is listed in [docs/PORT.md](docs/PORT.md) (`node port/tests/playtest.mjs ...`) |
| Docs only | Nothing, but check the links |

Say in the PR what you ran. There is no CI: checks run on your machine, and
the reviewer may run them again.

## Ground rules

- **No game or SDK data in git.** Disc images, extracted files, the
  executable, `asm/`, `assets/`, `linkers/`, `build/` and `ext/` stay local
  (so do your notes in `scratch/`).
  The pre-commit hook (`tools/hooks/pre-commit`, enabled with
  `git config core.hooksPath tools/hooks`) refuses PS-X EXE files, game data
  paths and anything over 2 MB.
- **Every commit keeps the build matching.** Run `tools/dk make check` (or
  `make verify` after config, header or file-layout changes) and commit only
  when it prints `OK`.
- **Don't decompile PsyQ.** Sony's objects are linked in place; library code
  is not a matching target.
- Follow [docs/CONVENTIONS.md](docs/CONVENTIONS.md) for names, headers and
  placement.

## Matching a function

Every game function matches (2026-10-26), so this is now the route for
reworking one (a natural form for a steering match) and the record of how
the matching was done. What is left is in [docs/ROADMAP-B.md](docs/ROADMAP-B.md) (done work in
[ROADMAP-A.md](docs/ROADMAP-A.md)). Functions were matched by hand (by a person or an AI agent), **one function per
commit**, through the validation gate described in
[docs/MATCHING.md](docs/MATCHING.md). All commands run through `tools/dk`:

```sh
tools/dk python3 tools/scripts/decomp.py next            # target, asm listing and draft
# check the asm's style fits the file's compiler (docs/MATCHING.md, step 2)
# replace its INCLUDE_ASM line in src/... with C
tools/dk make diff FUNC=NAME                             # diff; last line: STAGE structure/instructions/registers
tools/dk make permute FUNC=NAME                          # only at the registers stage, if stuck
tools/dk python3 tools/scripts/decomp.py done NAME --commit --note "what made it match"
```

`done` is the gate. It checks scope (this function's `INCLUDE_ASM` is
replaced by C, no other one is, and other functions' C changes only
where it calls this one), lint (no m2c leftovers, no inline asm: only C), the function
and a clean full build of every target. Only then does it record and commit
`Match NAME (seg, N bytes)`. The pre-commit hook refuses matches committed any
other way. Run it on your branch and open a PR holding that one match;
the gate's commit title (`Match NAME ...`) is the PR's title. The old bulk matcher (`decomp.py auto`) is removed.

Functions of about 600 bytes or more take several sessions; see Big
functions in [docs/MATCHING.md](docs/MATCHING.md).

The swarm ([tools/swarm](tools/swarm/README.md)) matches several functions at
once and commits through the same gate. It batches: `done --defer-build` per
function (still one commit each), then one `decomp.py verify` for the batch,
and nothing is pushed unless that passes. It pushes to its own branch
(`swarm/integration`), which goes into `main` by a PR like anything else. Big functions go to its big-mode
workers, which resume from the best C so far each session.

Functions that won't match go to `decomp.py block NAME --note "..."`.
Rewriting an already matched function (a rename, a retype, a natural form) is
an ordinary commit once `tools/dk make check` prints `OK`.

## Other changes

Renames: `decomp.py rename OLD NEW` (checks the build itself); names and
types from a prototype or demo disc go through `proto_apply.py` and
`proto_types.py` ([docs/PROTOTYPES.md](docs/PROTOTYPES.md)), and a file
split through `split_unit.py` (CONVENTIONS.md, Source layout). A change to an
asm filter (`tools/scripts/dmpsx.py`, `aspsx_fill.py`) needs `tools/dk make
test-tools` to pass and a case in `tools/scripts/tests/` for the new rule. A change to
the swarm's policy (`tools/swarm/swarm.mjs`: leasing, scoring, escalation, patch
checks) needs `node --test tools/swarm/swarm.test.mjs` (host Node) to pass and a
case there. Headers,
config and file splits: ordinary commits after `tools/dk make verify` prints
`OK`. If a change affects progress, run `tools/dk make progress` and include
`docs/` and `.decomp/history.json` (the dashboard's history, one entry per run) in the commit.

A change to a game data tool (`tools/scripts/dat.py`, `tex.py`, `mdl.py`,
`gltf.py`, `sfx.py`, `tga.py`, `txt.py`, `pack_disc.py`) needs `tools/dk make
test-tools` to pass, a case in `tools/scripts/tests/`, and a fresh extraction
to rebuild the retail disc: delete `assets/CRASHBSH/` (or `dat.py extract
--force`), then `tools/dk make disc-check`. Formats go in
[docs/ASSETS.md](docs/ASSETS.md).

## Testing a build in an emulator

A match needs no emulator: `make check` proves the build is the retail bytes,
so it plays like retail. For a build that differs on purpose, `tools/dk make
disc` gives a disc image to play yourself; how to run it is in
[docs/PLAYING.md](docs/PLAYING.md).

## Session log

At the end of each working session, agents and contributors update
[docs/AGENT_LOG.md](docs/AGENT_LOG.md): its current state, next steps, open
leads and gotchas, plus a short entry at the top of its session log.
Matching idioms go in the Diff patterns table in
[docs/MATCHING.md](docs/MATCHING.md), facts about the game in
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
