/* The launcher's words (launchertext.h; docs/TRANSLATING.md). A language's file is lines of "name = words", read once when it's chosen:
 * # starts a note, and a line it hasn't got, or has with nothing after the =, is English's. English's file is built into the program
 * (launcher_en.c, made from port/assets/lang/en.txt), so it's always all there; the others are files in lang/ beside the program (on
 * Android in the APK, or the app's folder), each by its language's code (fr.txt, pt-BR.txt), and the user's own: nothing of ours but
 * English (the user's word, 2026-12-05: people translate them, nobody's machine). */
#include "launchertext.h"

#include <SDL3/SDL.h>
#include <string.h>

extern "C" {
#include "platform.h"
#include "settings.h"
extern const char LauncherEnglish[]; /* launcher_en.c */
}

namespace {

struct Line {
    char *name;
    char *words;
};

struct Lines {
    Line *at = nullptr;
    int count = 0, room = 0;
    char *bytes = nullptr; /* the file's, which the lines point into */
};

Lines English, Chosen;
char ChosenCode[16] = "en";

void forget(Lines *l) {
    SDL_free(l->at);
    SDL_free(l->bytes);
    *l = Lines();
}

char *trim(char *s) {
    char *end;

    while (*s == ' ' || *s == '\t') {
        s++;
    }
    end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) {
        *--end = '\0';
    }
    return s;
}

/* A file's lines: bytes is taken over. "\n" in the words is a new line */
void parse(Lines *l, char *bytes) {
    char *p = bytes;

    forget(l);
    l->bytes = bytes;
    /* a byte-order mark, as Notepad can leave */
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) {
        p += 3;
    }
    while (*p != '\0') {
        char *end = strchr(p, '\n'), *eq, *name, *words, *r, *w;

        if (end != nullptr) {
            *end = '\0';
        }
        eq = strchr(p, '=');
        name = trim(p);
        if (*name != '#' && *name != '\0' && eq != nullptr) {
            *eq = '\0';
            name = trim(name);
            words = trim(eq + 1);
            for (r = w = words; *r != '\0'; r++) {
                if (r[0] == '\\' && r[1] == 'n') {
                    *w++ = '\n';
                    r++;
                } else {
                    *w++ = *r;
                }
            }
            *w = '\0';
            if (l->count == l->room) {
                l->room = l->room == 0 ? 256 : l->room * 2;
                l->at = (Line *)SDL_realloc(l->at, sizeof(Line) * (size_t)l->room);
            }
            l->at[l->count].name = name;
            l->at[l->count].words = words;
            l->count++;
        }
        if (end == nullptr) {
            break;
        }
        p = end + 1;
    }
}

const char *find(const Lines *l, const char *name) {
    for (int i = 0; i < l->count; i++) {
        if (strcmp(l->at[i].name, name) == 0) {
            return l->at[i].words;
        }
    }
    return nullptr;
}

void ready_english(void) {
    if (English.bytes == nullptr) {
        parse(&English, SDL_strdup(LauncherEnglish));
    }
}

/* lang/ beside the program */
void folder(char *out, size_t size) {
    const char *base = platform_base_path();

    SDL_snprintf(out, size, "%slang", base != nullptr ? base : "");
}

int code_ok(const char *code) {
    size_t n = strlen(code);

    if (n == 0 || n >= sizeof(ChosenCode)) {
        return 0;
    }
    for (size_t i = 0; i < n; i++) {
        char c = code[i];

        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) {
            return 0;
        }
    }
    return 1;
}

char *read_file(const char *code) {
    char dir[1024], path[1100];

    if (!code_ok(code)) {
        return nullptr;
    }
    folder(dir, sizeof(dir));
    SDL_snprintf(path, sizeof(path), "%s/%s.txt", dir, code);
    char *bytes = (char *)SDL_LoadFile(path, nullptr);
#ifdef SDL_PLATFORM_ANDROID
    /* the app's own, in its APK's assets (android/build.sh), which SDL reads by a path from no folder: the player's comes first */
    if (bytes == nullptr) {
        SDL_snprintf(path, sizeof(path), "lang/%s.txt", code);
        bytes = (char *)SDL_LoadFile(path, nullptr);
    }
#endif
    return bytes;
}

/* --- the list of languages --- */

#define MAX_LANGUAGES 48
struct Language {
    char code[16];
    char name[64];
    char by[96];
    int lines; /* percent */
    int file;
};
Language Languages[MAX_LANGUAGES];
int NumLanguages;

/* The European disc's, by their own names (settings.h, language) */
const char *const GameCodes[5] = { "en", "fr", "de", "it", "es" };
const char *const GameNames[5] = { "English", "Français", "Deutsch", "Italiano", "Español" };

Language *add(const char *code) {
    for (int i = 0; i < NumLanguages; i++) {
        if (SDL_strcasecmp(Languages[i].code, code) == 0) {
            return &Languages[i];
        }
    }
    if (NumLanguages == MAX_LANGUAGES) {
        return nullptr;
    }
    Language *l = &Languages[NumLanguages++];
    *l = Language();
    SDL_strlcpy(l->code, code, sizeof(l->code));
    SDL_strlcpy(l->name, code, sizeof(l->name));
    return l;
}

/* How many of English's lines a file has, in percent */
int count_lines(const Lines *l) {
    int have = 0, of = 0;

    for (int i = 0; i < English.count; i++) {
        const char *w;

        if (strcmp(English.at[i].name, "language") == 0 || strcmp(English.at[i].name, "translator") == 0) {
            continue;
        }
        of++;
        w = find(l, English.at[i].name);
        have += w != nullptr && *w != '\0';
    }
    return of > 0 ? have * 100 / of : 100;
}

SDL_EnumerationResult SDLCALL found(void *data, const char *dir, const char *name) {
    size_t n = strlen(name);
    char code[16];

    (void)data;
    (void)dir;
    if (n > 4 && n - 4 < sizeof(code) && SDL_strcasecmp(name + n - 4, ".txt") == 0) {
        SDL_strlcpy(code, name, n - 4 + 1);
        if (code_ok(code) && SDL_strcasecmp(code, "en") != 0) {
            char *bytes = read_file(code);

            if (bytes != nullptr) {
                Lines l;
                Language *lang = add(code);

                parse(&l, bytes);
                if (lang != nullptr) {
                    const char *w = find(&l, "language"), *by = find(&l, "translator");

                    if (w != nullptr && *w != '\0') {
                        SDL_strlcpy(lang->name, w, sizeof(lang->name));
                    }
                    SDL_strlcpy(lang->by, by != nullptr ? by : "", sizeof(lang->by));
                    lang->lines = count_lines(&l);
                    lang->file = 1;
                }
                forget(&l);
            }
        }
    }
    return SDL_ENUM_CONTINUE;
}

} // namespace

extern "C" {

int text_languages(void) {
    char dir[1024];
    Language *l;

    ready_english();
    NumLanguages = 0;
    l = add("en");
    SDL_strlcpy(l->name, "English", sizeof(l->name));
    l->lines = 100;
    l->file = 1;
    folder(dir, sizeof(dir));
    SDL_EnumerateDirectory(dir, found, nullptr);
#ifdef SDL_PLATFORM_ANDROID
    SDL_EnumerateDirectory("lang", found, nullptr); /* the APK's (read_file) */
#endif
    /* the game's own, on the European disc: its words in that language whether or not the launcher's are */
    if (archive_languages()) {
        for (int i = 1; i < 5; i++) {
            Language *g = add(GameCodes[i]);

            if (g != nullptr && !g->file) {
                SDL_strlcpy(g->name, GameNames[i], sizeof(g->name));
            }
        }
    }
    return NumLanguages;
}

const char *text_language_code(int i) {
    return i >= 0 && i < NumLanguages ? Languages[i].code : "en";
}

const char *text_language_name(int i) {
    return i >= 0 && i < NumLanguages ? Languages[i].name : "English";
}

const char *text_language_by(int i) {
    return i >= 0 && i < NumLanguages ? Languages[i].by : "";
}

int text_language_lines(int i) {
    return i >= 0 && i < NumLanguages ? Languages[i].lines : 0;
}

int text_language_has_file(int i) {
    return i >= 0 && i < NumLanguages ? Languages[i].file : 0;
}

void text_use(const char *code) {
    char *bytes;

    ready_english();
    forget(&Chosen);
    SDL_strlcpy(ChosenCode, code_ok(code) ? code : "en", sizeof(ChosenCode));
    bytes = SDL_strcasecmp(ChosenCode, "en") != 0 ? read_file(ChosenCode) : nullptr;
    if (bytes != nullptr) {
        parse(&Chosen, bytes);
    }
}

const char *text_using(void) {
    return ChosenCode;
}

const char *text(const char *name) {
    const char *w;

    ready_english();
    w = find(&Chosen, name);
    if (w == nullptr || *w == '\0') {
        w = find(&English, name);
    }
    return w != nullptr ? w : name;
}

const char *text_fill(char *out, size_t size, const char *name, const char *one, const char *two) {
    const char *from = text(name);
    size_t n = 0;

    for (; *from != '\0' && n + 1 < size; from++) {
        const char *with = nullptr;

        if (from[0] == '{' && (from[1] == '1' || from[1] == '2') && from[2] == '}') {
            with = from[1] == '1' ? one : two;
            from += 2;
        }
        if (with != nullptr) {
            while (*with != '\0' && n + 1 < size) {
                out[n++] = *with++;
            }
        } else {
            out[n++] = *from;
        }
    }
    out[n] = '\0';
    return out;
}

} // extern "C"
