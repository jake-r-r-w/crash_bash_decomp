# A controller's buttons in the game's own style

By **CRASHARKI**, for this project: an Xbox controller's A, B, X and Y in their colours, the same four in white (a Nintendo's and a
Steam Deck's), LB and RB, L and R, and seven d-pads, drawn as the game's own pictures of the PlayStation's buttons are.

Each is the game's own picture of a button with other colours and another letter, so the pictures themselves aren't here. Each
`.bps` file is a patch from the game's picture to CRASHARKI's ([port/mods/bps.mjs](../../../mods/bps.mjs)): what was changed, with a
checksum of the picture it was made from. The game makes the picture from its own font as it runs
([platform/prompts.c](../../../platform/prompts.c); [docs/PORT.md](../../../../docs/PORT.md), Button prompts).

| Patch | Picture | From the font's |
|---|---|---|
| `a`, `b`, `x`, `y` | A green, B red, X blue, Y yellow | Cross |
| `a_white`, `b_white`, `x_white`, `y_white` | The same letters, white | Cross |
| `lb`, `l` | LB, L | L1 |
| `rb`, `r` | RB, R | R1 |
| `dpad_dark` | A dark cross, white arrows (shown for an Xbox controller) | d-pad |
| `dpad_light` | A light cross, dark arrows (shown for a Nintendo controller and a Steam Deck) | d-pad |
| `dpad_dark_plain`, `dpad_light_plain` | A cross with arrows of its own shade (not shown) | d-pad |
| `dpad_dark_blank`, `dpad_light_blank` | A cross with no arrows (not shown) | d-pad |
| `dpad_light_four` | Four light buttons, as the game's own d-pad is four dark ones (not shown) | d-pad |

To make them again, from the 19 PNGs as CRASHARKI sent them and your own copy of the game:

```
crashbash --data CRASHBSH.DAT --skip-intro --dump-prompts GAME
node port/assets/prompts/pixel/make.mjs GAME ART
```
