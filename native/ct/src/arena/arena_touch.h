/*
 * arena_touch.h: the arena's and the rift's pages played by touch (docs/ct/native/TOUCH.md). What is on a page is touched
 * itself: the hand goes to the line that a finger is on, and it is chosen when the finger is lifted there. Where the choice
 * cannot be taken back and the text at the foot says what it brings, the first touch only shows that; the second one, or
 * the button under the right thumb, chooses.
 */
#ifndef CT_ARENA_TOUCH_H
#define CT_ARENA_TOUCH_H

#include "input/touch_game.h"

/* What can be touched, and which line of the page each is. */
enum { TOUCH_BEFORE = 0xFE, TOUCH_AFTER = 0xFF };       /* no lines, but what lies before and after what is seen */
typedef struct PageTouch {
    TouchTarget targets[TOUCH_TARGETS];
    u8 lines[TOUCH_TARGETS], count;
} PageTouch;
void page_touch_add(PageTouch *touch, int x, int y, int wide, int high, unsigned line);

typedef enum Touched {
    TOUCHED_NOTHING,
    TOUCHED_ON,                         /* a finger is on `line` */
    TOUCHED_ONCE,                       /* it was lifted there, */
    TOUCHED_AGAIN                       /* and the hand had been there before it came */
} Touched;
/* Once in each turn that the page listens. */
Touched page_touched(const PageTouch *touch, u8 chosen, u8 *line);

TouchGame ArenaTouchGame(void);         /* for FieldTouchGame, while the arena is on */

/* What each says of its present page. */
void arena_page_touch(PageTouch *touch, TouchGame *say);
void rift_page_touch(PageTouch *touch, TouchGame *say);

#endif
