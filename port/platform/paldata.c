/* The European disc (SCES-02834) for the port, which plays the USA game's C (docs/PORT.md, The European disc).
 *
 * The USA game reads CRASHBSH.DAT through the USA disc's table of its files. The European disc's has the same files in its own order,
 * 844 of the 977 the port reads byte for byte, the rest its own versions (a texture redrawn, a model with a few numbers changed), and
 * more besides: five languages' text and speech. paltable.c, made from both discs by port/pal_table.mjs, says where each USA file is in
 * it. This writes a CRASHBSH.DAT of those files in the USA's order, the English where there are five, with their table at its end, which
 * archive.c reads in place of the USA's. Two of them the code picks pictures from by number, so their pictures are put in the USA's
 * order: the font, which has the accented letters too, and the interface, which hasn't the USA's four player tags (those are clear).
 * Nothing of either game is in the port: only where things are. The whole European file is checked first, by its CRC, so another
 * pressing's isn't made into something wrong. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>
#include "paldata.h"
#include "platform.h"

#define SECTOR 2048
#define CHUNK (1024 * 1024)

int pal_is_size(int64_t size) {
    return size == (int64_t)PalDatSize;
}

static uint16_t u16(const uint8_t *p) {
    return (uint16_t)(p[0] | p[1] << 8);
}

static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/* A texture set's pictures in another order (docs/ASSETS.md, Texture sets): picture i of the new one is the old one's order[i], or, for
   -1, a clear one of the size given; the old ones not named follow in their own order. frames, if not NULL, gives picture i's number of
   frames where it isn't the old one's (0: as it was). Its colours and the rest stay as they were. NULL if it isn't a texture set this can
   do (an animated one names its pictures by number). */
static uint8_t *reorder(const uint8_t *b, uint32_t size, const short *order, int n, const unsigned short *clear, const signed char *frames,
                        uint32_t *out_size) {
    uint32_t images, start, at, i, k, total;
    uint32_t *from, *len;
    uint8_t *used, *out;
    int j;

    if (size < 0x20 || u32(b) != 8 || u32(b + 4) != size || u32(b + 0x18) != 0) {
        return NULL;
    }
    images = u16(b + 8);
    start = 0x0C + u32(b + 0x0C);
    from = calloc(images + 1, sizeof(uint32_t));
    len = calloc(images + 1, sizeof(uint32_t));
    used = calloc(images + 1, 1);
    if (from == NULL || len == NULL || used == NULL) {
        goto fail;
    }
    for (at = start, i = 0; i < images; i++) {
        if (at + 20 > size) {
            goto fail;
        }
        from[i] = at;
        len[i] = 20 + (uint32_t)u16(b + at) * u16(b + at + 2) * 2;
        if (at + len[i] > size) {
            goto fail;
        }
        at += len[i];
    }
    /* the new size: the head, each picture named, the others, and what follows them */
    total = start + (size - at);
    for (j = 0; j < n; j++) {
        if (order[j] >= (int)images) {
            goto fail;
        }
        total += order[j] < 0 ? 20 + (uint32_t)clear[0] * clear[1] * 2 : len[order[j]];
        if (order[j] >= 0) {
            used[order[j]] = 1;
        }
    }
    for (i = 0; i < images; i++) {
        total += used[i] ? 0 : len[i];
    }
    out = malloc(total);
    if (out == NULL) {
        goto fail;
    }
    memcpy(out, b, start);
    k = start;
    for (j = 0; j < n; j++) {
        if (order[j] >= 0) {
            memcpy(out + k, b + from[order[j]], len[order[j]]);
            if (frames != NULL && frames[j] != 0) {
                put32(out + k + 16, (uint32_t)frames[j]);
            }
            k += len[order[j]];
        } else {
            /* a clear one: the first picture's head (its colours and depth), this size, every texel the colour 0, which is clear */
            uint32_t px = (uint32_t)clear[0] * clear[1] * 2;

            memcpy(out + k, b + from[0], 20);
            out[k] = (uint8_t)clear[0];
            out[k + 1] = (uint8_t)(clear[0] >> 8);
            out[k + 2] = (uint8_t)clear[1];
            out[k + 3] = (uint8_t)(clear[1] >> 8);
            memset(out + k + 20, 0, px);
            k += 20 + px;
        }
    }
    for (i = 0; i < images; i++) {
        if (!used[i]) {
            memcpy(out + k, b + from[i], len[i]);
            k += len[i];
        }
    }
    memcpy(out + k, b + at, size - at);
    k += size - at;
    put32(out + 4, k);
    {
        uint32_t count = (uint32_t)n;

        for (i = 0; i < images; i++) {
            count += !used[i];
        }
        out[8] = (uint8_t)count;
        out[9] = (uint8_t)(count >> 8);
    }
    free(from);
    free(len);
    free(used);
    *out_size = k;
    return out;
fail:
    free(from);
    free(len);
    free(used);
    return NULL;
}

static int write_all(SDL_IOStream *to, const void *buf, size_t size) {
    return size == 0 || SDL_WriteIO(to, buf, size) == size;
}

/* A file's bytes, then zeros to as long as it's to be (its languages' longest), then to the end of its last sector */
static int write_file(SDL_IOStream *to, const uint8_t *bytes, uint32_t size, uint32_t as_long, uint64_t *written) {
    static const uint8_t zeros[SECTOR];
    uint32_t pad = as_long - size + (SECTOR - as_long % SECTOR) % SECTOR;

    if (!write_all(to, bytes, size)) {
        return 0;
    }
    while (pad > 0) {
        uint32_t n = pad < SECTOR ? pad : SECTOR;

        if (!write_all(to, zeros, n)) {
            return 0;
        }
        pad -= n;
    }
    *written += (as_long + SECTOR - 1) / SECTOR * SECTOR;
    return 1;
}

/* Which of PalLanguageFiles a USA file is, or -1 */
static int language_file(int entry) {
    int j;

    for (j = 0; j < PalLanguageFileCount; j++) {
        if (PalLanguageFiles[j].entry == entry) {
            return j;
        }
    }
    return -1;
}

/* A file's longest language: what the game is told it is, so every machine's game has the same, whichever its language */
static uint32_t longest(int j) {
    uint32_t most = PalFiles[PalLanguageFiles[j].entry].size;
    int L;

    for (L = 0; L < PAL_LANGUAGES - 1; L++) {
        most = PalLanguageFiles[j].v[L].size > most ? PalLanguageFiles[j].v[L].size : most;
    }
    return most;
}

/* A string at an offset of a blob of the European code: from the program file, or from the archive (its engine or an overlay) */
static int read_word(PalRead read, void *ctx, const uint8_t *exe, size_t exe_size, const PalString *s, int lang, char *out, size_t room) {
    size_t n;

    if (s->sector < 0) {
        if (exe == NULL || s->offs[lang] >= exe_size) {
            return 0;
        }
        for (n = 0; n + 1 < room && s->offs[lang] + n < exe_size && exe[s->offs[lang] + n] != 0; n++) {
            out[n] = (char)exe[s->offs[lang] + n];
        }
    } else {
        uint8_t buf[512];
        size_t want = s->size - s->offs[lang] < sizeof(buf) ? s->size - s->offs[lang] : sizeof(buf);

        if (s->offs[lang] >= s->size || !read(ctx, (uint64_t)s->sector * SECTOR + s->offs[lang], buf, want)) {
            return 0;
        }
        for (n = 0; n + 1 < room && n < want; n++) {
            size_t at = s->offs[lang] + n;
            uint8_t c = buf[n];

            if (s->scrambled && at < PAL_SCRAMBLED) {
                c ^= (at & 1) ? PAL_SCRAMBLE_ODD : PAL_SCRAMBLE_EVEN;
            }
            if (c == 0) {
                break;
            }
            out[n] = (char)c;
        }
    }
    out[n] = 0;
    return 1;
}

/* how many words the last pal_convert left English, for want of the program file */
static int LastMissing;

int pal_last_missing(void) {
    return LastMissing;
}

/* Whether a program file is the European one paltable.c was made from: another's words would be at other places */
static int program_is_known(const uint8_t *exe, size_t size) {
    return exe != NULL && size == PalExeSize && SDL_crc32(0, exe, size) == PalExeCrc;
}

const char *pal_convert(PalRead read, void *ctx, const uint8_t *exe, size_t exe_size, const char *out, void (*progress)(double done)) {
    const char *problem = NULL;
    uint8_t *buf = malloc(CHUNK), *file = NULL;
    uint32_t crc = 0;
    /* the table at the end: each file's sector and size; each language file's entry and its four others' sectors; the hash of what
       made it, where the words are, their counts, the version and the mark */
    size_t table_size = PAL_FILES * 8 + (size_t)PalLanguageFileCount * 20 + 32;
    uint8_t *table = malloc(table_size), *lang = table != NULL ? table + PAL_FILES * 8 : NULL;
    int j, L;
    uint64_t at, written = 0;
    char *temp = NULL;
    SDL_IOStream *to = NULL;
    int e;

    if (buf == NULL || table == NULL) {
        free(buf);
        free(table);
        return "Out of memory.";
    }
    LastMissing = 0;
    if (exe != NULL && !program_is_known(exe, exe_size)) {
        printf("data: that program file isn't the European disc's SCES_028.34 this knows, so its words aren't read from it\n");
        exe = NULL;
        exe_size = 0;
    }
    /* the whole European file, by its CRC: the one paltable.c was made from */
    for (at = 0; at < PalDatSize; at += CHUNK) {
        size_t want = PalDatSize - at < CHUNK ? (size_t)(PalDatSize - at) : CHUNK;

        if (!read(ctx, at, buf, want)) {
            problem = "The European disc's data can't be read: the image may be damaged.";
            goto done;
        }
        crc = SDL_crc32(crc, buf, want);
        if (progress != NULL) {
            progress(0.5 * (double)at / PalDatSize);
        }
    }
    if (crc != PalDatCrc) {
        problem = "That European disc isn't the one this knows (SCES-02834): its data isn't the same. It may be damaged, or another pressing.";
        goto done;
    }
    if (SDL_asprintf(&temp, "%s.part", out) < 0) {
        temp = NULL;
    }
    to = temp != NULL ? SDL_IOFromFile(temp, "wb") : NULL;
    if (to == NULL) {
        problem = "The data can't be written. Is the disk full?";
        goto done;
    }
    /* each USA file, from the European one, a sector apart as in the game's own */
    for (e = 0; e < PAL_FILES; e++) {
        const PalFile *f = &PalFiles[e];
        uint32_t size = f->kind == PAL_NONE ? 0 : f->size, made = size, as_long;
        const uint8_t *bytes;
        uint8_t *redone = NULL;

        file = size != 0 ? malloc(size) : NULL;
        if (size != 0 && (file == NULL || !read(ctx, (uint64_t)f->sector * SECTOR, file, size))) {
            problem = file == NULL ? "Out of memory." : "The European disc's data can't be read: the image may be damaged.";
            goto done;
        }
        bytes = file;
        if (f->kind == PAL_FONT || f->kind == PAL_INTERFACE) {
            redone = f->kind == PAL_FONT ? reorder(file, size, PalFontOrder, PAL_FONT_GLYPHS, PalTagSize, NULL, &made)
                                         : reorder(file, size, PalInterfaceOrder, PAL_INTERFACE_PICTURES, PalTagSize, NULL, &made);
            if (redone == NULL) {
                problem = "The European disc's font or interface isn't as this expects.";
                goto done;
            }
            bytes = redone;
        }
        /* a file with a version for each language is as long as its longest, here and in each language's copy (below) */
        as_long = (j = language_file(e)) >= 0 ? longest(j) : made;
        as_long = as_long > made ? as_long : made; /* the interface, put in the USA's order, is longer than the European's */
        put32(table + e * 8, (uint32_t)(written / SECTOR));
        put32(table + e * 8 + 4, as_long);
        if (!write_file(to, bytes, made, as_long, &written)) {
            free(redone);
            problem = "The data can't be written. Is the disk full?";
            goto done;
        }
        free(redone);
        free(file);
        file = NULL;
        if (progress != NULL && e % 32 == 0) {
            progress(0.5 + 0.5 * e / PAL_FILES);
        }
    }
    /* the other four languages' versions, each as long as its longest, after all of them */
    for (j = 0; j < PalLanguageFileCount; j++) {
        const PalLanguageFile *lf = &PalLanguageFiles[j];

        put32(lang + j * 20, (uint32_t)lf->entry | (uint32_t)lf->kind << 24);
        for (L = 0; L < PAL_LANGUAGES - 1; L++) {
            file = malloc(lf->v[L].size);
            if (file == NULL || !read(ctx, (uint64_t)lf->v[L].sector * SECTOR, file, lf->v[L].size)) {
                problem = file == NULL ? "Out of memory." : "The European disc's data can't be read: the image may be damaged.";
                goto done;
            }
            put32(lang + j * 20 + 4 + L * 4, (uint32_t)(written / SECTOR));
            if (!write_file(to, file, lf->v[L].size, longest(j), &written)) {
                problem = "The data can't be written. Is the disk full?";
                goto done;
            }
            free(file);
            file = NULL;
        }
    }
    /* the words: each one's five languages, English first, one after another, each ending in a zero; one only the program file has, from
       a CRASHBSH.DAT alone, five empty strings (it stays English) */
    {
        uint64_t start = written, size = 0;
        int k;

        for (j = 0; j < PalStringCount; j++) {
            char word[512];
            int have = 1;

            for (L = 0; L < PAL_LANGUAGES && have; L++) {
                have = read_word(read, ctx, exe, exe_size, &PalStrings[j], L, word, sizeof(word));
            }
            for (L = 0; L < PAL_LANGUAGES; L++) {
                if (!have || !read_word(read, ctx, exe, exe_size, &PalStrings[j], L, word, sizeof(word))) {
                    word[0] = 0;
                    LastMissing += L == 0;
                }
                if (!write_all(to, word, strlen(word) + 1)) {
                    problem = "The data can't be written. Is the disk full?";
                    goto done;
                }
                size += strlen(word) + 1;
            }
        }
        k = (int)((SECTOR - size % SECTOR) % SECTOR);
        while (k-- > 0) {
            if (!write_all(to, "", 1)) {
                problem = "The data can't be written. Is the disk full?";
                goto done;
            }
        }
        written += (size + SECTOR - 1) / SECTOR * SECTOR;
        put32(table + table_size - 28, (uint32_t)(start / SECTOR));
        put32(table + table_size - 24, (uint32_t)size);
    }
    /* their table, then the hash of the tables it was made by, its counts, its version and the mark that says it's there */
    put32(table + table_size - 32, pal_table_hash());
    put32(table + table_size - 20, (uint32_t)PalLanguageFileCount);
    put32(table + table_size - 16, PAL_FILES);
    put32(table + table_size - 12, PAL_TABLE_VERSION);
    memcpy(table + table_size - 8, PAL_TABLE_MAGIC, 8);
    if (!write_all(to, table, table_size)) {
        problem = "The data can't be written. Is the disk full?";
        goto done;
    }
    if (!SDL_CloseIO(to)) {
        problem = "The data can't be written. Is the disk full?";
    }
    to = NULL;
    if (problem == NULL && !SDL_RenamePath(temp, out)) {
        problem = "The data can't be put in place.";
    }
    if (problem == NULL && progress != NULL) {
        progress(1);
    }
done:
    if (to != NULL) {
        SDL_CloseIO(to);
    }
    if (temp != NULL) {
        if (problem != NULL) {
            SDL_RemovePath(temp);
        }
        SDL_free(temp);
    }
    free(file);
    free(buf);
    free(table);
    return problem;
}

static int read_file(void *ctx, uint64_t at, void *buf, size_t size) {
    SDL_IOStream *io = ctx;

    return SDL_SeekIO(io, (Sint64)at, SDL_IO_SEEK_SET) == (Sint64)at && SDL_ReadIO(io, buf, size) == size;
}

/* The European program file beside a CRASHBSH.DAT, or a folder up (the disc has CRASHBSH/CRASHBSH.DAT and SCES_028.34 at its root), if
   it's the one paltable.c was made from: to free, or NULL */
static uint8_t *program_beside(const char *dat, size_t *size) {
    static const char *const Names[] = { "SCES_028.34", "sces_028.34", "SCES_028.34;1" };
    static const char *const Up[] = { "", "../" };
    char *folder = SDL_strdup(dat != NULL ? dat : ""), *cut;
    size_t u, n;

    if (folder == NULL) {
        return NULL;
    }
    cut = SDL_strrchr(folder, '/');
    if (SDL_strrchr(folder, '\\') > cut) {
        cut = SDL_strrchr(folder, '\\');
    }
    if (cut != NULL) {
        cut[1] = 0;
    } else {
        folder[0] = 0;
    }
    for (u = 0; u < SDL_arraysize(Up); u++) {
        for (n = 0; n < SDL_arraysize(Names); n++) {
            char *path;
            void *exe;

            if (SDL_asprintf(&path, "%s%s%s", folder, Up[u], Names[n]) < 0) {
                continue;
            }
            exe = SDL_LoadFile(path, size);
            if (exe != NULL && program_is_known(exe, *size)) {
                printf("data: the European program file, %s, for the words only it has\n", path);
                SDL_free(path);
                SDL_free(folder);
                return exe;
            }
            SDL_free(exe);
            SDL_free(path);
        }
    }
    SDL_free(folder);
    return NULL;
}

int pal_program_beside(const char *dat) {
    size_t size;
    uint8_t *exe = program_beside(dat, &size);

    SDL_free(exe);
    return exe != NULL;
}

const char *pal_convert_file(const char *dat, const char *out, void (*progress)(double done)) {
    SDL_IOStream *io = SDL_IOFromFile(dat, "rb");
    const char *problem;
    size_t size = 0;
    uint8_t *exe;

    if (io == NULL) {
        return "The European disc's CRASHBSH.DAT can't be opened.";
    }
    exe = program_beside(dat, &size);
    problem = pal_convert(read_file, io, exe, exe != NULL ? size : 0, out, progress);
    if (problem == NULL) {
        pal_remember_source(out, dat);
    }
    SDL_free(exe);
    SDL_CloseIO(io);
    return problem;
}

/* Where each picture of a texture set is, up to n of them: how many it has, or -1 if it isn't one */
static int picture_places(const uint8_t *b, uint32_t size, uint32_t *at, int n) {
    uint32_t p, i, images;

    if (size < 0x20 || u32(b) != 8) {
        return -1;
    }
    images = u16(b + 8);
    for (p = 0x0C + u32(b + 0x0C), i = 0; i < images; i++) {
        if (p + 20 > size || p + 20 + (uint32_t)u16(b + p) * u16(b + p + 2) * 2 > size) {
            return -1;
        }
        if ((int)i < n) {
            at[i] = p;
        }
        p += 20 + (uint32_t)u16(b + p) * u16(b + p + 2) * 2;
    }
    return (int)images;
}

/* An interface file in the language: the language's interface (the one file the European disc has for each, PAL_WORDS), put in the USA's
   order as the English's is, as long */
static uint8_t *interface_words(const uint8_t *english, uint32_t size) {
    uint8_t *lang, *out = NULL, *made_out;
    uint32_t made = 0;
    int i, n = 0;

    for (i = 0; i < PalLanguageFileCount && PalLanguageFiles[i].kind != PAL_WORDS; i++) {
    }
    if (i == PalLanguageFileCount || (lang = archive_language_copy(PalLanguageFiles[i].entry, &n)) == NULL) {
        return NULL;
    }
    if (n >= 8 && u32(lang + 4) <= (uint32_t)n && (made_out = reorder(lang, u32(lang + 4), PalInterfaceOrder, PAL_INTERFACE_PICTURES,
                                                                       PalTagSize, NULL, &made)) != NULL) {
        if (made <= size && (out = calloc(size, 1)) != NULL) {
            memcpy(out, made_out, made);
            /* the English's models' size, which the game loads them by (dbase_textures_loaded): the language's models are only drawn */
            memcpy(out + 0x14, english + 0x14, 4);
        }
        free(made_out);
    }
    free(lang);
    return out;
}

uint8_t *pal_put_right(int entry, const uint8_t *bytes, uint32_t size, int language) {
    static uint32_t at[512];
    uint8_t *out;
    int i, had;

    if (entry >= 0 && entry < PAL_FILES && PalFiles[entry].kind == PAL_INTERFACE) {
        return language > 0 && language < PAL_LANGUAGES ? interface_words(bytes, size) : NULL;
    }
    if (entry < 0 || entry >= PAL_FILES || PalFiles[entry].kind != PAL_PICTURES || (had = picture_places(bytes, size, at, 512)) <= 0 ||
        had > 512 || (out = malloc(size)) == NULL) {
        return NULL;
    }
    /* its pictures stay in the European order, which its models (083) name them by: the game's code names them by the USA's, which
       pal_mainmenu_picture gives (prims.c). Each USA picture's frames, where the European has its languages' after them (the player tags),
       and the first of those the language's, the same size, with its colours. */
    memcpy(out, bytes, size);
    for (i = 0; i < PAL_PICTURES_COUNT; i++) {
        int j = PalPicturesOrder[i], from = PalPicturesLanguage[i] < 0 ? -1 : PalPicturesLanguage[i] + language;

        if (j < 0 || j >= had) {
            continue;
        }
        if (PalPicturesFrames[i] != 0) {
            put32(out + at[j] + 16, (uint32_t)PalPicturesFrames[i]);
        }
        if (language > 0 && language < PAL_LANGUAGES && from >= 0 && from < had && u16(bytes + at[from]) == u16(bytes + at[j]) &&
            u16(bytes + at[from] + 2) == u16(bytes + at[j] + 2)) {
            memcpy(out + at[j] + 12, bytes + at[from] + 12, 2);
            memcpy(out + at[j] + 20, bytes + at[from] + 20, (size_t)u16(bytes + at[j]) * u16(bytes + at[j] + 2) * 2);
        }
    }
    return out;
}

int pal_mainmenu_picture(int usa) {
    return archive_from_europe() && usa >= 0 && usa < PAL_PICTURES_COUNT && PalPicturesOrder[usa] >= 0 ? PalPicturesOrder[usa] : usa;
}

int pal_warp_frame(int room, int door, int usa) {
    return archive_from_europe() && room >= 0 && room < 5 && door >= 0 && door < 5 ? PalWarpFrames[room][door] : usa;
}

int pal_mainmenu_usa(int picture) {
    int i;

    if (!archive_from_europe()) {
        return picture;
    }
    for (i = 0; i < PAL_PICTURES_COUNT; i++) {
        if (PalPicturesOrder[i] == picture) {
            return i;
        }
    }
    return -1;
}

/* A hash of what pal_convert puts in the data from paltable.c, so that data made by a build whose tables differ in any of it is made
   again (it was a version someone had to raise, and an update's word sets went out without it: issue 21). What's only read as the game
   plays (the font's letters, the warp rooms' screens, the mode text's roots) isn't in it: it needs nothing made again. */
static uint32_t hash_u32(uint32_t h, uint32_t v) {
    uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) };

    return SDL_crc32(h, b, 4);
}

uint32_t pal_table_hash(void) {
    uint32_t h = hash_u32(0, PAL_TABLE_VERSION);
    int i, L;

    h = hash_u32(hash_u32(h, PalDatSize), PalDatCrc);
    for (i = 0; i < PAL_FILES; i++) {
        h = hash_u32(hash_u32(hash_u32(h, PalFiles[i].sector), PalFiles[i].size), PalFiles[i].kind);
    }
    for (i = 0; i < PAL_FONT_GLYPHS; i++) {
        h = hash_u32(h, (uint32_t)PalFontOrder[i]);
    }
    for (i = 0; i < PAL_INTERFACE_PICTURES; i++) {
        h = hash_u32(h, (uint32_t)PalInterfaceOrder[i]);
    }
    h = hash_u32(hash_u32(h, PalTagSize[0]), PalTagSize[1]);
    for (i = 0; i < PalLanguageFileCount; i++) {
        h = hash_u32(hash_u32(h, PalLanguageFiles[i].entry), PalLanguageFiles[i].kind);
        for (L = 0; L < PAL_LANGUAGES - 1; L++) {
            h = hash_u32(hash_u32(h, PalLanguageFiles[i].v[L].sector), PalLanguageFiles[i].v[L].size);
        }
    }
    for (i = 0; i < PalStringCount; i++) {
        h = hash_u32(hash_u32(hash_u32(h, (uint32_t)PalStrings[i].sector), PalStrings[i].size), (uint32_t)PalStrings[i].scrambled);
        for (L = 0; L < PAL_LANGUAGES; L++) {
            h = hash_u32(h, PalStrings[i].offs[L]);
        }
    }
    return h;
}

int pal_is_converted(const char *path) {
    SDL_IOStream *io = path != NULL ? SDL_IOFromFile(path, "rb") : NULL;
    uint8_t tail[32];
    int is = 0;

    if (io != NULL) {
        Sint64 size = SDL_GetIOSize(io);

        /* this build's: its version, and made by the same tables (pal_table_hash); any other is made again */
        is = size >= 32 && SDL_SeekIO(io, size - 32, SDL_IO_SEEK_SET) >= 0 && SDL_ReadIO(io, tail, 32) == 32 &&
             memcmp(tail + 24, PAL_TABLE_MAGIC, 8) == 0 && u32(tail + 20) == PAL_TABLE_VERSION && u32(tail) == pal_table_hash();
        SDL_CloseIO(io);
    }
    return is;
}

/* Where made data was made from (a disc image or a CRASHBSH.DAT), kept beside it in a file of its own (out, then .source), so that an
   update whose tables differ can make it again from there by itself */
static char *source_note(const char *out) {
    char *note = NULL;

    return out != NULL && SDL_asprintf(&note, "%s.source", out) >= 0 ? note : NULL;
}

void pal_remember_source(const char *out, const char *source) {
    char *note = source_note(out), *full = NULL;
    const char *path = source;

    if (note == NULL || source == NULL) {
        SDL_free(note);
        return;
    }
    /* as a whole path: the game may start next time in another folder */
    if (source[0] != '/' && source[0] != '\\' && !(source[0] != 0 && source[1] == ':') && SDL_strstr(source, "://") == NULL) {
        char *here = SDL_GetCurrentDirectory();

        if (here != NULL && SDL_asprintf(&full, "%s%s", here, source) >= 0) {
            path = full;
        }
        SDL_free(here);
    }
    if (!SDL_SaveFile(note, path, SDL_strlen(path))) {
        printf("data: where it was made from can't be kept (%s)\n", note);
    }
    SDL_free(full);
    SDL_free(note);
}

char *pal_source(const char *out) {
    char *note = source_note(out), *text = NULL;
    size_t size = 0;

    if (note != NULL) {
        text = SDL_LoadFile(note, &size);
        SDL_free(note);
    }
    return text;
}

int pal_is_made(const char *path) {
    SDL_IOStream *io = path != NULL ? SDL_IOFromFile(path, "rb") : NULL;
    char mark[8];
    int is = 0;

    if (io != NULL) {
        Sint64 size = SDL_GetIOSize(io);

        is = size >= 16 && SDL_SeekIO(io, size - 8, SDL_IO_SEEK_SET) >= 0 && SDL_ReadIO(io, mark, 8) == 8 && memcmp(mark, PAL_TABLE_MAGIC, 8) == 0;
        SDL_CloseIO(io);
    }
    return is;
}

int pal_missing_words(const char *path) {
    SDL_IOStream *io;
    uint8_t tail[28];
    char *words = NULL;
    uint32_t at, size, i;
    int missing = 0, set = 0, empty = 0;

    if (!pal_is_converted(path) || (io = SDL_IOFromFile(path, "rb")) == NULL) {
        return 0;
    }
    /* the table's last 28 bytes: the words' sector and size, then the counts, the version and the mark (pal_convert) */
    if (SDL_SeekIO(io, SDL_GetIOSize(io) - 28, SDL_IO_SEEK_SET) >= 0 && SDL_ReadIO(io, tail, 28) == 28) {
        at = u32(tail);
        size = u32(tail + 4);
        words = size > 0 && size < 0x100000 ? malloc(size) : NULL;
        if (words != NULL && SDL_SeekIO(io, (Sint64)at * SECTOR, SDL_IO_SEEK_SET) >= 0 && SDL_ReadIO(io, words, size) == size) {
            /* five strings a word, each ending in a zero: a word with all five empty is one only the program file has */
            for (i = 0; i < size; i++) {
                empty += i == 0 || words[i - 1] == 0 ? words[i] == 0 : 0;
                if (words[i] == 0 && ++set == PAL_LANGUAGES) {
                    missing += empty == PAL_LANGUAGES;
                    set = empty = 0;
                }
            }
        }
        free(words);
    }
    SDL_CloseIO(io);
    return missing;
}

int pal_is_file(const char *path) {
    SDL_PathInfo info;

    return path != NULL && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE && pal_is_size((int64_t)info.size);
}

void pal_font_glyphs(int16_t *lookup, uint8_t *flags) {
    int i;

    if (!archive_from_europe()) {
        return;
    }
    for (i = 0; i < PalGlyphCount; i++) {
        lookup[PalGlyphs[i].page * 256 + PalGlyphs[i].code] = (int16_t)(0x3000 | PalGlyphs[i].glyph);
        flags[PalGlyphs[i].page * 256 + PalGlyphs[i].code] = PalGlyphs[i].flags;
    }
}

int pal_mode_text(int language, unsigned *base, const unsigned short **roots) {
    if (!archive_from_europe() || language < 0 || language >= PAL_LANGUAGES) {
        return 0;
    }
    *base = PalModeTextBase;
    *roots = PalModeTextRoots[language];
    return 1;
}

int pal_mode_text_model(int model) {
    int i;

    for (i = 0; i < PalModeTextModelCount; i++) {
        if (PalModeTextModels[i][0] == model) {
            return PalModeTextModels[i][1];
        }
    }
    return model;
}

int pal_mode_text_glyph(int glyph) {
    int i, n = PAL_FONT_GLYPHS;

    for (i = 0; i < PAL_FONT_GLYPHS; i++) {
        if (PalFontOrder[i] == glyph) {
            return i;
        }
    }
    /* one of the European font's own, after the USA's in the made font, in its order */
    for (i = 0; i < glyph; i++) {
        int j, used = 0;

        for (j = 0; j < PAL_FONT_GLYPHS && !used; j++) {
            used = PalFontOrder[j] == i;
        }
        n += !used;
    }
    return n;
}
