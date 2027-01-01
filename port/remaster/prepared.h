/* What's read of Nitro-Fueled's files, kept ready to draw (prepared.c; docs/REMASTER.md, Loading): the models, pictures and moves made
 * from them, a file for each group of lines that's read at once (an arena's), in remaster/prepared/ in the user's folder. Making an arena
 * from the archives unpacks 266 MB for 43, in 500 places of a disk: this is read whole in a moment. A file is only used with the
 * archives and the program it was made with, or it's made again. All of it's the models' reader's thread's (model.c). */
#ifndef REMASTER_PREPARED_H
#define REMASTER_PREPARED_H

#include <stddef.h>
#include "havok.h"
#include "model.h"

/* That group's file from here on, till prepared_close: what's kept is added to it then, if anything was. 1 if there was one, made by this
   program from these archives */
int prepared_open(const char *group);
void prepared_close(void);
/* A model kept by that name (its line, and whatever else it's made by), into m; with size bytes of the caller's own beside it.
   0 if there's none */
int prepared_mesh(const char *key, RemasterMesh *m, void *beside, size_t size);
void prepared_mesh_keep(const char *key, const RemasterMesh *m, const void *beside, size_t size);
/* A model that wasn't asked for this time but is still a line's (NULL: none): what isn't asked for or named here since the file was opened
   isn't written again, as it's of a line that has changed or gone */
void prepared_want(const char *key);
/* The same for a picture by itself, and for a creature's move */
int prepared_image(const char *key, RemasterImage *im);
void prepared_image_keep(const char *key, const RemasterImage *im);
int prepared_move(const char *key, RemasterMove *m);
void prepared_move_keep(const char *key, const RemasterMove *m);
/* Each of the model's pictures' sums (RemasterImage.sum) worked out, if it wasn't */
void prepared_mesh_sums(RemasterMesh *m);

#endif
