/* Where the player's Nitro-Fueled files are, and the launcher's row that asks (nitrofolder.h). */
#include <string.h>

#include <SDL3/SDL.h>

#include "../platform/folders.h"
#include "nitrofolder.h"

const char *nitro_folder(void) {
    static char path[1024];

    if (path[0] == '\0') {
        char note[1100];

        SDL_snprintf(path, sizeof(path), "%sremaster/nitro/", folders_user());
        if (!SDL_GetPathInfo(path, NULL)) {
            SDL_CreateDirectory(path);
        }
        SDL_snprintf(note, sizeof(note), "%sPUT NITRO-FUELED FILES HERE.txt", path);
        if (!SDL_GetPathInfo(note, NULL)) {
            static const char Text[] =
                "The remaster (a beta) draws the game with models from your own copy of Crash Team Racing\r\n"
                "Nitro-Fueled, the PlayStation 4 game with its 1.21 update. It needs that game's archives folder,\r\n"
                "unpacked: the one with some 400 .pak files in it (a disc or a .pkg can't be read as it is).\r\n"
                "\r\n"
                "1. Leave that folder where it is, and pick it in the launcher: SETTINGS, GAME, NITRO-FUELED FOLDER.\r\n"
                "   If the update is in a folder apart, pick its archives folder the same way after.\r\n"
                "2. Turn on REMASTER (BETA), the row above it.\r\n"
                "3. F3 swaps between the original and the remaster as you play.\r\n"
                "\r\n"
                "The files are only read, never changed. Whatever isn't found stays as the original.\r\n"
                "What's made from them is kept in the prepared folder beside this one, to load quickly. It can be\r\n"
                "deleted: it's made again when it's needed.\r\n"
                "The folders picked are kept in folders.txt here, a path a line, which can be written by hand too.\r\n";
            SDL_IOStream *io = SDL_IOFromFile(note, "wb");

            if (io != NULL) {
                SDL_WriteIO(io, Text, sizeof(Text) - 1);
                SDL_CloseIO(io);
            }
        }
    }
    return path;
}

char *nitro_folders_text(const char *dir) {
    char path[NITRO_PATH + 16];

    SDL_snprintf(path, sizeof(path), "%sfolders.txt", dir);
    return SDL_LoadFile(path, NULL);
}

int nitro_next_folder(const char **at, char folder[NITRO_PATH]) {
    while (*at != NULL && **at != '\0') {
        const char *line = *at;
        size_t n = strcspn(line, "\r\n");

        *at = line + n;
        *at += strspn(*at, "\r\n");
        if (n >= 3 && memcmp(line, "\xEF\xBB\xBF", 3) == 0) { /* an editor's mark that the file is UTF-8 */
            line += 3;
            n -= 3;
        }
        while (n > 0 && (line[n - 1] == ' ' || line[n - 1] == '\t')) {
            n--;
        }
        if (n >= 2 && line[0] == '"' && line[n - 1] == '"') { /* as Explorer's Copy as path has it */
            line++;
            n -= 2;
        }
        if (n == 0 || n + 2 >= NITRO_PATH || line[0] == '#' || line[0] == ';') {
            continue;
        }
        SDL_snprintf(folder, NITRO_PATH, "%.*s%s", (int)n, line, line[n - 1] == '/' || line[n - 1] == '\\' ? "" : "/");
        return 1;
    }
    return 0;
}

/* --- what's in a folder --- */

typedef struct {
    int paks;   /* its archives */
    int others; /* those that aren't the update's own (update.pak, update2.pak, update_hub.pak...) */
    int base, update; /* one that only the game has, and the one of the update's that the later drivers are in */
} Found;

/* As nitro.c lists them: the archives in it, and in an "archives" folder in it */
static SDL_EnumerationResult SDLCALL count_one(void *ud, const char *dir, const char *name) {
    Found *f = ud;
    size_t n = strlen(name);

    if (n > 4 && SDL_strcasecmp(name + n - 4, ".pak") == 0) {
        f->paks++;
        f->others += SDL_strncasecmp(name, "update", 6) != 0;
        f->base |= SDL_strcasecmp(name, "permanent.pak") == 0;
        f->update |= SDL_strcasecmp(name, "update2.pak") == 0;
    } else if (SDL_strcasecmp(name, "archives") == 0) {
        char path[NITRO_PATH];

        SDL_snprintf(path, sizeof(path), "%s%s/", dir, name);
        SDL_EnumerateDirectory(path, count_one, f);
    }
    return SDL_ENUM_CONTINUE;
}

static Found look_in(const char *folder) {
    Found f = { 0, 0, 0, 0 };

    SDL_EnumerateDirectory(folder, count_one, &f);
    return f;
}

static SDL_EnumerationResult SDLCALL stamp_one(void *ud, const char *dir, const char *name) {
    uint64_t *sum = ud;
    size_t n = strlen(name);
    char path[NITRO_PATH];

    if (n > 4 && SDL_strcasecmp(name + n - 4, ".pak") == 0) {
        SDL_PathInfo info;
        uint64_t h = 0xCBF29CE484222325ULL;
        size_t i;

        SDL_snprintf(path, sizeof(path), "%s%s", dir, name);
        if (SDL_GetPathInfo(path, &info)) {
            for (i = 0; i < n; i++) {
                h = (h ^ (uint64_t)SDL_tolower((unsigned char)name[i])) * 0x100000001B3ULL;
            }
            h = (h ^ info.size) * 0x9E3779B97F4A7C15ULL;
            h = (h ^ (h >> 32) ^ (uint64_t)info.modify_time) * 0x9E3779B97F4A7C15ULL;
            *sum += h ^ (h >> 32); /* (whatever order they're listed in) */
        }
    } else if (SDL_strcasecmp(name, "archives") == 0) {
        SDL_snprintf(path, sizeof(path), "%s%s/", dir, name);
        SDL_EnumerateDirectory(path, stamp_one, sum);
    }
    return SDL_ENUM_CONTINUE;
}

uint64_t nitro_stamp(uint64_t from) {
    char folder[NITRO_PATH];
    char *text = nitro_folders_text(nitro_folder());
    const char *at = text;

    SDL_EnumerateDirectory(nitro_folder(), stamp_one, &from);
    while (nitro_next_folder(&at, folder)) {
        SDL_EnumerateDirectory(folder, stamp_one, &from);
    }
    SDL_free(text);
    return from;
}

static int Status = -1;

int nitro_status(void) {
    static Uint64 looked;
    char folder[NITRO_PATH];
    char *text;
    const char *at;
    Found all;

    if (Status > NITRO_NONE || (Status == NITRO_NONE && SDL_GetTicks() - looked < 2000)) {
        return Status;
    }
    all = look_in(nitro_folder());
    at = text = nitro_folders_text(nitro_folder());
    while (nitro_next_folder(&at, folder)) {
        Found f = look_in(folder);

        all.paks += f.paks;
        all.base |= f.base;
        all.update |= f.update;
    }
    SDL_free(text);
    looked = SDL_GetTicks();
    Status = all.paks == 0 ? NITRO_NONE : all.base && all.update ? NITRO_ALL : NITRO_PART;
    return Status;
}

static void add_where(char *out, size_t size, const char *folder) {
    size_t from = strlen(out);

    if (look_in(folder).paks == 0) {
        return;
    }
    SDL_snprintf(out + from, size - from, "%s%s", from > 0 ? "\n" : "", folder);
    from = strlen(out);
    if (from > 0 && (out[from - 1] == '/' || out[from - 1] == '\\')) {
        out[from - 1] = '\0';
    }
}

void nitro_where(char *out, size_t size) {
    static char said[3 * NITRO_PATH];
    static int of = -1; /* (kept: a page shows it every frame) */

    if (nitro_status() != of || Status == NITRO_NONE) {
        char folder[NITRO_PATH];
        char *text = nitro_folders_text(nitro_folder());
        const char *at = text;

        said[0] = '\0';
        while (Status != NITRO_NONE && nitro_next_folder(&at, folder)) {
            add_where(said, sizeof(said), folder);
        }
        if (Status != NITRO_NONE && said[0] == '\0') {
            add_where(said, sizeof(said), nitro_folder());
        }
        SDL_free(text);
        of = Status;
    }
    SDL_strlcpy(out, said, size);
}

/* --- picking one --- */

static char Picked[NITRO_PATH], Pretend[NITRO_PATH];
static SDL_AtomicInt PickedReady;

/* (the chooser may answer on another thread) */
static void SDLCALL picked(void *userdata, const char *const *list, int filter) {
    (void)userdata;
    (void)filter;
    if (list != NULL && list[0] != NULL && !SDL_GetAtomicInt(&PickedReady)) {
        SDL_strlcpy(Picked, list[0], sizeof(Picked) - 1);
        SDL_SetAtomicInt(&PickedReady, 1);
    }
}

void nitro_choose_pretend(const char *path) {
    SDL_strlcpy(Pretend, path, sizeof(Pretend));
}

void nitro_choose(void *window) {
    if (window != NULL) {
        SDL_ShowOpenFolderDialog(picked, NULL, window, NULL, false);
    } else if (Pretend[0] != '\0') {
        const char *const list[] = { Pretend, NULL };

        picked(NULL, list, 0);
    }
}

int nitro_take(void) {
    char folder[NITRO_PATH], path[NITRO_PATH + 16];
    const char *at;
    char *text, *out;
    size_t size, n;
    Found new;
    int saved;

    if (!SDL_GetAtomicInt(&PickedReady)) {
        return 0;
    }
    n = strlen(Picked);
    if (n > 0 && Picked[n - 1] != '/' && Picked[n - 1] != '\\') {
        SDL_strlcat(Picked, "/", sizeof(Picked));
    }
    new = look_in(Picked);
    if (new.paks == 0) {
        SDL_SetAtomicInt(&PickedReady, 0);
        return NITRO_EMPTY;
    }
    /* the pick first, then those there were but for the one it's in place of. A folder that isn't there now (a drive that's not
       plugged in) stays, after it */
    text = nitro_folders_text(nitro_folder());
    size = strlen(Picked) + (text != NULL ? 2 * strlen(text) : 0) + 16;
    out = SDL_malloc(size);
    if (out == NULL) {
        SDL_free(text);
        SDL_SetAtomicInt(&PickedReady, 0);
        return NITRO_UNSAVED;
    }
    SDL_snprintf(out, size, "%s\r\n", Picked);
    for (at = text; nitro_next_folder(&at, folder);) {
        Found f = look_in(folder);

        if (SDL_strcasecmp(folder, Picked) != 0 && (f.paks == 0 || (f.others > 0) != (new.others > 0))) {
            n = strlen(out);
            SDL_snprintf(out + n, size - n, "%s\r\n", folder);
        }
    }
    SDL_snprintf(path, sizeof(path), "%sfolders.txt", nitro_folder());
    saved = SDL_SaveFile(path, out, strlen(out));
    SDL_free(text);
    SDL_free(out);
    SDL_SetAtomicInt(&PickedReady, 0);
    Status = -1;
    return saved ? NITRO_TAKEN : NITRO_UNSAVED;
}
