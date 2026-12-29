/*
 * pause_panel.h: the pause screen's items, where each of them is, and showing them over the picture. What is chosen and
 * what choosing does is pause.c's.
 */
#ifndef CT_PAUSE_PANEL_H
#define CT_PAUSE_PANEL_H

#include "input/controls.h"
#include "system/play_options.h"
#include "system/quick_save.h"
#include "system/types.h"

/* The first ACTIONS items are the rows of what the player can do, by Action, with their defaults
   below them. The others are in the list's order. */
typedef enum PauseItem {
    ITEM_DEFAULTS = ACTIONS,            /* all controls as they were */
    ITEM_RESUME,
    ITEM_SAVE, ITEM_LOAD,               /* the quick save (system/quick_save.h) */
    ITEM_LOAD_AUTO,                     /* to PAGE_AUTOS */
    ITEM_BESTIARY,                      /* to PAGE_BESTIARY */
    ITEM_PLAY,                          /* to PAGE_PLAY */
    ITEM_SOUND,                         /* to PAGE_SOUND */
    ITEM_DISPLAY,                       /* to PAGE_DISPLAY */
    ITEM_LANGUAGE,                      /* the restored script, English or Japanese */
    ITEM_CINEMATIC,
    ITEM_FILES,                         /* files that the game has not been given (data/own_files.h) */
    ITEM_TITLE, ITEM_QUIT,
    ITEM_WINDOW,                        /* on PAGE_DISPLAY: full screen, or a window */
    ITEM_SIZE, ITEM_RATE, ITEM_FILTER,  /* system/display.h */
    ITEM_BACK,
    ITEM_AUTOSAVE, ITEM_FAST, ITEM_FAST_SPEED, ITEM_RUN, ITEM_LIFE, ITEM_RUMBLE,   /* on PAGE_PLAY: panel_option */
    ITEM_DIFFICULTY,                    /* to PAGE_DIFFICULTY */
    ITEM_PLAY_BACK,
    ITEM_ENEMIES, ITEM_EXPERIENCE, ITEM_MONEY, ITEM_DIFFICULTY_BACK,            /* on PAGE_DIFFICULTY */
    ITEM_MUSIC, ITEM_EFFECTS, ITEM_MOVIES, ITEM_AWAY, ITEM_SOUND_BACK,          /* on PAGE_SOUND */
    ITEM_FIRST_AUTO, ITEM_AUTOS_BACK = ITEM_FIRST_AUTO + AUTOSAVES,     /* on PAGE_AUTOS: the autosaves, the newest first */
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
    PAGE_PLAY, PAGE_DIFFICULTY, PAGE_SOUND,     /* system/play_options.h */
    PAGE_AUTOS,                         /* which of the autosaves */
    PAGE_BESTIARY                       /* pause_bestiary.h: a list of its own, and no items */
} PausePage;

/* What the line at the foot says in place of what the chosen item is, until something else is done. */
typedef enum PauseWord {
    SAYS_NOTHING, SAYS_NO_QUICK_SAVE, SAYS_NO_AUTOSAVE, SAYS_NO_BEASTS,
    SAYS_OTHER_VERSION,                 /* another build made the quick save, where only that one can go on */
    SAYS_IN_ARENA,                      /* it has a save of its own (arena/arena.h) */
    SAYS_NOT_WRITTEN, SAYS_NOT_LOADED,
    SAYS_ONLY_WINDOW,                   /* full screen there is no size to choose */
    SAYS_NEXT_START,                    /* the files are asked for then */
    PAUSE_WORDS
} PauseWord;

/* What the screen shows. */
typedef struct PauseShows {
    PausePage page;
    QuickFile file;                     /* PAGE_LOAD's */
    PauseWord says;
    PauseItem chosen;
    bool asks_for_key;                  /* the chosen row waits for its new key or button */
    unsigned beast;                     /* PAGE_BESTIARY: in its list */
    PauseItem asks_again;               /* ITEM_TITLE or ITEM_QUIT was chosen once, and does it when chosen again */
} PauseShows;

bool panel_offers(PausePage page, PauseItem item);
bool panel_option(PauseItem item, PlayOption *option);  /* the option that an item is for; false: for none */
/* Where the hand goes from an item in one of the PAUSE_ directions: up and down go round their list, left and
   right go over to the other list, to what is nearest there. */
PauseItem panel_next(PausePage page, PauseItem from, u8 way);
bool panel_dot_at(float x, float y, int *across, int *down);    /* a place in the window as a dot of the screen */
PauseItem panel_item_at(PausePage page, float x, float y);      /* at a place in the window; ITEM_NONE */

void panel_show(const PauseShows *shows);
void panel_hide(void);

#endif
