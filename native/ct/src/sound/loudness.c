/* loudness.c: the volumes that the player has chosen (loudness.h). In no group of the state: they are the program's. */
#include <stdatomic.h>

#include "nshvc/nshvc.h"
#include "sound/loudness.h"
#include "system/play_options.h"

static _Atomic float loudness[LOUD_PARTS] = { 1.0f, 1.0f, 1.0f };

/* With an engine that does not say it (display.h) the window always counts as in front. */
static bool in_front(void)
{
#if defined(NSHVC_DISPLAY_OPTIONS) && NSHVC_DISPLAY_OPTIONS >= 2
    return nshvc_display_info().in_front != 0;
#else
    return true;
#endif
}

/* The steps are to sound alike, so they are squared. */
void loudness_follow(void)
{
    bool muted = play_option(PLAY_MUTE_AWAY) && !in_front();

    for (unsigned part = 0; part < LOUD_PARTS; part++) {
        float step = (float)play_option((PlayOption)(PLAY_MUSIC + part)) / PLAY_LOUDEST;

        atomic_store_explicit(&loudness[part], muted ? 0.0f : step * step, memory_order_relaxed);
    }
}

float loudness_of(LoudPart part)
{
    return atomic_load_explicit(&loudness[part], memory_order_relaxed);
}
