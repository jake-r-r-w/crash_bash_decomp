/* Heroes of their own, from the mods that are on (bash/bonusheroes.h's pack_heroes_scan; docs/HERO_PACKS.md): each a hero pack,
 * heroes/<id>/ in a mod, as the hero tool writes it. Its hero.json is its HeroDef, and its hero.glb its models, made here as a hero's
 * file in main/heroes/ makes them from its disc (made_write): its mesh skinned to its skeleton for each frame of each of its clips, in
 * Crash Bash's units and axes, its textures as the game's indexed images.
 *
 * What it gives the game's play is whole numbers from hero.json (its height, base, plays-like): its mesh, made in floats, only changes
 * how it's drawn, so a machine's own rounding never reaches the game's state. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "bash/extraheroes.h"
#include "bash/bonusheroes.h"
#include "bash/heromake.h"
#include "bash/packtemplate.h"
#include "../../platform/heropack.h"
#include "../../platform/mods.h"
#include "../../platform/herocache.h"

#include "bash/packprop.h"

#define PACK_TICKS 30.0f        /* the game's ticks a second: a clip's second is this many of its frames, times its subframes */
#define PACK_JSON_BYTES (256 * 1024)
#define PACK_GLB_BYTES (32 * 1024 * 1024)
#define PACK_CARD_BYTES (4 * 1024 * 1024)
#define PACK_MAX_ANIMS 64
#define PACK_MAX_VERTS 4096     /* a hero's vertices at most */
#define PACK_MAX_TRIS 1365      /* and its triangles: a hard limit (the user's word), so all it rides or holds fits with it (MADE_MAX_FACES) */
#define PACK_IMAGE_MAX 256      /* an image's texels across or down at most: a corner's place in it is a byte */
/* How a pack's faces are lit as it stands, its light baked in its colours as the game's heroes' are: wrapped, so the side away from the
 * light still shades (Pinstripe's, docs/EXTRA_HEROES.md: the game's heroes are bright and soft) */
static const V3 PackLight = { -0.35f, -0.75f, -0.55f };
#define PACK_LIGHT_BASE 0.8f
#define PACK_LIGHT_GAIN 0.5f

typedef struct {
    PackInfo info;
    HeroDef def;
    Stand stands[NUM_KINDS][PACK_MAX_STANDS + 1];
    Voice voices[HERO_SOUNDS + 1];
    u32 sig;       /* its mod's and its own files, hashed: a change makes it again */
    s32 index;     /* its place among the mods' heroes (mods_hero_file) */
    u32 *card;
    s32 card_w, card_h;
    s32 has_job[PACK_VOICE_JOBS]; /* which of its sounds' files it has */
    u8 *sound[PACK_VOICE_JOBS];   /* and each made the game's (ADPCM) */
} PackSlot;

OVL_KEEP /* kept over a restart, with what bonusheroes.c has made of them (ovlsection.h) */
static PackSlot Slots[EXTRA_PACKS];
OVL_HERE

void pack_follow_all(const char *id, const PackModel *pm, float k, float ground, const MadeFace *faces, s32 nfaces, const MadeImage *images,
                     s32 nimages, const s32 *templates, HeroMade *out);
s32 pack_follow_foot(const char *id, const PackModel *pm, float k, float ground, s32 hero);
s32 pack_follow_foot_moves(const char *const **names, s32 *frames);
void pack_follow_foot_frame(s32 move, float f, const char *name, s32 frame, V3 *out);
void pack_follow_adjusts(const PackAdjust *adj, s32 n);
void pack_follow_fits(const s32 *no_fit);
s32 pack_follow_foot_bind(const char *id, const PackModel *pm, float k, float ground);
void pack_follow_clip_frame(s32 clip, float t, const char *name, s32 frame, V3 *out);
s32 pack_follow_foot_dump_begin(const MadeAnim *anims, s32 nanims, const s8 *own);
void pack_follow_foot_dump_end(s32 frames);
void pack_follow_foot_end(void);

/* The template it follows on foot, or 0: its kind's own, or the pack's if hero.json says one, where there's a map of that hero on foot */
static s32 foot_template(const PackInfo *info) {
    /* its own on foot ("own"), or a hero's, or its template's if it says one */
    s32 h = info->kinds[KIND_FOOT].template_hero > 0   ? info->kinds[KIND_FOOT].template_hero
          : info->kinds[KIND_FOOT].template_hero < 0 ? 0
          : info->template_said                      ? info->template_hero
                                                     : 0;

    return h > 0 && pack_template_map(h, KIND_FOOT) != NULL ? h : 0;
}

/* Each job of a pack's sounds as the game's voices (herodef.h's VOICE_), and the job each of a base's sound offsets does for the game's
 * own heroes (EXTRA_HEROES.md, His sounds): an offset a pack doesn't name plays it, if the pack has that job's file */
static const s32 JobVoice[PACK_VOICE_JOBS] = { VOICE_NAME, VOICE_LAUGH, VOICE_YELP, VOICE_JUMP, VOICE_LAND, VOICE_THUD, VOICE_THROW, VOICE_FIRE };
enum { JOB_NAME, JOB_LAUGH, JOB_YELP, JOB_JUMP, JOB_LAND, JOB_THUD, JOB_THROW, JOB_FIRE, JOB_NONE = -1 };
static const s8 OffsetJob[HERO_SOUNDS] = {
    JOB_NAME, JOB_LAUGH, JOB_YELP, JOB_YELP, JOB_YELP, JOB_YELP, JOB_LAUGH, JOB_NONE, JOB_NONE, JOB_NONE, JOB_NONE, JOB_JUMP,
    JOB_THUD, JOB_JUMP, JOB_NONE, JOB_THROW, JOB_NONE, JOB_NONE, JOB_NONE, JOB_NONE, JOB_NONE, JOB_JUMP, JOB_NONE, JOB_NONE,
    JOB_LAUGH, JOB_NONE,
};
#define PACK_WAV_BYTES (8 * 1024 * 1024)

static s32 make_pack(s32 slot, HeroMade *out);
static OwnProp *prop_read(const PackSlot *s, s32 kind, s32 faces, s32 say);
static void prop_free(OwnProp *p);
static u8 *prop_file(s32 index, s32 kind, size_t *size);
#define PACK_MAKE(name, def) static s32 make_##name(HeroMade *out) { return make_pack(EXTRA_##name - EXTRA_PACK1, out); }
EXTRA_PACK_LIST(PACK_MAKE)
#define PACK_MAKE_FN(name, def) make_##name,
static s32 (*const PackMakes[EXTRA_PACKS])(HeroMade *) = { EXTRA_PACK_LIST(PACK_MAKE_FN) };

static u32 fnv(u32 h, const void *p, size_t n) {
    const u8 *b = p;
    size_t i;

    for (i = 0; i < n; i++) {
        h = (h ^ b[i]) * 16777619u;
    }
    return h;
}

/* Two names the same, whatever their case (of the first n letters) */
static s32 same_n(const char *a, const char *b, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        char x = a[i] >= 'a' && a[i] <= 'z' ? (char)(a[i] - 32) : a[i], y = b[i] >= 'a' && b[i] <= 'z' ? (char)(b[i] - 32) : b[i];

        if (x != y) {
            return 0;
        }
        if (x == 0) {
            return 1;
        }
    }
    return 1;
}

static s32 same(const char *a, const char *b) {
    return same_n(a, b, (size_t)-1);
}

/* --- the slots --- */

static void slot_def(PackSlot *s, s32 slot) {
    HeroDef *d = &s->def;
    s32 k, i, n;

    memset(d, 0, sizeof(*d));
    d->name = s->info.name;
    d->id = s->info.id;
    d->prefer = s->info.prefer;
    for (k = 0; k < NUM_KINDS; k++) {
        const PackKind *pk = &s->info.kinds[k];

        for (i = 0, n = 0; i < pk->nstands; i++) {
            s32 m;

            for (m = 0; k == KIND_FOOT && foot_template(&s->info) && m < PACK_FOOT_MOVES; m++) {
                if (same(pk->stands[i].from, PackFootMoves[m]) && !same(pk->stands[i].to, PackFootMoves[m])) {
                    break;
                }
            }
            if (k == KIND_FOOT && foot_template(&s->info) && m < PACK_FOOT_MOVES) {
                continue;
            }
            s->stands[k][n].from = pk->stands[i].from;
            s->stands[k][n].to = pk->stands[i].to;
            s->stands[k][n].pace = pk->stands[i].pace == 1 ? LOOP : pk->stands[i].pace == 2 ? ONCE : STRETCH;
            n++;
        }
        s->stands[k][n].from = NULL;
        s->stands[k][n].to = NULL;
        s->stands[k][n].pace = STRETCH;
        d->kinds[k].stands = s->stands[k];
        d->kinds[k].otherwise = pk->otherwise[0] != 0 ? pk->otherwise : "BREATHE";
        d->kinds[k].keep_lift = pk->keep_lift;
        /* it plays like its template there (its weight and speeds, the tank's turret and weapon), unless it says another; a pack that
           doesn't say a template plays as the hero it prefers (extra_hero_like) */
        d->kinds[k].like = pk->like > 0 ? pk->like
                         : pk->template_hero > 0 ? pk->template_hero
                         : s->info.template_said && s->info.template_hero > 0 ? s->info.template_hero : 0;
        d->kinds[k].template_hero = pk->template_hero > 0 ? pk->template_hero : s->info.template_hero;
        d->kinds[k].subframes = pk->subframes;
        /* a prop of its own the game can draw, where the game draws something for the one it's in place of (herodef.h) */
        if (k == KIND_BALL || k == KIND_POGO) {
            OwnProp *own = prop_read(s, k, 0, 0);

            d->kinds[k].own_prop = own != NULL;
            prop_free(own);
        }
    }
    /* each of its base's sound offsets: its own sound for a job it has the file of, its base's, or none */
    for (k = 0, n = 0; k < HERO_SOUNDS; k++) {
        s32 said = s->info.voices[k], job = said >= PACK_VOICE_JOB ? said - PACK_VOICE_JOB : said == PACK_VOICE_UNSAID ? OffsetJob[k] : JOB_NONE;

        if (said == PACK_VOICE_NONE) {
            continue;
        }
        s->voices[n].offset = k;
        s->voices[n++].voice = job >= 0 && s->has_job[job] ? JobVoice[job] : VOICE_BASE;
    }
    s->voices[n].offset = -1;
    s->voices[n].voice = VOICE_NONE;
    d->voices = s->voices;
    d->face = s->info.face;
    d->face_turn = s->info.face_turn;
    d->face_head = s->info.face_head;
    d->make = PackMakes[slot];
}

/* A slot given the mods' hero i (its place in their list, mods_hero_id), or emptied (-1): as it was if that's the pack it has, else
 * what was made of it let go and its hero.json read in; whether it changed (to be made, bonusheroes.c) */
static s32 slot_put(s32 slot, s32 i) {
    PackSlot *s = &Slots[slot];
    s32 x = EXTRA_PACK1 + slot, k;
    u8 *json = NULL, *glb = NULL;
    size_t json_size = 0, glb_size = 0;
    u32 sig = 0;
    char problem[64];

    if (i >= 0) {
        const char *mod = mods_hero_mod(i), *id = mods_hero_id(i);

        json = mods_hero_file(i, "hero.json", PACK_JSON_BYTES, &json_size);
        glb = mods_hero_file(i, "hero.glb", PACK_GLB_BYTES, &glb_size);
        sig = fnv(2166136261u, mod, strlen(mod) + 1);
        sig = fnv(sig, id, strlen(id) + 1);
        sig = json != NULL ? fnv(sig, json, json_size) : sig;
        sig = glb != NULL ? fnv(fnv(sig, &glb_size, sizeof(glb_size)), glb, glb_size < 65536 ? glb_size : 65536) : sig;
    }
    free(glb);
    for (k = 0; i >= 0 && k < NUM_KINDS; k++) {
        size_t size = 0;
        u8 *prop = prop_file(i, k, &size);

        sig = prop != NULL ? fnv(fnv(sig, &k, sizeof(k)), prop, size) : sig;
        free(prop);
    }
    if (sig == s->sig && (sig == 0 || HeroDefs[x] != NULL)) {
        free(json);
        s->index = i;
        return 0;
    }
    bonus_heroes_forget(x);
    HeroDefs[x] = NULL;
    free(s->card);
    for (k = 0; k < PACK_VOICE_JOBS; k++) {
        free(s->sound[k]);
    }
    memset(s, 0, sizeof(*s));
    s->sig = sig;
    s->index = -1;
    if (i < 0) {
        free(json);
        return 1;
    }
    if (json == NULL || !pack_info_read((const char *)json, json_size, &s->info, problem, sizeof(problem))) {
        printf("hero packs: %s, in %s: %s\n", mods_hero_id(i), mods_hero_mod(i), json == NULL ? "NO HERO.JSON" : problem);
        free(json);
        return 1;
    }
    free(json);
    /* its folder's name is its id, whatever hero.json says */
    snprintf(s->info.id, sizeof(s->info.id), "%s", mods_hero_id(i));
    s->index = i;
    for (k = 0; k < PACK_VOICE_JOBS; k++) {
        char file[32];
        size_t bytes;
        u8 *wav;

        snprintf(file, sizeof(file), "voice_%s.wav", PackVoiceJobs[k]);
        if ((wav = mods_hero_file(i, file, PACK_WAV_BYTES, &bytes)) != NULL) {
            s->has_job[k] = 1;
            free(wav);
        }
    }
    slot_def(s, slot);
    HeroDefs[x] = &s->def;
    printf("hero packs: %s (%s), in %s, in slot %d\n", s->info.id, s->info.name, mods_hero_mod(i), slot + 1);
    return 1;
}

void pack_heroes_scan(void) {
    s32 n = pack_heroes_count(), slot;

    /* each hero in its own slot, the n'th the n'th: all of them made as the game starts (bonus_heroes_files) */
    for (slot = 0; slot < EXTRA_PACKS; slot++) {
        slot_put(slot, slot < n ? slot : -1);
    }
}

s32 pack_heroes_count(void) {
    s32 n = mods_heroes_count();

    return n < EXTRA_HEROES_MAX ? n : EXTRA_HEROES_MAX;
}

s32 pack_heroes_index(s32 extra) {
    return extra >= EXTRA_PACK1 && extra < EXTRA_PACK1 + EXTRA_PACKS && HeroDefs[extra] != NULL ? Slots[extra - EXTRA_PACK1].index : -1;
}

s32 pack_heroes_take(s32 i, const s32 *keep, s32 nkeep) {
    s32 slot, k, free_slot = -1;

    if (i < 0 || i >= pack_heroes_count()) {
        return EXTRA_NONE;
    }
    for (slot = 0; slot < EXTRA_PACKS; slot++) {
        if (Slots[slot].index == i && HeroDefs[EXTRA_PACK1 + slot] != NULL) {
            return EXTRA_PACK1 + slot;
        }
    }
    /* a slot nobody needs: empty first, else the first one that isn't kept */
    for (slot = 0; slot < EXTRA_PACKS; slot++) {
        for (k = 0; k < nkeep && keep[k] != EXTRA_PACK1 + slot; k++) {
        }
        if (k < nkeep) {
            continue;
        }
        if (HeroDefs[EXTRA_PACK1 + slot] == NULL) {
            free_slot = slot;
            break;
        }
        free_slot = free_slot < 0 ? slot : free_slot;
    }
    if (free_slot < 0) {
        printf("hero packs: no slot for %s: all %d are wanted\n", mods_hero_id(i), EXTRA_PACKS);
        return EXTRA_NONE;
    }
    slot_put(free_slot, i);
    if (HeroDefs[EXTRA_PACK1 + free_slot] == NULL) {
        return EXTRA_NONE;
    }
    bonus_heroes_make_one(EXTRA_PACK1 + free_slot);
    return EXTRA_PACK1 + free_slot;
}

/* --- its textures, as the game's images: 8 bits a texel, a palette of 256 with 0 clear --- */

typedef struct {
    s32 lo, hi;    /* its colours, in Colours */
    s32 count;
} Box;

static u16 Colours[32768];
static u32 Counts[32768];
static s16 PaletteOf[32768];

static s32 axis_of(u16 c, s32 axis) {
    return c >> (axis * 5) & 31;
}

static s32 by_axis;
static s32 cmp_axis(const void *a, const void *b) {
    return axis_of(*(const u16 *)a, by_axis) - axis_of(*(const u16 *)b, by_axis);
}

/* The colours of an image's opaque texels (15 bits each) into at most `max` (median cut), each colour's place in the palette into
 * PaletteOf and the palette's colours into out; how many */
static s32 palette_of(u16 *out, s32 max) {
    static Box boxes[256];
    s32 ncol = 0, nbox = 1, c, i, b;

    for (c = 0; c < 32768; c++) {
        if (Counts[c] != 0) {
            Colours[ncol++] = (u16)c;
        }
    }
    if (ncol == 0) {
        return 0;
    }
    boxes[0].lo = 0;
    boxes[0].hi = ncol;
    while (nbox < max && nbox < ncol) {
        s32 best = -1, best_axis = 0;
        u32 best_score = 0;

        /* the box with the most texels times its widest spread */
        for (b = 0; b < nbox; b++) {
            s32 lo[3] = { 31, 31, 31 }, hi[3] = { 0, 0, 0 }, a, wide = 0, wide_axis = 0;
            u32 texels = 0;

            if (boxes[b].hi - boxes[b].lo < 2) {
                continue;
            }
            for (i = boxes[b].lo; i < boxes[b].hi; i++) {
                for (a = 0; a < 3; a++) {
                    s32 v = axis_of(Colours[i], a);

                    lo[a] = v < lo[a] ? v : lo[a];
                    hi[a] = v > hi[a] ? v : hi[a];
                }
                texels += Counts[Colours[i]];
            }
            for (a = 0; a < 3; a++) {
                if (hi[a] - lo[a] > wide) {
                    wide = hi[a] - lo[a];
                    wide_axis = a;
                }
            }
            if (wide > 0 && texels * (u32)wide > best_score) {
                best_score = texels * (u32)wide;
                best = b;
                best_axis = wide_axis;
            }
        }
        if (best < 0) {
            break;
        }
        {
            Box *bx = &boxes[best];
            u32 total = 0, half = 0;

            by_axis = best_axis;
            qsort(&Colours[bx->lo], (size_t)(bx->hi - bx->lo), sizeof(u16), cmp_axis);
            for (i = bx->lo; i < bx->hi; i++) {
                total += Counts[Colours[i]];
            }
            for (i = bx->lo; i < bx->hi - 1 && half + Counts[Colours[i]] <= total / 2; i++) {
                half += Counts[Colours[i]];
            }
            i = i == bx->lo ? bx->lo + 1 : i;
            boxes[nbox].lo = i;
            boxes[nbox].hi = bx->hi;
            bx->hi = i;
            nbox++;
        }
    }
    for (b = 0; b < nbox; b++) {
        double sum[3] = { 0, 0, 0 }, n = 0;
        s32 a;

        for (i = boxes[b].lo; i < boxes[b].hi; i++) {
            for (a = 0; a < 3; a++) {
                sum[a] += (double)axis_of(Colours[i], a) * Counts[Colours[i]];
            }
            n += Counts[Colours[i]];
            PaletteOf[Colours[i]] = (s16)b;
        }
        out[b] = 0;
        for (a = 0; a < 3; a++) {
            out[b] |= (u16)((s32)(sum[a] / (n > 0 ? n : 1) + 0.5) << (a * 5));
        }
    }
    return nbox;
}

/* An image, made a power of two no bigger than PACK_IMAGE_MAX each way (a box filter), into a made image */
static s32 made_image(const PackImage *src, MadeImage *im) {
    s32 w = 8, h = 8, x, y, n, i;
    u8 *texels;
    u16 pal[255];

    memset(im, 0, sizeof(*im));
    if (src->rgba == NULL || src->w <= 0 || src->h <= 0) {
        return 0;
    }
    while (w * 2 <= src->w && w < PACK_IMAGE_MAX) {
        w *= 2;
    }
    while (h * 2 <= src->h && h < PACK_IMAGE_MAX) {
        h *= 2;
    }
    texels = malloc((size_t)w * h * 4);
    im->pixels = malloc((size_t)w * h);
    if (texels == NULL || im->pixels == NULL) {
        free(texels);
        free(im->pixels);
        im->pixels = NULL;
        return 0;
    }
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            s32 x0 = x * src->w / w, x1 = (x + 1) * src->w / w, y0 = y * src->h / h, y1 = (y + 1) * src->h / h, sx, sy, c;
            u32 sum[4] = { 0, 0, 0, 0 }, cnt = 0;

            x1 = x1 > x0 ? x1 : x0 + 1;
            y1 = y1 > y0 ? y1 : y0 + 1;
            for (sy = y0; sy < y1 && sy < src->h; sy++) {
                for (sx = x0; sx < x1 && sx < src->w; sx++) {
                    for (c = 0; c < 4; c++) {
                        sum[c] += src->rgba[((size_t)sy * src->w + sx) * 4 + c];
                    }
                    cnt++;
                }
            }
            for (c = 0; c < 4; c++) {
                texels[((size_t)y * w + x) * 4 + c] = (u8)(cnt != 0 ? sum[c] / cnt : 0);
            }
        }
    }
    memset(Counts, 0, sizeof(Counts));
    for (i = 0; i < w * h; i++) {
        const u8 *t = &texels[i * 4];

        if (t[3] >= 128) {
            Counts[t[0] >> 3 | (t[1] >> 3) << 5 | (t[2] >> 3) << 10]++;
        }
    }
    n = palette_of(pal, 255);
    for (i = 0; i < w * h; i++) {
        const u8 *t = &texels[i * 4];

        im->pixels[i] = t[3] >= 128 ? (u8)(1 + PaletteOf[t[0] >> 3 | (t[1] >> 3) << 5 | (t[2] >> 3) << 10]) : 0;
    }
    free(texels);
    im->bpp8 = 1;
    im->units = w / 2;
    im->h = h;
    im->colours = 256;
    /* 0 clear; the rest opaque, black too (the top bit set) */
    im->clut[0] = 0;
    for (i = 0; i < n; i++) {
        im->clut[1 + i] = (u16)(0x8000 | pal[i]);
    }
    return 1;
}

/* A model's faces, each corner's colour lit as it rests (game: its vertices then, in Crash Bash's axes; its normals the mean of its
 * faces' at each place, across its seams). image_of: each of its images' among those made */
static void faces_of(const PackModel *pm, const V3 *game, const MadeImage *images, const s32 *image_of, MadeFace *faces) {
    static V3 normal[PACK_MAX_VERTS], lit_by[PACK_MAX_VERTS];
    s32 i, j, c;

    memset(normal, 0, sizeof(normal));
    for (i = 0; i < pm->ntri; i++) {
        const V3 *a = &game[pm->tri[i * 3]], *b = &game[pm->tri[i * 3 + 1]], *d = &game[pm->tri[i * 3 + 2]];
        V3 e1 = { b->x - a->x, b->y - a->y, b->z - a->z }, e2 = { d->x - a->x, d->y - a->y, d->z - a->z };
        V3 n = { e1.y * e2.z - e1.z * e2.y, e1.z * e2.x - e1.x * e2.z, e1.x * e2.y - e1.y * e2.x };

        for (j = 0; j < 3; j++) {
            V3 *to = &normal[pm->tri[i * 3 + j]];

            to->x += n.x;
            to->y += n.y;
            to->z += n.z;
        }
    }
    for (i = 0; i < pm->nvert; i++) {
        V3 sum = normal[i];

        for (j = 0; j < pm->nvert; j++) {
            if (j != i && fabsf(game[j].x - game[i].x) < 0.5f && fabsf(game[j].y - game[i].y) < 0.5f
                && fabsf(game[j].z - game[i].z) < 0.5f) {
                sum.x += normal[j].x;
                sum.y += normal[j].y;
                sum.z += normal[j].z;
            }
        }
        lit_by[i] = sum;
    }
    for (i = 0; i < pm->ntri; i++) {
        MadeFace *f = &faces[i];
        s32 im = pm->tri_image[i] >= 0 && pm->tri_image[i] < pm->nimages ? image_of[pm->tri_image[i]] : -1;

        memset(f, 0, sizeof(*f));
        f->image = im;
        f->blend = pm->tri_blend[i] ? 0x8000 : 0;
        for (j = 0; j < 3; j++) {
            /* its corners the other way round: the game draws a face whose corners go round the other way to glTF's front, as
             * Crash Bash's axes have it (drawn as glTF has them, it showed the inside of its far side and none of its near) */
            s32 v = pm->tri[i * 3 + (3 - j) % 3];
            V3 nn = lit_by[v];
            float len = sqrtf(nn.x * nn.x + nn.y * nn.y + nn.z * nn.z), ll = sqrtf(PackLight.x * PackLight.x
                          + PackLight.y * PackLight.y + PackLight.z * PackLight.z), lit = 0;

            f->v[j] = v;
            if (im >= 0) {
                float w = (float)(images[im].units * 2), h = (float)images[im].h, u = pm->uv[v * 2] * w, t = pm->uv[v * 2 + 1] * h;

                f->uv[j][0] = (u8)(u < 0 ? 0 : u > 255 ? 255 : u > w - 1 ? w - 1 : u + 0.5f);
                f->uv[j][1] = (u8)(t < 0 ? 0 : t > 255 ? 255 : t > h - 1 ? h - 1 : t + 0.5f);
            }
            if (len > 0) {
                lit = (nn.x * PackLight.x + nn.y * PackLight.y + nn.z * PackLight.z) / (len * ll);
            }
            lit = pm->tri_unlit[i] ? 1 : PACK_LIGHT_BASE + PACK_LIGHT_GAIN * ((1 + lit) / 2) * ((1 + lit) / 2);
            for (c = 0; c < 3; c++) {
                float value = pm->rgba[v * 4 + c] * 128 * lit;

                f->rgb[0][j][c] = f->rgb[1][j][c] = (u8)(value > 255 ? 255 : value < 0 ? 0 : value);
            }
        }
    }
}

/* --- what it rides or holds of its own (prop_KIND.glb; bash/packprop.h) --- */

void pack_prop_pose(const PackModel *pm, s32 clip, float t, V3 *out) {
    static PackTrs local[PACK_MAX_BONES];
    static float world[PACK_MAX_BONES][16], skinned[PACK_MAX_VERTS * 3];
    s32 v;

    pack_pose_local(pm, clip, t, local);
    pack_pose_world(pm, local, world);
    pack_skin(pm, (const float(*)[16])world, skinned);
    for (v = 0; v < pm->nvert; v++) {
        out[v].x = skinned[v * 3];
        out[v].y = -skinned[v * 3 + 1];
        out[v].z = -skinned[v * 3 + 2];
    }
}

static u8 *prop_file(s32 index, s32 kind, size_t *size) {
    char file[32];

    snprintf(file, sizeof(file), "prop_%s.glb", pack_kind_name(kind));
    return pack_kind_prop(kind) ? mods_hero_file(index, file, PACK_GLB_BYTES, size) : NULL;
}

static void prop_free(OwnProp *p) {
    if (p != NULL) {
        free(p->faces);
        made_images_free(p->images, p->nimages);
        pack_model_free(&p->pm);
        free(p);
    }
}

/* A kind's own prop read, to prop_free; NULL if it has none, or one the game can't draw (why in the log, said once: say), which leaves its
 * template's there. Only its model with no faces made if faces is 0 */
static OwnProp *prop_read(const PackSlot *s, s32 kind, s32 faces, s32 say) {
    static V3 at[PACK_MAX_VERTS];
    s32 image_of[PACK_MAX_IMAGES], i;
    char problem[64] = "";
    size_t size = 0;
    u8 *glb = prop_file(s->index, kind, &size);
    OwnProp *p;
    V3 lo, hi;
    float big;

    if (glb == NULL) {
        return NULL;
    }
    p = calloc(1, sizeof(*p));
    if (p == NULL || !pack_model_read(glb, size, &p->pm, problem, sizeof(problem))) {
        if (say) {
            /* (the reader's words are for a hero.glb) */
            printf("hero packs: %s's own %s prop can't be read, so its template's is there: prop_%s.glb %s\n", s->info.id, pack_kind_name(kind),
                   pack_kind_name(kind), strncmp(problem, "ITS HERO.GLB ", 13) == 0 ? problem + 13 : problem);
        }
        free(glb);
        free(p);
        return NULL;
    }
    free(glb);
    if (p->pm.nvert > PACK_MAX_VERTS || p->pm.ntri > PACK_MAX_TRIS || p->pm.nvert <= 0 || p->pm.ntri <= 0) {
        if (say) {
            printf("hero packs: %s's own %s prop has %d vertices and %d triangles: the game draws %d and %d at most\n", s->info.id,
                   pack_kind_name(kind), p->pm.nvert, p->pm.ntri, PACK_MAX_VERTS, PACK_MAX_TRIS);
        }
        prop_free(p);
        return NULL;
    }
    pack_prop_pose(&p->pm, -1, 0, at);
    lo = hi = at[0];
    for (i = 1; i < p->pm.nvert; i++) {
        lo.x = fminf(lo.x, at[i].x), lo.y = fminf(lo.y, at[i].y), lo.z = fminf(lo.z, at[i].z);
        hi.x = fmaxf(hi.x, at[i].x), hi.y = fmaxf(hi.y, at[i].y), hi.z = fmaxf(hi.z, at[i].z);
    }
    big = fmaxf(hi.x - lo.x, fmaxf(hi.y - lo.y, hi.z - lo.z));
    if (!(big > 1e-5f && big < 1e9f)) {
        if (say) {
            printf("hero packs: %s's own %s prop has no size\n", s->info.id, pack_kind_name(kind));
        }
        prop_free(p);
        return NULL;
    }
    p->place = s->info.kinds[kind].prop;
    if (!faces) {
        return p;
    }
    if ((p->faces = malloc(sizeof(MadeFace) * (size_t)p->pm.ntri)) == NULL) {
        prop_free(p);
        return NULL;
    }
    for (i = 0; i < p->pm.nimages; i++) {
        /* (one image left for its hero's own, which are first) */
        image_of[i] = p->nimages < MADE_MAX_IMAGES - 1 && made_image(&p->pm.images[i], &p->images[p->nimages]) ? p->nimages++ : -1;
    }
    /* (about a hero's size, so its seams' corners are told apart as a hero's are) */
    for (i = 0; i < p->pm.nvert; i++) {
        at[i].x *= 300 / big, at[i].y *= 300 / big, at[i].z *= 300 / big;
    }
    faces_of(&p->pm, at, p->images, image_of, p->faces);
    p->nfaces = p->pm.ntri;
    return p;
}

/* --- its models --- */

typedef struct {
    const PackModel *pm;
    s32 clip[PACK_MAX_ANIMS]; /* each animation's clip, -1 its rest pose */
    float length[PACK_MAX_ANIMS];
    s32 frames[PACK_MAX_ANIMS];
    float k, ground;          /* glTF's metres to Crash Bash's units, and its feet's height as it rests */
    s32 follow[PACK_MAX_ANIMS]; /* each animation's move of its template on foot (packfollow.c), or -1 its clip */
    s32 sub;                  /* its frames to each of the template's */
    const char *name[PACK_MAX_ANIMS]; /* each animation's name, which its adjustments (hero.json's "adjust") are for */
    s32 bound;                /* whether packfollow.c poses its clips' frames, adjusted (pack_follow_foot_bind); else as they are */
} Foot;

static Foot TheFoot;

/* Frame f of animation `anim`: the clip's pose at its time, skinned, then turned into Crash Bash's axes (y down, facing -z: glTF faces
 * +z, so it's turned about x, which keeps its faces' winding) and units, its feet at 0 */
static void foot_frame(void *ctx, s32 anim, s32 f, V3 *out) {
    static PackTrs local[PACK_MAX_BONES];
    static float world[PACK_MAX_BONES][16], skinned[PACK_MAX_VERTS * 3];
    const Foot *ft = ctx;
    const PackModel *pm = ft->pm;
    float t = ft->frames[anim] > 1 ? ft->length[anim] * (float)f / (float)(ft->frames[anim] - 1) : 0;
    s32 v;

    if (ft->follow[anim] >= 0) {
        pack_follow_foot_frame(ft->follow[anim], (float)f / (float)ft->sub, ft->name[anim], f, out);
        return;
    }
    if (ft->bound) {
        pack_follow_clip_frame(ft->clip[anim], t, ft->name[anim], f, out);
        return;
    }
    pack_pose_local(pm, ft->clip[anim], t, local);
    pack_pose_world(pm, local, world);
    pack_skin(pm, (const float(*)[16])world, skinned);
    for (v = 0; v < pm->nvert; v++) {
        out[v].x = skinned[v * 3] * ft->k;
        out[v].y = -(skinned[v * 3 + 1] - ft->ground) * ft->k;
        out[v].z = -skinned[v * 3 + 2] * ft->k;
    }
}

/* --- riding a polar bear (Polar Push): ride_make (bonusheroes.c) seats any hero on Crash's bear, given the hero sat astride it --- */

#define RIDE_SCALE 0.8f      /* of its size on foot: on the bear, as Pinstripe rides (a hero's legs would reach the floor beside it) */
#define RIDE_HIP_UP 5.0f     /* its hips this far above the bear's back, and forward of its middle (Roo's) */
#define RIDE_HIP_FORWARD 5.0f

static s32 bone_named(const PackModel *pm, const char *name) {
    s32 b;

    for (b = 0; b < pm->nbones; b++) {
        if (same(pm->bones[b].name, name)) {
            return b;
        }
    }
    return -1;
}

/* a bone turned from its rest: about x (+ tips its end back), then y, z first (as the hero tool's moves turn them), in glTF's axes */
static void turn_bone(const PackModel *pm, PackTrs *local, const char *name, float x, float y, float z) {
    s32 b = bone_named(pm, name);
    float d = 3.14159265f / 360, q[3][4] = { { 0, sinf(y * d), 0, cosf(y * d) }, { sinf(x * d), 0, 0, cosf(x * d) }, { 0, 0, sinf(z * d), cosf(z * d) } };
    float r[4], *a = local[b < 0 ? 0 : b].r, t[4];
    s32 i;

    if (b < 0) {
        return;
    }
    /* r = y * x * z, then onto its rest turn */
    r[0] = q[0][3] * q[1][0] + q[0][0] * q[1][3] + q[0][1] * q[1][2] - q[0][2] * q[1][1];
    r[1] = q[0][3] * q[1][1] - q[0][0] * q[1][2] + q[0][1] * q[1][3] + q[0][2] * q[1][0];
    r[2] = q[0][3] * q[1][2] + q[0][0] * q[1][1] - q[0][1] * q[1][0] + q[0][2] * q[1][3];
    r[3] = q[0][3] * q[1][3] - q[0][0] * q[1][0] - q[0][1] * q[1][1] - q[0][2] * q[1][2];
    for (i = 0; i < 4; i++) {
        t[i] = r[i];
    }
    r[0] = t[3] * q[2][0] + t[0] * q[2][3] + t[1] * q[2][2] - t[2] * q[2][1];
    r[1] = t[3] * q[2][1] - t[0] * q[2][2] + t[1] * q[2][3] + t[2] * q[2][0];
    r[2] = t[3] * q[2][2] + t[0] * q[2][1] - t[1] * q[2][0] + t[2] * q[2][3];
    r[3] = t[3] * q[2][3] - t[0] * q[2][0] - t[1] * q[2][1] - t[2] * q[2][2];
    t[0] = a[3] * r[0] + a[0] * r[3] + a[1] * r[2] - a[2] * r[1];
    t[1] = a[3] * r[1] - a[0] * r[2] + a[1] * r[3] + a[2] * r[0];
    t[2] = a[3] * r[2] + a[0] * r[1] - a[1] * r[0] + a[2] * r[3];
    t[3] = a[3] * r[3] - a[0] * r[0] - a[1] * r[1] - a[2] * r[2];
    memcpy(a, t, sizeof(t));
}

/* Whether a bone's name is one of a set (each name, or each that starts with it: "thigh" is thigh_l and thigh_r) */
static s32 named_in(const char *name, const char *const *set) {
    for (; *set != NULL; set++) {
        size_t n = strlen(*set);

        if (same_n(name, *set, n)) {
            return 1;
        }
    }
    return 0;
}

static const char *const RideLower[] = { "hips", "thigh", "shin", "foot", "tail", NULL };
static const char *const RideNeck[] = { "neck", "head", "jaw", "ear", NULL };

static void pack_ride(PackSlot *s, const PackModel *pm, MadeFace *faces, s32 nfaces, MadeImage *images, s32 nimages, HeroMade *out) {
    static PackTrs local[PACK_MAX_BONES];
    static float world[PACK_MAX_BONES][16], skinned[PACK_MAX_VERTS * 3], waist_share[PACK_MAX_VERTS], neck_share[PACK_MAX_VERTS];
    static V3 seat[PACK_MAX_VERTS];
    float back_y, seat_z, k = TheFoot.k * RIDE_SCALE, at[3], d[3];
    s32 hips = bone_named(pm, "hips"), spine = bone_named(pm, "spine"), neck = bone_named(pm, "neck"), v, j;
    Rider rider;

    if (hips < 0 || spine < 0 || neck < 0 || !ride_seat(&back_y, &seat_z)) {
        return;
    }
    /* sat astride: thighs forward and out over its sides, shins back down, feet tipped down; hands forward to its neck */
    pack_pose_local(pm, -1, 0, local);
    turn_bone(pm, local, "thigh_l", -75, 0, 35);
    turn_bone(pm, local, "thigh_r", -75, 0, -35);
    turn_bone(pm, local, "shin_l", 85, 0, 0);
    turn_bone(pm, local, "shin_r", 85, 0, 0);
    turn_bone(pm, local, "foot_l", -25, 0, 0);
    turn_bone(pm, local, "foot_r", -25, 0, 0);
    turn_bone(pm, local, "upperarm_l", -30, 0, 0);
    turn_bone(pm, local, "upperarm_r", -30, 0, 0);
    pack_pose_world(pm, local, world);
    pack_skin(pm, (const float(*)[16])world, skinned);
    /* in Crash Bash's axes and units, its hips on the bear's back */
    at[0] = world[hips][12], at[1] = world[hips][13], at[2] = world[hips][14];
    d[0] = 0 - at[0] * k;
    d[1] = back_y - RIDE_HIP_UP + at[1] * k;
    d[2] = seat_z + RIDE_HIP_FORWARD + at[2] * k;
    for (v = 0; v < pm->nvert; v++) {
        float lower = 0, up = 0;

        seat[v].x = skinned[v * 3] * k + d[0];
        seat[v].y = -skinned[v * 3 + 1] * k + d[1];
        seat[v].z = -skinned[v * 3 + 2] * k + d[2];
        /* what bends at its waist (all but its hips, legs and tail) and at its neck, by its bones */
        for (j = 0; j < 4; j++) {
            const char *name = pm->bones[pm->joint[v * 4 + j]].name;
            float w = pm->weight[v * 4 + j];

            lower += named_in(name, RideLower) ? w : 0;
            up += named_in(name, RideNeck) ? w : 0;
        }
        waist_share[v] = 1 - lower;
        neck_share[v] = up;
    }
    memset(&rider, 0, sizeof(rider));
    rider.seat = seat;
    rider.nvert = pm->nvert;
    rider.waist_share = waist_share;
    rider.neck_share = neck_share;
    rider.waist.x = world[spine][12] * k + d[0];
    rider.waist.y = -world[spine][13] * k + d[1];
    rider.waist.z = -world[spine][14] * k + d[2];
    rider.neck.x = world[neck][12] * k + d[0];
    rider.neck.y = -world[neck][13] * k + d[1];
    rider.neck.z = -world[neck][14] * k + d[2];
    rider.lean_waist = 0.8f;
    rider.lean_neck = 0.2f;
    rider.steady = 0.3f;
    rider.match_bank = -1;
    rider.faces = faces;
    rider.nfaces = nfaces;
    rider.images = images;
    rider.nimages = nimages;
    rider.charred = 0.35f;
    if (!ride_make(&rider, &out->tex[KIND_POLAR], &out->tex_size[KIND_POLAR], &out->mdl[KIND_POLAR], &out->mdl_size[KIND_POLAR])) {
        printf("hero packs: %s has no polar bear to ride\n", s->info.id);
    }
}

/* A clip's animation name for a kind: KIND/MOVE, or for on foot MOVE alone too; NULL if it's another kind's */
static const char *clip_move(const char *clip, s32 kind) {
    const char *slash = strchr(clip, '/');
    const char *kname = pack_kind_name(kind);

    if (slash == NULL) {
        return kind == KIND_FOOT ? clip : NULL;
    }
    return (size_t)(slash - clip) == strlen(kname) && same_n(clip, kname, strlen(kname)) ? slash + 1 : NULL;
}

/* A made hero's card and its sounds, from its pack (as its models, made or from the cache) */
static void card_and_sounds(PackSlot *s, HeroMade *out) {
    size_t size = 0;
    s32 i;

    /* its card */
    {
        u8 *png = mods_hero_file(s->index, "card.png", PACK_CARD_BYTES, &size);
        int w = 0, h = 0;

        if (png != NULL && (s->card = pack_png_read(png, size, &w, &h)) != NULL) {
            s->card_w = w;
            s->card_h = h;
            out->card = s->card;
            out->card_w = w;
            out->card_h = h;
            out->card_head = h;
        }
        free(png);
    }
    /* its sounds, made the game's */
    for (i = 0; i < PACK_VOICE_JOBS; i++) {
        char file[32];
        u8 *wav;
        s16 *pcm;
        int frames = 0, bytes = 0;

        snprintf(file, sizeof(file), "voice_%s.wav", PackVoiceJobs[i]);
        if (!s->has_job[i] || (wav = mods_hero_file(s->index, file, PACK_WAV_BYTES, &size)) == NULL) {
            continue;
        }
        pcm = pack_wav_read(wav, size, &frames);
        free(wav);
        if (pcm == NULL) {
            printf("hero packs: %s's %s isn't a WAV the game reads\n", s->info.id, file);
            continue;
        }
        free(s->sound[i]);
        s->sound[i] = pack_adpcm_encode(pcm, frames, &bytes);
        pack_samples_free(pcm);
        if (s->sound[i] != NULL) {
            out->sound[JobVoice[i]].adpcm = s->sound[i];
            out->sound[JobVoice[i]].bytes = bytes;
            out->sound[JobVoice[i]].pitch = PACK_SOUND_RATE * 0x1000 / 44100;
            if (i == JOB_NAME && frames > PACK_SOUND_RATE * 7 / 10) {
                printf("hero packs: %s's name is %.2f s, and the announcer's \"wins!\" comes 0.77 s after it starts\n", s->info.id,
                       (double)frames / PACK_SOUND_RATE);
            }
        }
    }
}

static s32 make_pack(s32 slot, HeroMade *out) {
    static PackModel pm;
    static MadeFace faces[MADE_MAX_FACES];
    static MadeImage images[MADE_MAX_IMAGES];
    static MadeAnim anims[PACK_MAX_ANIMS];
    static char names[PACK_MAX_ANIMS][PACK_ANIM_NAME];
    static float rest[PACK_MAX_VERTS * 3];
    static PackTrs local[PACK_MAX_BONES];
    static float world[PACK_MAX_BONES][16];
    static s8 own_moves[PACK_MAX_ANIMS];
    PackSlot *s = &Slots[slot];
    s32 image_of[PACK_MAX_IMAGES], nimages = 0, nanims = 0, rest_anim = -1, i, j, c, ok = 0, followed = 0;
    float lo = 1e9f, hi = -1e9f;
    size_t size = 0;
    u8 *glb;
    char problem[64];
    MadeModel mm;
    uint64_t key;

    /* kept from a start before? (not when the hero tool's asked for every frame's pose, which only a make gives) */
    key = bonus_heroes_dump_folder() == NULL ? herocache_key(mods_hero_hash(s->index)) : 0;
    if (herocache_load(key, NUM_KINDS, out->tex, out->tex_size, out->mdl, out->mdl_size)) {
        card_and_sounds(s, out);
        printf("hero packs: %s made, from the cache\n", s->info.id);
        return 1;
    }
    glb = mods_hero_file(s->index, "hero.glb", PACK_GLB_BYTES, &size);

    if (glb == NULL) {
        printf("hero packs: %s has no hero.glb\n", s->info.id);
        return 0;
    }
    if (!pack_model_read(glb, size, &pm, problem, sizeof(problem))) {
        printf("hero packs: %s: %s\n", s->info.id, problem);
        free(glb);
        return 0;
    }
    free(glb);
    if (pm.nvert > PACK_MAX_VERTS || pm.ntri > PACK_MAX_TRIS) {
        printf("hero packs: %s has %d vertices and %d triangles: the game draws %d and %d at most\n", s->info.id, pm.nvert, pm.ntri,
               PACK_MAX_VERTS, PACK_MAX_TRIS);
        goto done;
    }

    /* how tall it stands: its rest pose's feet to its top, made its height */
    pack_pose_local(&pm, -1, 0, local);
    pack_pose_world(&pm, local, world);
    pack_skin(&pm, (const float(*)[16])world, rest);
    for (i = 0; i < pm.nvert; i++) {
        lo = rest[i * 3 + 1] < lo ? rest[i * 3 + 1] : lo;
        hi = rest[i * 3 + 1] > hi ? rest[i * 3 + 1] : hi;
    }
    if (hi - lo < 1e-4f) {
        printf("hero packs: %s has no height\n", s->info.id);
        goto done;
    }
    TheFoot.pm = &pm;
    TheFoot.k = (float)s->info.height / (hi - lo);
    TheFoot.ground = lo;
    pack_follow_adjusts(s->info.adjust, s->info.nadjust);
    {
        s32 no_fit[PACK_KINDS], k;

        for (k = 0; k < PACK_KINDS; k++) {
            no_fit[k] = s->info.kinds[k].no_fit;
        }
        pack_follow_fits(no_fit);
    }

    /* its images */
    for (i = 0; i < pm.nimages; i++) {
        image_of[i] = nimages < MADE_MAX_IMAGES && made_image(&pm.images[i], &images[nimages]) ? nimages++ : -1;
    }

    /* its animations on foot: its template's moves there (packfollow.c), but for any it has a clip of its own for, foot/MOVE; then
       its clips, at their own length, those named foot/ first, a plain one of a move already there left out; and BREATHE as it rests
       if it has none of that */
    for (i = 0; i < PACK_MAX_ANIMS; i++) {
        TheFoot.follow[i] = -1;
    }
    TheFoot.sub = s->info.kinds[KIND_FOOT].subframes;
    followed = foot_template(&s->info) > 0 && pack_follow_foot(s->info.id, &pm, TheFoot.k, TheFoot.ground, foot_template(&s->info));
    /* its clips' frames posed by packfollow.c too, so its adjustments are made in them (the same skeleton, made ready on foot) */
    TheFoot.bound = followed || pack_follow_foot_bind(s->info.id, &pm, TheFoot.k, TheFoot.ground);
    if (followed) {
        const char *const *fnames;
        s32 fframes[PACK_FOOT_MOVES], nf = pack_follow_foot_moves(&fnames, fframes), m;

        for (m = 0; m < nf && nanims < PACK_MAX_ANIMS; m++) {
            char own[PACK_ANIM_NAME + 8];

            snprintf(own, sizeof(own), "foot/%s", fnames[m]);
            for (j = 0; j < pm.nclips && !same(pm.clips[j].name, own); j++) {
            }
            if (j < pm.nclips || fframes[m] <= 0) {
                continue;
            }
            snprintf(names[nanims], sizeof(names[nanims]), "%s", fnames[m]);
            TheFoot.follow[nanims] = m;
            TheFoot.clip[nanims] = -1;
            TheFoot.frames[nanims] = fframes[m] * TheFoot.sub;
            TheFoot.frames[nanims] = TheFoot.frames[nanims] > MADE_MAX_FRAMES ? MADE_MAX_FRAMES : TheFoot.frames[nanims];
            anims[nanims].name = names[nanims];
            anims[nanims].frames = TheFoot.frames[nanims];
            anims[nanims].mesh = 0;
            anims[nanims].step = TheFoot.sub;
            TheFoot.name[nanims] = names[nanims];
            rest_anim = strcmp(names[nanims], "BREATHE") == 0 ? nanims : rest_anim;
            nanims++;
        }
    }
    for (i = 0; i < pm.nclips * 2 && nanims < PACK_MAX_ANIMS; i++) {
        const PackClip *cl = &pm.clips[i % pm.nclips];
        const char *move = clip_move(cl->name, KIND_FOOT);
        s32 sub = s->info.kinds[KIND_FOOT].subframes, frames;

        /* (those named foot/ in the first pass, the plain ones in the second) */
        if (move == NULL || move[0] == 0 || (i < pm.nclips) != (move != cl->name)) {
            continue;
        }
        for (j = 0; j < nanims && !same(names[j], move); j++) {
        }
        if (j < nanims) {
            continue;
        }
        for (c = 0; move[c] != 0 && c + 1 < PACK_ANIM_NAME; c++) {
            names[nanims][c] = (char)(move[c] >= 'a' && move[c] <= 'z' ? move[c] - 'a' + 'A' : move[c]);
        }
        names[nanims][c] = 0;
        frames = (s32)(cl->length * PACK_TICKS * sub + 0.5f) + 1;
        frames = frames < 2 ? 2 : frames > MADE_MAX_FRAMES ? MADE_MAX_FRAMES : frames;
        TheFoot.clip[nanims] = i % pm.nclips;
        TheFoot.length[nanims] = cl->length;
        TheFoot.frames[nanims] = frames;
        anims[nanims].name = names[nanims];
        anims[nanims].frames = frames;
        anims[nanims].mesh = 0;
        anims[nanims].step = sub;
        TheFoot.name[nanims] = names[nanims];
        TheFoot.follow[nanims] = -1;
        rest_anim = strcmp(names[nanims], "BREATHE") == 0 ? nanims : rest_anim;
        nanims++;
    }
    if (rest_anim < 0 && nanims < PACK_MAX_ANIMS) {
        strcpy(names[nanims], "BREATHE");
        TheFoot.clip[nanims] = -1;
        TheFoot.length[nanims] = 0;
        TheFoot.frames[nanims] = 2;
        anims[nanims].name = names[nanims];
        anims[nanims].frames = 2;
        anims[nanims].mesh = 0;
        anims[nanims].step = 1;
        TheFoot.name[nanims] = names[nanims];
        TheFoot.follow[nanims] = -1;
        rest_anim = nanims++;
    }

    {
        static V3 game[PACK_MAX_VERTS];

        foot_frame(&TheFoot, rest_anim, 0, game);
        faces_of(&pm, game, images, image_of, faces);
    }

    memset(&mm, 0, sizeof(mm));
    mm.faces = faces;
    mm.nfaces = pm.ntri;
    mm.meshes = 1;
    mm.images = images;
    mm.nimages = nimages;
    mm.anims = anims;
    mm.nanims = nanims;
    mm.nvert = pm.nvert;
    mm.rest_anim = rest_anim;
    mm.frame = foot_frame;
    mm.ctx = &TheFoot;
    if (!made_write(&mm, &out->tex[KIND_FOOT], &out->tex_size[KIND_FOOT], &out->mdl[KIND_FOOT], &out->mdl_size[KIND_FOOT])) {
        printf("hero packs: %s's model on foot can't be written\n", s->info.id);
        goto done;
    }
    /* for the hero tool: each frame's pose on foot (--dump-hero) */
    for (i = 0; i < nanims; i++) {
        own_moves[i] = (s8)(TheFoot.follow[i] < 0);
    }
    if (TheFoot.bound && pack_follow_foot_dump_begin(anims, nanims, own_moves)) {
        static V3 game[PACK_MAX_VERTS];
        s32 frames = 0;

        for (i = 0; i < nanims; i++) {
            for (j = 0; j < anims[i].frames; j++, frames++) {
                foot_frame(&TheFoot, i, j, game);
            }
        }
        pack_follow_foot_dump_end(frames);
    }
    /* on the tournament's podium: standing, its win as it cheers, and its hit as it loses, if it has them */
    {
        WarpMove podium[4] = {
            { "WIN_BREATHE", rest_anim, 0, 1 }, { "WIN", rest_anim, 0, 1 }, { "LOSE_BREATHE", rest_anim, 0, 1 }, { "LOSE", rest_anim, 0, 1 },
        };

        for (i = 0; i < nanims; i++) {
            podium[1].anim = strcmp(names[i], "WIN") == 0 ? i : podium[1].anim;
            podium[3].anim = strcmp(names[i], "HIT") == 0 || strcmp(names[i], "DIE") == 0 ? i : podium[3].anim;
        }
        if (!hm_warp_make(&mm, podium, 4, s->info.prefer, &out->tex[KIND_WARP], &out->tex_size[KIND_WARP], &out->mdl[KIND_WARP],
                          &out->mdl_size[KIND_WARP])) {
            printf("hero packs: %s has no podium model\n", s->info.id);
        }
    }
    if (followed) {
        pack_follow_foot_end();
        followed = 0;
    }
    /* riding a polar bear, sat on Crash's (Polar Push), unless it follows another hero on its own bear (packfollow.c) */
    {
        s32 ph = s->info.kinds[KIND_POLAR].template_hero > 0 ? s->info.kinds[KIND_POLAR].template_hero : s->info.template_hero;

        if (ph <= 1 || pack_template_map(ph, KIND_POLAR) == NULL) {
            pack_ride(s, &pm, faces, pm.ntri, images, nimages, out);
        }
    }
    /* and the kinds where the heroes ride or hold something else, following its template in each, Crash or another (packfollow.c;
       docs/HERO_PACKS.md, Templates) */
    {
        s32 templates[NUM_KINDS];
        OwnProp *props[NUM_KINDS];

        for (i = 0; i < NUM_KINDS; i++) {
            templates[i] = s->info.kinds[i].template_hero > 0 ? s->info.kinds[i].template_hero : s->info.template_hero;
        }
        for (i = 0; i < NUM_KINDS; i++) {
            props[i] = prop_read(s, i, 1, 1);
        }
        pack_follow_props(props);
        pack_follow_all(s->info.id, &pm, TheFoot.k, TheFoot.ground, faces, pm.ntri, images, nimages, templates, out);
        pack_follow_props(NULL);
        for (i = 0; i < NUM_KINDS; i++) {
            prop_free(props[i]);
        }
    }
    card_and_sounds(s, out);
    printf("hero packs: %s made, %d triangles, %d vertices, %d bones, %d clips, %d textures, %d bytes on foot%s\n", s->info.id, pm.ntri,
           pm.nvert, pm.nbones, nanims, nimages, out->mdl_size[KIND_FOOT], out->card != NULL ? ", its card" : "");
    herocache_save(key, NUM_KINDS, out->tex, out->tex_size, out->mdl, out->mdl_size);
    ok = 1;
done:
    if (followed) {
        pack_follow_foot_end();
    }
    made_images_free(images, nimages);
    pack_model_free(&pm);
    return ok;
}
