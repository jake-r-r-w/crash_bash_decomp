/* CRASHBASH_DESKTOP=N: the window opens on Windows' virtual desktop N (1 is the first), without taking the keyboard, so test runs stay
   off the desktop someone's working on (desktop.c; docs/PORT.md, Running it). The hero tool's window too.
   CRASHBASH_DESKTOP=hidden: on a desktop nobody ever sees, which has no keyboard or mouse (the game's; the tests' own setting). */
#ifndef DESKTOP_H
#define DESKTOP_H
#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

/* SDL_CreateWindow, on the desktop asked for, if one is. */
SDL_Window *desktop_create_window(const char *title, int w, int h, SDL_WindowFlags flags);
/* With CRASHBASH_DESKTOP=hidden, first thing in main: the program run again on a hidden desktop and waited for, then 1 and its exit
   code, which main returns. 0 to carry on: not asked for, this is that copy, or it couldn't be done. */
int desktop_hidden(int *code);
/* If one was asked for: the window mustn't be maximised then, as that activates it, and brings its desktop to the front with it. */
int desktop_chosen(void);

#ifdef __cplusplus
}
#endif
#endif
