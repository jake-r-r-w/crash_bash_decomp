# Hero packs

A hero of your own in the PC port: a glTF model in a mod, playing in an original hero's place as Ripper Roo and Pinstripe did
([EXTRA_HEROES.md](EXTRA_HEROES.md), retired: they were removed for packs on 2026-11-21, with the disc reading they were made
from). Unlike them it needs nothing of another game: the pack holds only its creator's model,
clips, sounds and card, and the game makes it into Crash Bash's models as it loads. The plan, in phases, is in the session plan of
2026-11-21 (the hero tool, every kind of model, borrowed moves, online), and this page grows with it.

**Where it stands:** a pack's hero has a model of every kind the game's heroes have: on foot and on the podium from its own moves,
riding the polar bear (`pack_ride`, through `ride_make`), and in the eight kinds where the heroes ride or hold something else
(`packfollow.c`): Crash's model of that kind followed frame by frame, as Pinstripe's were made, his tables of where Crash and his
prop are copied, but posing the pack's own skeleton: its hips on Crash's, its trunk turned as his, each arm reaching (two-bone) for
his hand, on the grip where there's one, its legs astride as his, on the pegs or the floor where he stands, else sat, and in
a tank's hatch or a race cart its tail folded away and its legs drawn in to the hatch's width (its arms left where they are), unless
its pack says not (Fit in seat, below: then it's as it's posed, and its maker fits it, hiding bones); the prop
(painted gunmetal where Pinstripe's was) as it moves, or in its hand where he carries it. Where its body isn't Crash's shape: on the
pegs its feet go to his soles (his shins stretch as he bounces) and its hips come down to where its legs reach them; what it carries
turns out of its head (a ball fitted to all of it above its shoulders), and the keg (kept Crash's size) is pushed out of its side, its
hand reaching after it.
Bobby, the example, plays in every game (each checked with four of him), and online where everyone has him (Online, below). The
hero tool (below) makes a pack of any standing two-legged model, rigged or not. A pack can take
another hero as its template, its moves and props in every game (any of the eight; Templates, below).

**The character select's room.** Each of its slots of drawn pieces (`EngineSlotSubs`) held the PS1's 32, and the select's own 26
with two a card and their row's band left room for two cards: a third (the first pack's, beside Roo and Pinstripe then) spilt into the
next slot, the menus' backdrop, which went black after the select. They hold `ENGINE_SLOT_SUBS` (40) now, room for four cards, as many as the row shows at once.

## A pack

A folder `heroes/<id>/` in an ordinary mod (a zip or folder in `mods/`, [MODDING.md](MODDING.md)); `platform/mods.c` finds it, and a mod
with only heroes in it counts as usable. The heroes of the mods that are on, in the mods' order, up to 50 (`EXTRA_HEROES_MAX` in
`herolist.h`), each have a card in the character select's third row, which shows four at once. A hero id in two mods is the higher
one's.

**More than four.** Left and right past the row's end scroll it a card at a time (`card_step`, `extra_row_show` in `titles.c`), and
round from Rilla Roo's card to its first hero or from Crash's to its last; an arrow at its end each way there are more, with how many
beside it, is a button for the mouse, pressing that way. The row is shared, so a scroll moves what's under every player's cursor there. Every hero has a slot of its own
(`EXTRA_PACK_LIST`, 50, the user's word) and all are made as the mods are read, before the window opens, so the row never stops to
make one. A make is about 75 ms, and its models 11 MB in memory (kept once: the archive's lent them,
`archive_lend`, not given a copy); the models are kept on disk too (The cache, below), so only a pack that's new or changed is made at
a start. 50 heroes (2026-11-29): about 0.4 s more to start from the cache, 3.8 s the first time, and 720 MB at most where none is
170 MB. Only the models of the cards on show and the heroes the players have are loaded in the select (`extra_heroes_select_show`).
`pack_heroes_take` and `bonus_heroes_make_one` (a slot's files into its archive entries, and the archive laid out again) are
there for a hero without a slot, which there isn't now. The computer picks only among the cards on show. The log names the heroes on show at each scroll (`extra heroes:
on show from N of M`).

| File | What |
|---|---|
| `hero.json` | How it plays (below) |
| `hero.glb` | Its mesh, skeleton, clips and textures |
| `card.png` | Its card in the character select, any size; without one, a face drawn from its model (`face`) |
| `voice_JOB.wav` | Its sound for a job, any WAV: `name` (the announcer's, short enough for "wins!" 0.77 s after), `laugh` (taunting, winning), `yelp` (hurt), `jump`, `land`, `thud` (a fall), `throw` and `fire` (an attack's own sound). The game makes each PS1 ADPCM at 22050 Hz as it loads the pack (`pack_adpcm_encode`). |

| `prop_KIND.glb` | A ride or prop of its own in a game, in place of its template's (Props of its own, below) |

### hero.json

```json
{
  "format": 1, "id": "bobby", "name": "BOBBY", "prefer": "crash", "height": 520,
  "face": "BREATHE", "face_turn": 20,
  "kinds": { "foot": { "subframes": 2, "otherwise": "BREATHE",
                       "stands": [["MEDIUM", "RUN"], ["WIN", "WIN", "loop"], ["HIT", "HIT", "once"]] } },
  "voices": { "1": "base", "2": "none" }
}
```

- `prefer`: the original hero whose number it borrows if nobody's playing it, else the first one nobody is: in the character select it
  takes no card but its own, and moves to another number when a player picks the hero it had (2026-12-31) (`crash`, `coco`, `cortex`, `brio`, `tiny`, `kong`, `dingodile`,
  `rilla`). The tool writes the same hero here and as `"template"` (Templates, below), one choice it calls **Based on** (the user's
  word, 2026-11-22: two settings that seemed to say the same thing); the game still reads the two apart, so an older pack whose two
  differ plays as before.
- `height`: standing, in the game's units (Crash 452, most heroes about 650). It's the one number of its model the game's play sees
  (the base's collision points are scaled to it), so it's a whole number in the JSON, never worked out from the mesh.
- `kinds`: by name, `foot`, `polar`, `pogo`, `ball`, `tank`, `race`, `splash`, `mallet`, `dino`, `kegs`, `warp`. Each has its
  stand-ins for its base's animations (`[from, to, pace]`, pace `stretch`, `loop` or `once`: `HeroKind` in `herodef.h`, and
  EXTRA_HEROES.md, How one plays), `otherwise`, `keep_lift` (0 to 4096), `like` (a hero's name) and `subframes` (1 to 4).
  `"prop"` puts a prop of its own elsewhere than where the game does (Props of its own, below).
  `tank` and `race` can say `"fit": false`: not drawn in to sit in the hatch or the cart (the tool's Fit in seat off).
- `face_head`: the share of its model, from the top, that's its head, for a face drawn from it on the panel and in the select
  (0.36 if it's left out); Bobby's is 0.26, as his long ears hang past his chin. A face drawn so stops where the panel's health bar
  starts.
- `voices`: each of its base's 26 sound offsets (EXTRA_HEROES.md, His sounds): a job (`"1": "laugh"`), `base` or `none`. An offset
  it doesn't name plays the job it does for the game's own heroes if the pack has that job's sound (0 name, 1 and 6 and 24 laugh, 2 to
  5 yelp, 11, 13 and 21 jump, 12 thud, 15 throw), else its base's.
- `adjust`: its moves adjusted by hand (Adjusting its moves, below), each `{"kind", "move", "bone", "at", "until", "spread", "ease", "blend", "turn": [x, y,
  z], "reach": [x, y, z], "scale": [x, y, z]}`. A scale of 0 (0 to 10) makes the bone and all on it nothing: hidden.

### hero.glb

glTF 2.0, binary. The platform reads it with cgltf (`platform/heropack.c`) into plain C; `game/main/packheroes.c` makes the models.

- Axes: glTF's, y up, facing +z, in any unit: it's scaled so its rest pose is `height` tall, its lowest point on the floor.
- Every node is a bone. Skinned meshes go with their skin's joints; a mesh on a node with no skin goes with that node.
- Clips: named `MOVE` or `foot/MOVE` for on foot (`BREATHE`, `RUN`, ...), in capitals as the game names them; another kind's are
  `KIND/MOVE` (`ball/BANK`), for the phases to come. A clip's second is 30 of the game's ticks, times `subframes` frames: a move has
  128 frames at most, so a clip is at most 4.2 s at 1 subframe, 2.1 s at 2, 1 s at 4. No `BREATHE` clip: its rest pose stands in.
- Limits, the game's: 1365 triangles (a frame's 4096 corners) and 4096 vertices, 32 images (`MADE_MAX_IMAGES`;
  the tool reads up to 256 of a model's, a model of many small swatches as Sketchfab exports some, and lays them out as one).
- Materials: the base colour (factor, `COLOR_0` and texture, PNG only, made a power of two up to 256 texels and 255 colours), alpha
  mode BLEND for a half-see-through face, `KHR_materials_unlit` for an unlit one. Its light is baked into its corners' colours as
  the game's heroes' is (a soft wrapped light, `PackLight`).
- Winding: glTF's front faces (counter-clockwise) are drawn the other way round, as the game's front is the other winding once a
  model's in its axes. Drawn as glTF has them, a pack's hero showed the inside of its far side and none of its near: its face and
  chest missing, see-through, everywhere (worst on the character select's stands, seen close).
- Depth: a pack's model is always drawn with a real depth test (`prims.c`), where the game draws one with a layer of its own (the
  character select's stands) back to front face by face, which its own models were made for and others aren't.

## Props of its own

A hero can ride or hold something of its own (issue 26, 2026-12-31): a model beside its `hero.glb` named for the game it's in, in place
of its template's there.

| File | Where |
|---|---|
| `prop_pogo.glb` | Pogo Painter and its like: the pogo stick |
| `prop_ball.glb` | Ballistix: the whole car. The game's own isn't drawn round it (`extra_hero_hides`), nor Oxide Ride's |
| `prop_race.glb` | Crash Dash: the cart |
| `prop_splash.glb` | Splash Dash: the fish |
| `prop_mallet.glb` | Mallet Mash: the mallet, handle down, head up |
| `prop_dino.glb` | Dragon Drop: the dino |
| `prop_kegs.glb` | Keg Kaboom: the keg in its hands (the ones lying about and flying are the game's) |

- **The model**: a `.glb` as the hero's is (glTF's axes, y up, facing +z, any size, PNG textures), 1365 triangles and 4096 vertices at
  most of its own, beside its hero's. It needs no rig. One that has clips plays them: a clip named for the game's move (`RUN`, or
  `dino/RUN`), over that move's length; any other move has it at rest.
- **Where it goes** (`own_fit` in `packfollow.c`): as big as the template's and in its place, then along with it, frame by frame, or in
  the hand that carries it. A pogo stick stands under its rider, whose template may have a jetpack or springs; a mallet's handle goes
  through the hand; cars and carts are on the same ground; a fish's or a dino's back is under its rider. The hero sits, stands and holds
  on as its template does with its own.
- **Put elsewhere**, in hero.json's kind: `"pogo": { "prop": { "at": [0, -20, 10], "turn": [0, 45, 0], "scale": 1.25 } }`, against where the
  game puts it: `at` in the game's units (x to its left, y down, z to its back), `turn` in degrees about its own middle, `scale` 0.1 to 5.
- **It's only how it looks.** What the hero does, hits and is hit by is as with its template's (its height for that is measured with
  that one): `playtest.mjs props` checks each game goes the same at every step. Mallet Mash's hit was at the top of a pack's hero, not
  at its mallet's head, till this (`extra_hero_points`); it's where the template's mallet strikes now.
- A file the game can't read or draw leaves the template's there, and the log says why. Jets aren't drawn under a stick of its own
  whose template is Cortex or Brio.
- Online, a prop's part of the pack: everyone needs the same files, or the hero isn't played (Online, below).
- **Not** the polar bear or the tank: the game draws the tank itself, its turret by the weapon, and the bear's rider is made on Crash's.

The hero tool adds one on a game's page (**Own prop**, below), or `--prop GAME=FILE.glb`. `port/tests/props.mjs` makes one of each from
plain shapes, for the test. Testing by hand after a change to the making, set `CRASHBASH_HERO_CACHE=0`: a build whose commit was stamped
before the change still takes the cache's.

## Trying one

```bash
build/port/windows-clang/crashbash.exe --mode 0 --skip-intro --skip-loading --window 960 720 --mods-dir port/mods --mod bobby --extra-hero 0 bobby
```

`--extra-hero` names a pack's hero by its id once the mods are read. `node port/tests/playtest.mjs heroes` loads the packs in
`port/mods/`, and `hero ID` plays one in every game. The log says what was made: `hero packs: bobby made, 1318 triangles, ...`.

## Templates

A pack's **template** is the original hero whose model of each kind it follows: that hero's moves there, and what it rides or holds
(its pogo, car, cart, fish, mallet, dino, keg), the pack's own body in that hero's place, at that hero's size. `"template": "tiny"` in
hero.json for every kind (Crash if it's not said), or `"template"` in a kind's own entry for that kind alone; on foot `"own"` there
keeps its own moves though it says a template (a pack that says none has its own on foot anyway). **Its own moves** take the
template's place move by move: a clip in its glTF named for a game's move (`ball/BANK`, heropack.c's kind names) is played there in
place of following (`own_frame`: its skeleton posed by that clip across the length of the move it replaces, its hips on the template's,
the prop moving as the template's move has it, or in its own hand where it's carried). A rigged model's clips keep their names, so a
clip named so in Blender does it; the tool writes one of its standard moves under that name (`--own ball/BANK=WIN`, or the window's
**Its own moves in the games** list, by game, move and which of its own). The tool's **Template** list writes it, and its preview shows what it gives. The
heroes have the same moves by name in each kind (`BREATHE`, `JUMP` ... on a pogo for all eight), so a template changes how a move
looks, never which moves there are.

**How it follows.** Crash's kinds are `packfollow.c`'s own tables (Crash's joints and props by boxes of his models). Another hero's
are **maps** (`port/game/main/packtemplates.c`, `bash/packtemplate.h`): for its model of a kind, markers in its first move's first
frame, in the game's units (y down), each pair its left (x below 0) first: hips, chest, head, shoulders, elbows, hands, the legs' hips,
knees, ankles and feet, and on the prop its grips and pegs where Crash's kind has them. `map_kind` makes Crash's kind that hero's: the
same moves, flags and numbers (cut, stand, carry, legs, reach), its model (`bank`, and `mesh1` where its model has fewer meshes, as
Tiny's keg has one), not painted, and the pack at `scale` x that hero's height (`PackTemplateHeight`) / Crash's. A joint's corners
are its marker's 6 nearest (`map_fit`, at least `r` away and at most 5 `r`; the chest's on both sides of its middle too), so a marker
inside a big body still finds its surface; the prop is the strips with most of their corners in the map's boxes (`TmplBox`, `sym`
for either side). Where a hero has no map of a kind yet the pack follows Crash's there, and the log says so.

**Making a hero's maps**, a kind at a time:

1. Look at its model: `tools/dk python3 tools/scripts/hero_view.py tiny pogo` draws it front (x, y) and side (z, y) on a grid of
   the game's units, each strip a colour (`scratch/hero-view-tiny-pogo.png`), in its BREATHE's first frame, the pose the follower
   takes the markers from (`--move NAME`, `--frame F` another; the file's order isn't BREATHE first in every model). The heroes face -z. Read off where its joints are and what its prop is.
2. Write its map in `packtemplates.c` (its kind's Crash table in `packfollow.c` says what's needed: a grip, pegs, legs astride).
3. Make a pack with it: copy `port/mods/bobby` somewhere, add `"template": "tiny"` to its hero.json, and
   `crashbash --mods-dir THERE --mod bobby --dump-hero bobby DUMP`. The log says `follows hero 5 pogo stick`, or which parts found
   too few corners (`hips 0, chest 1, ...`: move those markers onto it).
4. Look at it: `tools/dk python3 tools/scripts/hpv_sheet.py DUMP bobby pogo ball ...` (`--turn 90` from the side) draws each kind a
   row, a few frames of two moves, each face the colour of its texture's middle texel (a face whose middle is clear isn't drawn:
   the tool's preview, which draws every texel, settles it). A part of the hero left on the prop is a box too big; a pack stretched thin is a part found on
   one side only. `tools/dk python3 tools/scripts/hero_strips.py ENTRY MESH X` lists the strips whose middle is left of x X, each
   with its box, for a prop a box misses (most of a strip's corners have to be in it: Dingodile's keg reaches in to his body).
5. Look at the prop as the map takes it: `tools/dk python3 tools/scripts/prop_view.py tiny pogo` draws the model in its own colours
   (texel times corner colours), the strips the map keeps bright and the rest dim, its boxes outlined and every strip numbered
   (`--only` the kept alone; `--box x0,y0,z0,x1,y1,z1[,sym][,faces|not|skip]` and `--skip N,...` to try others before writing them). It
   prints the strips kept and the faces, which are the faces the game makes of it (all 56 maps checked against `--dump-hero`).

**A prop's boxes** (`TmplBox`, up to 8; packtemplate.h): `BOX`/`BOTH` take the strips with most of their corners in them. Where a
hero's strip runs on into its prop, or lies over it, there's more:

- `FBOX`/`FBOTH` take the faces all in them, of strips with a corner in them: Coco's pogo grips run on into her arms, and Tiny's and
  Kong's pogo plates have their toes' strips touching them.
- `NOTBOX`/`NOTBOTH` leave out the faces all in them, whatever took them: Coco's hands in her race cart, her shoes on her dolphin,
  Cortex's trousers on his shark.
- `SKIPBOX`/`SKIPBOTH` leave out the strips mostly in them: Tiny's legs and tail on his dino, where its own back's faces are within
  his legs' box.
- `.skip`, a list of strip numbers ended by -1 after the map's last field, leaves those strips out: where the hero's and the prop's
  strips are too mixed for boxes (Kong's legs and feet about his dino's neck and arms; most of Dingodile's and Rilla Roo's).

**Where it stands (2026-11-22):** every hero is a template: Crash by his own tables, and Coco, Cortex, Brio, Tiny, Koala Kong,
Dingodile and Rilla Roo each by eight maps (pogo, car, tank, race cart, fish, mallet, dino, keg), each looked at prop by prop in
`prop_view.py`, the props their own (Tiny's purple cart and orca, Coco's pink dolphin and raptor, Cortex's shark ...), with none of
their heroes left on them: Coco's pogo has its handlebar, Tiny's, Kong's and Rilla Roo's mallets their handles, Dingodile's pogo its
whole rocket, and the dinos their arms. What differs between them, all in the maps:

- **A jetpack**: Cortex's and Brio's pogo models are them and their jetpacks; the game draws the hover board under them from its
  jets. Their maps' prop is the jetpack, its faces behind their backs (`FBOX`, z from 25). The game draws the jets (pogo.c, `PostMovePOGO`) for a pack whose pogo template is theirs, in any hero's place
  (`extra_hero_looks`), at the point on its frame where theirs are (0x200): a template's model carries its frames' points, carried
  as its prop is (`MadeModel.points`), and the game finds a pack's own where its base's frame has none (`extra_hero_points`).
- **No hands**: Coco's and Brio's race carts have only their heads, necks (and Brio's small hands): a hand marker takes the prop's
  corners too, so the pack's hands go where theirs would be.
- **Another mesh**: the keg is in the second or third mesh of some heroes' models (`mesh1`: Coco's 3, Brio's 3, Kong's 2, Rilla's 2;
  Tiny's, Cortex's and Dingodile's models have one).
- **The other hand**: Cortex and Brio carry the keg on the right, and Brio his mallet (`carry` 2).
- **A thin prop**: one too small to fit a frame to (fewer than 8 corners) takes the model's own frame.

**On foot, the podium and the polar bear** (2026-11-21, later):

- **On foot**, a pack that says its template (`"template"` in hero.json, Crash too; the tool's window always writes it) stands and
  moves as that hero does in the crate games: its BREATHE, HIT, SKATE, SLIDE and WIN (`PackFootMoves`) followed from that hero's
  crate2 model (`FootKind`, at the pack's own size, its feet on the floor), each at the pack's subframes. A clip `foot/MOVE` of its own
  takes one's place; its plain clips (the tool's standard moves) are its other moves on foot (RUN, JUMP, ATTACK ...), and a stand-in
  that would send a followed move to another is left out. A pack that doesn't say one (Bobby's, from before) keeps its own moves.
  Crash has a foot map like the others (`FOOT(1, ...)`): his tables never had on foot.
- **The podium** is made from its model on foot (its WIN, its rest, HIT as it loses), so it's its template's win.
- **The polar bear**: another hero's template follows that hero's polar2 model (`PolarKind`, its LIGHT on a second, charred mesh as
  ride_make's has it); Crash's is still `ride_make` on his bear. The bear is the same bear in every hero's model, and its rider's
  strips run into it, so it's taken face by face (`bear_cut`): all three corners in its box (`POLAR`: ±90 across, below its back;
  every bear's body is 83 either side) and the colour of its fur, the texel at the face's middle times its corners' colours. Its fur
  is warm and greyish: not bluer than its red or green, not greener than its red, its red at most 0.3 over its green, its channels
  close. Black is the bear's (its nose, eyes and soles) only below its back and drawn as they are, untextured or in an image its pale
  fur uses too; a rider's shoes are black as well. Then its holes, where its rider covered it, are filled as Crash's are
  (`hm_fill_make`, ride_make's fill for his): the same rounded body, kept under the bear's own faces too (`under`: dropped only
  where one is just inside it, else a slit opens across its back by its rump), fitted to the bear's box as his is to his, and lit as much
  darker as its own colours are (Brio's bear is dark). Seen alone from four sides (`tools/scripts/hpv_bear.py` on a `--dump-hero`
  folder), all seven bears are whole, with none of their riders left on them (2026-11-21).

### The cache

A made hero's models of every kind are kept in the data folder's `herocache/`, a file a hero (`platform/herocache.c`), so a start
reads them instead of making them (0.66 s for 50, against 3.8 s). A file's name is a hash of all a make reads: the pack's files
(`mods_hero_hash`), the archive's table as the disc has it (heroes are made before a mod's files go in, `mods_apply_files`), and the
program's version and commit; a file has a checksum, and one that's wrong or cut short is made again and written anew. The files of
another build are deleted as one starts, so there's one build's worth: about 11 MB a hero. A build with changes not committed
(its commit "+" in the log's first line) keeps none, so a change to a make is never hidden by an old file; `CRASHBASH_HERO_CACHE=1`
turns it on there, to test it (`0` off anywhere). `FORMAT` in it goes up for a change to what a make makes that the commit
can't show. The hero tool's `--dump-hero` always makes, as only a make gives each frame's pose. A hero from the cache logs
`hero packs: ID made, from the cache`, and the same `bonus heroes: ID is made` as one made.

## Online

A pack's hero plays online where every machine has the same pack (`platform/net.c`; PORT.md, Online play). Packs are files, so
they're compared, not sent: `mods_hero_hash` hashes a hero's id and every file of its folder, by name and bytes, added up so the
order a folder or zip lists them in doesn't matter. A joiner's ask (T_JOIN) carries the hashes of the heroes of the mods it has on;
the host's start (T_START) carries those of its own that every machine has, up to 50, in its order (there's no switch: a hero mod
that's on puts its heroes in the select, `extra_heroes_on`, and online only those every machine has count, so all agree). Every machine then makes only those (`mods_heroes_only`; `mods_apply_online`), in the same slots, so the same cards
are in the select and the computer picks the same. A pack a machine lacks just isn't played, and the host's log says why
(`bobby isn't played: machine 2 hasn't its pack, or has another`). A game's record (`--net-record`) names its packs by hash
(`hero ...`), and `--replay` needs them in a mod that's on.

The hero tool's export of the same model differs between Windows and Linux in a few float bits (each system's maths library), so
packs are shared as their files: the same files match whatever made them.

What they change of the game's state is the same on every machine: its whole numbers from hero.json, and models, sounds and their
sizes made by the same program from the same files and the same game data. `playtest.mjs online --heroes` plays a Battle with
Bobby as player 1 on two machines, from the command line and from the launcher, one where the joiner hasn't him, and the record
played again; all four match step for step. And with 12 packs (Bobby and 11 copies, `many_packs`), the host scrolls the
row to its end, each machine making the packs as they come into it, and the games stay the same.

**A restart keeps them.** An online game starts the game again from its beginning (`platform_restart`), which puts the game's data
back as it was at the start (`overlays_restart`). The packs' slots, `HeroDefs`, what's made of them and their pictures' caches
(`packheroes.c`, `bonusheroes.c`, `extraheroes.c`) are between `OVL_KEEP` and `OVL_HERE` (`ovlsection.h`): ordinary data, not
put back, as they point to memory that's freed and made again when the packs change. A slot whose hero changes forgets its pictures
(`extra_hero_forget_pictures`).

## Bobby, the example

`port/mods/bobby/` is made by the hero tool, as anyone's hero is:

```bash
build/herotool/windows-clang/herotool import port/mods/bobby-model.glb --id bobby --name BOBBY --mod-name Bobby     --author "Crash Bash PC" --markers port/mods/bobby-model.glb.markers.json --out port/mods/bobby --height 540 --face-head 0.26 --adjust port/mods/bobby-adjust.json
```

He's the user's dog, a long-haired black-and-tan miniature dachshund, stood up as a cartoon hero. His model is the user's own, made
from photos of him (`port/mods/bobby-model.glb`, beside the markers, as a folder there would be a mod of its own): 1365 triangles,
the two smallest of its first export's 1367 taken out at the user's word, one texture, no rig, so the markers
(`bobby-model.glb.markers.json`) place his skeleton, ears, jaw and tail too, and `arm_raise` keeps his short arms from going into his big
head. The photos aren't in the repo. Its command says no template (no `--based-on`): his pack never has, so on foot he plays his own
moves; made again so, the pack is the one in the repo byte for byte.

His ears flop on the pogo stick (the user's word, 2026-11-23: "can you make bobbys ear flop up and down when he is jumping on the
pogo stick?"): `bobby-adjust.json`, moves adjusted as the animation tools make them (`--adjust`; the tool shows them on its Pogo
Painter page's timeline, Left ear 1 and the rest, to change there). In each of the pogo's moves that bounces (BREATHE, the bounce
round and round; JUMP; WIN; TAZING's little hops), keyed to it by his hips' height each frame (its pose dump): each ear's upper bone
lifted out and up in the air, up to 45 to 50 degrees at the top (a turn about z, the left ear's less than 0 and the right's more),
and pressed down a little as he lands and pushes off; its lower bone half as much a frame later, so it flops. Each key `blend`s into
the next. DAZED has none. And in every other game's jumps too (the user's word, the same day: "need it for all games jumping
animations too"), found by how far each move lifts his hips: on foot his own JUMP (a crouch, in the air from 18 to 51 of its 73
frames, down at 54) and WIN (a hop each 30 frames), whose lower bones lag two frames, as a frame there is half a game's; Dragon Drop's
dino's RUN (its gallop), SLIDE and WIN; Keg Kaboom's JUMP, WIN, HIT (thrown up and down) and MEDIUM (the walk with the keg, a little
each step); Mallet Mash's MEDIUM and HIT; and the falls, Crash Dash's and Splash Dash's FALL, and the dolphin's leap, Splash Dash's
WIN. 704 keys in all (PACK_MAX_ADJUSTS 1024, 256 till then), the polar bear, Ballistix and the tank none: made by the game, those
three and the pogo are as they were, and making him still takes about a second.

His ears (2026-11-22, the user's word: "his ears are not wired up correctly i cant move them"): their markers ran down the back of
his head, behind the flaps and short of their ends, so most of each long flap went with his head and its lower half with his chest.
Now each ear's two bones run down the middle of its flap, from its root on his head to its end beside his cheek, and the tool counts an
ear as wide as a head (`Wide`, rig.c: a flap is wide, its corners far from its bone), so each flap goes with its own ear, the top half
with the first bone and the lower half with the second.
Then still "his ears are attached to his shoulders": a corner goes with the two bones nearest it over the surface, smoothed, and for
most of an ear's that second was his chest (an arm's for some), so as his arms or chest moved the flaps' ends went with them. Now what
hangs off a hero (each ear, the jaw, the tail; `Hanging`, rig.c) goes only with its own bones and the one it hangs from (the head,
the hips for a tail), and nothing else with them but that one, where they join.
Then "look at the ear": turned in the tool, the left ear pulled a fin of faces down to his shoulder. The tool now keeps each bone's
nearest places in one patch, and that was the fix. A Blender script (bobby_ears.py, in git history) also cut the ear faces' corners
shared with his body free, taking as ear every face most of whose corners went with an ear's bones, but that wasn't the fault, and it
made holes (the user's word, 2026-11-22: "in his top right arm he has holes in his mesh"; 47 open edges against the model's own 11, his
collar tag and the corners of his mouth). Joined by edges, each ear is one piece of 68 faces that meets his body only at its root by his
head; the 3 faces on his left shoulder and 2 and 2 on his right that the cut took with the ears lie on his shoulders and touch only his
body. Cut loose from it (2 mm apart, weighted apart), they opened from it as his arms and ears moved. So his model is the one from before
the cut again (4ff65709^): with the patches, no shoulder corner goes with an ear's bones, nor is any face stretched by an ear below its
root (the pack from before the cut, by the old weights, had 18). The tool keeps each bone's nearest places in one patch (in each piece
of a model only its biggest patch; the rest go with whatever's nearest over the surface), so a shoulder's place nearer an ear's bone
isn't the ear's, nor an ear's end nearer the shoulder the shoulder's. Turned hard now, his ear moves and nothing of his body does.

## The hero tool

`herotool/` at the repo's top, its own CMake project (C, SDL3, cgltf), sharing the game's pack reader (`port/platform/heropack.c`),
so a pack it writes is one the game reads. It makes anyone's model a hero:

```bash
cd herotool && cmake --preset windows-clang -DCMAKE_PREFIX_PATH=<SDL3's install> && cmake --build --preset windows-clang
build/herotool/windows-clang/herotool import MODEL.glb --id ID --markers MARKERS.json --out FOLDER [--name NAME] [--based-on HERO]
                                       [--height N] [--face-head SHARE] [--author NAME] [--adjust ADJUST.json]
```

Without `--markers`, a model whose rig the tool doesn't know gets its markers guessed, as the window does (`kit_guess_markers`).
A model whose corners are all at one place in a texture (flat-coloured swatches, each corner at 0, 0) takes the texels at its
corners into the atlas (`covered` in `src/atlas.c`): it had come out all black.

**The window**: `herotool` with no arguments, or a model alone (`herotool MODEL.glb`), opens it (`src/gui.cpp`, Dear ImGui on
SDL3's renderer, the model drawn by a little software renderer of its own). On Windows it's a window program, with no console
window (the user's word, 2026-11-23: "when it opens a command window opens with it can that not happen?"): started from a terminal
with its output going nowhere it writes there (`src/winconsole.c`), and sent to a file or a pipe its output goes there as before;
and it starts the game (making the preview, Preview in) in the background (`start_game`), so a game built with a console opens none
either, its end seen but not what it said at it (a make that fails says so without it). Its icon is its own (the user's word, 2026-11-23: "can you give the tool exe a logo"): drawn by `herotool/icon.ps1`, no game art, the game's rounded square (port/release/icons.ps1) in the tool's periwinkle with a hero's figure in white and a coral spark, `src/herotool.ico` built in by `src/herotool.rc`, Explorer's, the taskbar's and its window's (SDL takes a program's first icon). It's as big as its screen wants (`ui_scale`, the user's
word, 2026-11-22: far too small on a high resolution screen), on the screen the mouse is on: its display scale, or its height against
an 800-line screen's if that's more (1.25 on a 1080-line screen), in quarters; its font made at that size, its style's sizes, the
window and its pictures with it, and again as it's moved to another screen. Ctrl and + or - make it a tenth bigger or smaller, a
share of the screen's kept for next time (zoom.txt in its own folder), Ctrl and 0 sets it back (`HEROTOOL_SCALE=S` for a test; not
said on its screens, the user's word, 2026-11-22). With no model it starts on its **start screen** (2026-11-22, the user's word):
**Create a new hero** (Browse, the system's file chooser, or a `.glb` dropped on it; no path to type), with **What the model needs**
under it (the game's limits: a binary glTF 2.0 with its textures PNGs inside it, 8 at most, 1365 triangles and 4096 vertices,
standing and facing +Z, rigged with Mixamo, VRM, Blender or Unity names or not rigged, its textures sharing 256 x 256 texels), or
**Edit a hero**, a list of every hero in the tool's own folder and the game's mods folder's unzipped mods (`heroes/<id>/hero.json`), one
row a hero (the tool's copy opened if it has one), each saying whether it's **In the game** or **Not in the game**, and with its picture: its card's
top, else its face as the tool last made it (its model on foot from `preview-made/ID_foot.hpv` in the tool's folder, the top of it as
its face share says), else its first letter (`found_picture`), and a trash (the user's word, 2026-11-23: "a trash icon on your heros so
you can delete them fully"): asked first, it deletes the hero's folder (`heroes/ID`) in each place it is, the tool's and the game's, each
mod too if nothing but its mod.json is left in it (another hero of the mod's, or anything else, stays), and what the tool kept of it (its preview's models, the folder they're
made from, its card's photo; `delete_hero`; `HEROTOOL_DELETE=ID` does it for a test, `HEROTOOL_ASK_DELETE=ID` asks). The trash is red as
the mouse is on it, as is the question's Delete, and the question is the hero's name and the full path going, no more (the user's
word, 2026-11-23: "just put the full path its going to delete remove the words keep it simple"): its whole mod's folder when the hero's
all there is in it (`mod_goes`), else the hero's (MOD/heroes/ID), with backslashes throughout on Windows.
Beside the trash, a folder (the user's word, 2026-11-23: "add a folder icon next to the edit a hero that lets you open the local
files for that hero"): it opens the hero's folder, the copy it opens (the tool's own if it has one, else the game's: MOD/heroes/ID),
in the system's file manager (`open_folder`: on Windows Explorer started with its path, as SDL_OpenURL's ShellExecute from the
tool said a folder that's there wasn't, "Location is not available" (the user's, 2026-11-23); elsewhere SDL_OpenURL with a file://
address), its tooltip that folder alone. `HEROTOOL_DRAG` clicks on the start screen too, and `HEROTOOL_NO_OPEN=1` says
what would open without opening it, for a test.
`HEROTOOL_HOVER=X,Y` holds the mouse there, for a test of what a hover shows. A new hero
(a model browsed for or dropped on the start screen; `new_hero`) keeps nothing of the last one's (its card, sounds, changes and their
history, own moves, what the games made of it) and asks first **Who is it based on?** (the user's word, 2026-11-23: "When you import a
new hero you need to first choose who to use as a template / based on"; `base_chooser`): the eight, each with how tall it stands (the
game's `PackTemplateHeight`: Crash 452, Coco 627, Cortex 440, Brio 606, Tiny 724, Koala Kong 666, Dingodile 697, Rilla Roo 733) and a
bar beside the others; its pick its base and its height ("the model should be resized to that hero"), then its **Hero Setup**
("when you first import you should land on" it; `HEROTOOL_NEW=MODEL.glb` and `HEROTOOL_BASE=HERO` for a test). Editing one opens the pack's
own `hero.glb` (rigged on the standard skeleton, its moves its clips, so anyone's shared pack can be changed without its first
model) and takes its name, height, who it's based on (its template, else whose place it takes) and face from hero.json, the mod's author from mod.json, and its
card and sounds from its files; **Save** writes it back into that mod. `< Start screen` goes back to it (`HEROTOOL_LOAD=ID`
loads a hero, for a test). Drop a `.glb` on it (or a `.png` for its card, a `.wav`
for the sound job picked, a markers `.json`). Its front and side views show the model at rest with its markers, to drag onto its
joints (its left's mirror its right's, a bone's end is the next one's start, and its weights are worked out again on letting go);
the third plays the move picked, turning. A model with no markers beside it (`MODEL.glb.markers.json`, read if it's there; the tool
writes nothing beside a model: the user's word, 2026-11-23, "I think it should just be all self contained") starts from a guess (`kit_guess_markers`: a standing humanoid's proportions in its box, arms out if it's as wide as a
T-pose; Jaw, Ears and Tail add theirs). A rigged model's bones are its own, its joints its rig's (Joints shows them; one moved, the
tool weights it to the joints instead, its own clips kept as its rig still maps them, `export_pack`; no markers file in a pack's folder). Then its name, height, who it's based on, card,
sounds and the mod's author, and **Save** (the mod's name is the hero's: the user's word, 2026-11-22, "The mod name should always be
the same as the custom hero name") writes the mod, all of it, into the tool's own heroes folder, their source: `heroes/` beside the tool (`heroes_home`; the user's word,
2026-11-23: "There is 2. One where the source of the mod is. One where the output of this tool ends up" and "The source for the hero mod
should be in a folder next to the tool not in app data. So when the game and tool is next cut the tool ships alongside the exe. It will
also ship with Bobby and not the frog"): `MOD/mod.json` and `MOD/heroes/ID/`, MOD the mod it was opened from's name, else its id. If
it can't be made there, it's `heroes/` in the tool's folder for the user's settings (AppData's on Windows, where it had been: those
were moved beside the tool, that folder kept as `heroes.old`), as a test's is (`HEROTOOL_PREF`; `HEROTOOL_BESIDE=1` beside it all the
same). The tool's other things (its previews, photos, the strip's toggle) stay in that settings folder. A release has the tool in a
folder of its own beside the program, `herotool/`, with Bobby in its `heroes/` and nowhere else: the game's `mods/` is empty, so Bobby
goes in the game only by the tool's Add to game (`package.mjs`; the user's word, 2026-11-24: "the hero tool be moved into its own folder
with the bobby ... remove bobby from the mods folder so that someone would have to go into the tool to add him"). The launcher's HERO
TOOL looks for `herotool/herotool.exe`, then `herotool.exe` beside the program (`mods.c`, `hero_tool_path`), and the tool run on its own
takes the game and its `mods` one folder up when the game isn't beside it. A build has Bobby beside its tool, once
(`port/cmake/copy_if_missing.cmake`: not again over a Bobby the tool has saved), and not in its `mods/` either. Nor does Android
put him in its mods folder any more (it did once, from the APK, till 2026-11-24, the user's word): with no tool there, his mod is
copied over from a PC as any hero's is. The welcome page's foot shows both folders, **Your heroes** (beside the tool) and **The game's mods** (Add
to game's; another can be typed), each with a button that opens it.
**Add to game** (the user's word, 2026-11-23: Save keeps it in the tool, a button installs it), greyed out till it's saved as it is
("the add to game button should be greyed out until saved"; `saved_in_tool`: only a Save marks it saved, not the copy the games make
its preview from, which had shown All saved), puts its saved hero's folder in the
game's mods folder, the output (MOD/heroes/ID in place of what was there, kept aside till the new one's in; the mod's mod.json if it's new there;
another hero of the mod's stays), and asks the game to switch the mod on: `crashbash --add-hero MOD` (port/main.c) turns it on in the
player's own settings (wherever folders.ini has them) and quits; a hero mod that's on puts its heroes in the select (there's no switch
of their own). A hero only in the game, opened and saved, is copied into the tool's folder. `HEROTOOL_ADD=1` adds the hero open, for a
test (with `CRASHBASH_USER_FOLDER` the game's settings a test's own). Checked in scratch folders: a new hero added (its mod in the
tool's folder and the game's, `mod=on` in the game's settings, nothing beside its model), a hero only in the game added back (the tool's
copy made, the game's replaced), and one deleted from both. Or **Preview in GAME** saves and starts the game too, straight into the game picked (no launcher: `--no-launcher` with
`--mode`; the user's word, 2026-11-22, "open the mini game directly rather than needing the user to click play"), from the tool's own copy (it needn't be added to the game), with it as player 1
and the computer playing everyone (the game's TESTING demo). `HEROTOOL_SHOT=FILE.png`
saves a picture of it and closes it, and `HEROTOOL_EXPORT=FOLDER` exports as it opens, for tests.

**Its pictures** are drawn by the tool itself, on the processor (`draw`, `draw_made`), so drawing them is kept down (the user's
word, 2026-11-22: "it lags abit"; a frame was 54 ms, 31 of them the model's three views drawn on every page and 22 the game's
picture): a picture is drawn only while its page shows it, and again only when what it's drawn from has changed (`drawn_same`: the
view's turn, tilt, zoom and size, and the frame's vertices; `MadeGen` counts the game's models read in), so a still picture costs
nothing and a playing move a picture a frame of the game's (30 a second). A triangle is filled row by row across only what it
covers, its corners' shares added as it goes (`fill_tri`), and a picture in bands of rows on as many threads as the machine has, to 8
(`in_bands`; each band's pixels its own, in the same order, so the picture's the same). A move's fit to the picture is found once.
Now (on a 16-thread machine, its pictures at 2.2 times): a game's page still 0.3 ms a frame, playing 3.8, every game at a glance 7,
the model's page 4.6. `HEROTOOL_PROFILE=1` prints a frame's parts every 60 frames, and `HEROTOOL_PREF=FOLDER/` keeps a test's
previews and zoom in a folder of its own (not the open tool's).

**The editor** (2026-11-22, the user's word: one window, simple; Graphite's layout since, The look below): a **top bar** (back to the
heroes, the hero's name, **All games at a glance** on a grid button beside it, a status pill: All saved, Not saved yet, Preview out of
date or Making..., then undo, redo, sounds on or off, **Preview in GAME** with an arrow to pick the game (a game's page opened picks its own: Crate Crush on foot, unless Ring Ding's
picked, Polar Push 18, Pogo Painter 10, Ballistix 14, Tank Wars 6, Crash Dash 23, Splash Dash 25, Mallet Mash 29, Dragon Drop 28, Keg
Kaboom 30, the podium 43; the user's word, 2026-11-22, "preview in x should changed based on what is open"), and **Save**), the **strip** of
games under it (**Hero Setup** first, then each game as a chip with the hero in it, a still of its first animation; the page shown
periwinkle and lifted), and the page. The chevron beside All games hides the strip for more room (the user's word, 2026-11-22: "add a
button to hide the top bar as a toggle"), a menu named for the page shown in its place to go to another; kept for next time
(`strip.txt` in the tool's folder; `HEROTOOL_NOSTRIP=1` hides it for a test). **Hero Setup** (the user's word, 2026-11-23: "the your hero page should be renamed") is the model's own page: its picture the page's whole height, three views all at once (the user's word, 2026-11-23: "the joints and
preview should all show at the same time"): **Front** and **Side** big ("the front and side should be much bigger") with the dots to
place on its joints (for any model: "That should always be available"; `HEROTOOL_JOINTS=2` as if a dot were moved, with
`HEROTOOL_SAVE_TO` saved), and **Preview**, the tool's own moves on it, small at the side ("the preview should not be in the main
focus but of to the side and smaller"), its move and Play under it, under **Mirror** and **Grid** in the top right corner (as a
game's page has its own there: "the mirror button needs to be in the joint window like the animation window does"); the legend of the
dots' colours small in its bottom left ("the legend should be smaller and in the bottom left corner"). Each view's its own size
(`View`'s w and h, `vw`/`vh`). **Grid** ("It needs a toggable grid"), on to start, lines behind the dots each step of a round size near
a tenth of its height, through its middle (x 0 front, z 0 side) and up from its feet, those two brighter. Its joints have their own
**undo and redo** ("the joint tool needs undo and redo"): the top bar's, Ctrl+Z and Ctrl+Y (Ctrl+Shift+Z) on Hero Setup, a step for
each dot moved, Guess joints, Jaw, Ears or Tail on or off (`joint_snapshot`), the rig's own weights back if it was rigged
then; checked: the left elbow dragged, then undone, both elbows back where the model's markers file has them (`HEROTOOL_UNDO=1` after a
test drag). **Guess joints** asks first ("the Guess joints option is destructive so needs to be a confirmation": Keep mine or Guess;
`HEROTOOL_ASK_GUESS=1`). The joints' views zoom with the wheel about the mouse ("i should also be able to zoom in when
moving the joints"), move with the right button, and go back with a right double-click or Home, both alike up and down, so a joint's
at one height in each; the dots stay in their view. **Mirror** ("the mirror does not always work") places the other side's joint
across the hips (the body's middle; across x 0 it was off for a model not built about it), and what joins it with it: only its one
dot had moved, so its arm or leg came apart. A joint moved takes only the one joint it is with it: a bone's end and the start of the
bone that carries on from it (`kit_carries_on`, the rig's own rule: the hips' end and the spine's, the chest's and the neck's), never
a bone branching off there; before, every bone starting within half its height went, so the spine took the thighs and the neck the
shoulders (the user's word, 2026-11-23: "when i move the spine node on the hero setup it turns into thigh _r. nek also turns into
upperarm_r"). And the dot taken is the nearest, a bone's own before another's end on it (the spine's, not the hips' end). Each dot is called by its
joint (the user's word, 2026-11-23: "Name dots by joint", "a knee is not a shin"; `joint_name`): a bone's start the joint it turns at
(pelvis, waist, chest, neck, head; shoulder, elbow, wrist; hip, knee, ankle; jaw; an ear's base and middle; the tail's base, middle and
end), its end the start of the bone carrying on from it, named the same (the thigh's end and the shin's start both the knee), or its
tip (fingertips, toes, top of head, chin, ear tip, tail tip); left or right as the hero's own. Its tooltip and its undo step ("Moved
left knee") say so (`HEROTOOL_JOINT_NAMES=1` prints them all). Several move at once (the
user's word, 2026-11-23: "if i click and drag i should be able to move many of the bones at the same time. For example the side view
its hard to move all of the arm stuff one by one"): dragging on nothing draws a box and picks the dots in it (in the side view both
sides' at once, one over the other), Ctrl- or Shift-click picks one more or lets it go (and a box with them adds to those picked), the
picked ringed white; dragging one of them moves them all as far as the mouse goes, each with the one joint it is, and with Mirror its
other side's too unless that's picked itself (one step of the undo). Esc lets go of them. Checked: the arm boxed in the side view and
its elbow dragged, shoulder, elbow and hand of both arms moved alike, the chest and neck not (`HEROTOOL_DRAG2`, a second test drag
after the first). A right click (not a drag: that moves the view) on them opens their menu (a dot not picked taken alone first):
**Snap** (Straighten first, renamed at the user's word, 2026-11-23: "rename straighten to snap"; "select nodes right click and be able to straighten", then "did not work for the spine.
maybe the straighten can snap to the closes grid line") puts the picked on one line of the grid in the view clicked: up and down if
they're spread more that way (a spine: the front view's x or the side view's z made the nearest line's to their middle), else across
(an arm held out: their height the nearest line's); the grid's lines (`grid_step`, through x 0 and z 0 and up from its feet) while it's
shown, else their middle (`joints_to_grid`, two or more picked). Each with the one joint it is and Mirror's other side (`joint_put`), a
step of the undo. It had put them between the two farthest apart, which in the front view, the tail's and jaw's dots on the spine's
line and taken in its box, could be the tail's tip: that's **Line up between the ends** now, for a line that's neither (an arm held
down and out; `joints_straighten`, three or more). **Let go of them**. Checked: the spine boxed in the side view and straightened, hips,
spine, chest, neck and head all at z 0.05, the line nearest their middle, the shoulder and tail not moved; and the left arm lined up
between its ends in the front view, its elbow and hand on the line from its shoulder to its hand's end, the right arm the mirror
(`HEROTOOL_STRAIGHTEN=VIEW`, or `line`, after a test drag). The views take a click only when the mouse is over them, not over their
menu: a click on its Snap (then Straighten) had also let go of those picked and begun a box in the view under it, before the menu saw them, so it
did nothing (the user's word, 2026-11-23: "its not working on the body. the nodes never move", on a frog of theirs). Checked through
the menu itself on a copy of it: its body boxed in the side view, right-clicked and Snap clicked, hips to head on one line
(`HEROTOOL_DRAG3`, a third test drag, and `HEROTOOL_SHOT_FRAME=N` for the picture after them). Checked: the left elbow dragged, the right one its mirror and the right upper arm's end
with it. `HEROTOOL_MARKERS=BONE` prints where a bone's dot is and every joint after a drag, and `HEROTOOL_DRAG` and `_WHEEL` work
there, for a test. On the right, a column that scrolls, its **Model** (Open, Guess joints, Has: Jaw, Ears, Tail; no Arm lift since
the user's word, 2026-11-23, "remove the arm lift. it does not make sense anymore": it held back only the tool's own moves, never its
template's in the games, and a version that did those too was taken out with it), **Hero** (name,
id, **Height**: as tall as one of the heroes, picked from a menu, or its own, typed or stepped by 10 from 200 to 900, the user's
word, 2026-11-23: "select a height from a selection of the exisiting heros OR set your own", **Based on**: its template and whose
place it takes, one choice: changed, its height goes with it if it was the last one's (a height of its own stays) and every game's
made again at once with their moves, its own animations kept, the user's word, 2026-11-23: "if the base hero is changed like from brio
to tiny (height or moves) it should rebuild them all but not replace any custom animations"; `rebase`, `HEROTOOL_REBASE=HERO` for a
test: the frog from Crash's 452 to Tiny's 724 and Bobby's own 540 kept, a Tank animation of its own kept from Crash to Brio), **Card** and **Sounds** (a WAV for each, played with its button; else its base's; one column there) cards. **Author** is the Hero card's
last row: there's no Mod card (the user's word, 2026-11-23: "remove the whole mod section in the hero setup. move mod author to be under
hero"; the mod's called as the hero is, and its folders are the tool's own and the game's mods folder, as the launcher starts it).
**The card** (the user's word, 2026-11-22: "take a photo and use that. With full move him around rotate etc."): its picture in the
character select and the games' panels, shown in the card's shape (290 x 350, as wide against its height as the select shows a card:
its 56 of 64 columns less a 5% inset each side, by 38 rows each 1.6 times as tall as a column is wide, `PACK_TEXEL_TALL`, measured off
the game: 140 x 152 pixels of a 1280 x 960 window for its 56 x 38, and widescreen keeps it; so a photo isn't stretched. It had been
290 x 400, for 1.83, and came out 14% wider).
**Take a photo** makes the page's picture a camera (`camera_view`): the hero as the game made it on foot, in a frame the card's shape,
dragged to turn and tilt it, right-dragged (or middle) to move it, the wheel to zoom, double-clicked back to the start (close on its
head and chest, a little from its right); its pose any of its animations at any frame. Its pop-ups (Made in ..., Making...) show beside its title, wrapped to fit before its pose menu, not over its controls (the user's word, 2026-11-23: "Fix the pop-up"). **Take photo** draws it twice the card's size
on nothing and halves it (`take_photo`), saved as `photos/ID.png` in the tool's folder and made the card; **Save** puts it in the pack
as `card.png`. Beside the frame, live, is what the game will make of it (the user's word, 2026-11-23: "When you are taking a picture it
should show the preview of what it will look like in game exactly"; `in_game_preview`): **In the character select**, the portrait in
the third row's frame, and **In play, on the panel**, its face there. Both are made by the game's own code from what Take photo would
save (`photo_pixels`): `pack_card_select` and `pack_card_panel` in heropack.c, which extraheroes.c draws with (moved there from it,
the select pixel for pixel as it was), and drawn as the game draws them, sharp texels 1.6 times as tall as wide. On the panel the face is
the top of the card, unsquashed: as many of its rows as are as tall against its width as the face's 24 rows show against its 64
columns (`pack_card_panel`; the user's word, 2026-11-23, "Yes, change it": it had squeezed the whole card into them), on down to the
health bar; and the preview has the bar under it as the game does (measured off the game's with a card of one colour: the face 157 x
104 of a 1280 x 960 window, the bar 127 x 24 at (40, 108) from its top left, green to 120, `#7DFB3E` to `#315310`, then red,
`#BF0000`; and the fruit round (14, 120) over its end, drawn by the tool, as the game's is its art: "add health bar under like it
does in the game"). Or **Browse** for a PNG, or **Clear** for its face drawn from its model by the game (its face share kept as hero.json has
it; the tool no longer sets it). `HEROTOOL_CAMERA=YAW` opens the camera turned so and `HEROTOOL_PHOTO` takes the photo (with
`HEROTOOL_SAVE_TO` and no `HEROTOOL_ADJUST`, saved there), for a test. A bone picked or let go by a click makes no sound (the user's
word: "it gets anoying").
**All games** is a tile for each game: the hero in it on the floor grid, turned as the slider says, what's its own there and whether
it's squeezed in to sit. A game's page is its picture and timeline, and on the right its cards: the game's, Fade, the bone's and
History. The game's card has **Prop from** (that game's
ride or prop and moves from another hero than its template), **Own prop** (Pick a model: a `.glb` of its own in its place, kept with its
moves; then its Size, Move and Turn, in Blender's order and ways as the posing panel's, made in the games again as each is let go, and a
button back to its hero's; `HEROTOOL_PROP=KIND=FILE.glb` for a test) and **Own animations**: only the game's moves (KitGames) that are its own
there, its own copy of its template's (once it's changed: **from Crash**) or its clip (`GAME/MOVE`, a pack loaded to change; one given
up is left out, `KitPack.drop`), each with **Use Crash's**; with none, a line says it has its template's (the user's word,
2026-11-22: "less is more"; a row a move, most of them its template's, said nothing). The tool's own moves (**my MOVE**) aren't
offered: they never line up with a game's; a pack that has one from before still lists it, to give it up, and `HEROTOOL_OWN` still
sets one for a test. A change of prop or move makes the
preview again by itself; other changes show **Update preview**. Its tests' settings: `HEROTOOL_PAGE=N` (-2 the model's, -1 all,
a kind), `HEROTOOL_OWN=GAME/MOVE=MOVE`.

**The preview**: the first time a game's page is open for a model it's made by itself. Making it
exports the hero to the tool's own folder (SDL's pref
path, `CrashBashPC/herotool/previews/ID`, a mods folder of its own for each hero, so only that one is made) and starts the game with `--dump-hero ID FOLDER`: it reads the player's own settings, so it
finds their game data, makes the hero as it does when it loads a pack, writes what it made and ends, in about a second, with no
window. Each kind's model goes to `FOLDER/ID_KIND.hpv` as `made_write` writes it to the archive (`bonusheroes.c`, `made_dump`:
its images in RGBA, its faces, every frame of every move), so what the tool shows is what the game draws: the hero with each game's
ride or prop, any move it has there, turned and slowed at will (`src/preview.c` reads them, `draw_made` draws them textured as the
PS1 does). What the game draws beside the hero's model, the Ballistix car round it and the tank under it, is written too
(`ID_KIND_rideN.hpv`, `bonus_heroes_dump_rides`: a mesh of the game's model placed as that game places it) and drawn with it, still:
the tank as every tank game but Swamp Fox has it, its hull and the turret of the hero it plays like (Crash's and Coco's swirly gun,
Dingodile's and Rilla Roo's flamer, the others' laser). A pack plays like its template in each game (its weight and speeds, the
tank's turret and weapon) unless its kind says `"like"`; one that says no template, as its `prefer`, whichever hero's
number it has (`extra_hero_like`). The previews are dragged with the right mouse button to turn and tilt (as if held: its front goes the way the mouse
does), scrolled to zoom, set back by a right double-click or Home, and show BREATHE first: the same in every view, watched or edited,
the left button left to pick and drag joints (the user's word, 2026-11-22: the buttons swapped between watching and animating).
Under each game in the gallery a choice of **whose ride or prop** it has there: its template's, or another hero's (the pogo stick
or Cortex's jetpack, Tiny's keg ...), written as that kind's `"template"` in hero.json (`--template-in GAME=HERO` from the command
line); picking one makes it again. On foot it's **Animations**, which also has **Its own** (its model's clips, and the
tool's moves on it for the rest): a pack loaded that says no template (Bobby) is so, and is saved as it was, with no template, if
it's based on Crash, else with `"own"` on foot (the user's word, 2026-11-22: the tool saved a template for Bobby, so on foot he
followed Crash's moves). Cortex's and Brio's hover board is the game's jets, drawn in the game, not shown here.
`HEROTOOL_MAKE=KIND` (heropack.c's names: foot, polar, pogo, ...) makes it as the window opens and shows that kind, for tests.

**The command line**: `FOLDER` is a mod: put it in the game's mods folder. What it does, each step for any model (`src/`):

1. **Reads it** (`model.c`), and **refuses** one over the game's limits, 1365 triangles and 4096 vertices, saying how many it has:
   the tool never changes anyone's model (the user's rule, 2026-11-21), so its maker takes out what they choose.
2. **Lays out its texture** (`atlas.c`): every piece of every image (triangles joined by their corners) in one 256 x 256 image, as
   big as they all fit, with a border of its own colours two texels wide, as the game moves each corner to a whole texel; triangles
   with no texture share a white piece, their corners' colours on it. The look's the same; only where the corners are in the
   texture changes.
3. **Fits the standard skeleton**: from **its own rig**, if it has one (`kit_map_rig`), its bones found by their names (Mixamo's
   `mixamorig:LeftArm`, VRM's `leftUpperArm`, Blender's `upper_arm.L`, Unity's and the like; any case, `_`, `.` and spaces
   ignored), its own weights kept, a bone it has that the game hasn't (fingers, twists) giving its weight to the one it hangs from;
   else **from markers** (`rig.c`, `--markers`): a JSON file of where each bone starts, by name (hips, spine, chest, neck,
   head, both arms' upperarm, forearm and hand, both legs' thigh, shin and foot; a jaw, ears and a tail if it has them), with
   `NAME_tip` for a chain's end and `arm_raise`, how many degrees its arms can lift before its paws are in its head (160 if it's left out), for the
   tool's own moves only; nothing in the window sets it. Bobby's is
   `port/mods/bobby-model.glb.markers.json`. The tool's window will let them be dragged onto the model.
4. **Weighs each corner** (`rig.c`): each place on its surface starts with the bone it's nearest (a trunk bone's distance counted
   for less, as a trunk is wide round its bones), and every place goes with the two it's nearest over the surface from those, so an
   ear goes with the ear even hanging beside a chest; smoothed a little, and every copy of a corner at one place (the texture's
   seams) the same, so it doesn't crack as it moves. Only its own side's limbs: a corner of its left half never goes with its right
   arm.
5. **Its own clips** (`kit_clip_pose`), for a rigged model: a clip named as a move (or `foot/` and the name, any case) is that move,
   each standard bone turning in the world as its bone in the model's rig turns from its rest, and the hips moving as its hips do;
   its other clips go in too, by their own names, so a clip named as one of the game's own animations (`MEDIUM`, `KICK`, a kind's
   `ball/BANK`) is the hero's for it. Checked: the first, shapes-built Bobby's ten clips come out as they went in.
6. **Makes the standard moves** (`moves.c`), the ones it has no clip of: BREATHE, RUN, JUMP, ATTACK, WIN, HIT, TAUNT, PICKUP, HOLD_SLOW and HOLD_THROW, a pose
   each 30th of a second. The trunk's bones turn from rest; the limbs are aimed (where each points, from hanging), so a model made
   in a T-pose, hanging or begging moves the same.
7. **Writes the pack** (`write.c`): `heroes/ID/hero.glb` and `hero.json`, and `mod.json`; with `--card CARD.png` its card and
   `--voice JOB=FILE.wav` (as many as it has) its sounds, each checked to be a PNG or WAV the game reads.

Checked: Bobby's model with its markers, and his first, shapes-built model with its bones renamed as Mixamo names them and no
markers, each four of him in Crate Crush.

A model with no markers and no rig starts from the guess (`kit_guess_markers`, above), to drag where they belong.

## Adjusting its moves

The user's word (2026-11-22): "a full animation tool suite so that we can adjust the animation for the hero to fix issues like
clipping". What the game makes of a pack in a game (following its template there, or its own clip) can be changed by hand, a joint
at a time, and the change is kept in its hero.json (`adjust`) and made by the game as it makes the model.

**A change** (`PackAdjust`, heropack.h) is to one bone in one game's move (`"move"`, the model's move as the game made it, the
tool's list; `"*"` every move of that game): at one frame (`"at"`), or held from it to `"until"` (the user's word, 2026-11-22: "if i
make his head realy big i can extend it along the entire animation and that will keep it big"), all of it there and fading to none
over `"spread"` frames each side, or without `"at"` at every frame. How it fades is its `"ease"` (the user's word, 2026-11-22: "the
transion effect should be chooseable"; `PACK_EASE_`, `pack_ease_name`): `smooth` (a cosine, as keys always did, and what one with
none has), `linear`, `slow-start`, `slow-finish`, `sudden` (all of it on its frames, none either side, its spread not counted),
`overshoot` (a little past all of it and back, an ease-out "back"), `bounce` and `wobble` (an ease-out elastic), each by how near
its frames a frame is (`pack_adjust_share`). A key with `"blend": true` flows into its bone's next key in the move instead of
fading out (the user's word, 2026-11-22: blending between keys): over the frames between them less of it as more of that, by its ease
(sudden holds it to that key's frame, overshoot and the rest go past and back), none of it at that key's frame, the two adding up to
all of the change between them; that key then fades in from it, not over its spread (`pack_adjust_share_among`, what the game's
`pack_adjust_pose` and the tool's timeline use). Checked: a head turned 40 degrees at frame 10 blending into -40 at frame 50 is as it
was at frame 30, and the tool's frames and the game's the same exactly. Several at a frame add up. Its `turn` turns the bone and all on it about its joint
(degrees about the hero's own axes as it stands at rest, in the game's: x to its left, y down, z to its back; an axis times its
angle); its `reach` (the game's units, the same axes) moves a hand or foot (a bone named hand... or foot...), its arm or leg bent to
reach it (two-bone, its elbow or knee bent the way it was), the hips (or a root), all of it, or any other bone, it and all on it (an
ear, the tail, the head: the user's word, 2026-11-22, "why cant i move the ears?"; as Blender's G moves a bone that isn't connected,
what joins it to the bone it hangs from stretching); its `scale` (1 as it is, 0.1 to 10; kept as `grow`, the scale less 1) makes the
bone and all on it bigger or smaller along the same axes, about its joint, before its turn (the turn made on the hero's axes:
trunk, turn, size, trunk'). Sizes at a frame multiply, each faded as a turn is. They're made in that order: the hips' reach, each
bone's move, turn and size (those nearest the hips first, a bone moved before it's turned), the hands' and feet's reach. A hand that carries something (the mallet, the keg)
takes it with it, made bigger with it.

**One code for both** (`port/platform/heroadjust.c`, built into the game and the tool): `pack_adjust_pose` makes a pose's changes
(each bone's joint and turn from rest, in the game's axes), and `pack_skin_posed` skins the mesh to it, with the tank's and race
cart's cut. Every way the game poses a pack goes through `pose_finish` (packfollow.c): following its template (`frame_at`), its own
clips in a game (`own_frame`) and on foot (`pack_follow_clip_frame`, packheroes.c's `foot_frame`; on foot it's bound by
`pack_follow_foot_bind` where it follows no template there). The podium is made from its moves on foot, so it has their changes.
Crash's polar bear is the one model it can't change: its rider is sat on the bear by `ride_make`, not posed (another hero's bear,
its prop, can be).

**What the tool makes it from**: with `--dump-hero` the game writes each kind's poses beside its model, `ID_KIND.pose` (HPP1,
`pose_dump_begin`): the skeleton, the mesh as it rests at its size there and each frame's pose before its changes, with the frame's
trunk turn and how it moves with what it rides. The tool's preview is exported without the changes (`Tool.bare`) and makes them
itself on those poses, as the game would, so a change shows as it's made, with no waiting for the game. Checked: the tool's frame
and the game's (from hero.json with the same change) the same to a unit, on the pogo, the tank, the mallet (its carrying hand) and
on foot (an own clip); with a scale (Bobby's head x1.6, x1.3, x1.6 and turned 20 degrees at BREATHE's frame 10, 107 units moved),
an ear moved (his left ear's root 60 out and 40 up) and a hand's reach, the same exactly.

**Its own moves, kept whoever it's based on** (the user's word, 2026-11-22: "if you make a new animation for something ... it will
over ride the template one ... if you change the template that wont overide your custom animation"). A change is made on a move, so a
change made on its template's would land on another hero's move if the template changed. So the first change to a move of its
template's (`bake_move`, gui.cpp) copies that move as the game makes it now (the .pose says which moves are its template's) into a
move of its own: each frame's turns of the standard bones (the game's turns in glTF's axes, each made a turn from the bone it hangs
from), and on foot the hips' move too, written as a clip `KIND/MOVE` (`foot/MOVE`; `KitBaked`, write.c), which the game plays in
place of following (`own_frame`; on foot before its template's). The change is then made on that copy. A template changed after,
for the kind or the whole hero, doesn't change it: its hips go on the new template's, as a clip's do, and it plays over that hero's
length of the move, but its body moves as it was made. For the copy to be the move exactly, a clip's hips come down onto the pegs as a
followed move's do, and what it carries is turned out of its head (`carry_clear`) as when it follows. Checked: a copy is the move it
was made from to the unit (the pogo's BREATHE, from Crash's; on foot, from Cortex's), and on Cortex's pogo the same BREATHE keeps its
body's shape (1% to 2%, any turn or size aside, against 50% for a move still Cortex's).

In the tool a game's **Own animations** lists its own there: **from Crash** (such a copy) or **its clip** (a clip it has, such a copy once
it's saved). Giving one of its own back asks first (**Replace its own animation?**: **Keep mine** or **Use
Crash's**), and takes its changes with it. On foot, where it follows a hero, **Own animations** lists them, each with **Use Crash's**
(asked the same). The timeline's header says whose the move is with a tag beside its name (**Own animation (from Crash)**, mint,
or **Crash's animation**; its tooltip says the rest), and changing **Based on** says how many of its own stay. `HEROTOOL_SAVE_TO=FOLDER` saves after `HEROTOOL_ADJUST`'s change (and after `HEROTOOL_DRAG`'s drag, once it's let go)
(the game having made it again), and `HEROTOOL_ASK=MOVE` picks a move's template's, for tests.

**In the tool**, a game's page is posed from the start: a dot on every bone over the picture (in its part's colour, yellow the body, blue the arms, green
the legs, orange the tail, ears and jaw; squares for the hips, hands and feet: as before Graphite, the user's word, 2026-11-22: "that
worked realy well before"), and **Bones** (top left, or Tab) hides them, the gizmo and the tools for a clean view of the hero
(the user's word, 2026-11-22: "should there be a option to toggle the bone selection?"). A click on an empty part of the picture, or
Esc, lets go of the bone picked, and the bone card says **Click a bone**. The (?) in the picture's bottom left is a card of the keys
and mouse. Click a joint to pick it: on it is a **gizmo**, as Blender's (the
user's word, 2026-11-22: "a proper gizmo tool like blender has so we can rotate, move and scale"), in the hero's own axes as Blender's
are for a character facing -Y: X (coral) to its left, Y (mint) to its back, Z (periwinkle) up (`Way` in `adjust_view`, gui.cpp: the game's y is
down), the panel's values lettered the same. In a column on the picture under **Bones**, **Rotate (R)**, **Move (G)** and **Scale (S)** pick which (the gizmo the same size whatever the view, its
arrows and handles as long as their axis looks, shorter as it points at you and faded nearly end on, each lettered: the user's word,
2026-11-22, "it sort of moves as you tilt the camera"; tilting doesn't change the picture's size, and the bones and gizmo are worked
out from the view the picture was drawn with; a little see-through, so the hero shows through it, and the handle under the mouse or
being dragged solid: the user's word, 2026-11-22, "make it abit more sea-tru"), as do those
keys:
- **Rotate**: a ring about each axis, dragged round to turn it about that axis (a ring seen almost edge on, as far as the mouse goes
  along it, its near side following the mouse); a white ring about the line towards whoever's looking; its middle, dragged, points
  what's on it at the mouse (its end, the joints on it, turned about that line).
- **Move**: an arrow along each axis, dragged along it; its middle, dragged, moves it across the view with the mouse. Any joint moves,
  with all on it; a hand or foot bends its arm or leg to follow, and the hips move all of it.
- **Scale**: a handle along each axis, dragged out to make it bigger that way (in to make it smaller); its middle, dragged right or up,
  bigger all over.

The picture has a **floor grid**, as Blender's (the user's word, 2026-11-22: "a direction grid like blender"; `floor_grid`): on the
game's ground (y 0, or the move's lowest if that's far from it), squares of 50 of the game's units fading out from the middle, its X
line red and its Y line green, drawn where the model doesn't hide it. In its top right corner are **its axes**, as Blender's
(`view_axes`): each axis lettered at its end, plain at the other; clicking one looks from there (the keypad's 1 from its front, 3
from its left side, 7 from above, with Ctrl from the other side; `view_from`), its front at the bottom from above. The picture is
fitted to how tall the model looks from the view's tilt, its middle in the picture's. The right mouse button turns the view (to
straight above or below), so an arrow or ring can be had from any side (the pictures' Turn sliders went: right-drag does it). A change
is made to the key picked if it's the joint's and covers the frame shown, else to a key at the frame shown, fading either side; a bar
picked (every frame: a blue one every move in the game, a green one, from before, its whole move) takes the change, and the joint's
heading says so ("Head, all animations"). Right-click a key for **Apply to all animations** (the keys picked made every move's in the game, a blue bar)
or, on a blue bar, **Apply to this animation only** (held all through the move shown); the user's word, 2026-11-22: All moves as a box was a mode
easily left on, so it's what a key's made into now (`keys_all_moves`; a change to every move makes them all its own). Under the joint's name, its values set
it exactly: **Rotate**, **Move** and **Scale** rows of X, Y and Z, each field tinted its axis's colour as Blender's (`xyz_row`; X tips it
forward, Y leans it to its left, Z turns it to its right; to its left, to its back, up; wider, deeper, taller, 1 as it is: each
field's tooltip says it); **Reset bone**, **Hide** and **Reset animation**, then the history. (Cut, as doing what's done elsewhere, the user's word,
2026-11-22, "less is more": the panel's Frames row, its Mirror button, its Undo and Redo buttons and its list of keys; the timeline,
X-Mirror, Paste mirrored, Ctrl+Z and Ctrl+Y and the history do them.)

**Fitting it into the tank or the race cart** (the user's word, 2026-11-22: the game's own squeeze, a pinch where it sits, "needs to be
done in tool", so people can fit their own heroes however they want). Those two games' pages have **Fit in seat** (`no_fit`, a
kind's `"fit": false`), on by default: the game's tail folded away and legs drawn in to the hatch's width, as before. Off, it's shown and
played as it's posed, and fitted by hand: **Hide** (beside Reset bone; `bone_hide`) makes the bone picked, and all on it, nothing in
every animation of that game, a grey bar in the timeline ("hidden in all animations"); with X-Mirror both sides. It's an ordinary key
underneath, in all animations with Scale 0 (Scale goes down to 0 for it), so undo takes it back; with a hidden bone picked it's
**Show**, which puts it back to Scale 1 (a key that did no more goes). Hiding doesn't make the animations its own as other changes in
all of them do (`own_before_change`): it changes no pose, so they stay its template's. A hidden bone's values are greyed, and the
clipping finder leaves what's hidden out. Which games can fit comes from the game's .pose (its cut flag, the capability), and the
tool's preview follows the switch live.

**The tool's words** (the user's word, 2026-11-22: "clean up terminology across the entire tool. moves does not make much sense"):
an **animation** is what the game plays (BREATHE, RUN ...; the game's code, KitGames and hero.json's "move" still say move), a **bone**
is what's posed (its dot at its joint; **joints** only where the model's page places its dots to rig it), a **key** a change at frames,
**Rotate**, **Move** and **Scale** what the gizmo and the values do (as Blender's: moving is only a bone's sliding), and **Fade** and
**Blend** how a key comes and goes. The history's steps say the same: Rotated, Moved, Scaled, Stretched, Deleted, Pasted, Faded.

The tool says as little as it can (the user's word, 2026-11-22: "its very wordy for a visual tool"): a word or two for a control,
what it does in its tooltip, one (?) (the keys and mouse card), short messages in the picture's top right a moment, under its
buttons (a toast: the status, said once; the user's word, 2026-11-22: "the pop ups should show in the top right of the animation
window"; none for a move made its own, which the timeline's tag says), and no paragraphs; the right's fields leave room for their labels at the window's scale.

**The look: Graphite** (the user's pick, 2026-11-22, from a design canvas of mocks: five warm, soft directions, then Sorbet's layout
in three dark palettes; "graphite"). Neutral charcoal with soft round shapes and two pastels: **coral** (#F59E8B) for what does something
when pressed (Save, Play), **periwinkle** (#A9B8F5) for whatever is picked or on (the game's chip, a toggle, the tool, a bone, a key,
a switch's track: "when things are selected they should change colour"), mint (#9ED8BE) for all's well, lilac (#C3B1EE) for Hide.
Ground #19191B, cards #242427 (the game's card mint-tinted #333A39, Fade sand #3B3937, the bone's periwinkle #343640), raised #2E2E32,
the picture #1E1E21, words #EDEBEF and #BEBBC4. The gizmo's and values' axes are X coral, Y mint, Z periwinkle; the floor grid's lines
faint, its X and Y lines coral and mint. The words are **Fredoka**, a rounded font (SIL Open Font License), which herotool/CMakeLists.txt
fetches from google/fonts at one commit, checked by its hash, and builds into the tool as bytes (its licence beside the tool and in the
release's LICENSE.txt; its variable font's default weight is light, so it's rasterised a little brighter). Buttons are round with a
shadow under them like a key's, lift a little under the mouse and squash when pressed; toggles fade to periwinkle, switches' knobs
slide, the tool's highlight slides to the tool, the history opens and shuts. **Sounds** (src/sound.c, the user's word: "soft audio
cues"): a felt-piano note or two for each action, made as they play (a triangle and a sine an octave under it, a soft start, gone in
half a second, low-passed), through SDL3: a tap, a page, on (two notes up) and off (down), picked, let go, a menu opened, Hide (a
fall) and Show (a rise), play and stop, Save (four notes up), made again, another view, a step up or down, joints guessed (a run). The
speaker in the top bar mutes them (kept in sounds.txt beside the zoom's); a test run (any of HEROTOOL_SHOT, _SAVE_TO, _LIVE) has none.
All of it is gui.cpp's Graphite section (`graphite_style`, `button`, `toggle`, `switch_`, `card`, `icon`'s drawn line icons,
`toast`) and the pages after it (`top_bar`, `games_strip`, `picture_overlays`, `game_page`, `model_page`, `all_games_page`,
`start_screen`).

Under the picture is its **timeline** (the user's word: "a key frame time line below the animation"): play or stop, the key before
and after, the frame, the speed, and a sheet of the move's frames: a ruler (click or drag it to go to a frame) with the frame shown
across it all, and a row for each joint with a change in the move (and the joint picked; clicking a row's name picks it). A change
at a frame is a diamond; one **held** over frames a bar between two diamonds; its fade a band either side; one to the whole move a
green bar, to every move here a blue one. Click a key to pick it and go to it (its joint, its frame and fade). **Several** can be
picked (the user's word, 2026-11-22: "add multi-select for keys in the timeline"; `keys_sel`, `key_sel` the one picked last, the
panel's): Ctrl+click picks one more (or not any more), dragging a box over an empty place in the rows picks those it's over (Ctrl: as
well), Ctrl+A (or right-click an empty place, **Select all**) every key of the move, and clicking an empty place none. Dragging one of
several moves them all as far (none past the move's ends; clicked and let go unmoved, it alone is picked), Delete takes them all away,
the panel's **Fade** fades them all, and right-clicking one of them is for them all (**Fade**, the **Stretch** ones, **Delete**).
The timeline **zooms** (the user's word, 2026-11-22: zoom and snapping): the wheel over it zooms about the mouse (to a quarter of the
move's frames shown), Shift and the wheel (or a sideways wheel) scroll it, Home shows all of it again, a bar under the ruler says
which part is shown, and playing it follows the frame shown. A dragged key (or its end) **snaps** to another key's first or last
frame, or the frame shown as the drag began, the nearest within a few pixels (a line shows where); Ctrl and drag doesn't snap.

**Stretch** (the first of the buttons top right; the user's word, 2026-11-22: "a non stretch toggle so that bones can only move and
not extend or shirnk"), on to start: Move slides a bone with all on it, the one it hangs from getting longer or shorter. Off, moving a
bone that isn't a hand, a foot or the hips (which never stretch: a hand or foot bends its arm or leg to reach, the hips move all) turns
the one it hangs from about its joint instead, so this one's joint goes where it's dragged as near as it can at the same distance (along
an arrow, as far as the mouse went that way; by its middle, towards the mouse): the turn is a key of that one's at the frame, as Rotate
makes, and its history step says "Moved Head, rotating Neck". A bone on the hips (the spine, a thigh, the tail's first) can't move so
(turning the hips would turn the legs too): a message says to rotate it or turn Stretch on. Checked: the head dragged 60 pixels with
it off, the neck turned and every bone's length the same to a tenth (on, the head's bone went from 40.0 to 73.7), and the game's frame
from the saved pack within 1 of the tool's. `HEROTOOL_NOSTRETCH=1` turns it off and `HEROTOOL_LENGTHS=1` prints where the bone picked
is in the window and each bone's length, as it's shown and after each drag, for a test.

**X-Mirror** (beside Turn, Move and Size; the user's word, 2026-11-22: mirror while editing, as Blender's): while it's on, each
change to a joint's key (by its gizmo, its values, its fade or blend, its frames, or dragging it in the timeline) is made to its
other side's key at that frame too, its mirror image (across, and its turns about up and front to back, the other way; its frames,
fade and blend the same), the key made if there's none (`mirror_edit`); the other side's joint is ringed in purple. Checked: a left
ear dragged by its gizmo, its right ear the mirror of it, and the game's frame the same exactly.

**Onion** (beside X-Mirror; the user's word, 2026-11-22: onion skin): ghosts of the frames some apart (its slider, 1 to 15) before
(blue) and after (orange) the one shown, round the move, as the game makes them with the changes, drawn only where they stick out past
the frame shown (over it, they hid the pose): each ghost's own nearest surface found apart (`raster_ghost`) and blended where the
picture has nothing.

**Clipping** (beside Onion; the user's word, 2026-11-22: a clipping finder, what the animation tools are for): the points of it inside
another part, red on the picture, with their count at the frame shown, and a strip under the ruler, redder where more clip (click it
to go there; its tooltip says how many). Each part's core is a capsule from the rest (`clip_prepare`): a bone to the bone on it that
most hangs from it (the chest's to its neck: one to a shoulder reached up under the ears and found them on every frame), an end bone's
on past it, its radius three quarters of the way to its part's nearest third of points, well inside it, so parts that only touch don't
count. A point clips if it's inside a core of a part more than two bones from its own (near ones overlap at their joints), and a held
prop's points inside one more than two from its hand (`clip_points`). Each frame of the move is counted again when its changes (or
its model) change, not while something's dragged (`clip_scan`). On Bobby: BREATHE one point on 2 frames of 121, PICKUP none; TAUNT's
head-dips put his jaw into his chest, and the mallet's ATTACK its handle through the back of his head, both found. Drag a diamond (a held
key by its bar) to move it to other frames. To hold one over more frames or fewer: drag a held key's end, or a picked key's grips
(the white bars either side), or Shift and drag a key the way it's to go. Right-click a key for **Copy**, **Paste**, **Paste
mirrored**, **Fade**, **Stretch to end**, **Stretch to start**, **Stretch to whole animation**, **Single frame** and **Delete** (or press
Delete). A change made at any
frame it's held over is made to it (`adj_key`), so its head made bigger anywhere there is bigger all the way. The fade picked
(**Fade**: its frames, its curve: Smooth, Steady, Slow start, Slow finish, Sudden, Overshoot, Bounce, Wobble, and **Blend**: into
the joint's next key, a blue line to it in the timeline; right-click a key for **Blend into next** too) is the picked
joint's key's there (or a new key's), and right-clicking a key has **Fade** too. Each key's row draws its fade as it is, how much of
it there is each frame (a bounce's bumps, an overshoot's rise past it).

**As it plays** the panel keeps to the key picked (`panel_key`): stopped, it's the picked joint's key at the frame shown (and that's
the one picked); playing, it's the one picked whatever frame's shown, so its fade (or its values) can be changed as it plays and seen
at once (the user's word, 2026-11-22: changing the fade as it played went to another key or none, as the frame shown moved on).
Clicking a key as it plays picks it and leaves it playing (moving a key wants it stopped). With none of that joint's picked, the
panel says to click one; a value changed then stops it and makes a key at the frame shown. `HEROTOOL_PLAY=1` plays it, for a test.

**Copy and paste** (the user's word, 2026-11-22: "add keyframe copy and paste in the timeline"): Ctrl+C (or right-click, **Copy**)
copies the keys picked (else the picked joint's at the frame shown); Ctrl+V pastes them at the frame shown (the first there, the rest
as far after it as they were), each with its change, its fade and the frames it's held over: copied from one joint, onto the joint
picked; from several, each onto its own (mirrored, each onto its other side: a left ear's keys made the right ear's in one go). Ctrl+Shift+V pastes them mirrored, each its other side's way (as X-Mirror makes it: across, and its
turns about up and front to back, the other way). Right-click an empty place in a joint's row for **Paste here** (or **Paste
mirrored**) at that frame, or a key for **Paste** over it. A key there already (at that frame, or to the whole move) is replaced; a
key to the whole move or every move here pastes as that (`key_copy`, `key_paste`).

**The undo history** (the user's word, 2026-11-22: "add undo history for keyframe moves in the timeline"): every change is a step
with a name, as Blender's: "Turned Head", "Made Head bigger or smaller", "Moved Head's key to frames 32 to 82", "Held Head's key from
frame 10 to 66", "Took away Head's key", "Mirrored ...", "Reset ..." (a drag's step said again as it goes, `adj_step_says`). The
panel's **History** lists them, oldest first (its bar only its name: the last step isn't said on it), the one it's at lit and those undone greyed; clicking one goes back (or on) to just
after it (`adj_go`). Up to 300 steps. Keys: Space plays, the arrows step a frame, R, G and S pick the gizmo, Delete takes the key
picked away, Ctrl+C and Ctrl+V copy and paste a key (Ctrl+Shift+V mirrored), Ctrl+Z, Ctrl+Y (or Ctrl+Shift+Z). Up to 256 changes a
hero.

Its tests' settings: `HEROTOOL_ADJUST=BONE@FRAME` (or `@FROM-TO`, held) adjusts the page shown once it's made, that bone picked there
(and `HEROTOOL_SHOW_FRAME=N` shows that frame after; `HEROTOOL_MOVE=NAME` watches that move; `HEROTOOL_ONION=STEP` onion skin; `HEROTOOL_CLIPPING=1` the clipping finder, each move's clipping printed; `HEROTOOL_XMIRROR=1` turns X-Mirror on, the test's change mirrored; `HEROTOOL_ALLMOVES=1` puts the test's key in all moves (2: and back); `HEROTOOL_ADJUST_FADE=EASE,N` its fade, hero.json's name, over N frames;
`HEROTOOL_PASTE=FRAME[,1[,BONE]]` copies it and pastes it at FRAME, mirrored with 1, onto BONE; then `HEROTOOL_SELECT_ALL=1`
picks every key of the move and `HEROTOOL_PASTE2=FRAME[,1]` copies and pastes those);
`HEROTOOL_ADJUST_TURN` / `_REACH` / `_SCALE=X,Y,Z` changes it; `HEROTOOL_GIZMO=N` picks the gizmo (0 turn, 1 move, 2 size);
`HEROTOOL_DRAG=X0,Y0,X1,Y1[,1[,1]]` drags the mouse in the window (the right button with the second 1; Shift with the first, down the frame before the press and up the frame after, as
ImGui holds a press queued after a key's change for the next frame; the window's pixels, as `HEROTOOL_SHOT`'s picture's), and keeps
it there after, the real mouse left out (ImGui's SDL backend gives the real one's place while the window has the focus);
`HEROTOOL_WHEEL=X,Y,N` turns the wheel N notches at (X, Y) once it's adjusting, the mouse kept there; `HEROTOOL_LIVE=FILE` writes the frame shown as the tool made it (s16 x, y, z a vertex), and FILE.txt its move and frame, to set
beside the game's. Run one test tool at a time, or each with its own `HEROTOOL_PREF`: each has the game make its models into its
folder.
