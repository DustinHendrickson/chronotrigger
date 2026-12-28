/* arena_file.h: the arena's own file: the best wave there ever was, and the run that can be gone on with. */
#ifndef CT_ARENA_FILE_H
#define CT_ARENA_FILE_H

#include "system/game.h"

typedef struct ArenaRecord {
    u16 best;                           /* the highest wave that was beaten; 0 none */
    u16 runs;                           /* how many were begun */
    u8 best_team[PARTY];
} ArenaRecord;
const ArenaRecord *arena_record(void);

void arena_run_begins(void);
void arena_run_keep(u16 wave, u32 seed);        /* with `game` as it is: `wave` comes next */
u16 arena_run_wave(void);               /* 0: there is none */
u8 arena_run_member(unsigned place);
bool arena_run_take(u32 *seed);         /* into `game` */
void arena_run_ends(void);
bool arena_beaten(u16 wave, const u8 team[PARTY]);      /* true: farther than ever */

void arena_file_follow(void);           /* once an update: what is new is written */

#endif
