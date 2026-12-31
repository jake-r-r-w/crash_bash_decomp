/* The program keeping itself up to date from its GitHub releases (update.c; docs/PORT.md, Updating itself) */
#ifndef UPDATE_H
#define UPDATE_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

/* For a test: this program taken for that version (so any build updates), and releases from a server on this PC, not GitHub */
void update_test_as(const char *version);
void update_test_from(const char *url);
/* Whether this program updates itself: a release for Windows or Linux that nothing else keeps up to date (managed: RecompLauncher does) */
int update_can(void);
void update_managed(void);
/* As the program starts, before its window: one fetched last time put in place (1: start again, platform_relaunch), else a look for a
   newer one begun in the background */
int update_start(void);
enum { UPDATE_NOTHING, UPDATE_FETCHING, UPDATE_READY, UPDATE_BY_HAND, UPDATE_DONE };
/* How it stands, and which version it's of: fetching (percent), ready to put in place, there but this folder can't be written, or this is
   the first start of a new one (said once) */
int update_state(const char **version, int *percent);
/* The one that's ready put in place: 1, and the program should start again */
int update_apply(void);

#ifdef __cplusplus
}
#endif
#endif
