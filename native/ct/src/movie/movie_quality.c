#include <stdio.h>
#include "movie/movie.h"
#include "nshvc/nshvc.h"

static int quality = MOVIE_CPU;

int movie_quality(void)
{
    return quality;
}

#ifdef CT_MOVIE_METAL
/* Keep this device preference separate from bindings, saves and run-ahead state. */
enum { FIRST = 60, LAST = FIRST + 4 };
static const char preference[] = "cinematic.sav";

static void remember(void)
{
    u8 width = (u8)quality;
    nshvc_save_write(preference, &width, sizeof width);
}

/* Warm once, then reserve a quarter of each 15 fps interval for the rest of the game. */
static bool fits(int width)
{
    static MovieParts parts;
    static u32 pixels[MOVIE_WIDTH * MOVIE_HEIGHT];

    if (!movie_net_select(width)) return false;
    for (u32 n = FIRST; n <= LAST; n++) {
        u32 size;
        const u8 *data = movie_stream_frame(n, &size);
        if (!data) return false;
        double start = nshvc_seconds();
        movie_frame_unpack(data, size, pixels);
        movie_smooth(pixels + PICTURE_TOP * MOVIE_WIDTH, movie_frame_coarse(data, size), &parts);
        movie_net_begin(&parts, MOVIE_OPENING, n);
        if (!movie_net_end()) return false;
        double ms = 1000 * (nshvc_seconds() - start);
        fprintf(stderr, "Cinematic %d frame %u: %.2f ms\n", width, n, ms);
        if (n > FIRST && ms > 50) return false;
    }
    return true;
}

void movie_quality_start(void)
{
    u8 saved;
    if (!movie_is_there(MOVIE_OPENING)) return;
    if (nshvc_save_read(preference, &saved, sizeof saved) == sizeof saved &&
        (saved == MOVIE_ORIGINAL || saved == MOVIE_MEDIUM || saved == MOVIE_HIGH)) {
        quality = movie_net_select(saved) ? saved : MOVIE_ORIGINAL;
        return;
    }
    movie_stream_to(MOVIE_OPENING, FIRST * UPDATES_A_FRAME);
    /* An incomplete sample says nothing about the device. Try again next launch. */
    for (u32 n = FIRST; n <= LAST; n++) {
        u32 size;
        if (!movie_stream_frame(n, &size) || size < 8) {
            movie_stream_close();
            return;
        }
    }
    quality = fits(MOVIE_HIGH) ? MOVIE_HIGH : fits(MOVIE_MEDIUM) ? MOVIE_MEDIUM : MOVIE_ORIGINAL;
    if (!quality) movie_net_select(0);
    movie_stream_close();
    remember();
}

void movie_quality_cycle(void)
{
    int next = quality == MOVIE_ORIGINAL ? MOVIE_MEDIUM : quality == MOVIE_MEDIUM ? MOVIE_HIGH : MOVIE_ORIGINAL;
    if (movie_net_select(next)) {
        quality = next;
        remember();
    } else {
        quality = MOVIE_ORIGINAL;
    }
}
#else
void movie_quality_start(void) {}
void movie_quality_cycle(void) {}
#endif
