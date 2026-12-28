/*
 * bestiary.h: which kinds of enemies the player has beaten, and how often, for the pause screen's page of them
 * (pause/pause_bestiary.h). Not the original's. It is of no one game: it goes on through all of them, in a file of its own
 * beside the saved games.
 */
#ifndef CT_BESTIARY_H
#define CT_BESTIARY_H

#include "system/types.h"

void bestiary_start(void);              /* at the start of the program */
void bestiary_beaten(u8 kind);
void bestiary_follow(void);             /* once an update: a while after there was something new it is written */

/* The list: by name, and of kinds that are alike in all that is shown only one. */
unsigned bestiary_list(void);           /* made anew; how many */
u8 bestiary_kind(unsigned n);
unsigned bestiary_times(unsigned n);

#endif
