/* What's read of Nitro-Fueled's files, kept ready to draw (prepared.h). A file is a head, a table of what's in it (a hash of each one's
 * name, and where it is), then the things themselves: numbers and arrays one after another, as this machine has them. Pictures are
 * things of their own, by their texels' hash, as an arena's models share them. It's read whole, checked against its head's sum, and
 * written whole beside its place, then put there, so one that's cut off is never found. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "../platform/folders.h"
#include "nitro.h"
#include "nitrofolder.h"
#include "prepared.h"

#define MAGIC 0x31504552504D4552ULL /* "REMPREP1" */

typedef struct {
    uint64_t magic, stamp, sum, size; /* what it was made with, its bytes' sum after this, and how many */
    uint32_t count, spare;
} Head;

typedef struct {
    uint64_t key, at, size; /* at: from the table's end */
} Entry;

typedef struct {
    uint64_t key;
    const uint8_t *data;
    size_t size;
    uint8_t *own; /* made here, not in the file as it was read */
    int wanted;   /* asked for or made since the file was opened: the rest isn't written again (save) */
} Thing;

static uint8_t *File;
static Thing *Things;
static int NumThings, ThingRoom, New;
static char Group[32];

/* (eight bytes at a time: forty million of them) */
static uint64_t sum_of(const void *data, size_t n, uint64_t h) {
    const uint8_t *p = data;

    for (; n >= 8; n -= 8, p += 8) {
        uint64_t v;

        memcpy(&v, p, 8);
        h = (h ^ v) * 0x9E3779B97F4A7C15ULL;
        h ^= h >> 32;
    }
    for (; n > 0; n--, p++) {
        h = (h ^ *p) * 0x100000001B3ULL;
    }
    return h;
}

static uint64_t name_of(const char *kind, const char *key) {
    return sum_of(key, strlen(key), sum_of(kind, strlen(kind), 0xCBF29CE484222325ULL));
}

/* The program's reader (a sum of its source files, from CMake) and the player's archives, as a number: another of either, and what was made is
   made again */
static uint64_t stamp(void) {
    static uint64_t made;

    if (made == 0) {
        made = nitro_stamp(sum_of(REMASTER_READER, strlen(REMASTER_READER), sizeof(RemasterMesh) * 1000 + sizeof(RemasterFit)));
        made += made == 0;
    }
    return made;
}

static void path_of(const char *group, const char *ending, char *out, size_t size) {
    SDL_snprintf(out, size, "%sremaster/prepared/%s.%s", folders_user() != NULL ? folders_user() : "", group, ending);
}

static Thing *find(uint64_t key) {
    int i;

    for (i = 0; i < NumThings; i++) {
        if (Things[i].key == key) {
            Things[i].wanted = 1;
            return &Things[i];
        }
    }
    return NULL;
}

static Thing *add(uint64_t key) {
    if (NumThings == ThingRoom) {
        Thing *more = realloc(Things, sizeof(*Things) * (size_t)(ThingRoom + 256));

        if (more == NULL) {
            return NULL;
        }
        Things = more;
        ThingRoom += 256;
    }
    memset(&Things[NumThings], 0, sizeof(*Things));
    Things[NumThings].key = key;
    Things[NumThings].wanted = 1;
    return &Things[NumThings++];
}

int prepared_open(const char *group) {
    char path[1200];
    size_t size = 0;
    Head h;
    uint32_t i;

    prepared_close();
    SDL_strlcpy(Group, group, sizeof(Group));
    path_of(group, "bin", path, sizeof(path));
    File = SDL_LoadFile(path, &size);
    if (File == NULL) {
        return 0;
    }
    if (size >= sizeof(h)) {
        memcpy(&h, File, sizeof(h));
    }
    if (size < sizeof(h) || h.magic != MAGIC || h.stamp != stamp() || h.size != size - sizeof(h) || h.count > h.size / sizeof(Entry) ||
        h.sum != sum_of(File + sizeof(h), (size_t)h.size, 0)) {
        SDL_free(File);
        File = NULL;
        return 0;
    }
    for (i = 0; i < h.count; i++) {
        size_t from = sizeof(h) + sizeof(Entry) * h.count;
        Entry e;
        Thing *t;

        memcpy(&e, File + sizeof(h) + sizeof(e) * i, sizeof(e));
        if (e.at <= size - from && e.size <= size - from - e.at && (t = add(e.key)) != NULL) {
            t->data = File + from + e.at;
            t->size = (size_t)e.size;
            t->wanted = 0;
        }
    }
    return 1;
}

/* The file written again, with what was made: only what was asked for since it was opened, as a group's lines are all read each time, so
   the rest is of lines that have changed or gone (a model is found by its line, and nothing else would ever take it out) */
static void save(void) {
    char path[1200], part[1200];
    SDL_IOStream *io;
    uint64_t at = 0;
    Head h;
    Entry *table = calloc((size_t)NumThings + 1, sizeof(*table));
    int i, ok, n = 0;

    path_of(Group, "bin", path, sizeof(path));
    if (table == NULL) {
        return;
    }
    SDL_snprintf(part, sizeof(part), "%sremaster/prepared", folders_user() != NULL ? folders_user() : "");
    SDL_CreateDirectory(part);
    path_of(Group, "part", part, sizeof(part));
    memset(&h, 0, sizeof(h));
    h.magic = MAGIC;
    h.stamp = stamp();
    for (i = 0; i < NumThings; i++) {
        if (Things[i].wanted) {
            table[n].key = Things[i].key;
            table[n].at = at;
            table[n++].size = Things[i].size;
            at += Things[i].size;
        }
    }
    h.count = (uint32_t)n;
    h.size = sizeof(*table) * (size_t)n + at;
    /* (each thing is a whole number of eight bytes, so the sum of them one by one is the sum of them all) */
    h.sum = sum_of(table, sizeof(*table) * (size_t)n, 0);
    for (i = 0; i < NumThings; i++) {
        if (Things[i].wanted) {
            h.sum = sum_of(Things[i].data, Things[i].size, h.sum);
        }
    }
    io = SDL_IOFromFile(part, "wb");
    ok = io != NULL && SDL_WriteIO(io, &h, sizeof(h)) == sizeof(h) && SDL_WriteIO(io, table, sizeof(*table) * (size_t)n) == sizeof(*table) * (size_t)n;
    for (i = 0; i < NumThings && ok; i++) {
        ok = !Things[i].wanted || SDL_WriteIO(io, Things[i].data, Things[i].size) == Things[i].size;
    }
    if (n < NumThings) {
        remaster_note("remaster: %d of %s's kept things weren't asked for, and aren't kept on", NumThings - n, Group);
    }
    if (io != NULL) {
        ok = SDL_CloseIO(io) && ok;
    }
    free(table);
    /* a full disk, or a folder that can't be written to: nothing's kept, and it's made from the archives each time */
    if (!ok || !SDL_RenamePath(part, path)) {
        remaster_note("remaster: %s can't be kept: %s", path, SDL_GetError());
        SDL_RemovePath(part);
    }
}

void prepared_close(void) {
    int i;

    if (New > 0) {
        save();
    }
    for (i = 0; i < NumThings; i++) {
        free(Things[i].own);
    }
    free(Things);
    Things = NULL;
    NumThings = ThingRoom = New = 0;
    SDL_free(File);
    File = NULL;
    Group[0] = '\0';
}

/* --- a thing's bytes, written and read --- */

typedef struct {
    uint8_t *b;
    size_t n, room;
    int bad;
} Out;

static void put(Out *o, const void *data, size_t n) {
    if (o->n + n + 8 > o->room) {
        size_t room = (o->n + n + 8) * 2;
        uint8_t *more = realloc(o->b, room);

        if (more == NULL) {
            o->bad = 1;
            return;
        }
        o->b = more;
        o->room = room;
    }
    if (n > 0 && data != NULL) {
        memcpy(o->b + o->n, data, n);
        o->n += n;
    }
}

/* An array that may not be there */
static void put_array(Out *o, const void *data, size_t n) {
    uint64_t size = data != NULL ? n : 0;

    put(o, &size, sizeof(size));
    put(o, data, (size_t)size);
}

static void keep(uint64_t key, Out *o) {
    Thing *t;

    while (!o->bad && o->n % 8 != 0) {
        const uint8_t none = 0;

        put(o, &none, 1);
    }
    t = o->bad || Group[0] == '\0' || find(key) != NULL ? NULL : add(key);
    if (t == NULL) {
        free(o->b);
        return;
    }
    t->data = t->own = o->b;
    t->size = o->n;
    New++;
}

typedef struct {
    const uint8_t *b;
    size_t n;
    int bad;
} In;

static void get(In *in, void *to, size_t n) {
    if (in->bad || n > in->n) {
        in->bad = 1;
        memset(to, 0, n);
        return;
    }
    memcpy(to, in->b, n);
    in->b += n;
    in->n -= n;
}

/* The array, of its own memory, or NULL if there was none: it has to be n bytes */
static void *get_array(In *in, size_t n) {
    uint64_t size;
    void *to;

    get(in, &size, sizeof(size));
    if (in->bad || size == 0) {
        return NULL;
    }
    if (size != n || size > in->n || (to = malloc(n)) == NULL) {
        in->bad = 1;
        return NULL;
    }
    get(in, to, n);
    return to;
}

/* --- pictures --- */

typedef struct {
    int w, h, cutout, sw, sh, surface;
} ImageHead;

static ImageHead image_head(const RemasterImage *im) {
    ImageHead h = { im->w, im->h, im->cutout, im->sw, im->sh, im->surface != NULL };

    return h;
}

static uint64_t image_sum(const RemasterImage *im) {
    ImageHead h = image_head(im);
    uint64_t sum = sum_of(im->rgba, sizeof(uint32_t) * (size_t)im->w * (size_t)im->h, sum_of(&h, sizeof(h), 0x494D4147ULL));

    if (im->surface != NULL) {
        sum = sum_of(im->surface, sizeof(uint32_t) * (size_t)im->sw * (size_t)im->sh, sum);
    }
    return sum + (sum == 0);
}

void prepared_mesh_sums(RemasterMesh *m) {
    int i;

    for (i = 0; i < m->nimages; i++) {
        if (m->images[i].sum == 0 && m->images[i].rgba != NULL) {
            m->images[i].sum = image_sum(&m->images[i]);
        }
    }
}

/* A picture kept, if it's not already: its sum, or 0 for one that isn't there */
static uint64_t image_keep(const RemasterImage *im) {
    ImageHead h = image_head(im);
    size_t n = sizeof(uint32_t) * (size_t)im->w * (size_t)im->h, ns = im->surface != NULL ? sizeof(uint32_t) * (size_t)im->sw * (size_t)im->sh : 0;
    uint64_t key = im->rgba != NULL ? image_sum(im) : 0;
    Out o = { 0 };

    if (key == 0) {
        return 0;
    }
    if (find(key) == NULL) {
        put(&o, &h, sizeof(h));
        put_array(&o, im->rgba, n);
        put_array(&o, im->surface, ns);
        keep(key, &o);
    }
    return key;
}

static int image_get(uint64_t key, RemasterImage *im) {
    const Thing *t = find(key);
    ImageHead h;
    In in;

    memset(im, 0, sizeof(*im));
    if (t == NULL) {
        return 0;
    }
    in.b = t->data, in.n = t->size, in.bad = 0;
    get(&in, &h, sizeof(h));
    if (in.bad || h.w <= 0 || h.h <= 0 || h.w > 8192 || h.h > 8192 || h.sw < 0 || h.sh < 0 || h.sw > 8192 || h.sh > 8192) {
        return 0;
    }
    im->w = h.w, im->h = h.h, im->cutout = h.cutout, im->sw = h.sw, im->sh = h.sh;
    im->rgba = get_array(&in, sizeof(uint32_t) * (size_t)h.w * (size_t)h.h);
    im->surface = get_array(&in, sizeof(uint32_t) * (size_t)h.sw * (size_t)h.sh);
    im->sum = key;
    if (in.bad || im->rgba == NULL) {
        free(im->rgba);
        free(im->surface);
        memset(im, 0, sizeof(*im));
        return 0;
    }
    return 1;
}

int prepared_image(const char *key, RemasterImage *im) {
    const Thing *t = find(name_of("image", key));
    uint64_t at;

    if (t == NULL || t->size != sizeof(at)) {
        return 0;
    }
    memcpy(&at, t->data, sizeof(at));
    return image_get(at, im);
}

void prepared_image_keep(const char *key, const RemasterImage *im) {
    uint64_t at;
    Out o = { 0 };

    if (im->rgba == NULL) {
        return;
    }
    at = image_keep(im);
    put(&o, &at, sizeof(at));
    keep(name_of("image", key), &o);
}

/* --- models --- */

/* The arrays of one, each with what it has of a point, a triangle or a bone */
#define MESH_ARRAYS(ARRAY) \
    ARRAY(pos, m->nvert, 3) \
    ARRAY(normal, m->nvert, 3) \
    ARRAY(uv, m->nvert, 2) \
    ARRAY(rgba, m->nvert, 1) \
    ARRAY(surface, m->nvert, 1) \
    ARRAY(tri, m->ntri, 3) \
    ARRAY(parts, m->nparts, 1) \
    ARRAY(bone_name, m->nbones, 1) \
    ARRAY(bone_parent, m->nbones, 1) \
    ARRAY(bone_at, m->nbones, 3) \
    ARRAY(bone_order, m->nbones, 1) \
    ARRAY(bone_back, m->nbones, 12) \
    ARRAY(skin_bone, m->nvert, 4) \
    ARRAY(skin_share, m->nvert, 4)
#define COUNT_ARRAY(what, count, each) +1
enum { MESH_ARRAY_COUNT = 0 MESH_ARRAYS(COUNT_ARRAY) };
#undef COUNT_ARRAY

void prepared_mesh_keep(const char *key, const RemasterMesh *m, const void *beside, size_t size) {
    Out o = { 0 };
    int i;

    put(&o, m, sizeof(*m)); /* (its numbers: its pointers mean nothing there) */
    put_array(&o, beside, size);
#define PUT_ARRAY(what, count, each) put_array(&o, m->what, sizeof(*m->what) * (size_t)(count) * each);
    MESH_ARRAYS(PUT_ARRAY)
#undef PUT_ARRAY
    for (i = 0; i < m->nimages; i++) {
        uint64_t at = image_keep(&m->images[i]);

        put(&o, &at, sizeof(at));
    }
    keep(name_of("mesh", key), &o);
}

int prepared_mesh(const char *key, RemasterMesh *m, void *beside, size_t size) {
    const Thing *t = find(name_of("mesh", key));
    RemasterMesh was;
    void *b;
    In in;
    int i, t3;

    if (t == NULL) {
        return 0;
    }
    in.b = t->data, in.n = t->size, in.bad = 0;
    get(&in, &was, sizeof(was));
    b = get_array(&in, size);
    if (in.bad || was.nvert < 0 || was.ntri < 0 || was.nparts < 0 || was.nimages < 0 || was.nimages > 4096 || was.nbones < 0 || (size > 0 && b == NULL)) {
        free(b);
        return 0;
    }
    *m = was;
    m->images = NULL;
    m->nimages = 0;
#define GET_ARRAY(what, count, each) m->what = get_array(&in, sizeof(*m->what) * (size_t)(count) * each);
    MESH_ARRAYS(GET_ARRAY)
#undef GET_ARRAY
    m->images = was.nimages > 0 ? calloc((size_t)was.nimages, sizeof(*m->images)) : NULL;
    for (i = 0; i < was.nimages && !in.bad && m->images != NULL; i++) {
        uint64_t at;

        get(&in, &at, sizeof(at));
        in.bad |= at != 0 && !image_get(at, &m->images[i]);
        m->nimages++;
    }
    for (t3 = 0; !in.bad && m->tri != NULL && t3 < m->ntri * 3; t3++) {
        in.bad = m->tri[t3] >= (uint32_t)m->nvert;
    }
    if (in.bad || (was.nimages > 0 && m->images == NULL)) {
        free(b);
        remaster_mesh_free(m);
        return 0;
    }
    if (size > 0) {
        memcpy(beside, b, size);
    }
    free(b);
    return 1;
}

/* A model that's another line's this time (model.c, same), so not asked for: it's still a line's, and kept on with its pictures if
   it's there (save). NULL for a line that isn't kept */
void prepared_want(const char *key) {
    const Thing *t = key != NULL ? find(name_of("mesh", key)) : NULL;
    RemasterMesh was;
    uint64_t size;
    In in;
    int i;

    if (t == NULL) {
        return;
    }
    in.b = t->data, in.n = t->size, in.bad = 0;
    get(&in, &was, sizeof(was));
    /* (past what's beside it and each of its arrays, to its pictures' sums) */
    for (i = 0; i < 1 + MESH_ARRAY_COUNT && !in.bad; i++) {
        get(&in, &size, sizeof(size));
        in.bad |= size > in.n;
        if (!in.bad) {
            in.b += (size_t)size;
            in.n -= (size_t)size;
        }
    }
    for (i = 0; i < was.nimages && !in.bad; i++) {
        get(&in, &size, sizeof(size));
        if (!in.bad && size != 0) {
            find(size);
        }
    }
}

/* --- moves --- */

void prepared_move_keep(const char *key, const RemasterMove *m) {
    Out o = { 0 };

    if (find(name_of("move", key)) != NULL) {
        return;
    }
    put(&o, m, sizeof(*m));
    put_array(&o, m->name, sizeof(*m->name) * (size_t)m->tracks);
    put_array(&o, m->pose, sizeof(float) * 7 * (size_t)m->tracks * (size_t)m->frames);
    keep(name_of("move", key), &o);
}

int prepared_move(const char *key, RemasterMove *m) {
    const Thing *t = find(name_of("move", key));
    In in;

    if (t == NULL) {
        return 0;
    }
    in.b = t->data, in.n = t->size, in.bad = 0;
    get(&in, m, sizeof(*m));
    m->name = NULL;
    m->pose = NULL;
    if (!in.bad && m->tracks > 0 && m->frames > 0) {
        m->name = get_array(&in, sizeof(*m->name) * (size_t)m->tracks);
        m->pose = get_array(&in, sizeof(float) * 7 * (size_t)m->tracks * (size_t)m->frames);
    }
    if (in.bad || m->pose == NULL) {
        havok_free(m);
        memset(m, 0, sizeof(*m));
        return 0;
    }
    return 1;
}
