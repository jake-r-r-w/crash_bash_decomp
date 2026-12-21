/* The launcher's side in the game (platform/launcher.cpp is the launcher itself, drawn over the game; docs/PORT.md, The launcher).
 * While it's up the game plays its own demo behind it, over and over, as its title screen does when it's left alone: the computer
 * playing each hero in Crashball, which the launcher's VIDEO settings show as they're chosen. This is the process the
 * titles run in its place (titles.c, TitlesInit: mode 0x28 with the launcher asked for), which starts the next demo straight away; a
 * demo's end comes back here (pause.c), and so to the next. The game sees no pads while the launcher's up (main.c, platform_pad), so
 * nothing ends a demo early. PLAY starts the game again from its beginning without it (platform_restart).
 *
 * Also the launcher's way into the game's own things: its menus' sounds, and the saves read again after a memory card's import. */
#include "../../../platform/launcher.h"
#include "../../../platform/net.h"
#include "../../../platform/settings.h"
#include "common.h"
#include "bash/engine.h"
#include "bash/main.h"
#include "bash/titles_ovl.h"
#include "bash/titles.h"

void platform_online_stop(const char *why);
const char *platform_launcher_message(void);
void card_init(void);

/* The demo's game: Crashball, the second of the title screen's own two (TitlesDemoModes). Not its first, Pogo Painter, at the user's
   word: the launcher's VIDEO examples look at a hero from close, and one bouncing on a pogo stick made them feel sick. Crashball's
   heroes stay at their goals under a camera that doesn't move. (It was only ever Pogo Painter: a count of the demos, kept here to
   take them turn about, started again with the overlay each time.) */
#define DEMO_MODE 0xE
static s32 Started; /* this time round */

static void SettingsMenuInit(void) {
    /* the main menu's EXIT, in an online game: the game's over for this machine, and it's back here on its own (it doesn't return:
       the game starts again from its beginning, offline) */
    if (net_on()) {
        platform_online_stop(NULL);
    }
    /* the main menu's way back to the launcher, too */
    settings()->launcher = 1;
    /* why the last online game ended, if it wasn't the players' doing */
    launcher_show(platform_launcher_message());
    Started = 0;
}

static void SettingsMenuUpdate(void) {
    GameState *g = GAME;

    GameFrameCount++;
    AnimateTitlesBackdrop();
    if (Started) {
        return;
    }
    Started = 1;
    /* the next demo, as TitlesCheckIdle starts one */
    joypad_idle_count = 0;
    set_fade(&ScreenFade, 0x200, 0);
    g->demo = 1;
    g->demoTimer = 0x384;
    g->mode = DEMO_MODE;
    ProcessControl.next_process = &LevelLoadProcess;
}

static void SettingsMenuRender(void) {
    RenderTitlesBackdropAndMenu();
}

static void SettingsMenuQuit(void) {
}

process_info SettingsMenu = { SettingsMenuInit, SettingsMenuUpdate, SettingsMenuRender, SettingsMenuQuit, 0 };

/* --- for the launcher (launcher.h) --- */

void launcher_game_sound(int which) {
    static const s32 Sounds[] = { 0x190, 0x192, 0x384 };

    if (which >= 0 && which < 3) {
        PlaySfx(Sounds[which], NULL, NULL, 0x1000, 0x1E00, 0);
    }
}

void launcher_game_reload_saves(void) {
    card_init();
}
