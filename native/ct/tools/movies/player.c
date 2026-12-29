/*
 * player.c: the game's movies without the game: its reader, decoder, motion search, net and GPU as a library.
 *
 * judge.py calls it for whole pictures as the game would draw them. Frames are asked for in order, as in playback.
 */
#include <stdio.h>
#include <string.h>

#include "movie/movie.h"
#include "nshvc/nshvc.h"

static FILE *stream;

nshvc_asset nshvc_asset_open(const char *name)
{
    char path[1024];

    snprintf(path, sizeof path, ASSETS "%s", name);
    stream = fopen(path, "rb");
    return (nshvc_asset){ stream != NULL };
}

u32 nshvc_asset_read(nshvc_asset asset, void *to, u32 size)
{
    (void)asset;
    return (u32)fread(to, 1, size, stream);
}

void nshvc_asset_close(nshvc_asset asset)
{
    (void)asset;
    fclose(stream);
}

void movie_sound_begin(void) {}
void movie_sound_off(void) {}
void movie_sound_add(u32 number, const u8 *sector)
{
    (void)number;
    (void)sector;
}

nshvc_job_group nshvc_jobs_begin(nshvc_job_fn job, void *context, u32 count)
{
    for (u32 n = 0; n < count; n++) {
        job(context, n);
    }
    return (nshvc_job_group){ 1 };
}

void nshvc_jobs_wait(nshvc_job_group group)
{
    (void)group;
}

int player_width(int width)
{
    return movie_net_select(width);
}

/* A frame at four times its size, a word a dot. False when the movie has no such frame or the net failed. */
int player_frame(int movie, u32 number, u32 *out)
{
    static MovieParts parts;
    const MovieParts *seen;
    const u32 *made;
    u32 size;

    movie_stream_to(movie, number * UPDATES_A_FRAME);
    if (movie_stream_frame(number, &size) == NULL || (seen = movie_window_frame(movie, number)) == NULL) {
        return 0;
    }
    parts = *seen;
    movie_net_begin(&parts, movie, number);
    made = movie_net_end();
    if (made == NULL) {
        return 0;
    }
    memcpy(out, made, sizeof(u32) * MOVIE_NET_WIDTH * MOVIE_NET_HEIGHT);
    return 1;
}
