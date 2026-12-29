/*
 * display.h: how the player wants the picture shown: the window's size, how many pictures a second, and the filter over
 * the picture (video/screen_filter.h). The choices are a file of their own beside the saved games, so that settings.sav
 * stays as it is.
 *
 * The engine has to have the calls for it (NSHVC_DISPLAY_OPTIONS): native/ct/engine/display_options.patch adds them.
 * With an engine that has not, there is nothing to choose and the picture is as it always was.
 */
#ifndef CT_DISPLAY_H
#define CT_DISPLAY_H

#include "system/types.h"

typedef enum ScreenFilter {
    FILTER_NONE,
    FILTER_SCANLINES,                   /* a darker line between the picture's rows */
    FILTER_CRT,                         /* the same, stronger, and the stripes of a colour tube */
    FILTER_TUBE,                        /* the engine's own: the whole picture as on the glass of a television */
    FILTERS
} ScreenFilter;

void display_start(void);               /* at the start of the program, before settings_start */
bool display_options(void);             /* the engine can do all of this */

bool display_has_sizes(void);           /* the window can be sized now: it is one, and there is room for a size */
void display_size(int *wide, int *high);        /* the window's now, in pixels */
void display_next_size(void);           /* the next larger that there is room for, and after the largest the smallest */

bool display_per_update(void);          /* a picture for each of the game's 60 updates a second, and no more */
void display_switch_per_update(void);

ScreenFilter display_filter(void);
void display_next_filter(void);

#endif
