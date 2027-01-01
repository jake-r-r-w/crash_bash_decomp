/* The window on a virtual desktop of its own choosing, for test runs (desktop.h). Windows lets a program move only its own windows
   between desktops, so the program does it itself. It's never activated as it opens: Windows changes to the desktop of a window that is. */
#include "desktop.h"

int desktop_chosen(void) {
    const char *asked = SDL_getenv("CRASHBASH_DESKTOP");

    return asked != NULL && *asked != '\0';
}

#ifdef SDL_PLATFORM_WINDOWS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#define CLOAK 13 /* DWMWA_CLOAK: there, but not drawn */

static const GUID ManagerClass = {0xaa509086, 0x5ca9, 0x4c25, {0x8f, 0x95, 0x58, 0x9d, 0x3c, 0x07, 0xb4, 0x8a}};
static const GUID ManagerInterface = {0xa5cd92ff, 0x29be, 0x454c, {0x8d, 0x04, 0xd8, 0x28, 0x79, 0xfb, 0x3f, 0x1b}};

/* IVirtualDesktopManager, which the toolchain's headers only have for a newer Windows than the port asks for */
typedef struct DesktopManager DesktopManager;
typedef struct {
    HRESULT(STDMETHODCALLTYPE *QueryInterface)(DesktopManager *, REFIID, void **);
    ULONG(STDMETHODCALLTYPE *AddRef)(DesktopManager *);
    ULONG(STDMETHODCALLTYPE *Release)(DesktopManager *);
    HRESULT(STDMETHODCALLTYPE *IsWindowOnCurrentVirtualDesktop)(DesktopManager *, HWND, BOOL *);
    HRESULT(STDMETHODCALLTYPE *GetWindowDesktopId)(DesktopManager *, HWND, GUID *);
    HRESULT(STDMETHODCALLTYPE *MoveWindowToDesktop)(DesktopManager *, HWND, REFGUID);
} DesktopManagerCalls;
struct DesktopManager {
    const DesktopManagerCalls *calls;
};

/* Desktop n's id, from the list Explorer keeps in the registry, in order: Windows has no call for it. */
static int desktop_id(int n, GUID *id) {
    static GUID ids[64];
    DWORD size = sizeof(ids);

    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VirtualDesktops", L"VirtualDesktopIDs",
                     RRF_RT_REG_BINARY, NULL, ids, &size) != ERROR_SUCCESS || n < 1 || (DWORD)n > size / sizeof(GUID)) {
        return 0;
    }
    *id = ids[n - 1];
    return 1;
}

static void cloak(HWND hwnd, BOOL on) {
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    HRESULT(WINAPI * set)(HWND, DWORD, LPCVOID, DWORD) = NULL;

    if (dwm != NULL) {
        set = (HRESULT(WINAPI *)(HWND, DWORD, LPCVOID, DWORD))(void *)GetProcAddress(dwm, "DwmSetWindowAttribute");
        if (set != NULL) {
            set(hwnd, CLOAK, &on, sizeof(on));
        }
        FreeLibrary(dwm);
    }
}

static HRESULT move_to(HWND hwnd, const GUID *id) {
    DesktopManager *manager = NULL;
    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    HRESULT hr = CoCreateInstance(&ManagerClass, NULL, CLSCTX_INPROC_SERVER, &ManagerInterface, (void **)&manager);

    if (SUCCEEDED(hr)) {
        int tries;

        /* Explorer hears of a new window a moment after it's shown */
        for (tries = 0; tries < 50; tries++) {
            hr = manager->calls->MoveWindowToDesktop(manager, hwnd, id);
            if (SUCCEEDED(hr)) {
                break;
            }
            SDL_PumpEvents();
            SDL_Delay(10);
        }
        manager->calls->Release(manager);
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return hr;
}

/* CRASHBASH_DESKTOP=hidden: the program starts itself again on a desktop of a window station of its own, and waits for that copy.
   Nothing there is ever seen, and the keyboard and the mouse aren't its to take: a window on another virtual desktop still came up
   in front of someone working now and then, and a window on the user's own station fences their mouse in when it's captured, even
   from a desktop that isn't shown. The copy's output and exit code are this one's, and it ends with this one (a job), however
   that ends. */
#define HIDDEN_COPY "CRASHBASH_DESKTOP_COPY"

static int hidden_asked(void) {
    const char *asked = SDL_getenv("CRASHBASH_DESKTOP");

    return asked != NULL && SDL_strcasecmp(asked, "hidden") == 0;
}

int desktop_hidden(int *code) {
    HWINSTA home = GetProcessWindowStation(), station;
    HDESK desk;
    HANDLE job;
    WCHAR name[256], where[300];
    STARTUPINFOW start;
    PROCESS_INFORMATION made;
    WCHAR *line;
    DWORD ended = 1;
    int i;

    if (!hidden_asked() || GetEnvironmentVariableW(L"" HIDDEN_COPY, name, 8) != 0) {
        return 0;
    }
    station = CreateWindowStationW(NULL, 0, GENERIC_ALL, NULL);
    if (station == NULL || !GetUserObjectInformationW(station, UOI_NAME, name, sizeof(name), NULL) || !SetProcessWindowStation(station)) {
        fprintf(stderr, "CRASHBASH_DESKTOP=hidden: no window station (%lu): the window's where it would have been\n", GetLastError());
        return 0;
    }
    desk = CreateDesktopW(L"crashbash_tests", NULL, NULL, 0, GENERIC_ALL, NULL);
    SetProcessWindowStation(home);
    if (desk == NULL) {
        fprintf(stderr, "CRASHBASH_DESKTOP=hidden: no desktop (%lu): the window's where it would have been\n", GetLastError());
        CloseWindowStation(station);
        return 0;
    }
    _snwprintf(where, SDL_arraysize(where), L"%ls\\crashbash_tests", name);
    where[SDL_arraysize(where) - 1] = 0;
    SetEnvironmentVariableW(L"" HIDDEN_COPY, L"1");
    job = CreateJobObjectW(NULL, NULL);
    if (job != NULL) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits;

        SDL_zero(limits);
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
    }
    SDL_zero(start);
    start.cb = sizeof(start);
    start.lpDesktop = where;
    start.dwFlags = STARTF_USESTDHANDLES;
    start.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    start.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    start.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    {
        HANDLE all[3] = { start.hStdInput, start.hStdOutput, start.hStdError };

        for (i = 0; i < 3; i++) {
            if (all[i] != NULL && all[i] != INVALID_HANDLE_VALUE) {
                SetHandleInformation(all[i], HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
            }
        }
    }
    line = _wcsdup(GetCommandLineW());
    if (line == NULL || !CreateProcessW(NULL, line, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &start, &made)) {
        fprintf(stderr, "CRASHBASH_DESKTOP=hidden: the copy didn't start (%lu): the window's where it would have been\n", GetLastError());
        free(line);
        SetEnvironmentVariableW(L"" HIDDEN_COPY, NULL);
        CloseDesktop(desk);
        CloseWindowStation(station);
        return 0;
    }
    free(line);
    if (job != NULL) {
        AssignProcessToJobObject(job, made.hProcess);
    }
    ResumeThread(made.hThread);
    WaitForSingleObject(made.hProcess, INFINITE);
    GetExitCodeProcess(made.hProcess, &ended);
    CloseHandle(made.hThread);
    CloseHandle(made.hProcess);
    CloseDesktop(desk);
    CloseWindowStation(station);
    *code = (int)ended;
    return 1;
}

SDL_Window *desktop_create_window(const char *title, int w, int h, SDL_WindowFlags flags) {
    const char *asked = SDL_getenv("CRASHBASH_DESKTOP");
    SDL_Window *win;
    HWND hwnd;
    HRESULT hr;
    GUID id;

    if (!desktop_chosen()) {
        return SDL_CreateWindow(title, w, h, flags);
    }
    if (hidden_asked()) {
        /* (the copy, on its own desktop; or the program itself, if that couldn't be made: without the keyboard, at least) */
        SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
        return SDL_CreateWindow(title, w, h, flags);
    }
    if (!desktop_id(SDL_atoi(asked), &id)) {
        /* no such desktop, or only ever one: where it would have been, still without the keyboard */
        SDL_Log("CRASHBASH_DESKTOP=%s: no such desktop", asked);
        SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
        return SDL_CreateWindow(title, w, h, flags);
    }
    SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
    win = SDL_CreateWindow(title, w, h, flags | SDL_WINDOW_HIDDEN);
    if (win == NULL) {
        return NULL;
    }
    /* only a shown window can be moved, so it's shown without being drawn till it's there */
    hwnd = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(win), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    cloak(hwnd, TRUE);
    SDL_ShowWindow(win);
    hr = move_to(hwnd, &id);
    cloak(hwnd, FALSE);
    if (FAILED(hr)) {
        SDL_Log("CRASHBASH_DESKTOP=%s: the window couldn't be moved (%08lx)", asked, (unsigned long)hr);
    }
    return win;
}
#else
int desktop_hidden(int *code) {
    (void)code;
    return 0;
}

SDL_Window *desktop_create_window(const char *title, int w, int h, SDL_WindowFlags flags) {
    return SDL_CreateWindow(title, w, h, flags);
}
#endif
