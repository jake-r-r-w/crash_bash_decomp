/* Where the player's Nitro-Fueled files are (nitrofolder.c; docs/REMASTER.md): remaster/nitro/ in the user's folder, and the folders
 * named in its folders.txt, a path a line, which the launcher's NITRO-FUELED FOLDER row writes. */
#ifndef REMASTER_NITROFOLDER_H
#define REMASTER_NITROFOLDER_H

#include <stddef.h>

#define NITRO_PATH 1024

/* remaster/nitro/ in the user's folder, made with a note in it if it isn't there: the path, with a slash at the end */
const char *nitro_folder(void);
/* folders.txt's words in dir (to be freed with SDL_free), or NULL */
char *nitro_folders_text(const char *dir);
/* The next folder those words name, from *at on (NULL: none), with a slash at the end: 0 when there are no more */
int nitro_next_folder(const char **at, char folder[NITRO_PATH]);

/* What's there: nothing; some of what the remaster reads; or the game's archives and its update's. Looked at once, or every couple of
   seconds while there's nothing */
enum { NITRO_NONE, NITRO_PART, NITRO_ALL };
int nitro_status(void);
/* The archives there as a number, by their names, sizes and dates, from another number: what was made from them is known by it (prepared.c) */
uint64_t nitro_stamp(uint64_t from);
/* The folders with archives in them, a line each, into out */
void nitro_where(char *out, size_t size);

/* Asks the player for a folder, with the system's own chooser, over that SDL window. With none, a test run's, no chooser opens: it's the
   folder nitro_choose_pretend had, as if chosen (--pick-nitro), or nothing */
void nitro_choose(void *window);
void nitro_choose_pretend(const char *path);
/* Once, when one's been picked: 0 none has been; NITRO_TAKEN, it's in folders.txt, first, in place of the one it had of the same kind
   (the game's, or its update's); NITRO_EMPTY, no archives in it, so nothing's changed; or NITRO_UNSAVED, folders.txt couldn't be
   written */
enum { NITRO_TAKEN = 1, NITRO_EMPTY, NITRO_UNSAVED };
int nitro_take(void);

#endif
