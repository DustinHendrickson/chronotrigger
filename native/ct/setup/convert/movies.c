/* movies.c: the movies of the PlayStation version, from the image of the player's own disc: native/ct/tools/convert/movies.py.
 *
 * They go into files of their own beside game.dat, sector for sector as the disc has them: the game has a decoder for
 * them (native/ct/src/movie). Nothing else is taken from the disc. */
#include <ctype.h>
#include <string.h>

#include "movies.h"
#include "../files.h"

enum { HEAD = 24, DATA = 2048, FIRST_DESCRIPTOR = 16, MOST_SECTORS = 64 };

typedef struct Place { uint32_t first, bytes; } Place;

/* The files beside game.dat (native/ct/src/movie/movie_stream.c has the names too), and on the disc. */
static const struct { const char *name, *on_disc; } files[MOVIES] = {
    { "opening.str", "OP.STR" },
    { "robo.str", "M1.STR" },
    { "reptites.str", "M2.STR" },
    { "masamune.str", "M3.STR" },
    { "magus.str", "M4.STR" },
    { "dactyls.str", "M5.STR" },
    { "epoch.str", "M6.STR" },
    { "ocean_palace.str", "M7.STR" },
    { "ending.str", "ENOSP1.STR" },
    { "ending_last.str", "ENOSP2.STR" },
    { "ending_written.str", "ESP1.STR" },
    { "ending_last_written.str", "ESP2.STR" }
};

static uint32_t le32(const uint8_t *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* The data of one sector of a raw image. */
static int read_sector(FILE *disc, uint32_t number, uint8_t data[DATA])
{
    static const uint8_t mark[12] = { 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0 };
    uint8_t sector[MOVIE_SECTOR];

    if (!su_seek(disc, (uint64_t)number * MOVIE_SECTOR) || fread(sector, 1, sizeof sector, disc) != sizeof sector
        || memcmp(sector, mark, sizeof mark) != 0) {
        return 0;
    }
    memcpy(data, sector + HEAD, DATA);
    return 1;
}

/* What a folder has under a name: 1 if it is there. With `name` NULL the first program, whose name goes to `program`. */
static int look_up(FILE *disc, Place folder, const char *name, Place *out, char program[16])
{
    uint8_t data[DATA];
    uint32_t sector;

    for (sector = 0; sector < (folder.bytes + DATA - 1) / DATA && sector < MOST_SECTORS; sector++) {
        size_t at = 0;

        if (!read_sector(disc, folder.first + sector, data)) {
            return 0;
        }
        while (at + 34 <= DATA && data[at] >= 34 && at + data[at] <= DATA) {    /* no entry goes over the end of a sector */
            const uint8_t *entry = data + at;
            size_t length = entry[32], n = 0;
            char own[32];

            while (n < length && n + 1 < sizeof own && 33 + n < entry[0] && entry[33 + n] != ';') {
                own[n] = (char)entry[33 + n];
                n++;
            }
            own[n] = 0;
            if (name != NULL && strcmp(own, name) == 0) {
                *out = (Place){ le32(entry + 2), le32(entry + 10) };
                return 1;
            }
            if (name == NULL && n == 11 && own[4] == '_' && own[8] == '.' && isdigit((unsigned char)own[9])) {
                memcpy(program, own, 12);
                return 1;
            }
            at += entry[0];
        }
    }
    return 0;
}

static int root_of(FILE *disc, Place *root)
{
    uint8_t data[DATA];

    if (!read_sector(disc, FIRST_DESCRIPTOR, data) || memcmp(data, "\1CD001", 6) != 0) {
        return 0;
    }
    *root = (Place){ le32(data + 156 + 2), le32(data + 156 + 10) };
    return 1;
}

int movies_disc_program(FILE *disc, char *out, size_t bytes)
{
    char program[16];
    Place root;

    if (!root_of(disc, &root) || !look_up(disc, root, NULL, NULL, program)) {
        return 0;
    }
    snprintf(out, bytes, "%s", program);
    return 1;
}

int movies_find(FILE *disc, Movie out[MOVIES])
{
    Place root, folder, file;
    int i;

    if (!root_of(disc, &root) || !look_up(disc, root, "MOVIE", &folder, NULL)) {
        return 0;
    }
    for (i = 0; i < MOVIES; i++) {
        if (!look_up(disc, folder, files[i].on_disc, &file, NULL)) {
            return 0;
        }
        out[i] = (Movie){ files[i].name, file.first, file.bytes / DATA };
    }
    return 1;
}

uint64_t movies_bytes(const Movie movies[MOVIES])
{
    uint64_t bytes = 0;
    int i;

    for (i = 0; i < MOVIES; i++) {
        bytes += (uint64_t)movies[i].sectors * MOVIE_SECTOR;
    }
    return bytes;
}
