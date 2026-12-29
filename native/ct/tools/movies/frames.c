/*
 * frames.c: every frame of a movie by the game's own decoder. frames MOVIE.str OUT
 *
 * OUT.src holds for each frame, in hundredths of a level, 16 bits each: the brightness as it was unpacked, the same
 * smoothed, and blue and red at half the size. OUT.txt has a line for each: its number, and how coarsely it was packed.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "movie/movie.h"

enum { SECTOR = 2352, HEAD = 24, DATA = 2016, SECTORS = 10 };

static u32 read16(const u8 *p) { return p[0] | p[1] << 8; }
static u32 read32(const u8 *p) { return read16(p) | read16(p + 2) << 16; }

static void write_frame(FILE *out, FILE *table, u32 number, const u8 *data, u32 size)
{
    static u32 texels[MOVIE_WIDTH * MOVIE_HEIGHT];
    static MovieParts parts;
    static s16 values[PICTURE_HEIGHT * MOVIE_WIDTH];
    const float *planes[] = { parts.rough[0], parts.bright[0], parts.blue[0], parts.red[0] };

    movie_frame_unpack(data, size, texels);
    movie_smooth(texels + PICTURE_TOP * MOVIE_WIDTH, movie_frame_coarse(data, size), &parts);
    for (int plane = 0; plane < 4; plane++) {
        int count = MOVIE_WIDTH * PICTURE_HEIGHT / (plane < 2 ? 1 : 4);

        for (int n = 0; n < count; n++) {
            values[n] = (s16)lrintf(planes[plane][n] * 100);
        }
        fwrite(values, sizeof values[0], count, out);
    }
    fprintf(table, "%u %u\n", number, movie_frame_coarse(data, size));
}

int main(int count, char **arguments)
{
    static u8 sector[SECTOR], data[SECTORS * DATA];
    char path[1024];
    u32 number = 0, size = 0;

    if (count != 3) {
        return 2;
    }
    FILE *movie = fopen(arguments[1], "rb");
    snprintf(path, sizeof path, "%s.src", arguments[2]);
    FILE *out = fopen(path, "wb");
    snprintf(path, sizeof path, "%s.txt", arguments[2]);
    FILE *table = fopen(path, "w");
    if (movie == NULL || out == NULL || table == NULL) {
        return 1;
    }
    while (fread(sector, 1, SECTOR, movie) == SECTOR) {
        const u8 *head = sector + HEAD;

        /* Sound, and what is no piece of a picture. */
        if (sector[18] & 4 || read16(head) != 0x160 || read16(head + 2) != 0x8001 || read16(head + 4) >= SECTORS) {
            continue;
        }
        if (read32(head + 8) != number) {
            if (number != 0) {
                write_frame(out, table, number, data, size);
            }
            number = read32(head + 8);
            size = read32(head + 12);
        }
        memcpy(data + read16(head + 4) * DATA, head + 32, DATA);
    }
    if (number != 0) {
        write_frame(out, table, number, data, size);
    }
    return fclose(out) | fclose(table);
}
