/* play_options.c: the options and their file (play_options.h). */
#include <stddef.h>
#include <string.h>

#include "input/controls.h"
#include "nshvc/nshvc.h"
#include "system/play_options.h"

/* FILE_VERSION goes up when what is there means something else. New options come behind the others: a file has as many as
   there were when it was written. */
enum { FILE_VERSION = 2 };
typedef struct SavedOptions {
    u32 version;
    u8 values[PLAY_OPTIONS];
} SavedOptions;

/* The first version had three options, each on or off. They mean the same as the first three do now. */
enum { FIRST_OPTIONS = 3 };
typedef struct FirstOptions { u32 version; u8 on[FIRST_OPTIONS], none; } FirstOptions;
_Static_assert(sizeof(FirstOptions) <= sizeof(SavedOptions), "either can be read");
_Static_assert(PLAY_ALWAYS_RUN == FIRST_OPTIONS - 1, "the first version's options come first");

static const u8 choices[PLAY_OPTIONS] = {
    [PLAY_AUTOSAVE] = 2, [PLAY_FAST] = 3, [PLAY_ALWAYS_RUN] = 2, [PLAY_FAST_SPEED] = 3, [PLAY_ENEMY_LIFE] = 2,
    [PLAY_ENEMIES] = 4, [PLAY_EXPERIENCE] = 5, [PLAY_MONEY] = 5, [PLAY_MUSIC] = PLAY_LOUDEST + 1,
    [PLAY_EFFECTS] = PLAY_LOUDEST + 1, [PLAY_MOVIES] = PLAY_LOUDEST + 1, [PLAY_MUTE_AWAY] = 2, [PLAY_RUMBLE] = 2
};
static const char options_file[] = "play.sav";
static SavedOptions chosen = {
    .version = FILE_VERSION,
    .values = {
        [PLAY_AUTOSAVE] = true, [PLAY_FAST] = FAST_HOLD, [PLAY_ALWAYS_RUN] = true, [PLAY_FAST_SPEED] = 1,
        [PLAY_ENEMY_LIFE] = true, [PLAY_ENEMIES] = ENEMIES_NORMAL, [PLAY_EXPERIENCE] = 1, [PLAY_MONEY] = 1,
        [PLAY_MUSIC] = PLAY_LOUDEST, [PLAY_EFFECTS] = PLAY_LOUDEST, [PLAY_MOVIES] = PLAY_LOUDEST,
        [PLAY_MUTE_AWAY] = true, [PLAY_RUMBLE] = true
    }
};
enum { VALUES_AT = offsetof(SavedOptions, values), FILE_BYTES = VALUES_AT + PLAY_OPTIONS };
static bool goes_fast;                  /* by a tap, until the next one */
bool extra_frame;

/* A choice that there is none of, and all of a file that is not whole, are left alone: that is as usual. */
static void take(const u8 *values, unsigned count)
{
    for (unsigned option = 0; option < count; option++) {
        if (values[option] < choices[option]) {
            chosen.values[option] = values[option];
        }
    }
}

void play_options_start(void)
{
    SavedOptions file;
    FirstOptions first;
    int bytes = nshvc_save_read(options_file, &file, FILE_BYTES);

    if (bytes > VALUES_AT && bytes <= FILE_BYTES && file.version == FILE_VERSION) {
        take(file.values, (unsigned)bytes - VALUES_AT);
    } else if (bytes == (int)sizeof first) {
        memcpy(&first, &file, sizeof first);
        if (first.version == 1) {
            take(first.on, FIRST_OPTIONS);
        }
    }
}

unsigned play_option(PlayOption option)
{
    return chosen.values[option];
}

void play_option_step(PlayOption option, int way, bool round)
{
    int count = choices[option], next = chosen.values[option] + way;

    if (next < 0 || next >= count) {
        if (!round) {
            return;
        }
        next = (next + count) % count;
    }
    chosen.values[option] = (u8)next;
    if (option == PLAY_FAST) {
        goes_fast = false;
    }
    nshvc_save_write(options_file, &chosen, FILE_BYTES);
}

unsigned play_frames(void)
{
    enum { SLOWEST = 2 };
    bool fast = false;

    if (play_option(PLAY_FAST) == FAST_TAP) {
        goes_fast = goes_fast != controls_fast_pressed();
        fast = goes_fast;
    } else if (play_option(PLAY_FAST) == FAST_HOLD) {
        fast = controls_fast_held();
    }
    return fast ? SLOWEST + play_option(PLAY_FAST_SPEED) : 1;
}

unsigned play_reward_percent(PlayOption option)
{
    static const u16 percent[] = { 50, 100, 150, 200, 300 };

    return percent[play_option(option)];
}

unsigned play_damage_percent(bool by_member, bool to_member)
{
    static const struct { u8 enemies_get, members_get; } percent[] = {
        [ENEMIES_EASY] = { 150, 50 }, [ENEMIES_NORMAL] = { 100, 100 }, [ENEMIES_HARD] = { 75, 150 },
        [ENEMIES_HARDEST] = { 50, 200 }
    };
    unsigned strength = play_option(PLAY_ENEMIES);

    return by_member == to_member ? 100 : to_member ? percent[strength].members_get : percent[strength].enemies_get;
}
