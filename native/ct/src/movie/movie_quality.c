#include <stdio.h>
#include "movie/movie.h"
#include "nshvc/nshvc.h"

static int quality = MOVIE_CPU;

int movie_quality(void)
{
    return quality;
}

#ifdef CT_MOVIE_GPU
/* Keep this device preference separate from bindings, saves and run-ahead state. */
enum { FIRST = 60, LAST = FIRST + 6 };
/* The file is read to where it knows these frames and the two on either side. */
enum { READ_TO = FIRST + 2 };
static const char preference[] = "cinematic.sav";

static void remember(void)
{
    u8 width = (u8)quality;
    nshvc_save_write(preference, &width, sizeof width);
}

/* Warm once, then reserve a quarter of each 15 fps interval for the rest of the game. One frame may take longer: the
   choice is kept, so something else at work in that moment must not decide it. */
static bool fits(int width)
{
    bool missed = false;
    if (!movie_net_select(width)) return false;
    for (u32 n = FIRST; n <= LAST; n++) {
        double start = nshvc_seconds();
        const MovieParts *parts = movie_window_frame(MOVIE_OPENING, n);
        if (!parts) return false;
        movie_net_begin(parts, MOVIE_OPENING, n);
        if (!movie_net_end()) return false;
        double ms = 1000 * (nshvc_seconds() - start);
        fprintf(stderr, "Cinematic %d frame %u: %.2f ms\n", width, n, ms);
        if (n > FIRST && ms > 50) {
            if (missed) return false;
            missed = true;
        }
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
#ifdef __ANDROID__
    /* A phone may take the GPU from a game that works it so hard, which ends the game: there the player chooses it. */
    quality = MOVIE_ORIGINAL;
    remember();
    return;
#endif
    movie_stream_to(MOVIE_OPENING, READ_TO * UPDATES_A_FRAME);
    /* An incomplete sample says nothing about the device. Try again next launch. */
    for (u32 n = FIRST; n <= LAST; n++) {
        u32 size;
        if (!movie_stream_frame(n, &size) || size < 8) {
            movie_stream_close();
            return;
        }
    }
    /* Should the test take the game down with it, the next launch does without. */
    quality = MOVIE_ORIGINAL;
    remember();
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
