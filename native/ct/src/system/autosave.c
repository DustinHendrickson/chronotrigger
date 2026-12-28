/* autosave.c: when the game saves by itself (autosave.h). */
#include "scene/scene.h"
#include "system/autosave.h"
#include "system/game.h"
#include "system/play_options.h"
#include "system/quick_save.h"

enum { NO_PLACE = -1, STANDS_FREE = 30 };       /* updates in a row, so that a scene that begins at once is not cut into */
static int saved_place = NO_PLACE;              /* the place that is saved, or was the first to be seen */
static unsigned free_for;

void autosave_forget(void)
{
    saved_place = NO_PLACE;
    free_for = 0;
}

void autosave_follow(void)
{
    int place = game.arrival.place;

    if (scene_title_shows) {
        autosave_forget();
        return;
    }
    if (place == saved_place || !quick_save_stands_free()) {
        free_for = 0;
        return;
    }
    if (++free_for < STANDS_FREE) {
        return;
    }
    free_for = 0;
    if (saved_place != NO_PLACE && play_option(PLAY_AUTOSAVE)) {
        (void)quick_save_make_auto();
    }
    saved_place = place;
}
