/* When the "Open Battle.net" button is on the empty desktop. */
#ifndef __WINE_BATTLENET_BUTTON_H
#define __WINE_BATTLENET_BUTTON_H

#define BATTLENET_BUTTON_INTERVAL        500 /* ms between checks */
#define BATTLENET_BUTTON_MINIMIZED_DELAY 1   /* checks before it shows */
#define BATTLENET_BUTTON_CLOSED_DELAY    4
#define BATTLENET_BUTTON_MAIN_WIDTH      800 /* the login window is about 360 wide */

/* What one look at the desktop found. */
struct battlenet_button_view
{
    int covered;   /* a window the user can work with is on screen */
    int minimized; /* Battle.net has a minimized window */
    int main;      /* Battle.net's main window, not its login window, is on screen */
    unsigned int icon; /* the process with Battle.net's tray icon, 0 without one */
};

struct battlenet_button
{
    int main_seen;
    unsigned int icon;
    unsigned int idle;
};

/* Battle.net has no window for a while when it starts and between its login
 * window and its main window, for as long as it takes. So having no window
 * only means "closed to the tray" once the main window has been there. */
static inline int battlenet_button_update( struct battlenet_button *state,
                                           const struct battlenet_button_view *view )
{
    if (view->icon && view->icon != state->icon)
    {
        state->icon = view->icon;
        state->main_seen = 0; /* started again */
    }
    if (view->main) state->main_seen = 1;
    else if (!view->icon && !view->minimized) state->main_seen = 0; /* it has exited */

    if (view->covered || (!view->minimized && !state->main_seen))
    {
        state->idle = 0;
        return 0;
    }
    if (state->idle < BATTLENET_BUTTON_CLOSED_DELAY) state->idle++;
    return state->idle >= (view->minimized ? BATTLENET_BUTTON_MINIMIZED_DELAY : BATTLENET_BUTTON_CLOSED_DELAY);
}

#endif /* __WINE_BATTLENET_BUTTON_H */
