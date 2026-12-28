/*
 * play_options.h: what the player can have otherwise than the original was: the autosave (system/autosave.h),
 * fast-forward, running without holding a button, the enemies' life in view, how hard the battles are and what they
 * bring, and how loud the music and the effects are (sound/loudness.h). They are a file of their own beside the saved
 * games.
 */
#ifndef CT_PLAY_OPTIONS_H
#define CT_PLAY_OPTIONS_H

#include "system/types.h"

/* Each has a number of choices, from 0. Those that are on or off are 0 when off. */
typedef enum PlayOption {
    PLAY_AUTOSAVE,
    PLAY_FAST,                          /* FastWay: the game goes faster by ACTION_FAST */
    PLAY_ALWAYS_RUN,                    /* the party runs, and walks while the button for running is held */
    PLAY_FAST_SPEED,                    /* 0 twice, 1 three times, 2 four times as fast */
    PLAY_ENEMY_LIFE,                    /* the enemies' hit points stand below them, where they are no secret */
    PLAY_ENEMIES,                       /* EnemyStrength */
    PLAY_EXPERIENCE, PLAY_MONEY,        /* what a battle brings: by play_reward_percent */
    PLAY_MUSIC, PLAY_EFFECTS, PLAY_MOVIES,      /* 0 to PLAY_LOUDEST */
    PLAY_MUTE_AWAY,                     /* nothing is heard while another window is in front */
    PLAY_RUMBLE,                        /* the controller shakes at heavy blows (input/rumble.h) */
    PLAY_OPTIONS
} PlayOption;
typedef enum FastWay { FAST_OFF, FAST_HOLD, FAST_TAP } FastWay;
typedef enum EnemyStrength { ENEMIES_EASY, ENEMIES_NORMAL, ENEMIES_HARD, ENEMIES_HARDEST } EnemyStrength;
enum { PLAY_LOUDEST = 10 };

void play_options_start(void);          /* at the start of the program */
unsigned play_option(PlayOption option);
void play_option_step(PlayOption option, int way, bool round);  /* to the next choice, or the one before: -1. `round`:
                                                                   from the last on to the first */

/* How many frames of the game this update has. Asked once an update, as it follows the taps. */
unsigned play_frames(void);
extern bool extra_frame;                /* this is one of those that are more than usual: no time is played in it */

/* In hundredths: what a battle gives, and what a blow does, by who strikes whom. */
unsigned play_reward_percent(PlayOption option);        /* PLAY_EXPERIENCE or PLAY_MONEY */
unsigned play_damage_percent(bool by_member, bool to_member);

#endif
