/* The remaster layer, a proof of concept (remaster.h; docs/REMASTER.md). The game draws each hero as it always has, and on the
 * way the points of its model go through here: their extent and the matrix that puts them in the view make the frame's snapshot.
 * With the remaster's look on (F3, settings.remaster), the hero's own triangles are left out and its new model is drawn in its place:
 * the same size, standing where its feet are, turned as it's turned, lit by a light of its own. What it hasn't a new model for is the
 * game's own, unchanged. Nothing the game reads is touched, so its fingerprint is the same with the look on or off. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "common.h"
#include "bash/main.h"
#include "bash/engine.h"
#include "bash/modelbank.h"
#include "bash/titles_ovl.h"
#include "bash/heromake.h"
#include "../platform/gfx.h"
#include "../platform/launcher.h"
#include "../platform/platform.h"
#include "../platform/settings.h"
#include <SDL3/SDL_timer.h>
#include "model.h"
#include "nitro.h"
#include "pose.h"
#include "creature.h"
#include "remaster.h"
#include "monster.h"
#include "skin.h"

#define MAX_OBJECTS 512 /* (Space Bash's floor is 64 tiles, each a model of its own) */

static RemasterObject Objects[MAX_OBJECTS];
static int Count;
static RemasterObject *Taking; /* the hero being drawn now, or NULL */
/* Whether the heroes are posed (CRASHBASH_REMASTER_POSE=0: they stand as their models rest, for looking at one) */
static int Posing = 1;
/* and whether the game's own effects are drawn anew (CRASHBASH_REMASTER_EFFECTS=0: they're the game's) */
static int Effecting = 1;
/* The game's own points of each hero drawn this frame (its model's first mesh), for its new model to be posed by (pose.c) */
#define HERO_POINTS 2048
static SVECTOR HeroPoints[REMASTER_POSE_SLOTS][HERO_POINTS];
static int NumHeroPoints[REMASTER_POSE_SLOTS];
static const struct subengine *HeroPointsOf[REMASTER_POSE_SLOTS];
/* The mesh each was last posed from (by its strips, where the game has them), and in which frame; and the mesh it's being given now. A hero posed in a
   frame may be drawn again in it from another mesh, a piece of it or a thing of its move (Dingodile's tail and its rings as he swipes it from his bear):
   that's left to the game (remaster_take_verts). The same mesh again is the hero again (a reflection) */
static const uint8_t *HeroPosedFrom[REMASTER_POSE_SLOTS], *HeroGiven[REMASTER_POSE_SLOTS];
static unsigned HeroPosedIn[REMASTER_POSE_SLOTS];
static int HeroPosedIs[REMASTER_POSE_SLOTS];

/* Which model bank an object of the game's is drawn from, or -1 for none. The game keeps other things in the same place for some
   objects, and in Oxide Ride's fight one that points into the middle of a bank's entry: the subtraction of the two pointers is then
   any number at all (it was written to, and the game crashed) */
static int bank_of(const struct subengine *sub) {
    uintptr_t at = sub != NULL ? (uintptr_t)sub->u6C.dbase : 0, from = (uintptr_t)&HeroModelBank[0];

    if (at < from || at >= (uintptr_t)&HeroModelBank[DB_COUNT] || (at - from) % sizeof(HeroModelBank[0]) != 0) {
        return -1;
    }
    return (int)((at - from) / sizeof(HeroModelBank[0]));
}

static int pose_slot(const RemasterObject *o) {
    if (o->hero >= 1 && o->hero <= 8 && remaster_cutscene(bank_of(o->sub))) {
        return REMASTER_POSE_SLOTS - 9 + o->hero;
    }
    if (o->hero > 8) {
        return 5 + o->hero - 9;
    }
    return o->player >= 0 && o->player < 4 ? o->player : 4;
}
#define HEIGHTS 64
static float Heights[REMASTER_FIGURES + 1][HEIGHTS]; /* each hero's model's height in its last frames: the middle one sizes the new model, so neither a */
static int NumHeights[REMASTER_FIGURES + 1];         /* crouch nor arms up in a jump changes its size */
static int TallestIn = -2;        /* the overlay those are for: a menu's models are another size than a game's */
/* CRASHBASH_REMASTER_SNOOP: each model the game draws, once an overlay, logged with its extent, to find what to swap */
#define SNOOP_MAX 2048
static struct {
    const void *dbase;
    int entity, verts;
    int16_t min[3], max[3];
} Snooped[SNOOP_MAX];
static int NumSnooped, Snooping = -1, SnoopAt = -1, SnoopIn = -2;
/* CRASHBASH_REMASTER_HIDE: models of the bank left out, "BANK:ENTITY,BANK:ENTITY" (ENTITY * for all of a model's), to see in a
   picture which is which */
#define HIDE_MAX 32
static int HideBank[HIDE_MAX], HideEntity[HIDE_MAX], NumHidden = -1, Hiding;
static float Projection[3];    /* the game's projection for the world, as of its last frame (note_projection), for the light on it */
static uint8_t Drawn[DB_COUNT]; /* the bank's models the game drew this frame or the last (a prop's with=) */

/* The light where no arena's pieces are drawn: Jungle Bash's, as the look was made there (an arena's own is its "look" line's,
   model.c) */
static const RemasterLook Plain = { 0, { 0.74f, 0.80f, 0.90f }, { 0.52f, 0.47f, 0.38f }, { 1.55f, 1.5f, 1.35f }, { 0.75f, 0.85f, 0.6f },
                                    { 0.32f, 0.26f, 0.18f }, 60, 45, { 1.5f, 1.15f, 0.65f }, 7000, 11500, 0.5f, { 0.62f, 0.78f, 0.80f },
                                    { 11, 20, 13 }, { 1, 1, 1 }, { 1, 1, 1 } };
static const RemasterLook *Lit = &Plain;

/* Whether an arena's placed pieces can be drawn: once the light is that arena's (it's chosen at a frame's end, from what the
   frame drew). A piece's light is worked out once and kept (baked_piece), and one lit under another arena's sun, in the frame
   its pieces were first read, stayed dark on the faces that sun didn't reach (seen in Snow Bash, read behind the game) */
static int Filler;

void remaster_filler(int on) {
    Filler = on;
}

/* The frame an arena's placed pieces were last drawn in */
static unsigned PlacedAt;
static unsigned frame_now(void);

int remaster_fills_sides(void) {
    return settings()->remaster && !launcher_open() && PlacedAt != 0 && PlacedAt + 1 >= frame_now();
}

int remaster_back_colour(uint32_t *colour) {
    if (!settings()->remaster || Lit == &Plain) {
        return 0;
    }
    *colour = (uint32_t)Lit->clear[0] | (uint32_t)Lit->clear[1] << 8 | (uint32_t)Lit->clear[2] << 16;
    return 1;
}

void remaster_bank_loading(int bank) {
    if (settings()->remaster) {
        remaster_arena_want(bank);
    }
}

static void place_list(int ahead);
static int place_on(double ms);

void remaster_level_loaded(void) {
    double from;
    int bank;

    if (!settings()->remaster || launcher_open()) {
        return;
    }
    from = gfx_now_ms();
    /* (half a minute at most: a big arena's first time, from a slow disk) */
    bank = remaster_arenas_wait(30000);
    gfx_hitch(GFX_HITCH_WAIT, from);
    if (remaster_models_ready()) {
        /* and all of it on the card */
        place_list(0);
        place_on(1e9);
        gfx_art_send();
    }
    /* and the shader that lights it */
    while (!gfx_lit_ready()) {
        SDL_Delay(1);
    }
    if (bank > 0) {
        /* as if it had been drawn already, for the few frames until it is: the level's first picture has its light, and so its
           pieces (look_ready), rather than the game's arena for a frame */
        Drawn[bank] = 4;
    }
}

static int look_ready(int bank) {
    /* (the level select's little scenes, two banks of them, are drawn with the menus' own: the three are one place) */
    const int menus = bank == DB_MainmenuModels || bank == DB_MainmenuArenaModels1 || bank == DB_MainmenuArenaModels2;

    return Lit->bank == remaster_like(bank, NULL) ||
           (menus && (Lit->bank == DB_MainmenuModels || Lit->bank == DB_MainmenuArenaModels1 || Lit->bank == DB_MainmenuArenaModels2));
}

#define TITLES_ENTRY 722 /* the menus' overlay (platform/overlay_list.h) */

/* The model bank's hero models, each its hero_name: the games' and the adventure hub's */
static const uint8_t HeroOfModel[DB_COUNT] = {
    [DB_CharsCrateCrash] = 1,
    [DB_CharsCrateCoco] = 2,
    [DB_CharsCrateCortex] = 3,
    [DB_CharsCrateBrio] = 4,
    [DB_CharsCrateTiny] = 5,
    [DB_CharsCrateKong] = 6,
    [DB_CharsCrateDingo] = 7,
    [DB_CharsCrateRilla] = 8,
    [DB_CharsPogoCrash] = 1,
    [DB_CharsPogoCoco] = 2,
    [DB_CharsPogoCortex] = 3,
    [DB_CharsPogoBrio] = 4,
    [DB_CharsPogoTiny] = 5,
    [DB_CharsPogoDingo] = 7,
    [DB_CharsPogoKong] = 6,
    [DB_CharsPogoRilla] = 8,
    [DB_CharsPolar2Crash] = 1,
    [DB_CharsPolar2Coco] = 2,
    [DB_CharsPolar2Cortex] = 3,
    [DB_CharsPolar2Tiny] = 5,
    [DB_CharsPolar2Dingo] = 7,
    [DB_CharsPolar2Brio] = 4,
    [DB_CharsTankCrash] = 1,
    [DB_CharsTankCoco] = 2,
    [DB_CharsTankCortex] = 3,
    [DB_CharsTankTiny] = 5,
    [DB_CharsTankBrio] = 4,
    [DB_CharsTankDingo] = 7,
    [DB_CharsTankKong] = 6,
    [DB_CharsTankRilla] = 8,
    [DB_CharsMalletCrash] = 1,
    [DB_CharsMalletCoco] = 2,
    [DB_CharsMalletCortex] = 3,
    [DB_CharsMalletBrio] = 4,
    [DB_CharsMalletDingo] = 7,
    [DB_CharsMalletRilla] = 8,
    [DB_CharsMalletTiny] = 5,
    [DB_CharsMalletKong] = 6,
    [DB_CharsKegsCrash] = 1,
    [DB_CharsKegsCoco] = 2,
    [DB_CharsKegsCortex] = 3,
    [DB_CharsKegsTiny] = 5,
    [DB_CharsKegsBrio] = 4,
    [DB_CharsKegsDingo] = 7,
    [DB_CharsKegsKong] = 6,
    [DB_CharsKegsRilla] = 8,
    [DB_CharsBallCrash] = 1,
    [DB_CharsBallCoco] = 2,
    [DB_CharsBallCortex] = 3,
    [DB_CharsBallBrio] = 4,
    [DB_CharsBallDingo] = 7,
    [DB_CharsBallRilla] = 8,
    [DB_CharsBallTiny] = 5,
    [DB_CharsBallKong] = 6,
    [DB_CharsCrate2Crash] = 1,
    [DB_CharsCrate2Coco] = 2,
    [DB_CharsCrate2Cortex] = 3,
    [DB_CharsCrate2Tiny] = 5,
    [DB_CharsCrate2Dingo] = 7,
    [DB_CharsCrate2Brio] = 4,
    [DB_CharsPolar2Kong] = 6,
    [DB_CharsPolar2Rilla] = 8,
    [DB_CharsCrate2Rilla] = 8,
    [DB_CharsCrate2Kong] = 6,
    [DB_CharsPolarCrash] = 1,
    [DB_CharsPolarCoco] = 2,
    [DB_CharsPolarCortex] = 3,
    [DB_CharsPolarTiny] = 5,
    [DB_CharsPolarDingo] = 7,
    [DB_CharsPolarBrio] = 4,
    [DB_CharsPolarRilla] = 8,
    [DB_CharsPolarKong] = 6,
    [DB_CharsRaceCrash] = 1,
    [DB_CharsRaceCortex] = 3,
    [DB_CharsRaceTiny] = 5,
    [DB_CharsRaceDingo] = 7,
    [DB_CharsRaceBrio] = 4,
    [DB_CharsRaceCoco] = 2,
    [DB_CharsRaceRilla] = 8,
    [DB_CharsRaceKong] = 6,
    [DB_CharsSplashCrash] = 1,
    [DB_CharsSplashCortex] = 3,
    [DB_CharsSplashTiny] = 5,
    [DB_CharsSplashDingo] = 7,
    [DB_CharsSplashKong] = 6,
    [DB_CharsSplashBrio] = 4,
    [DB_CharsSplashCoco] = 2,
    [DB_CharsSplashRilla] = 8,
    [DB_CharsDinoCrash] = 1,
    [DB_CharsDinoCortex] = 3,
    [DB_CharsDinoTiny] = 5,
    [DB_CharsDinoDingo] = 7,
    [DB_CharsDinoCoco] = 2,
    [DB_CharsDinoRilla] = 8,
    [DB_CharsDinoBrio] = 4,
    [DB_CharsDinoKong] = 6,
    [DB_CharsWarpCrash] = 1,
    [DB_CharsWarpCoco] = 2,
    [DB_CharsWarpCortex] = 3,
    [DB_CharsWarpBrio] = 4,
    [DB_CharsWarpTiny] = 5,
    [DB_CharsWarpKong] = 6,
    [DB_CharsWarpDingo] = 7,
    [DB_CharsWarpRilla] = 8,
};

/* Those where the hero rides or holds something that's in the same model (Pogo's stick, a tank, the mallet, a keg, a ball's car, a cart,
   a fish, a dino, a bear): left as the game's, until the new models move (the plan's phase 4), as a stiff hero on its own there is no prop and the
   wrong size */
static const uint8_t Rides[DB_COUNT] = {
    [DB_CharsPogoCrash] = 1,
    [DB_CharsPogoCoco] = 1,
    [DB_CharsPogoCortex] = 1,
    [DB_CharsPogoBrio] = 1,
    [DB_CharsPogoTiny] = 1,
    [DB_CharsPogoDingo] = 1,
    [DB_CharsPogoKong] = 1,
    [DB_CharsPogoRilla] = 1,
    [DB_CharsTankCrash] = 1,
    [DB_CharsTankCoco] = 1,
    [DB_CharsTankCortex] = 1,
    [DB_CharsTankTiny] = 1,
    [DB_CharsTankBrio] = 1,
    [DB_CharsTankDingo] = 1,
    [DB_CharsTankKong] = 1,
    [DB_CharsTankRilla] = 1,
    [DB_CharsMalletCrash] = 1,
    [DB_CharsMalletCoco] = 1,
    [DB_CharsMalletCortex] = 1,
    [DB_CharsMalletBrio] = 1,
    [DB_CharsMalletDingo] = 1,
    [DB_CharsMalletRilla] = 1,
    [DB_CharsMalletTiny] = 1,
    [DB_CharsMalletKong] = 1,
    [DB_CharsKegsCrash] = 1,
    [DB_CharsKegsCoco] = 1,
    [DB_CharsKegsCortex] = 1,
    [DB_CharsKegsTiny] = 1,
    [DB_CharsKegsBrio] = 1,
    [DB_CharsKegsDingo] = 1,
    [DB_CharsKegsKong] = 1,
    [DB_CharsKegsRilla] = 1,
    [DB_CharsBallCrash] = 1,
    [DB_CharsBallCoco] = 1,
    [DB_CharsBallCortex] = 1,
    [DB_CharsBallBrio] = 1,
    [DB_CharsBallDingo] = 1,
    [DB_CharsBallRilla] = 1,
    [DB_CharsBallTiny] = 1,
    [DB_CharsBallKong] = 1,
    [DB_CharsRaceCrash] = 1,
    [DB_CharsRaceCortex] = 1,
    [DB_CharsRaceTiny] = 1,
    [DB_CharsRaceDingo] = 1,
    [DB_CharsRaceBrio] = 1,
    [DB_CharsRaceCoco] = 1,
    [DB_CharsRaceRilla] = 1,
    [DB_CharsRaceKong] = 1,
    [DB_CharsSplashCrash] = 1,
    [DB_CharsSplashCortex] = 1,
    [DB_CharsSplashTiny] = 1,
    [DB_CharsSplashDingo] = 1,
    [DB_CharsSplashKong] = 1,
    [DB_CharsSplashBrio] = 1,
    [DB_CharsSplashCoco] = 1,
    [DB_CharsSplashRilla] = 1,
    [DB_CharsDinoCrash] = 1,
    [DB_CharsDinoCortex] = 1,
    [DB_CharsDinoTiny] = 1,
    [DB_CharsDinoDingo] = 1,
    [DB_CharsDinoCoco] = 1,
    [DB_CharsDinoRilla] = 1,
    [DB_CharsDinoBrio] = 1,
    [DB_CharsDinoKong] = 1,
    [DB_CharsPolarCrash] = 1,
    [DB_CharsPolarCoco] = 1,
    [DB_CharsPolarCortex] = 1,
    [DB_CharsPolarTiny] = 1,
    [DB_CharsPolarDingo] = 1,
    [DB_CharsPolarBrio] = 1,
    [DB_CharsPolarKong] = 1,
    [DB_CharsPolarRilla] = 1,
    [DB_CharsPolar2Crash] = 1,
    [DB_CharsPolar2Coco] = 1,
    [DB_CharsPolar2Cortex] = 1,
    [DB_CharsPolar2Tiny] = 1,
    [DB_CharsPolar2Dingo] = 1,
    [DB_CharsPolar2Brio] = 1,
    [DB_CharsPolar2Kong] = 1,
    [DB_CharsPolar2Rilla] = 1,
};

const RemasterObject *remaster_objects(int *count) {
    *count = Count;
    return Objects;
}

/* A model's picture in the renderer's atlas */
/* hero 1 to 8, or a prop's 16 on */
static const GfxTex *picture_of(int hero, int image, const RemasterImage *img) {
    return gfx_texture_art_lit(0x52454D0000000000ULL | (uint64_t)hero << 16 | (uint64_t)image, img->rgba, img->w, img->h, img->w, img->h,
                               img->surface, img->sw, img->sh, img->sum);
}

static const RemasterMesh *mesh_of(const RemasterObject *o) {
    return o->prop >= 0 ? remaster_prop_index(o->prop) : remaster_hero_mesh(o->hero);
}

/* The pictures to be put in the renderer's atlas before they're drawn: a list of them, and how far down it that's got */
static struct {
    struct {
        const RemasterImage *im;
        int hero, image;
    } *of;
    int n, room, at;
} Place;

static void place_mesh(int hero, const RemasterMesh *m) {
    int i;

    for (i = 0; m != NULL && i < m->nimages; i++) {
        if (m->images[i].rgba == NULL) {
            continue;
        }
        if (Place.n == Place.room) {
            void *more = realloc(Place.of, sizeof(*Place.of) * (size_t)(Place.room + 1024));

            if (more == NULL) {
                return;
            }
            Place.of = more;
            Place.room += 1024;
        }
        Place.of[Place.n].im = &m->images[i];
        Place.of[Place.n].hero = hero;
        Place.of[Place.n++].image = i;
    }
}

/* By height, the tallest first, as the atlas is filled in rows */
static int SDLCALL by_height(const void *a, const void *b) {
    const RemasterImage *p = *(const RemasterImage *const *)a, *q = *(const RemasterImage *const *)b;

    return p->h != q->h ? q->h - p->h : p->sum < q->sum ? -1 : p->sum > q->sum;
}

/* The list made: the heroes', what every game shares, and what the level just loaded asked for, or with ahead all that's read. The atlas is emptied first if they'd leave too little of it, so that it isn't in the middle of the level */
static void place_list(int ahead) {
    size_t texels = 0;
    int i;

    Place.n = Place.at = 0;
    for (i = 1; i <= REMASTER_FIGURES; i++) {
        place_mesh(i, remaster_hero_mesh(i));
    }
    for (i = 0; i < remaster_prop_count(); i++) {
        if (ahead || remaster_prop_shared(i) || remaster_prop_fresh(i)) {
            place_mesh(16 + remaster_prop_pictures(i), remaster_prop_index(i));
        }
    }
    SDL_qsort(Place.of, (size_t)Place.n, sizeof(*Place.of), by_height);
    for (i = 0; i < Place.n; i++) {
        /* (one used by many models is there once) */
        if (i == 0 || Place.of[i].im->sum != Place.of[i - 1].im->sum) {
            texels += (size_t)(Place.of[i].im->w + 2) * (size_t)(Place.of[i].im->h + 2);
        }
    }
    gfx_art_room(texels);
}

/* Down the list for so many milliseconds: 1 once it's done */
static int place_on(double ms) {
    double from = gfx_now_ms();

    while (Place.at < Place.n && gfx_now_ms() - from < ms) {
        picture_of(Place.of[Place.at].hero, Place.of[Place.at].image, Place.of[Place.at].im);
        if (++Place.at % 512 == 0 && ms > 1000) {
            gfx_art_send(); /* (before there are more than the renderer keeps a list of) */
        }
    }
    return Place.at == Place.n;
}

/* What's read ahead put in the atlas while the launcher's open, some of it each time this is called: 1 once it's all there */
static int place_ahead(double ms) {
    static int listed;
    float done;

    if (!listed) {
        if (!remaster_models_ready() || !remaster_models_ahead(&done)) {
            return 0;
        }
        listed = 1;
        place_list(1);
    }
    return place_on(ms);
}

int remaster_play_ready(float *done) {
    int placed, lit;

    *done = 1;
    if (!settings()->remaster) {
        return 1;
    }
    lit = gfx_lit_ready();
    if (!remaster_models_ready() && !remaster_models_started()) {
        return lit; /* (no files to read: only the light on the game's own faces) */
    }
    placed = place_ahead(6);
    remaster_models_ahead(done);
    *done = *done * 0.8f + (Place.n > 0 ? 0.2f * (float)Place.at / (float)Place.n : 0);
    return placed && lit && !gfx_art_waiting();
}

static double DrawTime, StageTime[4];
static int StageCount[4];
static unsigned FrameNo = 1; /* the game's frames counted, for the models' trails */

static unsigned frame_now(void) {
    return FrameNo;
}

/* How much narrower and shorter than it is the game's camera draws the world: the PlayStation's dots weren't square, and the
   game's matrix has it in its rows (an arena's: x 0.8, y 0.5, z 1). The light's worked out in the world's own shape, so the
   view's put back to it (gfx_relight, light_point, faces_sun). From the first of a frame's models whose matrix is only that and
   a turn: one squashed its own way (a crate landing) would give another. */
static float Squash[2] = { 0.8f, 0.5f };
static int Squashed;

static void note_squash(void);

/* The projections the game's drawn its models by this frame, and how many points by each. A model in the HUD has one of its own
   (its centre is where the model is on the screen): it isn't of the world, so the world's light isn't put on it (gfx_unlit), and
   the world's projection, which takes a point of the picture back into the world for its light, isn't its. */
static struct {
    float p[3];
    int verts;
} Seen[8];
static int NumSeen;

static void note_projection(int verts) {
    float p[3];
    int i;

    view_get_projection(&p[0], &p[1], &p[2]);
    for (i = 0; i < NumSeen; i++) {
        if (p[0] == Seen[i].p[0] && p[1] == Seen[i].p[1] && p[2] == Seen[i].p[2]) {
            break;
        }
    }
    if (i == NumSeen && NumSeen < (int)SDL_arraysize(Seen)) {
        memcpy(Seen[NumSeen].p, p, sizeof(p));
        Seen[NumSeen++].verts = 0;
    }
    if (i < NumSeen) {
        Seen[i].verts += verts;
    }
    /* (by the last frame's: the world's) */
    i = p[0] == Projection[0] && p[1] == Projection[1] && p[2] == Projection[2];
    gfx_unlit(!i);
    if (i && !Squashed) {
        note_squash();
    }
}

static void note_squash(void) {
    MATRIX m;
    float mm[3][3], x, y;
    int i, j, k;

    view_get(&m);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            mm[i][j] = 0;
            for (k = 0; k < 3; k++) {
                mm[i][j] += (float)m.m[i][k] * (float)m.m[j][k];
            }
        }
    }
    /* its rows square to each other, if it's a turn and the camera's squash alone */
    for (i = 0; i < 3; i++) {
        for (j = 0; j < i; j++) {
            if (mm[i][j] * mm[i][j] > 0.0004f * mm[i][i] * mm[j][j]) {
                return;
            }
        }
    }
    if (mm[2][2] <= 0) {
        return;
    }
    x = __builtin_sqrtf(mm[0][0] / mm[2][2]);
    y = __builtin_sqrtf(mm[1][1] / mm[2][2]);
    if (x > 0.2f && x < 5 && y > 0.2f && y < 5) {
        Squash[0] = x;
        Squash[1] = y;
        Squashed = 1;
    }
}

/* How far round the camera has turned in a room it turns about in (RemasterLook.turns), in degrees, by the first of its "once" pieces */
static float RoomTurn;

static void sun_of_look(void) {
    gfx_sun_look(Lit->sun_up, Lit->sun_round + (Lit->turns ? RoomTurn : 0), Lit->sun[0], Lit->sun[1], Lit->sun[2]);
}

/* A cutscene cuts from one place to another with nothing between: the new one's light and pieces are there from its first frame, not its second
   (the game's own lab was seen for one) */
static void cut_to(int bank) {
    int i;

    bank = remaster_like(bank, NULL);
    if (!remaster_cutscene(bank) || Lit->bank == bank || !settings()->remaster || !remaster_arena(bank)) {
        return;
    }
    for (i = 0; i < remaster_arena_count(); i++) {
        if (remaster_arena_look(i)->bank == bank) {
            Lit = remaster_arena_look(i);
            sun_of_look();
        }
    }
}

void remaster_frame_end(void) {
    /* the light on the game's own faces (gfx_relight; phase 2 of the plan), by the projection its models were drawn with: not under
       the launcher, whose examples are the game's own */
    {
        int i, most = -1;

        /* the world's is the one most of the frame's points were drawn by */
        for (i = 0; i < NumSeen; i++) {
            if (most < 0 || Seen[i].verts > Seen[most].verts) {
                most = i;
            }
        }
        if (most >= 0) {
            memcpy(Projection, Seen[most].p, sizeof(Projection));
        } else {
            view_get_projection(&Projection[0], &Projection[1], &Projection[2]);
        }
        NumSeen = 0;
    }
    gfx_relight(settings()->remaster && !launcher_open(), Projection[0], Projection[1], Projection[2], Squash[0], Squash[1]);
    gfx_unlit(0);
    Squashed = 0;
    FrameNo++;
    Count = 0;
    Taking = NULL;
    /* CRASHBASH_GFX_TIME: what drawing the new models takes of a frame, with the renderer's own times (gfx.c) */
    {
        static int frames, on = -1;

        if (on < 0) {
            on = getenv("CRASHBASH_GFX_TIME") != NULL;
        }
        if (on && ++frames % 150 == 0) {
            /* (of that: placing its models' points on the screen, and then their triangles, with how many of each) */
            fprintf(stderr, "remaster time: points %.2f ms (%d), triangles %.2f ms (%d: %d drawn, %d more for their shadows) a frame\n",
                    StageTime[0] / 150, StageCount[0] / 150, StageTime[1] / 150, StageCount[1] / 150, StageCount[2] / 150, StageCount[3] / 150);
            memset(StageTime, 0, sizeof(StageTime));
            memset(StageCount, 0, sizeof(StageCount));
            fprintf(stderr, "remaster time: %.2f ms a frame drawing its models, the world's projection %.1f %.1f %.1f, squashed %.2f %.2f\n",
                    DrawTime / 150, Projection[0], Projection[1], Projection[2], Squash[0], Squash[1]);
            DrawTime = 0;
        }
    }
    if (Snooping > 0) {
        /* how near the frame's limits the scene is, each time it's nearer */
        static int said_tris;
        static unsigned said_resets;
        int most, max;
        unsigned resets;

        gfx_counts(&most, &max, &resets);
        if (most > said_tris + said_tris / 8 + 1000 || resets != said_resets) {
            fprintf(stderr, "remaster snoop: %d triangles in a frame of %d at most, the atlas emptied %u times\n", most, max, resets);
            said_tris = most;
            said_resets = resets;
        }
    }
    {
        int i, most = 1;

        /* the light is the arena's whose model was drawn last frame (the latest, where a cutscene goes from one place to another), or every
           other's */
        Lit = &Plain;
        for (i = 0; i < remaster_arena_count(); i++) {
            const RemasterLook *look = remaster_arena_look(i);

            /* (asked of an arena that's drawn, its pieces are read next) */
            if (Drawn[look->bank] && settings()->remaster && remaster_arena(look->bank) && Drawn[look->bank] >= most) {
                most = Drawn[look->bank];
                Lit = look;
            }
        }
        sun_of_look();
        for (i = 0; i < DB_COUNT; i++) {
            Drawn[i] -= Drawn[i] > 0;
        }
    }
    /* a test's shot at a frame wants the models there by then, however fast its frames go: it waits here for them */
    if (settings()->remaster && !remaster_models_ready() && getenv("CRASHBASH_REMASTER_WAIT") != NULL) {
        remaster_models_wait();
    }
    /* the models read ahead and the shader made, as soon as the look is on: in the launcher, while it's open, so PLAY has little to wait for */
    if (settings()->remaster) {
        gfx_lit_ready();
        if (launcher_open()) {
            place_ahead(1);
        }
    }
    if (overlay_loaded() != TallestIn) {
        memset(NumHeights, 0, sizeof(NumHeights));
        TallestIn = overlay_loaded();
    }
}

/* The game's own effects that are drawn anew (docs/REMASTER.md, The game's effects): each a flat model of the game's, a picture on
   a card, that the game moves, sizes and fades itself. Its card is drawn where the game's is, as big and as bright, in the colour
   of the game's picture, with one of Nitro-Fueled's pictures in place of it (model.h, remaster_burst_image), added to what's behind
   it, or taken from it where the game's is (dark smoke). */
enum { FX_NONE, FX_GLOW, FX_CLOUD, FX_SMOKE, FX_RING, FX_FLASH, FX_SPARKS, FX_STAR, FX_BOLT, FX_BUBBLES, FX_BEAM, FX_BLAST, FX_PUFF,
       FX_SOOT, FX_GOO, FX_KINDS };
/* How each is drawn: its picture; how bright for the game's; how much larger its card, along and up; FX_ROUND, a square card about
   the model's middle however lopsided the game's shape is */
#define FX_ROUND 1
static const struct {
    uint8_t picture, flags;
    float gain, wide, high;
} Kinds[FX_KINDS] = {
    [FX_GLOW] = { REMASTER_BURST_GLOW, 0, 0.6f, 1.3f, 1.3f },
    [FX_CLOUD] = { REMASTER_BURST_CLOUD, 0, 1.25f, 1.25f, 1.25f },
    [FX_SMOKE] = { REMASTER_BURST_SMOKE, 0, 0.5f, 1.5f, 1.5f },
    [FX_RING] = { REMASTER_BURST_RING, 0, 1.1f, 1.35f, 1.35f },
    [FX_FLASH] = { REMASTER_BURST_FLASH, FX_ROUND, 0.75f, 1.8f, 1.8f },
    [FX_SPARKS] = { REMASTER_BURST_SPARKS, FX_ROUND, 1.3f, 1.2f, 1.2f },
    [FX_STAR] = { REMASTER_BURST_STAR, 0, 1.0f, 1.5f, 1.5f },
    [FX_BOLT] = { REMASTER_BURST_BOLT, 0, 1.1f, 1.0f, 3.2f },
    [FX_BUBBLES] = { REMASTER_BURST_BUBBLE, 0, 1.0f, 1.0f, 1.0f },
    [FX_BEAM] = { REMASTER_BURST_BEAM, 0, 0.8f, 1.6f, 1.2f },
    [FX_BLAST] = { REMASTER_BURST_BLAST, 0, 1.2f, 1.3f, 1.3f },
    [FX_PUFF] = { REMASTER_BURST_PUFF, 0, 1.0f, 1.3f, 1.3f },
    [FX_GOO] = { REMASTER_BURST_GOO, 0, 1.0f, 1.2f, 1.2f },
    [FX_SOOT] = { REMASTER_BURST_SOOT, 0, 0.7f, 1.4f, 1.4f },
};
static const struct {
    short bank, first, last;
    uint8_t kind;
} Effects[] = {
    /* the crate games' (their objects' file is one, whichever arena) */
    { 24, 8214, 8214, FX_RING },   { 24, 8222, 8222, FX_RING },  /* the ring of light that spreads on the ground */
    { 24, 8215, 8215, FX_CLOUD },  { 24, 8223, 8223, FX_CLOUD }, { 24, 8237, 8237, FX_CLOUD }, /* the ball of fire */
    { 24, 8216, 8217, FX_SMOKE },  { 24, 8225, 8226, FX_SMOKE }, { 24, 8233, 8234, FX_SMOKE }, /* and its smoke */
    { 24, 8221, 8221, FX_SPARKS }, { 24, 8224, 8224, FX_BEAM },  { 24, 8235, 8235, FX_STAR },
    { 23, 8230, 8245, FX_PUFF }, /* a fruit's burst */
    { 23, 8208, 8208, FX_GLOW },   { 3, 8194, 8194, FX_GLOW }, /* round a pickup */
    /* the balloons' popping, and the light under them */
    { 25, 8198, 8198, FX_FLASH },  { 25, 8199, 8200, FX_SMOKE }, { 25, 8201, 8204, FX_STAR },   { 25, 8205, 8205, FX_GLOW },
    { 25, 8206, 8206, FX_SPARKS }, { 25, 8207, 8211, FX_GLOW },
    { 26, 8194, 8194, FX_FLASH },  { 26, 8195, 8195, FX_GLOW }, /* the angel's */
    /* Papu's men, Crash Dash's and the dragon's lamps */
    { 45, 8194, 8194, FX_GLOW },   { 45, 8195, 8195, FX_FLASH }, { 45, 8196, 8197, FX_GLOW },   { 167, 8242, 8242, FX_GLOW },
    { 167, 8243, 8243, FX_FLASH }, { 167, 8244, 8245, FX_GLOW }, { 195, 8193, 8193, FX_GLOW },  { 195, 8194, 8194, FX_FLASH },
    { 195, 8197, 8198, FX_GLOW },  { 186, 8193, 8193, FX_GLOW }, { 186, 8194, 8194, FX_FLASH }, { 186, 8197, 8198, FX_GLOW },
    /* Tank Wars' */
    { 55, 8216, 8216, FX_FLASH },  { 55, 8217, 8218, FX_SMOKE }, { 55, 8219, 8219, FX_SPARKS }, { 55, 8220, 8220, FX_RING },
    { 55, 8224, 8224, FX_SPARKS }, { 55, 8226, 8226, FX_SOOT },  { 55, 8227, 8227, FX_FLASH },  { 55, 8231, 8232, FX_SMOKE },
    { 55, 8233, 8233, FX_STAR },   { 55, 8237, 8237, FX_SOOT },  { 55, 8238, 8238, FX_GLOW },   { 55, 8241, 8243, FX_GLOW },
    { 55, 8245, 8245, FX_GLOW },   { 55, 8246, 8246, FX_BEAM },  { 55, 8248, 8249, FX_GLOW },   { 55, 8250, 8250, FX_RING },
    { 56, 8217, 8225, FX_BLAST },
    /* the pogo games', with the lightning */
    { 73, 8193, 8193, FX_RING },   { 73, 8194, 8194, FX_FLASH }, { 73, 8195, 8196, FX_SMOKE },  { 79, 8195, 8202, FX_BOLT },
    { 79, 8207, 8207, FX_FLASH },  { 79, 8208, 8209, FX_SMOKE }, { 79, 8210, 8210, FX_SPARKS }, { 79, 8214, 8215, FX_SMOKE },
    { 79, 8216, 8216, FX_SOOT },   { 79, 8217, 8217, FX_STAR },  { 79, 8218, 8218, FX_SOOT },   { 79, 8220, 8221, FX_SMOKE },
    { 79, 8226, 8226, FX_FLASH },  { 79, 8228, 8228, FX_RING },  { 79, 8229, 8230, FX_GLOW },
    /* the medieval games' */
    { 83, 8195, 8196, FX_SMOKE },  { 83, 8198, 8198, FX_RING },  { 83, 8199, 8199, FX_FLASH },  { 83, 8200, 8200, FX_BEAM },
    { 83, 8201, 8202, FX_SMOKE },  { 83, 8206, 8206, FX_STAR },  { 83, 8212, 8212, FX_RING },   { 83, 8214, 8214, FX_FLASH },
    { 97, 8200, 8200, FX_RING },   { 97, 8201, 8201, FX_FLASH }, { 97, 8202, 8203, FX_SMOKE },  { 97, 8204, 8204, FX_SPARKS },
    { 122, 8205, 8205, FX_GLOW },  { 167, 8250, 8250, FX_GOO },  { 182, 8250, 8250, FX_GOO },
    /* the snow's puffs, the robot bear's shots, Crash Dash's rockets and the bubbles under water */
    { 130, 8219, 8234, FX_PUFF },  { 196, 8196, 8211, FX_PUFF }, { 145, 8193, 8193, FX_SOOT },  { 145, 8194, 8194, FX_FLASH },
    { 145, 8195, 8196, FX_SMOKE }, { 145, 8197, 8197, FX_SPARKS }, { 170, 8211, 8211, FX_FLASH }, { 170, 8212, 8213, FX_SMOKE },
    { 170, 8214, 8214, FX_SPARKS }, { 170, 8249, 8264, FX_BUBBLES },
};
/* How far through its frames a FX_BLAST, FX_PUFF or FX_BUBBLES is, 0 to 1 (each frame of the game's is a model) */
static float effect_far(const RemasterObject *o, int bank) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(Effects); i++) {
        if (Effects[i].bank == bank && o->entity >= Effects[i].first && o->entity <= Effects[i].last && Effects[i].last > Effects[i].first) {
            return (float)(o->entity - Effects[i].first) / (float)(Effects[i].last - Effects[i].first);
        }
    }
    return 0;
}

static int effect_of(const struct subengine *sub) {
    int bank = bank_of(sub), i;

    if (bank < 0 || !Effecting) {
        return 0;
    }
    for (i = 0; i < (int)SDL_arraysize(Effects); i++) {
        if (Effects[i].bank == bank && sub->entity >= Effects[i].first && sub->entity <= Effects[i].last) {
            return remaster_burst_image(Kinds[Effects[i].kind].picture) != NULL ? Effects[i].kind : 0;
        }
    }
    return 0;
}

/* The hero the game's object is: only its own model, not what it rides or holds, which the game still draws. A player's in a game, a
   hero model of the bank wherever it's drawn (the adventure hub's), and a picked hero on the character select's stands */
static int RidesDumped; /* (pose.c, ride_dump: every one there is, written once) */
/* Who a model that moves is in the cutscenes, by its mesh: how many corners it has and how many faces (Cortex and Brio both have all a mesh
   can). 0: nobody's (a mask: "mask=") */
static int cutscene_hero(const struct subengine *sub) {
    static const struct {
        short corners, faces, hero;
    } Who[] = { { 473, 341, 1 }, { 439, 321, 1 }, { 305, 227, 1 }, { 494, 358, 2 }, { 333, 243, 2 }, { 510, 372, 3 }, { 510, 362, 4 },
                { 498, 358, 5 }, { 417, 305, 6 }, { 374, 270, 7 }, { 382, 284, 8 } };
    const ModelFile *f = (const ModelFile *)((const struct obj_dbase *)sub->u6C.dbase)->data;
    const FileEntry *e;
    const MeshHeader *h;
    const uint8_t *r;
    int move = (sub->entity & 0xFFF) >> 7, corners = 0, faces = 0, i;

    if (f == NULL || (sub->entity & 0x7000) != 0x4000 || move >= f->nMeshAnims) {
        return 0;
    }
    e = (const FileEntry *)((const uint8_t *)&f->meshAnims + f->meshAnims) + move;
    h = (const MeshHeader *)((const uint8_t *)&e->mesh + e->mesh);
    for (r = (const uint8_t *)&h->runs + h->runs; r[1] != 0xFF; r += 2) {
        corners += r[1] + 2;
        faces += r[1];
    }
    for (i = 0; i < (int)SDL_arraysize(Who); i++) {
        if (Who[i].corners == corners && Who[i].faces == faces) {
            return Who[i].hero;
        }
    }
    return 0;
}

static int hero_of(const struct subengine *sub, int *player) {
    int i, bank = bank_of(sub);

    if (sub == NULL) {
        return 0;
    }
    if (!RidesDumped && getenv("CRASHBASH_REMASTER_RIDES") != NULL) {
        RidesDumped = 1;
        for (i = 0; i < DB_COUNT; i++) {
            if (Rides[i]) {
                remaster_ride(HeroOfModel[i] != 0 ? HeroOfModel[i] : Rides[i] - 1, i);
            }
        }
    }
    if (bank >= 0 && Rides[bank]) {
        /* a hero on what it rides, once there's all it takes: its new model with a skeleton, the game's taken apart, and a line for
           the thing ("ride"), or the thing's no part of the model */
        int hero = HeroOfModel[bank] != 0 ? HeroOfModel[bank] : Rides[bank] > 1 ? Rides[bank] - 1 : 0;
        const RemasterMesh *m = remaster_hero_mesh(hero);
        const RideParts *ride = m != NULL && m->nbones > 0 && Posing ? remaster_ride(hero, bank) : NULL;

        if (ride == NULL || !remaster_rides_ready(bank) || (ride->nprop > 0 && remaster_ride_next(bank, -1) < 0)) {
            return 0;
        }
        *player = -1;
        for (i = 0; i < 4; i++) {
            if (Heroes[i].hero_name == hero) {
                *player = i;
            }
        }
        return hero;
    }
    if (remaster_cutscene(bank)) {
        int hero = cutscene_hero(sub);

        *player = -1;
        return hero != 0 && remaster_hero_mesh(hero) != NULL ? hero : 0;
    }
    if (bank == DB_MainmenuModels && sub->entity >= 0x4000 && sub->entity < 0x4200) {
        /* the title's Crash, a finer model than his others (its first two moves are his alone: the picked heroes' are after them) */
        *player = -1;
        return remaster_hero_mesh(1) != NULL ? 1 : 0;
    }
    if (bank >= 0 && sub->entity >= 0x4000 && sub->entity < 0x5000) {
        /* a boss: a model that moves is 0x4000 and up, 128 to each of its moves. The brothers share a model on foot, and one in
           their tanks: each one's moves are his own */
        int move = (sub->entity - 0x4000) >> 7, boss = 0;

        *player = -1;
        switch (bank) {
        case DB_Papu: boss = REMASTER_PAPU; break;
        case DB_ArenaBossBearArena: boss = move >= 5 && move != 8 ? REMASTER_BEAR : 0; break; /* (the others are his machine's) */
        case DB_Oxide: boss = REMASTER_OXIDE; break;
        case DB_Roo: boss = REMASTER_ROO; break;
        case DB_ArenaBossKomodoKomodotank: boss = move < 3 ? REMASTER_JOE : REMASTER_MOE; break;
        case DB_ArenaBossKomodoKomodo: boss = move < 3 ? REMASTER_MOE : REMASTER_JOE; break;
        default: break;
        }
        if (boss != 0) {
            return remaster_hero_mesh(boss) != NULL ? boss : 0;
        }
    }
    for (i = 0; i < 4; i++) {
        /* (a player's object can be what they ride, by itself: Ballistix's craft, Oxide Ride's jet. It isn't the hero, whose model
           is another object's) */
        if (Heroes[i].hero_sub == sub && bank >= 0 && HeroOfModel[bank] != 0 && (u32)(Heroes[i].hero_name - 1) < 8) {
            *player = i;
            return Heroes[i].hero_name;
        }
    }
    *player = -1;
    if (bank >= 0 && HeroOfModel[bank] != 0) {
        return HeroOfModel[bank];
    }
    if (overlay_loaded() == TITLES_ENTRY) {
        for (i = 0; i < 4; i++) {
            const TitlesObj *o = (const TitlesObj *)&CharSelectors[i];

            /* its model is the menu's, one for each hero; a hero of a pack (an extra card) is left as it is. The same object shows
               the level select's previews after, with the pick still marked: only while it shows the card's own model */
            if (o->sub == sub && (o->flags & 1) && (u32)o->card < 8 && (u32)(CharCards[o->card].hero - 1) < 8 &&
                (u32)CharCards[o->card].model < DB_COUNT && sub->u6C.dbase == &HeroModelBank[CharCards[o->card].model]) {
                *player = i;
                return CharCards[o->card].hero;
            }
        }
    }
    return 0;
}

/* CRASHBASH_REMASTER_DUMP=FOLDER: each model the snoop logs written there as BANK_ENTITY.obj, its points in its own axes (y down)
   and its strips as triangles, each under its face's picture, palette, colour and its picture's colour taken all together (usemtl,
   0xBBGGRR, then a note of where on it the corners are, and how it blends), and a small model's pictures (pic_BANK_IMAGE_PALETTE.pam),
   with the view it was drawn in as notes, to see where an arena's parts are before pieces are put in their places */
static void dump_verts(const DrawFace *faces, const SVECTOR *v, const uint8_t *runs, int n) {
    static const char *folder;
    static int asked;
    char path[512];
    const uint8_t *r;
    FILE *f;
    int i, at = 0, bank = -1;

    if (!asked) {
        folder = getenv("CRASHBASH_REMASTER_DUMP");
        asked = 1;
    }
    if (folder == NULL || n == 0) {
        return;
    }
    if (Snooped[SnoopAt].dbase >= (const void *)&HeroModelBank[0] && Snooped[SnoopAt].dbase < (const void *)&HeroModelBank[DB_COUNT]) {
        bank = (int)((const struct obj_dbase *)Snooped[SnoopAt].dbase - HeroModelBank);
    }
    snprintf(path, sizeof(path), "%s/%d_%d.obj", folder, bank, Snooped[SnoopAt].entity);
    /* the model's first strips start the file; its other parts follow in it (verts counts what's gone before) */
    f = fopen(path, Snooped[SnoopAt].verts == n ? "w" : "a");
    if (f == NULL) {
        return;
    }
    {
        MATRIX m;

        view_get(&m);
        fprintf(f, "# part of %d points, layer %d otz_add %d ot_len %d\n", n, (int)RenderState.layer, (int)RenderState.otzAdd,
                (int)RenderState.otLen);
        fprintf(f, "# view %d %d %d  %d %d %d  %d %d %d  at %d %d %d\n", m.m[0][0], m.m[0][1], m.m[0][2], m.m[1][0], m.m[1][1], m.m[1][2],
                m.m[2][0], m.m[2][1], m.m[2][2], (int)m.t[0], (int)m.t[1], (int)m.t[2]);
    }
    for (i = 0; i < n; i++) {
        fprintf(f, "v %d %d %d\n", v[i].vx, v[i].vy, v[i].vz);
    }
    for (r = runs; r[1] != 0xFF; r += 2) {
        for (i = 0; i < r[1]; i++, faces++) {
            /* a plain face (the run's mode bit 0) has no picture. From the file's end, as OBJ counts back: the parts before have
               their own points */
            fprintf(f, "usemtl %d_%d_%06X_%06X\nf %d %d %d\n", (r[0] & 1) ? -1 : faces->image, (r[0] & 1) ? -1 : faces->palette,
                    (unsigned)(faces->colour[0] & 0xFFFFFF), (r[0] & 1) ? 0x808080u : (unsigned)draw_face_average(faces), at + i - n,
                    at + i + 1 - n, at + i + 2 - n);
            if (!(r[0] & 1)) {
                fprintf(f, "#t %d %d %d %d %d %d %d\n", faces->uv[0] & 255, faces->uv[0] >> 8, faces->uv[1] & 255, faces->uv[1] >> 8,
                        faces->uv[2] & 255, faces->uv[2] >> 8, (faces->colour[0] & DRAW_BLENDS) ? (int)faces->blend : -1);
                if (n <= 80) {
                    snprintf(path, sizeof(path), "%s/pic_%d_%d_%d.pam", folder, bank, faces->image, faces->palette);
                    draw_face_save(faces, path);
                }
            }
        }
        at += r[1] + 2;
    }
    fclose(f);
}

void remaster_take_face(const DrawFace *face) {
    if (Taking != NULL && Taking->prop >= 0 && remaster_prop_fit(Taking->prop)->paint > 0) {
        Taking->paint = draw_face_average(face);
        if (Snooping > 0 && (Taking->entity & 7) == 1) {
            fprintf(stderr, "remaster snoop: paint %d %06X\n", Taking->entity, (unsigned)Taking->paint);
        }
    }
}

/* (draw_skin: its model's faces are noted as they're drawn) */
static int NumSkinFaces, Skinning;
static const RideParts *SkinRide; /* only the faces of what's ridden, and how many of the model's corners were before these */
static int SkinFrom;
static int ride_face(int corner);
static void skin_take(const DrawFace *faces, const SVECTOR *v, const uint8_t *runs);
static void parade_take(const RemasterObject *o, const DrawFace *faces, const SVECTOR *v, const uint8_t *runs);

/* The masks: the points of the one being drawn, as it draws them */
#define MASK_POINTS 512
static SVECTOR MaskPoints[MASK_POINTS];

static int Spin;

void remaster_spin(int quarters) {
    Spin = quarters;
}

/* The view with the points' own turn in it (project_arena_vert's) */
static void spin_view(RemasterObject *o) {
    int i;

    for (i = 0; i < 3; i++) {
        s16 x = o->view.m[i][0], z = o->view.m[i][2];

        o->view.m[i][0] = (s16)(Spin == 1 ? -z : Spin == 2 ? -x : z);
        o->view.m[i][2] = (s16)(Spin == 1 ? x : Spin == 2 ? -z : -x);
    }
}

int remaster_take_verts(const DrawFace *faces, const SVECTOR *v, const uint8_t *runs) {
    RemasterObject *o = Taking;
    const uint8_t *r;
    int n = 0, i, k;

    for (r = runs; r[1] != 0xFF; r += 2) {
        n += r[1] + 2;
    }
    note_projection(n);
    if (SnoopAt >= 0) {
        Snooped[SnoopAt].verts += n;
        for (i = 0; i < n; i++) {
            const s16 *p = &v[i].vx;

            for (k = 0; k < 3; k++) {
                Snooped[SnoopAt].min[k] = p[k] < Snooped[SnoopAt].min[k] ? p[k] : Snooped[SnoopAt].min[k];
                Snooped[SnoopAt].max[k] = p[k] > Snooped[SnoopAt].max[k] ? p[k] : Snooped[SnoopAt].max[k];
            }
        }
        if (faces != NULL) {
            dump_verts(faces, v, runs, n);
        }
    }
    if (Hiding) {
        return 1;
    }
    /* (a model of one quad, which comes with no faces, only as a prop's: prims.c, draw_model_quad) */
    if (o == NULL || (faces == NULL && o->prop < 0)) {
        return 0;
    }
    if (o->effect != 0 && o->verts == 0 && n > 0) {
        /* (its colour's in its corners as well as its picture: all of them together, but as bright as the brightest is, as some are
           bright in the middle and black round the edge) */
        const DrawFace *f = faces;
        uint32_t sum[3] = { 0, 0, 0 }, top = 0, most;

        o->effect_hue = draw_face_average(&faces[0]);
        o->effect_blend = (faces[0].colour[0] & DRAW_BLENDS) ? (int)faces[0].blend : GFX_ADD;
        for (r = runs; r[1] != 0xFF; r += 2) {
            for (i = 0; i < r[1]; i++, f++) {
                for (k = 0; k < 9; k++) {
                    uint32_t c = f->colour[k / 3] >> (k % 3 * 8) & 0xFF;

                    sum[k % 3] += c;
                    top = c > top ? c : top;
                }
            }
        }
        most = sum[0] > sum[1] ? sum[0] : sum[1];
        most = sum[2] > most ? sum[2] : most;
        most = most == 0 ? 1 : most;
        o->effect_colour = sum[0] * top / most | sum[1] * top / most << 8 | sum[2] * top / most << 16;
        /* (some are in two pictures, a burst's red half and its yellow: the colour between them) */
        if (f > faces + 1 && (f[-1].image != faces[0].image || f[-1].palette != faces[0].palette)) {
            uint32_t other = draw_face_average(&f[-1]);

            o->effect_hue = other == 0 ? o->effect_hue : o->effect_hue == 0 ? other : ((o->effect_hue >> 1) & 0x7F7F7F) + ((other >> 1) & 0x7F7F7F);
        }
    }
    if (o->hero > 0 && o->verts == 0 && n > 0) {
        /* a flat model in a hero's file (a picture of it: all its points in one plane) is no hero: the game's own, as it is */
        int lo[3] = { 0x7FFF, 0x7FFF, 0x7FFF }, hi[3] = { -0x8000, -0x8000, -0x8000 };

        for (i = 0; i < n; i++) {
            const s16 *p = &v[i].vx;

            for (k = 0; k < 3; k++) {
                lo[k] = p[k] < lo[k] ? p[k] : lo[k];
                hi[k] = p[k] > hi[k] ? p[k] : hi[k];
            }
        }
        if (lo[0] == hi[0] || lo[1] == hi[1] || lo[2] == hi[2]) {
            Taking = NULL;
            Count -= o == &Objects[Count - 1];
            return 0;
        }
    }
    if (o->prop < 0 && o->hero > 0 && o->verts == 0) {
        const int slot = pose_slot(o);

        if (HeroPosedIn[slot] == FrameNo && HeroPosedIs[slot] == o->hero && HeroPosedFrom[slot] != runs) {
            /* another mesh of a hero that's there already: the game's own, as it is */
            Taking = NULL;
            Count -= o == &Objects[Count - 1];
            return 0;
        }
        HeroGiven[slot] = runs;
    }
    if (o->prop < 0 && o->hero > 0) {
        parade_take(o, faces, v, runs);
        /* (a model's mesh can be drawn in more than one go, its solid strips and then the others: all of them, in order) */
        int slot = pose_slot(o), had = o->verts == 0 || HeroPointsOf[slot] != o->sub ? 0 : NumHeroPoints[slot];

        if (o->ride != NULL && ((const RideParts *)o->ride)->nprop > 0) {
            /* (what it rides, for a surface on it) */
            if (o->verts == 0) {
                NumSkinFaces = 0;
                Skinning = 2;
            }
            SkinRide = o->ride;
            SkinFrom = had;
            skin_take(faces, v, runs);
            SkinRide = NULL;
        }
        if (o->verts != 0 && had == 0) {
            /* (too many before) */
        } else if (had + n <= HERO_POINTS) {
            memcpy(&HeroPoints[slot][had], v, sizeof(SVECTOR) * (size_t)n);
            NumHeroPoints[slot] = had + n;
        } else {
            NumHeroPoints[slot] = 0;
        }
        HeroPointsOf[slot] = o->sub;
    }
    if (o->prop >= 0 && faces != NULL && remaster_prop_fit(o->prop)->placed && !o->filler) {
        if (o->verts == 0) {
            int bank = bank_of(o->sub), p;

            NumSkinFaces = Skinning = 0;
            for (p = o->prop; p >= 0; p = remaster_prop_next(bank, o->entity, Drawn, p)) {
                if (remaster_prop_fit(p)->features[0] != 0) {
                    Skinning = 2;
                } else if (remaster_prop_fit(p)->skin > 0 && Skinning < 2) {
                    Skinning = remaster_prop_fit(p)->keep > 0 || remaster_prop_fit(p)->skin_faces > 2 || remaster_prop_fit(p)->likes > 0 ? 2 : 1; /* (2: the game's colours are wanted too) */
                }
            }
        }
        if (Skinning) {
            skin_take(faces, v, runs);
        }
        if (remaster_prop_fit(o->prop)->mask) {
            for (i = 0; i < n && o->verts + i < MASK_POINTS; i++) {
                MaskPoints[o->verts + i] = v[i];
            }
        }
    }
    if (o->verts == 0) {
        view_get(&o->view);
        if (Spin != 0) {
            spin_view(o);
        }
        o->layer = RenderState.layer;
        o->fade = RenderState.modelDp;
        o->otz_add = RenderState.otzAdd;
        o->ot_len = RenderState.otLen;
        o->min[0] = o->min[1] = o->min[2] = 0x7FFF;
        o->max[0] = o->max[1] = o->max[2] = -0x8000;
    }
    for (i = 0; i < n; i++) {
        const s16 *p = &v[i].vx;

        for (k = 0; k < 3; k++) {
            o->min[k] = p[k] < o->min[k] ? p[k] : o->min[k];
            o->max[k] = p[k] > o->max[k] ? p[k] : o->max[k];
        }
    }
    o->verts += n;
    return settings()->remaster && (o->effect != 0 || mesh_of(o) != NULL);
}

/* The light on a model, in two parts. What the sky and the ground give a point is worked out here, for each of its points
   (light_point): the sky's cool light from above and the ground's warm light from below, by which way the point faces. The sun's is
   the renderer's, at each pixel (gfx.c, FS_SRC: its direction is there), by the points' normals given with each triangle, and only
   where the sun reaches: it's what casts the shadows.
   The world's up as the eye sees it in an arena, in the view's axes (x right, y down, z away): the game's camera looks down at about
   35 degrees in them all */
static const float Up[3] = { 0, -0.816f, -0.578f };

static u32 lit(u32 rgba, const float shade[3], int textured) {
    float base = textured ? 128.0f / 255.0f : 1.0f;
    u32 out = 0xFF000000u;
    int c;

    for (c = 0; c < 3; c++) {
        float x = (float)((rgba >> (c * 8)) & 0xFF) * base * shade[c];

        out |= (u32)(x > 255 ? 255 : x) << (c * 8);
    }
    return out;
}

static int by_size(const void *a, const void *b) {
    float x = *(const float *)a, y = *(const float *)b;

    return x < y ? -1 : x > y;
}

/* The hero's height as it usually is, by the middle of its last frames' */
static float usual_height(int hero, float now) {
    float sorted[HEIGHTS];
    int n = NumHeights[hero] < HEIGHTS ? NumHeights[hero] : HEIGHTS;

    Heights[hero][NumHeights[hero]++ % HEIGHTS] = now;
    n = n < HEIGHTS ? n + 1 : HEIGHTS;
    memcpy(sorted, Heights[hero], sizeof(float) * (size_t)n);
    qsort(sorted, (size_t)n, sizeof(float), by_size);
    return sorted[n / 2];
}

/* How a new model is put in the game's model's place, in the game's model's own axes (y down, z away from the eye) */
typedef struct {
    float cx, foot, cz;   /* where the middle of its foot goes */
    float kx, ky, kz;     /* the game's units to one of its own, each way */
    float mx, my, mz;     /* the middle of its own foot, once it's turned */
    float cs, sn;         /* turned about its upright */
    float tc, ts, rc, rs; /* leant about the middle of its foot: tilted, its far edge up, then rolled, its right up */
    float shade;          /* times as bright */
    float tint[3];        /* and each colour times this */
    int back;             /* drawn at the back of its view's order ("back") */
    float sway;           /* how much it sways in the wind (gfx_sway), more the higher up it */
    float height;         /* how tall it stands, for its place in the frame's order */
    int each;             /* a placed piece of an arena: each face has a place of its own in the frame's order, as the faces of
                             the game's model it stands in for have, so what the game draws itself (a shadow on the floor, a crate's
                             pieces) is over what's behind it and under what's in front; and no rim of light, which is a hero's */
    int leaves;           /* its faces show from both sides */
    int stands;           /* a piece of an arena that stands on its ground: darker towards its foot, where less of the sky reaches */
    int liquid;           /* its faces are a liquid's (gfx_liquid), of this colour */
    float wet[3];
    float bob;            /* it floats (gfx_sway) */
    int prop;             /* not a hero: a decal is lifted off the faces under it, and a part with no picture left out */
} Fit;

/* A new model drawn, fitted so and projected through the game's own matrix: the game's object's, whose place in the frame it takes */
/* Where one of a model's points is in the game's model, fitted so */
#define SWAY_TALL 380.0f /* how far up a plant, in the game's units, its points sway wholly */

static void place_point(const RemasterMesh *m, const Fit *f, int v, SVECTOR *at) {
    const float *q = &m->pos[v * 3];
    /* glTF's axes to the game's: turned about its upright, from the middle of its foot, and its front (+z) towards the eye, as
       the game's models face */
    float x = ((q[0] * f->cs + q[2] * f->sn) - f->mx) * f->kx, up = (q[1] - f->my) * f->ky;
    float z = -((-q[0] * f->sn + q[2] * f->cs) - f->mz) * f->kz, w;

    /* leant: its far edge up, then its right */
    w = up * f->tc + z * f->ts;
    z = z * f->tc - up * f->ts;
    up = w;
    w = up * f->rc + x * f->rs;
    x = x * f->rc - up * f->rs;
    up = w;
    x += f->cx;
    up = f->foot - up;
    z += f->cz;
    /* (what's past the game's 16 bits is at their end, not round at the other: a sky's sheet folded back over itself, in lines) */
    x = x < -32767 ? -32767 : x > 32767 ? 32767 : x;
    up = up < -32767 ? -32767 : up > 32767 ? 32767 : up;
    z = z < -32767 ? -32767 : z > 32767 ? 32767 : z;
    at->vx = (s16)(int)(x + (x < 0 ? -0.5f : 0.5f));
    at->vy = (s16)(int)(up + (up < 0 ? -0.5f : 0.5f));
    at->vz = (s16)(int)(z + (z < 0 ? -0.5f : 0.5f));
    at->pad = 0;
}

/* The light on one of a model's points but the sun's (draw_mesh), as the three colours' share of its picture's, and the point's
   normal in the view, for the sun's. No maths library calls here or in draw_mesh's loops: this file is built without the compiler's
   own versions, and a call a point was most of a frame's time. */
static void light_point(const RemasterObject *o, const RemasterMesh *m, const Fit *f, const float unsquash[3], int v, float *out,
                        signed char *normal) {
    const float *q = &m->pos[v * 3], *n = &m->normal[v * 3];
    float ix = f->kx > 1e-6f || f->kx < -1e-6f ? 1 / f->kx : 1, iy = f->ky > 1e-6f || f->ky < -1e-6f ? 1 / f->ky : 1;
    float iz = f->kz > 1e-6f || f->kz < -1e-6f ? 1 / f->kz : 1;
    float up = (q[1] - f->my) * f->ky;
    float nx = (n[0] * f->cs + n[2] * f->sn) * ix, nu = n[1] * iy, nz = -(-n[0] * f->sn + n[2] * f->cs) * iz;
    float g[3], view[3], rim, s, l, w, high, col[3], foot = up < 0 ? 0 : up > 400 ? 1 : up / 400;
    int i;

    w = nu * f->tc + nz * f->ts;
    nz = nz * f->tc - nu * f->ts;
    nu = w;
    w = nu * f->rc + nx * f->rs;
    nx = nx * f->rc - nu * f->rs;
    nu = w;
    g[0] = nx;
    g[1] = -nu;
    g[2] = nz;
    for (i = 0; i < 3; i++) {
        view[i] = ((float)o->view.m[i][0] * g[0] + (float)o->view.m[i][1] * g[1] + (float)o->view.m[i][2] * g[2]) * unsquash[i];
    }
    /* the game's matrix has the model's scale in it, and the camera's squash (taken out: unsquash): the normal is made a unit again */
    l = __builtin_sqrtf(view[0] * view[0] + view[1] * view[1] + view[2] * view[2]);
    if (l > 0) {
        for (i = 0; i < 3; i++) {
            view[i] /= l;
        }
        rim = f->each ? 0 : 1 - (view[2] < 0 ? -view[2] : view[2]);
    } else {
        rim = 0;
    }
    for (i = 0; i < 3; i++) {
        normal[i] = (signed char)(int)(view[i] * 127.0f + (view[i] < 0 ? -0.5f : 0.5f));
    }
    /* more of the sky's the more a point faces up, and a hero has a rim where it turns away from the eye, as the game's own are lit
       (and hero packs, main/packheroes.c) */
    high = l > 0 ? 0.5f + 0.5f * (view[0] * Up[0] + view[1] * Up[1] + view[2] * Up[2]) : 1;
    s = 1 + 0.3f * rim * rim * rim;
    for (i = 0; i < 3; i++) {
        col[i] = s * (Lit->ground[i] + (Lit->sky[i] - Lit->ground[i]) * high);
    }
    if (m->surface != NULL && m->surface[v] != 0 && l > 0) {
        /* what the other game's materials say of the surface here: how glossy it is and how much a metal. A metal shows what's
           round it in its own colour (a sky above, the jungle about, the ground below); the rest a sheen of it where it turns from
           the eye. (The sun's bright spot on both is the renderer's.) */
        float gloss = (float)(m->surface[v] >> 8 & 0xFF) / 255.0f, metal = (float)(m->surface[v] >> 16 & 0xFF) / 255.0f;
        float ndv = -view[2] < 0 ? 0 : -view[2];
        float r[3] = { 2 * ndv * view[0], 2 * ndv * view[1], 2 * ndv * view[2] + 1 };
        float e = r[0] * Up[0] + r[1] * Up[1] + r[2] * Up[2], sheen, env[3];

        sheen = (1 - ndv) * (1 - ndv) * (1 - ndv) * gloss * 0.45f;
        for (i = 0; i < 3; i++) {
            env[i] = e > 0 ? Lit->about[i] + (Lit->above[i] - Lit->about[i]) * __builtin_sqrtf(e) : Lit->about[i] + (Lit->below[i] - Lit->about[i]) * -e;
            col[i] += sheen * env[i];
            col[i] += (env[i] * 0.6f - col[i]) * metal;
        }
    }
    for (i = 0; i < 3; i++) {
        out[i] = col[i] * f->shade * f->tint[i] * (f->stands ? 0.58f + 0.42f * foot * (2 - foot) : 1) * (f->each ? Lit->piece[i] : Lit->figure[i]);
    }
}

/* A piece of an arena stands where it stands: its points' places in the game's model are worked out once, and their light again
   only when the view has turned (it's by the eye's light, and an arena's camera moves far more than it turns). An arena is most
   of a frame's points, and working them out every frame was more time than the frame had. */
typedef struct {
    const RemasterMesh *m;
    int changes;
    const float *pos;
    int nvert;
    Fit f;
    s16 rot[3][3];
    SVECTOR *at;
    u32 *colour;
    signed char *normal; /* 3 a point, in the view */
    uint8_t *lit_yet;
    uint8_t *sunward;    /* a triangle: 1 if it faces the sun, 2 if not, 0 not worked out yet */
    int ntri;
    SVECTOR box[8];      /* the corners of the box its points are in: all of them off one edge of the picture, so is the piece */
    const void *look;    /* the light it was worked out under (Lit) */
} Baked;

static Baked BakedPieces[REMASTER_MAX_PROPS];

/* Where a model's points were on the screen in the game's last frame (x, y and w of each), kept from one frame to the next: the
   renderer draws pictures between the two, and is told where each triangle was (gfx_was) rather than left to find it among the
   last frame's, which for these models was a third of a frame's time. A piece of an arena by its place in the list, the rest by
   the game's object. A place in the list is one name's: a line's model the game draws for several of its objects in a frame
   (balloons, a floor's bonus panels, asteroids) had one trail for them all, so the first drawn was moved from where the last had
   been, halfway to it in every picture between two frames, and the rest weren't moved at all. The others' are found by name. */
typedef struct {
    uint64_t name;
    float *was, *now;
    int nvert;
    unsigned frame; /* the frame was is of, once the model's drawn */
} Trail;

static Trail PieceTrails[REMASTER_MAX_PROPS], Trails[1024];

/* The trail to write this frame's into (now), with had set if its was is the last frame's */
static Trail *trail_for(int slot, uint64_t name, int nvert, int *had) {
    Trail *t = NULL;
    int i;

    *had = 0;
    if (slot >= 0 && slot < REMASTER_MAX_PROPS) {
        t = &PieceTrails[slot];
        if (t->name != name) {
            if (t->frame != 0 && t->frame + 1 >= FrameNo) {
                t = NULL; /* another's, and it's still being drawn */
            } else {
                t->name = name;
                t->frame = 0;
            }
        }
    }
    if (t == NULL) {
        /* by name: one of the sixteen places from its own, or the one of them longest unused */
        const unsigned from = (unsigned)(name >> 40);

        for (i = 0; i < 16; i++) {
            Trail *n = &Trails[(from + (unsigned)i) % SDL_arraysize(Trails)];

            if (n->name == name && n->was != NULL) {
                t = n;
                break;
            }
            if (t == NULL || n->frame < t->frame) {
                t = n;
            }
        }
        if (t->name != name) {
            t->name = name;
            t->frame = 0;
        }
    }
    if (t->nvert != nvert || t->was == NULL) {
        float *was = realloc(t->was, sizeof(float) * 3 * (size_t)nvert);
        float *now = was != NULL ? realloc(t->now, sizeof(float) * 3 * (size_t)nvert) : NULL;

        t->was = was != NULL ? was : t->was;
        if (now == NULL) {
            t->nvert = 0;
            return NULL;
        }
        t->now = now;
        t->nvert = nvert;
        t->frame = 0;
    }
    *had = t->frame != 0 && t->frame == FrameNo - 1;
    return t;
}

/* The baked piece in that slot, for this mesh fitted so: NULL if there's no room for it */
static Baked *baked_piece(int slot, const RemasterObject *o, const RemasterMesh *m, const Fit *f) {
    Baked *b = &BakedPieces[slot];
    int v, i, j, turned = 0;

    if (b->m != m || b->changes != m->changes || b->pos != m->pos || b->nvert != m->nvert || b->look != Lit || memcmp(&b->f, f, sizeof(*f)) != 0) {
        SVECTOR *at = realloc(b->at, sizeof(*at) * (size_t)m->nvert);
        u32 *colour = at != NULL ? realloc(b->colour, sizeof(*colour) * (size_t)m->nvert) : NULL;
        uint8_t *yet = colour != NULL ? realloc(b->lit_yet, (size_t)m->nvert) : NULL;
        signed char *normal = yet != NULL ? realloc(b->normal, (size_t)m->nvert * 3) : NULL;
        uint8_t *sunward = normal != NULL ? realloc(b->sunward, (size_t)(m->ntri > 0 ? m->ntri : 1)) : NULL;

        b->at = at != NULL ? at : b->at;
        b->colour = colour != NULL ? colour : b->colour;
        b->lit_yet = yet != NULL ? yet : b->lit_yet;
        b->normal = normal != NULL ? normal : b->normal;
        b->m = NULL;
        if (sunward == NULL) {
            return NULL;
        }
        b->sunward = sunward;
        b->ntri = m->ntri;
        for (v = 0; v < m->nvert; v++) {
            place_point(m, f, v, &b->at[v]);
        }
        {
            s16 lo[3] = { 0, 0, 0 }, hi[3] = { 0, 0, 0 };

            for (v = 0; v < m->nvert; v++) {
                const s16 q[3] = { b->at[v].vx, b->at[v].vy, b->at[v].vz };

                for (i = 0; i < 3; i++) {
                    lo[i] = v == 0 || q[i] < lo[i] ? q[i] : lo[i];
                    hi[i] = v == 0 || q[i] > hi[i] ? q[i] : hi[i];
                }
            }
            for (i = 0; i < 8; i++) {
                b->box[i].vx = i & 1 ? hi[0] : lo[0];
                b->box[i].vy = i & 2 ? hi[1] : lo[1];
                b->box[i].vz = i & 4 ? hi[2] : lo[2];
                b->box[i].pad = 0;
            }
        }
        b->m = m;
        b->look = Lit;
        b->pos = m->pos;
        b->changes = m->changes;
        b->nvert = m->nvert;
        b->f = *f;
        turned = 1;
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            int d = o->view.m[i][j] - b->rot[i][j];

            turned |= d > 160 || d < -160; /* of 4096: a couple of degrees */
        }
    }
    if (turned) {
        memset(b->lit_yet, 0, (size_t)m->nvert);
        memset(b->sunward, 0, (size_t)b->ntri);
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                b->rot[i][j] = o->view.m[i][j];
            }
        }
    }
    return b;
}

/* Whether a triangle that's turned from the eye faces the sun, by its corners on the screen (cx, cy and d the game's projection):
   it's not seen, but the sun's light stops at it, so it's given to the renderer for its shadow alone. Without them a crate's
   shadow was only its top's, lying apart from it. */
static int faces_sun(const ViewPoint *a, const ViewPoint *b, const ViewPoint *c, const float sun[3], float cx, float cy, float d) {
    float kx = 1 / Squash[0], ky = 1 / Squash[1];
    float ax = (a->x - cx) * a->w * kx, ay = (a->y - cy) * a->w * ky, az = a->w * d;
    float ux = (b->x - cx) * b->w * kx - ax, uy = (b->y - cy) * b->w * ky - ay, uz = b->w * d - az;
    float vx = (c->x - cx) * c->w * kx - ax, vy = (c->y - cy) * c->w * ky - ay, vz = c->w * d - az;
    float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    float out = nx * ax + ny * ay + nz * az, to = nx * sun[0] + ny * sun[1] + nz * sun[2];

    /* (its own way out is the one away from the eye) */
    return out > 0 ? to > 0 : to < 0;
}

/* The crates' (and the fruits'): a model drawn many times over a frame, each turned the same, has its points placed and lit once for all
   of them, under its line. -1: what's drawn is by itself */
static int BakeAs = -1;

/* Where the arena is in the view, for its liquids to stay put as the view moves: the frame's first liquid piece's model's own place,
   or, for the light under water alone, its first piece's */
static const RemasterObject *PlacedOn; /* the game's model whose placed pieces are being drawn, as it stands, whichever way each is swung */

static void liquid_place(const RemasterObject *o, int liquid) {
    static u32 at;
    static int by_liquid;
    float m[3][3], in[3][3], rows[12], det;
    int i, j;

    o = PlacedOn != NULL ? PlacedOn : o;
    if (at == FrameNo && (by_liquid || !liquid)) {
        return;
    }
    at = FrameNo;
    by_liquid = liquid;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            m[i][j] = (float)o->view.m[i][j] / 4096;
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            int a = (j + 1) % 3, b = (j + 2) % 3, c = (i + 1) % 3, d = (i + 2) % 3;

            in[i][j] = m[a][c] * m[b][d] - m[a][d] * m[b][c];
        }
    }
    det = m[0][0] * in[0][0] + m[0][1] * in[1][0] + m[0][2] * in[2][0];
    if (det > -1e-6f && det < 1e-6f) {
        return;
    }
    for (i = 0; i < 3; i++) {
        float up = i == 1 ? -1.0f : 1.0f; /* (the game's y is down) */

        for (j = 0; j < 3; j++) {
            rows[i * 4 + j] = up * in[i][j] / det * (j < 2 ? Squash[j] : 1);
        }
        rows[i * 4 + 3] = -up * (in[i][0] * (float)o->view.t[0] + in[i][1] * (float)o->view.t[1] + in[i][2] * (float)o->view.t[2]) / det;
    }
    gfx_liquid(rows, Lit->level, Lit->high, Lit->play);
}

static void draw_mesh(const RemasterObject *o, const RemasterMesh *m, const Fit *f, int key, uint64_t name, int slot) {
    static ViewPoint *proj;
    static u32 *colour_room;
    static uint8_t *yet_room;
    static signed char *normal_room;
    static int room;
    const int keep = slot >= 0 ? slot : BakeAs;
    Baked *baked = keep >= 0 && keep < REMASTER_MAX_PROPS ? baked_piece(keep, o, m, f) : NULL;
    u32 *colour;
    uint8_t *lit_yet;
    signed char *normal;
    float edge[4], sun[3], pcx, pcy, pd, unsquash[3];
    Trail *trail;
    int had = 0;
    MATRIX before;
    SVECTOR centre;
    ViewPoint c;
    s32 otz, layer;
    int v, t, p;

    if (m->nvert > room) {
        ViewPoint *np = realloc(proj, sizeof(*np) * (size_t)m->nvert);
        u32 *ns = np != NULL ? realloc(colour_room, sizeof(*ns) * (size_t)m->nvert) : NULL;

        if (np != NULL) {
            proj = np;
        }
        if (ns == NULL) {
            return;
        }
        colour_room = ns;
        {
            uint8_t *ny = realloc(yet_room, (size_t)m->nvert);

            if (ny == NULL) {
                return;
            }
            yet_room = ny;
        }
        {
            signed char *nn = realloc(normal_room, (size_t)m->nvert * 3);

            if (nn == NULL) {
                return;
            }
            normal_room = nn;
        }
        room = m->nvert;
    }
    colour = baked != NULL ? baked->colour : colour_room;
    lit_yet = baked != NULL ? baked->lit_yet : yet_room;
    normal = baked != NULL ? baked->normal : normal_room;
    view_get(&before);
    view_set_rotation(&o->view);
    view_set_translation(&o->view);
    /* a piece of an arena that's wholly off the picture is left out whole, by its box's corners: each of its faces would be left
       out below, one by one, once all its points were worked out (an arena reaches far past the picture every way) */
    if (baked != NULL) {
        int off[4] = { 1, 1, 1, 1 }, front = 1;

        gfx_screen_edges(edge);
        for (v = 0; v < 8 && front; v++) {
            project_point_plain(&baked->box[v], &c);
            front = c.w > 1;
            off[0] &= c.x < edge[0];
            off[1] &= c.x > edge[1];
            off[2] &= c.y < edge[2];
            off[3] &= c.y > edge[3];
        }
        if (front && (off[0] | off[1] | off[2] | off[3])) {
            view_set_rotation(&before);
            view_set_translation(&before);
            return;
        }
    }
    if (f->liquid || (f->prop && f->each && Lit->play > 0)) {
        liquid_place(o, f->liquid != 0);
    }
    StageTime[0] -= gfx_now_ms();
    StageCount[0] += m->nvert;
    StageCount[1] += m->ntri;
    for (v = 0; v < m->nvert; v++) {
        if (baked != NULL) {
            project_point_plain(&baked->at[v], &proj[v]);
        } else {
            SVECTOR at;

            place_point(m, f, v, &at);
            project_point_plain(&at, &proj[v]);
        }
    }
    trail = trail_for(slot, name, m->nvert, &had);
    for (v = 0; trail != NULL && v < m->nvert; v++) {
        trail->now[v * 3] = proj[v].x;
        trail->now[v * 3 + 1] = proj[v].y;
        trail->now[v * 3 + 2] = proj[v].w;
    }
    StageTime[0] += gfx_now_ms();
    StageTime[1] -= gfx_now_ms();
    /* a point is lit when the first face that's drawn has it: half a model's faces are turned away or off the picture, and their
       points' light was most of the time a frame took */
    if (baked == NULL) {
        memset(lit_yet, 0, (size_t)m->nvert);
    }
    /* its place in the frame's order, as one of the game's models has it, by its middle */
    centre.vx = (s16)lrintf(f->cx);
    centre.vy = (s16)lrintf(f->foot - f->height / 2);
    centre.vz = (s16)lrintf(f->cz);
    centre.pad = 0;
    project_point(&centre, &c);
    otz = ((s32)points_order(&c, &c, &c) + o->otz_add) >> 1;
    if (otz >= o->ot_len) {
        otz = o->ot_len - 1;
    }
    /* ("back": with the view's own fill, which is put in before it: behind all the game draws there) */
    layer = f->back ? o->layer + o->ot_len : o->layer + (otz < 1 ? 1 : otz);

    /* the game's matrix's rows, each as long as the camera squashes that way (and the model's own size): taken out of a normal */
    for (v = 0; v < 3; v++) {
        float l = __builtin_sqrtf((float)o->view.m[v][0] * (float)o->view.m[v][0] + (float)o->view.m[v][1] * (float)o->view.m[v][1] +
                                  (float)o->view.m[v][2] * (float)o->view.m[v][2]);

        unsquash[v] = l > 0 ? 1 / l : 0;
    }
    gfx_screen_edges(edge);
    gfx_sun(sun);
    view_get_projection(&pcx, &pcy, &pd);
    gfx_mark_owner(name);
    gfx_own_light(1);
    draw_depth(1);
    for (p = 0; p < m->nparts; p++) {
        const RemasterPart *part = &m->parts[p];
        const RemasterImage *img = part->image >= 0 ? &m->images[part->image] : NULL;
        const GfxTex *tex = img != NULL ? picture_of(key, part->image, img) : NULL;
        /* a prop's decal (a crate's lettering, a picture with see-through texels) drawn a little nearer than the faces it lies on, so the
           two don't flicker through each other */
        float lift = f->prop && img != NULL && img->cutout ? 0.004f : 0;
        int solid = img != NULL && !img->cutout && !f->leaves && !f->liquid;

        /* a prop's part with no picture when it has others is what's not read (a blob shadow's material in another level's archive):
           left out rather than drawn white */
        if (f->prop && img == NULL && m->nimages > 0) {
            continue;
        }

        for (t = part->first; t < part->first + part->count; t++) {
            const uint32_t *i = &m->tri[t * 3];
            const ViewPoint *a = &proj[i[0]], *b = &proj[i[1]], *c = &proj[i[2]];
            ViewPoint q[3];
            u32 rgba[3];
            signed char normals[3][3];
            unsigned char sway[3] = { 0, 0, 0 };
            float uv[6], du, dw, was[9];
            int j, shadow_only = 0;

            /* what can't be seen is left here, before any more is worked out for it: behind the eye, off the picture, or a
               solid part's face turned away (draw_remaster_tri has the same tests) */
            if (a->w > 1 && b->w > 1 && c->w > 1) {
                if ((a->x < edge[0] && b->x < edge[0] && c->x < edge[0]) || (a->x > edge[1] && b->x > edge[1] && c->x > edge[1]) ||
                    (a->y < edge[2] && b->y < edge[2] && c->y < edge[2]) || (a->y > edge[3] && b->y > edge[3] && c->y > edge[3])) {
                    continue;
                }
                if (solid && (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y) > 0) {
                    /* turned away: only its shadow, if the sun's on it. Not a piece of an arena's (CRASHBASH_REMASTER_BACKS=1: those
                       too, for a test): its faces towards the eye stop the sun nearly as well, the sun being behind the eye, and
                       an arena's were an eighth of a frame's triangles, each of which the renderer sorts and builds like any other */
                    if (baked != NULL && f->each) {
                        static int backs = -1;

                        if (backs < 0) {
                            const char *e = getenv("CRASHBASH_REMASTER_BACKS");

                            backs = e != NULL && e[0] == '1';
                        }
                        if (!backs) {
                            continue;
                        }
                        if (baked->sunward[t] == 0) {
                            baked->sunward[t] = faces_sun(a, b, c, sun, pcx, pcy, pd) ? 1 : 2;
                        }
                        if (baked->sunward[t] == 2) {
                            continue;
                        }
                    } else if (!faces_sun(a, b, c, sun, pcx, pcy, pd)) {
                        continue;
                    }
                    shadow_only = 1;
                }
            } else if (a->w <= 1 && b->w <= 1 && c->w <= 1) {
                continue;
            }
            /* where it was, a frame ago (a decal lifted off its face as it is now) */
            for (j = 0; had && j < 3; j++) {
                was[j * 3] = trail->was[i[j] * 3];
                was[j * 3 + 1] = trail->was[i[j] * 3 + 1];
                was[j * 3 + 2] = trail->was[i[j] * 3 + 2] * (1 - lift);
            }
            if (shadow_only) {
                static const signed char None[3][3];
                u32 none[3] = { 0, 0, 0 };
                float nowhere[6] = { 0, 0, 0, 0, 0, 0 };

                if (f->each) {
                    const ViewPoint *last = a->sz > b->sz ? (a->sz > c->sz ? a : c) : (b->sz > c->sz ? b : c);
                    s32 far = (s32)points_order(last, last, last);

                    otz = (far + o->otz_add) >> 1;
                    if (otz >= o->ot_len) {
                        otz = o->ot_len - 1;
                    }
                    /* ("back": with the view's own fill, which is put in before it: behind all the game draws there) */
                    layer = f->back ? o->layer + o->ot_len : o->layer + (otz < 1 ? 1 : otz);
                }
                q[0] = *a;
                q[1] = *b;
                q[2] = *c;
                StageCount[3]++;
                draw_remaster_tri(layer, q, none, None, tex, nowhere, name, t, solid, 1, had ? was : NULL);
                continue;
            }
            for (j = 0; j < 3; j++) {
                if (!lit_yet[i[j]]) {
                    float light[3];

                    lit_yet[i[j]] = 1;
                    light_point(o, m, f, unsquash, (int)i[j], light, &normal[i[j] * 3]);
                    colour[i[j]] = lit(m->rgba[i[j]], light, tex != NULL);
                    if (f->liquid) {
                        int r = (int)(f->wet[0] * 255), g = (int)(f->wet[1] * 255), b = (int)(f->wet[2] * 255);

                        colour[i[j]] = (u32)(r > 255 ? 255 : r) | (u32)(g > 255 ? 255 : g) << 8 | (u32)(b > 255 ? 255 : b) << 16;
                    }
                }
            }
            if (f->each) {
                /* as draw_verts orders one of the game's own faces, but by its farthest point: a face of another game's ground
                   can be far wider than the game's, and what lies on it (a shadow, which the game draws) is nearer than that */
                const ViewPoint *last = a->sz > b->sz ? (a->sz > c->sz ? a : c) : (b->sz > c->sz ? b : c);
                s32 far = (s32)points_order(last, last, last);

                otz = (far + o->otz_add) >> 1;
                if (otz >= o->ot_len) {
                    otz = o->ot_len - 1;
                }
                /* ("back": with the view's own fill, which is put in before it: behind all the game draws there) */
                layer = f->back ? o->layer + o->ot_len : o->layer + (otz < 1 ? 1 : otz);
            }
            /* a picture repeated past its edge: the triangle moved back to the first copy (it's in the atlas, which doesn't repeat) */
            du = m->uv[i[0] * 2] < m->uv[i[1] * 2] ? m->uv[i[0] * 2] : m->uv[i[1] * 2];
            du = du < m->uv[i[2] * 2] ? du : m->uv[i[2] * 2];
            dw = m->uv[i[0] * 2 + 1] < m->uv[i[1] * 2 + 1] ? m->uv[i[0] * 2 + 1] : m->uv[i[1] * 2 + 1];
            dw = dw < m->uv[i[2] * 2 + 1] ? dw : m->uv[i[2] * 2 + 1];
            du = (float)(int)du - (du < (float)(int)du ? 1 : 0); /* floor */
            dw = (float)(int)dw - (dw < (float)(int)dw ? 1 : 0);
            for (j = 0; j < 3; j++) {
                float u = m->uv[i[j] * 2] - du, w = m->uv[i[j] * 2 + 1] - dw;

                q[j] = proj[i[j]];
                q[j].w -= lift * q[j].w;
                rgba[j] = colour[i[j]];
                normals[j][0] = normal[i[j] * 3];
                normals[j][1] = normal[i[j] * 3 + 1];
                normals[j][2] = normal[i[j] * 3 + 2];
                if (f->sway > 0) {
                    /* in the wind: not at its foot, wholly from SWAY_TALL up it */
                    float up = (m->pos[i[j] * 3 + 1] - f->my) * f->ky * (1.0f / SWAY_TALL);

                    up = up < 0 ? 0 : up > 1 ? 1 : up;
                    up = (up * up * 0.6f + up * 0.4f) * f->sway;
                    sway[j] = (unsigned char)(up > 1 ? 127 : (int)(up * 127.0f));
                }
                u = u < 0 ? 0 : u > 1 ? 1 : u;
                w = w < 0 ? 0 : w > 1 ? 1 : w;
                uv[j * 2] = tex != NULL ? u * (float)img->w : 0;
                uv[j * 2 + 1] = tex != NULL ? w * (float)img->h : 0;
            }
            StageCount[2]++;
            if (f->liquid || f->bob > 0) {
                sway[0] = sway[1] = sway[2] = (unsigned char)(256 - (f->liquid ? f->liquid : 100 + (int)(27 * (f->bob > 1 ? 1 : f->bob))));
            }
            if (f->sway > 0 || f->liquid || f->bob > 0) {
                gfx_sway(sway);
            }
            draw_remaster_tri(layer, q, rgba, normals, tex, uv, name, t, solid, 0, had ? was : NULL);
        }
    }
    StageTime[1] += gfx_now_ms();
    /* this frame's places are the next's last */
    if (trail != NULL) {
        float *swap = trail->was;

        trail->was = trail->now;
        trail->now = swap;
        trail->frame = FrameNo;
    }
    draw_depth(0);
    gfx_own_light(0);
    view_set_rotation(&before);
    view_set_translation(&before);
}

/* A fire on a placed piece's top (model.h, "fire"; a torch's bowl), from Nitro-Fueled's own pictures of one, each on a card that
   faces the eye and is added to what's behind it (draw_remaster_glow): the flame's body standing in the bowl, and puffs of fire
   that rise off it one after another, each smaller and dimmer as it goes. And its light on what's round it (gfx_light).
   For the pictures between two frames, each card's corners are kept from one frame to the next, and so is which of its
   picture's frames it showed and how bright: a flame is another picture every frame, and held still between them it stepped
   at the game's 30 a second in a picture drawn at 60 or 120. The last frame's picture is drawn again on the card, going out
   as this frame's comes up (draw_remaster_was_colour), so the flame changes in every picture. A fire's record is its name's,
   the game's object's: by the props' line, a fire the game draws for several of its objects in a frame (a rocket's, a
   walking fire's) had one for them all, and the first slid from another's place while the rest stood still. */
#define FIRE_PUFFS 3
#define FIRE_CARDS 8
typedef struct {
    uint64_t name;
    float was[FIRE_CARDS][12];
    u32 lit[FIRE_CARDS];   /* each card's colour */
    short shown[FIRE_CARDS]; /* and which frame of its picture it showed */
    uint8_t had[FIRE_CARDS];
    unsigned frame;
    int32_t at[3]; /* where its model's origin was in the view (a rocket's flame: whether it flies) */
    float burn;    /* and how much of its flame is lit, 0 to 1 */
    uint8_t flew;  /* how many frames running it's flown, to 2 */
    /* a torch's bowl (fire_bowl), and the model fitted so that it was found in */
    float bowl[4];
    const float *bowl_pos;
    int bowl_changes;
    Fit bowl_fit;
} Fire;

static Fire Fires[1024];

/* The record of the fire of that name, its cards forgotten if it wasn't drawn in the last frame: one of the sixteen places
   from its name's own, or the one of them longest undrawn. NULL if they're all other fires' that are still burning. */
static Fire *fire_for(uint64_t name) {
    const unsigned from = (unsigned)(name >> 40);
    Fire *f = NULL;
    int i;

    for (i = 0; i < 16; i++) {
        Fire *n = &Fires[(from + (unsigned)i) % SDL_arraysize(Fires)];

        if (n->name == name && n->frame != 0) {
            f = n;
            break;
        }
        if (f == NULL || n->frame < f->frame) {
            f = n;
        }
    }
    if (f->name != name || f->frame == 0) {
        if (f->frame != 0 && f->frame + 1 >= FrameNo) {
            return NULL;
        }
        memset(f, 0, sizeof(*f));
        f->name = name;
    }
    if (f->frame + 1 != FrameNo) {
        memset(f->had, 0, sizeof(f->had));
    }
    return f;
}

/* Where a piece's fire burns, in the game's model: the middle of its bowl (across, up and away) and how wide the bowl is. A
   fire stood over the middle of the piece's box and was as wide as the box: right for a torch, which is a bowl on a post, but
   a brazier is a dish on an arm out from its post, with feet wider than the dish, and its fire hung in the air beside the
   post, three times the dish's size. The bowl is what the piece has lying flat near its top: its triangles in the top
   quarter of its height, each counted by how much ground it covers (a dish's coals and its underside; a post's sides and a
   rim's cover none). Their middle is the bowl's, and their spread its width (a disc's points are 0.7 of its radius from its
   middle, taken together); then again twice with only what's within that of the middle, so an arm's beam beside the dish
   doesn't pull the fire towards it. With none, the box's. */
static void fire_bowl(const RemasterMesh *m, const Fit *f, float box_wide, float box_top, float bowl[4]) {
    double sum = 0, mid[3] = { 0, 0, 0 }, wide = 0;
    float top = 0, foot = 0;
    SVECTOR *at = m->nvert > 0 && m->ntri > 0 ? malloc(sizeof(*at) * (size_t)m->nvert) : NULL;
    int v, t, pass;

    bowl[0] = f->cx;
    bowl[1] = box_top;
    bowl[2] = f->cz;
    bowl[3] = box_wide;
    if (at == NULL) {
        return;
    }
    for (v = 0; v < m->nvert; v++) {
        place_point(m, f, v, &at[v]);
        /* (up is less) */
        top = v == 0 || at[v].vy < top ? at[v].vy : top;
        foot = v == 0 || at[v].vy > foot ? at[v].vy : foot;
    }
    for (pass = 0; pass < 6; pass++) {
        /* (even: the middle of what counts; odd: its spread) */
        const double reach = pass < 2 ? 1e30 : wide * 0.65 * wide * 0.65;
        double now = 0, to[3] = { 0, 0, 0 }, spread = 0;

        for (t = 0; t < m->ntri; t++) {
            const SVECTOR *a = &at[m->tri[t * 3]], *b = &at[m->tri[t * 3 + 1]], *c = &at[m->tri[t * 3 + 2]];
            const double x = (a->vx + b->vx + c->vx) / 3.0, y = (a->vy + b->vy + c->vy) / 3.0, z = (a->vz + b->vz + c->vz) / 3.0;
            /* how much ground it covers */
            double flat = ((double)(b->vx - a->vx) * (c->vz - a->vz) - (double)(c->vx - a->vx) * (b->vz - a->vz)) / 2;

            flat = flat < 0 ? -flat : flat;
            if (y > top + (foot - top) * 0.25f || (x - mid[0]) * (x - mid[0]) + (z - mid[2]) * (z - mid[2]) > reach) {
                continue;
            }
            now += flat;
            to[0] += x * flat;
            to[1] += y * flat;
            to[2] += z * flat;
            spread += ((x - mid[0]) * (x - mid[0]) + (z - mid[2]) * (z - mid[2])) * flat;
        }
        if (now < 1) {
            break;
        }
        if (pass % 2 == 0) {
            mid[0] = to[0] / now;
            mid[1] = to[1] / now;
            mid[2] = to[2] / now;
            sum = now;
        } else {
            wide = 2 * 1.4142 * sqrt(spread / now);
        }
    }
    free(at);
    if (sum >= 1 && wide > 1) {
        bowl[0] = (float)mid[0];
        bowl[1] = (float)mid[1];
        bowl[2] = (float)mid[2];
        /* (never wider than the piece) */
        bowl[3] = (float)wide < box_wide ? (float)wide : box_wide;
    }
}

/* (up: which way on the picture is up for the card, a unit, and how many of the screen's units across are one of them down, as
   the game's screen isn't square; or NULL for the screen's own up) */
static void fire_card(Fire *fire, int card, uint64_t name, s32 layer, const GfxTex *tex, const ViewPoint *c, float hx, float hy, int frame,
                      int flip, const float tint[3], int across, const float up[3]) {
    static const float Corner[4][2] = { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
    static const int Tri[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
    /* (across: how many frames a side the picture has) */
    const float side = (float)(tex->w / across);
    float now[12];
    int had = fire != NULL && fire->had[card], i, t, pass;
    u32 rgba = 0xFF000000u;

    /* (128 is the picture's own colour, 255 twice as bright) */
    for (i = 0; i < 3; i++) {
        int level = (int)(tint[i] * 128.0f);

        rgba |= (u32)(level < 0 ? 0 : level > 255 ? 255 : level) << (i * 8);
    }
    for (i = 0; i < 4; i++) {
        /* (across the card is a quarter turn from up it; a corner's second is down the card) */
        const float ux = up != NULL ? up[0] : 0, uy = up != NULL ? up[1] : -1, k = up != NULL ? up[2] : 1;

        now[i * 3] = c->x + Corner[i][0] * hx * -uy - Corner[i][1] * hy * ux * k;
        now[i * 3 + 1] = c->y + Corner[i][0] * hx * ux / k - Corner[i][1] * hy * uy;
        now[i * 3 + 2] = c->w;
    }
    /* the last frame's picture going out (if it's another), then this frame's coming up: both from where the card was */
    for (pass = had && fire->shown[card] != frame ? 0 : 1; pass < 2; pass++) {
        const int shows = pass == 0 ? fire->shown[card] : frame;
        const float u0 = (float)(shows % across) * side, v0 = (float)(shows / across) * side;

        for (t = 0; t < 2; t++) {
            ViewPoint q[3];
            float uv[6], was[9];

            for (i = 0; i < 3; i++) {
                int k = Tri[t][i];

                q[i] = *c;
                q[i].x = now[k * 3];
                q[i].y = now[k * 3 + 1];
                /* (a texel in from the frame's edge: the next frame is beside it) */
                uv[i * 2] = u0 + (Corner[k][0] > 0 ? side - 2 : 1);
                uv[i * 2 + 1] = v0 + ((Corner[k][1] > 0) != (flip != 0) ? side - 2 : 1);
                if (had) {
                    memcpy(&was[i * 3], &fire->was[card][k * 3], sizeof(float) * 3);
                }
            }
            if (had) {
                /* (the same picture as the last frame's: from how bright it was) */
                draw_remaster_was_colour(pass == 0 || fire->shown[card] == frame ? fire->lit[card] : 0);
            }
            draw_remaster_glow(layer, q, pass == 0 ? 0xFF000000u : rgba, tex, uv, name, card * 4 + pass * 2 + t, had ? was : NULL);
        }
    }
    if (fire != NULL) {
        memcpy(fire->was[card], now, sizeof(now));
        fire->lit[card] = rgba & 0x00FFFFFFu;
        fire->shown[card] = (short)frame;
        fire->had[card] = 1;
    }
}

static void draw_fire(const RemasterObject *o, const RemasterMesh *m, const RemasterFit *fit, const Fit *f, int slot, uint64_t name) {
    Fire *const fire = fire_for(name);
    /* (the body's picture is a pale yellow: made a fire's orange. Two cards of it are added to what's behind and the puffs to
       them, so each is well under the picture's own brightness: at 1.9 of it the red, the green and half the blue were all at
       their most across the whole flame, and it was a white-yellow blob with no flame's shape in it.) */
    static const float BodyTint[3] = { 1.35f, 0.52f, 0.14f };
    const RemasterImage *body = remaster_fire_image(0), *puffs = remaster_fire_image(1);
    const GfxTex *tb, *tp;
    /* how wide the bowl is, and where its top is (y is down) */
    float wide = (fit->max[0] - fit->min[0]) * f->kx, top = f->foot - (fit->max[1] - fit->min[1]) * f->ky;
    float len[3], pcx, pcy, pd, per, up[3], bowl[4];
    MATRIX before;
    SVECTOR at;
    ViewPoint c;
    s32 otz, layer;
    int i, card = 0;

    if (body == NULL || puffs == NULL || slot < 0 || slot >= REMASTER_MAX_PROPS || wide <= 0) {
        return;
    }
    tb = gfx_texture_art(0x52454D4649524530ULL, body->rgba, body->w, body->h, body->w, body->h);
    tp = gfx_texture_art(0x52454D4649524531ULL, puffs->rgba, puffs->w, puffs->h, puffs->w, puffs->h);
    if (tb == NULL || tp == NULL) {
        return;
    }
    /* the bowl, found once for the model as it's fitted */
    if (fire != NULL && fire->bowl_pos == m->pos && fire->bowl_changes == m->changes && memcmp(&fire->bowl_fit, f, sizeof(*f)) == 0) {
        memcpy(bowl, fire->bowl, sizeof(bowl));
    } else {
        fire_bowl(m, f, wide, top, bowl);
        if (fire != NULL) {
            memcpy(fire->bowl, bowl, sizeof(bowl));
            fire->bowl_pos = m->pos;
            fire->bowl_changes = m->changes;
            fire->bowl_fit = *f;
        }
    }
    wide = bowl[3] * fit->fire;
    top = bowl[1];
    view_get(&before);
    view_set_rotation(&o->view);
    view_set_translation(&o->view);
    view_get_projection(&pcx, &pcy, &pd);
    /* the game's matrix's rows are as long as the camera squashes each way (and the model's own size): a length of the piece's is
       that many times as long on the picture */
    for (i = 0; i < 3; i++) {
        len[i] = __builtin_sqrtf((float)o->view.m[i][0] * (float)o->view.m[i][0] + (float)o->view.m[i][1] * (float)o->view.m[i][1] +
                                 (float)o->view.m[i][2] * (float)o->view.m[i][2]) / 4096.0f;
    }
    at.vx = (s16)lrintf(bowl[0]);
    at.vz = (s16)lrintf(bowl[2]);
    at.pad = 0;
    /* its place in the frame's order, as the piece's own */
    at.vy = (s16)lrintf(top);
    project_point(&at, &c);
    otz = ((s32)points_order(&c, &c, &c) + o->otz_add) >> 1;
    if (otz >= o->ot_len) {
        otz = o->ot_len - 1;
    }
    layer = o->layer + (otz < 1 ? 1 : otz);
    /* which way is up on the picture where the fire is: from the bowl to a point over it. The eye looks down into an arena,
       so what stands upright leans away from the picture's middle, the more the nearer its sides (a post at a wide picture's
       edge by 30 degrees), and a flame upright on the screen stood beside its bowl there, off its outer side. */
    {
        ViewPoint foot, over;

        project_point_plain(&at, &foot);
        at.vy = (s16)lrintf(top - wide * 2);
        project_point_plain(&at, &over);
        /* (on the picture, not the game's screen, whose units are wider than they're high) */
        up[2] = len[1] > 1e-6f ? len[0] / len[1] : 1;
        up[0] = (over.x - foot.x) / up[2];
        up[1] = over.y - foot.y;
        per = __builtin_sqrtf(up[0] * up[0] + up[1] * up[1]);
        if (foot.w > 1 && over.w > 1 && per > 1e-3f) {
            up[0] /= per;
            up[1] /= per;
        } else {
            up[0] = 0;
            up[1] = -1;
        }
    }
    draw_depth(1);
    /* the body: two of its frames at once, a step apart, so it's never the same shape twice running */
    at.vy = (s16)lrintf(top - wide * 0.62f);
    project_point_plain(&at, &c);
    if (c.w > 1) {
        per = pd / c.w;
        for (i = 0; i < 2; i++) {
            int n = (int)((FrameNo + (unsigned)slot * 13 + (unsigned)i * 29) % 64);

            /* (kept upside down, the last row first) */
            fire_card(fire, card++, name, layer, tb, &c, wide * 0.95f * len[0] * per, wide * 1.2f * len[1] * per,
                      (REMASTER_FIRE_FRAMES - 1 - n / REMASTER_FIRE_FRAMES) * REMASTER_FIRE_FRAMES + n % REMASTER_FIRE_FRAMES, 1, BodyTint,
                      REMASTER_FIRE_FRAMES, up);
        }
        /* its light, from the middle of the flame: warm, and as far as a few torches' lengths */
        gfx_light(name, c.x, c.y, c.w, wide * 7.0f * len[2], 2.6f, 1.25f, 0.42f);
    }
    card = 2;
    /* the puffs: each rises from the bowl over a second or so, and the next of the picture's frames starts where it left */
    for (i = 0; i < FIRE_PUFFS; i++) {
        unsigned life = 26, tick = FrameNo + (unsigned)slot * 7 + (unsigned)i * (life / FIRE_PUFFS + 1), round = tick / life;
        float age = (float)(tick % life) / (float)life, size = wide * (0.62f - 0.3f * age);
        float fade = (age < 0.15f ? age / 0.15f : 1) * (1 - age) * (1 - age);
        /* (which way it leans as it goes, by its number) */
        float lean = (float)((int)((round * 2654435761u + (unsigned)i * 40503u + (unsigned)slot * 9973u) >> 24 & 0xFF) - 128) / 128.0f;

        at.vx = (s16)lrintf(bowl[0] + lean * wide * 0.16f * age);
        at.vy = (s16)lrintf(top - wide * (0.3f + 1.25f * age));
        project_point_plain(&at, &c);
        /* (one that starts again from the bowl isn't the one that went out at the top) */
        if (fire != NULL && tick % life == 0) {
            fire->had[card] = 0;
        }
        if (c.w > 1) {
            per = pd / c.w;
            float tint[3] = { 0.95f * fade, 0.62f * fade, 0.38f * fade };

            fire_card(fire, card, name, layer, tp, &c, size * len[0] * per, size * 1.25f * len[1] * per,
                      (int)((round * 23 + (unsigned)i * 17 + (unsigned)slot * 5 + tick % life) % 64), 0, tint, REMASTER_FIRE_FRAMES, up);
        }
        card++;
    }
    draw_depth(0);
    if (fire != NULL) {
        fire->frame = FrameNo;
    }
    view_set_rotation(&before);
    view_set_translation(&before);
}

/* A rocket's flame ("trail="): Nitro-Fueled's puffs of fire on cards one behind another from its nozzle, each smaller and redder
   than the last, a glow where they start, and their light */
#define TRAIL_PUFFS 6
#define TRAIL_FAST 34.0f /* in the view's units, a frame: slower isn't flying */
static void draw_trail(const RemasterObject *o, const RemasterFit *fit, uint64_t name) {
    Fire *const fire = fire_for(name);
    const RemasterImage *puffs = remaster_fire_image(1), *glow = remaster_burst_image(REMASTER_BURST_GLOW);
    const float *l = fit->trail_at;
    const GfxTex *tp, *tg;
    float len = 0, pcx, pcy, pd, moved = 0, ahead = 0, long_ = 0;
    MATRIX before;
    SVECTOR at;
    ViewPoint c;
    s32 otz, layer;
    int i, was_there;
    /* (each rocket's flickers its own way) */
    const unsigned own = (unsigned)(name >> 48);

    if (puffs == NULL || glow == NULL || fire == NULL) {
        return;
    }
    tp = gfx_texture_art(0x52454D4649524531ULL, puffs->rgba, puffs->w, puffs->h, puffs->w, puffs->h);
    tg = gfx_texture_art(0x52454D4C414D5030ULL, glow->rgba, glow->w, glow->h, glow->w, glow->h);
    if (tp == NULL || tg == NULL) {
        return;
    }
    /* how far it's come since the last frame, in the view (its name is its game object's: instance_of), and how much of that
       was the way its nose points: from the flame's far end to its near one, through the game's matrix */
    was_there = fire->frame != 0 && fire->frame + 1 == FrameNo;
    for (i = 0; i < 3; i++) {
        const float e = (float)(o->view.t[i] - fire->at[i]);
        const float nose = ((float)o->view.m[i][0] * (l[0] - l[3]) - (float)o->view.m[i][1] * (l[1] - l[4]) + (float)o->view.m[i][2] * (l[2] - l[5])) / 4096.0f;

        moved += e * e;
        ahead += e * nose;
        long_ += nose * nose;
        fire->at[i] = o->view.t[i];
    }
    fire->frame = FrameNo;
    for (i = 0; i < 3; i++) {
        len = fmaxf(len, __builtin_sqrtf((float)o->view.m[i][0] * (float)o->view.m[i][0] + (float)o->view.m[i][1] * (float)o->view.m[i][1] +
                                         (float)o->view.m[i][2] * (float)o->view.m[i][2]) / 4096.0f);
    }
    moved = __builtin_sqrtf(moved);
    ahead = long_ > 1e-6f ? ahead / __builtin_sqrtf(long_) : 0;
    /* It burns while it flies, and it flies nose first: the game's model of a rocket in flight is the one that lies there to be
       picked up and that a hero carries, and those had a flame too, which went on and off as the one lying there bobbed. So
       not by whether it moved at all, but by whether it went straight the way it points and faster than a hero carries it,
       two frames running. (Measured: a Pogo level's rocket in flight goes 115 units a frame and a tank's shot 43 to 64, both
       dead ahead. One that bobs on its tile goes up to 42 and one falling in 118, but across the way they point; one a hero
       hops with up to 79, a tenth or more off it; one a hero walks with points ahead too, at 18 to 25.) It comes up and goes
       out over a few frames. */
    if (was_there && ahead > len * TRAIL_FAST && ahead > moved * 0.97f) {
        fire->flew += fire->flew < 2;
    } else {
        fire->flew = 0;
    }
    if (fire->flew >= 2) {
        fire->burn = fminf(1, fire->burn + 0.34f);
    } else {
        fire->burn = was_there ? fmaxf(0, fire->burn - 0.25f) : 0;
    }
    if (fire->burn <= 0) {
        memset(fire->had, 0, sizeof(fire->had));
        return;
    }
    view_get(&before);
    view_set_rotation(&o->view);
    view_set_translation(&o->view);
    view_get_projection(&pcx, &pcy, &pd);
    at.vx = (s16)lrintf(l[0]);
    at.vy = (s16)lrintf(-l[1]);
    at.vz = (s16)lrintf(l[2]);
    at.pad = 0;
    project_point(&at, &c);
    otz = ((s32)points_order(&c, &c, &c) + o->otz_add) >> 1;
    if (otz >= o->ot_len) {
        otz = o->ot_len - 1;
    }
    layer = o->layer + (otz < 1 ? 1 : otz);
    draw_depth(1);
    for (i = 0; i <= TRAIL_PUFFS; i++) {
        /* (the first is the glow; each puff flickers in and out along its length a little) */
        float shake = (float)((FrameNo * 7 + (unsigned)i * 5 + own * 3) % 8) / 8 - 0.5f;
        float far = i == 0 ? 0 : SDL_clamp(((float)(i - 1) + shake * 0.6f) / (TRAIL_PUFFS - 1), 0, 1), dim = i == 0 ? 0.4f : 1 - far * 0.55f;
        /* (the glow no wider than the flame's first puff: at 2.2 of its width and over half as bright, with six puffs added
           over it, it was a white ball the size of a hero) */
        float size = l[6] * (i == 0 ? 1.6f : 1.7f - 0.8f * far), per, tint[3];

        at.vx = (s16)lrintf(l[0] + (l[3] - l[0]) * far);
        at.vy = (s16)lrintf(-(l[1] + (l[4] - l[1]) * far));
        at.vz = (s16)lrintf(l[2] + (l[5] - l[2]) * far);
        project_point_plain(&at, &c);
        if (c.w <= 1) {
            continue;
        }
        per = pd / c.w;
        dim *= fire->burn;
        tint[0] = l[7] * 0.01f * dim;
        tint[1] = l[8] * 0.01f * dim * (1 - far * 0.45f);
        tint[2] = l[9] * 0.01f * dim * (1 - far * 0.3f);
        fire_card(fire, i, name, layer, i == 0 ? tg : tp, &c, size * len * per, size * len * per,
                  i == 0 ? 0 : (int)((FrameNo + (unsigned)i * 5 + own * 7) % 24), 0, tint, i == 0 ? 1 : REMASTER_FIRE_FRAMES, NULL);
        if (i == 1) {
            gfx_light(name, c.x, c.y, c.w, l[6] * 9.0f * len, l[7] * 0.018f * fire->burn, l[8] * 0.014f * fire->burn, l[9] * 0.01f * fire->burn);
        }
    }
    draw_depth(0);
    view_set_rotation(&before);
    view_set_translation(&before);
}

/* A lamp on a placed piece (model.h, "lamp="): a steady light on what's round it (gfx_lamp) and a soft glow where it is, Nitro-
   Fueled's own picture of one on a card that faces the eye, added to what's behind it. A lamp post's, a lit window's, a sign's. */
static void draw_lamp(const RemasterObject *o, const RemasterFit *fit, const Fit *f, int slot, uint64_t name) {
    Fire *const fire = fire_for(name);
    const RemasterImage *glow = remaster_burst_image(REMASTER_BURST_GLOW);
    const float *l = fit->lamp_at;
    float tall = (fit->max[1] - fit->min[1]) * f->ky, len[3], pcx, pcy, pd;
    const GfxTex *tex;
    MATRIX before;
    SVECTOR at;
    ViewPoint c;
    s32 otz, layer;
    int i;

    if (slot < 0 || slot >= REMASTER_MAX_PROPS) {
        return;
    }
    tex = glow != NULL ? gfx_texture_art(0x52454D4C414D5030ULL, glow->rgba, glow->w, glow->h, glow->w, glow->h) : NULL;
    view_get(&before);
    view_set_rotation(&o->view);
    view_set_translation(&o->view);
    view_get_projection(&pcx, &pcy, &pd);
    for (i = 0; i < 3; i++) {
        len[i] = __builtin_sqrtf((float)o->view.m[i][0] * (float)o->view.m[i][0] + (float)o->view.m[i][1] * (float)o->view.m[i][1] +
                                 (float)o->view.m[i][2] * (float)o->view.m[i][2]) / 4096.0f;
    }
    at.vx = (s16)lrintf(f->cx + l[5]);
    at.vy = (s16)lrintf(f->foot - tall * l[3]);
    at.vz = (s16)lrintf(f->cz + l[6]);
    at.pad = 0;
    project_point(&at, &c);
    otz = ((s32)points_order(&c, &c, &c) + o->otz_add) >> 1;
    if (otz >= o->ot_len) {
        otz = o->ot_len - 1;
    }
    layer = o->layer + (otz < 1 ? 1 : otz);
    project_point_plain(&at, &c);
    if (c.w > 1) {
        float per = pd / c.w, tint[3] = { l[0] * 0.0042f, l[1] * 0.0042f, l[2] * 0.0042f };

        if (tex != NULL && l[7] > 0) {
            draw_depth(1);
            fire_card(fire, 0, name, layer, tex, &c, l[7] * len[0] * per, l[7] * len[1] * per, 0, 0, tint, 1, NULL);
            draw_depth(0);
        }
        gfx_lamp(name, c.x, c.y, c.w, l[4] * tall * len[2], l[0] * 0.01f, l[1] * 0.01f, l[2] * 0.01f);
    }
    if (fire != NULL) {
        fire->frame = FrameNo;
    }
    view_set_rotation(&before);
    view_set_translation(&before);
}

/* An arena's pieces: every placed line of the game's model (model.h, "box="), each fitted to its own box within the model */
/* A piece that takes the colour the game paints its quad ("paint="): its tint times that colour */
static void paint_tint(const RemasterObject *o, const RemasterFit *fit, float tint[3]) {
    float c[3], grey;
    int i;

    if (fit->paint <= 0 || o->paint == 0) {
        return;
    }
    for (i = 0; i < 3; i++) {
        c[i] = (float)(o->paint >> (i * 8) & 0xFF) / 255.0f;
    }
    grey = (c[0] + c[1] + c[2]) / 3;
    for (i = 0; i < 3; i++) {
        float from = fit->paint_from[0] >= 0 ? fit->paint_from[i] / 255.0f : grey;
        float v = from + (c[i] - from) * fit->paint_strength;

        tint[i] *= (v > 0 ? v : 0) * fit->paint;
    }
}

/* Whether a line with "when=" is for the picture the game has on that quad now */
static int when_now(const RemasterObject *o, const RemasterFit *fit) {
    int k, lo = 255, hi = 0, same = 1;

    for (k = 0; k < 3; k++) {
        int c = (int)(o->paint >> (k * 8) & 0xFF), want = (int)(fit->when >> (16 - k * 8) & 0xFF);

        lo = c < lo ? c : lo;
        hi = c > hi ? c : hi;
        same &= abs(c - want) <= 2;
    }
    return o->paint != 0 && (fit->whens == 2 ? lo * 100 < hi * 42 : same);
}

/* (Jungle Bash's haze, its look's: the floor's far edge is about 7,400 from the eye, the ziggurat 8,500, the walls behind it 10,000 and
   more) */

/* An arena's sky ("sky=N"): its picture on the inside of a cube round the eye, turned as the model it's on is and moved by nothing.
   Each side is N copies of the picture across, in cells of half a copy. Where its corners were is kept for the pictures between
   two steps. The cells behind the eye, or partly, are left out: those are never in the picture. */
#define SKY_CELLS 16
static void draw_sky(const RemasterObject *o, const RemasterMesh *m, const RemasterFit *fit, int prop, uint64_t name) {
    static float was[6][SKY_CELLS + 1][SKY_CELLS + 1][3];
    static unsigned was_frame[6];
    static uint64_t was_name[6];
    static const signed char Flat[3][3] = { { 0, 0, -127 }, { 0, 0, -127 }, { 0, 0, -127 } };
    static const float FAR_OFF = 16000;
    /* a sky of a picture a side: which way each side is, and its picture's own right and up there */
    static const signed char Faces[6][3][3] = {
        { { 0, 0, 1 }, { 1, 0, 0 }, { 0, -1, 0 } },   { { 1, 0, 0 }, { 0, 0, -1 }, { 0, -1, 0 } }, { { 0, 0, -1 }, { -1, 0, 0 }, { 0, -1, 0 } },
        { { -1, 0, 0 }, { 0, 0, 1 }, { 0, -1, 0 } }, { { 0, -1, 0 }, { 1, 0, 0 }, { 0, 0, -1 } },  { { 0, 1, 0 }, { 1, 0, 0 }, { 0, 0, 1 } },
    };
    int cells = fit->face > 0 ? 8 : (int)fit->sky * 2, side, i, j, k, t;
    const GfxTex *tex = m->nimages > 0 ? picture_of(16 + remaster_prop_pictures(prop), 0, &m->images[0]) : NULL;
    float cx, cy, distance;
    uint32_t rgba = 0xFF000000u, colour[3];

    cells = cells < 2 ? 2 : cells > SKY_CELLS ? SKY_CELLS : cells;
    if (tex == NULL) {
        return;
    }
    view_get_projection(&cx, &cy, &distance);
    for (i = 0; i < 3; i++) {
        int level = (int)(128 * fit->shade * fit->tint[i]);

        rgba |= (uint32_t)(level < 0 ? 0 : level > 255 ? 255 : level) << (i * 8);
    }
    colour[0] = colour[1] = colour[2] = rgba;
    gfx_unlit(1);
    for (side = fit->face > 0 ? fit->face - 1 : 0; side < (fit->face > 0 ? fit->face : 6); side++) {
        ViewPoint at[SKY_CELLS + 1][SKY_CELLS + 1];
        float now[SKY_CELLS + 1][SKY_CELLS + 1][3];
        int axis = side / 2, had = was_name[side] == name && was_frame[side] + 1 == FrameNo;

        for (j = 0; j <= cells; j++) {
            for (i = 0; i <= cells; i++) {
                float d[3], v[3];
                ViewPoint *p = &at[j][i];

                d[axis] = side & 1 ? 1.0f : -1.0f;
                d[(axis + 1) % 3] = (float)i * 2 / (float)cells - 1;
                d[(axis + 2) % 3] = (float)j * 2 / (float)cells - 1;
                for (k = 0; k < 3 && fit->face > 0; k++) {
                    d[k] = (float)Faces[side][0][k] + (float)Faces[side][1][k] * ((float)i * 2 / (float)cells - 1) +
                           (float)Faces[side][2][k] * ((float)j * 2 / (float)cells - 1);
                }
                for (k = 0; k < 3; k++) {
                    v[k] = ((float)o->view.m[k][0] * d[0] + (float)o->view.m[k][1] * d[1] + (float)o->view.m[k][2] * d[2]) / 4096 * FAR_OFF;
                    p->view[k] = (int32_t)v[k];
                }
                p->sx = p->sy = 0;
                p->sz = 0;
                p->w = v[2] < 1 ? 0 : v[2];
                p->x = cx + (v[2] < 1 ? 0 : distance * v[0] / v[2]);
                p->y = cy + (v[2] < 1 ? 0 : distance * v[1] / v[2]);
                now[j][i][0] = p->x;
                now[j][i][1] = p->y;
                now[j][i][2] = p->w;
            }
        }
        for (j = 0; j < cells; j++) {
            for (i = 0; i < cells; i++) {
                for (t = 0; t < 2; t++) {
                    static const int Corner[2][3][2] = { { { 0, 0 }, { 1, 0 }, { 0, 1 } }, { { 1, 0 }, { 1, 1 }, { 0, 1 } } };
                    ViewPoint q[3];
                    float uv[6], from[9];
                    int seen = 1, moved = had;

                    for (k = 0; k < 3; k++) {
                        int x = i + Corner[t][k][0], y = j + Corner[t][k][1];

                        q[k] = at[y][x];
                        seen &= q[k].w > FAR_OFF / 50;
                        moved &= was[side][y][x][2] > FAR_OFF / 50;
                        memcpy(&from[k * 3], was[side][y][x], sizeof(float) * 3);
                        uv[k * 2] = (float)((i & 1) + Corner[t][k][0]) * 0.5f * (float)tex->w;
                        uv[k * 2 + 1] = (float)((j & 1) + Corner[t][k][1]) * 0.5f * (float)tex->h;
                        if (fit->face > 0) {
                            /* (not quite to its edges, where a picture's smoothed into what's beside it) */
                            uv[k * 2] = 0.5f + (float)x / (float)cells * (float)(tex->w - 1);
                            uv[k * 2 + 1] = 0.5f + (float)y / (float)cells * (float)(tex->h - 1);
                        }
                    }
                    if (seen) {
                        draw_remaster_tri(o->layer + o->ot_len, q, colour, Flat, tex, uv, name, side * 1024 + (j * cells + i) * 2 + t, 0, 0,
                                          moved ? from : NULL);
                    }
                }
            }
        }
        memcpy(was[side], now, sizeof(now));
        was_frame[side] = FrameNo;
        was_name[side] = name;
    }
    gfx_unlit(0);
}

/* The faces of the game's model that's being drawn, for a surface to be put on them ("skin="): kept only while one's asked for */
static SkinFace *SkinFaces;
static int SkinRoom;

/* Whether the face whose first corner that is (a strip's faces are three in a row) is one of what's ridden's */
static int ride_face(int corner) {
    int i;

    for (i = 0; i < SkinRide->nprop; i++) {
        const s16 *q = SkinRide->prop[i];
        int low = q[0] < q[1] ? q[0] : q[1];

        if ((q[2] < low ? q[2] : low) == corner) {
            return 1;
        }
    }
    return 0;
}

static void skin_take(const DrawFace *faces, const SVECTOR *v, const uint8_t *runs) {
    const uint8_t *r;
    const SVECTOR *first = v;
    int i, j, k;

    for (r = runs; r[1] != 0xFF; r += 2) {
        for (i = 0; i < r[1]; i++, faces++) {
            /* its picture's colour taken all together, too: most of a colour the game's faces have is there */
            uint32_t mean;
            int wide = 0, high = 0;

            if (SkinRide != NULL && !ride_face(SkinFrom + (int)(v - first) + i)) {
                continue;
            }
            mean = Skinning > 1 && !(r[0] & 1) ? draw_face_average(faces) : 0;
            int flags = v[i + 2].pad, side; /* 1: it shows the other way round, 2: from both sides (prims.c, draw_verts) */

            if (!(r[0] & 1)) {
                wide = draw_face_size(faces, &high);
            }
            for (side = 0; side < ((flags & 2) ? 2 : 1); side++) {
                SkinFace *f;

                if (NumSkinFaces == SkinRoom) {
                    SkinFace *more = realloc(SkinFaces, sizeof(*more) * (size_t)(SkinRoom + 512));

                    if (more == NULL) {
                        return;
                    }
                    SkinFaces = more;
                    SkinRoom += 512;
                }
                f = &SkinFaces[NumSkinFaces];
                memset(f, 0, sizeof(*f));
                for (j = 0; j < 3; j++) {
                    f->mean[j] = (uint8_t)(mean != 0 ? mean >> (j * 8) & 0xFF : 128);
                }
                for (k = 0; k < 3; k++) {
                    int c = ((flags & 1) != 0) == (side == 0) ? k : (3 - k) % 3;

                    f->at[k][0] = (float)v[i + c].vx;
                    f->at[k][1] = -(float)v[i + c].vy;
                    f->at[k][2] = -(float)v[i + c].vz;
                    if (wide > 0 && high > 0) {
                        f->uv[k][0] = (float)(faces->uv[c] & 0xFF) / (float)wide;
                        f->uv[k][1] = (float)(faces->uv[c] >> 8) / (float)high;
                    }
                    for (j = 0; j < 3; j++) {
                        int own = (int)(faces->colour[c] >> (j * 8) & 0xFF);

                        /* (a model that moves has no colours of its own: it's lit as it's drawn) */
                        own = (faces->colour[c] & 0xFFFFFF) == 0 ? 128 : own;
                        own = mean != 0 ? own * (int)(mean >> (j * 8) & 0xFF) / 128 : own;
                        f->colour[k][j] = (uint8_t)(own > 255 ? 255 : own);
                    }
                }
                NumSkinFaces++;
            }
        }
        v += r[1] + 2;
    }
}

/* One of the lines' surfaces on them: its model is kept until the faces or their colours change. A floor that's many models, or one
   drawn many times (Polar Push's disc of ice is sixteen, each melting by itself), has one for each */
static void draw_skin(const RemasterObject *o, const RemasterFit *fit, int prop, uint64_t name) {
    enum { MOST = 512 };
    static struct {
        uint32_t hash;
        int n, prop;
        u32 used;
        RemasterMesh mesh;
    } made[MOST];
    static int num;
    const uint8_t *b = (const uint8_t *)SkinFaces;
    uint32_t hash = 2166136261u;
    size_t i;
    Fit f;
    int k, at = -1, others = 0;

    if (NumSkinFaces == 0) {
        return;
    }
    for (i = 0; i < sizeof(*SkinFaces) * (size_t)NumSkinFaces; i++) {
        hash = (hash ^ b[i]) * 16777619u;
    }
    for (k = 0; k < num; k++) {
        if (made[k].prop == prop) {
            if (made[k].hash == hash && made[k].n == NumSkinFaces) {
                at = k;
            } else {
                others |= made[k].used + 1 >= FrameNo;
            }
        }
    }
    if (at < 0) {
        /* (this line's from before, if it isn't drawn now; or else a new one, or whichever hasn't been drawn for longest) */
        for (k = 0; k < num && at < 0; k++) {
            at = made[k].prop == prop && made[k].used + 1 < FrameNo ? k : -1;
        }
        if (at < 0 && num < MOST) {
            at = num++;
        }
        for (k = 0; k < num && at < 0; k++) {
            at = made[k].used + 1 < FrameNo ? k : -1;
        }
        if (at < 0) {
            return;
        }
        made[at].hash = hash;
        made[at].n = NumSkinFaces;
        made[at].prop = prop;
        made[at].mesh.changes++;
        if (!remaster_skin_make(&made[at].mesh, SkinFaces, NumSkinFaces, remaster_prop_index(prop), fit)) {
            made[at].mesh.ntri = 0;
        }
    }
    made[at].used = FrameNo;
    if (made[at].mesh.ntri == 0) {
        return;
    }
    memset(&f, 0, sizeof(f));
    f.kx = f.ky = f.kz = f.cs = f.tc = f.rc = 1;
    f.shade = fit->shade;
    memcpy(f.tint, fit->tint, sizeof(f.tint));
    f.back = fit->back;
    f.each = f.prop = 1;
    f.liquid = fit->liquid;
    memcpy(f.wet, fit->wet, sizeof(f.wet));
    f.bob = fit->bob;
    /* (one of several of this line's, as a floor of many models is: each a thing of its own by its faces, not all one) */
    draw_mesh(o, &made[at].mesh, &f, 16 + remaster_prop_pictures(prop), others ? name ^ (uint64_t)hash * 0x9E3779B97F4A7C15ULL : name,
              others ? -1 : prop);
}

/* Small lights in the air of an arena ("motes="): snow, embers, fireflies, bubbles, dust, each a card of the soft glow that faces the eye.
   Where each is goes by the time alone, so nothing's kept from one frame to the next but the time before. */
static float mote_chance(int a, int b) {
    u32 h = (u32)a * 0x9E3779B1u ^ (u32)b * 0x85EBCA77u;

    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 13;
    return (float)(h & 0xFFFF) / 65536.0f;
}

/* Mote i then: its place in the box (0 to 1 each way, up from its floor), and how bright; its number of times round so far, as one that's
   gone round isn't where it was */
static int mote_at(int kind, int i, float t, const float size[3], float at[3], float *bright) {
    float a = mote_chance(i, 1), b = mote_chance(i, 2), c = mote_chance(i, 3), d = mote_chance(i, 4), speed, up;
    int round;

    *bright = 0.55f + 0.45f * d;
    if (kind == REMASTER_FIREFLIES || kind == REMASTER_DUST) {
        float slow = kind == REMASTER_DUST ? 0.35f : 1;

        at[0] = a + sinf(t * (0.31f + 0.2f * d) * slow + a * 40) * 260 / size[0] + sinf(t * 1.3f * slow + b * 40) * 60 / size[0];
        at[1] = b + sinf(t * (0.43f + 0.3f * c) * slow + c * 40) * 120 / size[1];
        at[2] = c + cosf(t * (0.27f + 0.2f * b) * slow + d * 40) * 260 / size[2];
        if (kind == REMASTER_FIREFLIES) {
            up = sinf(t * (1.1f + d) + a * 50);
            *bright = up > 0 ? up * up : 0;
        }
        return 0;
    }
    speed = (kind == REMASTER_SNOW ? 230 + 190 * d : kind == REMASTER_EMBERS ? 260 + 330 * d : 190 + 170 * d) / size[1];
    up = b + t * speed;
    round = (int)floorf(up);
    up -= (float)round;
    a = mote_chance(i, 10 + round % 1000);
    c = mote_chance(i, 2010 + round % 1000);
    at[0] = a + sinf(t * (0.7f + d) + a * 30) * (kind == REMASTER_BUBBLES ? 25 : 90) / size[0];
    at[1] = kind == REMASTER_SNOW ? 1 - up : up;
    at[2] = c + cosf(t * (0.6f + b) + c * 30) * (kind == REMASTER_BUBBLES ? 25 : 90) / size[2];
    if (kind == REMASTER_EMBERS) {
        *bright *= (1 - up) * (0.7f + 0.3f * sinf(t * 14 + a * 60));
    }
    *bright *= up < 0.06f ? up / 0.06f : up > 0.94f ? (1 - up) / 0.06f : 1;
    return round;
}

/* Where a line's motes were on the screen in the game's last frame, for the pictures between two frames: each one's four
   corners, how bright it was, and which time round it was on (one that's gone round starts somewhere else). By the line's
   name, as the fires' are. Before, a mote stood still between frames: snow fell in steps of a 30th of a second. */
typedef struct {
    float was[12];
    u32 lit;
    int round;
    unsigned frame; /* the frame those are of */
} Mote;

typedef struct {
    uint64_t name;
    Mote *mote;
    int n;
    unsigned frame;
} MoteSet;

static MoteSet MoteSets[64];

static Mote *motes_for(uint64_t name, int n) {
    const unsigned from = (unsigned)(name >> 40);
    MoteSet *set = NULL;
    int i;

    for (i = 0; i < 8; i++) {
        MoteSet *m = &MoteSets[(from + (unsigned)i) % SDL_arraysize(MoteSets)];

        if (m->name == name && m->mote != NULL) {
            set = m;
            break;
        }
        if (set == NULL || m->frame < set->frame) {
            set = m;
        }
    }
    if (set->name != name || set->mote == NULL || set->n != n) {
        Mote *more;

        if (set->name != name && set->frame != 0 && set->frame + 1 >= FrameNo) {
            return NULL; /* another line's, and it's still being drawn */
        }
        more = realloc(set->mote, sizeof(*more) * (size_t)n);
        if (more == NULL) {
            return NULL;
        }
        memset(more, 0, sizeof(*more) * (size_t)n);
        set->mote = more;
        set->n = n;
        set->name = name;
    }
    set->frame = FrameNo;
    return set->mote;
}

static void draw_motes(const RemasterObject *o, const RemasterFit *fit, int prop, uint64_t name) {
    static const float Corner[4][2] = { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
    static const int Tri[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
    const RemasterImage *glow = remaster_burst_image(REMASTER_BURST_GLOW);
    const float *b = fit->box, size[3] = { b[1] - b[0], b[3] - b[2], b[5] - b[4] };
    float t = (float)((double)(platform_vblanks() % 21600000) / 60.0) * fit->pace, pcx, pcy, pd, len[2], edge[4];
    const GfxTex *tex;
    Mote *kept;
    MATRIX before;
    int i, k, j;

    if (glow == NULL || size[0] <= 0 || size[1] <= 0 || size[2] <= 0) {
        return;
    }
    kept = motes_for(name, fit->motes);
    tex = gfx_texture_art(0x52454D4C414D5030ULL, glow->rgba, glow->w, glow->h, glow->w, glow->h);
    view_get(&before);
    view_set_rotation(&o->view);
    view_set_translation(&o->view);
    view_get_projection(&pcx, &pcy, &pd);
    gfx_screen_edges(edge);
    for (i = 0; i < 2; i++) {
        len[i] = __builtin_sqrtf((float)o->view.m[i][0] * (float)o->view.m[i][0] + (float)o->view.m[i][1] * (float)o->view.m[i][1] +
                                 (float)o->view.m[i][2] * (float)o->view.m[i][2]) / 4096.0f;
    }
    draw_depth(1);
    for (i = 0; i < fit->motes; i++) {
        float at[3], bright, now[12], half, hx, hy;
        Mote *const m = kept != NULL ? &kept[i] : NULL;
        ViewPoint c;
        SVECTOR p;
        u32 rgba = 0xFF000000u;
        const int round = mote_at(fit->mote_kind, i + prop * 977, t, size, at, &bright);
        /* (where it was, if it was drawn in the last frame on this time round) */
        const int had = m != NULL && m->frame != 0 && m->frame + 1 == FrameNo && m->round == round;

        if (bright <= 0.02f) {
            continue;
        }
        p.vx = (s16)(int)(b[0] + at[0] * size[0]);
        p.vy = (s16)(int)(-b[2] - at[1] * size[1]);
        p.vz = (s16)(int)(b[4] + at[2] * size[2]);
        p.pad = 0;
        project_point_plain(&p, &c);
        if (c.w <= 200 || c.x < edge[0] || c.x > edge[1] || c.y < edge[2] || c.y > edge[3]) {
            continue;
        }
        half = fit->mote[3] * (0.6f + 0.8f * mote_chance(i, 7));
        hx = half * len[0] * pd / c.w;
        hy = half * len[1] * pd / c.w;
        for (k = 0; k < 3; k++) {
            int level = (int)(fit->mote[k] * 1.28f * bright);

            rgba |= (u32)(level < 0 ? 0 : level > 255 ? 255 : level) << (k * 8);
        }
        for (k = 0; k < 4; k++) {
            now[k * 3] = c.x + Corner[k][0] * hx;
            now[k * 3 + 1] = c.y + Corner[k][1] * hy;
            now[k * 3 + 2] = c.w;
        }
        for (j = 0; j < 2; j++) {
            ViewPoint q[3];
            float uv[6], was[9];

            for (k = 0; k < 3; k++) {
                int n = Tri[j][k];

                q[k] = c;
                q[k].x = now[n * 3];
                q[k].y = now[n * 3 + 1];
                uv[k * 2] = Corner[n][0] > 0 ? (float)tex->w - 1 : 1;
                uv[k * 2 + 1] = Corner[n][1] > 0 ? (float)tex->h - 1 : 1;
                if (had) {
                    memcpy(&was[k * 3], &m->was[n * 3], sizeof(float) * 3);
                }
            }
            if (had) {
                draw_remaster_was_colour(m->lit);
            }
            draw_remaster_glow(o->layer + 1, q, rgba, tex, uv, name, i * 2 + j, had ? was : NULL);
        }
        if (m != NULL) {
            memcpy(m->was, now, sizeof(now));
            m->lit = rgba & 0x00FFFFFFu;
            m->round = round;
            m->frame = FrameNo;
        }
    }
    draw_depth(0);
    view_set_rotation(&before);
    view_set_translation(&before);
}

/* A creature (creature.c): where it is on its way, as it's posed now */
/* CRASHBASH_REMASTER_POSED=FOLDER: a rider as it's drawn, written there now and then as HERO_BANK.tri, each triangle's corners in the game's model and its
   colour, to look at from anywhere (scratch: grips.py) */
static FILE *posed_out(const RemasterObject *o) {
    const char *to = getenv("CRASHBASH_REMASTER_POSED");
    char path[600];

    if (to == NULL || FrameNo % 40 != 0) {
        return NULL;
    }
    snprintf(path, sizeof(path), "%s/%d_%d.tri", to, (int)o->hero, bank_of(o->sub));
    return fopen(path, "w");
}

/* CRASHBASH_REMASTER_MOVES=FOLDER, every move of a hero's looked at (docs/REMASTER.md, The heroes move): HERO_BANK.mv, a record each frame, of int16s:
   hero, bank, move, frame, the move's frames, how many triangles of the game's and of the remaster's (32 bits each), then each triangle's nine and
   its colour's three with what it is (-1 the hero, else a prop) */
static int16_t *Record;
static int RecordAt, RecordRoom, RecordGame, RecordNew;

static void record_tri(const SVECTOR *a, const SVECTOR *b, const SVECTOR *c, const float colour[3], int what) {
    const SVECTOR *v[3] = { a, b, c };
    int k;

    if (RecordAt + 11 > RecordRoom) {
        int16_t *more = realloc(Record, sizeof(*Record) * (size_t)(RecordRoom + 200000));

        if (more == NULL) {
            return;
        }
        Record = more;
        RecordRoom += 200000;
    }
    for (k = 0; k < 3; k++) {
        Record[RecordAt++] = v[k]->vx, Record[RecordAt++] = (int16_t)-v[k]->vy, Record[RecordAt++] = v[k]->vz;
    }
    Record[RecordAt++] = (int16_t)((int)(colour[0] / 8) | (int)(colour[1] / 8) << 5 | (int)(colour[2] / 8) << 10);
    Record[RecordAt++] = (int16_t)what;
}

static int Parading = -1;
static struct {
    const struct subengine *sub;
    int bank, move, frame, frames;
} Parade[8];

int remaster_parade(const struct subengine *sub, const uint8_t *file, int32_t *entity) {
    const ModelFile *m = (const ModelFile *)file;
    const FileEntry *e;
    int i, hero = Taking != NULL && Taking->sub == sub && Taking->prop < 0 ? Taking->hero : 0, step, bank = bank_of(sub);

    if (Parading < 0) {
        Parading = getenv("CRASHBASH_REMASTER_MOVES") != NULL;
    }
    if (!Parading || hero < 1 || hero > 8 || (*entity & 0x7000) != 0x4000 || m->nMeshAnims < 1) {
        return 0;
    }
    i = hero - 1;
    if (Parade[i].bank != bank) {
        Parade[i].bank = bank;
        Parade[i].move = Parade[i].frame = 0;
        Parade[i].frames = 0;
    } else {
        /* six frames of a move, its first and its last among them */
        step = Parade[i].frames > 6 ? (Parade[i].frames + 4) / 5 : 1;
        if (Parade[i].frame >= Parade[i].frames - 1) {
            Parade[i].move = Parade[i].move + 1;
            Parade[i].frame = 0;
        } else {
            Parade[i].frame = Parade[i].frame + step < Parade[i].frames - 1 ? Parade[i].frame + step : Parade[i].frames - 1;
        }
    }
    if (Parade[i].move >= m->nMeshAnims || Parade[i].move >= 32) {
        Parade[i].frames = 0; /* (all shown: none is written again) */
        return 0;
    }
    e = (const FileEntry *)((const uint8_t *)&m->meshAnims + m->meshAnims) + Parade[i].move;
    Parade[i].frames = e->frames > 0 ? e->frames : 1;
    Parade[i].sub = sub;
    *entity = 0x4000 | Parade[i].move << 7 | Parade[i].frame;
    RecordAt = RecordGame = RecordNew = 0;
    return 1;
}

/* the game's own model as it's drawn */
static void parade_take(const RemasterObject *o, const DrawFace *faces, const SVECTOR *v, const uint8_t *runs) {
    const uint8_t *r;
    int i;

    if (Parading <= 0 || o->hero < 1 || o->hero > 8 || Parade[o->hero - 1].sub != o->sub || Parade[o->hero - 1].frames == 0) {
        return;
    }
    for (r = runs; r[1] != 0xFF; r += 2) {
        for (i = 0; i < r[1]; i++, faces++) {
            uint32_t q = (r[0] & 1) ? 0x808080u : draw_face_average(faces), c = faces->colour[0];
            float rgb[3];
            int k;

            for (k = 0; k < 3; k++) {
                float x = (float)(q >> (k * 8) & 255) * (float)(c >> (k * 8) & 255) / 128;

                rgb[k] = x > 255 ? 255 : x;
            }
            record_tri(&v[i], &v[i + 1], &v[i + 2], rgb, 0);
            RecordGame++;
        }
        v += r[1] + 2;
    }
}

static int parade_on(const RemasterObject *o) {
    return Parading > 0 && o->hero >= 1 && o->hero <= 8 && Parade[o->hero - 1].sub == o->sub && Parade[o->hero - 1].frames > 0;
}

static void parade_write(const RemasterObject *o) {
    static uint8_t begun[9][256];
    char path[600];
    int16_t head[5];
    int32_t n[2];
    FILE *f;
    int bank = bank_of(o->sub);

    if (!parade_on(o) || bank < 0 || bank > 255) {
        return;
    }
    {
        /* the joints it was posed by, each bone a line (a triangle of no width, -2) */
        static const float Red[3] = { 255, 60, 60 };
        float ends[10][2][3];
        int i, j, count = remaster_pose_joints(o->hero, bank, ends);

        for (i = 0; i < count; i++) {
            SVECTOR at[2];

            for (j = 0; j < 2; j++) {
                at[j].vx = (s16)ends[i][j][0], at[j].vy = (s16)ends[i][j][1], at[j].vz = (s16)ends[i][j][2];
            }
            record_tri(&at[0], &at[1], &at[1], Red, -2);
            RecordNew++;
        }
    }
    snprintf(path, sizeof(path), "%s/%d_%d.mv", getenv("CRASHBASH_REMASTER_MOVES"), (int)o->hero, bank);
    f = fopen(path, begun[o->hero][bank] ? "ab" : "wb");
    if (f == NULL) {
        return;
    }
    begun[o->hero][bank] = 1;
    head[0] = (int16_t)o->hero, head[1] = (int16_t)bank, head[2] = (int16_t)Parade[o->hero - 1].move, head[3] = (int16_t)Parade[o->hero - 1].frame;
    head[4] = (int16_t)Parade[o->hero - 1].frames;
    n[0] = RecordGame, n[1] = RecordNew;
    fwrite(head, sizeof(head), 1, f);
    fwrite(n, sizeof(n), 1, f);
    fwrite(Record, sizeof(*Record), (size_t)RecordAt, f);
    fclose(f);
    RecordAt = RecordGame = RecordNew = 0;
}

static void posed_write(FILE *out, const RemasterMesh *m, const Fit *f, int what) {
    int p, t, k, j;

    const int record = Parading > 0 && out == stdin; /* (stdin: into the record) */

    for (p = 0; out != NULL && p < m->nparts; p++) {
        const RemasterImage *im = m->parts[p].image >= 0 ? &m->images[m->parts[p].image] : NULL;

        for (t = m->parts[p].first; t < m->parts[p].first + m->parts[p].count; t++) {
            float c[3] = { 0, 0, 0 };

            SVECTOR corner[3];

            if (!record) {
                fprintf(out, "%d", what);
            }
            for (k = 0; k < 3; k++) {
                int v = (int)m->tri[t * 3 + k];
                uint32_t q = 0xFFFFFFFFu;

                if (im != NULL && im->rgba != NULL) {
                    float u = m->uv[v * 2] - floorf(m->uv[v * 2]), w = m->uv[v * 2 + 1] - floorf(m->uv[v * 2 + 1]);
                    int x = (int)(u * (float)im->w), y = (int)(w * (float)im->h);

                    q = im->rgba[(y < im->h ? y : im->h - 1) * im->w + (x < im->w ? x : im->w - 1)];
                }
                for (j = 0; j < 3; j++) {
                    c[j] += (float)(q >> (j * 8) & 255) * (float)(m->rgba[v] >> (j * 8) & 255) / 255 * f->tint[j] / 3;
                }
                {
                    SVECTOR at;

                    place_point(m, f, v, &at);
                    corner[k] = at;
                    if (!record) {
                        fprintf(out, " %d %d %d", at.vx, -at.vy, at.vz);
                    }
                }
            }
            if (record) {
                for (k = 0; k < 3; k++) {
                    c[k] = c[k] > 255 ? 255 : c[k];
                }
                record_tri(&corner[0], &corner[1], &corner[2], c, what);
                RecordNew++;
            } else {
                fprintf(out, " %.0f %.0f %.0f\n", (double)c[0], (double)c[1], (double)c[2]);
            }
        }
    }
}

/* And so a thing that's no hero's: BANK_ENTITY.tri, the first time it's drawn */
static FILE *PropOut;

static void prop_out(const RemasterObject *o) {
    static uint32_t seen[512];
    static int num;
    const char *to = getenv("CRASHBASH_REMASTER_POSED");
    uint32_t key = (uint32_t)bank_of(o->sub) << 16 | (uint32_t)(o->entity & 0xFFFF);
    char path[600];
    int i;

    PropOut = NULL;
    if (to == NULL || remaster_arena(bank_of(o->sub)) != 0) {
        return;
    }
    for (i = 0; i < num && seen[i] != key; i++) {
    }
    if (i < num || num == (int)SDL_arraysize(seen)) {
        return;
    }
    seen[num++] = key;
    snprintf(path, sizeof(path), "%s/%d_%d.tri", to, bank_of(o->sub), (int)o->entity);
    PropOut = fopen(path, "w");
}

/* "coat=": d's points' colours, m's with that paint on what's white */
static void coat(RemasterMesh *d, const RemasterMesh *m, const float paint[3]) {
    static uint32_t *room;
    static int had;

    if (m->nvert > had) {
        uint32_t *more = realloc(room, sizeof(*room) * (size_t)m->nvert);

        if (more == NULL) {
            return;
        }
        room = more;
        had = m->nvert;
    }
    remaster_mesh_coat(m, paint, room);
    d->rgba = room;
}

/* Whose a thing is that's one model for every hero, a tank: where each hero was last drawn, and who was on each thing the last time
   one was near enough to be on it (a tank whose driver's thrown out of it keeps its colour). Theirs are the carts' colours. */
static struct {
    const struct subengine *sub;
    int32_t hero, at[3];
    unsigned frame;
} HeroesAt[8], OwnedBy[16];

static void hero_at(const RemasterObject *o) {
    int i;

    if (o->hero < 1 || o->hero > 8 || o->filler) {
        return;
    }
    i = o->hero - 1;
    HeroesAt[i].sub = o->sub;
    HeroesAt[i].hero = o->hero;
    HeroesAt[i].frame = FrameNo;
    memcpy(HeroesAt[i].at, o->view.t, sizeof(HeroesAt[i].at));
}

/* CRASHBASH_REMASTER_WHERE=FILE: where each hero is on the picture, a line every frame it's drawn: the vblank, the hero, its
   player, then its middle across and down and its height, as shares of the picture's width and height. A test's: remasterqa.mjs
   follows each hero by them, to show how it moves close up beside the game's own. */
static void where_note(const RemasterObject *o) {
    static FILE *out;
    static int tried;
    MATRIX before;
    SVECTOR at;
    ViewPoint mid, top;
    float edge[4], wide, tall, extra;

    if (!tried) {
        const char *to = getenv("CRASHBASH_REMASTER_WHERE");

        tried = 1;
        out = to != NULL ? fopen(to, "w") : NULL;
    }
    if (out == NULL || o->filler || o->hero < 1) {
        return;
    }
    view_get(&before);
    view_set_rotation(&o->view);
    view_set_translation(&o->view);
    at.vx = (s16)((o->min[0] + o->max[0]) / 2);
    at.vy = (s16)((o->min[1] + o->max[1]) / 2);
    at.vz = (s16)((o->min[2] + o->max[2]) / 2);
    at.pad = 0;
    project_point_plain(&at, &mid);
    at.vy = o->min[1];
    project_point_plain(&at, &top);
    view_set_rotation(&before);
    view_set_translation(&before);
    if (!(mid.w > 1 && top.w > 1)) {
        return;
    }
    /* (the picture's sides from the edges a triangle's kept to: a sixth of the game's screen beyond them) */
    gfx_screen_edges(edge);
    wide = edge[0] + edge[1];
    tall = (edge[3] - edge[2]) * 0.75f;
    extra = -edge[0] - wide / 6.0f;
    fprintf(out, "%d %d %d %.4f %.4f %.4f\n", platform_vblanks(), (int)o->hero, (int)o->player, (mid.x + extra) / (wide + extra * 2), mid.y / tall,
            fabsf(mid.y - top.y) * 2 / tall);
    fflush(out);
}

static const float *owner_paint(const RemasterObject *o) {
    static const float Paint[9][3] = { { 122, 146, 62 }, { 40, 120, 255 }, { 255, 95, 150 }, { 245, 225, 150 }, { 60, 200, 225 },
                                       { 95, 65, 200 }, { 235, 170, 40 }, { 255, 125, 30 }, { 150, 215, 60 } };
    int i, slot = -1, old = 0, best = -1;
    float least = 0;

    for (i = 0; i < 16 && slot < 0; i++) {
        slot = OwnedBy[i].sub == o->sub ? i : -1;
        old = OwnedBy[i].frame < OwnedBy[old].frame ? i : old;
    }
    if (slot < 0 || FrameNo - OwnedBy[slot].frame > 2) {
        slot = slot < 0 ? old : slot;
        OwnedBy[slot].sub = o->sub;
        OwnedBy[slot].hero = 0;
    }
    OwnedBy[slot].frame = FrameNo;
    for (i = 0; i < 8; i++) {
        float x = (float)(HeroesAt[i].at[0] - o->view.t[0]), y = (float)(HeroesAt[i].at[1] - o->view.t[1]), z = (float)(HeroesAt[i].at[2] - o->view.t[2]);
        float d = x * x + y * y + z * z;

        if (HeroesAt[i].hero != 0 && FrameNo - HeroesAt[i].frame <= 1 && d < 250.0f * 250 && (best < 0 || d < least)) {
            best = i;
            least = d;
        }
    }
    if (best >= 0) {
        OwnedBy[slot].hero = HeroesAt[best].hero;
    }
    return Paint[OwnedBy[slot].hero];
}

/* "whirl=": m turned about the line it stands along, as far as it's gone round by now (it's gone when the next is made) */
static const RemasterMesh *whirled(const RemasterMesh *m, const RemasterFit *fit, float seconds) {
    static RemasterMesh out;
    static float *pos, *normal;
    static int room;
    const float *a = fit->along;
    float from[3] = { a[0], a[1], -a[2] }, w[3] = { a[3] - a[0], a[4] - a[1], a[2] - a[5] }, l = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
    float turn = fmodf(seconds * fit->whirl, 1) * 6.2831853f, c = cosf(turn), s = sinf(turn);
    int v, k, i;

    if (l <= 0) {
        return m;
    }
    if (m->nvert > room) {
        float *p = realloc(pos, sizeof(float) * 3 * (size_t)m->nvert), *n = p != NULL ? realloc(normal, sizeof(float) * 3 * (size_t)m->nvert) : NULL;

        pos = p != NULL ? p : pos;
        if (n == NULL) {
            return m;
        }
        normal = n;
        room = m->nvert;
    }
    for (k = 0; k < 3; k++) {
        w[k] /= l;
    }
    for (v = 0; v < m->nvert; v++) {
        for (i = 0; i < 2; i++) {
            const float *q = i == 0 ? &m->pos[v * 3] : &m->normal[v * 3];
            float *to = i == 0 ? &pos[v * 3] : &normal[v * 3], p[3], d = 0, x[3];

            for (k = 0; k < 3; k++) {
                p[k] = q[k] - (i == 0 ? from[k] : 0);
                d += p[k] * w[k];
            }
            x[0] = w[1] * p[2] - w[2] * p[1], x[1] = w[2] * p[0] - w[0] * p[2], x[2] = w[0] * p[1] - w[1] * p[0];
            for (k = 0; k < 3; k++) {
                to[k] = p[k] * c + x[k] * s + w[k] * d * (1 - c) + (i == 0 ? from[k] : 0);
            }
        }
    }
    out = *m;
    out.pos = pos;
    out.normal = normal;
    return &out;
}

static void draw_creature(const RemasterObject *o, const RemasterMesh *m, const RemasterFit *fit, int prop, uint64_t name) {
    float seconds = (float)((double)(platform_vblanks() % 21600000) / 60.0), k, l, sn, cs;
    static int life = -1;
    CreaturePlace at;
    const RemasterMesh *now;
    Fit f;

    /* (CRASHBASH_REMASTER_LIFE=0: none of them, a test's, for what they cost) */
    if (life < 0) {
        const char *e = getenv("CRASHBASH_REMASTER_LIFE");

        life = e == NULL || e[0] != '0';
    }
    if (!life) {
        return;
    }
    creature_place(&at, fit, seconds, prop);
    if (!at.seen || (now = fit->acts > 0 ? creature_pose(prop, m, fit, seconds, -1) : fit->whirl != 0 ? whirled(m, fit, seconds) : m) == NULL) {
        return;
    }
    k = (fit->box[3] - fit->box[2]) / fmaxf(fit->max[1] - fit->min[1], 1e-6f) * fit->size;
    memset(&f, 0, sizeof(f));
    f.cx = (fit->box[0] + fit->box[1]) / 2 + at.at[0];
    f.foot = -fit->box[2] - at.at[1];
    f.cz = (fit->box[4] + fit->box[5]) / 2 + at.at[2];
    f.kx = f.ky = f.kz = k;
    f.my = fit->min[1];
    f.liquid = 0;
    sn = sinf(fit->turn * 3.14159265f / 180);
    cs = cosf(fit->turn * 3.14159265f / 180);
    f.tc = f.rc = 1;
    if (at.turns && (l = sqrtf(at.way[0] * at.way[0] + at.way[1] * at.way[1])) > 0) {
        /* (a model's front is towards the eye: its turn is from there) */
        float up = atanf(at.climb), x = at.way[0] / l, z = at.way[1] / l;

        sn = x;
        cs = -z;
        f.tc = cosf(up * z), f.ts = sinf(up * z);
        f.rc = cosf(up * x), f.rs = sinf(up * x);
    }
    f.sn = sn;
    f.cs = cs;
    if (fit->acts == 0) {
        /* (a creature's own middle is its model's nought; a piece's is its extent's) */
        float mx = (m->min[0] + m->max[0]) / 2, mz = (m->min[2] + m->max[2]) / 2;

        f.mx = mx * cs + mz * sn;
        f.mz = -mx * sn + mz * cs;
    }
    if (fit->held && fit->acts > 0) {
        float off[3] = { 0, 0, 0 };
        int v, i;

        for (v = 0; v < m->nvert; v++) {
            for (i = 0; i < 3; i++) {
                off[i] += (now->pos[v * 3 + i] - m->pos[v * 3 + i]) / (float)m->nvert;
            }
        }
        f.mx += off[0] * cs + off[2] * sn;
        f.my += off[1];
        f.mz += -off[0] * sn + off[2] * cs;
    }
    f.shade = fit->shade;
    memcpy(f.tint, fit->tint, sizeof(f.tint));
    f.back = fit->back;
    f.each = f.prop = 1;
    f.leaves = fit->leaves;
    posed_write(PropOut, now, &f, prop);
    draw_mesh(o, now, &f, 16 + remaster_prop_pictures(prop), name, -1);
}

/* Aku Aku and Uka Uka in the cutscenes ("mask="): that game's, whose face moves, their mouths as open and their brows as high as the game's own
   mask's are this frame, by these of its points: the middle of its upper lip and its lower one's, how far apart they are at most, and
   each brow's inner and outer end (the picture's left first) with how high they are taken all together. The game's masks are boards that
   don't bend, and the lot is moved by the view: the box says where it is. */
static void draw_mask(const RemasterObject *o, const RemasterMesh *m, const RemasterFit *fit, int prop, uint64_t name) {
    static const struct {
        short points, lip[2], most, brow[2][2], at[2][2];
    } Face[3] = { { 284, { 168, 109 }, 87, { { 44, 254 }, { 46, 271 } }, { { -341, -404 }, { -314, -392 } } },
                  { 300, { 72, 67 }, 87, { { 94, 237 }, { 52, 250 } }, { { -341, -398 }, { -313, -393 } } },
                  { 510, { 22, 29 }, 94, { { 120, 147 }, { 53, 72 } }, { { -145, -151 }, { -145, -151 } } } };
    const float seconds = (float)((double)(platform_vblanks() % 21600000) / 60.0);
    const RemasterMesh *now;
    float k = (fit->box[3] - fit->box[2]) / fmaxf(fit->max[1] - fit->min[1], 1e-6f) * fit->size, open = 0, up[2] = { 0, 0 }, turn[2] = { 0, 0 };
    int i, which = fit->mask - 1;
    Fit f;

    if (which < 0 || which > 2) {
        return;
    }
    if (o->verts >= Face[which].points) {
        open = (float)(MaskPoints[Face[which].lip[1]].vy - MaskPoints[Face[which].lip[0]].vy) / (float)Face[which].most;
        for (i = 0; i < 2; i++) {
            const SVECTOR *in = &MaskPoints[Face[which].brow[i][0]], *out = &MaskPoints[Face[which].brow[i][1]];
            float di = (float)(Face[which].at[i][0] - in->vy), du = (float)(Face[which].at[i][1] - out->vy);

            up[i] = (di + du) / 2 / k;
            turn[i] = atan2f(di - du, fabsf((float)(out->vx - in->vx)) + 1) * (i == 0 ? 1 : -1);
        }
    }
    now = creature_mask(prop, m, fit, seconds, open, (float)Face[which].most / k, up, turn);
    if (now == NULL) {
        return;
    }
    memset(&f, 0, sizeof(f));
    f.cx = (fit->box[0] + fit->box[1]) / 2;
    f.foot = -fit->box[2];
    f.cz = (fit->box[4] + fit->box[5]) / 2;
    f.kx = f.ky = f.kz = k;
    f.my = fit->min[1];
    f.cs = f.tc = f.rc = 1;
    f.shade = fit->shade;
    memcpy(f.tint, fit->tint, sizeof(f.tint));
    f.each = f.prop = 1;
    f.leaves = fit->leaves;
    draw_mesh(o, now, &f, 16 + remaster_prop_pictures(prop), name, -1);
}

/* How far the muzzle of a tank's gun is back from where it rests, in each frame of the game's firing it (its models 0x4000 on, twelve frames each): squashed
   back, sprung out past its own length as the shot leaves, and settling. Its breech stays where it is, in the turret. The airboats' are every other move,
   the one before it the boat at rest, rocking */
static const float Kicks[12] = { 0, 41, 82, -200, -200, -150, -105, -58, -10, 20, 13, 6 };

static float kicked(const RemasterObject *o, const RemasterFit *fit) {
    const int frame = o->entity & 0x7F;

    if (fit->kick == 0 || (o->entity & 0x7000) != 0x4000 || frame >= 12 || (bank_of(o->sub) == DB_TankVehicle && !(o->entity & 0x80))) {
        return 0;
    }
    return Kicks[frame] * fit->kick;
}

/* Which of the things its subengine draws the object being drawn is. The game draws some kinds with one subengine many times a
   frame (a floor's bonus panels, balloons, a boss's boots), and the subengine alone named what's drawn for it, for the pictures
   between frames: every one of a kind had one name and one trail, so the first drawn was moved from where the last had been
   (a panel stood halfway between two for a picture, every other picture) and the rest weren't moved at all. Each is now the
   nearest of the last frame's that's not taken yet, by where its model's origin is in the view, or a new one: nearer than a
   quarter of its distance, unless it's the only one there was. A subengine's first keeps the names it always had (Who is 0), and
   its pieces their trails by their places in the list; another's are found by name. */
typedef struct {
    const struct subengine *sub;
    int32_t at[3];  /* its origin in the view when it was last drawn */
    unsigned frame; /* the frame that was */
    uint64_t who;
} Instance;

static Instance Instances[512];
static uint64_t Who; /* the object being drawn: 0 for its subengine's first, else its own number, into every name made of it */

static void instance_of(const RemasterObject *o) {
    static uint64_t ids;
    Instance *best = NULL, *spare = &Instances[0];
    double least = 0, far;
    int i, were = 0, live = 0;

    for (i = 0; i < (int)SDL_arraysize(Instances); i++) {
        Instance *n = &Instances[i];

        if (n->sub == o->sub && n->frame + 1 >= FrameNo) {
            live++;
            if (n->frame + 1 == FrameNo) {
                double dx = (double)n->at[0] - o->view.t[0], dy = (double)n->at[1] - o->view.t[1], dz = (double)n->at[2] - o->view.t[2];
                double d = dx * dx + dy * dy + dz * dz;

                were++;
                if (best == NULL || d < least) {
                    best = n;
                    least = d;
                }
            }
        }
        /* (or the one longest undrawn, for a new one) */
        if (n->frame < spare->frame) {
            spare = n;
        }
    }
    far = (double)o->view.t[2] * o->view.t[2] / 16;
    if (best == NULL || (were > 1 && least > far)) {
        best = spare;
        best->sub = o->sub;
        best->who = live == 0 ? 0 : ++ids * 0xD6E8FEB86659FD93ULL;
    }
    best->at[0] = o->view.t[0];
    best->at[1] = o->view.t[1];
    best->at[2] = o->view.t[2];
    best->frame = FrameNo;
    Who = best->who;
}

static void draw_placed(const RemasterObject *o) {
    static RemasterMesh painted;
    const RemasterObject *const own = o;
    int bank = bank_of(o->sub), i, skies[6], num_skies = 0;

    prop_out(o);
    /* the game's own arena covers the whole picture, so the game never clears it, and each picture starts as the last: where
       these pieces leave a gap (under the stone head, between the floor's end and its steps), the last picture showed through,
       again and again as the view moved (the user's report). The picture starts dark instead. */
    {
        /* (CRASHBASH_REMASTER_GAPS: bright pink there instead, a test's, to find the gaps) */
        static int gaps = -1;

        if (gaps < 0) {
            gaps = getenv("CRASHBASH_REMASTER_GAPS") != NULL;
        }
        gfx_clear(gaps ? 255 : Lit->clear[0], gaps ? 0 : Lit->clear[1], gaps ? 255 : Lit->clear[2]);
    }
    if (PlacedAt != FrameNo && o->fade > 0) {
        /* the game's fade to and from black: it dims each of its own faces, and the new pieces' light is worked out at each pixel.
           So the whole view's darkened once, over all that's drawn in it and under the panel */
        int extra = gfx_view_extra(), dark = o->fade >= 0x1000 ? 255 : o->fade * 255 / 0x1000, i;
        DVECTOR xy[4];
        u32 colour[4];

        for (i = 0; i < 4; i++) {
            xy[i].vx = (s16)(i & 1 ? ScreenRect->w + extra : -extra);
            xy[i].vy = (s16)(i & 2 ? ScreenRect->h : 0);
            colour[i] = 0x010101u * (u32)dark;
        }
        draw_plain_quad(o->layer, xy, colour, GFX_SUB);
    }
    PlacedAt = FrameNo;
    /* and what's far off is in the arena's haze: none on the floor, most on what's behind it */
    gfx_haze(Lit->haze_from, Lit->haze_to, Lit->haze_much, Lit->haze[0], Lit->haze[1], Lit->haze[2]);
    PlacedOn = own;
    for (i = o->prop; i >= 0; i = remaster_prop_next(bank, o->entity, Drawn, i)) {
        const RemasterMesh *m = remaster_prop_index(i);
        const RemasterFit *fit = remaster_prop_fit(i);
        float e[3] = { fit->box[1] - fit->box[0], fit->box[3] - fit->box[2], fit->box[5] - fit->box[4] }, k[3], a;
        float kick;
        RemasterObject swung;
        uint64_t name;
        Fit f;
        int j;

        o = own;

        if (fit->whens && !when_now(o, fit)) {
            continue;
        }
        name = ((uint64_t)(uintptr_t)o->sub + (uint64_t)i * 0x100000001B3ULL) * 0x9E3779B97F4A7C15ULL + Who;
        if (fit->once) {
            /* (the room's own, not the model's it's drawn with, which is another as the view turns) */
            static unsigned drawn[REMASTER_MAX_PROPS];

            if (drawn[i] == FrameNo) {
                continue;
            }
            drawn[i] = FrameNo;
            name = ((uint64_t)bank + (uint64_t)i * 0x100000001B3ULL) * 0x9E3779B97F4A7C15ULL;
            RoomTurn = atan2f((float)o->view.m[0][2], (float)o->view.m[0][0]) * 57.29578f;
        }
        if (fit->swing != 0) {
            const float c = cosf(fit->swing / 57.29578f), s = sinf(fit->swing / 57.29578f);

            swung = *own;
            for (j = 0; j < 3; j++) {
                swung.view.m[j][0] = (s16)lrintf((float)own->view.m[j][0] * c - (float)own->view.m[j][2] * s);
                swung.view.m[j][2] = (s16)lrintf((float)own->view.m[j][0] * s + (float)own->view.m[j][2] * c);
            }
            o = &swung;
        }
        if (fit->motes > 0) {
            draw_motes(o, fit, i, name ^ 0x52454D4D4F544553ULL);
            continue;
        }
        if (fit->features[0] != 0) {
            static RemasterMesh face;
            float to_eye[3] = { -(float)o->view.m[2][0], (float)o->view.m[2][1], (float)o->view.m[2][2] };
            const float far = sqrtf(to_eye[0] * to_eye[0] + to_eye[1] * to_eye[1] + to_eye[2] * to_eye[2]);
            const float goo[3] = { fit->tint[0] * 255, fit->tint[1] * 255, fit->tint[2] * 255 };

            to_eye[0] /= far, to_eye[1] /= far, to_eye[2] /= far;
            if (remaster_monster_face(&face, SkinFaces, NumSkinFaces, fit->features[0], fit->features[1], goo,
                                      (float)((double)(platform_vblanks() % 21600000) / 60.0), to_eye)) {
                memset(&f, 0, sizeof(f));
                f.kx = f.ky = f.kz = f.cs = f.tc = f.rc = 1;
                f.shade = fit->shade;
                f.tint[0] = f.tint[1] = f.tint[2] = 1;
                f.each = f.prop = 1;
                draw_mesh(o, &face, &f, 16 + i, name ^ 0x52454D4641434521ULL, -1);
            }
            continue;
        }
        if (m == NULL) {
            continue;
        }
        if (fit->skin > 0) {
            draw_skin(o, fit, i, name ^ 0x52454D534B494E21ULL);
            continue;
        }
        if (fit->mask) {
            draw_mask(o, m, fit, i, name ^ 0x52454D4D41534B21ULL);
            continue;
        }
        if (fit->acts > 0 || fit->goes > 0 || fit->whirl != 0) {
            draw_creature(o, m, fit, i, name ^ 0x52454D4C49464521ULL);
            continue;
        }
        if (fit->sky > 0) {
            /* after the rest: at one place in the frame's order, what's put there last is drawn first */
            if (num_skies < (int)SDL_arraysize(skies)) {
                skies[num_skies++] = i;
            }
            continue;
        }
        for (j = 0; j < 3; j++) {
            k[j] = e[j] / fmaxf(fit->max[j] - fit->min[j], 1e-6f);
        }
        if (fit->whole) {
            /* its own shape kept: the largest that fits the box, standing in the middle of its floor */
            a = k[1];
            a = k[0] < a ? k[0] : a;
            a = k[2] < a ? k[2] : a;
            k[0] = k[1] = k[2] = a;
        }
        memset(&f, 0, sizeof(f));
        f.cx = (fit->box[0] + fit->box[1]) / 2;
        f.foot = -fit->box[2];
        f.cz = (fit->box[4] + fit->box[5]) / 2;
        f.kx = k[0] * fit->size;
        f.ky = k[1] * fit->size;
        f.kz = k[2] * fit->size;
        kick = kicked(o, fit);
        if (kick != 0) {
            /* (shorter as it's fatter, about its own middle) */
            const float fat = kick > 0 ? 1 + 0.4f * kick / 82 : 1 + 0.2f * kick / 200;

            f.kz *= (e[2] - kick) / e[2];
            f.cz += kick / 2;
            f.kx *= fat;
            f.ky *= fat;
            f.foot += (fat - 1) * e[1] / 2;
        }
        f.mx = (fit->min[0] + fit->max[0]) / 2;
        f.my = fit->min[1];
        f.mz = (fit->min[2] + fit->max[2]) / 2;
        a = fit->turn * 3.14159265f / 180;
        f.cs = cosf(a);
        f.sn = sinf(a);
        a = fit->tilt * 3.14159265f / 180;
        f.tc = cosf(a);
        f.ts = sinf(a);
        a = fit->roll * 3.14159265f / 180;
        f.rc = cosf(a);
        f.rs = sinf(a);
        f.shade = fit->shade;
        memcpy(f.tint, fit->tint, sizeof(f.tint));
        paint_tint(o, fit, f.tint);
        f.back = fit->back;
        f.sway = fit->sway;
        f.height = e[1];
        f.liquid = fit->liquid;
        memcpy(f.wet, fit->wet, sizeof(f.wet));
        f.bob = fit->bob;
        f.each = 1;
        f.prop = 1;
        f.stands = fit->tilt == 0 && fit->roll == 0 && e[1] > 150 && !fit->leaves;
        f.leaves = fit->leaves;
        posed_write(PropOut, m, &f, i);
        /* each piece a thing of its own to the renderer, the same one from frame to frame */
        if (fit->coat == 2) {
            painted = *m;
            coat(&painted, m, owner_paint(o));
        }
        draw_mesh(o, fit->coat == 2 ? &painted : m, &f, 16 + remaster_prop_pictures(i),
                  name ^ 0x52454D4153544552ULL, fit->coat == 2 || kick != 0 || Who != 0 ? -1 : i);
        if (fit->trail) {
            draw_trail(o, fit, name ^ 0x52454D5452414921ULL);
        }
        if (fit->fire > 0) {
            draw_fire(o, m, fit, &f, i,
                      name ^ 0x52454D4649524521ULL);
        } else if (fit->lamp) {
            draw_lamp(o, fit, &f, i,
                      name ^ 0x52454D4C414D5021ULL);
        }
    }
    o = own;
    PlacedOn = NULL;
    if (PropOut != NULL) {
        fclose(PropOut);
        PropOut = NULL;
    }
    for (i = 0; i < num_skies; i++) {
        const RemasterFit *fit = remaster_prop_fit(skies[i]);

        draw_sky(o, remaster_prop_index(skies[i]), fit, skies[i],
                 ((fit->once ? (uint64_t)bank : (uint64_t)(uintptr_t)o->sub) + (uint64_t)skies[i] * 0x100000001B3ULL) * 0x9E3779B97F4A7C15ULL ^
                     0x52454D534B595921ULL);
    }
}

/* One of the game's own effects (Effects), drawn anew: its card's corners are its model's box's, through the game's own matrix
   (which faces it to the eye, or lays it on the ground), a little larger, as the new picture fades out to its edge where the
   game's is cut off. Which of a picture's shapes it shows is its own for as long as it's there. Its corners are kept from one
   frame to the next, for the pictures between. */
#define FX_KEPT 48
#define FX_LIFT 14 /* a ring on the ground is drawn this far over it, in the game's units: the new ground isn't quite the game's */
static struct {
    const struct subengine *sub;
    unsigned frame;
    float was[12];
} FxKept[FX_KEPT];

static void draw_effect(const RemasterObject *o) {
    static const int Tri[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
    const int kind = o->effect, which = Kinds[kind].picture;
    const RemasterImage *im = remaster_burst_image(which);
    const GfxTex *tex;
    uint64_t name = (uint64_t)(uintptr_t)o->sub * 0x9E3779B97F4A7C15ULL ^ 0x52454D4658000000ULL ^ (uint64_t)o->entity;
    unsigned pick = (unsigned)((uintptr_t)o->sub * 2654435761u >> 12);
    float hue[3] = { 1, 1, 1 }, tint[3], mid[3], half[3], now[12], across, down, u0, v0, most = 0, far, bright = Kinds[kind].gain,
          white = kind == FX_BLAST ? 0.55f : kind == FX_BOLT ? 0.05f : 0.15f;
    MATRIX before;
    ViewPoint c[4], cc;
    SVECTOR at;
    s32 otz, layer;
    u32 rgba = 0xFF000000u;
    int wide, high, i, t, card, cards = kind == FX_BUBBLES ? 9 : 1, slot = -1, had = 0, ax = 0, up = 1, thin = 2;

    if (im == NULL) {
        return;
    }
    tex = gfx_texture_art(0x52454D4255525330ULL + (uint64_t)which, im->rgba, im->w, im->h, im->w, im->h);
    if (tex == NULL) {
        return;
    }
    if (Snooping) {
        fprintf(stderr, "remaster snoop: effect %d_%d at %d\n", bank_of(o->sub), o->entity, platform_vblanks());
    }
    remaster_burst_shapes(which, &wide, &high);
    far = effect_far(o, bank_of(o->sub));
    /* the game's picture's colour, as bright as a colour can be: the new picture has the shape, and how bright each part is */
    if (kind != FX_SMOKE && kind != FX_SOOT && kind != FX_GOO && o->effect_hue != 0) {
        for (i = 0; i < 3; i++) {
            hue[i] = (float)(o->effect_hue >> (i * 8) & 0xFF);
            most = hue[i] > most ? hue[i] : most;
        }
        for (i = 0; i < 3; i++) {
            /* (and a little of white in it, as a fire's middle is; more in one with colours of its own already) */
            hue[i] = most > 0 ? hue[i] / most * (1 - white) + white : 1;
        }
    }
    if (o->effect_blend == GFX_ADD_QUARTER) {
        bright *= 0.25f;
    }
    for (i = 0; i < 3; i++) {
        int level;

        tint[i] = hue[i] * (float)(o->effect_colour >> (i * 8) & 0xFF) / 128.0f * bright;
        level = (int)(tint[i] * 128.0f);
        rgba |= (u32)(level < 0 ? 0 : level > 255 ? 255 : level) << (i * 8);
    }
    /* the card is in the plane the game's is flat in: facing the eye (its x and y), on the ground (x and z) or on its side */
    for (i = 0; i < 3; i++) {
        mid[i] = (float)(o->min[i] + o->max[i]) / 2;
        half[i] = (float)(o->max[i] - o->min[i]) / 2;
    }
    if (half[1] < half[2] && half[1] < half[0]) {
        up = 2;
        thin = 1;
    } else if (half[0] < half[2]) {
        ax = 2;
        thin = 0;
    }
    if (Kinds[kind].flags & FX_ROUND) {
        float r = half[ax] > half[up] ? half[ax] : half[up];

        half[ax] = half[up] = r;
    }
    half[ax] *= Kinds[kind].wide;
    half[up] *= Kinds[kind].high;
    view_get(&before);
    view_set_rotation(&o->view);
    view_set_translation(&o->view);
    at.pad = 0;
    at.vx = (s16)lrintf(mid[0]);
    at.vy = (s16)lrintf(mid[1]);
    at.vz = (s16)lrintf(mid[2]);
    project_point(&at, &cc);
    otz = ((s32)points_order(&cc, &cc, &cc) + o->otz_add) >> 1;
    if (otz >= o->ot_len) {
        otz = o->ot_len - 1;
    }
    layer = o->layer + (otz < 1 ? 1 : otz);
    for (i = 0; i < FX_KEPT; i++) {
        if (FxKept[i].sub == o->sub && FxKept[i].frame + 1 >= FrameNo) {
            slot = i;
            had = FxKept[i].frame + 1 == FrameNo;
            break;
        }
        if (slot < 0 && FxKept[i].frame + 1 < FrameNo) {
            slot = i;
        }
    }
    across = (float)tex->w / (float)wide;
    down = (float)tex->h / (float)high;
    draw_depth(1);
    for (card = 0; card < cards; card++) {
        float off[2] = { 0, 0 }, size = 1;
        int shape = (int)(pick % (unsigned)(wide * high)), flip = 0;

        switch (kind) {
        case FX_STAR: /* (its last row's are small ones) */
            shape = (int)(pick % (unsigned)wide);
            break;
        case FX_BOLT: /* (each of the game's eight is another bolt: two of them, either way up) */
            shape = o->entity & 1;
            flip = o->entity >> 1 & 1;
            break;
        case FX_BLAST: /* (that game keeps its frames from the last row up; the first few have nothing in them yet, or next to it) */
            shape = 9 + (int)(far * 20);
            shape = (high - 1 - shape / wide) * wide + shape % wide;
            break;
        case FX_PUFF:
            shape = (int)(far * (float)(wide * high - 1));
            shape = (high - 1 - shape / wide) * wide + shape % wide;
            break;
        case FX_BUBBLES: { /* a few that rise apart from each other, and pop one by one */
            float a = (float)card * 2.4f + (float)(pick % 6), r = 0.15f + 0.6f * __builtin_sqrtf((float)card / (float)cards) * (0.4f + 0.8f * far);

            if (far * 1.15f > 0.45f + 0.7f * (float)((card * 5 + 3) % cards) / (float)cards) {
                continue;
            }
            size = (0.1f + 0.1f * (float)((card * 7) % 5) / 4) * (0.6f + 0.6f * far);
            off[0] = cosf(a) * r;
            off[1] = sinf(a) * r - 0.2f * far;
            shape = (int)((pick + (unsigned)card) % (unsigned)(wide * high));
            break;
        }
        }
        u0 = (float)(shape % wide) * across;
        v0 = (float)(shape / wide) * down;
        for (i = 0; i < 4; i++) {
            float a = i & 1 ? 1.0f : -1.0f, b = i & 2 ? 1.0f : -1.0f, p[3];

            p[0] = mid[0];
            p[1] = mid[1];
            p[2] = mid[2];
            p[ax] += (off[0] + a * size) * half[ax];
            p[up] += (off[1] + b * size) * half[up];
            p[1] -= thin == 1 ? FX_LIFT : 0;
            at.vx = (s16)lrintf(p[0]);
            at.vy = (s16)lrintf(p[1]);
            at.vz = (s16)lrintf(p[2]);
            project_point_plain(&at, &c[i]);
            now[i * 3] = c[i].x;
            now[i * 3 + 1] = c[i].y;
            now[i * 3 + 2] = c[i].w;
        }
        for (t = 0; t < 2; t++) {
            ViewPoint q[3];
            float uv[6], was[9];
            int kept = had && cards == 1;

            for (i = 0; i < 3; i++) {
                int k = Tri[t][i], low = ((k & 2) != 0) != flip;

                q[i] = c[k];
                /* (a texel in from the shape's edge: the next shape is beside it) */
                uv[i * 2] = u0 + (k & 1 ? across - 2 : 1);
                uv[i * 2 + 1] = v0 + (low ? down - 2 : 1);
                if (kept) {
                    memcpy(&was[i * 3], &FxKept[slot].was[k * 3], sizeof(float) * 3);
                }
            }
            draw_remaster_effect(layer, q, rgba, tex, uv, name, card * 2 + t, kept ? was : NULL, kind == FX_SOOT ? GFX_SUB : GFX_GLOW);
        }
    }
    draw_depth(0);
    view_set_rotation(&before);
    view_set_translation(&before);
    /* a ball of fire lights what's round it, in its colour, if a light's left for it */
    if ((kind == FX_CLOUD || kind == FX_FLASH || kind == FX_BLAST) && cc.w > 1) {
        float len = __builtin_sqrtf((float)o->view.m[0][0] * (float)o->view.m[0][0] + (float)o->view.m[0][1] * (float)o->view.m[0][1] +
                                    (float)o->view.m[0][2] * (float)o->view.m[0][2]) / 4096.0f;
        float warm = kind == FX_BLAST ? 1.0f - far : 1.0f;

        gfx_light(name, cc.x, cc.y, cc.w, half[ax] * (kind == FX_CLOUD ? 6.0f : 3.0f) * len, tint[0] * 1.6f * warm,
                  tint[1] * (kind == FX_BLAST ? 0.9f : 1.6f) * warm, tint[2] * (kind == FX_BLAST ? 0.4f : 1.6f) * warm);
    }
    if (slot >= 0) {
        FxKept[slot].sub = o->sub;
        FxKept[slot].frame = FrameNo;
        memcpy(FxKept[slot].was, now, sizeof(now));
    }
}

static struct {
    float at, from[3], fast;
} Went[REMASTER_POSE_SLOTS]; /* each player's: when it was last looked at, where it was, and how fast it's been going, a second */

/* What a hero rides or holds: each of its lines' pieces, put in its box of the game's model as that first moves and then moved as the
   game's thing has moved since (the turn that best takes its corners there), or its own shape with a surface on it */
/* Whether Ballistix's carts are the heroes' own ("still", on their lines): only if every player's can be drawn, or the one plain cart is
   everyone's as before */
static int own_carts(void) {
    static unsigned at;
    static int own;
    int i, b, k;

    if (at == FrameNo) {
        return own;
    }
    at = FrameNo;
    own = 1;
    for (i = 0; i < 4 && own; i++) {
        int hero = Heroes[i].hero_name;
        const RemasterMesh *m = hero >= 1 && hero <= 8 ? remaster_hero_mesh(hero) : NULL;

        for (b = DB_CharsBallCrash; b < DB_COUNT && !(Rides[b] && HeroOfModel[b] == hero); b++) {
        }
        own = m != NULL && m->nbones > 0 && Posing && b < DB_COUNT && remaster_rides_ready(b) && remaster_ride(hero, b) != NULL;
        for (k = own ? remaster_ride_next(b, -1) : -1; k >= 0 && !(remaster_prop_fit(k)->still && remaster_prop_fit(k)->cuts); k = remaster_ride_next(b, k)) {
        }
        own &= k >= 0;
    }
    return own;
}

/* A creature's move with the turn and the way its file gives all of it taken out (a flying fish rolls over and leaps, a bear bounds
   off down its track): the move that best puts its points back where they are at rest. Its limbs', fins' and tail's own moves are what's
   left, and the game's thing's turn is put on after, so it's the game's that carries it. */
static void creature_held(const RemasterMesh *rest, const RemasterMesh *m, Moved *back) {
    enum { FITTED = 160 };
    static V3 from[FITTED], to[FITTED];
    static s16 ids[FITTED];
    int n = 0, j, step = m->nvert / FITTED + 1;

    for (j = 0; j < m->nvert && n < FITTED; j += step, n++) {
        from[n].x = m->pos[j * 3], from[n].y = m->pos[j * 3 + 1], from[n].z = m->pos[j * 3 + 2];
        to[n].x = rest->pos[j * 3], to[n].y = rest->pos[j * 3 + 1], to[n].z = rest->pos[j * 3 + 2];
        ids[n] = (s16)n;
    }
    hm_fit(from, to, ids, n, back);
}

static int by_float(const void *a, const void *b) {
    return *(const float *)a < *(const float *)b ? -1 : *(const float *)a > *(const float *)b;
}

/* How the game's creature has moved where its rider sits: the turn that best takes the two fifths of its corners nearest the rider's hips
   to where they are. Its legs, neck and tail go their own ways, and a fit to all of it (remaster_ride_moved) leaves the rider as they
   stretch: a hatchling dropped away under its rider at the top of a jump. 0 if the model hasn't enough to tell by. */
static int seat_moved(const RideParts *r, const SVECTOR *v, Moved *mv) {
    enum { FITTED = 160, FEWEST = 12 };
    static V3 from[HERO_POINTS], to[HERO_POINTS];
    static s16 ids[HERO_POINTS];
    static float far[HERO_POINTS], sorted[HERO_POINTS];
    static uint8_t seen[HERO_POINTS];
    float hips[3] = { 0, 0, 0 }, most;
    int i, k, n = 0, kept = 0, step;

    if (r->nset[RIDE_HIPS] == 0 || r->corners > HERO_POINTS) {
        return 0;
    }
    for (i = 0; i < r->nset[RIDE_HIPS]; i++) {
        for (k = 0; k < 3; k++) {
            hips[k] += r->ref[r->set[RIDE_HIPS][i]][k] / (float)r->nset[RIDE_HIPS];
        }
    }
    memset(seen, 0, (size_t)r->corners);
    for (i = 0; i < r->nprop * 3; i++) {
        const int q = r->prop[i / 3][i % 3];

        if (q >= 0 && q < r->corners && !seen[q]) {
            const float x = r->ref[q][0] - hips[0], y = r->ref[q][1] - hips[1], z = r->ref[q][2] - hips[2];

            seen[q] = 1;
            ids[n] = (s16)q;
            sorted[n] = far[n] = x * x + y * y + z * z;
            n++;
        }
    }
    if (n < FEWEST) {
        return 0;
    }
    qsort(sorted, (size_t)n, sizeof(*sorted), by_float);
    k = n * 2 / 5 < FEWEST ? FEWEST : n * 2 / 5;
    most = sorted[k - 1];
    step = k / FITTED + 1;
    for (i = 0, k = 0; i < n && kept < FITTED; i++) {
        if (far[i] <= most && k++ % step == 0) {
            const int q = ids[i];

            from[q].x = r->ref[q][0], from[q].y = r->ref[q][1], from[q].z = r->ref[q][2];
            to[q].x = v[q].vx, to[q].y = v[q].vy, to[q].z = v[q].vz;
            ids[kept++] = (s16)q;
        }
    }
    hm_fit(from, to, ids, kept, mv);
    return 1;
}

#define STRETCH_LEAST 0.6f
#define STRETCH_MOST 1.8f
#define STRETCH_GONE 0.35f /* smaller than this every way, the game's put it away: it isn't drawn */
#define STRETCH_NONE 0.05f /* nearer its own size than this, it's its own size: the game's corners are whole numbers, and a kart isn't to shimmer */

/* How much the game's thing is stretched along each of its own axes: its corners' spread now, with the turn `mv` undone, against theirs as
   it first moved. The game squashes and stretches a pod as it sets off, lands and is hit, and a rigid fit can't. Returns 0 if the
   game's is gone. */
static int ride_stretched(const RideParts *r, const SVECTOR *v, const Moved *mv, float by[3]) {
    double sa[3] = { 0, 0, 0 }, sb[3] = { 0, 0, 0 }, saa[3] = { 0, 0, 0 }, sab[3] = { 0, 0, 0 };
    float raw[3], most = 0;
    int i, k, n = 0;

    for (i = 0; i < r->nprop * 3; i++) {
        const int q = r->prop[i / 3][i % 3];
        const V3 moved = { (float)v[q].vx - mv->to.x, (float)v[q].vy - mv->to.y, (float)v[q].vz - mv->to.z }, b = hm_unturned(mv, moved);
        const float a[3] = { r->ref[q][0] - mv->from.x, r->ref[q][1] - mv->from.y, r->ref[q][2] - mv->from.z }, bs[3] = { b.x, b.y, b.z };

        for (k = 0; k < 3; k++) {
            sa[k] += a[k], sb[k] += bs[k], saa[k] += (double)a[k] * a[k], sab[k] += (double)a[k] * bs[k];
        }
        n++;
    }
    for (k = 0; k < 3; k++) {
        const double var = n > 0 ? saa[k] - sa[k] * sa[k] / n : 0;
        float s = var > 1 ? (float)((sab[k] - sa[k] * sb[k] / n) / var) : 1;

        most = fmaxf(most, s);
        raw[k] = s;
        s = fabsf(s - 1) < STRETCH_NONE ? 1 : s > 1 ? s - STRETCH_NONE : s + STRETCH_NONE;
        by[k] = s < STRETCH_LEAST ? STRETCH_LEAST : s > STRETCH_MOST ? STRETCH_MOST : s;
    }
    /* smaller every way than a squash makes it: the game's shrinking it away (a pod, to nothing, as its rider's shot out of it) */
    if (most < STRETCH_LEAST) {
        for (k = 0; k < 3; k++) {
            by[k] = fmaxf(raw[k], 0);
        }
    }
    return most >= STRETCH_GONE;
}

#define SEAT_SUITS 160.0f /* where a ball cart's rider's hips are when the cart's cockpit is under them (Crash's), from its middle back */
#define SEAT_SPARE 20.0f  /* how much further back they can be and still be in it */
#define SEAT_RIM 90.0f    /* the least of the cart left behind them */

static void draw_ride(const RemasterObject *o, const SVECTOR *v, int n, FILE *out) {
    static RemasterMesh pieces[4]; /* by the piece: each player's is drawn before the next's is made */
    const RideParts *r = o->ride;
    int bank = bank_of(o->sub), i, k, j, c, piece = 0, going;
    float seconds = (float)((double)(platform_vblanks() % 21600000) / 60.0);
    Moved mv, seat;
    RemasterSprings springs;
    float stretch[3] = { 1, 1, 1 }, cockpit[3] = { 0, 0, 0 };
    int seated, at_seat = 0;

    if (r == NULL || r->nprop == 0 || r->corners != n || n > HERO_POINTS) {
        return;
    }
    seated = r->kind == KIND_POLAR || r->kind == KIND_SPLASH || r->kind == KIND_DINO;
    /* whether it's going anywhere: how far it's been moved in the last while (the cameras of the games stand still, or nearly) */
    {
        int slot = pose_slot(o);
        float d = 0;

        if (seconds > Went[slot].at + 0.05f || seconds < Went[slot].at) {
            for (k = 0; k < 3; k++) {
                float by = (float)o->view.t[k] - Went[slot].from[k];

                d += by * by;
                Went[slot].from[k] = (float)o->view.t[k];
            }
            d = sqrtf(d) / fmaxf(seconds - Went[slot].at, 0.01f);
            Went[slot].fast += (d - Went[slot].fast) * 0.35f;
            Went[slot].at = seconds;
        }
        going = Went[slot].fast > 120;
    }
    remaster_ride_moved(r, v, &mv);
    remaster_ride_springs(r, v, &mv, &springs);
    /* a creature goes with the game's where its rider is, and a pod's squashed and stretched as the game's is */
    at_seat = seated && seat_moved(r, v, &seat);
    if (r->kind == KIND_RACE && !ride_stretched(r, v, &mv, stretch)) {
        return;
    }
    /* a ball cart's cockpit under its rider: the cart (the "still" line with cut=) from its nose to its seat and from its seat to its tail
       made longer and shorter, so the seat's where the rider's hips are and its two ends where they were. The game's cart is open from
       its middle to its back, and the big heroes sit well back in it; the new one's cockpit is a hole in its middle, which they sat behind,
       on its tail. Everything on the cart goes with it. */
    if (r->kind == KIND_BALL && r->nset[RIDE_HIPS] > 0) {
        float hips = 0;

        for (i = 0; i < r->nset[RIDE_HIPS]; i++) {
            hips += r->ref[r->set[RIDE_HIPS][i]][2] / (float)r->nset[RIDE_HIPS];
        }
        for (i = remaster_ride_next(bank, -1); i >= 0 && !(remaster_prop_fit(i)->still && remaster_prop_fit(i)->cuts); i = remaster_ride_next(bank, i)) {
        }
        if (i >= 0 && hips > SEAT_SUITS + SEAT_SPARE) {
            const RemasterFit *cart = remaster_prop_fit(i);

            cockpit[0] = cart->box[4], cockpit[2] = cart->box[5];
            cockpit[1] = fminf(hips, cockpit[2] - SEAT_RIM);
            cockpit[1] = cockpit[1] > SEAT_SUITS && cockpit[2] - SEAT_RIM > SEAT_SUITS && SEAT_SUITS > cockpit[0] ? cockpit[1] : 0;
        }
    }
    /* (CRASHBASH_REMASTER_POSED: the game's own thing too, as -2, to see the new one against) */
    for (i = 0; out != NULL && out != stdin && i < r->nprop; i++) {
        fprintf(out, "-2");
        for (k = 0; k < 3; k++) {
            fprintf(out, " %d %d %d", v[r->prop[i][k]].vx, -v[r->prop[i][k]].vy, v[r->prop[i][k]].vz);
        }
        fprintf(out, " 255 255 255\n");
    }
    for (i = remaster_ride_next(bank, -1); i >= 0; i = remaster_ride_next(bank, i)) {
        const RemasterFit *fit = remaster_prop_fit(i);
        const RemasterMesh *m = remaster_prop_index(i);
        uint64_t name = ((uint64_t)(uintptr_t)o->sub + (uint64_t)i * 0x100000001B3ULL) * 0x9E3779B97F4A7C15ULL ^ 0x52454D5249444521ULL;
        RemasterMesh *d;
        const RemasterMesh *posed = NULL;
        float off[3] = { 0, 0, 0 }, ks[3], a = fit->turn * 3.14159265f / 180, cs = cosf(a), sn = sinf(a), mid[3], low;
        Moved back;
        Fit f;

        if (m == NULL || m->ntri == 0 || (fit->still && (!Drawn[DB_BallsVehicle] || !own_carts()))) {
            continue;
        }
        if (fit->skin > 0) {
            draw_skin(o, fit, i, name);
            continue;
        }
        if (fit->acts > 0) {
            const RemasterMesh *rest = m;

            m = creature_pose(i, m, fit, seconds, going);
            if (m == NULL) {
                continue;
            }
            posed = m;
            creature_held(rest, m, &back);
        }
        d = &pieces[piece++ & 3];
        {
            float *pos = realloc(d->pos, sizeof(float) * 3 * (size_t)m->nvert), *normal;

            d->pos = pos != NULL ? pos : d->pos;
            normal = pos != NULL ? realloc(d->normal, sizeof(float) * 3 * (size_t)m->nvert) : NULL;
            if (normal == NULL) {
                continue;
            }
            *d = *m;
            d->pos = pos;
            d->normal = normal;
            d->nbones = 0;
        }
        for (k = 0; k < 3; k++) {
            ks[k] = (fit->box[k * 2 + 1] - fit->box[k * 2]) / fmaxf(fit->max[k] - fit->min[k], 1e-6f);
            mid[k] = (fit->min[k] + fit->max[k]) / 2;
        }
        if (fit->whole) {
            ks[0] = ks[0] < ks[1] ? ks[0] : ks[1];
            ks[0] = ks[1] = ks[2] = ks[0] < ks[2] ? ks[0] : ks[2];
        }
        for (k = 0; k < 3; k++) {
            ks[k] *= fit->size;
        }
        low = fit->min[1];
        if (posed != NULL) {
            /* the creature as its move has it, where it is at rest; one that walks with its feet on its floor still, whatever it lifts */
            float least = 0;

            for (j = 0; j < m->nvert; j++) {
                const V3 at = { m->pos[j * 3], m->pos[j * 3 + 1], m->pos[j * 3 + 2] }, to = { m->normal[j * 3], m->normal[j * 3 + 1], m->normal[j * 3 + 2] };
                const V3 p = hm_moved(&back, at), w = hm_turned(&back, to);

                d->pos[j * 3] = p.x, d->pos[j * 3 + 1] = p.y, d->pos[j * 3 + 2] = p.z;
                d->normal[j * 3] = w.x, d->normal[j * 3 + 1] = w.y, d->normal[j * 3 + 2] = w.z;
                least = j == 0 || p.y < least ? p.y : least;
            }
            off[1] = r->kind == KIND_SPLASH ? 0 : low - least;
            m = d;
        }
        for (j = 0; j < m->nvert; j++) {
            const float q[3] = { m->pos[j * 3] + off[0], m->pos[j * 3 + 1] + off[1], m->pos[j * 3 + 2] + off[2] };
            const float u[3] = { m->normal[j * 3], m->normal[j * 3 + 1], m->normal[j * 3 + 2] };
            V3 p, w;

            p.x = (q[0] * cs + q[2] * sn - mid[0]) * ks[0] + (fit->box[0] + fit->box[1]) / 2;
            p.y = -(q[1] - low) * ks[1] - fit->box[2];
            p.z = -(-q[0] * sn + q[2] * cs - mid[2]) * ks[2] + (fit->box[4] + fit->box[5]) / 2;
            p = fit->steer ? remaster_steered(pose_slot(o), p, 0) : p;
            if (fit->still && cockpit[1] != 0) {
                p.z = p.z <= SEAT_SUITS ? cockpit[0] + (p.z - cockpit[0]) * (cockpit[1] - cockpit[0]) / (SEAT_SUITS - cockpit[0])
                                        : cockpit[1] + (p.z - SEAT_SUITS) * (cockpit[2] - cockpit[1]) / (cockpit[2] - SEAT_SUITS);
            }
            if (!fit->still) {
                p.x = mv.from.x + (p.x - mv.from.x) * stretch[0];
                p.y = mv.from.y + (p.y - mv.from.y) * stretch[1];
                p.z = mv.from.z + (p.z - mv.from.z) * stretch[2];
            }
            p = fit->still ? p : at_seat ? hm_moved(&seat, p) : remaster_sprung(&springs, &mv, p);
            w.x = u[0] * cs + u[2] * sn, w.y = -u[1], w.z = u[0] * sn - u[2] * cs;
            w = fit->steer ? remaster_steered(pose_slot(o), w, 1) : w;
            w = fit->still ? w : hm_turned(at_seat ? &seat : &mv, w);
            d->pos[j * 3] = p.x, d->pos[j * 3 + 1] = -p.y, d->pos[j * 3 + 2] = -p.z;
            d->normal[j * 3] = w.x, d->normal[j * 3 + 1] = -w.y, d->normal[j * 3 + 2] = -w.z;
        }
        if (fit->coat) {
            coat(d, m, fit->coated);
        }
        memset(&f, 0, sizeof(f));
        f.kx = f.ky = f.kz = f.cs = f.tc = f.rc = 1;
        f.shade = fit->shade;
        for (c = 0; c < 3; c++) {
            f.tint[c] = fit->tint[c];
        }
        f.prop = 1;
        f.leaves = fit->leaves;
        posed_write(out, d, &f, i);
        draw_mesh(o, d, &f, 16 + remaster_prop_pictures(i), name, -1);
    }
}

/* Ripper Roo's hat, his bow tie and his pogo stick: the lines of his model's bank with "part=", in the axes of the game's model in one frame of it */
static void draw_worn(const RemasterObject *o, const SVECTOR *v, int n) {
    static RemasterMesh d;
    int bank = bank_of(o->sub), i, j, k;

    if (o->hero != REMASTER_ROO || !remaster_rides_ready(bank)) {
        return;
    }
    for (i = remaster_ride_next(bank, -1); i >= 0; i = remaster_ride_next(bank, i)) {
        const RemasterFit *fit = remaster_prop_fit(i);
        const RemasterMesh *m = remaster_prop_index(i);
        RemasterWorn worn;
        float *pos, *normal;
        Fit f;

        if (m == NULL || m->ntri == 0 || !remaster_worn(fit->part, v, n, &worn) || (pos = realloc(d.pos, sizeof(float) * 3 * (size_t)m->nvert)) == NULL) {
            continue;
        }
        d.pos = pos;
        if ((normal = realloc(d.normal, sizeof(float) * 3 * (size_t)m->nvert)) == NULL) {
            continue;
        }
        d = *m;
        d.pos = pos;
        d.normal = normal;
        d.nbones = 0;
        for (j = 0; j < m->nvert; j++) {
            /* (a bar's points are in the game's model already, y and z the other way: tube_mesh) */
            V3 p = { m->pos[j * 3], -m->pos[j * 3 + 1], -m->pos[j * 3 + 2] }, w = { m->normal[j * 3], -m->normal[j * 3 + 1], -m->normal[j * 3 + 2] };

            if (worn.pole) {
                float t = (-6 - p.y) / 75;

                p.x += worn.ends[0][0] + (worn.ends[1][0] - worn.ends[0][0]) * t;
                p.z += worn.ends[0][2] + (worn.ends[1][2] - worn.ends[0][2]) * t - 15;
                p.y = worn.ends[0][1] + (worn.ends[1][1] - worn.ends[0][1]) * t;
            } else {
                p = hm_moved(&worn.move, p);
                w = hm_turned(&worn.move, w);
            }
            d.pos[j * 3] = p.x, d.pos[j * 3 + 1] = -p.y, d.pos[j * 3 + 2] = -p.z;
            d.normal[j * 3] = w.x, d.normal[j * 3 + 1] = -w.y, d.normal[j * 3 + 2] = -w.z;
        }
        memset(&f, 0, sizeof(f));
        f.kx = f.ky = f.kz = f.cs = f.tc = f.rc = 1;
        f.shade = fit->shade;
        for (k = 0; k < 3; k++) {
            f.tint[k] = fit->tint[k];
        }
        f.prop = 1;
        draw_mesh(o, &d, &f, 16 + remaster_prop_pictures(i), ((uint64_t)(uintptr_t)o->sub + (uint64_t)i * 0x100000001B3ULL) * 0x9E3779B97F4A7C15ULL ^ 0x52454D574F524E21ULL, -1);
    }
}

#define STEER_MOST 0.9f    /* as far as a wheel's ever turned */
#define STEER_FULL 3400.0f /* what a kart held hard over turns in a second, 4096 a turn */

/* How far a kart's steering wheel is turned, in radians to the right: by how fast the kart's turning, eased, as hands turn one */
static float steering(const RemasterObject *o) {
    static struct {
        float at, yaw, rate;
    } Steered[4];
    const RideParts *r = o->ride;
    const float now = (float)((double)(platform_vblanks() % 21600000) / 60.0);
    float yaw, by, t;
    int i = o->player;

    if (r == NULL || r->kind != KIND_RACE || i < 0 || i >= 4 || Heroes[i].hero_eng == NULL) {
        return 0;
    }
    yaw = (float)(Heroes[i].hero_eng->xform.rot.vy & 0xFFF);
    t = now - Steered[i].at;
    if (t > 0) {
        by = yaw - Steered[i].yaw;
        by = by > 2048 ? by - 4096 : by < -2048 ? by + 4096 : by;
        by = t < 0.25f ? by / t / STEER_FULL : 0;
        Steered[i].rate += (by - Steered[i].rate) * (t < 0.25f ? 1 - expf(-t * 7) : 1);
        Steered[i].yaw = yaw;
        Steered[i].at = now;
    } else if (t < 0) {
        Steered[i].at = now;
        Steered[i].rate = 0;
    }
    /* (a gentle bend is most of what they do: it shows, and a hard one's not much more) */
    return STEER_MOST * Steered[i].rate / (fabsf(Steered[i].rate) + 0.2f);
}

/* The new model, fitted to what the game drew */
static void draw_new(const RemasterObject *o) {
    const RemasterMesh *m = mesh_of(o);
    const RemasterFit *fit = o->prop >= 0 ? remaster_prop_fit(o->prop) : NULL;
    float height, k, mx, mz;
    Fit f;

    if (o->effect != 0) {
        if (o->verts != 0) {
            draw_effect(o);
        }
        return;
    }
    if (m == NULL || o->verts == 0) {
        return;
    }
    instance_of(o);
    if (o->prop >= 0 && bank_of(o->sub) == DB_BallsVehicle && fit != NULL && fit->cuts > 0 && own_carts()) {
        return; /* (each hero's own is drawn with them) */
    }
    if (fit != NULL && fit->placed) {
        if (!o->filler) {
            draw_placed(o);
        }
        return;
    }
    height = (float)(o->max[1] - o->min[1]);
    if (o->prop < 0) {
        hero_at(o);
        where_note(o);
        height = usual_height(o->hero, height);
    }
    if (Snooping > 0 && o->prop < 0 && NumHeights[o->hero] == HEIGHTS) {
        fprintf(stderr, "remaster snoop: hero %d sized by the game's height %.0f (now %d), its new model's %.3f\n", o->hero, height,
                o->max[1] - o->min[1], m->max[1] - m->min[1]);
    }
    memset(&f, 0, sizeof(f));
    k = height / (m->max[1] - m->min[1]);
    f.cx = (float)(o->min[0] + o->max[0]) / 2;
    f.cz = (float)(o->min[2] + o->max[2]) / 2;
    f.foot = (float)o->max[1];
    mx = (m->min[0] + m->max[0]) / 2;
    mz = (m->min[2] + m->max[2]) / 2;
    f.kx = f.ky = f.kz = k;
    f.cs = 1;
    f.tc = f.rc = 1;
    f.shade = 1;
    f.tint[0] = f.tint[1] = f.tint[2] = 1;
    f.height = height;
    f.prop = o->prop >= 0;
    if (o->prop >= 0) {
        float ex = (float)(o->max[0] - o->min[0]), ez = (float)(o->max[2] - o->min[2]);

        /* a prop fills the game's model's box, each way: a crate is a crate, whatever its size in the other game */
        f.kx = ex / fmaxf(m->max[0] - m->min[0], 1e-6f);
        f.kz = ez / fmaxf(m->max[2] - m->min[2], 1e-6f);
        if (fit->whole) {
            /* or keeps its own shape (a plant, a fruit): the largest that fits the box, and a flat box (a picture that faces the
               eye) by its other two ways */
            k = height > 0 ? f.ky : 1e30f;
            k = ex > 0 && f.kx < k ? f.kx : k;
            k = ez > 0 && f.kz < k ? f.kz : k;
            f.kx = f.ky = f.kz = k;
        }
        f.kx *= fit->size;
        f.ky *= fit->size;
        f.kz *= fit->size;
        f.shade = fit->shade;
        memcpy(f.tint, fit->tint, sizeof(f.tint));
        paint_tint(o, fit, f.tint);
        f.back = fit->back;
        f.sway = fit->sway;
        if (fit->spin > 0) {
            /* a picture's frames of something turning: the model turned as far round as the frame is */
            float turn = 6.2831853f * (float)(o->entity - fit->first) / (float)fit->spin;

            f.cs = cosf(turn);
            f.sn = sinf(turn);
        }
    }
    /* about its own middle */
    f.mx = mx * f.cs + mz * f.sn;
    f.mz = -mx * f.sn + mz * f.cs;
    f.my = m->min[1];
    /* (the game's fade to and from black, as it dims its own faces) */
    f.shade *= o->fade <= 0 ? 1 : o->fade >= 0x1000 ? 0 : 1 - (float)o->fade / 0x1000;
    /* a hero whose new model has a skeleton moves as the game's does (pose.c): its points are where the pose puts them, and it's
       fitted by its hips and its floor, not by the box round it */
    if (o->prop < 0 && m->nbones > 0 && Posing) {
        int slot = pose_slot(o), how;
        RemasterPosed posed;

        remaster_pose_steer(slot, steering(o));
        remaster_pose_facing(slot, atan2f(-(float)o->view.m[0][2], (float)o->view.m[2][2]));
        if (HeroPointsOf[slot] == o->sub && NumHeroPoints[slot] > 0 &&
            bank_of(o->sub) >= 0 &&
            (how = remaster_pose(slot, o->hero, bank_of(o->sub), m, HeroPoints[slot], NumHeroPoints[slot], &posed)) != 0) {
            RemasterMesh moved = *m;

            if (how == 1) {
                HeroPosedFrom[slot] = HeroGiven[slot];
                HeroPosedIn[slot] = FrameNo;
                HeroPosedIs[slot] = o->hero;
            }
            moved.pos = (float *)posed.pos;
            moved.normal = (float *)posed.normal;
            f.kx = f.ky = f.kz = posed.k;
            f.cx = f.cz = 0;
            f.mx = posed.mx;
            f.mz = posed.mz;
            f.my = posed.my;
            f.foot = posed.foot;
            draw_mesh(o, &moved, &f, o->hero, (uint64_t)(uintptr_t)o->sub * 0x9E3779B97F4A7C15ULL + Who ^ 0x52454D4153544552ULL, -1);
            {
                FILE *out = parade_on(o) ? stdin : o->ride != NULL ? posed_out(o) : NULL;

                posed_write(out, &moved, &f, -1);
                draw_ride(o, HeroPoints[slot], NumHeroPoints[slot], out);
                draw_worn(o, HeroPoints[slot], NumHeroPoints[slot]);
                parade_write(o);
                if (out != NULL && out != stdin) {
                    fclose(out);
                }
            }
            return;
        }
    }
    BakeAs = o->prop;
    draw_mesh(o, m, &f, o->prop >= 0 ? 16 + remaster_prop_pictures(o->prop) : o->hero,
              (uint64_t)(uintptr_t)o->sub * 0x9E3779B97F4A7C15ULL + Who ^ 0x52454D4153544552ULL, -1);
    BakeAs = -1;
}

static void snoop_done(void) {
    int i = SnoopAt;

    SnoopAt = -1;
    if (i < 0) {
        return;
    }
    if (Snooped[i].verts == 0) {
        /* none of its points were drawn this time (it's out of sight): forgotten, to be logged when some are */
        if (i == NumSnooped - 1) {
            NumSnooped--;
        }
        return;
    }
    if (Snooped[i].dbase >= (const void *)&HeroModelBank[0] && Snooped[i].dbase < (const void *)&HeroModelBank[DB_COUNT]) {
        fprintf(stderr, "remaster snoop: overlay %d, bank model %d entity %d: %d points, x %d..%d y %d..%d z %d..%d\n", overlay_loaded(),
                (int)((const struct obj_dbase *)Snooped[i].dbase - HeroModelBank), Snooped[i].entity, Snooped[i].verts, Snooped[i].min[0],
                Snooped[i].max[0], Snooped[i].min[1], Snooped[i].max[1], Snooped[i].min[2], Snooped[i].max[2]);
    } else {
        fprintf(stderr, "remaster snoop: overlay %d, model %p entity %d: %d points, x %d..%d y %d..%d z %d..%d\n", overlay_loaded(), Snooped[i].dbase,
                Snooped[i].entity, Snooped[i].verts, Snooped[i].min[0], Snooped[i].max[0], Snooped[i].min[1], Snooped[i].max[1],
                Snooped[i].min[2], Snooped[i].max[2]);
    }
}

/* Each model the game draws, the first time in an overlay */
static void snoop(const struct subengine *sub) {
    int i;

    snoop_done();
    if (Snooping < 0) {
        const char *e = getenv("CRASHBASH_REMASTER_POSE");

        Snooping = getenv("CRASHBASH_REMASTER_SNOOP") != NULL;
        Posing = e == NULL || e[0] != '0';
        e = getenv("CRASHBASH_REMASTER_EFFECTS");
        Effecting = e == NULL || e[0] != '0';
    }
    if (!Snooping || sub == NULL) {
        return;
    }
    if (overlay_loaded() != SnoopIn) {
        SnoopIn = overlay_loaded();
        NumSnooped = 0;
    }
    for (i = 0; i < NumSnooped; i++) {
        if (Snooped[i].dbase == sub->u6C.dbase && Snooped[i].entity == sub->entity) {
            return;
        }
    }
    if (NumSnooped < SNOOP_MAX) {
        i = NumSnooped++;
        Snooped[i].dbase = sub->u6C.dbase;
        Snooped[i].entity = sub->entity;
        Snooped[i].verts = 0;
        Snooped[i].min[0] = Snooped[i].min[1] = Snooped[i].min[2] = 0x7FFF;
        Snooped[i].max[0] = Snooped[i].max[1] = Snooped[i].max[2] = -0x8000;
        SnoopAt = i;
    }
}

/* Whether it's one of the models CRASHBASH_REMASTER_HIDE leaves out */
static int hidden(const struct subengine *sub) {
    int i, bank;

    if (NumHidden < 0) {
        const char *list = getenv("CRASHBASH_REMASTER_HIDE");

        NumHidden = 0;
        while (list != NULL && *list && NumHidden < HIDE_MAX) {
            char entity[16];

            if (sscanf(list, "%d:%15[^,]", &HideBank[NumHidden], entity) == 2) {
                HideEntity[NumHidden++] = entity[0] == '*' ? -1 : atoi(entity);
            }
            list = strchr(list, ',');
            list = list != NULL ? list + 1 : NULL;
        }
    }
    bank = bank_of(sub);
    if (NumHidden == 0 || bank < 0) {
        return 0;
    }
    for (i = 0; i < NumHidden; i++) {
        if (HideBank[i] == bank && (HideEntity[i] < 0 || HideEntity[i] == sub->entity)) {
            return 1;
        }
    }
    return 0;
}

/* Whether it's the game's blob shadow where the remaster's sun casts real ones: the dark round the game lays under a hero, a
   crate and a fruit (the powerups' 8193, one model for all), left out in an arena whose pieces are the remaster's (the user's
   word: hide them). In the game's other arenas it stays: what's not swapped there casts nothing else. */
static int blob_left_out(const struct subengine *sub) {
    int i;

    if (sub == NULL || sub->u6C.dbase != &HeroModelBank[23] || sub->entity != 8193 || !settings()->remaster || launcher_open() ||
        !remaster_models_ready() || !gfx_sun_casts()) {
        return 0;
    }
    for (i = 0; i < remaster_arena_count(); i++) {
        int bank = remaster_arena_look(i)->bank;

        if (Drawn[bank] && remaster_arena(bank) && look_ready(bank)) {
            return 1;
        }
    }
    return 0;
}

/* Whether it's a part of an arena that the arena's placed pieces stand in for, and nothing is drawn in its place (model.h, hides) */
static int left_out(const struct subengine *sub) {
    int prop, bank = bank_of(sub);

    if (bank < 0 || !settings()->remaster || launcher_open()) {
        return 0;
    }
    if (bank == DB_BallsVehicle && sub->entity == 8194 && remaster_rides_ready(bank) && remaster_prop_mesh(bank, 8196, Drawn, &prop) != NULL) {
        return 1; /* (the flat shadow under Ballistix's carts, which came up through the new ones: they cast their own) */
    }
    return remaster_prop_mesh(bank, sub->entity, Drawn, &prop) != NULL && remaster_prop_fit(prop)->hides && (look_ready(bank) || !remaster_arena(bank));
}

/* Whether the remaster's look is on in the game being drawn */
int remaster_look(void) {
    return settings()->remaster && !launcher_open();
}

/* A hero's face on the panel: Nitro-Fueled's icon of that racer from its menus (148 x 148, the head cut out, its rows from
   the bottom up), read the first time it's asked for. The game's face is tw x th texels, wider than tall, and a picture
   standing for it fills it. The game's own faces are drawn wide to fill that, and so is the icon (the user's word: stretch
   them out): the head, without the clear margin round it, is as tall as the face's place and FACE_STRETCH times as wide
   as it would be unstretched, or as wide as the place if that's less.
   Those who joined that game later (Brio, Koala Kong, Rilla Roo and Komodo Moe) have theirs in its update. */
#define FACE_STRETCH 1.45f
#define MENU_FACE 192
int remaster_boss_face(int bank, int index) {
    /* (their files' own pictures; the Bearminator's stays the game's: that bear has no icon) */
    return bank == DB_Papu && index == 10                         ? REMASTER_PAPU
           : bank == DB_ArenaBossKomodoKomodotank && index == 14  ? REMASTER_MOE
           : bank == DB_ArenaBossKomodoKomodotank && index == 15  ? REMASTER_JOE
           : bank == DB_ArenaBossOxideArena && index == 136       ? REMASTER_OXIDE
                                                                  : 0;
}

const uint32_t *remaster_face(int hero, int tw, int th, int *w, int *h) {
    static struct {
        uint32_t *rgba;
        int w, h, tried;
    } Face[REMASTER_FIGURES];

    if (hero < 1 || hero > REMASTER_FIGURES || remaster_icon(hero) == NULL || tw < 1 || th < 1 || !settings()->remaster || launcher_open() ) {
        return NULL;
    }
    if (!Face[hero - 1].tried) {
        const uint32_t *icon = remaster_icon(hero)->rgba;
        uint32_t *out = NULL;
        int iw = remaster_icon(hero)->w, ih = remaster_icon(hero)->h, ow = 0, oh = 0, x, y, x0, x1, y0, y1;

        Face[hero - 1].tried = 1;
        /* the head's own box in the icon: what isn't clear */
        x0 = iw, x1 = -1, y0 = ih, y1 = -1;
        for (y = 0; icon != NULL && y < ih; y++) {
            for (x = 0; x < iw; x++) {
                if ((icon[y * iw + x] >> 24) > 16) {
                    x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
                }
            }
        }
        if (icon != NULL && x1 > x0 && y1 > y0) {
            int bw = x1 - x0 + 1, bh = y1 - y0 + 1, dw, dh;

            /* a picture of the place's shape with the head's box the whole of one side of it, and the head drawn over as much
               of the other as the stretch allows, in the middle */
            if (tw * bh > th * bw) {
                oh = bh, ow = bh * tw / th;
                dh = oh, dw = (int)((float)bw * FACE_STRETCH);
                dw = dw > ow ? ow : dw;
            } else {
                ow = bw, oh = bw * th / tw;
                dw = ow, dh = oh;
            }
            out = calloc((size_t)ow * (size_t)oh, sizeof(uint32_t));
            for (y = 0; out != NULL && y < dh; y++) {
                /* (the icon's rows are from the bottom up) */
                float fy = ((float)y + 0.5f) * (float)bh / (float)dh - 0.5f;
                int ya = fy < 0 ? 0 : (int)fy, yb = ya + 1 < bh ? ya + 1 : bh - 1, c;
                float ty = fy < 0 ? 0 : fy - (float)ya;
                const uint32_t *ra = &icon[(y1 - ya) * iw + x0], *rb = &icon[(y1 - yb) * iw + x0];

                for (x = 0; x < dw; x++) {
                    float fx = ((float)x + 0.5f) * (float)bw / (float)dw - 0.5f;
                    int xa = fx < 0 ? 0 : (int)fx, xb = xa + 1 < bw ? xa + 1 : bw - 1;
                    float tx = fx < 0 ? 0 : fx - (float)xa, a[4] = { 0, 0, 0, 0 };
                    const uint32_t from[4] = { ra[xa], ra[xb], rb[xa], rb[xb] };
                    const float share[4] = { (1 - tx) * (1 - ty), tx * (1 - ty), (1 - tx) * ty, tx * ty };
                    uint32_t px = 0;
                    int k;

                    /* (colours weighed by how solid each is, so a clear pixel's colour doesn't come into the head's edge) */
                    for (k = 0; k < 4; k++) {
                        float solid = (float)(from[k] >> 24) * share[k];

                        a[3] += solid;
                        for (c = 0; c < 3; c++) {
                            a[c] += (float)((from[k] >> (8 * c)) & 255) * solid;
                        }
                    }
                    if (a[3] > 0.5f) {
                        for (c = 0; c < 3; c++) {
                            px |= (uint32_t)(a[c] / a[3] + 0.5f) << (8 * c);
                        }
                        px |= (uint32_t)(a[3] + 0.5f) << 24;
                    }
                    out[((oh - dh) / 2 + y) * ow + (ow - dw) / 2 + x] = px;
                }
            }
            Face[hero - 1].w = ow;
            Face[hero - 1].h = oh;
        }
        free(icon);
        Face[hero - 1].rgba = out;
        remaster_note("remaster: hero %d's face on the panel %s", hero, out != NULL ? "is Nitro-Fueled's icon" : "has no icon read");
    }
    *w = Face[hero - 1].w;
    *h = Face[hero - 1].h;
    return Face[hero - 1].rgba;
}

/* A hero's picture on the menus, where they're picked and before a battle: the same icon, as it is, on a square of the colour the game has
   behind his (a little lighter to its top) */
const uint32_t *remaster_menu_face(int hero, int *w, int *h) {
    static const uint8_t Back[9][3] = { { 0 }, { 250, 160, 30 }, { 245, 95, 165 }, { 110, 185, 30 }, { 190, 60, 190 }, { 25, 135, 85 }, { 30, 195, 205 }, { 40, 85, 215 }, { 110, 50, 195 } };
    static uint32_t *made[9];
    static int tried[9];
    int iw = 0, ih = 0, x, y, c;

    if (hero < 1 || hero > 8 || !remaster_look() || nitro_status() == NITRO_NONE) {
        return NULL;
    }
    if (!tried[hero]) {
        const uint32_t *icon = remaster_face(hero, 1000, 1450, &iw, &ih); /* (that shape's place has him in his own) */

        tried[hero] = 1;
        made[hero] = icon != NULL ? malloc(sizeof(uint32_t) * MENU_FACE * MENU_FACE) : NULL;
        for (y = 0; made[hero] != NULL && y < MENU_FACE; y++) {
            for (x = 0; x < MENU_FACE; x++) {
                /* the head as large as fits, in the middle */
                const float far = (float)(iw > ih ? iw : ih) * 1.04f / MENU_FACE;
                const int ix = (int)(((float)x + 0.5f - MENU_FACE / 2.0f) * far + (float)iw / 2), iy = (int)(((float)y + 0.5f - MENU_FACE / 2.0f) * far + (float)ih / 2);
                const uint32_t px = ix >= 0 && iy >= 0 && ix < iw && iy < ih ? icon[iy * iw + ix] : 0;
                const float light = 1.15f - 0.5f * (float)y / MENU_FACE, solid = (float)(px >> 24) / 255;
                uint32_t out = 0xFF000000u;

                for (c = 0; c < 3; c++) {
                    float back = (float)Back[hero][c] * light, v = (back > 255 ? 255 : back) * (1 - solid) + (float)((px >> (8 * c)) & 255) * solid;

                    out |= (uint32_t)(v + 0.5f) << (8 * c);
                }
                made[hero][y * MENU_FACE + x] = out;
            }
        }
    }
    *w = *h = MENU_FACE;
    return made[hero];
}

void remaster_owner(const struct subengine *sub) {
    int player = 0, hero, bank = bank_of(sub);

    snoop(sub);
    Hiding = hidden(sub) || blob_left_out(sub) || left_out(sub);
    if (bank >= 0) {
        Drawn[bank] = 2;
        Drawn[remaster_like(bank, NULL)] = 2;
        cut_to(bank);
    }
    if (Taking != NULL) {
        RemasterObject *o = Taking;

        Taking = NULL;
        if (settings()->remaster) {
            {
                double from = gfx_now_ms();

                draw_new(o);
                DrawTime += gfx_now_ms() - from;
            }
        }
    }
    /* not under the launcher: its examples of the heroes are the game's own (the user's word) */
    hero = sub != NULL && !launcher_open() ? hero_of(sub, &player) : 0;
    if (hero != 0 && Count < MAX_OBJECTS) {
        RemasterObject *o = &Objects[Count++];

        o->sub = sub;
        o->player = player;
        o->hero = hero;
        o->prop = -1;
        o->entity = sub->entity;
        o->verts = 0;
        o->effect = 0;
        o->ride = bank >= 0 && Rides[bank] ? remaster_ride(hero, bank) : NULL;
        Taking = o;
    } else if (hero == 0 && sub != NULL && !launcher_open() && Count < MAX_OBJECTS && bank >= 0) {
        /* one of the props swapped (remaster/props.txt) */
        int prop;

        if (remaster_rides_ready(bank) && remaster_prop_mesh(bank, sub->entity, Drawn, &prop) != NULL &&
            !remaster_prop_fit(prop)->hides &&
            (!remaster_prop_fit(prop)->placed || look_ready(bank) || !remaster_arena(bank))) {
            RemasterObject *o = &Objects[Count++];

            o->sub = sub;
            o->player = -1;
            o->hero = 0;
            o->prop = prop;
            o->paint = 0;
            o->filler = Filler;
            o->entity = sub->entity;
            o->verts = 0;
            o->effect = 0;
            Taking = o;
        } else if (effect_of(sub) != 0 && settings()->remaster && remaster_burst_image(0) != NULL) {
            RemasterObject *o = &Objects[Count++];

            o->sub = sub;
            o->player = -1;
            o->hero = 0;
            o->prop = -1;
            o->entity = sub->entity;
            o->verts = 0;
            o->effect = effect_of(sub);
            Taking = o;
        }
    }
}
