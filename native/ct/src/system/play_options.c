/* play_options.c: the options and their file (play_options.h). */
#include "nshvc/nshvc.h"
#include "system/play_options.h"

/* FILE_VERSION goes up when SavedOptions changes. */
enum { FILE_VERSION = 1 };
typedef struct SavedOptions {
    u32 version;
    u8 on[PLAY_OPTIONS];
    u8 none;
} SavedOptions;

static const char options_file[] = "play.sav";
static SavedOptions chosen = { .version = FILE_VERSION, .on = { true, true, true } };
bool extra_frame;

/* A file that is not whole is left alone, and everything is as usual. */
void play_options_start(void)
{
    SavedOptions file;

    if (nshvc_save_read(options_file, &file, sizeof file) == (int)sizeof file && file.version == FILE_VERSION) {
        chosen = file;
    }
}

bool play_option(PlayOption option)
{
    return chosen.on[option] != 0;
}

void play_option_switch(PlayOption option)
{
    chosen.on[option] = !chosen.on[option];
    nshvc_save_write(options_file, &chosen, sizeof chosen);
}
