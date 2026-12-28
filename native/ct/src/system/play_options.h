/*
 * play_options.h: what the player can have made easier than the original was: the autosave (system/autosave.h),
 * fast-forward and running without holding a button. Each can be turned off. They are a file of their own beside the
 * saved games.
 */
#ifndef CT_PLAY_OPTIONS_H
#define CT_PLAY_OPTIONS_H

#include "system/types.h"

typedef enum PlayOption {
    PLAY_AUTOSAVE,
    PLAY_FAST,                          /* the game goes faster while ACTION_FAST is held */
    PLAY_ALWAYS_RUN,                    /* the party runs, and walks while the button for running is held */
    PLAY_OPTIONS
} PlayOption;

void play_options_start(void);          /* at the start of the program */
bool play_option(PlayOption option);
void play_option_switch(PlayOption option);

enum { FAST_FRAMES = 3 };               /* of the game in one update, while it goes fast */
extern bool extra_frame;                /* this is one of those that are more than usual: no time is played in it */

#endif
