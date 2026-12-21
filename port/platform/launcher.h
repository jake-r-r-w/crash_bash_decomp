/* The launcher: the menu the port opens with (docs/PORT.md, The launcher). A window of its own over the game, drawn with Dear ImGui
 * (launcher.cpp), while the game plays its own demo behind it: computer players in an arena, which the VIDEO settings change as they're
 * chosen. PLAY starts the game again from its beginning without it. Its words come from a language file (launchertext.cpp). */
#ifndef LAUNCHER_H
#define LAUNCHER_H

#ifdef __cplusplus
extern "C" {
#endif

/* The renderer's GPU device and window, once it has them (gfx.c): what the launcher draws with, into a picture of this format
   (SDL's) */
void launcher_gpu(void *device, void *window, int format);
/* Each of SDL's events, as the host takes them (sdl.c): the mouse, touches and typing are the launcher's while it's up. */
void launcher_event(const void *sdl_event);
/* Whether it's up: the game sees no pads then (main.c, platform_pad), and plays its demo. */
int launcher_open(void);
/* The game's title has come round with the launcher asked for (game/overlays/titles/settingsmenu.c): it opens, saying why the last
   online game ended if it did. */
void launcher_show(const char *message);
/* Once a step of the game, before it reads its pads (main.c, platform_pad_step): the launcher reads player 1's presses, the keyboard
   and the mouse's clicks, and does what they ask. */
void launcher_step(void);
/* Drawn over the game's picture, into to (width x height), in the command buffer about to be submitted (gfx.c). picture is the
   game's own, picture_w x picture_h, for the preview. */
void launcher_draw(void *command_buffer, void *to, int width, int height, void *picture, int picture_w, int picture_h);

/* A test's pretend mouse (--mouse, sdl.c): x, y in the launcher's own units, 720 high from its top left, as it lays itself out */
void launcher_pretend_mouse(float x, float y, int left, int right, int wheel);

/* The game's side (settingsmenu.c): a sound of the menus', and PLAY. */
void launcher_game_sound(int which);
enum { LAUNCHER_SOUND_MOVE, LAUNCHER_SOUND_PICK, LAUNCHER_SOUND_NO };
void launcher_game_reload_saves(void);
/* The game's own picture of a button, in its font (draw.c): RGBA (0xAABBGGRR), *w x *h, of at most max texels. 0 with none */
int launcher_game_prompt(int control, unsigned int *out, int max, int *w, int *h);

#ifdef __cplusplus
}
#endif

#endif
