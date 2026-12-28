/*
 * rumble.h: the controller that the player uses shakes at heavy blows, where he wants that (PLAY_RUMBLE) and the engine
 * can do it (docs/ct/native/BUILD.md). Not the original's.
 */
#ifndef CT_RUMBLE_H
#define CT_RUMBLE_H

#include "system/types.h"

/* A blow is felt, as its number goes up: by how much of all his hit points a member loses; by an enemy only when the blow
   is critical, or as large as few are. */
void rumble_blow(bool member, unsigned points, unsigned most, bool critical);
void rumble_try(void);                  /* what a heavy one is like */

#endif
