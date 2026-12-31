/* The program keeping itself up to date (the user's ask, 2026-12-31: a player should only have to play; docs/PORT.md, Updating itself).
 *
 * As a player's game starts, GitHub is asked in the background for the latest release. A newer one's download for this system is fetched
 * to update/ in the user's folder, checked against the SHA-256 GitHub gives for it, and put in place from the launcher, or as the game next
 * starts if the player was already playing: never under a game. Then the program starts again. Offline, or if anything's amiss, the
 * game plays as it is.
 *
 * Only ever from this repository's releases, over HTTPS (Windows' own WinHTTP; on Linux the system's curl or wget), and nothing about the
 * player or the machine is sent. A file in use can be renamed but not written, on Windows, so each new file is written beside the old one
 * first, and only once all are there does each old one step aside (.old) for it; if one can't, all go back. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#include <zlib.h>
#include "folders.h"
#include "platform.h"
#include "settings.h"
#include "update.h"
#include "zipread.h"
#ifdef SDL_PLATFORM_WINDOWS
#include <windows.h>
#include <winhttp.h>
#elif !defined(SDL_PLATFORM_ANDROID)
#include <sys/stat.h>
#endif

#define REPO "jake-r-r-w/crash_bash_decomp"
#define AGENT "crash-bash-port"
#ifdef SDL_PLATFORM_WINDOWS
#define ASSET "crash-bash-port-%s-windows-x64.zip"
#else
#define ASSET "crash-bash-port-%s-linux-x64.tar.gz"
#endif
#define ANSWER_MOST (4 * 1024 * 1024)   /* GitHub's answer, and a download, are never near these */
#define DOWNLOAD_MOST (200 * 1024 * 1024)
#define FILES_MOST 256
#define VERSION_ROOM 32

static char As[VERSION_ROOM], From[256];
static int Managed;
static char Folder[1100]; /* update/, with its / */
static char Newer[VERSION_ROOM];
static SDL_AtomicInt State, Percent;
static int64_t Expected; /* the download's bytes, as GitHub says */

void update_test_as(const char *version) {
    SDL_strlcpy(As, version, sizeof(As));
}

void update_test_from(const char *url) {
    /* (this PC only: a release comes from nowhere else than GitHub) */
    if (SDL_strncmp(url, "http://127.0.0.1:", 17) == 0) {
        SDL_strlcpy(From, url, sizeof(From));
    }
}

void update_managed(void) {
    Managed = 1;
}

static const char *current(void) {
    return As[0] != 0 ? As : BASH_VERSION;
}

int update_can(void) {
#if defined(SDL_PLATFORM_ANDROID) || defined(SDL_PLATFORM_MACOS)
    return 0;
#elif defined(BASH_UPDATES)
    return !Managed;
#else
    return As[0] != 0 && !Managed; /* a build of one's own isn't replaced by a release */
#endif
}

/* "1.10.0" as three numbers; 0 if it isn't one, exactly */
static int version_parts(const char *s, int v[3]) {
    int i, n;

    for (i = 0; i < 3; i++) {
        for (v[i] = n = 0; *s >= '0' && *s <= '9' && n < 6; s++, n++) {
            v[i] = v[i] * 10 + (*s - '0');
        }
        if (n == 0 || *s != (i < 2 ? '.' : 0)) {
            return 0;
        }
        s += i < 2;
    }
    return 1;
}

static int is_newer(const char *a, const char *b) {
    int x[3], y[3], i;

    if (!version_parts(a, x) || !version_parts(b, y)) {
        return 0;
    }
    for (i = 0; i < 3 && x[i] == y[i]; i++) {
    }
    return i < 3 && x[i] > y[i];
}

/* --- SHA-256 (FIPS 180-4), of a whole file in memory, as 64 letters --- */

static uint32_t turned(uint32_t x, int n) {
    return x >> n | x << (32 - n);
}

static void sha_block(uint32_t h[8], const uint8_t *p) {
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
        0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
        0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
        0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
        0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
        0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
    };
    uint32_t w[64], v[8];
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
    }
    for (; i < 64; i++) {
        w[i] = w[i - 16] + (turned(w[i - 15], 7) ^ turned(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7]
               + (turned(w[i - 2], 17) ^ turned(w[i - 2], 19) ^ w[i - 2] >> 10);
    }
    memcpy(v, h, sizeof(v));
    for (i = 0; i < 64; i++) {
        uint32_t a = v[7] + (turned(v[4], 6) ^ turned(v[4], 11) ^ turned(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
        uint32_t b = (turned(v[0], 2) ^ turned(v[0], 13) ^ turned(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));

        memmove(v + 1, v, sizeof(v[0]) * 7);
        v[4] += a;
        v[0] = a + b;
    }
    for (i = 0; i < 8; i++) {
        h[i] += v[i];
    }
}

static void sha256(const uint8_t *data, size_t size, char out[65]) {
    uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    uint8_t end[128] = { 0 };
    size_t at, rest = size % 64, n = rest < 56 ? 64 : 128;
    int i;

    for (at = 0; at + 64 <= size; at += 64) {
        sha_block(h, data + at);
    }
    memcpy(end, data + at, rest);
    end[rest] = 0x80;
    for (i = 0; i < 8; i++) {
        end[n - 1 - i] = (uint8_t)((uint64_t)size * 8 >> (i * 8));
    }
    for (at = 0; at < n; at += 64) {
        sha_block(h, end + at);
    }
    for (i = 0; i < 8; i++) {
        SDL_snprintf(out + i * 8, 9, "%08x", h[i]);
    }
}

/* --- fetching --- */

static void got(int64_t bytes) {
    if (Expected > 0) {
        SDL_SetAtomicInt(&Percent, (int)(bytes >= Expected ? 100 : bytes * 100 / Expected));
    }
}

#ifdef SDL_PLATFORM_WINDOWS
/* A web address's file to a path: 1, or 0. Redirects are followed, as GitHub's downloads need, but never from HTTPS to HTTP (WinHTTP's
   own rule), and a certificate that's wrong is refused */
static int fetch(const char *url, const char *to, size_t most) {
    static uint8_t buf[64 * 1024];
    wchar_t wide[1024], host[256], path[1024];
    URL_COMPONENTS u;
    HINTERNET session = NULL, server = NULL, ask = NULL;
    SDL_IOStream *io = NULL;
    DWORD status = 0, size = sizeof(status), n;
    size_t total = 0;
    int ok = 0;

    memset(&u, 0, sizeof(u));
    u.dwStructSize = sizeof(u);
    u.lpszHostName = host, u.dwHostNameLength = SDL_arraysize(host);
    u.lpszUrlPath = path, u.dwUrlPathLength = SDL_arraysize(path);
    if (MultiByteToWideChar(CP_UTF8, 0, url, -1, wide, SDL_arraysize(wide)) == 0 || !WinHttpCrackUrl(wide, 0, 0, &u)) {
        return 0;
    }
    session = WinHttpOpen(L"" AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session != NULL) {
        WinHttpSetTimeouts(session, 10000, 10000, 15000, 15000);
        server = WinHttpConnect(session, host, u.nPort, 0);
    }
    if (server != NULL) {
        ask = WinHttpOpenRequest(server, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                 u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
    }
    if (ask != NULL && WinHttpSendRequest(ask, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
        && WinHttpReceiveResponse(ask, NULL)
        && WinHttpQueryHeaders(ask, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size,
                               WINHTTP_NO_HEADER_INDEX)
        && status == 200 && (io = SDL_IOFromFile(to, "wb")) != NULL) {
        for (ok = 1; ok;) {
            n = 0;
            ok = WinHttpReadData(ask, buf, sizeof(buf), &n) && total + n <= most && SDL_WriteIO(io, buf, n) == n;
            if (n == 0) {
                break;
            }
            total += n;
            got((int64_t)total);
        }
    }
    if (!ok) {
        printf("update: %s: status %lu, error %lu\n", url, (unsigned long)status, (unsigned long)GetLastError());
    }
    if (io != NULL) {
        ok = SDL_CloseIO(io) && ok;
    }
    WinHttpCloseHandle(ask);
    WinHttpCloseHandle(server);
    WinHttpCloseHandle(session);
    return ok;
}
#else
/* By the system's curl, else its wget: every desktop Linux has one or the other, and its own certificates */
static int fetch(const char *url, const char *to, size_t most) {
    char limit[32];
    const char *curl[] = { "curl", "-fsSL", "--proto", From[0] != 0 ? "=http" : "=https", "--connect-timeout", "10", "--max-time", "900",
                           "--max-filesize", limit, "-A", AGENT, "-o", to, url, NULL };
    const char *wget[] = { "wget", "-q", "--timeout=15", "--tries=1", "-U", AGENT, "-O", to, url, NULL };
    const char *const *const tools[] = { curl, wget };
    size_t t;

    SDL_snprintf(limit, sizeof(limit), "%llu", (unsigned long long)most);
    for (t = 0; t < SDL_arraysize(tools); t++) {
        SDL_Process *p = SDL_CreateProcess(tools[t], false);
        SDL_PathInfo info;
        int code = -1;

        if (p == NULL) {
            continue;
        }
        while (!SDL_WaitProcess(p, false, &code)) {
            if (SDL_GetPathInfo(to, &info)) {
                got((int64_t)info.size);
            }
            SDL_Delay(100);
        }
        SDL_DestroyProcess(p);
        if (code == 0) {
            return SDL_GetPathInfo(to, &info) && info.size <= most;
        }
        printf("update: %s: %s gave %d\n", url, tools[t][0], code);
    }
    return 0;
}
#endif

/* The string (or number) a JSON name has, the first after p and before end: 0 if there's none. GitHub's answer is GitHub's, so this looks
   for what's wanted of it and reads no more */
static const char *json_value(const char *p, const char *end, const char *name, char *out, size_t room) {
    char want[64];
    size_t n = 0;

    SDL_snprintf(want, sizeof(want), "\"%s\"", name);
    while ((p = SDL_strstr(p, want)) != NULL && (end == NULL || p < end)) {
        p += SDL_strlen(want);
        while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') {
            p++;
        }
        if (*p != ':') {
            continue;
        }
        for (p++; *p == ' ' || *p == '\n' || *p == '\r' || *p == '\t'; p++) {
        }
        if (*p == '"') {
            for (p++; *p != 0 && *p != '"' && *p != '\\' && n + 1 < room; p++) {
                out[n++] = *p;
            }
        } else {
            for (; *p >= '0' && *p <= '9' && n + 1 < room; p++) {
                out[n++] = *p;
            }
        }
        out[n] = 0;
        return p;
    }
    return NULL;
}

/* The release's file for this system in GitHub's answer: its version, SHA-256 and size. 0 if there's nothing newer, or it lacks one */
static int read_release(const char *json, char *version, size_t room, char sha[65], int64_t *size) {
    char tag[VERSION_ROOM + 1], asset[128], name[160], digest[96], bytes[24];
    const char *p, *next;

    if (json_value(json, NULL, "tag_name", tag, sizeof(tag)) == NULL || tag[0] != 'v' || !is_newer(tag + 1, current())) {
        return 0;
    }
    SDL_strlcpy(version, tag + 1, room);
    SDL_snprintf(asset, sizeof(asset), ASSET, version);
    for (p = json; (p = json_value(p, NULL, "name", name, sizeof(name))) != NULL && SDL_strcmp(name, asset) != 0;) {
    }
    if (p == NULL) {
        printf("update: %s has no %s\n", version, asset);
        return 0;
    }
    /* (its own, not the next file's) */
    next = SDL_strstr(p, "\"name\"");
    if (json_value(p, next, "digest", digest, sizeof(digest)) == NULL || SDL_strncmp(digest, "sha256:", 7) != 0 || SDL_strlen(digest) != 71
        || json_value(p, next, "size", bytes, sizeof(bytes)) == NULL) {
        printf("update: %s has no SHA-256 for %s\n", version, asset);
        return 0;
    }
    SDL_strlcpy(sha, digest + 7, 65);
    *size = SDL_strtoll(bytes, NULL, 10);
    return *size > 0 && *size <= DOWNLOAD_MOST;
}

static int right_file(const char *path, const char *sha) {
    size_t size = 0;
    uint8_t *data = SDL_LoadFile(path, &size);
    char is[65] = "";

    if (data != NULL) {
        sha256(data, size, is);
    }
    SDL_free(data);
    return is[0] != 0 && SDL_strcasecmp(is, sha) == 0;
}

static void in_folder(char *out, size_t room, const char *name) {
    SDL_snprintf(out, room, "%s%s", Folder, name);
}

/* Whether the program's folder can be written: a file made there and gone again */
static int can_write(void) {
    char path[1200];

    SDL_snprintf(path, sizeof(path), "%supdate.try", platform_base_path() != NULL ? platform_base_path() : "");
    if (!SDL_SaveFile(path, "", 0)) {
        return 0;
    }
    return SDL_RemovePath(path);
}

static int SDLCALL look(void *unused) {
    char url[512], path[1200], part[1210], asset[128], version[VERSION_ROOM], sha[65], ready[128];
    char *json;
    int newer;

    (void)unused;
    in_folder(path, sizeof(path), "latest.json");
    if (From[0] != 0) {
        SDL_snprintf(url, sizeof(url), "%s/latest", From);
    } else {
        SDL_strlcpy(url, "https://api.github.com/repos/" REPO "/releases/latest", sizeof(url));
    }
    if (!fetch(url, path, ANSWER_MOST)) {
        SDL_RemovePath(path);
        return 0;
    }
    json = SDL_LoadFile(path, NULL);
    SDL_RemovePath(path);
    newer = json != NULL && read_release(json, version, sizeof(version), sha, &Expected);
    SDL_free(json);
    if (!newer) {
        printf("update: %s is the latest\n", current());
        return 0;
    }
    SDL_strlcpy(Newer, version, sizeof(Newer));
    if (!can_write()) {
        printf("update: %s is out, but the program's folder can't be written\n", version);
        SDL_SetAtomicInt(&State, UPDATE_BY_HAND);
        return 0;
    }
    printf("update: fetching %s\n", version);
    SDL_SetAtomicInt(&Percent, 0);
    SDL_SetAtomicInt(&State, UPDATE_FETCHING);
    SDL_snprintf(asset, sizeof(asset), ASSET, version);
    if (From[0] != 0) {
        SDL_snprintf(url, sizeof(url), "%s/%s", From, asset);
    } else {
        SDL_snprintf(url, sizeof(url), "https://github.com/" REPO "/releases/download/v%s/%s", version, asset);
    }
    in_folder(path, sizeof(path), asset);
    SDL_snprintf(part, sizeof(part), "%s.part", path);
    if (!fetch(url, part, DOWNLOAD_MOST) || !right_file(part, sha) || !SDL_RenamePath(part, path)) {
        printf("update: %s didn't come whole: tried again next time\n", version);
        SDL_RemovePath(part);
        SDL_SetAtomicInt(&State, UPDATE_NOTHING);
        return 0;
    }
    SDL_snprintf(ready, sizeof(ready), "%s %s", version, sha);
    in_folder(path, sizeof(path), "ready.txt");
    if (SDL_SaveFile(path, ready, SDL_strlen(ready))) {
        printf("update: %s is ready\n", version);
        SDL_SetAtomicInt(&State, UPDATE_READY);
    } else {
        SDL_SetAtomicInt(&State, UPDATE_NOTHING);
    }
    return 0;
}

/* --- putting it in place --- */

typedef struct {
    char *name; /* under the program's folder, with / */
    uint8_t *bytes;
    size_t size;
    int program; /* may be run, on Linux */
} NewFile;
static NewFile Files[FILES_MOST];
static int NumFiles;

static void files_free(void) {
    while (NumFiles > 0) {
        NumFiles--;
        SDL_free(Files[NumFiles].name);
        free(Files[NumFiles].bytes);
    }
}

/* One more of the download's files, taking bytes: 0 if its name could lead out of the program's folder, or there are too many */
static int file_add(const char *name, uint8_t *bytes, size_t size, int program) {
    if (NumFiles == FILES_MOST || name[0] == 0 || name[0] == '/' || SDL_strstr(name, "..") != NULL || SDL_strpbrk(name, "\\:") != NULL
        || (Files[NumFiles].name = SDL_strdup(name)) == NULL) {
        free(bytes);
        return 0;
    }
    Files[NumFiles].bytes = bytes;
    Files[NumFiles].size = size;
    Files[NumFiles++].program = program;
    return 1;
}

#ifdef SDL_PLATFORM_WINDOWS
static int unpack(const char *path) {
    const char *problem = NULL;
    ZipFile *zip = zip_open(path, &problem);
    int i, ok = zip != NULL;

    for (i = 0; ok && i < zip->count; i++) {
        size_t size = 0;
        uint8_t *bytes = zip_read(zip, i, DOWNLOAD_MOST, &size, &problem);

        ok = bytes != NULL && file_add(zip->entries[i].name, bytes, size, 0);
    }
    if (zip != NULL) {
        zip_close(zip);
    }
    return ok;
}
#else
/* A .tar.gz as package.mjs's tar writes it: every file under one folder, which is the program's */
static int unpack(const char *path) {
    gzFile gz = gzopen(path, "rb");
    uint8_t h[512];
    int ok = gz != NULL;

    while (ok && gzread(gz, h, 512) == 512 && h[0] != 0) {
        char name[101], octal[13];
        size_t size, room;
        uint8_t *bytes;
        const char *in;

        memcpy(name, h, 100);
        name[100] = 0;
        memcpy(octal, h + 124, 12);
        octal[12] = 0;
        size = SDL_strtoul(octal, NULL, 8);
        room = (size + 511) / 512 * 512;
        in = SDL_strchr(name, '/');
        /* (a longer name than the header holds would have a header of its own, 'L' or 'x', and there's none in a release) */
        ok = size <= DOWNLOAD_MOST && in != NULL && (h[156] == '0' || h[156] == 0 || h[156] == '5') && (bytes = malloc(room + 1)) != NULL;
        if (!ok) {
            break;
        }
        ok = room == 0 || gzread(gz, bytes, (unsigned)room) == (int)room;
        if (!ok || h[156] == '5') {
            free(bytes);
        } else {
            memcpy(octal, h + 100, 8);
            octal[8] = 0;
            ok = file_add(in + 1, bytes, size, (SDL_strtoul(octal, NULL, 8) & 0111) != 0);
        }
    }
    if (gz != NULL) {
        gzclose(gz);
    }
    return ok;
}
#endif

/* Every file of it written beside the one it's in place of, then each put there; all back as they were if one can't be. The hero tool's own
   heroes are left alone if they're there: Bobby may have been changed in it */
static int put_in_place(void) {
    const char *base = platform_base_path() != NULL ? platform_base_path() : "";
    char to[1400], fresh[1410], old[1410];
    int i, put = 0, ok = 1;
    SDL_PathInfo info;

    for (i = 0; ok && i < NumFiles; i++) {
        char *slash;

        SDL_snprintf(to, sizeof(to), "%s%s", base, Files[i].name);
        if (SDL_strncmp(Files[i].name, "herotool/heroes/", 16) == 0 && SDL_GetPathInfo(to, &info)) {
            Files[i].name[0] = 0;
            continue;
        }
        SDL_snprintf(fresh, sizeof(fresh), "%s.new", to);
        if ((slash = SDL_strrchr(to, '/')) != NULL && slash > to) {
            *slash = 0;
            SDL_CreateDirectory(to);
        }
        ok = SDL_SaveFile(fresh, Files[i].bytes, Files[i].size);
#if !defined(SDL_PLATFORM_WINDOWS) && !defined(SDL_PLATFORM_ANDROID)
        ok = ok && chmod(fresh, Files[i].program ? 0755 : 0644) == 0;
#endif
    }
    for (i = 0; ok && i < NumFiles; i++) {
        if (Files[i].name[0] == 0) {
            continue;
        }
        SDL_snprintf(to, sizeof(to), "%s%s", base, Files[i].name);
        SDL_snprintf(fresh, sizeof(fresh), "%s.new", to);
        SDL_snprintf(old, sizeof(old), "%s.old", to);
        if (SDL_GetPathInfo(to, &info)) {
            SDL_RemovePath(old);
            ok = SDL_RenamePath(to, old);
        }
        if (ok && !SDL_RenamePath(fresh, to)) {
            SDL_RenamePath(old, to);
            ok = 0;
        }
        put = ok ? i + 1 : put;
    }
    if (!ok) {
        printf("update: it can't be put in place (%s): as it was\n", SDL_GetError());
    }
    for (i = 0; i < NumFiles; i++) {
        if (Files[i].name[0] == 0) {
            continue;
        }
        SDL_snprintf(to, sizeof(to), "%s%s", base, Files[i].name);
        SDL_snprintf(fresh, sizeof(fresh), "%s.new", to);
        SDL_snprintf(old, sizeof(old), "%s.old", to);
        if (!ok) {
            SDL_RemovePath(fresh);
            if (i < put) {
                if (SDL_GetPathInfo(old, NULL)) {
                    SDL_RenamePath(old, to);
                } else {
                    SDL_RemovePath(to);
                }
            }
        } else {
            SDL_RemovePath(old); /* (not a program that's running: it goes at the next start) */
        }
    }
    return ok;
}

/* The programs stepped aside last time */
static void clean(void) {
    static const char *const Programs[] = { "crashbash.exe.old", "herotool/herotool.exe.old", "crashbash.old", "herotool/herotool.old" };
    char path[1200];
    size_t i;

    for (i = 0; i < SDL_arraysize(Programs); i++) {
        SDL_snprintf(path, sizeof(path), "%s%s", platform_base_path() != NULL ? platform_base_path() : "", Programs[i]);
        SDL_RemovePath(path);
    }
}

int update_apply(void) {
    char path[1200], asset[128], sha[65] = "", version[VERSION_ROOM] = "";
    char *ready;
    int ok = 0;

    in_folder(path, sizeof(path), "ready.txt");
    ready = SDL_LoadFile(path, NULL);
    /* gone before it's tried, so one that goes wrong isn't tried at every start: it's fetched again */
    SDL_RemovePath(path);
    SDL_SetAtomicInt(&State, UPDATE_NOTHING);
    if (ready == NULL || SDL_sscanf(ready, "%31s %64s", version, sha) != 2 || !is_newer(version, current())) {
        SDL_free(ready);
        return 0;
    }
    SDL_free(ready);
    SDL_snprintf(asset, sizeof(asset), ASSET, version);
    in_folder(path, sizeof(path), asset);
    if (right_file(path, sha) && unpack(path) && NumFiles > 0) {
        ok = put_in_place();
    } else {
        printf("update: %s's download isn't one that can be put in place\n", version);
    }
    files_free();
    SDL_RemovePath(path);
    if (ok) {
        printf("update: %s is in place\n", version);
        in_folder(path, sizeof(path), "done.txt");
        SDL_SaveFile(path, version, SDL_strlen(version));
    }
    return ok;
}

int update_start(void) {
    char path[1200];
    char *done;

    if (!update_can()) {
        return 0;
    }
    SDL_snprintf(Folder, sizeof(Folder), "%supdate/", folders_user());
    clean();
    in_folder(path, sizeof(path), "done.txt");
    if ((done = SDL_LoadFile(path, NULL)) != NULL) {
        SDL_RemovePath(path);
        if (SDL_strcmp(done, current()) == 0) {
            SDL_strlcpy(Newer, done, sizeof(Newer));
            SDL_SetAtomicInt(&State, UPDATE_DONE);
        }
        SDL_free(done);
    }
    if (!settings()->auto_update) {
        return 0;
    }
    in_folder(path, sizeof(path), "ready.txt");
    if (SDL_GetPathInfo(path, NULL) && update_apply()) {
        return 1;
    }
    SDL_snprintf(path, sizeof(path), "%supdate", folders_user());
    if (SDL_CreateDirectory(path)) {
        SDL_DetachThread(SDL_CreateThread(look, "update", NULL));
    }
    return 0;
}

int update_state(const char **version, int *percent) {
    int state = SDL_GetAtomicInt(&State);

    *version = Newer;
    *percent = SDL_GetAtomicInt(&Percent);
    if (state == UPDATE_BY_HAND || state == UPDATE_DONE) {
        /* said once (if nothing's come since) */
        SDL_CompareAndSwapAtomicInt(&State, state, UPDATE_NOTHING);
    }
    return state;
}
