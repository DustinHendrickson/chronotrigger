/* rift_help.h: how the arena and the rift are played, told in a few pages of the game itself: from the first page of either, and
   from the rift's map. */
#ifndef CT_RIFT_HELP_H
#define CT_RIFT_HELP_H

#include "arena/arena_touch.h"
#include "pause/pause_art.h"

typedef enum HelpBook { HELP_ARENA, HELP_RIFT } HelpBook;
void help_open(HelpBook book);
bool help_turn(void);                   /* each turn; false: it has been read, or put away */
void help_draw(ArtScreen *screen);      /* the whole page */
void help_touch(PageTouch *touch, TouchGame *say);

#endif
