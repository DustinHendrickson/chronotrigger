/*
 * pause_bestiary.h: the pause screen's page of the enemies that were beaten (battle/bestiary.h): their names at the left, and
 * at the right what the one under the hand is: his points and level, what he brings, how he takes each element; at the foot
 * what can be charmed from him and what he leaves.
 */
#ifndef CT_PAUSE_BESTIARY_H
#define CT_PAUSE_BESTIARY_H

#include "pause/pause_art.h"

/* `chosen` counts from 0 in the list, which bestiary_list has made. */
void beasts_draw(ArtScreen *screen, unsigned chosen);
unsigned beasts_next(unsigned chosen, u8 moves);        /* PAUSE_ directions: left and right go by a page */
int beasts_at(unsigned chosen, int x, int y);           /* whose name is at a dot of the screen; -1 nobody's */

#endif
