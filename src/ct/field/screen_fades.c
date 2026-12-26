/* Slow changes of the whole picture that scripts start: brightness, and the fixed colour that is added to
   or taken from it. */
#include "ct.h"

enum {
    FADE_BRIGHTNESS = 0x02,
    FADE_COLOUR = 0x08
};

/*
 * @routine C0:1F24 FieldFadeBrightness
 * WHAT IT DOES: Moves the picture's brightness one step towards the one a script has asked for.
 * HOW: Each step waits for a count of frames to run out. The fade is over when the brightness is there,
 * or when it comes down to 0.
 * WAITS: no; one call a frame.
 * Entry: nothing. Exit: nothing.
 */
void FieldFadeBrightness(void)
{
    u8 now = rd8(field_brightness) & 0x0F;
    u8 wanted = rd8(brightness_target);
    u8 lower;

    if (now != wanted) {
        if (rd8(brightness_step_left) != 0) {
            dec8(brightness_step_left);
            return;
        }
        wr8(brightness_step_left, rd8(brightness_step_frames));
        if (now < wanted) {
            (void)rd8(field_brightness);
            inc8(field_brightness);
            return;
        }
        lower = (u8)(rd8(field_brightness) - 1);
        wr8(field_brightness, lower);
        if (lower != 0) {
            return;
        }
    }
    clear8(field_requests_done, FADE_BRIGHTNESS);
}

/*
 * @routine C0:1F5A FieldFadeColour
 * WHAT IT DOES: Moves the strength of the fixed colour one step towards the one a script has asked for.
 * HOW: Each step waits for a count of frames to run out. The bits above the strength say which of red,
 * green and blue it is; they are the same in both values, so the compare works on the whole byte.
 * WAITS: no; one call a frame.
 * Entry: nothing. Exit: nothing.
 */
void FieldFadeColour(void)
{
    u8 now = rd8(field_fixed_colour);
    u8 wanted = rd8(fixed_colour_target);

    if (now == wanted) {
        clear8(field_requests_done, FADE_COLOUR);
        return;
    }
    if (rd8(fixed_colour_step_left) != 0) {
        dec8(fixed_colour_step_left);
        return;
    }
    wr8(fixed_colour_step_left, rd8(fixed_colour_step_frames));
    (void)rd8(field_fixed_colour);
    if (now < wanted) {
        inc8(field_fixed_colour);
    } else {
        dec8(field_fixed_colour);
    }
}
