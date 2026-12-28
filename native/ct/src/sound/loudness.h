/*
 * loudness.h: how loud the player wants the music, the effects and the movies (system/play_options.h), told by the game
 * to the audio thread. It is no part of the sound program: the volumes that the game's scripts set stay what they are.
 */
#ifndef CT_LOUDNESS_H
#define CT_LOUDNESS_H

typedef enum LoudPart { LOUD_MUSIC, LOUD_EFFECTS, LOUD_MOVIES, LOUD_PARTS } LoudPart;

void loudness_follow(void);             /* once an update: what is chosen now, and whether the window is in front */
float loudness_of(LoudPart part);       /* on any thread: 0 to 1 */

#endif
