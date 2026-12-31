/* The remaster layer's heroes moved as the game's move (docs/REMASTER.md, The heroes move).
 *
 * The game's heroes have no skeleton: a move is its model's points, frame by frame. Nitro-Fueled's drivers have one (nitro.c reads
 * it with the model: each bone's joint as the model rests, and the bones each point moves with), but its moves are a kart's. So the
 * new model is posed from the game's own, every frame:
 * - where the game's hero's hips, chest, head, shoulders, elbows, hands and feet are is measured on its model as it's drawn, each
 *   the middle of the corners round a marker (the hero packs' maps of each hero on foot, bash/packtemplate.h, made for the same
 *   job: packfollow.c);
 * - the new model's trunk is put on the hips and turned as the game's has turned since it first moved (its chest over its hips,
 *   its shoulders across); its head leans as the game's does from its chest; each arm's two bones point as the game's do, shoulder
 *   to elbow and elbow to hand; each leg reaches (two bones, the knee forward) from its hip for where the game's foot is, the
 *   foot flat and facing as the trunk does;
 * - every other bone (fingers, a face, ears, hair, a tail) goes with the one it hangs from, and each point with its bones.
 * Only directions and the feet's places are taken, never a length: the new model keeps its own shape, whatever the game's is.
 * Nothing here is read by the game. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "bash/main.h"
#include "bash/modelbank.h"
#include "bash/herodef.h"
#include "bash/heromake.h"
#include "bash/packtemplate.h"
#include "face.h"
#include "model.h"
#include "../platform/platform.h"
#include "pose.h"

enum { J_HIPS, J_CHEST, J_HEAD, J_SHOULDER, J_ELBOW = J_SHOULDER + 2, J_HAND = J_ELBOW + 2, J_FOOT = J_HAND + 2, J_KNEE = J_FOOT + 2,
       J_HIP = J_KNEE + 2, JOINTS = J_HIP + 2 };
/* the skeleton's bones the pose turns itself; a pair's first is the one on the side where x is less, as a map's is */
enum { B_PELVIS, B_NECK, B_UPPER, B_FORE = B_UPPER + 2, B_HAND = B_FORE + 2, B_THIGH = B_HAND + 2, B_CALF = B_THIGH + 2,
       B_FOOT = B_CALF + 2, B_TOE = B_FOOT + 2, BONES = B_TOE + 2 };
#define HAND_CLEAR 0.07f /* a hand's kept this far over the ground, of the model's height */
#define NEAREST 6      /* a marker's corners: out to its nearest so many, */
#define FARTHEST 5.0f  /* at least the map's r and at most this many times it (packfollow.c, map_reach) */

typedef struct {
    float m[3][3], t[3]; /* a bone's points turned and moved from where they rest */
} Move;

typedef struct {
    int tried, ok, hero, bank, corners;
    int legless; /* (a boss's, or a hero's in a hatch or a cockpit) only its upper half is the game's, and is drawn */
    float (*curl)[4]; /* bones: a finger's joint's axis as it rests and how far it's closed on it (0: none), where it holds something */
    float side, turning, shown; /* which way its head faced when it was last drawn, how fast that's turning, and when */
    const RideParts *ride;
    struct {
        int on;
        float at[3], way[3];       /* a bar it holds: the middle of its fist on it, and the bar's way, in the game's model as it first moves */
        float in[3], along[3], out[3]; /* its closed hand as it rests: the middle of the hollow its fingers make, the way a bar goes through that, and the way its
                                      fingers point */
    } hold[2];
    struct {
        float a[3], b[3]; /* what it carries, a mallet's handle or a keg, end to end, in the game's model as it first moves; */
        float r;          /* how thick (a handle: 0), which a palm goes on; a handle a fist goes round */
    } carry;
    int carries;
    float wheel[3]; /* the middle of the steering wheel it holds, in the game's model as it first moves */
    float grasp[2]; /* how much each hand holds of it this frame, 0 to 1 */
    int seated;  /* and those of a cart, whose cockpit is open: its legs, which the game's has none of, are sat with its feet ahead of it */
    float cockpit; /* how high the cockpit's floor is under its hips, in its own units */
    float ground; /* the floor's height in its own units: under what it rides, or its own feet */
    int free_hands; /* though its hands hold nothing there: its arms go the game's way, as on foot */
    int peg[2];  /* no marker of that knee: its foot's are its toes' */
    int rides;   /* it rides something: its hips, hands and feet are where the game's are, not only its limbs' ways */
    int failed[8], nfailed; /* the counts of points it couldn't be posed from */
    const RemasterMesh *mesh;
    short *set[JOINTS]; /* each joint's corners of the game's model */
    int nset[JOINTS];
    V3 *rest;           /* all the corners of the game's model as it first moves (NULL: a boss's), */
    short *skull;       /* and those of its head, whose turn is the head's */
    int nskull;
    short *trunk;       /* the new model's points that go with its trunk, which are kept over the ground when it's down on it */
    int ntrunk;
    short *part[3];     /* the corners of the game's model that go with its hips, with its chest and with its tail, as it first moves: each turns as one */
    int npart[3];
    float hips_at[3];   /* the middle of its hips' joint in the game's model as it first moves */
    int spine[6], nspine; /* the new model's spine, from over its hips up to the bone its arms and neck hang from */
    int tail;           /* the first bone of its tail, or -1 */
    int posed;          /* it's been posed, so its points are there to be drawn again */
    float seen[JOINTS][3]; /* where each joint is this frame, in the game's model */
    float ref[JOINTS][3]; /* where each joint is as the game's model first moves, in the new model's axes */
    int bone[BONES];
    float k, mx, mz, my, foot, rise; /* the fit (RemasterPosed), and how high the new hips are for the game's */
    float *pos, *normal;
    Move *moves;
} Pose;
static Pose Poses[REMASTER_POSE_SLOTS];
/* the joints are in the riding models' order (packtemplate.h) */
_Static_assert((int)J_HIPS == RIDE_HIPS && (int)J_SHOULDER == RIDE_SHOULDER && (int)J_FOOT == RIDE_FOOT && (int)J_HIP == RIDE_HIP && (int)JOINTS == RIDE_JOINTS,
               "pose.c's joints go with packtemplate.h's");

/* CRASHBASH_REMASTER_RIDES=FOLDER: what a hero rides or holds is written there as the model first moves, as KIND_HERO_BANK.obj, with its
   joints' middles as comments, to fit a new one to */
static void ride_dump(int hero, int bank, const RideParts *r) {
    const char *to = getenv("CRASHBASH_REMASTER_RIDES");
    char path[600];
    FILE *f;
    int i, k;

    if (to == NULL || *to == 0) {
        return;
    }
    snprintf(path, sizeof(path), "%s/%d_%d_%d.obj", to, (int)r->kind, hero, bank);
    f = fopen(path, "w");
    if (f == NULL) {
        return;
    }
    for (i = 0; i < RIDE_JOINTS; i++) {
        float mid[3] = { 0, 0, 0 };

        for (k = 0; k < r->nset[i] * 3; k++) {
            mid[k % 3] += r->ref[r->set[i][k / 3]][k % 3] / (float)r->nset[i];
        }
        fprintf(f, "# joint %d %d %.0f %.0f %.0f\n", i, (int)r->nset[i], (double)mid[0], (double)mid[1], (double)mid[2]);
    }
    for (i = 0; i < r->corners; i++) {
        fprintf(f, "v %.1f %.1f %.1f\n", (double)r->ref[i][0], (double)r->ref[i][1], (double)r->ref[i][2]);
    }
    for (i = 0; i < r->nprop; i++) {
        fprintf(f, "f %d %d %d\n", r->prop[i][0] + 1, r->prop[i][1] + 1, r->prop[i][2] + 1);
    }
    fclose(f);
}

const RideParts *remaster_ride(int hero, int bank) {
    static RideParts Parts[DB_COUNT];
    static uint8_t tried[DB_COUNT]; /* 1: there, 2: not */

    if (hero < 1 || hero > 8 || bank < 0 || bank >= DB_COUNT) {
        return NULL;
    }
    if (!tried[bank]) {
        tried[bank] = pack_ride_parts(hero, bank, &Parts[bank]) ? 1 : 2;
        if (tried[bank] == 1) {
            ride_dump(hero, bank, &Parts[bank]);
        }
    }
    return tried[bank] == 1 ? &Parts[bank] : NULL;
}

static void vsub(const float a[3], const float b[3], float out[3]) {
    out[0] = a[0] - b[0], out[1] = a[1] - b[1], out[2] = a[2] - b[2];
}
static float vdot(const float a[3], const float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
static void vcross(const float a[3], const float b[3], float out[3]) {
    float x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];

    out[0] = x, out[1] = y, out[2] = z;
}
/* made a unit; 0 if it has no length to speak of (and it's left) */
static int vunit(float a[3]) {
    float l = sqrtf(vdot(a, a));

    if (l < 1e-6f) {
        return 0;
    }
    a[0] /= l, a[1] /= l, a[2] /= l;
    return 1;
}
static void mapply(const float m[3][3], const float v[3], float out[3]) {
    float x = m[0][0] * v[0] + m[0][1] * v[1] + m[0][2] * v[2], y = m[1][0] * v[0] + m[1][1] * v[1] + m[1][2] * v[2];
    float z = m[2][0] * v[0] + m[2][1] * v[1] + m[2][2] * v[2];

    out[0] = x, out[1] = y, out[2] = z;
}
static void mmul(const float a[3][3], const float b[3][3], float out[3][3]) {
    float r[3][3];
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
        }
    }
    memcpy(out, r, sizeof(r));
}
static void midentity(float m[3][3]) {
    memset(m, 0, sizeof(float) * 9);
    m[0][0] = m[1][1] = m[2][2] = 1;
}
/* The least turn that takes one unit way to another */
static void swing(const float a[3], const float b[3], float out[3][3]) {
    float v[3], c = vdot(a, b), k;

    vcross(a, b, v);
    if (c < -0.9999f) {
        /* right round: half a turn about any way across it */
        float side[3] = { 1, 0, 0 }, axis[3];

        if (fabsf(a[0]) > 0.9f) {
            side[0] = 0, side[1] = 1;
        }
        vcross(a, side, axis);
        vunit(axis);
        out[0][0] = 2 * axis[0] * axis[0] - 1, out[0][1] = 2 * axis[0] * axis[1], out[0][2] = 2 * axis[0] * axis[2];
        out[1][0] = 2 * axis[1] * axis[0], out[1][1] = 2 * axis[1] * axis[1] - 1, out[1][2] = 2 * axis[1] * axis[2];
        out[2][0] = 2 * axis[2] * axis[0], out[2][1] = 2 * axis[2] * axis[1], out[2][2] = 2 * axis[2] * axis[2] - 1;
        return;
    }
    k = 1 / (1 + c);
    out[0][0] = c + k * v[0] * v[0], out[0][1] = k * v[0] * v[1] - v[2], out[0][2] = k * v[0] * v[2] + v[1];
    out[1][0] = k * v[1] * v[0] + v[2], out[1][1] = c + k * v[1] * v[1], out[1][2] = k * v[1] * v[2] - v[0];
    out[2][0] = k * v[2] * v[0] - v[1], out[2][1] = k * v[2] * v[1] + v[0], out[2][2] = c + k * v[2] * v[2];
}
/* A body's lie as a turn: its way across, its way up (which is kept) and the way it faces, in its columns. 0 if it has none */
static int lie(const float up_in[3], const float across_in[3], float out[3][3]) {
    float up[3], across[3], front[3], d;
    int i;

    memcpy(up, up_in, sizeof(up));
    memcpy(across, across_in, sizeof(across));
    if (!vunit(up)) {
        return 0;
    }
    d = vdot(across, up);
    for (i = 0; i < 3; i++) {
        across[i] -= up[i] * d;
    }
    if (!vunit(across)) {
        return 0;
    }
    vcross(across, up, front);
    for (i = 0; i < 3; i++) {
        out[i][0] = across[i], out[i][1] = up[i], out[i][2] = front[i];
    }
    return 1;
}
/* A bone's move: turned by m about where its joint rests, which goes to `to` */
static void move_set(Move *mv, const float m[3][3], const float rest[3], const float to[3]) {
    float turned[3];

    memcpy(mv->m, m, sizeof(mv->m));
    mapply(m, rest, turned);
    vsub(to, turned, mv->t);
}
static void move_point(const Move *mv, const float p[3], float out[3]) {
    mapply(mv->m, p, out);
    out[0] += mv->t[0], out[1] += mv->t[1], out[2] += mv->t[2];
}

static int finger(const RemasterMesh *m, int b) {
    static const char *const Of[] = { "_Index", "_Middle", "_Ring", "_Pinky", "_Thumb" };
    int i;

    for (i = 0; b >= 0 && i < (int)SDL_arraysize(Of); i++) {
        if (strstr(m->bone_name[b], Of[i]) != NULL) {
            return i + 1;
        }
    }
    return 0;
}

static int finger_next(const RemasterMesh *m, int b) {
    int i;

    for (i = b + 1; b >= 0 && i < m->nbones; i++) {
        if (m->bone_parent[i] == b && finger(m, i)) {
            return i;
        }
    }
    return -1;
}

/* A hand that holds something is closed: each finger's three joints turned the way it's bent already as the model rests */
static float (*curl_fingers(const RemasterMesh *m))[4] {
    static const float Closed[3] = { 48, 62, 45 };
    float (*curl)[4] = calloc((size_t)m->nbones + 1, sizeof(*curl));
    int a, j, k;

    for (a = 0; curl != NULL && a < m->nbones; a++) {
        int chain[3], thumb = finger(m, a) == 5;
        float u[3], w[3], x[3];

        chain[0] = a;
        if (!finger(m, a) || finger(m, m->bone_parent[a])) {
            continue;
        }
        chain[1] = finger_next(m, a);
        chain[2] = finger_next(m, chain[1]);
        if (chain[2] < 0) {
            continue;
        }
        vsub(&m->bone_at[chain[1] * 3], &m->bone_at[a * 3], u);
        vsub(&m->bone_at[chain[2] * 3], &m->bone_at[chain[1] * 3], w);
        x[0] = u[1] * w[2] - u[2] * w[1], x[1] = u[2] * w[0] - u[0] * w[2], x[2] = u[0] * w[1] - u[1] * w[0];
        if (sqrtf(vdot(x, x)) < 0.12f * sqrtf(vdot(u, u) * vdot(w, w))) {
            /* a straight finger: towards its palm, the lower side of the hand's fan of fingers (its arms are out as it rests) */
            const float *hand = &m->bone_at[m->bone_parent[a] * 3];
            float one[3], two[3], palm[3], widest = 0;

            memset(palm, 0, sizeof(palm));
            for (j = 0; j < m->nbones; j++) {
                for (k = j + 1; k < m->nbones; k++) {
                    float n[3], l;

                    if (m->bone_parent[j] != m->bone_parent[a] || m->bone_parent[k] != m->bone_parent[a] || !finger(m, j) || !finger(m, k) ||
                        finger(m, j) == 5 || finger(m, k) == 5) {
                        continue;
                    }
                    vsub(&m->bone_at[j * 3], hand, one);
                    vsub(&m->bone_at[k * 3], hand, two);
                    n[0] = one[1] * two[2] - one[2] * two[1], n[1] = one[2] * two[0] - one[0] * two[2], n[2] = one[0] * two[1] - one[1] * two[0];
                    l = vdot(n, n);
                    if (l > widest) {
                        widest = l;
                        memcpy(palm, n, sizeof(palm));
                    }
                }
            }
            if (palm[1] > 0) {
                palm[0] = -palm[0], palm[1] = -palm[1], palm[2] = -palm[2];
            }
            x[0] = u[1] * palm[2] - u[2] * palm[1], x[1] = u[2] * palm[0] - u[0] * palm[2], x[2] = u[0] * palm[1] - u[1] * palm[0];
        }
        if (!vunit(x)) {
            continue;
        }
        for (j = 0; j < 3; j++) {
            for (k = 0; k < 3; k++) {
                curl[chain[j]][k] = x[k];
            }
            curl[chain[j]][3] = Closed[j] * (thumb ? 0.55f : 1) * 3.14159265f / 180;
        }
    }
    return curl;
}

static void pose_free(Pose *p) {
    int j;

    for (j = 0; j < JOINTS; j++) {
        free(p->set[j]);
    }
    free(p->pos);
    free(p->normal);
    free(p->moves);
    free(p->curl);
    free(p->rest);
    free(p->skull);
    free(p->trunk);
    free(p->part[0]);
    free(p->part[1]);
    free(p->part[2]);
    memset(p, 0, sizeof(*p));
}

static s32 keep_all(void *ctx, const V3 *rest, s32 n, s32 textured) {
    (void)ctx, (void)rest, (void)n, (void)textured;
    return 1;
}

/* The bosses' maps, and those of the heroes' own models in the cutscenes (cutmap.py): each joint the middle of these of the game's points (the model's own order, whatever it's doing), and where that
   is in the frame the pose is measured from. Found by scratch tools from every frame of each boss's fight, as groups of points that
   keep their distances whatever he does (docs/REMASTER.md, The bosses). Where the game has only his upper half (Oxide in his craft,
   the brothers in their tanks) there are no feet, and the new model's legs aren't drawn. Only numbers for where things are: no art. */
typedef struct {
    short figure, bank, points, top, floor;
    struct {
        short n, at[24];
        float ref[3];
    } joint[J_KNEE];
} BossMap;
static const BossMap Bosses[] = {
    { 1, DB_MainmenuModels, 473, -450, 2, /* Crash on the title */
      {
        { 6, { 284, 285, 299, 300, 310, 338 }, { 0.0f, -155.0f, 9.0f } },
        { 6, { 207, 209, 211, 213, 265, 273 }, { 0.0f, -233.0f, 29.3f } },
        { 24, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 14, 15, 16, 19, 20, 21, 22, 23, 24, 25, 26, 34 }, { 7.2f, -358.2f, -68.8f } },
        { 2, { 171, 172 }, { -55.0f, -298.0f, -4.0f } },
        { 2, { 79, 80 }, { 55.5f, -298.5f, -4.5f } },
        { 3, { 165, 167, 169 }, { -83.7f, -213.7f, 58.7f } },
        { 3, { 77, 227, 228 }, { 82.7f, -209.3f, 48.3f } },
        { 12, { 162, 164, 166, 368, 369, 370, 374, 376, 378, 381, 382, 391 }, { -80.2f, -144.5f, -9.5f } },
        { 13, { 60, 61, 62, 66, 68, 70, 71, 73, 74, 75, 76, 94, 97 }, { 86.9f, -135.9f, -15.6f } },
        { 10, { 292, 294, 371, 443, 451, 452, 453, 454, 455, 461 }, { -59.3f, -32.6f, -27.9f } },
        { 15, { 63, 64, 280, 320, 322, 417, 418, 419, 420, 422, 423, 424, 425, 426, 427 }, { 53.3f, -45.6f, -46.5f } },
      } },
    { 2, REMASTER_CUTSCENES, 494, -624, 0, /* Coco in the cutscenes */
      {
        { 7, { 271, 272, 300, 302, 318, 325, 352 }, { 2.4f, -212.6f, 1.0f } },
        { 3, { 229, 289, 314 }, { 2.0f, -324.3f, -0.2f } },
        { 24, { 20, 41, 42, 43, 44, 45, 46, 68, 70, 71, 72, 73, 74, 82, 84, 86, 102, 104, 106, 108, 109, 110, 114, 168 }, { -0.9f, -451.9f, -78.7f } },
        { 4, { 308, 310, 312, 314 }, { -47.0f, -326.6f, -4.8f } },
        { 4, { 227, 228, 278, 289 }, { 42.2f, -328.2f, -3.9f } },
        { 3, { 368, 370, 372 }, { -81.8f, -267.7f, -2.5f } },
        { 4, { 225, 226, 280, 281 }, { 79.5f, -277.8f, 21.4f } },
        { 10, { 378, 379, 380, 381, 382, 383, 384, 385, 386, 395 }, { -77.4f, -180.5f, -15.1f } },
        { 13, { 210, 211, 212, 216, 218, 220, 221, 222, 223, 224, 242, 243, 245 }, { 41.2f, -236.3f, -4.6f } },
        { 6, { 453, 454, 455, 457, 463, 465 }, { -40.8f, -1.0f, -37.8f } },
        { 6, { 472, 473, 478, 480, 481, 491 }, { 40.5f, 0.0f, -37.5f } },
      } },
    { 3, REMASTER_CUTSCENES, 510, -527, 4, /* Cortex in the cutscenes */
      {
        { 20, { 13, 15, 29, 30, 86, 87, 88, 89, 90, 91, 93, 100, 125, 127, 129, 131, 133, 135, 136, 138 }, { 0.1f, -79.0f, 1.2f } },
        { 6, { 11, 16, 19, 31, 39, 64 }, { 1.4f, -186.3f, 12.7f } },
        { 24, { 250, 252, 254, 255, 256, 257, 258, 259, 260, 269, 280, 290, 332, 333, 335, 338, 339, 340, 341, 342, 343, 344, 348, 359 }, { 0.0f, -302.5f, -154.9f } },
        { 4, { 32, 52, 55, 57 }, { -49.0f, -204.9f, 16.4f } },
        { 4, { 12, 74, 77, 79 }, { 51.2f, -210.0f, 8.7f } },
        { 6, { 54, 56, 58, 59, 474, 476 }, { -101.6f, -176.4f, 20.1f } },
        { 5, { 76, 80, 81, 203, 205 }, { 101.7f, -176.1f, 11.1f } },
        { 12, { 454, 455, 456, 458, 459, 460, 462, 464, 466, 473, 491, 496 }, { -121.1f, -62.7f, 1.7f } },
        { 5, { 162, 164, 172, 173, 179 }, { 117.4f, -53.2f, -10.3f } },
        { 3, { 124, 145, 147 }, { -37.8f, -3.8f, -23.7f } },
        { 3, { 92, 106, 111 }, { 39.0f, -3.5f, -24.2f } },
      } },
    { 4, REMASTER_CUTSCENES, 510, -600, 1, /* Brio in the cutscenes */
      {
        { 5, { 443, 456, 459, 461, 489 }, { 16.2f, -64.0f, -1.6f } },
        { 12, { 0, 3, 4, 8, 9, 11, 22, 23, 34, 400, 403, 447 }, { 6.3f, -249.1f, 7.2f } },
        { 24, { 87, 89, 105, 106, 107, 139, 162, 163, 164, 165, 166, 167, 168, 170, 227, 229, 233, 234, 235, 258, 273, 274, 276, 284 }, { 0.0f, -405.9f, -112.0f } },
        { 3, { 22, 315, 318 }, { -41.9f, -264.2f, 8.0f } },
        { 3, { 4, 402, 403 }, { 42.2f, -261.1f, 10.2f } },
        { 4, { 317, 319, 321, 322 }, { -92.5f, -169.8f, 41.7f } },
        { 4, { 396, 397, 399, 401 }, { 83.7f, -164.0f, 51.5f } },
        { 12, { 323, 324, 326, 327, 328, 329, 330, 335, 344, 345, 347, 348 }, { -82.4f, -76.8f, 5.9f } },
        { 11, { 379, 380, 381, 385, 387, 389, 392, 394, 395, 410, 416 }, { 93.0f, -75.4f, -0.5f } },
        { 3, { 484, 493, 495 }, { -49.7f, -3.8f, -52.3f } },
        { 3, { 458, 466, 471 }, { 46.1f, -3.2f, -54.7f } },
      } },
    { 5, REMASTER_CUTSCENES, 498, -714, 0, /* Tiny in the cutscenes */
      {
        { 6, { 205, 207, 227, 228, 339, 357 }, { -0.5f, -200.2f, 3.1f } },
        { 21, { 25, 26, 27, 28, 29, 30, 37, 42, 126, 137, 146, 147, 148, 149, 150, 164, 171, 214, 215, 440, 465 }, { -0.1f, -458.4f, -116.5f } },
        { 17, { 0, 2, 28, 30, 37, 39, 43, 45, 51, 53, 126, 137, 149, 152, 153, 170, 172 }, { 0.3f, -556.1f, -185.8f } },
        { 3, { 262, 469, 470 }, { -197.3f, -572.0f, 25.5f } },
        { 3, { 21, 422, 451 }, { 197.3f, -572.1f, 25.2f } },
        { 2, { 261, 263 }, { -298.0f, -349.6f, 35.7f } },
        { 2, { 20, 22 }, { 300.3f, -353.8f, 40.5f } },
        { 6, { 245, 251, 253, 255, 271, 272 }, { -268.5f, -152.5f, -40.5f } },
        { 6, { 4, 10, 12, 14, 66, 68 }, { 274.7f, -154.5f, -30.0f } },
        { 2, { 405, 407 }, { -121.5f, 0.0f, -97.2f } },
        { 2, { 321, 326 }, { 122.5f, 0.0f, -97.2f } },
      } },
    { 6, REMASTER_CUTSCENES, 417, -772, 0, /* Kong in the cutscenes */
      {
        { 3, { 39, 241, 251 }, { 29.7f, -261.3f, 2.3f } },
        { 5, { 73, 83, 84, 85, 86 }, { 0.0f, -509.4f, -127.4f } },
        { 21, { 0, 1, 2, 3, 17, 18, 19, 20, 21, 22, 23, 24, 26, 27, 28, 119, 120, 138, 178, 180, 356 }, { 0.5f, -682.1f, -180.3f } },
        { 1, { 78 }, { -250.0f, -662.0f, -2.0f } },
        { 1, { 13 }, { 247.0f, -663.0f, -2.0f } },
        { 2, { 107, 109 }, { -319.5f, -463.5f, -54.5f } },
        { 2, { 5, 11 }, { 323.0f, -467.5f, -54.0f } },
        { 7, { 54, 55, 56, 57, 58, 319, 322 }, { -247.7f, -237.1f, -74.6f } },
        { 5, { 276, 277, 282, 284, 286 }, { 264.2f, -225.8f, -75.8f } },
        { 3, { 378, 380, 389 }, { -113.7f, 0.0f, -136.3f } },
        { 3, { 395, 403, 404 }, { 113.7f, 0.0f, -136.3f } },
      } },
    { 7, REMASTER_CUTSCENES, 374, -697, 0, /* Dingodile in the cutscenes */
      {
        { 4, { 6, 189, 190, 226 }, { 0.0f, -121.6f, -10.3f } },
        { 2, { 129, 272 }, { -0.5f, -437.5f, 0.0f } },
        { 15, { 43, 44, 45, 46, 47, 48, 49, 51, 79, 80, 167, 355, 357, 366, 367 }, { 0.1f, -620.7f, -135.4f } },
        { 2, { 55, 56 }, { -85.1f, -513.7f, 20.7f } },
        { 2, { 198, 200 }, { 83.8f, -513.2f, 22.0f } },
        { 3, { 57, 58, 134 }, { -162.3f, -376.1f, 23.5f } },
        { 3, { 266, 267, 271 }, { 157.1f, -376.1f, 16.4f } },
        { 4, { 66, 68, 70, 71 }, { -165.0f, -164.5f, -36.6f } },
        { 4, { 253, 254, 255, 256 }, { 159.5f, -155.1f, -30.7f } },
        { 3, { 229, 341, 343 }, { -133.7f, 0.0f, -79.0f } },
        { 3, { 206, 207, 208 }, { 133.3f, 0.0f, -79.0f } },
      } },
    { 8, REMASTER_CUTSCENES, 382, -679, 0, /* Rilla in the cutscenes */
      {
        { 4, { 192, 193, 292, 333 }, { -0.2f, -92.6f, -27.2f } },
        { 2, { 87, 149 }, { 0.0f, -436.8f, -98.8f } },
        { 11, { 2, 4, 5, 6, 7, 8, 12, 94, 175, 205, 207 }, { 0.0f, -561.5f, -166.1f } },
        { 2, { 19, 376 }, { -109.0f, -531.1f, 2.0f } },
        { 1, { 20 }, { 116.2f, -522.5f, 39.0f } },
        { 2, { 43, 44 }, { -231.6f, -389.4f, -8.5f } },
        { 2, { 78, 83 }, { 234.5f, -390.5f, -6.4f } },
        { 7, { 237, 238, 239, 245, 247, 250, 260 }, { -239.1f, -193.5f, -92.4f } },
        { 7, { 61, 62, 63, 69, 71, 74, 104 }, { 244.7f, -200.1f, -99.2f } },
        { 2, { 347, 348 }, { -180.0f, -0.9f, -167.9f } },
        { 3, { 296, 297, 298 }, { 140.0f, -0.2f, -152.0f } },
      } },
    { 1, REMASTER_CUTSCENES, 439, -450, 2, /* Crash asleep, by where they are on the title's standing */
      {
        { 3, { 138, 164, 432 }, { 0.0f, -155.0f, 9.0f } },
        { 2, { 202, 210 }, { 0.0f, -233.0f, 29.3f } },
        { 16, { 11, 21, 23, 37, 38, 39, 41, 43, 44, 45, 46, 59, 62, 119, 220, 222 }, { 7.2f, -358.2f, -68.8f } },
        { 2, { 234, 236 }, { -55.0f, -298.0f, -4.0f } },
        { 2, { 143, 172 }, { 55.5f, -298.5f, -4.5f } },
        { 4, { 260, 261, 305, 307 }, { -83.7f, -213.7f, 58.7f } },
        { 4, { 108, 110, 112, 114 }, { 82.7f, -209.3f, 48.3f } },
        { 7, { 246, 247, 248, 249, 250, 253, 293 }, { -80.2f, -144.5f, -9.5f } },
        { 5, { 331, 333, 335, 336, 337 }, { 86.9f, -135.9f, -15.6f } },
        { 8, { 402, 406, 407, 408, 410, 411, 412, 418 }, { -59.3f, -32.6f, -27.9f } },
        { 9, { 374, 375, 376, 377, 378, 380, 381, 382, 393 }, { 53.3f, -45.6f, -46.5f } },
      } },
    { 1, REMASTER_CUTSCENES, 305, -518, 2, /* Crash far off in them */
      {
        { 6, { 78, 79, 80, 81, 104, 105 }, { 0.0f, -170.3f, 4.2f } },
        { 2, { 102, 103 }, { 0.0f, -247.0f, -13.0f } },
        { 11, { 0, 1, 2, 88, 89, 91, 92, 94, 96, 98, 216 }, { 0.4f, -405.9f, -12.0f } },
        { 1, { 85 }, { -49.0f, -329.0f, 39.0f } },
        { 1, { 190 }, { 50.0f, -328.0f, 39.0f } },
        { 4, { 115, 125, 139, 141 }, { -107.2f, -247.5f, 26.5f } },
        { 4, { 178, 188, 207, 224 }, { 114.8f, -252.0f, 22.5f } },
        { 2, { 121, 123 }, { -105.0f, -159.5f, -27.0f } },
        { 3, { 181, 183, 184 }, { 95.3f, -142.0f, -31.3f } },
        { 4, { 53, 54, 55, 61 }, { -57.2f, 1.0f, -39.2f } },
        { 4, { 17, 18, 19, 20 }, { 50.0f, -1.2f, -37.2f } },
      } },
    { 2, REMASTER_CUTSCENES, 333, -614, 0, /* Coco far off in them */
      {
        { 10, { 39, 41, 43, 45, 66, 80, 94, 95, 96, 135 }, { 10.9f, -224.9f, -4.9f } },
        { 6, { 81, 84, 86, 87, 133, 183 }, { 4.5f, -325.5f, -0.3f } },
        { 5, { 190, 198, 200, 247, 255 }, { 14.4f, -452.8f, -79.0f } },
        { 3, { 88, 132, 163 }, { -48.3f, -322.4f, -3.7f } },
        { 4, { 81, 83, 85, 87 }, { 42.0f, -318.7f, -3.2f } },
        { 4, { 120, 130, 150, 161 }, { -84.8f, -259.8f, -1.0f } },
        { 4, { 100, 101, 103, 105 }, { 89.8f, -278.1f, 23.6f } },
        { 8, { 121, 122, 123, 124, 125, 126, 127, 128 }, { -83.1f, -189.4f, -5.8f } },
        { 8, { 45, 92, 93, 94, 95, 96, 98, 114 }, { 44.7f, -225.2f, 4.4f } },
        { 6, { 291, 292, 297, 298, 300, 309 }, { -40.8f, -1.0f, -37.8f } },
        { 6, { 313, 314, 318, 319, 320, 324 }, { 40.5f, 0.0f, -37.5f } },
      } },
    { REMASTER_ROO, DB_Roo, 359, -774, -6, /* Ripper Roo */
      {
        { 6, { 206, 216, 223, 254, 255, 257 }, { -9.7f, -234.2f, -25.7f } },
        { 9, { 2, 8, 11, 97, 98, 100, 106, 108, 166 }, { 3.6f, -435.4f, 2.7f } },
        { 18, { 22, 23, 24, 25, 27, 29, 31, 36, 52, 54, 73, 74, 80, 81, 83, 85, 109, 111 }, { 0.0f, -597.2f, -79.6f } },
        { 4, { 5, 8, 97, 106 }, { -27.5f, -430.5f, -3.8f } },
        { 7, { 1, 6, 7, 9, 98, 100, 166 }, { 44.6f, -425.6f, 14.7f } },
        { 1, { 105 }, { -112.0f, -279.0f, -20.0f } },
        { 1, { 282 }, { 112.0f, -279.0f, -20.0f } },
        { 1, { 102 }, { 68.0f, -342.0f, -43.0f } },
        { 2, { 103, 104 }, { 0.0f, -340.5f, -58.0f } },
        { 7, { 207, 208, 209, 210, 212, 213, 214 }, { -124.3f, -66.3f, -77.3f } },
        { 10, { 287, 288, 289, 290, 300, 302, 303, 305, 306, 307 }, { 143.5f, -70.8f, -120.1f } },
      } },
    { REMASTER_PAPU, DB_Papu, 428, -1254, 0, /* Papu */
      {
        { 15, { 0, 109, 110, 111, 112, 120, 122, 144, 148, 149, 162, 188, 314, 315, 330 }, { -44.9f, -396.3f, -8.7f } },
        { 4, { 197, 199, 201, 221 }, { -21.2f, -919.2f, -7.5f } },
        { 14, { 48, 50, 228, 47, 340, 49, 349, 234, 351, 242, 344, 239, 248, 54 }, { -31.7f, -1011.9f, -74.4f } },
        { 4, { 196, 194, 157, 155 }, { -191.0f, -821.0f, -1.2f } },
        { 5, { 221, 246, 275, 108, 274 }, { 140.2f, -851.8f, -26.8f } },
        { 3, { 154, 156, 153 }, { -276.3f, -620.0f, 105.0f } },
        { 4, { 130, 128, 270, 131 }, { 297.8f, -634.5f, 106.2f } },
        { 4, { 144, 149, 173, 151 }, { -258.2f, -431.2f, -15.5f } },
        { 8, { 8, 58, 9, 62, 13, 60, 136, 135 }, { 278.9f, -456.9f, -137.6f } },
        { 9, { 116, 376, 388, 386, 378, 389, 384, 377, 382 }, { -209.2f, -34.1f, -53.8f } },
        { 9, { 119, 403, 400, 402, 405, 399, 396, 401, 398 }, { 214.9f, -33.9f, -61.3f } },
      } },
    { REMASTER_OXIDE, DB_Oxide, 402, -626, -25, /* Oxide */
      {
        { 6, { 174, 176, 178, 179, 183, 184 }, { 0.0f, -68.0f, 220.7f } },
        { 12, { 20, 22, 24, 25, 70, 71, 82, 91, 162, 167, 169, 171 }, { -0.1f, -383.5f, 175.3f } },
        { 20, { 0, 1, 2, 3, 4, 5, 110, 121, 125, 126, 127, 128, 129, 139, 160, 205, 251, 252, 253, 261 }, { -0.1f, -518.8f, 117.4f } },
        { 2, { 82, 91 }, { -31.5f, -383.0f, 172.5f } },
        { 2, { 20, 25 }, { 31.0f, -383.0f, 172.0f } },
        { 2, { 66, 102 }, { -187.5f, -331.5f, 320.5f } },
        { 1, { 29 }, { 217.0f, -300.0f, 350.0f } },
        { 5, { 56, 58, 60, 61, 362 }, { -268.4f, -242.6f, 100.0f } },
        { 5, { 10, 11, 12, 13, 391 }, { 268.0f, -243.2f, 100.6f } },
        { 0, { 0 }, { 0.0f, 0.0f, 0.0f } },
        { 0, { 0 }, { 0.0f, 0.0f, 0.0f } },
      } },
    { REMASTER_JOE, DB_ArenaBossKomodoKomodotank, 210, -739, -300, /* Joe on his tank */
      {
        { 5, { 25, 26, 58, 96, 119 }, { 0.0f, -300.6f, 13.8f } },
        { 2, { 29, 53 }, { 0.0f, -536.0f, -59.5f } },
        { 24, { 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 16, 17, 31, 33, 39, 40, 41, 45, 47, 48, 49, 51 }, { -4.8f, -626.8f, -49.3f } },
        { 2, { 60, 74 }, { -77.5f, -484.5f, 20.0f } },
        { 2, { 78, 80 }, { 76.5f, -484.5f, 20.0f } },
        { 2, { 61, 64 }, { -162.5f, -380.5f, 7.5f } },
        { 3, { 82, 85, 92 }, { 173.3f, -385.0f, 18.0f } },
        { 9, { 65, 66, 164, 165, 166, 167, 168, 169, 170 }, { -136.4f, -367.7f, -145.0f } },
        { 7, { 84, 180, 181, 182, 184, 185, 191 }, { 139.3f, -358.4f, -140.1f } },
        { 0, { 0 }, { 0.0f, 0.0f, 0.0f } },
        { 0, { 0 }, { 0.0f, 0.0f, 0.0f } },
      } },
    { REMASTER_MOE, DB_ArenaBossKomodoKomodotank, 240, -805, -302, /* Moe on his tank */
      {
        { 6, { 85, 86, 95, 99, 100, 114 }, { 0.0f, -302.0f, 3.7f } },
        { 5, { 36, 37, 46, 47, 76 }, { 0.0f, -590.2f, 10.6f } },
        { 20, { 37, 38, 39, 40, 41, 42, 44, 46, 48, 50, 149, 151, 152, 154, 159, 160, 161, 162, 185, 227 }, { 0.0f, -699.3f, -5.8f } },
        { 1, { 35 }, { -106.0f, -608.0f, 26.0f } },
        { 1, { 45 }, { 106.0f, -608.0f, 26.0f } },
        { 1, { 23 }, { -272.0f, -411.0f, 98.0f } },
        { 1, { 72 }, { 273.0f, -461.0f, 11.0f } },
        { 7, { 26, 209, 210, 211, 214, 215, 216 }, { -230.9f, -409.3f, -140.7f } },
        { 3, { 192, 198, 203 }, { 231.7f, -357.3f, -198.7f } },
        { 0, { 0 }, { 0.0f, 0.0f, 0.0f } },
        { 0, { 0 }, { 0.0f, 0.0f, 0.0f } },
      } },
    { REMASTER_MOE, DB_ArenaBossKomodoKomodo, 352, -686, 0, /* Moe on foot */
      {
        { 13, { 47, 51, 67, 69, 74, 76, 77, 78, 169, 170, 172, 188, 204 }, { -0.5f, -120.5f, -65.3f } },
        { 7, { 117, 118, 119, 127, 128, 129, 158 }, { 1.1f, -470.6f, -28.4f } },
        { 20, { 119, 120, 121, 122, 123, 124, 126, 128, 130, 132, 227, 229, 230, 232, 237, 238, 239, 240, 297, 339 }, { 0.0f, -574.5f, -62.8f } },
        { 1, { 117 }, { -113.0f, -478.0f, -14.0f } },
        { 1, { 127 }, { 114.0f, -477.0f, -25.0f } },
        { 1, { 114 }, { -226.0f, -331.0f, -131.0f } },
        { 1, { 149 }, { 208.0f, -209.0f, -129.0f } },
        { 8, { 108, 321, 323, 328, 325, 327, 324, 326 }, { -35.8f, -301.4f, -197.6f } },
        { 9, { 305, 309, 307, 146, 144, 308, 310, 306, 304 }, { 16.3f, -322.2f, -222.2f } },
        { 6, { 75, 77, 86, 88, 89, 96 }, { -148.2f, -26.0f, -115.3f } },
        { 6, { 42, 43, 44, 45, 47, 48 }, { 171.0f, -25.8f, -111.0f } },
      } },
    { REMASTER_JOE, DB_ArenaBossKomodoKomodo, 358, -671, 0, /* Joe on foot */
      {
        { 3, { 73, 89, 253 }, { 0.0f, -217.3f, 18.7f } },
        { 6, { 52, 53, 126, 128, 129, 322 }, { 0.3f, -456.5f, -52.0f } },
        { 24, { 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 16, 17, 52, 53, 54, 56, 86, 97, 98, 99, 106, 107 }, { -2.0f, -545.1f, -61.9f } },
        { 1, { 126 }, { -80.0f, -429.0f, -38.0f } },
        { 1, { 322 }, { 82.0f, -429.0f, -34.0f } },
        { 4, { 60, 62, 63, 68 }, { -149.5f, -306.5f, -80.0f } },
        { 3, { 240, 243, 248 }, { 159.7f, -312.3f, -52.0f } },
        { 6, { 64, 65, 80, 304, 305, 310 }, { -74.2f, -231.2f, -146.7f } },
        { 5, { 246, 328, 330, 332, 339 }, { 80.8f, -238.4f, -168.8f } },
        { 6, { 141, 142, 143, 144, 146, 148 }, { -90.8f, -16.3f, -212.7f } },
        { 6, { 25, 26, 27, 28, 29, 31 }, { 90.8f, -25.0f, -234.0f } },
      } },
};

static const BossMap *boss_map(int hero, int bank, int n) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(Bosses); i++) {
        /* (the cutscenes' Crash is the title's) */
        const int same = Bosses[i].bank == bank || (remaster_cutscene(bank) && (Bosses[i].bank == REMASTER_CUTSCENES || Bosses[i].bank == DB_MainmenuModels));

        if (Bosses[i].figure == hero && same && Bosses[i].points == n) {
            return &Bosses[i];
        }
    }
    return NULL;
}

/* A marker's corners on the game's model as it first moves (side: 0 any, less its x below 0, more above), their middle to mid.
   0 if it has none */
static int marker_near(const V3 *at, int n, TmplPoint m, int near_, float r, int side, short **set, int *count, float mid[3]) {
    float best[NEAREST], reach;
    int k, i, nb = 0;

    for (k = 0; k < n; k++) {
        float dx = at[k].x - m.x, dy = at[k].y - m.y, dz = at[k].z - m.z, d = sqrtf(dx * dx + dy * dy + dz * dz);

        if ((side < 0 && at[k].x > 0) || (side > 0 && at[k].x <= 0)) {
            continue;
        }
        if (nb < near_) {
            i = nb++;
        } else if (d >= best[near_ - 1]) {
            continue;
        } else {
            i = near_ - 1;
        }
        for (; i > 0 && best[i - 1] > d; i--) {
            best[i] = best[i - 1];
        }
        best[i] = d;
    }
    if (nb == 0) {
        return 0;
    }
    reach = fminf(fmaxf(best[nb - 1] + 1, r), r * FARTHEST);
    *set = malloc(sizeof(short) * (size_t)n);
    if (*set == NULL) {
        return 0;
    }
    *count = 0;
    mid[0] = mid[1] = mid[2] = 0;
    for (k = 0; k < n; k++) {
        float dx = at[k].x - m.x, dy = at[k].y - m.y, dz = at[k].z - m.z;

        if ((side < 0 && at[k].x > 0) || (side > 0 && at[k].x <= 0) || dx * dx + dy * dy + dz * dz > reach * reach) {
            continue;
        }
        (*set)[(*count)++] = (short)k;
        mid[0] += at[k].x, mid[1] += at[k].y, mid[2] += at[k].z;
    }
    if (*count == 0) {
        return 0;
    }
    mid[0] /= (float)*count, mid[1] /= (float)*count, mid[2] /= (float)*count;
    return 1;
}

static int marker_set(const V3 *at, int n, TmplPoint m, float r, int side, short **set, int *count, float mid[3]) {
    return marker_near(at, n, m, NEAREST, r, side, set, count, mid);
}

static int bone_named(const RemasterMesh *m, const char *name) {
    int i;

    for (i = 0; i < m->nbones; i++) {
        if (SDL_strcasecmp(m->bone_name[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

/* A point of the game's model in the new model's axes, by the pose's fit */
static void to_new(const Pose *p, const float g[3], float out[3]) {
    out[0] = g[0] / p->k + p->mx;
    out[1] = (p->foot - g[1]) / p->k + p->my;
    out[2] = -g[2] / p->k + p->mz;
}

/* The hero's map read against its model in the archive and the skeleton's bones found: once for a slot's hero and model */
static void two_bone(const float root[3], float target[3], float l1, float l2, const float hint[3], float knee[3]);

/* A steering wheel's far side is raised by so much */
#define WHEEL_LIFT (60 * 3.14159265f / 180)
static float Steer[REMASTER_POSE_SLOTS];

void remaster_pose_steer(int slot, float turn) {
    if (slot >= 0 && slot < REMASTER_POSE_SLOTS) {
        Steer[slot] = turn;
    }
}

V3 remaster_steered(int slot, V3 p, int way) {
    const Pose *q = &Poses[slot];
    /* (its column, on from the driver and down: turned about that, it's to the right for them) */
    const float axis[3] = { 0, cosf(WHEEL_LIFT), -sinf(WHEEL_LIFT) }, c = cosf(Steer[slot]), sn = sinf(Steer[slot]);
    const float *mid = q->wheel;
    float a[3] = { p.x - (way ? 0 : mid[0]), p.y - (way ? 0 : mid[1]), p.z - (way ? 0 : mid[2]) }, x[3], d = vdot(a, axis);
    int k;

    if (!q->ok || q->ride == NULL || q->ride->kind != KIND_RACE || Steer[slot] == 0) {
        return p;
    }
    vcross(axis, a, x);
    for (k = 0; k < 3; k++) {
        a[k] = a[k] * c + x[k] * sn + axis[k] * d * (1 - c) + (way ? 0 : mid[k]);
    }
    p.x = a[0], p.y = a[1], p.z = a[2];
    return p;
}

/* How a hand holds a bar. Its fist is found from its own fingers, closed as curl_fingers closes them: the hollow in the middle of them is where the bar
   goes, along the line they close about. Then the wrist's put so that the hollow's on the bar, turned about the bar until the hand's in line with
   its forearm: nothing's bent but what the bar's own way asks for. */
static int fist(Pose *p, const RemasterMesh *m, int s) {
    const float *hand = &m->bone_at[p->bone[B_HAND + s] * 3];
    float in[3] = { 0, 0, 0 }, along[3] = { 0, 0, 0 }, out[3] = { 0, 0, 0 }, d;
    int a, j, k, num = 0;

    for (a = 0; a < m->nbones; a++) {
        int chain[2];
        float at[3], bone[3], turned[3], way[3], sum[3], angle = 0;

        if (m->bone_parent[a] != p->bone[B_HAND + s] || !finger(m, a) || finger(m, a) == 5 || p->curl[a][3] == 0) {
            continue;
        }
        chain[0] = finger_next(m, a);
        chain[1] = finger_next(m, chain[0]);
        memcpy(way, p->curl[a], sizeof(way));
        memcpy(at, &m->bone_at[a * 3], sizeof(at));
        memcpy(sum, at, sizeof(sum));
        for (j = 0; j < 3; j++) {
            float c, sn, along_, x[3];

            /* (its last joint's as long as the one before) */
            vsub(&m->bone_at[chain[j < 2 ? j : 1] * 3], j == 0 ? &m->bone_at[a * 3] : &m->bone_at[chain[0] * 3], bone);
            angle += p->curl[j == 0 ? a : chain[j - 1]][3];
            c = cosf(angle), sn = sinf(angle);
            along_ = vdot(way, bone);
            vcross(way, bone, x);
            for (k = 0; k < 3; k++) {
                turned[k] = bone[k] * c + x[k] * sn + way[k] * along_ * (1 - c);
                at[k] += turned[k];
                sum[k] += at[k];
            }
        }
        for (k = 0; k < 3; k++) {
            in[k] += sum[k] / 4;
            along[k] += way[k];
            out[k] += m->bone_at[a * 3 + k] - hand[k];
        }
        num++;
    }
    if (num == 0 || !vunit(along)) {
        return 0;
    }
    d = vdot(out, along);
    for (k = 0; k < 3; k++) {
        p->hold[s].in[k] = in[k] / (float)num;
        out[k] -= along[k] * d;
    }
    memcpy(p->hold[s].along, along, sizeof(along));
    memcpy(p->hold[s].out, out, sizeof(out));
    return vunit(p->hold[s].out);
}

/* Its thumb closed the other way, under the bar to its fingers' ends: each joint turned to a place round the hollow */
static void thumb(Pose *p, const RemasterMesh *m, int s) {
    const float *in = p->hold[s].in, *out = p->hold[s].out, *along = p->hold[s].along;
    /* (back from the hollow and down from it, by the hollow's size) */
    static const float Round[3][2] = { { -1.15f, 0.25f }, { -0.55f, 1.15f }, { 0.55f, 1.35f } };
    float palm[3], size = 0, all[3][3], at[3], a[3], side;
    int b, i, j, k, chain[3] = { -1, -1, -1 };

    vcross(along, out, palm);
    for (b = 0; b < m->nbones; b++) {
        if (m->bone_parent[b] == p->bone[B_HAND + s] && finger(m, b) == 5) {
            chain[0] = b;
        } else if (m->bone_parent[b] == p->bone[B_HAND + s] && finger(m, b) == 2) {
            vsub(&m->bone_at[b * 3], in, a);
            size = sqrtf(vdot(a, a));
        }
    }
    chain[1] = finger_next(m, chain[0]);
    chain[2] = finger_next(m, chain[1]);
    if (chain[2] < 0 || size <= 0) {
        return;
    }
    vsub(&m->bone_at[chain[0] * 3], in, a);
    side = vdot(a, along) * 0.6f;
    midentity(all);
    memcpy(at, &m->bone_at[chain[0] * 3], sizeof(at));
    for (j = 0; j < 3; j++) {
        /* (its last joint's as long as the one before) */
        const float *from = &m->bone_at[chain[j < 2 ? j : 1] * 3], *next = &m->bone_at[chain[j < 2 ? j + 1 : 2] * 3];
        float u[3], way[3], back[3], x[3], l, turn[3][3], was[3][3];

        vsub(next, from, u);
        l = sqrtf(vdot(u, u));
        for (k = 0; k < 3; k++) {
            way[k] = in[k] + out[k] * Round[j][0] * size + palm[k] * Round[j][1] * size + along[k] * side - at[k];
        }
        if (!vunit(u) || !vunit(way)) {
            return;
        }
        for (k = 0; k < 3; k++) {
            back[k] = all[0][k] * way[0] + all[1][k] * way[1] + all[2][k] * way[2];
        }
        vcross(u, back, x);
        if (vunit(x)) {
            float c = vdot(u, back);

            memcpy(p->curl[chain[j]], x, sizeof(x));
            p->curl[chain[j]][3] = acosf(c > 1 ? 1 : c < -1 ? -1 : c);
        } else {
            p->curl[chain[j]][3] = 0;
        }
        swing(u, back, turn);
        memcpy(was, all, sizeof(was));
        mmul(was, turn, all);
        for (i = 0; i < 3; i++) {
            at[i] += way[i] * l;
        }
    }
}

/* An arm from the shoulder at root to the bar at that place, going that way (or, free, whichever way suits the hand, which is told): the hand's turn, its
   wrist's place and its elbow's */
static void hold_solve(const Pose *p, const RemasterMesh *m, int s, const float root[3], const float bar[3], float way[3], int free_way, const float hint[3],
                       float held[3][3], float wrist[3], float elbow[3]) {
    const float *hand = &m->bone_at[p->bone[B_HAND + s] * 3], *el = &m->bone_at[p->bone[B_FORE + s] * 3], *sh = &m->bone_at[p->bone[B_UPPER + s] * 3];
    float dir[3], la, lb, a[3], down[3] = { 0, -1, 0 }, palm0[3], palm1[3], f[3], d;
    int turn, i, k;

    vsub(el, sh, a);
    la = sqrtf(vdot(a, a));
    vsub(hand, el, a);
    lb = sqrtf(vdot(a, a));
    vsub(bar, root, dir);
    vcross(p->hold[s].along, p->hold[s].out, palm0);
    for (turn = 0; turn < 8; turn++) {
        if (free_way) {
            f[0] = dir[0], f[1] = 0, f[2] = dir[2];
            if (vunit(f)) {
                vcross(f, down, way);
                vunit(way);
            }
        }
        d = vdot(dir, way);
        for (k = 0; k < 3; k++) {
            f[k] = dir[k] - way[k] * d;
        }
        if (!vunit(f)) {
            break;
        }
        vcross(way, f, palm1);
        for (i = 0; i < 3; i++) {
            for (k = 0; k < 3; k++) {
                held[i][k] = f[i] * p->hold[s].out[k] + palm1[i] * palm0[k] + way[i] * p->hold[s].along[k];
            }
        }
        vsub(p->hold[s].in, hand, a);
        mapply(held, a, a);
        vsub(bar, a, wrist);
        two_bone(root, wrist, la, lb, hint, elbow);
        vsub(wrist, elbow, dir);
    }
}

/* Where a rider's elbow goes: out, and a little down and back */
static void hold_hint(int s, float hint[3]) {
    hint[0] = s == 0 ? -1 : 1, hint[1] = -0.75f, hint[2] = -0.35f;
}

/* 0 up to one end, 1 past the other, and smooth between */
static float eased(float x, float from, float to) {
    x = (x - from) / (to - from);
    x = x < 0 ? 0 : x > 1 ? 1 : x;
    return x * x * (3 - 2 * x);
}

/* How far a hand that holds something has let go of it, 0 to 1: by how far the game's is from where it would be if it still held on */
static float let_go(const Pose *p, int s, const Moved *mv, const float now[JOINTS][3]) {
    V3 mid = { 0, 0, 0 };
    float g[3], at[3], arm[3], fore[3];
    int k;

    if (p->rest == NULL || p->nset[J_HAND + s] == 0) {
        return 0;
    }
    for (k = 0; k < p->nset[J_HAND + s]; k++) {
        mid.x += p->rest[p->set[J_HAND + s][k]].x, mid.y += p->rest[p->set[J_HAND + s][k]].y, mid.z += p->rest[p->set[J_HAND + s][k]].z;
    }
    mid.x /= (float)k, mid.y /= (float)k, mid.z /= (float)k;
    mid = hm_moved(mv, mid);
    g[0] = mid.x, g[1] = mid.y, g[2] = mid.z;
    to_new(p, g, at);
    vsub(now[J_HAND + s], at, at);
    vsub(p->ref[J_ELBOW + s], p->ref[J_SHOULDER + s], arm);
    vsub(p->ref[J_HAND + s], p->ref[J_ELBOW + s], fore);
    return eased(sqrtf(vdot(at, at)) / (sqrtf(vdot(arm, arm)) + sqrtf(vdot(fore, fore))), 0.25f, 0.6f);
}

/* How far the hollow of its fist is from the fingers' roots */
static float fist_size(const Pose *p, const RemasterMesh *m, int s) {
    float a[3];
    int i;

    for (i = 0; i < m->nbones; i++) {
        if (m->bone_parent[i] == p->bone[B_HAND + s] && finger(m, i) == 2) {
            vsub(&m->bone_at[i * 3], p->hold[s].in, a);
            return sqrtf(vdot(a, a));
        }
    }
    return 0;
}

/* The bar a hand holds, as its model first moves: across from its shoulder and out as far as is easy for that arm, at the height the game's is. The bars
   themselves are props lines, made to go where this says (CRASHBASH_REMASTER_RIDES prints it) */
static void hold_setup(Pose *p, const RemasterMesh *m, int s, const float *game) {
    const float *root = &m->bone_at[p->bone[B_UPPER + s] * 3], *el = &m->bone_at[p->bone[B_FORE + s] * 3], *hand = &m->bone_at[p->bone[B_HAND + s] * 3];
    const int cart = p->ride->kind == KIND_BALL;
    float a[3], b[3], reach, bar[3], way[3] = { 0, 0, 0 }, hint[3], held[3][3], wrist[3], elbow[3], high, side = s == 0 ? -1.0f : 1.0f, ahead;

    if (!fist(p, m, s)) {
        return;
    }
    thumb(p, m, s);
    vsub(el, root, a);
    vsub(hand, el, b);
    reach = sqrtf(vdot(a, a)) + sqrtf(vdot(b, b));
    high = cart ? -208.0f : game[1];
    if (cart) {
        /* (lower for one whose shoulders are low, as far as its cart's rim allows: not across its mouth) */
        float at = p->foot - (root[1] - p->my) * p->k + 0.12f * reach * p->k;

        high = at > high ? fminf(at, -165) : high;
    }
    bar[0] = root[0] + side * reach * (cart ? 0.3f : 0.12f);
    bar[1] = (p->foot - high) / p->k + p->my;
    ahead = 0.6f * reach;
    {
        float x = bar[0] - root[0], y = bar[1] - root[1], most = 0.74f * reach * 0.74f * reach - x * x - y * y;

        ahead = most < 0.09f * reach * reach ? 0.3f * reach : fminf(ahead, sqrtf(most));
    }
    bar[2] = cart ? root[2] + ahead : -game[2] / p->k + p->mz;
    hold_hint(s, hint);
    if (p->ride->kind == KIND_RACE) {
        /* a steering wheel instead, as big as its fists ask, where both arms are easy, its far side raised: a hand each side of its top, or for big fists, of its
           middle (Kong's cuffs are far wider than what he grips with, and would hide it) */
        const float *other = &m->bone_at[p->bone[B_UPPER + 1 - s] * 3];
        const float lift = WHEEL_LIFT, size = fist_size(p, m, s) * p->k;
        const float wide = p->hero == 6 ? 74 : fminf(fmaxf(size * 1.75f + 14, 42), 84), round = size > 24 ? 0.12f : 0.6f;
        float mid[3], up;

        mid[0] = p->mx;
        up = p->foot - (root[1] - p->my) * p->k + 0.45f * reach * p->k; /* (down, as the game has it) */
        up = up > -100 ? -100 : up < -148 ? -148 : up;
        mid[1] = (p->foot - up) / p->k + p->my;
        mid[2] = (root[2] + other[2]) / 2 + (p->hero == 8 ? 0.95f : 0.58f) * reach; /* (Rilla Roo's clear of his belly) */
        mid[2] = fminf(mid[2], (p->hero == 8 ? 54 : 30) / p->k + p->mz); /* (no further on than the dashboard) */
        p->wheel[0] = 0, p->wheel[1] = up, p->wheel[2] = -(mid[2] - p->mz) * p->k;
        bar[0] = mid[0] + side * wide / p->k * cosf(round);
        bar[1] = mid[1] + wide / p->k * sinf(round) * sinf(lift);
        bar[2] = mid[2] + wide / p->k * sinf(round) * cosf(lift);
        way[0] = sinf(round), way[1] = -side * cosf(round) * sinf(lift), way[2] = -side * cosf(round) * cosf(lift);
        if (s == 0 && getenv("CRASHBASH_REMASTER_RIDES") != NULL) {
            printf("WHEEL %d %.1f %.1f %.1f %.1f %.1f\n", p->hero, 0.0, (double)-up, (double)(-(mid[2] - p->mz) * p->k), (double)wide, (double)size);
        }
    }
    hold_solve(p, m, s, root, bar, way, p->ride->kind != KIND_RACE, hint, held, wrist, elbow);
    p->hold[s].at[0] = (bar[0] - p->mx) * p->k;
    p->hold[s].at[1] = p->foot - (bar[1] - p->my) * p->k;
    p->hold[s].at[2] = -(bar[2] - p->mz) * p->k;
    p->hold[s].way[0] = way[0], p->hold[s].way[1] = -way[1], p->hold[s].way[2] = -way[2];
    p->hold[s].on = 1;
    if (getenv("CRASHBASH_REMASTER_RIDES") != NULL) {
        float thick = fist_size(p, m, s) * p->k;

        printf("GRIP %d %d %d %.1f %.1f %.1f %.3f %.3f %.3f %.1f reach %.0f\n", (int)p->ride->kind, p->hero, s, (double)p->hold[s].at[0], (double)-p->hold[s].at[1],
               (double)p->hold[s].at[2], (double)p->hold[s].way[0], (double)-p->hold[s].way[1], (double)p->hold[s].way[2], (double)thick, (double)(reach * p->k));
        fflush(stdout);
    }
}

/* What each carries, in its bank's own model (y up): a mallet's handle where hands may go on it, and a keg's axis with how thick it is. As props lines draw them */
static void carry_setup(Pose *p, const RemasterMesh *m) {
    static const struct {
        int bank;
        float a[3], b[3], r;
    } Carried[] = {
        { 84, { -160, 172, -133 }, { -90, 400, -39 }, 0 },
        { 85, { -69.6, 231.3, -133.3 }, { -150, 392, 68 }, 0 },
        { 86, { 120, 95, -165 }, { -60, 130, -165 }, 0 },
        { 87, { 94, 185, 167 }, { 94, 130, 155 }, 0 },
        { 90, { -340, 365, -298 }, { -275, 727, -115 }, 0 },
        { 91, { -236.9, 492.6, -377.8 }, { -186, 690, -40 }, 0 },
        { 88, { -291.4, 379.1, -114.7 }, { -24, 686, 8 }, 0 },
        { 89, { -309.8, 323.9, -200.7 }, { -93, 660, -57 }, 0 },
        { 98, { -127, 147.8, -69.3 }, { -128.1, 208.6, 162.2 }, 116 },
        { 99, { -95.1, 397.3, -173.9 }, { -82.9, 173.9, -89.8 }, 116 },
        { 100, { 188.1, 288.3, -62.1 }, { 127.4, 58.7, -30.8 }, 116 },
        { 102, { 134.6, 333.7, -85.8 }, { 57.8, 104.3, -101.2 }, 116 },
        { 101, { -230.9, 320.5, -104.7 }, { -229.7, 322, 134.7 }, 116 },
        { 104, { -280.1, 362.7, -151.2 }, { -278.7, 334.5, 79.1 }, 116 },
        { 103, { -183.7, 376.9, -136.3 }, { -176, 359.2, 100.4 }, 116 },
        { 105, { -240.2, 325.6, -129.7 }, { -269.5, 433.7, 85.7 }, 116 },
    };
    int i, k;

    for (i = 0; i < (int)SDL_arraysize(Carried); i++) {
        if (Carried[i].bank == p->bank && fist(p, m, 0) && fist(p, m, 1)) {
            for (k = 0; k < 3; k++) {
                p->carry.a[k] = k == 1 ? -Carried[i].a[k] : Carried[i].a[k];
                p->carry.b[k] = k == 1 ? -Carried[i].b[k] : Carried[i].b[k];
            }
            p->carry.r = Carried[i].r;
            p->carries = 1;
            if (p->carry.r == 0) {
                thumb(p, m, 0);
                thumb(p, m, 1);
            }
        }
    }
}

/* A hand of its on what it carries, from the shoulder at root: how much it's held (0 to 1), by how near the game's hand is to it, and where the hand goes for that.
   On a handle its fist is round it, where the game's hand is along it; on a keg its palm's flat on the staves on the side the game's hand is, its fingers the way
   its forearm comes */
static float carry_solve(const Pose *p, const RemasterMesh *m, int s, const Moved *mv, const float now[JOINTS][3], const float root[3], const float hint[3],
                         float held[3][3], float wrist[3], float elbow[3]) {
    const float *hand = &m->bone_at[p->bone[B_HAND + s] * 3], *el = &m->bone_at[p->bone[B_FORE + s] * 3], *sh = &m->bone_at[p->bone[B_UPPER + s] * 3];
    const float *seen = now[J_HAND + s];
    V3 q = { p->carry.a[0], p->carry.a[1], p->carry.a[2] }, w = { p->carry.b[0], p->carry.b[1], p->carry.b[2] };
    float g[3], a[3], b[3], at[3], way[3], off[3], la, lb, t, far, much, l, r = p->carry.r / p->k;
    int i, k, turn;

    q = hm_moved(mv, q);
    w = hm_moved(mv, w);
    g[0] = q.x, g[1] = q.y, g[2] = q.z;
    to_new(p, g, a);
    g[0] = w.x, g[1] = w.y, g[2] = w.z;
    to_new(p, g, b);
    vsub(b, a, way);
    l = sqrtf(vdot(way, way));
    if (!vunit(way)) {
        return 0;
    }
    vsub(seen, a, off);
    t = vdot(off, way);
    t = t < 0.1f * l ? 0.1f * l : t > 0.9f * l ? 0.9f * l : t;
    for (k = 0; k < 3; k++) {
        at[k] = a[k] + way[k] * t;
    }
    vsub(seen, at, off);
    far = fabsf(sqrtf(vdot(off, off)) - r);
    vsub(el, sh, g);
    la = sqrtf(vdot(g, g));
    vsub(hand, el, g);
    lb = sqrtf(vdot(g, g));
    much = 1 - eased(far / (la + lb), 0.35f, 0.6f);
    if (much <= 0) {
        return 0;
    }
    if (p->carry.r == 0) {
        /* (its fist the way up that turns its hand least from its forearm's own) */
        vsub(at, root, g);
        hold_solve(p, m, s, root, at, way, 0, hint, held, wrist, elbow);
        return much;
    }
    {
        float in[3], palm0[3], dir[3], f[3], x[3], thick = 0.3f * fist_size(p, m, s);

        t = vdot(off, way);
        for (k = 0; k < 3; k++) {
            off[k] -= way[k] * t;
        }
        if (!vunit(off)) {
            return 0;
        }
        for (k = 0; k < 3; k++) {
            in[k] = -off[k];
            at[k] += off[k] * (r + thick);
        }
        vcross(p->hold[s].along, p->hold[s].out, palm0);
        vsub(at, root, dir);
        for (turn = 0; turn < 8; turn++) {
            t = vdot(dir, in);
            for (k = 0; k < 3; k++) {
                f[k] = dir[k] - in[k] * t;
            }
            if (!vunit(f)) {
                break;
            }
            vcross(f, in, x);
            for (i = 0; i < 3; i++) {
                for (k = 0; k < 3; k++) {
                    held[i][k] = f[i] * p->hold[s].out[k] + in[i] * palm0[k] + x[i] * p->hold[s].along[k];
                }
            }
            /* (the middle of its palm's there: under the roots of its fingers) */
            vsub(p->hold[s].in, hand, g);
            t = vdot(g, palm0);
            for (k = 0; k < 3; k++) {
                g[k] = (g[k] - palm0[k] * t) * 0.7f;
            }
            mapply(held, g, g);
            vsub(at, g, wrist);
            two_bone(root, wrist, la, lb, hint, elbow);
            vsub(wrist, elbow, dir);
        }
    }
    return much;
}

/* Ripper Roo's hat and his bow tie, each by corners of the game's own and where they are in its frame 16512, which his lines are for; and his pogo
   stick's two ends, which is as long as his bounce makes it */
static const struct {
    int n;
    s16 id[11];
    s16 at[11][3];
} Worn[2] = {
    { 11, { 15, 19, 20, 21, 33, 37, 42, 44, 45, 50, 131 },
      { { 91, -644, -106 }, { 79, -751, -49 }, { -42, -731, 22 }, { -82, -751, -49 }, { 42, -731, 22 }, { 90, -662, -40 }, { 44, -670, 11 }, { -90, -662, -40 },
        { -45, -669, 10 }, { -48, -774, -123 }, { 48, -774, -123 } } },
    { 8, { 0, 1, 2, 3, 5, 106, 108, 166 },
      { { 71, -495, -47 }, { 71, -408, -37 }, { 0, -457, -11 }, { -71, -495, -47 }, { -71, -408, -37 }, { -26, -418, -8 }, { 0, -461, -11 }, { 32, -414, -34 } } },
};

int remaster_worn(int part, const SVECTOR *v, int n, RemasterWorn *out) {
    static V3 from[359], to[359];
    int i, k = part - 2;

    memset(out, 0, sizeof(*out));
    if (n != 359) {
        return 0;
    }
    if (part == 1) {
        out->pole = 1;
        for (i = 0; i < 3; i++) {
            const s16 *foot[2] = { &v[322].vx, &v[325].vx }, *top[2] = { &v[321].vx, &v[327].vx };

            out->ends[0][i] = (float)(foot[0][i] + foot[1][i]) / 2;
            out->ends[1][i] = (float)(top[0][i] + top[1][i]) / 2;
        }
        return 1;
    }
    if (k < 0 || k > 1) {
        return 0;
    }
    for (i = 0; i < Worn[k].n; i++) {
        int q = Worn[k].id[i];

        from[q].x = Worn[k].at[i][0], from[q].y = Worn[k].at[i][1], from[q].z = Worn[k].at[i][2];
        to[q].x = v[q].vx, to[q].y = v[q].vy, to[q].z = v[q].vz;
    }
    hm_fit(from, to, Worn[k].id, Worn[k].n, &out->move);
    return 1;
}

/* A pogo stick's spring or a drill's point (1), or each of two boots' springs (2): the corners of its foot, and of its top (a boot's; a stick's top is all the rest
   of it, which is stiff: these are what's no part of that), by how many corners the model has */
static const struct {
    s16 kind, corners, nlow, ntop, low[2][13], top[2][7];
    float high; /* how high its top is over its foot as the model first moves */
} Springs[] = {
    { 1, 379, 4, 0, { { 15, 16, 18, 22 } }, { { 0 } }, 67 },
    { 1, 393, 4, 5, { { 70, 71, 73, 77 } }, { { 144, 145, 146, 147, 149 } }, 72 },
    { 1, 432, 1, 0, { { 306 } }, { { 0 } }, 100 },
    { 1, 444, 1, 0, { { 26 } }, { { 0 } }, 100 },
    { 2, 464, 6, 6, { { 372, 374, 376, 378, 380, 382 }, { 415, 417, 419, 421, 423, 425 } }, { { 345, 347, 349, 351, 353, 355 }, { 386, 388, 390, 392, 394, 396 } }, 19 },
    { 2, 417, 6, 1, { { 317, 319, 321, 323, 325, 327 }, { 360, 362, 364, 366, 368, 370 } }, { { 294 }, { 335 } }, 19 },
};

static int springs_of(const RideParts *r) {
    int i;

    for (i = 0; r->kind == KIND_POGO && i < (int)SDL_arraysize(Springs); i++) {
        if (Springs[i].corners == r->corners) {
            return i;
        }
    }
    return -1;
}

static int spring_foot(int which, int corner) {
    int i;

    for (i = 0; which >= 0 && Springs[which].kind == 1 && i < Springs[which].nlow; i++) {
        if (Springs[which].low[0][i] == corner) {
            return 1;
        }
    }
    for (i = 0; which >= 0 && Springs[which].kind == 1 && i < Springs[which].ntop; i++) {
        if (Springs[which].top[0][i] == corner) {
            return 1;
        }
    }
    return 0;
}

void remaster_ride_springs(const RideParts *r, const SVECTOR *v, const Moved *mv, RemasterSprings *out) {
    const int which = springs_of(r);
    int s, i;

    memset(out, 0, sizeof(*out));
    if (which < 0) {
        return;
    }
    out->kind = Springs[which].kind;
    out->high = Springs[which].high;
    for (s = 0; s < out->kind; s++) {
        const float share = 1.0f / (float)Springs[which].nlow;
        V3 aside = { 0, 0, 0 };

        for (i = 0; i < Springs[which].nlow; i++) {
            const int k = Springs[which].low[s][i];

            out->was[s].x += r->ref[k][0] * share, out->was[s].y += r->ref[k][1] * share, out->was[s].z += r->ref[k][2] * share;
            out->foot[s].x += (float)v[k].vx * share, out->foot[s].y += (float)v[k].vy * share, out->foot[s].z += (float)v[k].vz * share;
        }
        for (i = 0; out->kind == 2 && i < Springs[which].ntop; i++) {
            const int k = Springs[which].top[s][i];

            out->top[s].x += (float)v[k].vx / (float)Springs[which].ntop, out->top[s].y += (float)v[k].vy / (float)Springs[which].ntop;
            out->top[s].z += (float)v[k].vz / (float)Springs[which].ntop;
            aside.x += (r->ref[k][0] - out->was[s].x) / (float)Springs[which].ntop, aside.y += (r->ref[k][1] - out->was[s].y + out->high) / (float)Springs[which].ntop;
            aside.z += (r->ref[k][2] - out->was[s].z) / (float)Springs[which].ntop;
        }
        /* (over the middle of its foot, though its corners are to one side) */
        aside = hm_turned(mv, aside);
        out->top[s].x -= aside.x, out->top[s].y -= aside.y, out->top[s].z -= aside.z;
    }
}

V3 remaster_sprung(const RemasterSprings *sp, const Moved *mv, V3 p) {
    const int s = sp->kind == 2 && p.x > 0;
    const float over = sp->was[s].y - p.y; /* how high it is over its foot */
    V3 from = { p.x - sp->was[s].x, p.y - sp->was[s].y, p.z - sp->was[s].z }, to;
    float t;

    if (sp->kind == 0 || (sp->kind == 1 && over >= sp->high)) {
        return hm_moved(mv, p);
    }
    if (sp->kind == 1) {
        /* the stick's own by its top, and with its foot by its foot */
        const V3 stiff = hm_moved(mv, p);

        t = over < 0 ? 0 : over / sp->high;
        to = hm_turned(mv, from);
        to.x += sp->foot[s].x, to.y += sp->foot[s].y, to.z += sp->foot[s].z;
        to.x += (stiff.x - to.x) * t, to.y += (stiff.y - to.y) * t, to.z += (stiff.z - to.z) * t;
        return to;
    }
    /* a boot's: as long as it's stretched between its two plates, which aren't */
    t = over < 0 ? 0 : over > sp->high ? 1 : over / sp->high;
    from.y = -(over - t * sp->high);
    to = hm_turned(mv, from);
    to.x += sp->foot[s].x + (sp->top[s].x - sp->foot[s].x) * t;
    to.y += sp->foot[s].y + (sp->top[s].y - sp->foot[s].y) * t;
    to.z += sp->foot[s].z + (sp->top[s].z - sp->foot[s].z) * t;
    return to;
}

void remaster_ride_moved(const RideParts *r, const SVECTOR *v, Moved *mv) {
    const int which = springs_of(r);
    enum { FITTED = 160, MOST = 2048 };
    static V3 from[MOST], to[MOST];
    static s16 ids[FITTED];
    int i, n = 0, step = r->nprop * 3 / FITTED + 1;

    for (i = 0; i < r->nprop * 3 && n < FITTED; i += step) {
        int q = r->prop[i / 3][i % 3];

        if (q < MOST && !spring_foot(which, q)) {
            from[q].x = r->ref[q][0], from[q].y = r->ref[q][1], from[q].z = r->ref[q][2];
            to[q].x = v[q].vx, to[q].y = v[q].vy, to[q].z = v[q].vz;
            ids[n++] = (s16)q;
        }
    }
    hm_fit(from, to, ids, n, mv);
}

static int ride_prop_has(const RideParts *r, int corner) {
    int i;

    for (i = 0; i < r->nprop; i++) {
        if (r->prop[i][0] == corner || r->prop[i][1] == corner || r->prop[i][2] == corner) {
            return 1;
        }
    }
    return 0;
}

/* How part of the game's hero has turned since it first moved, by the turn that best takes these of its corners to where they are, but those
   that go another way (a shin's, by a foot): how sure of it, 0 (they've moved about too much for it to be one, or are too few) to 1. whole: most of
   them have to go that way, not only those kept (a part of its trunk, which is no surer than a few corners at one end of it are) */
static float part_fit(const Pose *p, const short *ids, int count, const SVECTOR *v, float out[3][3], Moved *fit, int whole) {
    enum { MOST = 1024, SET = 256 };
    static V3 to[MOST];
    short kept[SET];
    float far[SET], off, size, most = 1;
    Moved mv;
    int k, j, n = 0, go, all;

    if (p->rest == NULL || count < 4) {
        return 0;
    }
    for (k = 0; k < count && n < SET; k++) {
        if (ids[k] < MOST) {
            to[ids[k]].x = v[ids[k]].vx, to[ids[k]].y = v[ids[k]].vy, to[ids[k]].z = v[ids[k]].vz;
            kept[n++] = ids[k];
        }
    }
    all = n;
    for (go = 0;; go++) {
        off = size = 0;
        hm_fit(p->rest, to, kept, n, &mv);
        for (k = 0; k < n; k++) {
            V3 q = hm_moved(&mv, p->rest[kept[k]]), a = p->rest[kept[k]], b = to[kept[k]];

            far[k] = (q.x - b.x) * (q.x - b.x) + (q.y - b.y) * (q.y - b.y) + (q.z - b.z) * (q.z - b.z);
            off += far[k];
            size += (a.x - mv.from.x) * (a.x - mv.from.x) + (a.y - mv.from.y) * (a.y - mv.from.y) + (a.z - mv.from.z) * (a.z - mv.from.z);
        }
        if (size <= 0) {
            return 0;
        }
        if (go == 3 || off < size * 0.02f || n * 3 / 4 < 4) {
            break;
        }
        /* the quarter furthest off left out */
        for (j = n - n * 3 / 4; j > 0; j--) {
            int worst = 0;

            for (k = 1; k < n; k++) {
                worst = far[k] > far[worst] ? k : worst;
            }
            n--;
            kept[worst] = kept[n];
            far[worst] = far[n];
        }
    }
    /* (its y down and its z the other way, as to_new has them) */
    for (k = 0; k < 3; k++) {
        for (j = 0; j < 3; j++) {
            out[k][j] = mv.m[k][j] * ((k == 0) == (j == 0) ? 1.0f : -1.0f);
        }
    }
    if (fit != NULL) {
        *fit = mv;
    }
    if (whole && all > n) {
        /* (how many of them all are where that turn has them, to a third of the part's size) */
        const float near_ = 0.11f * size / (float)n;
        int with = 0;

        for (k = 0, j = 0; k < count && j < all; k++) {
            if (ids[k] < MOST) {
                V3 q = hm_moved(&mv, p->rest[ids[k]]), b = to[ids[k]];

                with += (q.x - b.x) * (q.x - b.x) + (q.y - b.y) * (q.y - b.y) + (q.z - b.z) * (q.z - b.z) < near_;
                j++;
            }
        }
        most = eased((float)with / (float)all, 0.45f, 0.75f);
    }
    return most * (1 - eased(sqrtf(off / size), 0.25f, 0.5f));
}
static float part_turn(const Pose *p, const short *ids, int count, const SVECTOR *v, float out[3][3]) {
    return part_fit(p, ids, count, v, out, NULL, 0);
}

/* Between two turns, w of the way to b */
static void turn_between(const float a[3][3], const float b[3][3], float w, float out[3][3]) {
    float d[3][3], axis[3], angle, c, sn, r[3][3];
    int i, k;

    /* b from a, as an axis and an angle */
    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            d[i][k] = b[i][0] * a[k][0] + b[i][1] * a[k][1] + b[i][2] * a[k][2];
        }
    }
    axis[0] = d[2][1] - d[1][2], axis[1] = d[0][2] - d[2][0], axis[2] = d[1][0] - d[0][1];
    angle = atan2f(sqrtf(vdot(axis, axis)), d[0][0] + d[1][1] + d[2][2] - 1);
    if (!vunit(axis)) {
        memcpy(out, w < 0.5f ? a : b, sizeof(r));
        return;
    }
    c = cosf(angle * w), sn = sinf(angle * w);
    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            r[i][k] = axis[i] * axis[k] * (1 - c) + (i == k ? c : 0);
        }
    }
    r[0][1] -= axis[2] * sn, r[0][2] += axis[1] * sn, r[1][2] -= axis[0] * sn;
    r[1][0] += axis[2] * sn, r[2][0] -= axis[1] * sn, r[2][1] += axis[0] * sn;
    mmul(r, a, out);
}
static float turn_angle(const float a[3][3], const float b[3][3]) {
    float t = 0, c;
    int i, k;

    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            t += a[i][k] * b[i][k];
        }
    }
    c = (t - 1) / 2;
    return acosf(c > 1 ? 1 : c < -1 ? -1 : c);
}
static float point_far(const TmplPoint *m, const float at[3]) {
    return (m->x - at[0]) * (m->x - at[0]) + (m->y - at[1]) * (m->y - at[1]) + (m->z - at[2]) * (m->z - at[2]);
}

/* A rider's joints by its map's markers, as one on foot's are: the corners nearest each that aren't what it rides or holds (the hero packs' own sets are
   wide enough to have its back in them, or an arm that hangs by its hips). A joint not found so keeps those it had. A fish's rider sits as it first moves
   and streams out behind the fin it holds from then on, so what's near a marker at first may be another limb's: its corners are told one by one, as they
   move together over all its moves */
static void fish_joints(Pose *p) {
    static const struct {
        s16 bank, joint, n, at[40];
    } Told[] = {
        { 176, J_HEAD, 24, { 33, 35, 36, 37, 38, 39, 40, 41, 42, 43, 48, 50, 51, 52, 54, 55, 57, 58, 59, 89, 91, 95, 115, 154 } },
        { 178, J_HEAD, 40, { 0, 1, 2, 3, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 26, 27, 28, 50, 52, 53, 54, 55, 67, 69, 78, 79, 81, 93, 94, 95, 96,
                           97, 102, 222, 223, 224, 228, 255, 281, 286 } },
        { 177, J_HEAD, 35, { 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 72, 73, 75, 82, 85, 87, 430, 431, 432, 433,
                           434, 440, 441, 442, 443, 444 } },
        { 175, J_HIPS, 4, { 12, 13, 14, 15 } },
        { 175, J_CHEST, 8, { 6, 7, 8, 16, 22, 23, 63, 70 } },
        { 175, J_SHOULDER, 2, { 7, 23 } },
        { 175, J_SHOULDER + 1, 3, { 17, 22, 70 } },
        { 175, J_ELBOW, 5, { 9, 50, 53, 55, 295 } },
        { 175, J_ELBOW + 1, 5, { 18, 70, 72, 75, 77 } },
        { 175, J_HAND, 7, { 52, 54, 56, 57, 292, 293, 294 } },
        { 175, J_HAND + 1, 7, { 74, 76, 78, 79, 320, 322, 324 } },
        { 175, J_FOOT, 9, { 127, 129, 131, 148, 150, 152, 154, 158, 160 } },
        { 175, J_FOOT + 1, 6, { 109, 110, 111, 112, 114, 119 } },
        { 180, J_HIPS, 11, { 112, 113, 114, 115, 116, 117, 149, 150, 151, 152, 153 } },
        { 179, J_HIPS, 5, { 2, 3, 4, 5, 28 } },
        { 179, J_CHEST, 8, { 0, 9, 11, 13, 14, 16, 27, 30 } },
        { 179, J_SHOULDER, 5, { 29, 31, 49, 50, 52 } },
        { 179, J_SHOULDER + 1, 5, { 0, 11, 97, 99, 100 } },
        { 179, J_ELBOW, 4, { 51, 53, 55, 56 } },
        { 179, J_ELBOW + 1, 4, { 83, 93, 96, 98 } },
        { 179, J_HAND, 8, { 57, 58, 59, 60, 61, 62, 63, 64 } },
        { 179, J_HAND + 1, 8, { 84, 85, 86, 87, 88, 89, 90, 91 } },
        { 179, J_FOOT, 6, { 201, 203, 205, 207, 211, 213 } },
        { 179, J_FOOT + 1, 6, { 174, 175, 176, 177, 179, 184 } },
        { 181, J_SHOULDER, 3, { 147, 185, 186 } },
        { 181, J_SHOULDER + 1, 3, { 155, 180, 298 } },
        { 181, J_ELBOW, 4, { 145, 146, 195, 196 } },
        { 181, J_ELBOW + 1, 4, { 156, 157, 231, 258 } },
        { 181, J_HAND, 5, { 136, 138, 139, 140, 141 } },
        { 181, J_HAND + 1, 5, { 160, 161, 162, 163, 164 } },
        { 176, J_HIPS, 11, { 2, 4, 136, 137, 138, 139, 239, 240, 259, 261, 270 } },
        { 176, J_CHEST, 6, { 22, 23, 25, 27, 28, 109 } },
        { 176, J_ELBOW, 4, { 184, 185, 187, 189 } },
        { 176, J_ELBOW + 1, 4, { 16, 17, 19, 21 } },
        { 176, J_HAND, 8, { 175, 176, 177, 178, 179, 180, 182, 197 } },
        { 176, J_HAND + 1, 8, { 7, 8, 9, 10, 11, 12, 14, 75 } },
        { 176, J_FOOT, 6, { 327, 329, 331, 333, 337, 339 } },
        { 176, J_FOOT + 1, 6, { 243, 244, 245, 246, 247, 248 } },
        { 178, J_HIPS, 11, { 34, 35, 36, 37, 115, 117, 138, 147, 148, 168, 169 } },
        { 178, J_CHEST, 6, { 33, 51, 62, 71, 116, 118 } },
        { 178, J_SHOULDER, 3, { 112, 124, 207 } },
        { 178, J_SHOULDER + 1, 3, { 13, 14, 41 } },
        { 178, J_ELBOW, 4, { 205, 206, 208, 232 } },
        { 178, J_ELBOW + 1, 4, { 5, 7, 9, 11 } },
        { 178, J_HAND, 8, { 196, 197, 198, 199, 200, 201, 203, 216 } },
        { 178, J_HAND + 1, 8, { 4, 6, 8, 262, 264, 266, 268, 273 } },
        { 178, J_FOOT, 6, { 421, 426, 427, 428, 430, 437 } },
        { 178, J_FOOT + 1, 6, { 443, 445, 451, 452, 453, 462 } },
        { 177, J_HIPS, 5, { 60, 61, 116, 171, 203 } },
        { 177, J_CHEST, 6, { 58, 59, 117, 118, 135, 149 } },
        { 177, J_SHOULDER, 2, { 133, 149 } },
        { 177, J_SHOULDER + 1, 2, { 117, 137 } },
        { 177, J_ELBOW, 4, { 124, 126, 128, 130 } },
        { 177, J_ELBOW + 1, 4, { 96, 98, 100, 102 } },
        { 177, J_HAND, 8, { 123, 125, 127, 234, 235, 236, 237, 238 } },
        { 177, J_HAND + 1, 8, { 95, 97, 99, 277, 279, 281, 283, 288 } },
        { 177, J_FOOT, 5, { 65, 66, 251, 253, 255 } },
        { 177, J_FOOT + 1, 6, { 206, 207, 208, 259, 260, 261 } },
        { 181, J_HIPS, 6, { 235, 251, 290, 295, 296, 319 } },
        { 181, J_CHEST, 6, { 182, 183, 184, 188, 254, 256 } },
        { 181, J_FOOT, 6, { 239, 240, 241, 242, 243, 244 } },
        { 181, J_FOOT + 1, 9, { 338, 339, 340, 341, 342, 343, 344, 345, 347 } },
    };
    int i, k;

    for (i = 0; i < (int)SDL_arraysize(Told); i++) {
        if (Told[i].bank == p->bank) {
            short *set = malloc(sizeof(short) * (size_t)Told[i].n);

            if (set == NULL) {
                return;
            }
            for (k = 0; k < Told[i].n; k++) {
                set[k] = Told[i].at[k];
            }
            free(p->set[Told[i].joint]);
            p->set[Told[i].joint] = set;
            p->nset[Told[i].joint] = Told[i].n;
        }
    }
}

static void ride_joints(Pose *p, const RideParts *r, int hero, int n) {
    const TemplateMap *map = pack_polar_map(hero, p->bank);
    TmplPoint mark[JOINTS];
    V3 *at;
    int j, k, count;

    map = map != NULL || r->kind == KIND_POLAR ? map : pack_template_map(hero, r->kind);
    at = map != NULL ? malloc(sizeof(V3) * (size_t)n) : NULL;
    if (at == NULL) {
        return;
    }
    memset(mark, 0, sizeof(mark));
    mark[J_HIPS] = map->hips, mark[J_CHEST] = map->chest, mark[J_HEAD] = map->head;
    for (k = 0; k < 2; k++) {
        mark[J_SHOULDER + k] = map->shoulder[k], mark[J_ELBOW + k] = map->elbow[k], mark[J_HAND + k] = map->hand[k];
    }
    if (hero == 7 && r->kind == KIND_RACE) {
        /* (Dingodile's hands on his boat are further on than his map's, which is by his knees) */
        for (k = 0; k < 2; k++) {
            mark[J_HAND + k].x = k == 0 ? -125 : 125, mark[J_HAND + k].y = -105, mark[J_HAND + k].z = -110;
        }
    }
    /* (of one sat in a cart or a boat only the arms: the rest are what its fit and its grips were made by) */
    for (j = r->kind == KIND_BALL || r->kind == KIND_RACE ? J_ELBOW : 0; j < J_FOOT; j++) {
        short *set = NULL;
        float mid[3];

        if (mark[j].x == 0 && mark[j].y == 0 && mark[j].z == 0) {
            continue;
        }
        for (k = 0; k < n; k++) {
            int i, other = ride_prop_has(r, k);

            /* (nor, by its hips and chest, those of an arm that hangs there) */
            for (i = J_ELBOW; j < J_HEAD && i < J_FOOT; i++) {
                other |= point_far(&mark[i], r->ref[k]) < point_far(&mark[j], r->ref[k]);
            }
            at[k].x = r->ref[k][0], at[k].y = other ? 1e6f : r->ref[k][1], at[k].z = r->ref[k][2];
        }
        if (marker_set(at, n, mark[j], map->r, j < J_SHOULDER ? 0 : (j - J_SHOULDER) % 2 == 0 ? -1 : 1, &set, &count, mid) && mid[1] < 1e4f) {
            free(p->set[j]);
            p->set[j] = set;
            p->nset[j] = count;
        } else {
            free(set);
        }
    }
    free(at);
}

/* The corners of some riders' joints told one by one, for models where what's nearest a marker is another limb's (a hand on a knee): found as fish_joints' were, by
   what moves together over all the model's moves. A bear's rider has two files, the same model */
static const struct {
    s16 bank, other, joint, n, at[16];
} Riders[] = {
        { 11, 11, J_ELBOW, 8, { 149, 151, 153, 154, 384, 385, 386, 387 } },
        { 11, 11, J_ELBOW + 1, 8, { 161, 163, 165, 166, 412, 413, 414, 416 } },
        { 11, 11, J_HAND, 8, { 381, 382, 383, 388, 390, 391, 392, 394 } },
        { 11, 11, J_HAND + 1, 8, { 411, 415, 417, 423, 425, 426, 427, 428 } },
        { 12, 12, J_ELBOW, 4, { 133, 135, 137, 138 } },
        { 12, 12, J_ELBOW + 1, 4, { 165, 175, 178, 180 } },
        { 12, 12, J_HAND, 8, { 139, 140, 141, 142, 143, 144, 145, 146 } },
        { 12, 12, J_HAND + 1, 8, { 166, 167, 168, 169, 170, 171, 172, 173 } },
        { 14, 14, J_CHEST, 6, { 58, 59, 117, 118, 135, 149 } },
        { 14, 14, J_SHOULDER, 2, { 133, 151 } },
        { 14, 14, J_SHOULDER + 1, 2, { 137, 119 } },
        { 14, 14, J_ELBOW, 4, { 124, 126, 128, 130 } },
        { 14, 14, J_ELBOW + 1, 4, { 96, 98, 100, 102 } },
        { 14, 14, J_HAND, 8, { 123, 125, 127, 234, 235, 236, 237, 238 } },
        { 14, 14, J_HAND + 1, 8, { 95, 97, 99, 277, 279, 281, 283, 288 } },
        { 16, 16, J_SHOULDER, 3, { 135, 174, 175 } },
        { 16, 16, J_SHOULDER + 1, 3, { 143, 244, 286 } },
        { 16, 16, J_ELBOW, 4, { 133, 134, 183, 184 } },
        { 16, 16, J_ELBOW + 1, 4, { 144, 145, 219, 246 } },
        { 16, 16, J_HAND, 5, { 124, 126, 127, 128, 129 } },
        { 16, 16, J_HAND + 1, 5, { 148, 149, 150, 151, 152 } },
        { 17, 153, J_ELBOW, 4, { 131, 141, 166, 333 } },
        { 17, 153, J_ELBOW + 1, 4, { 369, 370, 372, 374 } },
        { 17, 153, J_HAND, 8, { 132, 133, 134, 135, 136, 137, 138, 139 } },
        { 17, 153, J_HAND + 1, 8, { 360, 361, 362, 363, 364, 365, 367, 393 } },
        { 18, 154, J_ELBOW, 4, { 86, 96, 130, 243 } },
        { 18, 154, J_ELBOW + 1, 4, { 164, 174, 237, 442 } },
        { 18, 154, J_HAND, 8, { 87, 88, 89, 90, 91, 92, 93, 94 } },
        { 18, 154, J_HAND + 1, 8, { 165, 166, 167, 168, 169, 170, 171, 172 } },
        { 19, 155, J_SHOULDER, 3, { 65, 299, 301 } },
        { 19, 155, J_SHOULDER + 1, 3, { 308, 311, 313 } },
        { 19, 155, J_ELBOW, 6, { 298, 300, 302, 303, 554, 556 } },
        { 19, 155, J_ELBOW + 1, 8, { 310, 312, 314, 315, 582, 583, 584, 586 } },
        { 19, 155, J_HAND, 5, { 552, 553, 558, 560, 564 } },
        { 19, 155, J_HAND + 1, 6, { 581, 585, 587, 595, 596, 598 } },
        { 20, 156, J_ELBOW, 3, { 178, 180, 182 } },
        { 20, 156, J_ELBOW + 1, 4, { 9, 10, 12, 14 } },
        { 20, 156, J_HAND, 3, { 169, 175, 190 } },
        { 20, 156, J_HAND + 1, 3, { 1, 7, 68 } },
        { 21, 157, J_SHOULDER, 4, { 218, 219, 221, 223 } },
        { 21, 157, J_SHOULDER + 1, 4, { 336, 346, 360, 367 } },
        { 21, 157, J_ELBOW, 4, { 210, 212, 216, 237 } },
        { 21, 157, J_ELBOW + 1, 4, { 337, 338, 340, 344 } },
        { 21, 157, J_HAND, 3, { 209, 211, 213 } },
        { 21, 157, J_HAND + 1, 4, { 339, 341, 342, 343 } },
        { 22, 158, J_SHOULDER, 4, { 97, 274, 275, 277 } },
        { 22, 158, J_SHOULDER + 1, 3, { 322, 324, 325 } },
        { 22, 158, J_ELBOW, 4, { 276, 278, 280, 281 } },
        { 22, 158, J_ELBOW + 1, 4, { 308, 318, 321, 323 } },
        { 22, 158, J_HAND, 4, { 282, 283, 287, 289 } },
        { 22, 158, J_HAND + 1, 5, { 309, 310, 311, 315, 316 } },
        { 144, 160, J_ELBOW, 4, { 377, 378, 380, 404 } },
        { 144, 160, J_ELBOW + 1, 4, { 13, 15, 17, 19 } },
        { 144, 160, J_HAND, 3, { 369, 375, 388 } },
        { 144, 160, J_HAND + 1, 3, { 12, 14, 16 } },
        { 146, 159, J_SHOULDER, 3, { 284, 285, 286 } },
        { 146, 159, J_SHOULDER + 1, 3, { 124, 125, 126 } },
        { 146, 159, J_ELBOW, 3, { 350, 360, 365 } },
        { 146, 159, J_ELBOW + 1, 3, { 112, 122, 398 } },
        { 146, 159, J_HAND, 4, { 353, 354, 355, 356 } },
        { 146, 159, J_HAND + 1, 4, { 116, 117, 118, 119 } },
};

/* A rider's joints made sure of, once it's been fitted by those its map gave: told ones, and of the rest any corner that doesn't keep with the others over the
   model's own moves left out (it's of another limb that was near as the model first moves). mid: each joint's middle, found again */
static void sure_joints(Pose *p, int bank, int n, float mid[JOINTS][3]) {
    enum { FRAMES = 96, EACH = 5, SET = 160 };
    GamePart part;
    V3 *at = NULL;
    const float apart = 0.22f * fminf(PackTemplateHeight[p->hero], 700);
    const ModelFile *file;
    int i, j, k, q, f, nframes = 0;

    for (i = 0; i < (int)SDL_arraysize(Riders); i++) {
        if (Riders[i].bank == bank || Riders[i].other == bank) {
            short *set = malloc(sizeof(short) * (size_t)Riders[i].n);

            if (set != NULL) {
                memcpy(set, Riders[i].at, sizeof(short) * (size_t)Riders[i].n);
                free(p->set[Riders[i].joint]);
                p->set[Riders[i].joint] = set;
                p->nset[Riders[i].joint] = Riders[i].n;
            }
        }
    }
    p->peg[0] = p->nset[J_KNEE] == 0, p->peg[1] = p->nset[J_KNEE + 1] == 0;
    memset(&part, 0, sizeof(part));
    if (hm_game_part(bank, keep_all, NULL, &part)) {
        file = (const ModelFile *)part.mdl;
        at = part.corners == n ? malloc(sizeof(V3) * (size_t)n * FRAMES) : NULL;
        for (i = 0; at != NULL && i < file->nMeshAnims; i++) {
            const FileEntry *e = (const FileEntry *)((const uint8_t *)&file->meshAnims + file->meshAnims) + i;

            for (f = 0; f < EACH && nframes < FRAMES; f++) {
                nframes += hm_model_at(&part, i, floorf((float)(e->frames - 1) * (float)f / (EACH - 1)), at + (size_t)nframes * (size_t)n);
            }
        }
        hm_part_free(&part);
    }
    for (j = 0; j < JOINTS && nframes > 0; j++) {
        static float off[SET][SET];
        int best = 0, most = -1, kept = 0, with;

        if (j == J_HEAD || j == J_HIPS || p->nset[j] < 3 || p->nset[j] > SET) {
            continue;
        }
        for (k = 0; k < p->nset[j]; k++) {
            for (q = 0; q < k; q++) {
                float least = 1e9f, longest = 0;

                for (f = 0; f < nframes; f++) {
                    const V3 *a = &at[(size_t)f * (size_t)n + (size_t)p->set[j][k]], *b = &at[(size_t)f * (size_t)n + (size_t)p->set[j][q]];
                    const float far = sqrtf((a->x - b->x) * (a->x - b->x) + (a->y - b->y) * (a->y - b->y) + (a->z - b->z) * (a->z - b->z));

                    least = fminf(least, far), longest = fmaxf(longest, far);
                }
                off[k][q] = off[q][k] = longest - least;
            }
            off[k][k] = 0;
        }
        for (k = 0; k < p->nset[j]; k++) {
            for (with = q = 0; q < p->nset[j]; q++) {
                with += off[k][q] < apart;
            }
            if (with > most) {
                most = with, best = k;
            }
        }
        for (k = 0; k < p->nset[j]; k++) {
            if (off[best][k] < apart) {
                p->set[j][kept++] = p->set[j][k];
            }
        }
        p->nset[j] = kept;
    }
    /* (a thigh that's twice as long in one move as in another isn't one: its knee bends forward, as where there's no marker) */
    for (i = 0; i < 2 && nframes > 0; i++) {
        float least = 1e9f, longest = 0;

        for (f = 0; f < nframes && p->nset[J_KNEE + i] > 0 && p->nset[J_HIP + i] > 0; f++) {
            float way[3] = { 0, 0, 0 };

            for (j = J_KNEE; j <= J_HIP; j += J_HIP - J_KNEE) {
                for (k = 0; k < p->nset[j + i]; k++) {
                    const V3 *a = &at[(size_t)f * (size_t)n + (size_t)p->set[j + i][k]];
                    const float share = (j == J_KNEE ? 1.0f : -1.0f) / (float)p->nset[j + i];

                    way[0] += a->x * share, way[1] += a->y * share, way[2] += a->z * share;
                }
            }
            least = fminf(least, sqrtf(vdot(way, way))), longest = fmaxf(longest, sqrtf(vdot(way, way)));
        }
        if (longest > 2 * least) {
            p->nset[J_KNEE + i] = p->nset[J_HIP + i] = 0;
        }
    }
    free(at);
    for (j = 0; j < JOINTS; j++) {
        memset(mid[j], 0, sizeof(mid[j]));
        for (k = 0; k < p->nset[j]; k++) {
            for (i = 0; i < 3; i++) {
                mid[j][i] += p->ride->ref[p->set[j][k]][i] / (float)p->nset[j];
            }
        }
    }
}

/* How far a point is from the line between two others, and how far along it (0 at the first, 1 at the second) the nearest of it is */
static float line_far(const float q[3], const float a[3], const float b[3], float *along) {
    float ab[3], aq[3], t, l;
    int i;

    vsub(b, a, ab);
    vsub(q, a, aq);
    l = vdot(ab, ab);
    t = l > 1e-6f ? vdot(aq, ab) / l : 0;
    if (along != NULL) {
        *along = t;
    }
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    for (i = 0; i < 3; i++) {
        aq[i] -= ab[i] * t;
    }
    return sqrtf(vdot(aq, aq));
}

/* The game's model's corners that turn with its hips, with its chest and with its tail, as it first moves. Its trunk bends between its hips and its chest (a
   hero that's hit doubles over) and its hips can lean one way and its shoulders another, which the middles of the few corners by two markers can't tell, and
   those middles wander as the model's skin stretches: each part's turn is the turn that best takes all its corners to where they are (part_fit). A corner
   is its hips' or its chest's by how far up the line from its hips to between its shoulders it is, if it's nearer that line than an arm, a leg or its head,
   each by its own thickness; its tail's if it's well behind that line and none of those. mid: the joints' middles in the game's model */
static void trunk_parts(Pose *p, float mid[JOINTS][3], int n, const RideParts *ride) {
    float top[3], a[3], back[3] = { 0, 0, 1 }, wide, long_;
    uint8_t *head;
    int k, s, i;

    for (i = 0; i < 3; i++) {
        top[i] = (mid[J_SHOULDER][i] + mid[J_SHOULDER + 1][i]) / 2;
        p->hips_at[i] = mid[J_HIPS][i];
    }
    vsub(mid[J_SHOULDER + 1], mid[J_SHOULDER], a);
    wide = sqrtf(vdot(a, a)) / 2;
    vsub(top, mid[J_HIPS], a);
    long_ = sqrtf(vdot(a, a));
    head = calloc((size_t)n + 1, 1);
    for (i = 0; i < 3; i++) {
        p->part[i] = malloc(sizeof(short) * (size_t)n);
    }
    if (p->rest == NULL || wide < 1 || long_ < 1 || head == NULL || p->part[0] == NULL || p->part[1] == NULL || p->part[2] == NULL) {
        free(head);
        return;
    }
    /* (as thick as half its shoulders, or a third of its length for one whose shoulders are narrow for its barrel) */
    wide = fmaxf(wide, 0.33f * long_);
    for (k = 0; k < p->nskull; k++) {
        head[p->skull[k]] = 1;
    }
    for (k = 0; k < n; k++) {
        const float q[3] = { p->rest[k].x, p->rest[k].y, p->rest[k].z };
        float t, far, other = 1e9f, behind;

        if (head[k] || (ride != NULL && ride_prop_has(ride, k))) {
            continue;
        }
        far = line_far(q, mid[J_HIPS], top, &t) / wide;
        for (s = 0; s < 2; s++) {
            /* (a limb from a quarter of the way down it: what's round its joint with the trunk is the trunk's) */
            float from[3];
            const int knee = p->nset[J_KNEE + s] > 0 && p->nset[J_HIP + s] > 0;
            const float *thigh = knee ? mid[J_HIP + s] : mid[J_HIPS], *shin = knee ? mid[J_KNEE + s] : mid[J_FOOT + s];

            if (p->nset[J_ELBOW + s] > 0 && p->nset[J_HAND + s] > 0) {
                for (i = 0; i < 3; i++) {
                    from[i] = mid[J_SHOULDER + s][i] + (mid[J_ELBOW + s][i] - mid[J_SHOULDER + s][i]) * 0.25f;
                }
                other = fminf(other, line_far(q, from, mid[J_ELBOW + s], NULL) / (0.45f * wide));
                other = fminf(other, line_far(q, mid[J_ELBOW + s], mid[J_HAND + s], NULL) / (0.45f * wide));
            }
            if (p->nset[J_FOOT + s] > 0) {
                for (i = 0; i < 3; i++) {
                    from[i] = thigh[i] + (shin[i] - thigh[i]) * (knee ? 0.25f : 0.4f);
                }
                other = fminf(other, line_far(q, from, shin, NULL) / (0.6f * wide));
                if (knee) {
                    other = fminf(other, line_far(q, shin, mid[J_FOOT + s], NULL) / (0.6f * wide));
                }
            }
        }
        vsub(q, mid[J_HIPS], a);
        behind = vdot(a, back) / wide;
        if (other < far) {
            continue;
        }
        if (far < 2.2f && t < 0.36f) {
            p->part[0][p->npart[0]++] = (short)k;
        } else if (far < 2.2f && t > 0.56f) {
            p->part[1][p->npart[1]++] = (short)k;
        } else if (behind > 1.3f && t < 0.6f && other > 1.5f) {
            p->part[2][p->npart[2]++] = (short)k;
        }
    }
    free(head);
    for (i = 0; i < 3; i++) {
        /* (too few to tell a turn by) */
        p->npart[i] = p->npart[i] < 6 ? 0 : p->npart[i];
    }
    if (getenv("CRASHBASH_REMASTER_POSELOG") != NULL) {
        fprintf(stderr, "remaster: hero %d model %d: %d corners with its hips, %d with its chest, %d with its tail\n", p->hero, p->bank, p->npart[0], p->npart[1],
                p->npart[2]);
    }
}

/* The new model's spine: its bones in a row from over its hips up, the last the one its arms and its neck hang from; and its tail's first bone */
static void spine_of(Pose *p, const RemasterMesh *m) {
    int i, at = -1;

    p->nspine = 0;
    p->tail = -1;
    for (i = 0; i < m->nbones; i++) {
        const int spine = SDL_strncasecmp(m->bone_name[i], "Bone_Spine", 10) == 0;

        if (spine && p->nspine < (int)SDL_arraysize(p->spine) && (at < 0 ? p->nspine == 0 : m->bone_parent[i] == at)) {
            p->spine[p->nspine++] = at = i;
        }
        if (p->tail < 0 && SDL_strncasecmp(m->bone_name[i], "Bone_Tail", 9) == 0) {
            p->tail = i;
        }
    }
}

static int pose_setup(Pose *p, int hero, int bank, const RemasterMesh *m, int n) {
    static const char *const Sided[] = { "UpperArm", "Forearm", "Hand", "Thigh", "Calf", "Foot", "Toe0" };
    const TemplateMap *map = hero <= 8 ? pack_template_map(hero, KIND_FOOT) : NULL;
    const BossMap *boss = boss_map(hero, bank, n);
    const RideParts *ride = remaster_ride(hero, bank);
    GamePart part;
    V3 *at = NULL;
    float mid[JOINTS][3], grip[2][3], floor = -1e9f, top = 1e9f;
    const float *pelvis;
    const char *why = "no map of the hero on foot, or no skeleton";
    int anim, j, k, i, ok = 0, have = 0;

    pose_free(p);
    p->tried = 1;
    p->hero = hero;
    p->bank = bank;
    p->mesh = m;
    p->corners = n;
    if ((map == NULL && boss == NULL && ride == NULL) || m->nbones == 0 || m->skin_bone == NULL || m->skin_share == NULL) {
        goto done;
    }
    if (ride != NULL) {
        why = "the points drawn aren't its riding model's";
        if (ride->corners != n) {
            goto done;
        }
        for (j = 0; j < JOINTS; j++) {
            memset(mid[j], 0, sizeof(mid[j]));
            p->nset[j] = ride->nset[j];
            p->set[j] = malloc(sizeof(short) * (size_t)(p->nset[j] + 1));
            if (p->set[j] == NULL) {
                goto done;
            }
            memcpy(p->set[j], ride->set[j], sizeof(short) * (size_t)p->nset[j]);
        }
        if (ride->kind != KIND_POGO) {
            ride_joints(p, ride, hero, n);
            fish_joints(p);
        }
        for (j = 0; j < JOINTS; j++) {
            for (k = 0; k < p->nset[j]; k++) {
                for (i = 0; i < 3; i++) {
                    mid[j][i] += ride->ref[p->set[j][k]][i] / (float)p->nset[j];
                }
            }
        }
        p->legless = ride->hidden || p->nset[J_FOOT] == 0 || p->nset[J_FOOT + 1] == 0;
        p->ride = ride;
        p->seated = p->legless && (ride->kind == KIND_BALL || ride->kind == KIND_RACE);
        p->cockpit = mid[J_HIPS][1] - (ride->kind == KIND_BALL ? 36.0f : -16.0f);
        p->rides = ride->kind != KIND_MALLET && ride->kind != KIND_KEGS; /* (those stand) */
        p->free_hands = ride->kind == KIND_POLAR || ride->kind == KIND_DINO || ride->kind == KIND_TANK || (ride->kind == KIND_POGO && (hero == 5 || hero == 6));
        for (k = 0; k < n; k++) {
            floor = ride->ref[k][1] > floor ? ride->ref[k][1] : floor;
        }
        top = floor - PackTemplateHeight[hero];
        p->rest = malloc(sizeof(V3) * (size_t)n);
        for (k = 0; p->rest != NULL && k < n; k++) {
            p->rest[k].x = ride->ref[k][0], p->rest[k].y = ride->ref[k][1], p->rest[k].z = ride->ref[k][2];
        }
        goto bones;
    }
    if (boss != NULL) {
        for (j = 0; j < J_KNEE; j++) {
            p->nset[j] = boss->joint[j].n;
            p->set[j] = malloc(sizeof(short) * (size_t)(p->nset[j] + 1));
            if (p->set[j] == NULL) {
                goto done;
            }
            memcpy(p->set[j], boss->joint[j].at, sizeof(short) * (size_t)p->nset[j]);
            memcpy(mid[j], boss->joint[j].ref, sizeof(mid[j]));
        }
        memset(mid[J_KNEE], 0, sizeof(mid[0]) * (JOINTS - J_KNEE));
        floor = boss->floor;
        top = boss->top;
        p->legless = p->nset[J_FOOT] == 0;
        goto bones;
    }
    /* the map is of the hero on foot, and so is for any of its models on foot (a game may have its own, with other corners: the
       corners round each marker are found on the one drawn); not for one where it rides or holds something, which has its own map */
    why = "the model drawn isn't the hero on foot";
    for (k = KIND_FOOT + 1; k < NUM_KINDS; k++) {
        const TemplateMap *other = pack_template_map(hero, k);

        if (other != NULL && other->bank == bank && bank != map->bank) {
            goto done;
        }
    }
    memset(&part, 0, sizeof(part));
    why = "the model drawn can't be read from the archive";
    if (bank == DB_MainmenuModels) {
        /* (the menus' eight are one bank's, and each is the hero's own of the warp rooms, corner for corner) */
        static const short Warp[9] = { 0, DB_CharsWarpCrash, DB_CharsWarpCoco, DB_CharsWarpCortex, DB_CharsWarpBrio, DB_CharsWarpTiny, DB_CharsWarpKong,
                                       DB_CharsWarpDingo, DB_CharsWarpRilla };

        bank = Warp[hero];
    }
    if (!hm_game_part(bank, keep_all, NULL, &part)) {
        goto done;
    }
    have = 1;
    why = "the points drawn aren't the model's first mesh";
    /* (the model the game draws must be the map's: a hero that rides or holds something has another, with other corners) */
    at = part.corners == n ? malloc(sizeof(V3) * (size_t)n) : NULL;
    anim = hm_model_anim(&part, "BREATHE", NULL);
    if (at == NULL || !hm_model_at(&part, anim < 0 ? 0 : anim, 0, at)) {
        goto done;
    }
    if (anim < 0 && bank != map->bank) {
        /* the warp rooms' models have no move of standing about, and Rilla's first is him bent low to run, where the map's markers miss his
           chest and his head: where it's the same model as the map's own, corner for corner, that one's standing is it */
        GamePart own;
        V3 *stands = malloc(sizeof(V3) * (size_t)n);

        memset(&own, 0, sizeof(own));
        if (stands != NULL && hm_game_part(map->bank, keep_all, NULL, &own)) {
            i = own.corners == n ? hm_model_anim(&own, "BREATHE", NULL) : -1;
            if (i >= 0 && hm_model_at(&own, i, 0, stands)) {
                float off = 0, all = 1;

                for (k = 0; k + 1 < n; k++) {
                    const float a1[3] = { at[k + 1].x - at[k].x, at[k + 1].y - at[k].y, at[k + 1].z - at[k].z };
                    const float b1[3] = { stands[k + 1].x - stands[k].x, stands[k + 1].y - stands[k].y, stands[k + 1].z - stands[k].z };
                    const float la = __builtin_sqrtf(vdot(a1, a1)), lb = __builtin_sqrtf(vdot(b1, b1));

                    off += la > lb ? la - lb : lb - la;
                    all += lb;
                }
                if (off < all * 0.2f) {
                    memcpy(at, stands, sizeof(V3) * (size_t)n);
                }
                remaster_note("remaster: hero %d's model %d stands as its map's (%.0f%% apart)", hero, bank, off / all * 100);
            }
            hm_part_free(&own);
        }
        free(stands);
    }
    why = "a marker of its map has no corners";
    for (k = 0; k < n; k++) {
        floor = at[k].y > floor ? at[k].y : floor;
        top = at[k].y < top ? at[k].y : top;
    }
    if (!marker_set(at, n, map->hips, map->r, 0, &p->set[J_HIPS], &p->nset[J_HIPS], mid[J_HIPS]) ||
        !marker_set(at, n, map->chest, map->r, 0, &p->set[J_CHEST], &p->nset[J_CHEST], mid[J_CHEST]) ||
        !marker_set(at, n, map->head, map->r, 0, &p->set[J_HEAD], &p->nset[J_HEAD], mid[J_HEAD])) {
        goto done;
    }
    for (i = 0; i < 2; i++) {
        /* (Brio on foot has his syringe held up across him, both hands to his left and close together: his map's of him with his
           arms down) */
        static const TmplPoint Syringe[2][2] = { { { -17, -312, -52 }, { 61, -315, -55 } }, { { 111, -258, -58 }, { 124, -334, -77 } } };
        const int across = hero == 4 && bank == 4;
        const TmplPoint elbow = across ? Syringe[i][0] : map->elbow[i], hand = across ? Syringe[i][1] : map->hand[i];
        const float reach = across ? 10 : map->r;
        int side = i == 0 ? -1 : 1, arm = across ? 0 : side, near_ = across ? 3 : NEAREST;

        if (!marker_set(at, n, map->shoulder[i], map->r, side, &p->set[J_SHOULDER + i], &p->nset[J_SHOULDER + i], mid[J_SHOULDER + i]) ||
            !marker_near(at, n, elbow, near_, reach, arm, &p->set[J_ELBOW + i], &p->nset[J_ELBOW + i], mid[J_ELBOW + i]) ||
            !marker_near(at, n, hand, near_, reach, arm, &p->set[J_HAND + i], &p->nset[J_HAND + i], mid[J_HAND + i]) ||
            !marker_set(at, n, map->foot[i], map->r, side, &p->set[J_FOOT + i], &p->nset[J_FOOT + i], mid[J_FOOT + i])) {
            goto done;
        }
        /* (a knee's marker or a hip's may not be there: the knee bends forward then) */
        mid[J_KNEE + i][0] = mid[J_KNEE + i][1] = mid[J_KNEE + i][2] = 0;
        mid[J_HIP + i][0] = mid[J_HIP + i][1] = mid[J_HIP + i][2] = 0;
        if ((map->knee[i].x != 0 || map->knee[i].y != 0 || map->knee[i].z != 0) &&
            (map->hip[i].x != 0 || map->hip[i].y != 0 || map->hip[i].z != 0)) {
            if (!marker_set(at, n, map->knee[i], map->r, side, &p->set[J_KNEE + i], &p->nset[J_KNEE + i], mid[J_KNEE + i]) ||
                !marker_set(at, n, map->hip[i], map->r, side, &p->set[J_HIP + i], &p->nset[J_HIP + i], mid[J_HIP + i])) {
                p->nset[J_KNEE + i] = p->nset[J_HIP + i] = 0;
            }
        }
    }
    p->rest = at;
    at = NULL;
bones:
    /* the bones: a pair's by its name's side, put by where it rests */
    why = "its skeleton hasn't the bones (hips, neck, arms and legs)";
    p->bone[B_PELVIS] = bone_named(m, "Bone_Pelvis");
    p->bone[B_NECK] = bone_named(m, "Bone_Neck");
    if (p->bone[B_NECK] < 0) {
        p->bone[B_NECK] = bone_named(m, "Bone_Head");
    }
    if (p->bone[B_PELVIS] < 0 || p->bone[B_NECK] < 0) {
        goto done;
    }
    for (j = 0; j < (int)SDL_arraysize(Sided); j++) {
        char name[32];
        int l, r;

        if (p->legless && !p->seated && j >= 3) {
            /* (none's drawn: Oxide has four, by names of their own) */
            p->bone[B_UPPER + j * 2] = p->bone[B_UPPER + j * 2 + 1] = p->bone[B_PELVIS];
            continue;
        }

        SDL_snprintf(name, sizeof(name), "Bone_L_%s", Sided[j]);
        l = bone_named(m, name);
        SDL_snprintf(name, sizeof(name), "Bone_R_%s", Sided[j]);
        r = bone_named(m, name);
        if (l < 0 || r < 0) {
            if (j == 6) {
                /* no toes: its feet's own joints */
                p->bone[B_TOE] = p->bone[B_FOOT];
                p->bone[B_TOE + 1] = p->bone[B_FOOT + 1];
                continue;
            }
            goto done;
        }
        i = m->bone_at[l * 3] < m->bone_at[r * 3];
        p->bone[B_UPPER + j * 2] = i ? l : r;
        p->bone[B_UPPER + j * 2 + 1] = i ? r : l;
    }
    /* the fit: as tall as the game's hero as it first moves, its hips over the game's and its floor on the game's */
    why = "its size can't be told";
    pelvis = &m->bone_at[p->bone[B_PELVIS] * 3];
    if (floor - top < 1 || m->max[1] - m->min[1] < 1e-4f || (floor - mid[J_HIPS][1] < 1 && !p->legless) || pelvis[1] - m->min[1] < 1e-4f) {
        goto done;
    }
    p->k = (floor - top) / (m->max[1] - m->min[1]);
    p->foot = floor;
    p->my = m->min[1];
    p->mx = pelvis[0] - mid[J_HIPS][0] / p->k;
    p->mz = pelvis[2] + mid[J_HIPS][2] / p->k;
    if (p->rest != NULL) {
        /* its head: what's of it above its shoulders, no further out than half of them */
        float neck = (mid[J_SHOULDER][1] + mid[J_SHOULDER + 1][1]) / 2 - 20, half = fabsf(mid[J_SHOULDER + 1][0] - mid[J_SHOULDER][0]) / 2;

        neck = neck < mid[J_HEAD][1] ? mid[J_HEAD][1] : neck;
        p->skull = malloc(sizeof(short) * (size_t)n);
        for (k = 0; p->skull != NULL && k < n; k++) {
            if (p->rest[k].y <= neck && fabsf(p->rest[k].x) < fmaxf(half, 60) && !(ride != NULL && ride_prop_has(ride, k))) {
                p->skull[p->nskull++] = (short)k;
            }
        }
        if (p->skull != NULL && ride != NULL && ride->kind == KIND_SPLASH && p->nset[J_HEAD] > 16) {
            /* (told, all of it) */
            p->nskull = p->nset[J_HEAD];
            memcpy(p->skull, p->set[J_HEAD], sizeof(short) * (size_t)p->nskull);
        }
    }
    if (p->rides) {
        /* as big as on foot against its own trunk (a rider's is drawn smaller, or bigger), its hips on the game's */
        const float *a = mid[J_SHOULDER], *b = mid[J_SHOULDER + 1], *h = mid[J_HIPS];
        float trunk = sqrtf(((a[0] + b[0]) / 2 - h[0]) * ((a[0] + b[0]) / 2 - h[0]) + ((a[1] + b[1]) / 2 - h[1]) * ((a[1] + b[1]) / 2 - h[1]) +
                            ((a[2] + b[2]) / 2 - h[2]) * ((a[2] + b[2]) / 2 - h[2]));
        float on_foot = map != NULL ? map->hips.y - (map->shoulder[0].y + map->shoulder[1].y) / 2 : trunk, big = on_foot > 1 ? trunk / on_foot : 1;

        if (map != NULL && ride->kind != KIND_BALL && ride->kind != KIND_RACE && p->nskull > 0) {
            /* (or against how high its head is over its hips: a hero bent over its handles has little trunk by its shoulders) */
            float high = 1e9f;

            for (k = 0; k < p->nskull; k++) {
                high = fminf(high, p->rest[p->skull[k]].y);
            }
            big = fmaxf(big, (h[1] - high) / (PackTemplateHeight[hero] + map->hips.y));
            big = big < 0.85f ? 0.85f : big;
        }
        big = big < 0.65f ? 0.65f : big > 1.1f ? 1.1f : big;
        p->k = PackTemplateHeight[hero] * big / (m->max[1] - m->min[1]);
        p->foot = mid[J_HIPS][1];
        p->my = pelvis[1];
        p->mx = pelvis[0] - mid[J_HIPS][0] / p->k;
        p->mz = pelvis[2] + mid[J_HIPS][2] / p->k;
        p->cockpit = -p->cockpit / p->k;
    } else if (p->legless) {
        /* (from the hips up only: those are its floor) */
        p->k = (mid[J_HIPS][1] - top) / (m->max[1] - pelvis[1]);
        p->foot = mid[J_HIPS][1];
        p->my = pelvis[1];
        p->mx = pelvis[0] - mid[J_HIPS][0] / p->k;
        p->mz = pelvis[2] + mid[J_HIPS][2] / p->k;
    }
    memcpy(grip, mid[J_HAND], sizeof(grip));
    if (ride != NULL) {
        sure_joints(p, bank, n, mid);
    }
    spine_of(p, m);
    /* (on foot, or stood on a pogo stick. A rider's model has its mount in it, and its joints are other sets, made sure of one by one (sure_joints): the
       corners this takes for its chest were Koala Kong's head on his bear, and its hips' the bear's. Its trunk stays one piece, turned by its joints) */
    if (p->rest != NULL && (ride == NULL || ride->kind == KIND_POGO)) {
        trunk_parts(p, mid, n, ride);
    }
    for (j = 0; j < JOINTS; j++) {
        to_new(p, mid[j], p->ref[j]);
    }
    if (bank == 181) {
        /* (Rilla Roo's back is well forward over his fish as it first moves, where ours sits up: so much further forward in all of it) */
        const float on = 0.65f * (p->ref[J_CHEST][2] - p->ref[J_HIPS][2]);

        p->ref[J_CHEST][2] -= on;
        p->ref[J_HEAD][2] -= on;
    }
    p->ground = p->my + (p->foot - floor) / p->k;
    /* its hips rest at their own height, whatever the game's hero's legs are for its height */
    p->rise = p->legless || p->rides ? 1 : (pelvis[1] - p->my) / (p->ref[J_HIPS][1] - p->my);
    p->pos = malloc(sizeof(float) * 3 * (size_t)m->nvert);
    p->normal = malloc(sizeof(float) * 3 * (size_t)m->nvert);
    p->moves = malloc(sizeof(Move) * (size_t)m->nbones);
    ok = p->pos != NULL && p->normal != NULL && p->moves != NULL;
    p->trunk = malloc(sizeof(short) * (size_t)m->nvert);
    for (k = 0; p->trunk != NULL && k < m->nvert && m->nvert < 32768; k++) {
        const char *of = m->bone_name[m->skin_bone[k * 4]];

        if (m->skin_share[k * 4] > 127 && (SDL_strncasecmp(of, "Bone_Spine", 10) == 0 || SDL_strcasecmp(of, "Bone_Pelvis") == 0)) {
            p->trunk[p->ntrunk++] = (short)k;
        }
    }
    /* (a rider's fingers close on what it holds; one of the eight heroes on foot has fists, as the game's has. A boss's hands are as its model rests) */
    p->curl = ok && (ride != NULL || hero <= 8) ? curl_fingers(m) : NULL;
    if (p->curl != NULL && ride != NULL && ride->nprop > 0 && (ride->kind == KIND_BALL || ride->kind == KIND_RACE || (ride->kind == KIND_POGO && (hero < 3 || hero > 6)))) {
        for (j = 0; j < 2; j++) {
            hold_setup(p, m, j, grip[j]);
        }
    }
    if (p->curl != NULL && ride != NULL && (ride->kind == KIND_MALLET || ride->kind == KIND_KEGS)) {
        carry_setup(p, m);
    }
    if (ride != NULL && getenv("CRASHBASH_REMASTER_RIDES") != NULL) {
        /* (each joint's corners, to be checked against its moves) */
        for (j = 0; j < JOINTS; j++) {
            printf("JOINT %d %d %d", hero, bank, j);
            for (k = 0; k < p->nset[j]; k++) {
                printf(" %d", (int)p->set[j][k]);
            }
            printf("\n");
        }
        fflush(stdout);
    }
done:
    free(at);
    p->ok = ok;
    if (!ok) {
        fprintf(stderr, "remaster: hero %d stands as its model rests, not posed (%d points drawn, %d in its model on foot): %s\n", hero, n,
                have ? (int)part.corners : 0, why);
    }
    if (have) {
        hm_part_free(&part);
    }
    return ok;
}

/* A leg's knee: l1 from the hip and l2 from the foot's place, bent the way of hint. The foot's place is brought within reach */
static void two_bone(const float root[3], float target[3], float l1, float l2, const float hint[3], float knee[3]) {
    float dir[3], side[3], d, a, h, most = (l1 + l2) * 0.999f, least = fabsf(l1 - l2) + 1e-4f, along;
    int i;

    vsub(target, root, dir);
    d = sqrtf(vdot(dir, dir));
    if (d < 1e-6f) {
        dir[0] = 0, dir[1] = -1, dir[2] = 0;
        d = 1e-6f;
    } else {
        dir[0] /= d, dir[1] /= d, dir[2] /= d;
    }
    d = d > most ? most : d < least ? least : d;
    for (i = 0; i < 3; i++) {
        target[i] = root[i] + dir[i] * d;
    }
    a = (l1 * l1 - l2 * l2 + d * d) / (2 * d);
    h = l1 * l1 - a * a;
    h = h > 0 ? sqrtf(h) : 0;
    along = vdot(hint, dir);
    for (i = 0; i < 3; i++) {
        side[i] = hint[i] - dir[i] * along;
    }
    if (!vunit(side)) {
        side[0] = 0, side[1] = 0, side[2] = 1;
    }
    for (i = 0; i < 3; i++) {
        knee[i] = root[i] + dir[i] * a + side[i] * h;
    }
}

/* Whether a bone hangs from the hips, not from the chest and its arms */
static int below_hips(const RemasterMesh *m, int bone, int pelvis) {
    int i;

    for (i = bone; i >= 0 && i != pelvis; i = m->bone_parent[i]) {
        if (SDL_strcasestr(m->bone_name[i], "Spine2") != NULL || SDL_strcasestr(m->bone_name[i], "Clavicle") != NULL ||
            SDL_strcasestr(m->bone_name[i], "Neck") != NULL) {
            return 0;
        }
    }
    return 1;
}

/* A bone that hangs from another, by however many */
static int under(const RemasterMesh *m, int bone, int from) {
    while (bone >= 0 && bone != from) {
        bone = m->bone_parent[bone];
    }
    return bone == from;
}

/* Each of the model's points moved with its bones; one with none goes with `loose` */
static void skin(Pose *p, const RemasterMesh *m, int loose) {
    const Move *mv = p->moves;
    int i, k;

    for (i = 0; i < m->nvert; i++) {
        const unsigned char *bone = &m->skin_bone[i * 4], *share = &m->skin_share[i * 4];
        const float *q = &m->pos[i * 3], *nq = &m->normal[i * 3];
        float *o = &p->pos[i * 3], *no = &p->normal[i * 3];

        if (share[0] == 255 || share[0] + share[1] + share[2] + share[3] == 0) {
            const Move *one = share[0] == 255 ? &mv[bone[0]] : &mv[loose];

            o[0] = one->m[0][0] * q[0] + one->m[0][1] * q[1] + one->m[0][2] * q[2] + one->t[0];
            o[1] = one->m[1][0] * q[0] + one->m[1][1] * q[1] + one->m[1][2] * q[2] + one->t[1];
            o[2] = one->m[2][0] * q[0] + one->m[2][1] * q[1] + one->m[2][2] * q[2] + one->t[2];
            no[0] = one->m[0][0] * nq[0] + one->m[0][1] * nq[1] + one->m[0][2] * nq[2];
            no[1] = one->m[1][0] * nq[0] + one->m[1][1] * nq[1] + one->m[1][2] * nq[2];
            no[2] = one->m[2][0] * nq[0] + one->m[2][1] * nq[1] + one->m[2][2] * nq[2];
            continue;
        }
        o[0] = o[1] = o[2] = no[0] = no[1] = no[2] = 0;
        for (k = 0; k < 4 && share[k] != 0; k++) {
            const Move *one = &mv[bone[k]];
            float w = (float)share[k] * (1.0f / 255.0f);

            o[0] += w * (one->m[0][0] * q[0] + one->m[0][1] * q[1] + one->m[0][2] * q[2] + one->t[0]);
            o[1] += w * (one->m[1][0] * q[0] + one->m[1][1] * q[1] + one->m[1][2] * q[2] + one->t[1]);
            o[2] += w * (one->m[2][0] * q[0] + one->m[2][1] * q[1] + one->m[2][2] * q[2] + one->t[2]);
            no[0] += w * (one->m[0][0] * nq[0] + one->m[0][1] * nq[1] + one->m[0][2] * nq[2]);
            no[1] += w * (one->m[1][0] * nq[0] + one->m[1][1] * nq[1] + one->m[1][2] * nq[2]);
            no[2] += w * (one->m[2][0] * nq[0] + one->m[2][1] * nq[1] + one->m[2][2] * nq[2]);
        }
    }
}

/* The middle of some of the game's points, in the bear's axes: his units are BEAR_K of the game's, and the two have one middle */
#define BEAR_K 400.0f
static void bear_mid(const SVECTOR *v, const short *at, int n, float out[3]) {
    int i;

    out[0] = out[1] = out[2] = 0;
    for (i = 0; i < n; i++) {
        out[0] += (float)v[at[i]].vx, out[1] -= (float)v[at[i]].vy, out[2] -= (float)v[at[i]].vz;
    }
    for (i = 0; i < 3; i++) {
        out[i] /= (float)n * BEAR_K;
    }
}
/* A turn that lifts what faces forward by so much */
static void pitch(float angle, float out[3][3]) {
    float c = cosf(angle), s = sinf(angle);

    midentity(out);
    out[1][1] = c, out[1][2] = s;
    out[2][1] = -s, out[2][2] = c;
}

/* The Bearminator (the game's 281 points; the machine he sits in is another model): Nitro-Fueled's bear goes on all fours, so he's
   sat up in the hatch: his chest raised, his forelegs his arms, their paws where the game's hands are, his head as the game's nods
   and is thrown back to laugh, his mouth open the more for that, and all behind his chest drawn to a point inside the machine. */
static int pose_bear(Pose *p, const RemasterMesh *m, const SVECTOR *v, int n) {
    enum { SPINE, HIND, NECK, HEAD, JAW, ARM, FORE = ARM + 2, PAW = FORE + 2, NAMED = PAW + 2 };
    static const char *const Name[NAMED] = { "Bone_Spine2", "Bone_Pelvis", "Bone_Neck", "Bone_Head", "Bone_Jaw", "Bone_R_Thigh", "Bone_L_Thigh",
                                             "Bone_R_Calf", "Bone_L_Calf", "Bone_R_Foot", "Bone_L_Foot" };
    static const short Back[] = { 50, 130, 66, 52, 197, 71, 202 }, Nose[] = { 223, 3, 5 };
    static const short Shoulder[2][2] = { { 128, 173 }, { 49, 79 } }, Hand[2][3] = { { 117, 118, 120 }, { 84, 85, 86 } };
    static const float InHatch[3] = { 0, 1500 / BEAR_K, -200 / BEAR_K }, Raised = 1.05f;
    float face[3][3], turn[3][3], trunk[3][3], neck[3][3], head[3][3], jaw[3][3], back[3], nose[3], shoulder[2][3], hand[3], chest[3], to[3],
        rest[3], up[3] = { 0, 1, 0 }, a[3], b[3], nod, l;
    Move *mv;
    uint8_t *driven;
    int bone[NAMED], i, k, s;

    if (p->mesh != m) {
        pose_free(p);
        p->tried = 1;
        p->mesh = m;
        p->pos = malloc(sizeof(float) * 3 * (size_t)m->nvert);
        p->normal = malloc(sizeof(float) * 3 * (size_t)m->nvert);
        p->moves = malloc(sizeof(Move) * (size_t)(m->nbones + 1));
        p->ok = p->pos != NULL && p->normal != NULL && p->moves != NULL && m->skin_bone != NULL;
        for (i = 0; i < NAMED; i++) {
            p->ok = p->ok && bone_named(m, Name[i]) >= 0;
        }
        if (!p->ok) {
            fprintf(stderr, "remaster: the bear can't be posed: he stays the game's\n");
        }
    }
    if (!p->ok || n != 281) {
        return 0;
    }
    for (i = 0; i < NAMED; i++) {
        bone[i] = bone_named(m, Name[i]);
    }
    mv = p->moves;
    bear_mid(v, Back, 7, back);
    bear_mid(v, Nose, 3, nose);
    bear_mid(v, Shoulder[0], 2, shoulder[0]);
    bear_mid(v, Shoulder[1], 2, shoulder[1]);
    vsub(shoulder[1], shoulder[0], a);
    if (!lie(up, a, face)) {
        midentity(face);
    }
    /* his chest: as high as the game's shoulders, less how thick his are over their joints */
    pitch(Raised, turn);
    mmul(face, turn, trunk);
    for (i = 0; i < 3; i++) {
        chest[i] = (shoulder[0][i] + shoulder[1][i]) / 2;
        rest[i] = (m->bone_at[bone[ARM] * 3 + i] + m->bone_at[bone[ARM + 1] * 3 + i]) / 2;
    }
    chest[0] *= 0.5f;
    chest[1] -= 0.75f;
    move_set(&mv[bone[SPINE]], trunk, rest, chest);
    /* how far his head's lifted: the game's nose from the back of its head, which looks down a little at rest */
    vsub(nose, back, a);
    l = sqrtf(a[0] * a[0] + a[2] * a[2]);
    nod = atan2f(a[1], l > 1e-4f ? l : 1e-4f) + 0.25f;
    pitch(nod, turn);
    mmul(face, turn, head);
    pitch((nod + Raised) / 2, turn);
    mmul(face, turn, neck);
    move_point(&mv[bone[SPINE]], &m->bone_at[bone[NECK] * 3], to);
    move_set(&mv[bone[NECK]], neck, &m->bone_at[bone[NECK] * 3], to);
    move_point(&mv[bone[NECK]], &m->bone_at[bone[HEAD] * 3], to);
    move_set(&mv[bone[HEAD]], head, &m->bone_at[bone[HEAD] * 3], to);
    l = nod < 0 ? 0 : nod > 0.8f ? 1 : nod / 0.8f;
    pitch(-0.1f - 0.35f * l, turn);
    mmul(head, turn, jaw);
    move_point(&mv[bone[HEAD]], &m->bone_at[bone[JAW] * 3], to);
    move_set(&mv[bone[JAW]], jaw, &m->bone_at[bone[JAW] * 3], to);
    for (s = 0; s < 2; s++) {
        const float *top = &m->bone_at[bone[ARM + s] * 3], *elbow = &m->bone_at[bone[FORE + s] * 3], *paw = &m->bone_at[bone[PAW + s] * 3];
        float upper[3][3], fore[3][3], swung[3][3], root[3], bent[3], hint[3] = { s == 0 ? -1.0f : 1.0f, 0, -0.4f }, l1, l2;

        move_point(&mv[bone[SPINE]], top, root);
        bear_mid(v, Hand[s], 3, hand);
        vsub(elbow, top, a);
        l1 = sqrtf(vdot(a, a));
        vsub(paw, elbow, b);
        l2 = sqrtf(vdot(b, b));
        mapply(face, hint, hint);
        two_bone(root, hand, l1, l2, hint, bent);
        memcpy(upper, face, sizeof(upper));
        vsub(bent, root, b);
        if (vunit(a) && vunit(b)) {
            mapply(face, a, a);
            swing(a, b, swung);
            mmul(swung, face, upper);
        }
        move_set(&mv[bone[ARM + s]], upper, top, root);
        memcpy(fore, upper, sizeof(fore));
        vsub(paw, elbow, a);
        vsub(hand, bent, b);
        if (vunit(a) && vunit(b)) {
            mapply(upper, a, a);
            swing(a, b, swung);
            mmul(swung, upper, fore);
        }
        move_set(&mv[bone[FORE + s]], fore, elbow, bent);
        move_set(&mv[bone[PAW + s]], face, paw, hand);
    }
    driven = calloc((size_t)m->nbones, 1);
    if (driven == NULL) {
        return 0;
    }
    for (i = 0; i < NAMED; i++) {
        driven[bone[i]] = 1;
    }
    memset(mv[bone[HIND]].m, 0, sizeof(mv[0].m));
    memcpy(mv[bone[HIND]].t, InHatch, sizeof(mv[0].t));
    for (i = 0; i < m->nbones; i++) {
        if (!driven[i]) {
            k = m->bone_parent[i];
            mv[i] = mv[k < 0 || k == bone[HIND] || !(k == bone[SPINE] || i > bone[SPINE]) ? bone[HIND] : k];
        }
    }
    free(driven);
    skin(p, m, bone[SPINE]);
    return 1;
}

int remaster_pose_joints(int hero, int bank, float ends[][2][3]) {
    static const uint8_t Bones[][2] = { { J_HIPS, J_CHEST }, { J_CHEST, J_HEAD }, { J_CHEST, J_SHOULDER }, { J_CHEST, J_SHOULDER + 1 }, { J_SHOULDER, J_ELBOW },
                                        { J_SHOULDER + 1, J_ELBOW + 1 }, { J_ELBOW, J_HAND }, { J_ELBOW + 1, J_HAND + 1 }, { J_HIPS, J_FOOT }, { J_HIPS, J_FOOT + 1 } };
    int i, k, n = 0;

    for (i = 0; i < REMASTER_POSE_SLOTS; i++) {
        const Pose *p = &Poses[i];

        for (k = 0; n == 0 && p->ok && p->hero == hero && p->bank == bank && k < (int)SDL_arraysize(Bones); k++) {
            memcpy(ends[k][0], p->seen[Bones[k][0]], sizeof(ends[k][0]));
            memcpy(ends[k][1], p->seen[p->nset[Bones[k][1]] > 0 ? Bones[k][1] : Bones[k][0]], sizeof(ends[k][1]));
        }
        n = k > n ? k : n;
    }
    return n;
}

static float Facing[REMASTER_POSE_SLOTS];

void remaster_pose_facing(int slot, float facing) {
    if (slot >= 0 && slot < REMASTER_POSE_SLOTS) {
        Facing[slot] = facing;
    }
}

/* A limb's two bones turned. The first goes from where `base` has it to the way a1, turned about its own length so that the way the limb bends as it rests
   (its own second bone's way off its line, or where it rests straight the way told: forward for an elbow, back for a knee) is the way its second bone
   goes off from it now: an elbow's point and a kneecap face as the limb is bent, whichever way it's swung to get there. A limb that's straight now doesn't
   say, and is turned the least that takes it there; between the two by how bent it is, so nothing jumps as it straightens. The second bone then goes the
   least from the first to the way b1. rest_a, rest_b, a1, b1: units */
static void limb_turn(const float base[3][3], const float rest_a[3], const float rest_b[3], const float bends[3], const float a1[3], const float b1[3],
                      float first[3][3], float second[3][3]) {
    float a0[3], least[3][3], turn[3][3], bend0[3], bend1[3], h0[3], h1[3], hinge[3][3], d, bent;
    int i, k;

    mapply(base, rest_a, a0);
    swing(a0, a1, turn);
    mmul(turn, base, least);
    memcpy(first, least, sizeof(least));
    d = vdot(rest_b, rest_a);
    for (i = 0; i < 3; i++) {
        bend0[i] = rest_b[i] - rest_a[i] * d;
    }
    if (sqrtf(vdot(bend0, bend0)) < 0.2f) {
        d = vdot(bends, rest_a);
        for (i = 0; i < 3; i++) {
            bend0[i] = bends[i] - rest_a[i] * d;
        }
    }
    d = vdot(b1, a1);
    for (i = 0; i < 3; i++) {
        bend1[i] = b1[i] - a1[i] * d;
    }
    bent = sqrtf(vdot(bend1, bend1));
    if (vunit(bend0) && vunit(bend1)) {
        vcross(rest_a, bend0, h0);
        vcross(a1, bend1, h1);
        for (i = 0; i < 3; i++) {
            for (k = 0; k < 3; k++) {
                hinge[i][k] = a1[i] * rest_a[k] + bend1[i] * bend0[k] + h1[i] * h0[k];
            }
        }
        turn_between(least, hinge, eased(bent, 0.12f, 0.4f), first);
    }
    mapply(first, rest_b, a0);
    swing(a0, b1, turn);
    mmul(turn, first, second);
}

/* How far the lowest corner of a foot of the game's is over where it is as the model first moves, in the new model's units: what a foot is off the floor,
   whichever way it's tipped (its corners' middle rises as it tips, and as its skin stretches) */
static float foot_lift(const Pose *p, int s, const SVECTOR *v) {
    float low = -1e9f, was = -1e9f;
    int k;

    if (p->rest == NULL || p->nset[J_FOOT + s] == 0) {
        return 0;
    }
    for (k = 0; k < p->nset[J_FOOT + s]; k++) {
        const int c = p->set[J_FOOT + s][k];

        low = fmaxf(low, (float)v[c].vy);
        was = fmaxf(was, p->rest[c].y);
    }
    return (was - low) / p->k;
}

/* An arm of its put: from the shoulder at root by the elbow at bent to the wrist, and the hand turned so (or, loose, in line with its forearm) */
static void arm_put(const Pose *p, const RemasterMesh *m, Move *mv, int s, const float trunk[3][3], const float root[3], const float bent[3], const float wrist[3],
                    float held[3][3], float loose) {
    const float *shoulder = &m->bone_at[p->bone[B_UPPER + s] * 3], *elbow = &m->bone_at[p->bone[B_FORE + s] * 3], *hand = &m->bone_at[p->bone[B_HAND + s] * 3];
    float upper[3][3], fore[3][3], turn[3][3], a[3], b[3], at[3];

    memcpy(upper, trunk, sizeof(upper));
    vsub(elbow, shoulder, a);
    vsub(bent, root, b);
    if (vunit(a) && vunit(b)) {
        mapply(trunk, a, a);
        swing(a, b, turn);
        mmul(turn, trunk, upper);
    }
    move_set(&mv[p->bone[B_UPPER + s]], upper, shoulder, root);
    memcpy(fore, upper, sizeof(fore));
    vsub(hand, elbow, a);
    vsub(wrist, bent, b);
    if (vunit(a) && vunit(b)) {
        mapply(upper, a, a);
        swing(a, b, turn);
        mmul(turn, upper, fore);
    }
    move_set(&mv[p->bone[B_FORE + s]], fore, elbow, bent);
    memcpy(at, wrist, sizeof(at));
    turn_between(held, fore, loose, held);
    move_set(&mv[p->bone[B_HAND + s]], held, hand, at);
}

static int pose_hero(int slot, int hero, int bank, const RemasterMesh *m, const SVECTOR *v, int n, RemasterPosed *out) {
    Pose *p;
    float now[JOINTS][3], trunk[3][3], hips[3][3], legs[3][3], was[3][3], is[3][3], yaw[3][3], head[3][3], a[3], b[3], up[3], across[3], to[3], l;
    float hips_at[3], head_at[3], lift[2] = { 0, 0 };
    const float *pelvis;
    const Move *chest;
    uint8_t *driven;
    Move *mv;
    float tailed[3][3];
    int j, k, i, s, standin = 0;
    float seconds = (float)((double)(platform_vblanks() % 21600000) / 60.0);
    RemasterEyes eyes;
    Moved held_at;
    RemasterSprings springs;
    float plate[2][3]; /* the tops of its boots' springs, which its soles are on */

    memset(&eyes, 0, sizeof(eyes));
    if (slot < 0 || slot >= REMASTER_POSE_SLOTS || m == NULL || v == NULL || n <= 0) {
        return 0;
    }
    p = &Poses[slot];
    if (hero == REMASTER_BEAR) {
        if (!pose_bear(p, m, v, n)) {
            return 0;
        }
        out->pos = p->pos;
        out->normal = p->normal;
        out->k = BEAR_K;
        out->mx = out->mz = out->my = out->foot = 0;
        return 1;
    }
    if (!p->tried || p->hero != hero || p->mesh != m || p->bank != bank) {
        pose_setup(p, hero, bank, m, n);
    } else if (p->corners != n) {
        /* another model of the same hero's (one it rides, a piece of it): its pose is kept for the one it's for, and a model
           it can't be posed from is tried once */
        if (p->ok && hero == 1 && n == 376 && p->ride == NULL && p->rest != NULL) {
            /* Crash's spin: the game draws a whirl of him, the same from every side. He stands in for it, his arms out, turning (below) */
            standin = 1;
        } else if (p->ok && p->posed) {
            /* (a model there's no telling a pose from: as it last was) */
            out->pos = p->pos;
            out->normal = p->normal;
            out->k = p->k;
            out->mx = p->mx;
            out->mz = p->mz;
            out->my = p->my;
            out->foot = p->foot;
            return 2;
        }
        if (p->ok && !standin) {
            return 0;
        }
        for (k = 0; !standin && k < p->nfailed; k++) {
            if (p->failed[k] == n) {
                return 0;
            }
        }
        if (!standin && p->nfailed >= (int)SDL_arraysize(p->failed)) {
            return 0;
        }
        if (!standin) {
            int failed[8], nfailed = p->nfailed;

            memcpy(failed, p->failed, sizeof(failed));
            failed[nfailed++] = p->corners;
            pose_setup(p, hero, bank, m, n);
            memcpy(p->failed, failed, sizeof(failed));
            p->nfailed = nfailed;
        }
    }
    if (!p->ok) {
        return 0;
    }
    mv = p->moves;
    memset(&springs, 0, sizeof(springs));
    if (!standin && (p->hold[0].on || p->hold[1].on || p->carries || (p->ride != NULL && p->ride->kind == KIND_POGO && p->ride->nprop > 0))) {
        remaster_ride_moved(p->ride, v, &held_at);
        remaster_ride_springs(p->ride, v, &held_at, &springs);
    }
    /* where the game's hero's joints are now */
    for (j = 0; j < JOINTS; j++) {
        float g[3] = { 0, 0, 0 };

        if (p->nset[j] == 0 || standin) {
            continue;
        }
        for (k = 0; k < p->nset[j]; k++) {
            const SVECTOR *c = &v[p->set[j][k]];

            g[0] += (float)c->vx, g[1] += (float)c->vy, g[2] += (float)c->vz;
        }
        g[0] /= (float)p->nset[j], g[1] /= (float)p->nset[j], g[2] /= (float)p->nset[j];
        memcpy(p->seen[j], g, sizeof(g));
        to_new(p, g, now[j]);
    }
    if (standin) {
        /* (as it stands, its arms straight out, turned round and round) */
        const float turn = seconds * 6.2831853f * 2.5f, cs = cosf(turn), sn = sinf(turn);

        memcpy(now, p->ref, sizeof(now));
        for (s = 0; s < 2; s++) {
            float upper[3], fore[3];

            vsub(p->ref[J_ELBOW + s], p->ref[J_SHOULDER + s], upper);
            vsub(p->ref[J_HAND + s], p->ref[J_ELBOW + s], fore);
            now[J_ELBOW + s][0] = now[J_SHOULDER + s][0] + (s == 0 ? -1.0f : 1.0f) * sqrtf(vdot(upper, upper));
            now[J_ELBOW + s][1] = now[J_SHOULDER + s][1];
            now[J_ELBOW + s][2] = now[J_SHOULDER + s][2];
            now[J_HAND + s][0] = now[J_ELBOW + s][0] + (s == 0 ? -1.0f : 1.0f) * sqrtf(vdot(fore, fore));
            now[J_HAND + s][1] = now[J_ELBOW + s][1];
            now[J_HAND + s][2] = now[J_ELBOW + s][2];
        }
        for (j = 0; j < JOINTS; j++) {
            const float x = now[j][0] - p->ref[J_HIPS][0], z = now[j][2] - p->ref[J_HIPS][2];

            now[j][0] = p->ref[J_HIPS][0] + x * cs + z * sn;
            now[j][2] = p->ref[J_HIPS][2] - x * sn + z * cs;
        }
    }
    /* the trunk: turned as the game's has since it first moved, its hips on the game's (as high as its own legs make them) */
    vsub(p->ref[J_CHEST], p->ref[J_HIPS], up);
    vsub(p->ref[J_SHOULDER + 1], p->ref[J_SHOULDER], across);
    midentity(trunk);
    if (lie(up, across, was)) {
        vsub(now[J_CHEST], now[J_HIPS], up);
        vsub(now[J_SHOULDER + 1], now[J_SHOULDER], across);
        if (lie(up, across, is)) {
            float back[3][3];

            for (i = 0; i < 3; i++) {
                for (k = 0; k < 3; k++) {
                    back[i][k] = was[k][i];
                }
            }
            mmul(is, back, trunk);
        }
    }
    memcpy(hips, trunk, sizeof(hips));
    if (!standin && p->nspine > 0) {
        /* in two parts, where the game's corners tell each one's turn (trunk_parts): its chest's, and its hips', which are put where those corners have
           them. Its spine bends from the one to the other */
        float fitted[3][3], whole[3][3], sure;
        Moved fit;

        memcpy(whole, trunk, sizeof(whole));
        sure = p->npart[1] > 0 ? part_fit(p, p->part[1], p->npart[1], v, fitted, NULL, 1) : 0;
        if (sure > 0) {
            turn_between(whole, fitted, sure, trunk);
        }
        sure = p->npart[0] > 0 ? part_fit(p, p->part[0], p->npart[0], v, fitted, &fit, 1) : 0;
        if (sure > 0) {
            const V3 rest = { p->hips_at[0], p->hips_at[1], p->hips_at[2] }, at = hm_moved(&fit, rest);
            const float g[3] = { at.x, at.y, at.z };
            float there[3];

            turn_between(whole, fitted, sure, hips);
            to_new(p, g, there);
            for (i = 0; i < 3; i++) {
                now[J_HIPS][i] += sure * (there[i] - now[J_HIPS][i]);
            }
        } else {
            memcpy(hips, trunk, sizeof(hips));
        }
    }
    if (p->ride != NULL && p->ride->kind == KIND_SPLASH) {
        /* (flat out behind a fish, a back that's hunched as it stands would have its head down in it: a little up from it) */
        float upright[3][3], flat[3][3];

        midentity(upright);
        memcpy(flat, trunk, sizeof(flat));
        turn_between(upright, flat, 1 - 0.22f * (1 - eased(turn_angle(upright, flat), 1.9f, 2.7f)), trunk);
        memcpy(flat, hips, sizeof(flat));
        turn_between(upright, flat, 1 - 0.22f * (1 - eased(turn_angle(upright, flat), 1.9f, 2.7f)), hips);
    }
    pelvis = &m->bone_at[p->bone[B_PELVIS] * 3];
    to[0] = now[J_HIPS][0];
    to[1] = now[J_HIPS][1];
    to[2] = now[J_HIPS][2];
    if (!p->rides && !p->legless) {
        /* (off the ground by as much as its lower foot is: only what's over that is by its legs) */
        float up_;

        for (s = 0; s < 2 && !standin; s++) {
            lift[s] = fmaxf(foot_lift(p, s, v), 0);
        }
        up_ = fminf(lift[0], lift[1]);
        up_ = up_ > now[J_HIPS][1] - p->my ? 0 : up_;
        {
            /* (and no more than a leg of it: past that it's in the air) */
            const float reach = p->ref[J_HIPS][1] - p->my, over_ = now[J_HIPS][1] - p->my - up_;

            to[1] = p->my + up_ + p->rise * fminf(over_, reach) + fmaxf(over_ - reach, 0);
        }
    } else if (springs.kind == 2) {
        /* (on its boots' springs: no higher than its own legs reach from there) */
        float down = 0;

        for (s = 0; s < 2; s++) {
            const float *hip = &m->bone_at[p->bone[B_THIGH + s] * 3], *knee = &m->bone_at[p->bone[B_CALF + s] * 3], *ankle = &m->bone_at[p->bone[B_FOOT + s] * 3];
            float g[3] = { springs.top[s].x, springs.top[s].y - 14, springs.top[s].z }, at[3], reach;

            to_new(p, g, plate[s]);
            vsub(knee, hip, a);
            vsub(ankle, knee, b);
            reach = 0.97f * (sqrtf(vdot(a, a)) + sqrtf(vdot(b, b)));
            vsub(hip, pelvis, at);
            mapply(hips, at, at);
            at[0] += to[0] - plate[s][0], at[1] += to[1] - plate[s][1] - (ankle[1] - m->min[1]), at[2] += to[2] - plate[s][2];
            reach = reach * reach - at[0] * at[0] - at[2] * at[2];
            down = fmaxf(down, at[1] - (reach > 0 ? sqrtf(reach) : 0));
        }
        to[1] -= down;
    } else if (p->seated) {
        /* (stretched up out of its cart: its chest's where the game's is, not its hips) */
        float was_[3], is_[3], w;

        vsub(p->ref[J_CHEST], p->ref[J_HIPS], was_);
        vsub(now[J_CHEST], now[J_HIPS], is_);
        w = eased(sqrtf(vdot(is_, is_)) / fmaxf(sqrtf(vdot(was_, was_)), 1e-4f), 1.15f, 1.6f);
        mapply(trunk, was_, was_);
        for (i = 0; i < 3; i++) {
            to[i] += w * (is_[i] - was_[i]);
        }
    }
    /* every bone goes with the one it hangs from, but those turned here (driven), which are before what hangs from them */
    driven = calloc((size_t)m->nbones, 1);
    if (driven == NULL) {
        return 0;
    }
    move_set(&mv[p->bone[B_PELVIS]], hips, pelvis, to);
    driven[p->bone[B_PELVIS]] = 1;
    for (i = 0; i < m->nbones; i++) {
        /* (the skeleton's root, which the hips and the spine both hang from; and any of a spine that isn't a row of bones: the trunk) */
        if (m->bone_parent[i] < 0 || SDL_strcasecmp(m->bone_name[i], "Bone_Root") == 0 || (p->nspine == 0 && SDL_strncasecmp(m->bone_name[i], "Bone_Spine", 10) == 0)) {
            mv[i] = mv[p->bone[B_PELVIS]];
            driven[i] = 1;
        }
    }
    /* its spine: each bone a step further from its hips' turn to its chest's, on the one below */
    chest = &mv[p->bone[B_PELVIS]];
    for (i = 0; i < p->nspine; i++) {
        const float *rest = &m->bone_at[p->spine[i] * 3];
        float bent[3][3], at[3];

        turn_between(hips, trunk, (float)(i + 1) / (float)p->nspine, bent);
        move_point(chest, rest, at);
        move_set(&mv[p->spine[i]], bent, rest, at);
        driven[p->spine[i]] = 1;
        chest = &mv[p->spine[i]];
    }
    if (!p->rides && !p->legless && p->ntrunk > 0) {
        /* down on the ground: a body bigger than the game's is over it, not in it */
        float low = 1e9f, at[3];

        for (i = 0; i < p->ntrunk; i++) {
            const int with = m->skin_bone[p->trunk[i] * 4];

            move_point(&mv[driven[with] ? with : p->bone[B_PELVIS]], &m->pos[p->trunk[i] * 3], at);
            low = fminf(low, at[1]);
        }
        if (low < p->ground) {
            to[1] += p->ground - low;
            for (i = 0; i < m->nbones; i++) {
                mv[i].t[1] += driven[i] ? p->ground - low : 0;
            }
        }
    }
    memcpy(hips_at, to, sizeof(hips_at));
    /* which way it faces, on the floor: its feet's way, and its knees'. The turn about the way up that's nearest its hips' own, which is there however
       they lie (the way its front points on the floor isn't, for one flat on its back, and turns half round as it goes over) */
    {
        const float sn = hips[0][2] - hips[2][0], cs = hips[0][0] + hips[2][2];

        l = sqrtf(sn * sn + cs * cs);
        midentity(yaw);
        if (l > 1e-4f) {
            yaw[0][0] = cs / l, yaw[0][2] = sn / l;
            yaw[2][0] = -sn / l, yaw[2][2] = cs / l;
        }
        /* its legs hang from that while it's upright, so they don't lean as it does; and from its hips as they lie once it's down or over, so its
           knees bend to its front and not along the floor */
        turn_between(yaw, hips, eased(1 - hips[1][1], 0.45f, 1.1f), legs);
    }
    /* the head: leant as the game's is from its chest */
    {
        const float *rest = &m->bone_at[p->bone[B_NECK] * 3];
        float lean[3][3];

        memcpy(head, trunk, sizeof(head));
        vsub(p->ref[J_HEAD], p->ref[J_CHEST], a);
        vsub(now[J_HEAD], now[J_CHEST], b);
        if (vunit(a) && vunit(b)) {
            mapply(trunk, a, a);
            swing(a, b, lean);
            mmul(lean, trunk, head);
        }
        l = p->nskull > 0 && !standin ? part_turn(p, p->skull, p->nskull, v, lean) : 0;
        if (l > 0) {
            /* its own turn: a nod, a look aside; no further from the trunk's than a neck goes (further back for one flat out behind a fish, who looks ahead) */
            const float far = turn_angle(trunk, lean), most = p->ride != NULL && p->ride->kind == KIND_SPLASH ? 1.6f : 1.4f;

            turn_between(trunk, lean, far > most ? most / far : 1, lean);
            turn_between(head, lean, l, head);
        }
        move_point(chest, rest, to);
        move_set(&mv[p->bone[B_NECK]], head, rest, to);
        driven[p->bone[B_NECK]] = 1;
        move_point(&mv[p->bone[B_NECK]], p->ref[J_HEAD], head_at);
        /* its eyes go ahead of its head: the way that's turning, eased */
        {
            float side = atan2f(sinf(atan2f(head[0][2], head[2][2]) + Facing[slot]), cosf(atan2f(head[0][2], head[2][2]) + Facing[slot])), by = side - p->side, t = seconds - p->shown;

            by = by > 3.14159265f ? by - 6.2831853f : by < -3.14159265f ? by + 6.2831853f : by;
            if (t > 0 && t < 0.5f) {
                by = by / t / 3;
                by = by < -1 ? -1 : by > 1 ? 1 : by;
                p->turning += (by - p->turning) * (t * 8 < 1 ? t * 8 : 1);
            } else if (t != 0) {
                p->turning = 0;
            }
            p->side = side;
            remaster_eyes_at(hero, slot, seconds, p->turning, 0, &eyes);
        }
    }
    for (s = 0; s < 2; s++) {
        const float *shoulder = &m->bone_at[p->bone[B_UPPER + s] * 3], *elbow = &m->bone_at[p->bone[B_FORE + s] * 3];
        const float *hand = &m->bone_at[p->bone[B_HAND + s] * 3], *hip = &m->bone_at[p->bone[B_THIGH + s] * 3];
        const float *knee = &m->bone_at[p->bone[B_CALF + s] * 3], *ankle = &m->bone_at[p->bone[B_FOOT + s] * 3];
        const float *toe = &m->bone_at[p->bone[B_TOE + s] * 3];
        float upper[3][3], fore[3][3], thigh[3][3], calf[3][3], turn[3][3], sole[3][3], at[3], bent[3], foot[3], front[3] = { 0, 0, 1 }, l1, l2;

        p->grasp[s] = p->hold[s].on ? 1.0f : 0.0f;
        if (p->carries) {
            /* a mallet or a keg: its hand's on it, as much as the game's is, and else its arm goes the game's way */
            float root[3], wrist[3], easy[3], held[3][3], u1[3], u2[3], la, lb, much;

            move_point(chest, shoulder, root);
            vsub(elbow, shoulder, a);
            la = sqrtf(vdot(a, a));
            vsub(hand, elbow, b);
            lb = sqrtf(vdot(b, b));
            vsub(now[J_ELBOW + s], now[J_SHOULDER + s], u1);
            vsub(now[J_HAND + s], now[J_ELBOW + s], u2);
            hold_hint(s, easy);
            mapply(trunk, easy, easy);
            if (vunit(u1) && vunit(u2)) {
                for (i = 0; i < 3; i++) {
                    easy[i] = easy[i] * 0.35f + u1[i];
                }
                much = carry_solve(p, m, s, &held_at, now, root, easy, held, wrist, bent);
                p->grasp[s] = much;
                if (much > 0) {
                    if (much < 1) {
                        for (i = 0; i < 3; i++) {
                            wrist[i] += (1 - much) * (root[i] + u1[i] * la + u2[i] * lb - wrist[i]);
                            easy[i] += (1 - much) * (u1[i] * la - easy[i]);
                        }
                        two_bone(root, wrist, la, lb, easy, bent);
                    }
                    arm_put(p, m, mv, s, trunk, root, bent, wrist, held, 1 - much);
                    driven[p->bone[B_UPPER + s]] = driven[p->bone[B_FORE + s]] = driven[p->bone[B_HAND + s]] = 1;
                    goto leg;
                }
            }
        }
        if (p->rides && !p->free_hands) {
            /* what it holds is where the game's hero's hand is: its hand's put there, its elbow bent the game's way */
            float root[3], wrist[3], hint[3], along[3], la, lb, t;

            float palm[3], held[3][3];
            const float *const joint = hand;
            const int over = p->hold[s].on;
            float loose = 0;

            /* (its palm's put there, not its wrist: a bone of its own, or most of the way to its middle finger) */
            for (i = 0; i < m->nbones; i++) {
                if (m->bone_parent[i] == p->bone[B_HAND + s] && finger(m, i) == 2) {
                    palm[0] = hand[0] * 0.35f + m->bone_at[i * 3] * 0.65f;
                    palm[1] = hand[1] * 0.35f + m->bone_at[i * 3 + 1] * 0.65f;
                    palm[2] = hand[2] * 0.35f + m->bone_at[i * 3 + 2] * 0.65f;
                    hand = palm;
                    break;
                }
            }
            for (i = 0; i < m->nbones; i++) {
                if (m->bone_parent[i] == p->bone[B_HAND + s] && strstr(m->bone_name[i], "_HandAttach") != NULL) {
                    hand = &m->bone_at[i * 3];
                }
            }

            move_point(chest, shoulder, root);
            memcpy(wrist, now[J_HAND + s], sizeof(wrist));
            if (over) {
                V3 q = { p->hold[s].at[0], p->hold[s].at[1], p->hold[s].at[2] }, w = { p->hold[s].way[0], p->hold[s].way[1], p->hold[s].way[2] };
                float g[3], bar[3], way[3], easy[3];

                q = remaster_steered(slot, q, 0);
                w = remaster_steered(slot, w, 1);
                q = hm_moved(&held_at, q);
                w = hm_turned(&held_at, w);
                g[0] = q.x, g[1] = q.y, g[2] = q.z;
                to_new(p, g, bar);
                way[0] = w.x, way[1] = -w.y, way[2] = -w.z;
                hold_hint(s, easy);
                mapply(trunk, easy, easy);
                hold_solve(p, m, s, root, bar, way, 0, easy, held, wrist, bent);
                loose = let_go(p, s, &held_at, now);
                if (loose > 0) {
                    /* it's let go (to wave, to cheer): the hand's off to where the game's arm points */
                    float go[3], u1[3], u2[3];

                    vsub(elbow, shoulder, a);
                    la = sqrtf(vdot(a, a));
                    vsub(joint, elbow, b);
                    lb = sqrtf(vdot(b, b));
                    vsub(now[J_ELBOW + s], now[J_SHOULDER + s], u1);
                    vsub(now[J_HAND + s], now[J_ELBOW + s], u2);
                    if (vunit(u1) && vunit(u2)) {
                        for (i = 0; i < 3; i++) {
                            go[i] = root[i] + u1[i] * la + u2[i] * lb;
                            wrist[i] += loose * (go[i] - wrist[i]);
                            easy[i] = easy[i] * (1 - loose) * la + u1[i] * la * loose;
                        }
                        two_bone(root, wrist, la, lb, easy, bent);
                    }
                }
                hand = joint;
                vsub(hand, elbow, b);
                lb = sqrtf(vdot(b, b));
                vsub(elbow, shoulder, a);
                la = sqrtf(vdot(a, a));
                goto placed;
            }
            vsub(elbow, shoulder, a);
            la = sqrtf(vdot(a, a));
            vsub(hand, elbow, b);
            lb = sqrtf(vdot(b, b));
            vsub(wrist, root, along);
            vsub(now[J_ELBOW + s], now[J_SHOULDER + s], hint);
            if (vunit(along)) {
                t = vdot(hint, along);
                hint[0] -= along[0] * t, hint[1] -= along[1] * t, hint[2] -= along[2] * t;
            }
            if (sqrtf(vdot(hint, hint)) < 0.1f * la) {
                hint[0] = s == 0 ? -0.6f : 0.6f, hint[1] = -0.6f, hint[2] = -0.5f;
                mapply(trunk, hint, hint);
            }
            two_bone(root, wrist, la, lb, hint, bent);
        placed:
            memcpy(upper, trunk, sizeof(upper));
            vsub(bent, root, b);
            if (vunit(a) && vunit(b)) {
                mapply(trunk, a, a);
                swing(a, b, turn);
                mmul(turn, trunk, upper);
            }
            move_set(&mv[p->bone[B_UPPER + s]], upper, shoulder, root);
            driven[p->bone[B_UPPER + s]] = 1;
            memcpy(fore, upper, sizeof(fore));
            vsub(hand, elbow, a);
            vsub(wrist, bent, b);
            if (vunit(a) && vunit(b)) {
                mapply(upper, a, a);
                swing(a, b, turn);
                mmul(turn, upper, fore);
            }
            move_set(&mv[p->bone[B_FORE + s]], fore, elbow, bent);
            driven[p->bone[B_FORE + s]] = 1;
            if (over) {
                move_point(&mv[p->bone[B_FORE + s]], joint, wrist);
                turn_between(held, fore, loose, held);
                move_set(&mv[p->bone[B_HAND + s]], held, joint, wrist);
                driven[p->bone[B_HAND + s]] = 1;
            }
            goto leg;
        }
        /* an arm: from where the chest has its shoulder, by an elbow, to where its hand goes. That's between two places. One is where the game's two bones
           point, each as long as its own: an arm held out, up or at something is as straight as the game's, however long it is. The other is where the
           game's hand is from the nearest of its body (its hips, its chest, its head, its own shoulder), as far from that as the game's: a hand on its
           hip, on its head or at its chin is there, the elbow bent as much as an arm of its length needs. Which, by how near its body the game's hand is
           and how bent the game's arm */
        {
            float root[3], wrist[3], u1[3], u2[3], hint[3], line[3], ways[3], at[3], palm[3], la, lb, ga, gb, t, near_ = 1e9f, with = 0, low;
            const float out_[3] = { s == 0 ? -0.6f : 0.6f, -0.6f, -0.5f }, bends[3] = { 0, 0, 1 };
            int go;

            /* (its hand: the middle of it, as the game's is the middle of a fist, not its wrist, which a big hand hangs a long way under) */
            memcpy(palm, hand, sizeof(palm));
            for (i = 0; i < m->nbones; i++) {
                if (m->bone_parent[i] == p->bone[B_HAND + s] && finger(m, i) == 2) {
                    for (k = 0; k < 3; k++) {
                        palm[k] = hand[k] + 0.7f * (m->bone_at[i * 3 + k] - hand[k]);
                    }
                }
            }
            move_point(chest, shoulder, root);
            vsub(elbow, shoulder, a);
            la = sqrtf(vdot(a, a));
            vsub(palm, elbow, b);
            lb = sqrtf(vdot(b, b));
            vsub(now[J_ELBOW + s], now[J_SHOULDER + s], u1);
            vsub(now[J_HAND + s], now[J_ELBOW + s], u2);
            ga = sqrtf(vdot(u1, u1));
            gb = sqrtf(vdot(u2, u2));
            if (!vunit(a) || !vunit(b) || !vunit(u1) || !vunit(u2)) {
                goto leg;
            }
            for (i = 0; i < 3; i++) {
                wrist[i] = root[i] + u1[i] * la + u2[i] * lb;
            }
            if (p->rest != NULL) {
                const float *game[4] = { now[J_HIPS], now[J_CHEST], now[J_HEAD], now[J_SHOULDER + s] }, *ours[4] = { hips_at, at, head_at, root };
                float there[3] = { 0, 0, 0 }, wide, bigger, longer = (la + lb) / (ga + gb);

                move_point(chest, p->ref[J_CHEST], at);
                vsub(now[J_SHOULDER + 1], now[J_SHOULDER], line);
                wide = sqrtf(vdot(line, line)) / 2;
                /* (as far from it as the game's, for a body as big as the game's: one that's broader, with a bigger head and hands, has its hand that much
                   further off, and from its own shoulder as much further as its arm's longer) */
                vsub(&m->bone_at[p->bone[B_UPPER + 1] * 3], &m->bone_at[p->bone[B_UPPER] * 3], line);
                bigger = wide > 1e-6f ? sqrtf(vdot(line, line)) / 2 / wide : 1;
                bigger = bigger < 1 ? 1 : bigger > 1.6f ? 1.6f : bigger;
                for (k = 0; k < 4; k++) {
                    const float scale = k < 3 ? bigger : longer;
                    float far, share;

                    vsub(now[J_HAND + s], game[k], line);
                    far = sqrtf(vdot(line, line));
                    share = 1 / (far * far + 0.01f * (ga + gb) * (ga + gb));
                    for (i = 0; i < 3; i++) {
                        there[i] += share * (ours[k][i] + line[i] * scale);
                    }
                    with += share;
                    /* (how near its body: from its skin, not its middle, and its own shoulder is no part of that) */
                    near_ = k < 3 ? fminf(near_, fmaxf(far - wide, 0)) : near_;
                }
                /* (and only a bent arm's hand is put by its body: a straight one's is where the arm points, raised or held out, however near) */
                vsub(now[J_HAND + s], now[J_SHOULDER + s], line);
                t = (1 - eased(near_ / (ga + gb), 0.25f, 0.55f)) * (1 - eased(sqrtf(vdot(line, line)) / (ga + gb), 0.8f, 0.96f));
                for (i = 0; i < 3; i++) {
                    wrist[i] += t * (there[i] / with - wrist[i]);
                }
            }
            /* its elbow bends the way the game's is off the line of its arm; out, down and back if that's straight */
            vsub(now[J_HAND + s], now[J_SHOULDER + s], line);
            vsub(now[J_ELBOW + s], now[J_SHOULDER + s], hint);
            if (vunit(line)) {
                t = vdot(hint, line);
                hint[0] -= line[0] * t, hint[1] -= line[1] * t, hint[2] -= line[2] * t;
            }
            mapply(trunk, out_, ways);
            for (i = 0; i < 3; i++) {
                hint[i] = hint[i] / ga + ways[i] * 0.12f;
            }
            /* no hand in the ground, nor its fingers as far as they hang under it: the elbow bends for it */
            for (go = 0; go < 2; go++) {
                float upper[3][3], fore[3][3], reach[3], x1[3], x2[3];

                memcpy(reach, wrist, sizeof(reach));
                two_bone(root, reach, la, lb, hint, bent);
                vsub(bent, root, x1);
                vsub(reach, bent, x2);
                if (!vunit(x1) || !vunit(x2)) {
                    break;
                }
                limb_turn(trunk, a, b, bends, x1, x2, upper, fore);
                move_set(&mv[p->bone[B_UPPER + s]], upper, shoulder, root);
                move_set(&mv[p->bone[B_FORE + s]], fore, elbow, bent);
                driven[p->bone[B_UPPER + s]] = driven[p->bone[B_FORE + s]] = 1;
                low = 0.01f * (m->max[1] - m->min[1]);
                for (i = 0; i < m->nbones; i++) {
                    if (finger(m, i) && under(m, i, p->bone[B_HAND + s])) {
                        float hangs[3];

                        vsub(&m->bone_at[i * 3], palm, hangs);
                        mapply(fore, hangs, hangs);
                        low = fmaxf(low, -hangs[1] * 1.1f);
                    }
                }
                low += p->ground;
                if (reach[1] >= low || p->legless) {
                    break;
                }
                wrist[1] = low;
            }
        }
    leg:
        if (p->legless && !p->seated) {
            continue;
        }
        /* a leg: from where its hips have its hip to the game's foot's place, which is its toes' (as high off the floor as
           they rest, and as much more as the game's foot is off its own) */
        {
            const float (*base)[3] = p->seated ? yaw : legs;
            const float back[3] = { 0, 0, -1 };
            float x1[3], x2[3], ra[3], rb[3];

            move_point(&mv[p->bone[B_PELVIS]], hip, at);
            memcpy(sole, base, sizeof(sole));
            l = p->seated || standin ? 0 : part_turn(p, p->set[J_FOOT + s], p->nset[J_FOOT + s], v, turn);
            if (l > 0) {
                /* the foot as the game's is turned, but flat where that's nearly so */
                turn_between(base, turn, l * eased(turn_angle(base, turn), 0.15f, 0.5f), sole);
            }
            vsub(ankle, toe, a);
            mapply(sole, a, a);
            foot[0] = now[J_FOOT + s][0] + a[0];
            foot[1] = toe[1] + lift[s] + a[1];
            foot[2] = now[J_FOOT + s][2] + a[2];
            if (p->rides) {
                /* (its ankle, or its shoe on a peg, where the game's is) */
                memcpy(foot, now[J_FOOT + s], sizeof(foot));
                foot[1] += p->peg[s] ? a[1] * 0.5f : 0;
                if (springs.kind == 2) {
                    float sole_[3] = { (ankle[0] - toe[0]) * 0.5f, ankle[1] - m->min[1], (ankle[2] - toe[2]) * 0.5f };

                    mapply(sole, sole_, sole_);
                    foot[0] = plate[s][0] + sole_[0], foot[1] = plate[s][1] + sole_[1], foot[2] = plate[s][2] + sole_[2];
                }
            } else {
                /* neither its toes nor its heel in the ground */
                const float ends[2][3] = { { toe[0] * 1.5f - ankle[0] * 0.5f - ankle[0], m->min[1] - ankle[1], toe[2] * 1.5f - ankle[2] * 0.5f - ankle[2] },
                                           { 0, m->min[1] - ankle[1], (ankle[2] - toe[2]) * 0.4f } };
                float end[3], low = 0;

                for (i = 0; i < 2; i++) {
                    mapply(sole, ends[i], end);
                    low = fminf(low, end[1]);
                }
                foot[1] = fmaxf(foot[1], p->ground - low);
            }
            vsub(knee, hip, ra);
            l1 = sqrtf(vdot(ra, ra));
            vsub(ankle, knee, rb);
            l2 = sqrtf(vdot(rb, rb));
            if (p->seated) {
                float down = p->cockpit - (pelvis[1] - hip[1]) - (ankle[1] - m->min[1]), out_ = (hip[0] < pelvis[0] ? -1.0f : 1.0f) * 0.75f * l1, ahead = 0.62f * (l1 + l2);

                down = down < 0.1f * l2 ? 0.1f * l2 : down > 0.75f * l2 ? 0.75f * l2 : down;
                a[0] = out_, a[1] = -down, a[2] = ahead;
                mapply(yaw, a, a);
                foot[0] = at[0] + a[0], foot[1] = at[1] + a[1], foot[2] = at[2] + a[2];
                front[0] = out_ / l1 * 2.4f, front[1] = 0.45f, front[2] = 0.2f;
            }
            /* its knee bends the way the game's is from the line of its leg, or forward (up, for a leg held out ahead) */
            mapply(base, front, front);
            if (!p->seated) {
                float rest_[3], line[3];

                vsub(ankle, hip, rest_);
                mapply(base, rest_, rest_);
                vsub(foot, at, line);
                if (vunit(rest_) && vunit(line)) {
                    swing(rest_, line, turn);
                    mapply(turn, front, front);
                }
            }
            if (p->nset[J_KNEE + s] > 0 && p->nset[J_HIP + s] > 0) {
                float line[3], out_[3], t;

                vsub(now[J_FOOT + s], now[J_HIP + s], line);
                vsub(now[J_KNEE + s], now[J_HIP + s], out_);
                if (vunit(line)) {
                    t = vdot(out_, line);
                    out_[0] -= line[0] * t, out_[1] -= line[1] * t, out_[2] -= line[2] * t;
                    /* (the further the knee's off the line, the more it says which way: a straight leg's is no more than its model's shape) */
                    t = eased(sqrtf(vdot(out_, out_)) / l1, 0.06f, 0.2f);
                    if (vunit(out_)) {
                        front[0] = front[0] * (1 - 0.65f * t) + out_[0] * t, front[1] = front[1] * (1 - 0.65f * t) + out_[1] * t;
                        front[2] = front[2] * (1 - 0.65f * t) + out_[2] * t;
                    }
                }
            }
            two_bone(at, foot, l1, l2, front, bent);
            memcpy(thigh, base, sizeof(thigh));
            memcpy(calf, base, sizeof(calf));
            vsub(bent, at, x1);
            vsub(foot, bent, x2);
            if (vunit(ra) && vunit(rb) && vunit(x1) && vunit(x2)) {
                limb_turn(base, ra, rb, back, x1, x2, thigh, calf);
            }
            move_set(&mv[p->bone[B_THIGH + s]], thigh, hip, at);
            driven[p->bone[B_THIGH + s]] = 1;
            move_set(&mv[p->bone[B_CALF + s]], calf, knee, bent);
            driven[p->bone[B_CALF + s]] = 1;
            move_set(&mv[p->bone[B_FOOT + s]], sole, ankle, foot);
            driven[p->bone[B_FOOT + s]] = 1;
        }
    }
    /* its tail's turn: the game's own tail's, where it has one whose corners tell it; else its hips' */
    memcpy(tailed, hips, sizeof(tailed));
    if (!standin && p->npart[2] > 0) {
        float fitted[3][3];

        l = part_fit(p, p->part[2], p->npart[2], v, fitted, NULL, 1);
        if (l > 0) {
            turn_between(hips, fitted, l, tailed);
        }
    }
    for (i = 0; i < m->nbones; i++) {
        if (p->legless && !driven[i] && (!p->seated || SDL_strcasestr(m->bone_name[i], "tail") != NULL) && m->bone_at[i * 3 + 1] < pelvis[1] - 0.01f && below_hips(m, i, p->bone[B_PELVIS])) {
            /* what hangs from the hips (a leg, a coat's skirts, a tail) isn't drawn: its faces go to a point inside them */
            memset(mv[i].m, 0, sizeof(mv[i].m));
            memcpy(mv[i].t, now[J_HIPS], sizeof(mv[i].t));
        } else if (!driven[i]) {
            const float *c = p->curl != NULL ? p->curl[i] : NULL;
            float eye[3][3], mid[3], go[3], close = 0;

            if (c != NULL && c[3] != 0) {
                /* (a finger's closed as much as its hand holds; on a keg only bent round it; half closed, as a hand hangs, where it holds nothing) */
                const float grasp = p->grasp[under(m, i, p->bone[B_HAND]) ? 0 : 1];

                close = c[3] * (0.5f + ((p->carries && p->carry.r > 0 ? 0.35f : 1) - 0.5f) * grasp);
                if (p->ride == NULL) {
                    /* (on foot, a loose fist: the game's hands are fists, and where its hand is, is the middle of one) */
                    close = c[3] * 0.7f;
                }
            }
            mv[i] = mv[m->bone_parent[i]];
            if (SDL_strncasecmp(m->bone_name[i], "Bone_Tail", 9) == 0) {
                /* a tail goes as the game's does (or as its hips do), and lags as it turns; and none of it's in the ground: a bone whose end would be
                   is lifted to lie along it */
                const float lag = (i == p->tail ? 0.2f : 0.12f) * p->turning, cs = cosf(lag), sn = sinf(lag);
                const float sway[3][3] = { { cs, 0, sn }, { 0, 1, 0 }, { -sn, 0, cs } }, clear = p->ground + 0.035f * (m->max[1] - m->min[1]);
                float at[3], all[3][3], end[3], goes[3], len;
                int next;

                move_point(&mv[i], &m->bone_at[i * 3], at);
                memcpy(all, i == p->tail ? tailed : mv[i].m, sizeof(all));
                mmul(sway, all, all);
                /* (its end: where the next bone of it hangs, or as far on again) */
                for (next = i + 1; next < m->nbones && !(m->bone_parent[next] == i && SDL_strncasecmp(m->bone_name[next], "Bone_Tail", 9) == 0); next++) {
                }
                if (next < m->nbones) {
                    vsub(&m->bone_at[next * 3], &m->bone_at[i * 3], end);
                } else {
                    vsub(&m->bone_at[i * 3], &m->bone_at[m->bone_parent[i] * 3], end);
                }
                mapply(all, end, goes);
                len = sqrtf(vdot(goes, goes));
                if (!p->legless && len > 1e-6f && at[1] + goes[1] < clear) {
                    float lifted[3], flat, rise_ = fminf(fmaxf(clear - at[1], -len), 0.999f * len), fix[3][3], was_[3][3];

                    flat = sqrtf(goes[0] * goes[0] + goes[2] * goes[2]);
                    if (flat < 1e-4f * len) {
                        /* (straight down: out behind it) */
                        goes[0] = -yaw[0][2] * 1e-3f * len, goes[2] = -yaw[2][2] * 1e-3f * len;
                        flat = 1e-3f * len;
                    }
                    lifted[0] = goes[0] / flat * sqrtf(len * len - rise_ * rise_);
                    lifted[1] = rise_;
                    lifted[2] = goes[2] / flat * sqrtf(len * len - rise_ * rise_);
                    if (vunit(goes) && vunit(lifted)) {
                        swing(goes, lifted, fix);
                        memcpy(was_, all, sizeof(was_));
                        mmul(fix, was_, all);
                    }
                }
                move_set(&mv[i], all, &m->bone_at[i * 3], at);
            }
            if (remaster_eye_bone(m, i, &eyes, eye, mid, go)) {
                float at[3], all[3][3], by[3] = { mid[0] + go[0], mid[1] + go[1], mid[2] + go[2] };

                move_point(&mv[i], by, at);
                mmul(mv[i].m, eye, all);
                move_set(&mv[i], all, mid, at);
            } else if (c != NULL && c[3] != 0) {
                float cs = cosf(close), sn = sinf(close), r = 1 - cs, at[3], all[3][3];
                const float bend[3][3] = { { cs + c[0] * c[0] * r, c[0] * c[1] * r - c[2] * sn, c[0] * c[2] * r + c[1] * sn },
                                           { c[1] * c[0] * r + c[2] * sn, cs + c[1] * c[1] * r, c[1] * c[2] * r - c[0] * sn },
                                           { c[2] * c[0] * r - c[1] * sn, c[2] * c[1] * r + c[0] * sn, cs + c[2] * c[2] * r } };

                move_point(&mv[i], &m->bone_at[i * 3], at);
                mmul(mv[i].m, bend, all);
                move_set(&mv[i], all, &m->bone_at[i * 3], at);
            }
        }
    }
    p->shown = seconds;
    p->posed = 1;
    free(driven);
    skin(p, m, p->bone[B_PELVIS]);
    out->pos = p->pos;
    out->normal = p->normal;
    out->k = p->k;
    out->mx = p->mx;
    out->mz = p->mz;
    out->my = p->my;
    out->foot = p->foot;
    return 1;
}

/* CRASHBASH_REMASTER_POSELOG=FILE: a line for every hero posed, every frame: the vblank, the slot, the hero, its bank, the points drawn and the points
   its pose is for, whether it was posed, then where each joint was found on the game's model (three numbers each), for a check of a pose against the
   game's own (port/tests/remasterqa.mjs follow) */
int remaster_pose(int slot, int hero, int bank, const RemasterMesh *m, const SVECTOR *v, int n, RemasterPosed *out) {
    static FILE *log;
    static int tried;
    const int posed = pose_hero(slot, hero, bank, m, v, n, out);
    int j;

    if (!tried) {
        const char *to = getenv("CRASHBASH_REMASTER_POSELOG");

        tried = 1;
        log = to != NULL && *to != 0 ? fopen(to, "w") : NULL;
    }
    if (log != NULL && slot >= 0 && slot < REMASTER_POSE_SLOTS) {
        const Pose *p = &Poses[slot];

        fprintf(log, "%d %d %d %d %d %d %d", (int)platform_vblanks(), slot, hero, bank, n, p->corners, posed);
        for (j = 0; posed && j < JOINTS; j++) {
            fprintf(log, " %.0f %.0f %.0f", (double)p->seen[j][0], (double)p->seen[j][1], (double)p->seen[j][2]);
        }
        fprintf(log, "\n");
        if (getenv("CRASHBASH_REMASTER_POSELOG_POINTS") != NULL) {
            /* (and the game's points, and every fourth of the new model's where they were put, in the game's model's own space) */
            fprintf(log, "P %d %d %d", (int)platform_vblanks(), slot, n);
            for (j = 0; j < n; j++) {
                fprintf(log, " %d %d %d", v[j].vx, v[j].vy, v[j].vz);
            }
            fprintf(log, "\nT %d %d %d %d %d", (int)platform_vblanks(), slot, p->npart[0], p->npart[1], p->npart[2]);
            for (j = 0; j < 3; j++) {
                int k;

                for (k = 0; k < p->npart[j]; k++) {
                    fprintf(log, " %d", p->part[j][k]);
                }
            }
            fprintf(log, "\n");
            if (posed) {
                fprintf(log, "Q %d %d %d", (int)platform_vblanks(), slot, (m->nvert + 3) / 4);
                for (j = 0; j < m->nvert; j += 4) {
                    fprintf(log, " %.0f %.0f %.0f", (double)((out->pos[j * 3] - out->mx) * out->k), (double)(out->foot - (out->pos[j * 3 + 1] - out->my) * out->k),
                            (double)(-(out->pos[j * 3 + 2] - out->mz) * out->k));
                }
                fprintf(log, "\n");
            }
        }
        fflush(log);
    }
    return posed;
}
