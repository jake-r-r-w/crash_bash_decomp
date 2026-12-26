/* A face for a creature of the game's whose own is painted on it (monster.c): Crash Dash's sludge monster */
#ifndef REMASTER_MONSTER_H
#define REMASTER_MONSTER_H

#include "skin.h"

/* The eyes and the mouth into m, where those of the n faces are whose pictures are those two colours (0xRRGGBB, as "like="): moving with
   them. goo: its lids' and lips' colour, 0 to 255. seen: which way the eye that sees it is (a face that's turned away isn't made: its head's
   thin, and it came through the back). m: the last one made here, or empty. 0 if it hasn't got one now (it's sunk) */
int remaster_monster_face(RemasterMesh *m, const SkinFace *faces, int n, uint32_t eyes, uint32_t mouth, const float goo[3], float seconds, const float seen[3]);

#endif
