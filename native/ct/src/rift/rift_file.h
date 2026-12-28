/* rift_file.h: the rift's own file, rift.sav: what stays from run to run, and the run that can be gone on with. */
#ifndef CT_RIFT_FILE_H
#define CT_RIFT_FILE_H

#include "rift/rift_parts.h"

typedef struct RiftStays {
    u32 crystals;                       /* that can be spent */
    u8 steps[UNLOCKS];                  /* how many of each line were bought */
    u16 runs, wins;
    u8 best;                            /* the most nodes that a run came through */
    u8 team[PARTY], picked;             /* of the last run */
} RiftStays;
RiftStays *rift_stays(void);
void rift_file_changed(void);

void rift_run_keep(void);               /* `rift` and `game` as they are, on the map */
bool rift_run_there(void);
bool rift_run_take(void);               /* into `rift` and `game` */
void rift_run_ends(void);

void rift_file_follow(void);            /* once an update: what is new is written */

#endif
