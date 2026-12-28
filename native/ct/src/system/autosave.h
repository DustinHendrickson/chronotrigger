/*
 * autosave.h: a save that the game makes by itself when the party has come to another place and stands free there. The
 * last few are kept, each of another place, apart from the quick save and from the three saved games, and the pause
 * screen loads them. Each holds the game and the place alone (system/quick_save.h), so any build can go on from it.
 *
 * The place where the party is first seen after the title or after loading is not saved: an older game that is only
 * looked at does not take the place of a newer autosave until it is played on into another place.
 */
#ifndef CT_AUTOSAVE_H
#define CT_AUTOSAVE_H

void autosave_follow(void);             /* at the end of each update of the game */
void autosave_forget(void);             /* another game is loaded */

#endif
