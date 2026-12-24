/* When the stand-alone tray window is on screen. */
#ifndef __WINE_TRAY_VISIBILITY_H
#define __WINE_TRAY_VISIBILITY_H

#define TRAY_VISIBILITY_INTERVAL 500 /* ms between checks */
#define TRAY_VISIBILITY_DELAY    4   /* checks without a window before it shows */

struct tray_visibility
{
    int shown;
    unsigned int idle;
};

/* The tray window is only needed to bring back an application that closed to
 * the tray, so it stays away while the application has a window. It shows
 * with a delay: an application may add its icon before its window, or replace
 * one window with another. */
static inline int tray_visibility_update( struct tray_visibility *state, int icons, int app_window )
{
    if (!icons || app_window) state->idle = 0;
    else if (state->idle < TRAY_VISIBILITY_DELAY) state->idle++;
    return state->shown = state->idle == TRAY_VISIBILITY_DELAY;
}

#endif /* __WINE_TRAY_VISIBILITY_H */
