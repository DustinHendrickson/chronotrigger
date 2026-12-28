/* rift_file.c: rift.sav (rift_file.h). It is read once in a run of the program, as the arena's is. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "nshvc/nshvc.h"
#include "rift/rift_file.h"
#include "system/language.h"

enum { FILE_VERSION = 3 };              /* goes up when anything in it changes, Game too */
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

static u32 sum_of(const void *file, size_t size)
{
    enum { PRIME = 16777619 };
    const u8 *bytes = file;
    u32 sum = 2166136261u;

    for (size_t i = offsetof(RiftFile, stays); i < size; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

/* A file of another version: its run cannot be gone on with, but what stays from run to run lies where it always did. */
static bool stays_can_be_kept(int size)
{
    RiftStays stays = kept.stays;

    if (size < (int)(offsetof(RiftFile, stays) + sizeof stays) || kept.version == 0 || kept.version >= FILE_VERSION
        || kept.size != (u32)size || kept.check != sum_of(&kept, (size_t)size)) {
        return false;
    }
    memset(&kept, 0, sizeof kept);
    kept.stays = stays;
    return true;
}

static RiftFile *file_now(void)
{
    if (!file_read) {
        file_read = true;
        int size = nshvc_save_read(rift_file, &kept, sizeof kept);

        if ((size != (int)sizeof kept || kept.version != FILE_VERSION || kept.size != sizeof kept
             || kept.check != sum_of(&kept, sizeof kept)) && !stays_can_be_kept(size)) {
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
    kept.check = sum_of(&kept, sizeof kept);
    if (nshvc_save_write(rift_file, &kept, sizeof kept) != 0) {
        fprintf(stderr, "rift: %s could not be written\n", rift_file);
    }
}
