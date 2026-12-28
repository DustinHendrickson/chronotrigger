/* rift_file.c: rift.sav (rift_file.h). It is read once in a run of the program, as the arena's is. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "nshvc/nshvc.h"
#include "rift/rift_file.h"
#include "system/language.h"

enum { FILE_VERSION = 1 };              /* goes up when anything in it changes, Game too */
typedef struct RiftFile {
    u32 version, size;
    u32 check;                          /* of all the bytes behind it */
    RiftStays stays;
    bool run_there;
    RiftRun run;
    u8 team[PARTY], picked;
    Game game;
} RiftFile;
static const char rift_file[] = "rift.sav";
static RiftFile kept;
static bool file_read, is_new;

static u32 sum_of(const RiftFile *file)
{
    enum { PRIME = 16777619 };
    const u8 *bytes = (const u8 *)file;
    u32 sum = 2166136261u;

    for (size_t i = offsetof(RiftFile, check) + sizeof file->check; i < sizeof *file; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

static RiftFile *file_now(void)
{
    if (!file_read) {
        file_read = true;
        if (nshvc_save_read(rift_file, &kept, sizeof kept) != (int)sizeof kept || kept.version != FILE_VERSION
            || kept.size != sizeof kept || kept.check != sum_of(&kept)) {
            memset(&kept, 0, sizeof kept);
        }
    }
    return &kept;
}

RiftStays *rift_stays(void)
{
    return &file_now()->stays;
}

void rift_file_changed(void)
{
    is_new = true;
}

void rift_run_keep(void)
{
    RiftFile *file = file_now();

    file->run_there = true;
    file->run = rift.run;
    memcpy(file->team, rift.team, sizeof file->team);
    file->picked = rift.picked;
    file->game = game;
    is_new = true;
}

bool rift_run_there(void)
{
    return file_now()->run_there;
}

bool rift_run_take(void)
{
    const RiftFile *file = file_now();

    if (!file->run_there) {
        return false;
    }
    rift.run = file->run;
    memcpy(rift.team, file->team, sizeof rift.team);
    rift.picked = file->picked;
    game = file->game;
    language_names_fit(&game);
    return true;
}

void rift_run_ends(void)
{
    file_now()->run_there = false;
    is_new = true;
}

void rift_file_follow(void)
{
    if (!is_new) {
        return;
    }
    is_new = false;
    kept.version = FILE_VERSION;
    kept.size = sizeof kept;
    kept.check = sum_of(&kept);
    if (nshvc_save_write(rift_file, &kept, sizeof kept) != 0) {
        fprintf(stderr, "rift: %s could not be written\n", rift_file);
    }
}
