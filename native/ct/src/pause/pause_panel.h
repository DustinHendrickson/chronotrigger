/*
 * pause_panel.h: the pause screen's items, where each of them is, and showing them over the picture. What is chosen and
 * what choosing does is pause.c's.
 */
#ifndef CT_PAUSE_PANEL_H
#define CT_PAUSE_PANEL_H

#include "input/controls.h"
#include "system/quick_save.h"
#include "system/types.h"

/* The first ACTIONS items are the rows of what the player can do, by Action. */
typedef enum PauseItem {
    ITEM_RESUME = ACTIONS, ITEM_DEFAULTS,
    ITEM_SAVE, ITEM_LOAD,               /* the quick save (system/quick_save.h) */
    ITEM_LOAD_AUTO,                     /* the autosave (system/autosave.h) */
    ITEM_PLAY,                          /* to PAGE_PLAY */
    ITEM_DISPLAY,                       /* to PAGE_DISPLAY */
    ITEM_LANGUAGE,                      /* English or Japanese */
    ITEM_CINEMATIC,
    ITEM_TITLE, ITEM_QUIT,
    ITEM_WINDOW,                        /* on PAGE_DISPLAY: full screen, or a window */
    ITEM_SIZE, ITEM_RATE, ITEM_FILTER,  /* system/display.h */
    ITEM_BACK,
    ITEM_AUTOSAVE, ITEM_FAST, ITEM_RUN, /* on PAGE_PLAY: by PlayOption */
    ITEM_PLAY_BACK,
    ITEM_YES, ITEM_NO,                  /* the answers on the quick save's page */
    ITEMS, ITEM_NONE = ITEMS
} PauseItem;

/* The pages. The first has the controls where there are any to change (controls_can_change), and is one short list
   without them. The others show the quick save as the game's menu shows a saved game. */
typedef enum PausePage {
    PAGE_FIRST,
    PAGE_SAVE,                          /* asks whether it may be written over */
    PAGE_LOAD,                          /* asks whether it is to be loaded */
    PAGE_SAVED,                         /* it was just made */
    PAGE_DISPLAY,                       /* how the picture is shown */
    PAGE_PLAY                           /* system/play_options.h */
} PausePage;

/* What the line at the foot says in place of what the chosen item is, until something else is done. */
typedef enum PauseWord {
    SAYS_NOTHING, SAYS_NO_QUICK_SAVE, SAYS_NO_AUTOSAVE,
    SAYS_OTHER_VERSION,                 /* another build made the quick save, where only that one can go on */
    SAYS_NOT_WRITTEN, SAYS_NOT_LOADED,
    SAYS_ONLY_WINDOW,                   /* full screen there is no size to choose */
    PAUSE_WORDS
} PauseWord;

/* What the screen shows. */
typedef struct PauseShows {
    PausePage page;
    QuickFile file;                     /* PAGE_LOAD's */
    PauseWord says;
    PauseItem chosen;
    bool asks_for_key;                  /* the chosen row waits for its new key or button */
    PauseItem asks_again;               /* ITEM_TITLE or ITEM_QUIT was chosen once, and does it when chosen again */
} PauseShows;

bool panel_offers(PausePage page, PauseItem item);
/* Where the hand goes from an item in one of the PAUSE_ directions: up and down go round their list, left and
   right go over to the other list, to what is nearest there. */
PauseItem panel_next(PausePage page, PauseItem from, u8 way);
PauseItem panel_item_at(PausePage page, float x, float y);      /* at a place in the window; ITEM_NONE */

void panel_show(const PauseShows *shows);
void panel_hide(void);

#endif
