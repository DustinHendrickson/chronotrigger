/* arena_file.c: arena.sav (arena_file.h). It is read once in a run of the program; what is here then is what it holds. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "arena/arena_file.h"
#include "nshvc/nshvc.h"
#include "system/language.h"

enum { FILE_VERSION = 1 };              /* goes up when anything in it changes, Game too */
typedef struct ArenaFile {
    u32 version, size;
    u32 check;                          /* of all the bytes behind it */
    ArenaRecord record;
    u16 wave;                           /* of the run: the one that comes next; 0 no run */
    u32 seed;
    Game game;
} ArenaFile;
static const char arena_file[] = "arena.sav";
static ArenaFile kept;
static bool file_read, is_new;

static u32 sum_of(const ArenaFile *file)
{
    enum { PRIME = 16777619 };
    const u8 *bytes = (const u8 *)file;
    u32 sum = 2166136261u;

    for (size_t i = offsetof(ArenaFile, check) + sizeof file->check; i < sizeof *file; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

static ArenaFile *file_now(void)
{
    if (!file_read) {
        file_read = true;
        if (nshvc_save_read(arena_file, &kept, sizeof kept) != (int)sizeof kept || kept.version != FILE_VERSION
            || kept.size != sizeof kept || kept.check != sum_of(&kept)) {
            memset(&kept, 0, sizeof kept);
        }
    }
    return &kept;
}

const ArenaRecord *arena_record(void)
{
    return &file_now()->record;
}

void arena_run_begins(void)
{
    ArenaFile *file = file_now();

    file->record.runs += file->record.runs < 0xFFFF;
    is_new = true;
}

void arena_run_keep(u16 wave, u32 seed)
{
    ArenaFile *file = file_now();

    file->wave = wave;
    file->seed = seed;
    file->game = game;
    is_new = true;
}

u16 arena_run_wave(void)
{
    return file_now()->wave;
}

u8 arena_run_member(unsigned place)
{
    return file_now()->game.march[place];
}

bool arena_run_take(u32 *seed)
{
    const ArenaFile *file = file_now();

    if (file->wave == 0) {
        return false;
    }
    game = file->game;
    language_names_fit(&game);
    *seed = file->seed;
    return true;
}

void arena_run_ends(void)
{
    file_now()->wave = 0;
    is_new = true;
}

bool arena_beaten(u16 wave, const u8 team[PARTY])
{
    ArenaRecord *record = &file_now()->record;

    if (wave <= record->best) {
        return false;
    }
    record->best = wave;
    memcpy(record->best_team, team, sizeof record->best_team);
    is_new = true;
    return true;
}

void arena_file_follow(void)
{
    if (!is_new) {
        return;
    }
    is_new = false;
    kept.version = FILE_VERSION;
    kept.size = sizeof kept;
    kept.check = sum_of(&kept);
    if (nshvc_save_write(arena_file, &kept, sizeof kept) != 0) {
        fprintf(stderr, "arena: %s could not be written\n", arena_file);
    }
}
