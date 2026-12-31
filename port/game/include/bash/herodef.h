#ifndef BASH_HERODEF_H
#define BASH_HERODEF_H

/* An extra hero (PC only): how it plays (extraheroes.c), and how it's made into Crash Bash's models, sounds and picture (its make,
 * with bash/heromake.h's help). Each is a hero pack's, its def filled in from the pack as the mods are read (main/packheroes.c,
 * docs/HERO_PACKS.md). Ripper Roo and Pinstripe, made from the Crash Bandicoot disc, were the first (docs/EXTRA_HEROES.md). */

#include "common.h"
#include "bash/herolist.h"

/* The kinds of model a hero has, one for each kind the games' own heroes have: on foot (Crate Crush, and the games that have no model of
 * their own for it), riding a polar bear (Polar Push), bouncing on a pogo stick (Pogo), sat in a car (Ballistix, the game drawing the
 * car round it), stood in a tank's hatch (Tank, the game drawing the tank round it), sat in a race cart (Crash Dash's tracks but
 * the water's, the cart in its model), riding a fish (Splash Dash, Crash Dash's water track, the fish in its model), with a mallet (the
 * mallet game, the mallet in its model), riding a dino (the gem game, the dino in its model), and with a keg (the kegs game, the keg in
 * its model). Each loads where the games load their heroes' of that kind; a kind it has no model of, it plays as on foot. */
enum { KIND_FOOT, KIND_POLAR, KIND_POGO, KIND_BALL, KIND_TANK, KIND_RACE, KIND_SPLASH, KIND_MALLET, KIND_DINO, KIND_KEGS, KIND_WARP, NUM_KINDS };
_Static_assert(NUM_KINDS == HERO_KINDS, "bash/herolist.h's HERO_KINDS and HERO_KIND_EACH go with the kinds");

/* How a stand-in's frames go as its base's animation plays: the same share of the way through (STRETCH), or at the stand-in's own speed,
 * a frame a tick from when the base's started, round and round (LOOP) or once, its last frame then held (ONCE). */
enum { STRETCH, LOOP, ONCE };

/* For its base's animation `from`, its own `to`: a list of names, the first its model has, and a name can have a range of its frames
 * (NAME:first-last). A `from` of "@" and one of the heroes' sequences (extraheroes.c, SeqNames: "@JUMP", "@BA_HOLD_THROW") is for all
 * of that sequence, whatever of its base's frames it shows: STRETCH over the ticks its base's script shows frames for, or at its own
 * speed from when it starts. */
typedef struct {
    const char *from, *to;
    s32 pace;
} Stand;

/* Its sounds. Each original hero's are a block of sound ids of its own, from the one the announcer names it with, 50 apart, and the
 * games play the ones for its moves from the first HERO_SOUNDS of it (docs/EXTRA_HEROES.md has the list; the last of a block is a menu's
 * in one); an extra hero's base's are all its own instead, by offset in the block: VOICE_BASE keeps the base's, and one it has none for
 * (VOICE_NONE, and any offset not listed) is quiet. VOICE_NAME is its own in the announcer's name for it as it wins (UpdateHeroVictory's
 * first): the game has none for it, and the base's would be another hero's; short enough for the announcer's "wins!" after it. */
enum { VOICE_NONE, VOICE_BASE, VOICE_LAUGH, VOICE_YELP, VOICE_JUMP, VOICE_LAND, VOICE_THUD, VOICE_THROW, VOICE_NAME, VOICE_FIRE, NUM_VOICES };
#define HERO_SOUNDS 26
typedef struct {
    s32 offset, voice;
} Voice;

/* How it plays in a kind of game */
typedef struct {
    const Stand *stands;   /* its stand-ins for its base's animations (ended by from NULL); one its model has by the same name is its own */
    const char *otherwise; /* its stand-in for any other */
    s32 keep_lift;         /* of a frame's lift off the ground, the share it's drawn with: 0x1000 all */
    s32 like;              /* the original hero whose weight and speeds it has, 0 for its base's */
    s32 template_hero;     /* the original hero whose model of this kind it follows, its look (a pack's template; 0 Crash's tables) */
    s32 own_prop;          /* it rides something of its own there (a pack's prop_ball.glb, prop_pogo.glb): the game's own car isn't drawn
                            * round it (extra_hero_hides), nor the jets of a template's jetpack under it */
    s32 subframes;         /* its model's frames to each of its game's (blended between): its stand-ins at their own speed play this
                            * many a tick, and a stand-in's range (NAME:first-last) is in its game's frames */
} HeroKind;

/* A sound of its own, as its game has it: PS1 ADPCM (16-byte blocks of 28 samples), played at pitch (0x1000 is 44100 Hz). */
typedef struct {
    const u8 *adpcm;
    s32 bytes;
    u32 pitch;
} HeroSound;

/* What its make makes, all kept in memory: a model and texture set of each kind it has (docs/ASSETS.md; NULL for none), its sounds, and
 * its face from its game if it has one (w x h, red | green << 8 | blue << 16 | alpha << 24: its head the top `card_head` rows). */
typedef struct {
    u8 *tex[NUM_KINDS], *mdl[NUM_KINDS];
    s32 tex_size[NUM_KINDS], mdl_size[NUM_KINDS];
    HeroSound sound[NUM_VOICES];
    const u32 *card;
    s32 card_w, card_h, card_head;
} HeroMade;

typedef struct HeroDef {
    const char *name;    /* in the game's capitals */
    const char *id;      /* for a test run's --extra-hero */
    s32 prefer;          /* the original hero it borrows, if nobody's playing that one */
    HeroKind kinds[NUM_KINDS];
    const Voice *voices; /* ended by offset -1 */
    const char *face;    /* the animation its face on the panel and the select is drawn from (frame 0), if it has no card */
    float face_turn;     /* and how far round it's turned, in degrees */
    /* Makes it into out (a pack's, packheroes.c); 0 if it can't (and out's left empty). */
    s32 (*make)(HeroMade *out);
    float face_head;     /* the share of its model, from the top, that's its head, for a face drawn from it (0: extraheroes.c's FACE_HEAD) */
} HeroDef;

/* The heroes there are (bonusheroes.c), by EXTRA_ number: [0] is none, and a pack's slot with no pack in it NULL. */
extern const HeroDef *HeroDefs[];

#endif
