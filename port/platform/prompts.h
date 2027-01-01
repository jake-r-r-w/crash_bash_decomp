/* Button prompts (docs/PORT.md, Button prompts): the game's pictures of the PlayStation's face buttons in its font (\xFC Cross, \xFD
 * Circle, \xFE Triangle, \xFF Square) drawn instead as what plays that button on what player 1 is using, as modern games' prompts
 * are: an Xbox, PlayStation, Nintendo or Steam Deck controller's button, a key, or the mouse's. The pictures are Kenney's Input Prompts
 * (CC0, port/assets/prompts/), built into the program. Only the drawing changes: the game, its text's layout and an online game's state never see it. */
#ifndef PROMPTS_H
#define PROMPTS_H

#include <stdint.h>

/* The setting (settings.h, button_prompts): AUTO follows player 1's last press; the others are always that */
enum {
    PROMPTS_AUTO,
    PROMPTS_ORIGINAL, /* the game's own pictures */
    PROMPTS_XBOX,
    PROMPTS_PLAYSTATION,
    PROMPTS_NINTENDO,
    PROMPTS_STEAMDECK,
    PROMPTS_KEYBOARD,
    NUM_PROMPTS
};

const char *prompts_name(int style); /* as the menu shows it: AUTO, XBOX... */
const char *prompts_id(int style);   /* as the settings file has it: auto, xbox... */
int prompts_from_id(const char *id); /* or -1 */

/* What player 1 last pressed with (sdl.c), for AUTO, and what their controller is */
enum { PROMPT_DEVICE_KEYS, PROMPT_DEVICE_MOUSE, PROMPT_DEVICE_PAD, PROMPT_DEVICE_TOUCH };
int host_prompt_device(void);
int host_pad_prompts(void); /* player 1's controller's kind, PROMPTS_XBOX, _PLAYSTATION, _NINTENDO or _STEAMDECK, or PROMPTS_KEYBOARD with none */

/* What's drawn now, AUTO worked out: PROMPTS_ORIGINAL to PROMPTS_KEYBOARD */
int prompts_showing(void);
/* The launcher's CONTROLS page is where keys are chosen, with the mouse too: there a key's shown, not the mouse's buttons */
void prompts_keys_only(int on);

/* The d-pad's picture, for prompts_art: what moves, as one */
#define PROMPT_DPAD 100

/* A button's picture in place of the font's: a face button (CONTROL_CROSS to CONTROL_TRIANGLE, controls.h), L1 or R1 (CONTROL_L1,
 * CONTROL_R1) or the d-pad (PROMPT_DPAD), for a texture of w x h texels on a
 * picture target_h pixels high: RGBA (0xAABBGGRR, alpha 0 or 255), *art_w x *art_h, kept here, and an id for it that changes when
 * it does. NULL: the game's own. */
const uint32_t *prompts_art(int control, int w, int h, int target_h, int *art_w, int *art_h, uint64_t *id);

/* The launcher's (launcher.cpp): the name of Kenney's picture of what plays a control (a CONTROL_, or PROMPT_DPAD) in a style (AUTO:
   what's showing; ORIGINAL: the PlayStation's), or of a key (an SDL scancode, or a mouse button, controls.h): in buf, or NULL with none.
   And a picture by its name, as he drew it: RGBA (0xAABBGGRR, straight alpha), *w x *h, kept here a while. NULL if there's none */
#include <stddef.h>
const char *prompts_picture_name(int control, int style, char *buf, size_t size);
const char *prompts_key_picture_name(int key, char *buf, size_t size);
const uint32_t *prompts_named(const char *name, int *w, int *h);
/* And the picture the game shows in place of one of Kenney's, where that's a controller's button in the game's own look (CRASHARKI's, made
   from the font's own as it runs): by Kenney's picture's name, RGBA, *w x *h, the font's texels. NULL with none, or before the font's loaded */
const uint32_t *prompts_pixel(const char *kenney, int *w, int *h);

/* A test run (--dump-prompts DIR): the font's own pictures of its buttons as PNGs, which the pixel prompts' patches are made against.
   0 until the font's loaded */
int prompts_dump(const char *dir);

/* A test run (--prompt-sheet FILE): every style's pictures of the face buttons and a few others, and some keys, side by side as a PNG */
int prompts_sheet(const char *path);

#endif
