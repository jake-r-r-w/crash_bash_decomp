/* The game's data made again from the player's disc image, from the launcher (remake.c; docs/PORT.md, Making the data again) */
#ifndef REMAKE_H
#define REMAKE_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Data made again last time (PATH.new) put in the place of PATH, before anything reads it. 1 if there was some */
int remake_take(const char *path);
/* Whether the data's an older version's that couldn't be made again by itself, for the launcher and a refused online join to say */
void remake_set_old(int old);
int remake_is_old(void);
/* A disc image chosen in the system's chooser, or a test's (--pick-disc), then read in the background */
void remake_choose(void *window);
void remake_pretend(const char *image);
/* How far it's got, 0 to 100, or -1 if it isn't at work */
int remake_progress(void);
/* Once as it ends: 1 made (used from the next start), -1 not, and why in problem; 0 till then */
int remake_poll(const char **problem);

#ifdef __cplusplus
}
#endif
#endif
