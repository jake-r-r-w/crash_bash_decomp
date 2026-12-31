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

SDL_Window *desktop_create_window(const char *title, int w, int h, SDL_WindowFlags flags) {
    const char *asked = SDL_getenv("CRASHBASH_DESKTOP");
    SDL_Window *win;
    HWND hwnd;
    HRESULT hr;
    GUID id;

    if (!desktop_chosen()) {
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
SDL_Window *desktop_create_window(const char *title, int w, int h, SDL_WindowFlags flags) {
    return SDL_CreateWindow(title, w, h, flags);
}
#endif
