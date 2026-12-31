/* The game's data made again from the player's disc image (the user's ask, 2026-12-31; docs/PORT.md, Making the data again). An update can
 * read more of the European disc, or put it in other places, and older data is made again as the game starts if the disc can be found. This
 * is for when it can't: the launcher's REMAKE GAME DATA asks for the image.
 *
 * The game has its data open as it runs, so the new goes beside it (PATH.new) and takes its place as the game next starts. It's only there
 * once it's whole: disc_extract writes it under another name first. */
#include <stdio.h>
#include <SDL3/SDL.h>
#include "platform.h"
#include "remake.h"

static char Picked[4096], Out[4200];
static SDL_AtomicInt PickedReady, Progress, Ended;
static SDL_Thread *Worker;
static const char *Problem;
static int Old;

void remake_set_old(int old) {
    Old = old;
}

int remake_is_old(void) {
    return Old;
}

/* A file moved over another, or the other only taken away if there's none to move */
static int put(const char *from, const char *to) {
    if (!SDL_GetPathInfo(from, NULL)) {
        SDL_RemovePath(to);
        return 1;
    }
    return SDL_RenamePath(from, to);
}

int remake_take(const char *path) {
    char made[4200], made_note[4200], note[4200];
    int tries;

    if (path == NULL) {
        return 0;
    }
    SDL_snprintf(made, sizeof(made), "%s.new", path);
    if (!SDL_GetPathInfo(made, NULL)) {
        return 0;
    }
    /* (the program that made it may still be closing: platform_relaunch) */
    for (tries = 0; tries < 30 && !SDL_RenamePath(made, path); tries++) {
        SDL_Delay(100);
    }
    if (tries == 30) {
        printf("data: made again, but it can't be put in place (%s)\n", SDL_GetError());
        return 0;
    }
    /* where it was made from goes with it (paldata.c, pal_remember_source); the USA disc's keeps none */
    SDL_snprintf(made_note, sizeof(made_note), "%s.new.source", path);
    SDL_snprintf(note, sizeof(note), "%s.source", path);
    put(made_note, note);
    printf("data: made again from the disc, now in place\n");
    return 1;
}

static void SDLCALL picked(void *userdata, const char *const *list, int filter) {
    (void)userdata;
    (void)filter;
    if (list == NULL || list[0] == NULL || SDL_GetAtomicInt(&PickedReady)) {
        return;
    }
    SDL_strlcpy(Picked, list[0], sizeof(Picked));
    SDL_SetAtomicInt(&PickedReady, 1);
}

void remake_pretend(const char *image) {
    SDL_strlcpy(Picked, image, sizeof(Picked));
    SDL_SetAtomicInt(&PickedReady, 1);
}

void remake_choose(void *window) {
    static const SDL_DialogFileFilter filters[] = {
        { "Disc images (.cue, .iso, .bin, .img)", "cue;iso;bin;img" },
        { "All files", "*" },
    };

    if (Worker != NULL) {
        return;
    }
#ifdef SDL_PLATFORM_ANDROID
    /* (its chooser has no type for a .bin: discimage.c) */
    (void)filters;
    SDL_ShowOpenFileDialog(picked, NULL, (SDL_Window *)window, NULL, 0, NULL, false);
#else
    SDL_ShowOpenFileDialog(picked, NULL, (SDL_Window *)window, filters, 2, NULL, false);
#endif
}

static void progress(double done) {
    SDL_SetAtomicInt(&Progress, (int)(done * 100));
}

static int SDLCALL work(void *unused) {
    (void)unused;
    Problem = disc_extract_progress(Picked, Out, progress);
    SDL_SetAtomicInt(&Ended, 1);
    return 0;
}

int remake_progress(void) {
    return Worker != NULL ? SDL_GetAtomicInt(&Progress) : -1;
}

int remake_poll(const char **problem) {
    *problem = NULL;
    if (Worker == NULL && SDL_GetAtomicInt(&PickedReady)) {
        SDL_snprintf(Out, sizeof(Out), "%s.new", platform_data_path());
        SDL_SetAtomicInt(&Progress, 0);
        SDL_SetAtomicInt(&Ended, 0);
        Problem = NULL;
        Worker = SDL_CreateThread(work, "remake", NULL);
        if (Worker == NULL) {
            SDL_SetAtomicInt(&PickedReady, 0);
            *problem = SDL_GetError();
            return -1;
        }
    }
    if (Worker == NULL || !SDL_GetAtomicInt(&Ended)) {
        return 0;
    }
    SDL_WaitThread(Worker, NULL);
    Worker = NULL;
    SDL_SetAtomicInt(&PickedReady, 0);
    *problem = Problem;
    if (Problem == NULL) {
        Old = 0;
    }
    printf("data: made again from %s: %s\n", Picked, Problem != NULL ? Problem : "used from the next start");
    return Problem != NULL ? -1 : 1;
}
