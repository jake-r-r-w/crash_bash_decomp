# The remaster: its check, and the plan to polish it

2026-12-31, after the user's report: a lot of artefacts and flashing, and animations that look bad. This is what a check of the
whole remaster found, the work it leaves in packages, and how several sessions can take a package each at the same time.
How the remaster works is [REMASTER.md](REMASTER.md); this file is its faults.

## How it was checked

Every earlier check of the remaster was a still, taken with `--turbo` at 30 pictures a second. The user plays at 120 with vsync,
where three pictures in four are drawn between two of the game's frames, and none of those had ever been looked at. Most of what
flashes is only in them.

`node port/tests/remasterqa.mjs` plays a scene at 60 pictures a second and keeps 64 pictures of consecutive vblanks, once with
the remaster and once with the game's own look at the same vblanks, and scores both. The game's own look is the measure, as it
has explosions and fast things too.

| Score | What it is |
|---|---|
| flash | Blocks of the picture (8 x 8 pixels) that change for one or two pictures and come back, in 1/10000 of the picture, a picture: a thing drawn in the wrong place for a picture. |
| strobe | The share of the picture that goes back and forth from each picture to the next. |
| held | The share of what moves that only moves on every other picture: a thing the pictures between leave where it was. |

A scene fails when the remaster flashes more than twice what the game does (and by more than 3), strobes over half a percent
more, or holds ten points more. The numbers only say where to look: each scene has sheets of its biggest flashes, the remaster
beside the game's, and they were looked at.

- **84 scenes**: 61 arenas (33 levels, 28 of them with a crystal arena), four warp rooms, the credits, the titles, the podium
  and 16 cutscenes (of which 106 is the same pictures as 104 and 109 as 107 over the frames kept: 82 different ones).
- **The pictures are the same every run**, to within a block or two of the picture. The remaster's wind, water and fires' flicker went by the clock, and a shot takes a
  third of a second, so in the first captures they ran 18 times too fast and every leafy, wet or torch-lit scene looked far worse
  than it is. A test run now counts pictures instead (`CRASHBASH_GFX_CLOCK=N`, N a second; the tool sets it). Any shot of the
  remaster in motion needs it.
- **Heroes close up**: `remasterqa.mjs follow SCENE` follows each hero for four seconds, the remaster's row over the game's
  (`CRASHBASH_REMASTER_WHERE=FILE` writes where each hero is on the picture, a line a frame, and
  `CRASHBASH_REMASTER_POSELOG=FILE` how each was posed: `cap/SCENE_follow_r/pose-N.txt`, REMASTER.md, Falls, fists and tails).
- **By eye**: sub agents went through every scene's sheets and stills against the game's, the recorded moves of all eight heroes
  (`CRASHBASH_REMASTER_MOVES`), and the drawing code for what can go wrong between frames. Their findings are below by kind; the
  five worst of each were looked at again before they went in.
- **Not checked**: played by hand; Linux and Android (the remaster is Windows only for now); speed (Speed, below).

## What was found

28 of the 84 scenes failed. One cause was half of them, and it is fixed: 14 fail now.

| Scene | Flash, remaster / game | With the first fix |
|---|---|---|
| Oxide Ride | 220.4 / 0.0 | 0.3 |
| Ring Ding | 129.7 / 7.1 | 7.9 |
| El Pogo Loco | 82.6 / 6.0 | 10.2 |
| The first cutscene | 55.0 / 5.7 | 55.0 |
| Toxic Dash | 38.6 / 3.0 | 3.0 |
| Jungle Fox | 36.8 / 5.5 | 6.0 |
| Ring Ding, crystal | 34.9 / 4.9 | 6.8 |
| Melt Panic | 30.6 / 14.8 | 30.6 |
| Pogo Padlock | 28.7 / 10.2 | 13.9 |
| Mallet Mash, crystal | 28.1 / 4.1 | 5.3 |

Every scene's numbers are in `port/tests/remasterqa-baseline.json`, with the first fix in.

### Flashing and stutter

1. **Every copy of a prop had one record of where it was** (fixed, F1). A line's model the game draws for several of its objects
   in a frame (balloons, a floor's bonus panels, asteroids, mushrooms, barrels, pickups) kept one record of last frame's places
   for them all. The first drawn was moved from where the last had been, so it stood halfway to another copy in every picture
   between two frames, and the others weren't moved at all. This was the jumping in 14 scenes.
2. **Scenery near a moving camera stood out of place between frames** (fixed, F2). A point in a picture between two frames was
   put on the straight line across the screen from where it was to where it is. That is only its line through the world if it
   keeps its distance: for one that comes nearer or goes further, the more the nearer the eye it is, the point halfway across
   the screen at halfway between the two depths is somewhere else. So in every picture between two frames, near scenery a
   camera went by bulged out of place by up to a quarter of its move, and was back on the frame's own picture. On the picture
   that hardly showed; to the sun it did: in the first cutscene a slab off the picture's edge put half the room in shadow for
   two pictures of every three (its frames are three pictures long), which was the room going bright and dim. A point is now on
   its line through the view (`between`, gfx.c). The first cutscene went from 56.9 to 23.4, and it was also warp room 4's
   held scenery (13.7% to 0), Sky Balls' shadows going faint at once (8.8 to 1.6), Keg Kaboom's crystal arena (15.0 to 2.6)
   and the third cutscene (3.0 to 1.0): 3 of the 84 scenes fail now, none is worse.
   The three faults first suspected (the world's light off for a frame whose camera distance changed, a cut judged a corner at a
   time, the sun's box sized in steps) were none of it, and no scene's sheets show them.
   **Left:** the first cutscene still scores 23.4 against the game's 5.7, and no picture of it is wrong: its brightness is
   steady, every picture moves as far as the last, and the score is the same without the light pass, the bloom or the wind, and
   with smaller copies of the textures to sample (tried, a test's switch, not kept). Its camera sweeps fast over the remaster's
   finer, higher-contrast surfaces, which move 2.5 times what the game's do from picture to picture, so more blocks of fine
   pattern change and come back. It stays in the baseline as failing: the measure's, not a fault found.
3. **Fires stepped at the game's 30 frames a second** (fixed, F3, but for warp room 4). A flame was a new picture each game
   frame and stood still between: the warp rooms' torches were a quarter of what moves there, and Keg Kaboom's crystal arena
   has a fire the size of a third of the picture. Snow, embers, dust and fireflies weren't moved between frames either, and a
   fire's record was its props line's, one for every copy. Now the last frame's flame fades out as the new one comes up over
   the pictures between, the cards and the motes are moved from where they were, and the records are by the game's object.
   Fires were also the remaster's worst still fault: each a white-yellow blob far bigger than its bowl (Snow Bash's crystal
   arena), and in eight scenes the flames stood beside their bowls, more the nearer the picture's edge. Both had one cause, and
   it wasn't the wide picture's projection: the flame was sized and placed by its piece's box, and a brazier is a dish on an
   arm with feet wider than the dish; and its cards stood upright on the screen, where a post near a wide picture's edge leans
   with the perspective. The bowl is found from the mesh now and the cards stand along the world's up as the picture shows it
   (4:3 and 21:9 looked at). A rocket had a flame and a hero-sized glow whenever it was drawn: it burns only in flight now.
   With this in, 7 of the 84 scenes fail.
   Warp room 4's standing scenery, which this left held at 13.9%, was finding 2's.
   A flame half faded between two pictures blooms a little less than a whole one (the bloom's threshold): left.
4. **Still failing, cause not found** (F4): El Pogo Loco's crystal arena (21.0 / 10.3) and Polar Panic's crystal arena (82% held
   against 54%), and three seen in the sheets: Pogo Padlock's locked tile loses its rim for a frame, Big Bad Fox's mines blink,
   a speed-shoes pickup is drawn a third of its size for a frame. Melt Panic (28.6 / 14.8) and Manic Panic (3.9 / 1.7) are
   under the limit now, Melt Panic only just. Sky Balls and Keg Kaboom's crystal arena were finding 2's.
5. **The game's own animated models, kept and lit again, break** (F5): Toxic Dash's slime monster bursts into spikes for single
   frames, and the pterodactyl in Dante's Dash's crystal arena has bare rods for wings.
6. **Smaller, from the code** (F6): effects' last places are kept by the game's object alone; a sky's by its side of the cube;
   a creature going round a path slides backwards for a picture as it starts again; a turning fruit turns in jerks; faces turned
   away in the new frame are missing from the pictures before it; the wind's sway goes by where a plant is on the picture, so
   plants whip as the camera pans; an arena's light is worked out again only every two degrees the view turns.

### Animations

The heroes follow the game's moves well on foot (walks, jumps, carrying, most knock-downs agree frame for frame). The faults:

1. **Hit, thrown and knocked-down heroes stay upright in play** (A1). Dingodile in Space Bash, Cortex and N. Brio in Drain Bash,
   Koala Kong somersaulting in El Pogo Loco's crystal arena, Dingodile lying flat in Jungle Bash: the game's is doubled over or
   upside down and the remaster's stands. The recorded moves on their own are mostly right, so this is in play. A limb or the
   trunk also snaps for one frame, or swings two or three times as far as the game's (N. Ballism, Tilt Panic, Polar Panic,
   Manic Panic): the pose has hard switches where a hero turns over or lies flat.
   **Done on foot and on the pogo sticks** (2026-12-31; REMASTER.md, Falls, fists and tails): the trunk bends between its
   hips and its chest, the hard switches are gone, Crash's spin and Dingodile's tail swipe (another mesh each, which drew a
   stiff giant) are dealt with. A rider's trunk is still one piece.
2. **Arms** (A2). Cheers and reaches fold at the elbow or raise one arm only: Tiny's cheer on the polar bear and in the hover
   craft, Koala Kong clutching his head, Tiny pointing from the tank. Crash stands in the warp rooms with his arms hanging to
   his knees where the game's has his hands on his hips. **Done**: the palm is put where the game's fist is, not the wrist,
   and hands on foot are loose fists; a straight arm stays straight. Tiny's cheer on the bear and in the craft raises both
   arms, a little bent at the elbow where his shoulders are far wider than the game's.
3. **The floor and tails** (A3). Hands, claws and feet go a few pixels under the floor or hang above it (Tiny's kick lifts him
   20 pixels), and a tail hangs straight down like a plumb line whatever the body does, through the floor when a hero lies down.
   **Done**: a foot's height is its lowest corner's, a tail turns with the hips (or as the game's own does) and lies along the
   floor. Left: a tail's tip or a big hero's toes up to 9% of its height under the floor for a frame or two of a landing.
4. **Mounts and rides** (A4). The mount is another creature, smaller, and the rider keeps the game's seat: Crash and Coco float
   beside a small red fish where the game's has a dolphin, the polar bear cub floats under Tiny, the hatchling drops away at the
   top of a jump. Karts and pods are rigid where the game's squash and stretch. All four dragons in Dragon Drop are the same pale
   egg, so the players' colours are lost. Riders sit on top of Oxide Ride's jet and the saucers, not in them; in all eight ball
   scenes Tiny, Koala Kong and Rilla Roo sit behind their craft with its cockpit empty; in the bear levels the bear is the size
   of a shin, or inside the rider, who squats on the ice.
5. **What heroes hold, and their size** (A5). Cortex has no ray gun (Space Bash, Ring Ding), N. Brio's flask is a white cone, a
   carried rocket sits through the head, and Dingodile is about 60% of the game's height in the Pogo levels.

Every recorded move of the eight heroes was read too, 509 moves in 97 banks: [REMASTER_QA_MOVES.md](REMASTER_QA_MOVES.md) has
each bank's list. What it adds:

- **Most of it is the ride, not the pose.** For Crash, Coco, Cortex and N. Brio, 84 of the 117 riding and driving moves have a
  fault a player would see, against 29 of the 136 others. For the other four, 47 of 52 arm faults are in moves where the hero
  rides, sits in something or is on springs, which reads as if the arms were partly held to the ride's grips (not confirmed).
- **The red shark** under Crash and Coco lies ahead of its rider, is back to front in the idle and turns a little more each
  recorded frame, the same in both heroes' files though the game's frames differ: its heading seems to go by time, not by the
  game's frame. The bony fish under Cortex and N. Brio is right.
- **Rider and mount come apart where the game stretches its one model**: empty air under the rider as a kart sinks (11 to 68
  pixels), a fish goes under (8 to 32) and a dragon bucks while the hatchling stays a ball (20 to 29).
- **Mounts move on their own**: the bear's stance drifts through an idle where the game's stands still, the reared bear hangs 6
  to 18 pixels off the floor, the hatchling bobs out of step with the dragon's hop, the small mount never lands from its hops.
- **Knock-downs**: Rilla Roo stays upright in the air in every one, where the game's is flung flat on its back; Dingodile's are
  upright or sit too tall. Tiny's left arm folds to his face on the bear and in the tank where Koala Kong does the same
  gestures right, so that one is Tiny's arm, not the moves.
  (Since, with A1 to A3: on foot Rilla Roo and Dingodile fall and lie as the game's do. Tiny's fists on the bear were measured:
  in that move the game's own hands are in front of his head, a tenth of his height ahead of it, as the remaster's are; seen
  from the recording's side the game's low-poly arms read as raised.)
- **Tails** are rigid in 21 of the 36 banks of the three heroes with one: Dingodile's a level spike, Rilla Roo's a cone through
  the floor, Tiny's a plumb line. (Since: a tail turns with the hips, or as the game's own tail does, and is lifted to lie along the
  floor; it is still one stiff piece, with no bend along it.)
- **Held things**: N. Brio's box pack isn't drawn, as Cortex's ray gun isn't; the recordings hold no triangles for either.
- **Checked since against these reviews, on foot** (with A1 to A3; measured with the pose log, not read from pictures): N. Brio's
  aim (`4_4`, moves 4 to 7 and 9) is level at his own shoulders, as the game's is at its own. The new model's shoulders are a
  tenth of his height lower than the game's, under a taller head, so his hands are 20 pixels lower with the arm at the same
  angle: the model's shape, not the pose. **Stretch and squash isn't followed** by a hero's own body either (Dingodile drawn out
  to twice his height in `7_7` move 2, Cortex in `3_3` move 3): the pose turns and places bones and never scales them, and it
  is in no package yet. Tiny's kick (`5_5` move 4) has both legs tucked up for a frame as he winds up.

### Looks

1. **Things that decide the game are hard to read or wrong** (L1): Metal Fox's raised blocks are flat squares, so shots bounce
   off walls that aren't drawn; mines are black tanks the size of a player's; the supply helicopter is an upright green box with
   a propeller; Space Bash's pits are flat dark panels; painted tiles in the Pogo levels are close in colour to unpainted ones;
   Drain Bash's crystal arena has a solid red rectangle on its floor; Splash Dash's crystal arena has lost its roller bar.
2. **Pickups and shared props** (L2): the speed shoes are flat dark red lumps in every Pogo level, the rocket doesn't read as a
   rocket, every kind of crate is the same orange in Drain Bash, stone crates are the game's own cubes in Papu Pummel, and the
   ball is faceted in all eight ball scenes.
3. **Skies and the sides of the wide picture** (L3): one flat colour for a sky in a dozen scenes, an arena's ground ending in a
   straight edge against it, black corners (Pogo Padlock, Toxic Dash, Ring Ding, Jungle Fox).
4. **Bystanders and scenery in the way** (L4): figures as big as a hero stand at the arena's edge and read as players (El Pogo
   Loco, Pogo Padlock), props on a track's edge hide karts, and bright or moving scenery sits right behind the HUD in nine
   scenes.
5. **The HUD** (L5): Koala Kong's and Rilla Roo's icons are square portraits with their background still on, in every crystal
   arena; the enlarged icons cover the green part of a health bar (Oxide Ride, the tie breaker); small rendered heads sit over
   the game's pixel font.
6. **Effects** (L6): kart smoke and dust are hard-edged blocks, blasts and hit stars bloom to white and hide what's under them,
   the game's blob shadow is drawn as well as the new cast one, and at a round's end the arena fades to near black or blood red
   while the HUD and the banner hardly dim (Tilt Panic, Polar Panic and Melt Panic's crystal arenas).
7. **The game's own models among the new ones** (L7): 13 scenes keep some (Oxide and his ship, the volcano, tyres and signs,
   El Pogo Loco's road markings without the road).
8. **Stand-ins that don't read as the game's** (L8): Polar for the Bearminator, a lump with eyes for Keg Kaboom's fire creature,
   Papu Pummel's totems as stacks of jagged plates.
9. **The masks and the cutscenes** (L9): Uka Uka's beard is a crumpled tuft of slivers on one edge of his mask in all ten
   cutscenes he is in; Aku Aku's mouth is a broad grin whatever he says, through anger and sorrow, and his mask is two thirds
   of the game's width; a palm trunk stands under Uka Uka's chin, so he reads as a mask on a pole; the temple's floor is flat
   and untiled, and its glyph trim goes flat yellow where lit.
10. **The space behind the warp rooms, titles, credits and podium** (L10): a straight seam down the sky, a blurred backdrop with
    a stair-stepped planet, haze that lifts the blacks (the sky is about 75, 65, 95 where the game's is 12, 2, 18), the game's
    stars not drawn, rocks behind the credits' words, and on the podium a brazier against Coco's leg and a rock that hides the
    fireworks. Crash has one sleepy face for every pose (only eyes and brows move: REMASTER.md, Not yet).

Each scene's own list is [REMASTER_QA_SCENES.md](REMASTER_QA_SCENES.md), 554 lines: a looks package starts from its scenes'
lines there, and from the same look again: `remasterqa.mjs check SCENES` and the sheets it writes.

### Speed

Not measured this time. Known from before: Tilt Panic takes 17.8 s and Splash Dash 16.5 s for what should take 15.0, and Jungle
Bash's night arena is over too, cause unknown (REMASTER.md, The floors). Three game runs at once is this PC's limit, so a timing has
to run alone.

## The packages

One package is one pull request. "Check" is what has to pass before it goes in; every package also runs the gate (below).

### Flashing and stutter

| | Package | Where | Check |
|---|---|---|---|
| F1 | Every copy of a prop has its own record of where it was. **Done.** | `remaster.c` (`trail_for`, `instance_of`) | 28 failing scenes to 14, none worse |
| F2 | Scenes whose camera moves: a point between two frames is on its line through the view. **Done**, but for the first cutscene's score (finding 2). | `gfx.c` (`between`) | 7 failing scenes to 3, none worse; warp rooms 3 and 4 pass |
| F3 | Fires, lamps and motes: moved and changed between frames, a record for each copy, no white blob, the six lights that reach the picture. **Done.** | `remaster.c` (`draw_fire`, `fire_bowl`, `draw_trail`, `draw_lamp`, `draw_motes`, `Fires`), `gfx.c` (`choose_lights`, `gfx_was_colour`) | 14 failing scenes to 7, none worse. Held: warp room 1 30 to 1.5, 2 27.9 to 0.1, 4 25.2 to 13.9 (still fails), Pogo Painter 23.1 to 6.5, its crystal arena 21 to 3.4, Keg Kaboom's 30.8 to 0.1 |
| F4 | The scenes that still flash: find each cause from its sheets. | as found | El Pogo Loco crystal and Polar Panic crystal pass |
| F5 | The game's animated models lit again (slime monster, pterodactyl). | `remaster.c`, `game/main/draw.c` | Toxic Dash and Dante's Dash crystal by eye, 64 pictures |
| F6 | The smaller ones from the code. | `remaster.c`, `creature.c`, `gfx.c` | No scene worse; each by a `strip` of the thing |

### Animations

| | Package | Where | Check |
|---|---|---|---|
| A1 | Hit, thrown and knocked-down poses in play. **Done** (riders' trunks apart). | `pose.c`, `remaster.c` (`draw_new`) | `follow` on the four Bash levels and El Pogo Loco crystal: the remaster's row falls as the game's does |
| A2 | Arms: cheers, reaches, Crash's stance in the warp rooms. **Done.** | `pose.c` | The recorded moves of Tiny and Koala Kong on the bear and in the craft; `follow` on a warp room |
| A3 | Hands, feet and tails against the floor. **Done.** | `pose.c` | The recorded moves: nothing under the line that the game's keeps over it |
| A4 | Mounts and rides: the rider on the mount and in the craft, mounts the game's size that move with the game's, the players' colours. **Done**, but for what's the rider's (REMASTER.md, What the heroes ride and hold, Checked in motion): how the big heroes sit on the bears and in the craft is A2's, and Dingodile's size on his pogo stick A5's. | `remaster.c` (`draw_ride`), `props.c` (rides' lines) | `follow` on Splash Dash, Dragon Drop, Polar Panic, Crashball, Dot Dash crystal, Oxide Ride |
| A5 | What heroes hold, and their size. | `remaster.c` (`draw_worn`), `props.c` | `follow` on Space Bash, Ring Ding, a Pogo level |

### Looks

Nearly all of these are props lines in `props.c`, a level's own block each.

| | Package | Scenes |
|---|---|---|
| L1 | What decides the game: walls, pits, mines, hazards, tile colours. | Metal Fox, Space Bash, Desert Fox, the Pogo levels, Drain Bash crystal, Splash Dash crystal |
| L2 | Pickups and shared props. | Every Pogo level, Drain Bash, Papu Pummel, the ball levels |
| L3 | Skies and the sides of the wide picture. | El Pogo Loco, Pogo Padlock, Space Bash, Swamp Fox, Toxic Dash, Ring Ding, Jungle Fox, Dot Dash crystal, Dante's Dash |
| L4 | Bystanders and scenery in the way or behind the HUD. | El Pogo Loco, Pogo Padlock, Toxic Dash crystal and the nine scenes with scenery behind the HUD |
| L5 | The HUD's icons. | Every crystal arena, Oxide Ride, the tie breaker |
| L6 | Effects: smoke, blasts, hit stars, the second shadow, the fade at a round's end. | Dot Dash, Dante's Dash, Mallet Mash, Keg Kaboom, the tie breaker, the Panic levels' crystal arenas |
| L7 | The game's own models left among the new ones. | The 13 scenes |
| L8 | Stand-ins: the Bearminator, the fire creature, the totems. | Bearminator, Keg Kaboom, Papu Pummel |
| L9 | The masks and the temple: Uka Uka's beard, Aku Aku's mouth and size, the palm, the floor. | The 16 cutscenes |
| L10 | The space backdrop, and scenery against the actors. | Warp rooms 1 to 4, the titles, the credits, the podium |

Check for each: the scene's pair sheet beside the game's, by eye, and the gate.

### What the rest needs first

| | Package | Why |
|---|---|---|
| E1 | The models kept ready go by what each was read from, not by `model.c` as a whole. **Done**: the built-in lines are `props.c`, no part of the reader's sum, so a changed line makes its own model again in about a tenth of a second, and its old one leaves the file. | A change to the reader's source (`model.c`'s code, a new word for a line too) still makes all 1.2 GB again, in every checkout. |
| E2 | A timing of every scene, run alone. | Speed, above. |
| E3 | The docs that are out of date: REMASTER_PLAN.md's table of phases. | |

## Spreading it out

Each package is a session of its own, in its own worktree, on its own branch, ending in a pull request (CONTRIBUTING.md).

1. **A worktree and a build** (a minute):
   ```
   git worktree add scratch/NAME-wt -b NAME main
   cd scratch/NAME-wt/port
   cmake --preset windows-clang -DCMAKE_PREFIX_PATH=C:/Users/jakew/.local/share/retcomm/toolchains/cmake-clang-v1/latest/deps -DBASH_REMASTER=ON
   cmake --build --preset windows-clang --target crashbash -- -j 6
   ```
   A worktree has no `build/` or `assets/` of its own; the tool finds the main checkout's `CRASHBSH.DAT`.
2. **Look first.** `node port/tests/remasterqa.mjs check SCENES` in the worktree, then its sheets in `build/port/remasterqa/out`.
   `strip SCENE X Y W H` is one part of the picture over consecutive vblanks, for how one thing moves; `follow SCENE` is the
   heroes.
3. **The gate**, before the pull request: `node port/tests/remasterqa.mjs check --all` (about 50 minutes, or 30 with `--no-game`
   once the game's own pictures are there from a run before). It fails if any scene is
   worse than `remasterqa-baseline.json` or newly failing. A package that makes scenes better runs `baseline` after and commits
   the file, so the next one is held to the better numbers. A scene may only get worse in the file with the reason in the pull
   request.
4. **Game runs.** At most three copies of the game run on this PC at once, across every checkout: the tool queues for a slot
   (`CRASHBASH_QA_SLOTS`) and the checkouts take turns. Check a package's own scenes while working and run `--all` once.
5. **The models kept ready.** Each checkout has its own copy (`build/port/remasterqa/user`), taken from the player's the first
   time, so a change to the reader's source in one doesn't throw away another's. A changed line in `props.c` costs its own model
   (E1); a change to `model.c` or the rest of the reader's source still costs that checkout a re-make of what its scenes use.
6. **Who touches what.** Two sessions never edit the same function.

   | File | Packages |
   |---|---|
   | `port/remaster/pose.c` | A1, A2, A3: one after another, or one session for the three |
   | `port/remaster/remaster.c` | F2 (`note_projection`), F3 (fires, lamps, motes), F5, F6, A4 (`draw_ride`), A5 (`draw_worn`): different functions, so together |
   | `port/platform/gfx.c` and the shaders | F2 (shadows, cuts), F3 (lights, bloom): together if F3 keeps to the lights |
   | `port/remaster/props.c`, the props lines | L1 to L10, A5: a level's block each; two packages with the same level go one after the other |

7. **Order.** F2 is in, and took three of F4's scenes with it. F4, and the looks packages and A5 beside it, can start now.

A shader change goes in both the HLSL in `gfx.c` and the GLSL in `port/platform/shaders/`. Nothing here may change what the
game computes: `playtest.mjs identical` after any change outside `port/remaster` and the renderer.
