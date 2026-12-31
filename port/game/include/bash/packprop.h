#ifndef BASH_PACKPROP_H
#define BASH_PACKPROP_H

/* What a hero pack's hero rides or holds of its own (PC only; docs/HERO_PACKS.md, Props of its own): a model beside its hero.glb,
 * prop_KIND.glb, in place of its template's pogo stick, car, cart, fish, mallet, dino or keg. main/packheroes.c reads it and makes its
 * faces, main/packfollow.c fits it to where the template's is and moves it as that moves. */

#include "bash/heromake.h"
#include "../../../platform/heropack.h"

typedef struct {
    PackModel pm;
    MadeFace *faces; /* its triangles, on its own vertices */
    s32 nfaces;
    MadeImage images[MADE_MAX_IMAGES];
    s32 nimages;
    PackProp place;  /* its hero.json's place, turn and size against where it's fitted */
} OwnProp;

/* Whether a kind's prop can be a pack's own: what's part of the hero's model there, and the Ballistix car */
s32 pack_prop_kind(s32 kind);
/* The own props the next pack_follow_all makes its kinds with, by KIND_ (NULL: none, its template's); prop_n vertices each in its
 * model's axes, y down, as clip (-1 its rest) has them at t seconds into it */
void pack_follow_props(OwnProp *const *props);
void pack_prop_pose(const PackModel *pm, s32 clip, float t, V3 *out);

#endif
