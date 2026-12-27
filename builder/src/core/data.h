/* data.h: the game's data, made of the player's files and handed over file by file. */
#ifndef DATA_H
#define DATA_H

#include <stddef.h>
#include <stdint.h>

/* Where the files go: each is begun with its size, written in pieces and ended. A function returns 0 to stop. */
typedef struct DataOut {
    void *ctx;
    int (*begin)(void *ctx, const char *name, uint64_t size);
    int (*write)(void *ctx, const void *p, size_t n);
    int (*end)(void *ctx);
} DataOut;

typedef struct DataJob {
    const char *us, *jp, *disc;                         /* the files; disc: NULL without the movies */
    DataOut out;
    void (*progress)(void *ctx, double f, const char *what);
    void *ctx;                                          /* progress's; may be NULL, as progress and cancel may */
    volatile int *cancel;
    char error[600];
} DataJob;

/* 1 when all of it was made and handed over; 0 with the reason in error, which is empty where `out` stopped it */
int data_make(DataJob *job);
/* the bytes that a build needs for it, nearly */
uint64_t data_size(int with_movies);

/* a ROM of a cartridge, 4 MB, without a copier's header (*header: it had one), or NULL; *n: the file's size. malloc'd */
enum { DATA_ROM_BYTES = 0x400000, DATA_ROM_HEADER = 512 };
uint8_t *data_read_rom(const char *path, int *header);
/* the MD5 of all the movies' sectors on a disc; 0: it has none, cannot be read, or this was cancelled */
int data_movies_md5(const char *path, char hex[33], volatile int *cancel);

#endif
