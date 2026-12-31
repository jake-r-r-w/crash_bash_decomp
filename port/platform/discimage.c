/* Pulls the game's archive out of the player's own disc image, for the first time it runs: a .cue with its .bin, a raw .bin or an .iso. Only
 * the one file is read, by the disc's own ISO 9660 directories. SDL's file calls, so a path can hold any characters. The USA disc's is
 * copied as it is; the European disc's (SCES-02834) is made into one the USA game reads as it's read (paldata.c). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>
#include "platform.h"
#include "folders.h"
#include "paldata.h"

#define SECTOR_BYTES 2048
#define RAW_SECTOR_BYTES 2352
#define VOLUME_SECTOR 16

typedef struct {
    SDL_IOStream *io;
    int stride;   /* bytes a sector takes up in the file */
    int skip;     /* bytes before its data */
} Disc;

typedef struct {
    uint32_t sector, size;
} DiscFile;

static int read_at(Disc *d, Sint64 at, void *buf, size_t size) {
    return SDL_SeekIO(d->io, at, SDL_IO_SEEK_SET) == at && SDL_ReadIO(d->io, buf, size) == size;
}

static int read_sector(Disc *d, uint32_t sector, void *buf) {
    return read_at(d, (Sint64)sector * d->stride + d->skip, buf, SECTOR_BYTES);
}

/* paldata.c's reader: bytes of the European archive, by its sectors on the disc */
typedef struct {
    Disc *disc;
    DiscFile file;
} DiscDat;

static int read_dat_bytes(void *ctx, uint64_t at, void *buf, size_t size) {
    DiscDat *dd = ctx;
    uint8_t sector[SECTOR_BYTES], *out = buf;

    if (at + size > dd->file.size) {
        return 0;
    }
    while (size > 0) {
        uint32_t s = (uint32_t)(at / SECTOR_BYTES), off = (uint32_t)(at % SECTOR_BYTES);
        size_t n = SECTOR_BYTES - off < size ? SECTOR_BYTES - off : size;

        if (!read_sector(dd->disc, dd->file.sector + s, sector)) {
            return 0;
        }
        memcpy(out, sector + off, n);
        out += n;
        at += n;
        size -= n;
    }
    return 1;
}

static uint32_t le32(const uint8_t *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Whether a directory record's name is this one, going without the version after its semicolon. */
static int same_name(const uint8_t *name, int len, const char *want) {
    int i;

    for (i = 0; i < len && name[i] != ';'; i++) {
        if (want[i] == 0 || SDL_toupper(name[i]) != want[i]) {
            return 0;
        }
    }
    return want[i] == 0;
}

static int find_in(Disc *d, const DiscFile *dir, const char *name, DiscFile *out) {
    uint8_t sector[SECTOR_BYTES];
    uint32_t done;

    for (done = 0; done < dir->size; done += SECTOR_BYTES) {
        int at = 0;

        if (!read_sector(d, dir->sector + done / SECTOR_BYTES, sector)) {
            return 0;
        }
        /* a record doesn't cross a sector: a length of 0 is the rest of this one unused */
        while (at + 33 < SECTOR_BYTES && sector[at] != 0) {
            const uint8_t *rec = sector + at;

            if (same_name(rec + 33, rec[32], name)) {
                out->sector = le32(rec + 2);
                out->size = le32(rec + 10);
                return 1;
            }
            at += rec[0];
        }
    }
    return 0;
}

/* The shape of the file: raw sectors with their headers, or just the data. */
static int open_disc(Disc *d) {
    static const uint8_t Sync[12] = { 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0 };
    uint8_t head[SECTOR_BYTES]; /* a whole sector: read_sector fills one */

    if (read_at(d, (Sint64)VOLUME_SECTOR * RAW_SECTOR_BYTES, head, sizeof(head)) && memcmp(head, Sync, sizeof(Sync)) == 0) {
        d->stride = RAW_SECTOR_BYTES;
        d->skip = head[15] == 2 ? 24 : 16;
    } else {
        d->stride = SECTOR_BYTES;
        d->skip = 0;
    }
    return read_sector(d, VOLUME_SECTOR, head) && memcmp(head + 1, "CD001", 5) == 0;
}

/* A .cue names the file that holds the disc, next to itself. Returns what to open. */
static char *image_file(const char *image) {
    size_t len = strlen(image), size = 0;
    char *text, *at, *end, *dup;
    const char *slash;

    if (len < 4 || SDL_strcasecmp(image + len - 4, ".cue") != 0) {
        return SDL_strdup(image);
    }
    text = SDL_LoadFile(image, &size);
    if (text == NULL) {
        return NULL;
    }
    at = SDL_strcasestr(text, "FILE");
    at = at != NULL ? strchr(at, '"') : NULL;
    end = at != NULL ? strchr(at + 1, '"') : NULL;
    if (end == NULL) {
        SDL_free(text);
        return NULL;
    }
    *end = 0;
    slash = SDL_strrchr(image, '/');
    if (SDL_strrchr(image, '\\') > slash) {
        slash = SDL_strrchr(image, '\\');
    }
    if (SDL_asprintf(&dup, "%.*s%s", slash != NULL ? (int)(slash + 1 - image) : 0, image, at + 1) < 0) {
        dup = NULL;
    }
    /* Windows finds it whatever the case of its name in the cue sheet, so cue sheets don't always have it right: elsewhere, look for it so */
    if (dup != NULL && !SDL_GetPathInfo(dup, NULL)) {
        char *folder = SDL_strndup(image, slash != NULL ? (size_t)(slash + 1 - image) : 0);
        int count = 0;
        char **names = folder != NULL ? SDL_GlobDirectory(folder[0] != 0 ? folder : "./", at + 1, SDL_GLOB_CASEINSENSITIVE, &count) : NULL;

        if (names != NULL && count > 0) {
            SDL_free(dup);
            if (SDL_asprintf(&dup, "%s%s", folder, names[0]) < 0) {
                dup = NULL;
            }
        }
        SDL_free(names);
        SDL_free(folder);
    }
    SDL_free(text);
    return dup;
}

/* --- the game's own copy of the European disc's files --- */

/* Where it is for data at out (or its PATH.new, remake.c): disc/ beside it, to SDL_free */
static char *kept_path(const char *out, const char *name) {
    const char *end = SDL_strrchr(out, '/') > SDL_strrchr(out, '\\') ? SDL_strrchr(out, '/') : SDL_strrchr(out, '\\');
    char *path = NULL;

    return SDL_asprintf(&path, "%.*sdisc/%s", (int)(end != NULL ? end - out + 1 : 0), out, name) >= 0 ? path : NULL;
}

char *disc_kept(const char *out) {
    char *path = kept_path(out, "CRASHBSH.DAT");

    if (path != NULL && !SDL_GetPathInfo(path, NULL)) {
        SDL_free(path);
        path = NULL;
    }
    return path;
}

static int write_whole(const char *path, const void *bytes, size_t size) {
    return SDL_SaveFile(path, bytes, size);
}

/* The European disc's archive and program file as they are, kept beside the data made from them, so that an update that reads more of them
   makes the data again by itself, with the disc's image long gone (the user's word, 2026-12-31: a player should only have to play). The
   archive last, and under another name till it's whole, so if it's there, all of it is. 1 if it's there */
static int keep_disc(DiscDat *dd, const uint8_t *program, size_t program_size, const char *out) {
    enum { CHUNK = 1024 * 1024 };
    char *exe = kept_path(out, "SCES_028.34"), *dat = kept_path(out, "CRASHBSH.DAT"), *part = kept_path(out, "CRASHBSH.DAT.part"), *folder = kept_path(out, "");
    uint8_t *buf = malloc(CHUNK);
    SDL_IOStream *to = NULL;
    SDL_PathInfo info;
    uint64_t at;
    int ok = 0;

    if (exe == NULL || dat == NULL || part == NULL || folder == NULL || buf == NULL) {
        goto done;
    }
    if (SDL_GetPathInfo(dat, &info) && info.size == dd->file.size) {
        ok = 1;
        goto done;
    }
    folder[SDL_strlen(folder) - 1] = 0;
    if (!SDL_CreateDirectory(folder) || (program != NULL && !write_whole(exe, program, program_size)) || (to = SDL_IOFromFile(part, "wb")) == NULL) {
        goto done;
    }
    for (at = 0, ok = 1; ok && at < dd->file.size; at += CHUNK) {
        size_t n = dd->file.size - at < CHUNK ? (size_t)(dd->file.size - at) : CHUNK;

        ok = read_dat_bytes(dd, at, buf, n) && SDL_WriteIO(to, buf, n) == n;
    }
    ok = SDL_CloseIO(to) && ok;
    ok = ok && SDL_RenamePath(part, dat);
    if (!ok) {
        SDL_RemovePath(part);
    }
done:
    if (!ok) {
        printf("data: no copy of the disc's files is kept (%s)\n", SDL_GetError());
    }
    free(buf);
    SDL_free(exe);
    SDL_free(dat);
    SDL_free(part);
    SDL_free(folder);
    return ok;
}

/* The European disc in an opened image: its archive's file and its program's bytes, to free (NULL if it can't be read) */
static uint8_t *read_program(Disc *d, const DiscFile *exe) {
    uint8_t *program = malloc(exe->size), sector[SECTOR_BYTES];
    uint32_t at;

    for (at = 0; program != NULL && at < exe->size; at += SECTOR_BYTES) {
        if (!read_sector(d, exe->sector + at / SECTOR_BYTES, sector)) {
            free(program);
            return NULL;
        }
        memcpy(program + at, sector, exe->size - at < SECTOR_BYTES ? exe->size - at : SECTOR_BYTES);
    }
    return program;
}

int disc_keep(const char *image, const char *out) {
    uint8_t volume[SECTOR_BYTES], *program;
    char *file = image_file(image);
    DiscFile root, folder, exe;
    DiscDat dd;
    Disc d;
    int ok = 0;

    d.io = file != NULL ? SDL_IOFromFile(file, "rb") : NULL;
    SDL_free(file);
    if (d.io == NULL) {
        return 0;
    }
    dd.disc = &d;
    if (open_disc(&d) && read_sector(&d, VOLUME_SECTOR, volume)) {
        root.sector = le32(volume + 156 + 2);
        root.size = le32(volume + 156 + 10);
        if (find_in(&d, &root, "SCES_028.34", &exe) && find_in(&d, &root, "CRASHBSH", &folder) && find_in(&d, &folder, "CRASHBSH.DAT", &dd.file)
            && pal_is_size(dd.file.size) && (program = read_program(&d, &exe)) != NULL) {
            ok = keep_disc(&dd, program, exe.size, out);
            free(program);
        }
    }
    SDL_CloseIO(d.io);
    return ok;
}

const char *disc_extract(const char *image, const char *out) {
    return disc_extract_progress(image, out, NULL);
}

const char *disc_extract_progress(const char *image, const char *out, void (*progress)(double done)) {
    uint8_t volume[SECTOR_BYTES], buf[SECTOR_BYTES];
    const char *problem = NULL;
    char *file = image_file(image);
    char *temp = NULL;
    SDL_IOStream *to = NULL;
    Disc d;
    DiscFile root, folder, dat, exe;
    uint32_t done;

    if (file == NULL) {
        return "That cue sheet can't be read, or doesn't say where its disc is.";
    }
    d.io = SDL_IOFromFile(file, "rb");
    SDL_free(file);
    if (d.io == NULL) {
        return "That file can't be opened. If it's a .cue, its .bin needs to be next to it.";
    }
    if (!open_disc(&d) || !read_sector(&d, VOLUME_SECTOR, volume)) {
        problem = "That doesn't look like a disc image this can read. It takes a .cue with its .bin, a raw .bin or an .iso.";
        goto done;
    }
    root.sector = le32(volume + 156 + 2);
    root.size = le32(volume + 156 + 10);
    if (!find_in(&d, &root, "CRASHBSH", &folder) || !find_in(&d, &folder, "CRASHBSH.DAT", &dat)) {
        problem = "That disc isn't Crash Bash: it has no CRASHBSH.DAT.";
        goto done;
    }
    if (!find_in(&d, &root, "SCUS_945.70", &exe)) {
        DiscDat dd = { &d, dat };

        if (find_in(&d, &root, "SCES_028.34", &exe) && pal_is_size(dat.size)) {
            /* the European disc: its files, in the USA's order */
            printf("data: the European disc (SCES-02834), made into the USA game's\n");
            /* its program file too, for the words only it has */
            uint8_t *program = read_program(&d, &exe);

            problem = pal_convert(read_dat_bytes, &dd, program, program != NULL ? exe.size : 0, out, progress);
            /* and what it's from kept, so that an update whose tables differ makes it again from there by itself (main.c): the image if
               there's no room for a copy */
            if (problem == NULL) {
                char *kept;

                /* (the image first: stopped while the copy's made, the next start makes it from there) */
                pal_remember_source(out, image);
                kept = keep_disc(&dd, program, program != NULL ? exe.size : 0, out) ? disc_kept(out) : NULL;

                pal_remember_source(out, kept != NULL ? kept : image);
                SDL_free(kept);
            }
            free(program);
            goto done;
        }
        problem = "That's another version of Crash Bash. Only the USA (SCUS-94570) and European (SCES-02834) versions are supported.";
        goto done;
    }
    /* a stopped copy mustn't look like the data next time */
    if (SDL_asprintf(&temp, "%s.part", out) < 0) {
        temp = NULL;
    }
    to = temp != NULL ? SDL_IOFromFile(temp, "wb") : NULL;
    if (to == NULL) {
        problem = "The data can't be written. Is the disk full?";
        goto done;
    }
    for (done = 0; done < dat.size; done += SECTOR_BYTES) {
        size_t want = dat.size - done < SECTOR_BYTES ? dat.size - done : SECTOR_BYTES;

        if (progress != NULL && done % (SECTOR_BYTES * 1024) == 0) {
            progress((double)done / dat.size);
        }

        if (!read_sector(&d, dat.sector + done / SECTOR_BYTES, buf)) {
            problem = "The disc image ends early: it may be damaged.";
            goto done;
        }
        if (SDL_WriteIO(to, buf, want) != want) {
            problem = "The data can't be written. Is the disk full?";
            goto done;
        }
    }
    if (!SDL_CloseIO(to)) {
        problem = "The data can't be written. Is the disk full?";
    }
    to = NULL;
    if (problem == NULL && !SDL_RenamePath(temp, out)) {
        problem = "The data can't be put in place.";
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
    SDL_CloseIO(d.io);
    return problem;
}

/* The file dialog answers from its own thread. NoDialog: there wasn't one to show (on Linux it needs a desktop portal or zenity). */
static SDL_AtomicInt Answered;
static char *Chosen;
static int NoDialog;

static void SDLCALL file_chosen(void *unused, const char *const *files, int filter) {
    (void)unused;
    (void)filter;
    Chosen = files != NULL && files[0] != NULL ? SDL_strdup(files[0]) : NULL;
    if (files == NULL) {
        fprintf(stderr, "No file dialog: %s\n", SDL_GetError());
        NoDialog = 1;
    }
    SDL_SetAtomicInt(&Answered, 1);
}

static char *ask_for_image(void) {
    static const SDL_DialogFileFilter Filters[] = {
        { "Disc images (.cue, .iso, .bin, .img)", "cue;iso;bin;img" },
        { "All files", "*" },
    };

    SDL_SetAtomicInt(&Answered, 0);
    Chosen = NULL;
#ifdef SDL_PLATFORM_ANDROID
    /* Android's chooser filters by type, and has no type for a disc image's .bin, so it offers every file */
    (void)Filters;
    SDL_ShowOpenFileDialog(file_chosen, NULL, NULL, NULL, 0, NULL, false);
#else
    SDL_ShowOpenFileDialog(file_chosen, NULL, NULL, Filters, SDL_arraysize(Filters), NULL, false);
#endif
    while (!SDL_GetAtomicInt(&Answered)) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    return Chosen;
}

/* The first image in this folder that's the right disc: a .cue before the .bin it names. Returns 1 with the data in place. Otherwise
   problem says what was wrong with the last one tried, if there was one. */
static int try_folder(const char *folder, const char *out, const char **problem) {
    static const char *const Patterns[] = { "*.cue", "*.iso", "*.bin", "*.img" };
    size_t p;

    for (p = 0; p < SDL_arraysize(Patterns); p++) {
        int count = 0, i;
        char **names = SDL_GlobDirectory(folder, Patterns[p], SDL_GLOB_CASEINSENSITIVE, &count);

        for (i = 0; names != NULL && i < count; i++) {
            char *path;

            if (SDL_asprintf(&path, "%s%s", folder, names[i]) >= 0) {
                const char *wrong = disc_extract(path, out);

                SDL_free(path);
                if (wrong == NULL) {
                    SDL_free(names);
                    return 1;
                }
                *problem = wrong;
            }
        }
        SDL_free(names);
    }
    return 0;
}

/* --- an image the player has somewhere usual --- */

#define FOUND_MOST 32
typedef struct {
    char *path[FOUND_MOST];
    int n, deeper; /* whether a folder's looked in too, and then for any image */
} Found;

static int ends_with(const char *name, const char *end) {
    size_t n = SDL_strlen(name), e = SDL_strlen(end);

    return n >= e && SDL_strcasecmp(name + n - e, end) == 0;
}

static SDL_EnumerationResult SDLCALL found_one(void *userdata, const char *folder, const char *name) {
    static const char *const Ends[] = { ".cue", ".iso", ".bin", ".img" };
    Found *f = userdata;
    const char *crash = SDL_strcasestr(name, "crash");
    int named = crash != NULL && SDL_strcasestr(crash, "bash") != NULL, i;
    SDL_PathInfo info;
    char *path;

    /* (only what's named for the game is looked at: these are the player's own folders) */
    if (f->n >= FOUND_MOST || (f->deeper && !named) || SDL_asprintf(&path, "%s%s", folder, name) < 0) {
        return SDL_ENUM_CONTINUE;
    }
    if (!SDL_GetPathInfo(path, &info)) {
        SDL_free(path);
        return SDL_ENUM_CONTINUE;
    }
    if (info.type == SDL_PATHTYPE_DIRECTORY && f->deeper) {
        f->deeper = 0;
        SDL_EnumerateDirectory(path, found_one, f);
        f->deeper = 1;
    }
    for (i = 0; info.type == SDL_PATHTYPE_FILE && i < (int)SDL_arraysize(Ends); i++) {
        if (ends_with(name, Ends[i])) {
            f->path[f->n++] = path;
            return SDL_ENUM_CONTINUE;
        }
    }
    SDL_free(path);
    return SDL_ENUM_CONTINUE;
}

int disc_find_usual(const char *out) {
#ifdef SDL_PLATFORM_ANDROID
    (void)out;
    return 0;
#else
    static const SDL_Folder Usual[] = { SDL_FOLDER_DOWNLOADS, SDL_FOLDER_DESKTOP, SDL_FOLDER_DOCUMENTS };
    Found f = { { NULL }, 0, 1 };
    const char *test = SDL_getenv("CRASHBASH_USUAL_FOLDER"); /* a test's in place of the player's */
    int i, cue, got = 0;

    for (i = 0; i < (test != NULL ? 1 : (int)SDL_arraysize(Usual)); i++) {
        const char *folder = test != NULL ? test : SDL_GetUserFolder(Usual[i]);

        if (folder != NULL) {
            SDL_EnumerateDirectory(folder, found_one, &f);
        }
    }
    /* a .cue before the .bin it names */
    for (cue = 1; cue >= 0; cue--) {
        for (i = 0; i < f.n && !got; i++) {
            if (ends_with(f.path[i], ".cue") == cue && disc_extract(f.path[i], out) == NULL) {
                printf("data: from %s, found where images usually are\n", f.path[i]);
                got = 1;
            }
        }
    }
    for (i = 0; i < f.n; i++) {
        SDL_free(f.path[i]);
    }
    return got;
#endif
}

int disc_find_beside(const char *out, const char **problem) {
    const char *base = platform_base_path();

    *problem = NULL;
    if ((base != NULL && try_folder(base, out, problem)) || try_folder("./", out, problem)) {
        return 1;
    }
    /* or where the data's kept, which may be neither */
    {
        const char *end = SDL_strrchr(out, '/') != NULL ? SDL_strrchr(out, '/') : SDL_strrchr(out, '\\');
        char folder[4096];

        if (end == NULL || (size_t)(end - out) + 2 > sizeof(folder)) {
            return 0;
        }
        SDL_strlcpy(folder, out, (size_t)(end - out) + 2);
        return try_folder(folder, out, problem);
    }
}

/* Returns 1 with the data in place, or 0 if the player's chosen to leave. first says what's wrong already, if it's not NULL. */
int disc_first_run(const char *out, const char *first) {
    static const SDL_MessageBoxButtonData Buttons[] = {
        { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Quit" },
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Choose a disc image" },
    };
    SDL_MessageBoxData box;
#ifdef SDL_PLATFORM_ANDROID
    /* On Android a .cue's .bin can't be found from it (the chooser gives one file), and the folder is the app's in shared storage */
    static char android_message[1400], android_none[1400];
    const char *message = android_message;
    const char *base = platform_base_path() != NULL ? platform_base_path() : "";

    /* as a phone's file manager shows it, from Android/data on */
    if (SDL_strstr(base, "Android/data/") != NULL) {
        base = SDL_strstr(base, "Android/data/");
    }

    SDL_snprintf(android_message, sizeof(android_message),
                 "Crash Bash needs the game's data, from your own copy of Crash Bash (USA or Europe).\n\n"
                 "Choose your disc image (the .bin, or an .iso) and it's copied once, so you won't need the image again. "
                 "Or copy CRASHBSH.DAT from the disc to %s on this device.", base);
    SDL_snprintf(android_none, sizeof(android_none),
                 "There's no way to choose a file here. Put your disc image (the .bin, or an .iso) or CRASHBSH.DAT in %s on this "
                 "device, and start it again.", base);
#else
    const char *message = "Crash Bash needs the game's data, from your own copy of Crash Bash (USA or Europe).\n\n"
                          "Choose your disc image (a .cue, .iso or .bin) and it's copied once, so you won't need the image again. "
                          "Or copy CRASHBSH.DAT from the disc into the same folder as this program.";
#endif

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return 0;
    }
    memset(&box, 0, sizeof(box));
    box.flags = SDL_MESSAGEBOX_INFORMATION;
    box.title = "Crash Bash";
    box.numbuttons = SDL_arraysize(Buttons);
    box.buttons = Buttons;
    for (;;) {
        int pressed = 0;
        char *image;
        const char *problem;

        box.message = first != NULL ? first : message;
        first = NULL;
        if (!SDL_ShowMessageBox(&box, &pressed) || pressed != 1) {
            return 0;
        }
        image = ask_for_image();
        if (image == NULL) {
            if (NoDialog) {
#ifdef SDL_PLATFORM_ANDROID
                first = android_none;
#else
                first = "There's no way to choose a file on this system. Put your disc image (a .cue with its .bin, an .iso or a .bin) "
                        "in the same folder as this program, or copy CRASHBSH.DAT there, and start it again.";
#endif
            }
            continue;
        }
        problem = disc_extract(image, out);
        SDL_free(image);
        if (problem == NULL) {
            return 1;
        }
        message = problem;
    }
}
