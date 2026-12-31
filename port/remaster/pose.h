/* The remaster layer's heroes moved as the game's move (pose.c; docs/REMASTER.md, The heroes move). */
#ifndef REMASTER_POSE_H
#define REMASTER_POSE_H

#include "common.h"
#include "model.h"
#include "bash/herodef.h"
#include "bash/heromake.h"
#include "bash/packtemplate.h"

/* the figures drawn at once that can each be posed: a player's hero (0 to 3), one that's no player's, and each boss */
#define REMASTER_POSE_SLOTS (5 + REMASTER_FIGURES - 8 + 8) /* (the last eight the cutscenes' heroes, who can all be there at once) */
/* the cutscenes' models, whose heroes are finer ones of their own, a few of the same in many banks: DB_CutsceneIntroLogo to DB_CutsceneAkuUkaData */
#define REMASTER_CUTSCENES (-1)
#define remaster_cutscene(bank) ((bank) >= DB_CutsceneIntroLogo && (bank) <= DB_CutsceneAkuUkaData)

typedef struct {
    const float *pos, *normal; /* the model's points and normals as it's posed, in its own axes: nvert * 3 each */
    float k;                   /* how it's fitted to the game's model then: the game's units to one of its own, */
    float mx, mz;              /* the place in it that's over the game's model's middle (its x and z are 0 there), */
    float my, foot;            /* and its floor, with the game's (its y, down) */
} RemasterPosed;

/* A hero's new model (one with a skeleton) posed as the game's hero is this frame: v, the n points of the game's model as it drew
   them (bank: which of the bank's models it is). 0 if it can't be: no skeleton, a model that isn't the hero on foot (only those
   have a map of where their joints are: bash/packtemplate.h), or bones the pose needs that the skeleton hasn't. slot: which hero
   on screen, 0 to REMASTER_POSE_SLOTS - 1, each with its own room. A boss's joints are lists of points instead (pose.c, Bosses).
   1: posed from these points (or, Crash's whirl as he spins, stood in for it). 2: they're another mesh of a hero that's been posed, with no pose to be
   told from them: it's as it last was. */
int remaster_pose(int slot, int hero, int bank, const RemasterMesh *m, const SVECTOR *v, int n, RemasterPosed *out);
/* Where a hero's joints were found on the game's model this frame, as the two ends of each bone between them (up to 10), for CRASHBASH_REMASTER_MOVES
   to show: how many */
int remaster_pose_joints(int hero, int bank, float ends[][2][3]);
/* Which way that slot's model is turned in the view, in radians, before it's posed: its eyes go ahead of a turn */
void remaster_pose_facing(int slot, float facing);
/* How far a driver's steering wheel is turned, in radians to the right, before they're posed: their hands go with it. remaster_steered: where a point of
   the wheel goes for that (way: a direction), in the game's model as it first moves */
void remaster_pose_steer(int slot, float turn);
V3 remaster_steered(int slot, V3 p, int way);

/* A hero's model of that bank where it rides or holds something, taken apart (packtemplate.h), if its new model can be posed as it: NULL
   if not (it's on foot, or can't be read), and the model stays the game's. Worked out the first time it's asked for */
const RideParts *remaster_ride(int hero, int bank);
/* How far what's ridden or held has moved from where its model has it at first, by the model's points now (v, all of them) */
void remaster_ride_moved(const RideParts *r, const SVECTOR *v, Moved *mv);
/* A pogo stick's spring (1), or each of two boots' (2), stretched as the game's is: where its foot was at first, and where that and its top are now; kind 0: it has
   none. remaster_sprung: where a point of what's ridden goes, by those */
typedef struct {
    int kind;
    V3 was[2], foot[2], top[2];
    float high;
} RemasterSprings;
void remaster_ride_springs(const RideParts *r, const SVECTOR *v, const Moved *mv, RemasterSprings *out);
V3 remaster_sprung(const RemasterSprings *sp, const Moved *mv, V3 p);

/* Where what Ripper Roo wears or stands on is now, by his model's points: his pogo stick (1), whose ends are told, foot first, his hat (2) and his bow tie (3) */
typedef struct {
    int pole;
    float ends[2][3];
    Moved move;
} RemasterWorn;
int remaster_worn(int part, const SVECTOR *v, int n, RemasterWorn *out);

#endif
