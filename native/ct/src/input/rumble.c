/* rumble.c: how strong the controller shakes, and how long (rumble.h). */
#include "input/controls.h"
#include "input/rumble.h"
#include "nshvc/nshvc.h"
#include "system/play_options.h"

typedef struct Shake { float heavy, light; u16 milliseconds; } Shake;
static const Shake light_blow = { 0.0f, 0.4f, 130 }, middle_blow = { 0.4f, 0.5f, 200 }, heavy_blow = { 0.9f, 0.7f, 320 };

static void shake(const Shake *how)
{
    int controller = controls_controller();

    /* a step ahead (system/state.h) is taken again later, and is felt then */
    if (controller == NO_CONTROLLER || !play_option(PLAY_RUMBLE) || nshvc_ahead() != 0) {
        return;
    }
#if defined(NSHVC_DISPLAY_OPTIONS) && NSHVC_DISPLAY_OPTIONS >= 3
    nshvc_rumble((uint32_t)controller, how->heavy, how->light, how->milliseconds);
#else
    (void)how;
#endif
}

void rumble_blow(bool member, unsigned points, unsigned most, bool critical)
{
    enum { LARGE = 300 };
    unsigned percent = most != 0 ? points * 100 / most : 0;

    if (!member) {
        if (critical || (points >= LARGE && percent >= 25)) {
            shake(&middle_blow);
        }
    } else if (percent >= 40) {
        shake(&heavy_blow);
    } else if (percent >= 20) {
        shake(&middle_blow);
    } else if (percent >= 8) {
        shake(&light_blow);
    }
}

void rumble_try(void)
{
    shake(&heavy_blow);
}
