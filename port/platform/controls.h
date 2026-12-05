/* The game's buttons, and what plays them: a key each on the keyboard, and a button each on a controller, the same for every
 * controller (controls.c). The settings keep them, sdl.c reads them, and the launcher's CONTROLS page changes them. */
#ifndef CONTROLS_H
#define CONTROLS_H

enum {
    CONTROL_CROSS,
    CONTROL_CIRCLE,
    CONTROL_SQUARE,
    CONTROL_TRIANGLE,
    CONTROL_START,
    CONTROL_SELECT,
    CONTROL_L1,
    CONTROL_R1,
    CONTROL_L2,
    CONTROL_R2,
    CONTROL_UP,
    CONTROL_DOWN,
    CONTROL_LEFT,
    CONTROL_RIGHT,
    NUM_CONTROLS
};

/* A controller's buttons are SDL's (SDL_GamepadButton), and its triggers, pulled past halfway, these */
#define BUTTON_LEFT_TRIGGER 100
#define BUTTON_RIGHT_TRIGGER 101
/* Keys are SDL's scancodes. Escape is no control's: it keeps a key as it was, on the CONTROLS page */
#define KEY_ESCAPE 41 /* SDL_SCANCODE_ESCAPE */
/* A key's place can hold a mouse button instead (the user's ask, 2026-11-18): KEY_MOUSE + SDL's button, 1 the left, 2 the middle, 3 the
   right, 4 and 5 the side ones */
#define KEY_MOUSE 0x1000
#define KEY_IS_MOUSE(k) ((k) > KEY_MOUSE && (k) <= KEY_MOUSE + 5)

const char *control_name(int control); /* as the menus say it: CROSS, L1, UP */
int control_bit(int control);          /* its PAD_ bit (platform.h) */

/* A stick's position as the game has it, 0 to 255 on each axis with 128 the middle, from SDL's (-32768 to 32767), with the player's
   deadzone: how far out, in percent, the stick has to go before the game takes it for a direction (0: the game's own). And for the
   build's tests (--check-sticks): 0 if a deadzone's edge isn't where it should be at every angle. */
#define STICK_DEADZONE_MOST 60
void controls_stick(int x, int y, int deadzone, unsigned char out[2]);
int controls_check_sticks(void);

void controls_default_keys(int keys[NUM_CONTROLS]);
void controls_default_buttons(int buttons[NUM_CONTROLS]);
/* control gets code, and the control that had code gets control's old one, so every control keeps one of its own */
void controls_bind(int binds[NUM_CONTROLS], int control, int code);

/* The settings file's names (SDL's own, so they read back whatever the keyboard), and the menu's, in the game's letters */
const char *controls_key_id(int key);
int controls_key_from_id(const char *id);
const char *controls_button_id(int button);
int controls_button_from_id(const char *id);
const char *controls_key_label(int key);
const char *controls_button_label(int button); /* by the first controller plugged in: A, CROSS, L1, LB... */
const char *control_file_id(int control);     /* cross, l1, up: key_cross and pad_cross in the settings file */

/* The key or controller button pressed since this was last asked, or -1 (sdl.c), for a page waiting for one */
int host_key_pressed_any(void);
/* Esc pressed since last asked, while the launcher was open (platform/launcher.cpp: it quits) */
int host_esc_pressed(void);
int host_button_pressed_any(void);
int host_mouse_pressed_any(void); /* KEY_MOUSE + the button */
/* Whether a menu has the mouse this step (menumouse.c, and the launcher's): a click there chooses, so a mouse button that plays a
   control doesn't play it there. A game's menu takes only the left and right clicks, which it uses (the middle and side buttons
   still play theirs: a player's report, 2026-11-21); the launcher takes them all. */
#define MOUSE_MENU_GAME 1
#define MOUSE_MENU_LAUNCHER 2
void host_mouse_for_menus(int on);
/* The controls a mouse button plays (their PAD_ bits), 1 the left: for a game's menu to play them where its click chooses nothing */
int host_mouse_controls(int button);
/* Whether the player's on a controller, not the keyboard: the last press was a controller's (the CONTROLS page shows its buttons) */
int host_using_gamepad(void);

#endif
