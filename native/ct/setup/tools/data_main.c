/* data_main.c: the setup's converter by itself, for making and checking a release (release/data.sh):
 *
 *   data US-ROM JAPANESE-ROM DS-ROM|- OUT.DAT     writes game.dat and prints its MD5, and of a DS-ROM's texts the MD5 as well
 *
 * It is no part of the game. */
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "../convert/convert.h"
#include "../convert/ds.h"
#include "../files.h"

typedef struct Work { uint8_t *us, *jp, *ds, *out; size_t ds_bytes, bytes; char why[512]; } Work;

static void *work(void *p)
{
    Work *w = p;
    w->out = convert_cartridges(w->us, w->jp, w->ds, w->ds_bytes, &w->bytes, NULL, NULL, w->why, sizeof w->why);
    return NULL;
}

int main(int argc, char **argv)
{
    Work w = { 0 };
    pthread_attr_t room;
    pthread_t thread;
    size_t n = 0;
    char hex[33];

    if (argc != 5) {
        fprintf(stderr, "usage: data US-ROM JAPANESE-ROM DS-ROM|- OUT.DAT\n");
        return 2;
    }
    w.us = su_read_file(argv[1], &n);
    w.jp = n == CONVERT_ROM_BYTES ? su_read_file(argv[2], &n) : NULL;
    if (!w.jp || n != CONVERT_ROM_BYTES) {
        fprintf(stderr, "data: these are not the two ROMs\n");
        return 1;
    }
    if (strcmp(argv[3], "-")) {
        FILE *f = su_fopen(argv[3], "rb");
        if (!f || !(w.ds = ds_texts(f, &w.ds_bytes))) {
            fprintf(stderr, "data: no texts in %s\n", argv[3]);
            return 1;
        }
        fclose(f);
    }
    pthread_attr_init(&room);
    pthread_attr_setstacksize(&room, CONVERT_STACK);
    if (pthread_create(&thread, &room, work, &w) || pthread_join(thread, NULL) || !w.out) {
        fprintf(stderr, "data: %s\n", w.why);
        return 1;
    }
    if (!su_write_file(argv[4], w.out, w.bytes)) {
        fprintf(stderr, "data: %s cannot be written\n", argv[4]);
        return 1;
    }
    su_md5_of(w.out, w.bytes, hex);
    printf("%s %lu\n", hex, (unsigned long)w.bytes);
    if (w.ds) {
        su_md5_of(w.ds, w.ds_bytes, hex);
        printf("%s %lu\n", hex, (unsigned long)w.ds_bytes);
    }
    return 0;
}
