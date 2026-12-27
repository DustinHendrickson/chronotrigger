/* data_main.c: the Builder's data without the Builder, for build.sh and compare.sh:
 *
 *   data US-ROM JAPANESE-ROM DISC DIR     writes game.dat and, unless DISC is -, the movies into DIR, and prints the MD5 of
 *                                         the whole, names and bytes, that the Builder checks its own against (build.c)
 *   data --movies DISC                    prints the MD5 of the movies on a disc alone */
#include <string.h>
#include "rb_int.h"
#include "data.h"

typedef struct Files { const char *dir; char path[2048]; FILE *f; rb_md5 sum; } Files;

static int begin(void *ctx, const char *name, uint64_t size)
{
    Files *to = ctx;
    (void)size;
    rb_md5_update(&to->sum, name, strlen(name) + 1);
    rb_join(to->path, sizeof to->path, to->dir, name);
    return (to->f = rb_fopen(to->path, "wb")) != NULL;
}

static int write_part(void *ctx, const void *p, size_t n)
{
    Files *to = ctx;
    rb_md5_update(&to->sum, p, n);
    return fwrite(p, 1, n, to->f) == n;
}

static int end(void *ctx) { return fclose(((Files *)ctx)->f) == 0; }

int main(int argc, char **argv)
{
    Files to = { 0 };
    DataJob job = { 0 };
    uint8_t sum[16];
    char hex[33];

    if (argc == 3 && !strcmp(argv[1], "--movies")) {
        if (!data_movies_md5(argv[2], hex, NULL)) {
            fprintf(stderr, "data: %s has no movies\n", argv[2]);
            return 1;
        }
        puts(hex);
        return 0;
    }
    if (argc != 5) {
        fprintf(stderr, "usage: data US-ROM JAPANESE-ROM DISC|- DIR, or data --movies DISC\n");
        return 2;
    }
    job.us = argv[1];
    job.jp = argv[2];
    job.disc = strcmp(argv[3], "-") ? argv[3] : NULL;
    job.out = (DataOut){ &to, begin, write_part, end };
    to.dir = argv[4];
    rb_md5_init(&to.sum);
    if (!rb_mkdirs(to.dir) || !data_make(&job)) {
        fprintf(stderr, "data: %s\n", job.error[0] ? job.error : to.path);
        return 1;
    }
    rb_md5_final(&to.sum, sum);
    rb_md5_hex(sum, hex);
    puts(hex);
    return 0;
}
