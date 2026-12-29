/* settings.c: the settings of the program itself, their file, and full screen (settings.h). */
#include <string.h>

#include "input/controls.h"
#include "nshvc/nshvc.h"
#include "system/settings.h"

/* FILE_VERSION goes up when SavedSettings changes. The language was a yes or no to Japanese before there were three:
   its numbers mean what they did. */
enum { FILE_VERSION = 2 };
typedef struct SavedSettings {
    u32 version, size;                  /* FILE_VERSION, and that of this record */
    u8 full_screen;
    u8 language;                        /* Language */
    Bindings bindings;
} SavedSettings;
_Static_assert(sizeof(SavedSettings) == 52, "a record of another size is not read, and the player's choices are lost");

/* The first version, before the controls had ACTION_FAST. */
typedef struct FirstSettings {
    u32 version, size;
    u8 full_screen;
    u8 japanese;
    struct { u8 keys[ACTIONS_BEFORE_FAST]; u16 controls[ACTIONS_BEFORE_FAST]; } bindings;
} FirstSettings;

static const char settings_file[] = "settings.sav";
static bool wants_full_screen = true;   /* until the player chooses a window */
static Language wants_language = LANGUAGE_RESTORED;     /* until the player chooses another */

static bool read_first(SavedSettings *file)
{
    FirstSettings first;

    if (nshvc_save_read(settings_file, &first, sizeof first) != (int)sizeof first || first.version != 1
        || first.size != sizeof first) {
        return false;
    }
    *file = (SavedSettings){
        .version = FILE_VERSION, .size = sizeof *file, .full_screen = first.full_screen, .language = first.japanese
    };
    memcpy(file->bindings.keys, first.bindings.keys, sizeof first.bindings.keys);
    memcpy(file->bindings.controls, first.bindings.controls, sizeof first.bindings.controls);
    controls_add_fast(&file->bindings);
    return true;
}

/* A file that is not whole, or whose controls could not be played with, is left alone, and everything is as usual. */
static void settings_load(void)
{
    SavedSettings file;

    if ((nshvc_save_read(settings_file, &file, sizeof file) != (int)sizeof file || file.version != FILE_VERSION
         || file.size != sizeof file) && !read_first(&file)) {
        return;
    }
    if (!controls_valid(&file.bindings)) {
        return;
    }
    wants_full_screen = file.full_screen != 0;
    wants_language = file.language < LANGUAGES ? (Language)file.language : LANGUAGE_RESTORED;
    bindings = file.bindings;
}

void settings_save(void)
{
    SavedSettings file;

    memset(&file, 0, sizeof file);
    file.version = FILE_VERSION;
    file.size = sizeof file;
    file.full_screen = wants_full_screen;
    file.language = (u8)wants_language;
    file.bindings = bindings;
    nshvc_save_write(settings_file, &file, sizeof file);
}

void settings_start(void)
{
    controls_defaults();
    settings_load();
    if (settings_has_window() && settings_full_screen() != wants_full_screen) {
        nshvc_full_screen(wants_full_screen);
    }
}

void settings_update(void)
{
    if (settings_has_window() && settings_full_screen() != wants_full_screen) {
        wants_full_screen = !wants_full_screen;
        settings_save();
    }
}

bool settings_has_window(void)
{
    return nshvc_display_info().full_screen_switch != 0;
}

bool settings_full_screen(void)
{
    return nshvc_display_info().full_screen != 0;
}

void settings_switch_full_screen(void)
{
    if (settings_has_window()) {
        wants_full_screen = !settings_full_screen();
        nshvc_full_screen(wants_full_screen);
        settings_save();
    }
}

Language settings_language(void)
{
    return wants_language;
}

void settings_choose_language(Language of)
{
    wants_language = of;
    settings_save();
}
