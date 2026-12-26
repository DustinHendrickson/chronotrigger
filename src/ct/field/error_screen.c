/* The screen of one colour that comes up when the field meets something that should never be. */
#include "ct.h"

enum { RETURN_FROM_INTERRUPT = 0x40, FULL_BRIGHTNESS = 0x0F, SCREEN_OFF = 0x80 };

/*
 * @routine C0:2E1E FieldErrorScreen
 * WHAT IT DOES: Stops the game for good on a blank screen whose colour tells what went wrong.
 * HOW: Everything on the screen is switched off, the backdrop gets the colour, and both interrupt routines
 * are cut down to a bare return. Colours in use: $7FE0 no text set for the place, $7C1F too much enemy
 * graphics, and others.
 * WAITS: for ever; it never returns.
 * Entry: x = the colour. Exit: none.
 */
void FieldErrorScreen(u16 x)
{
    wr8(INIDISP, SCREEN_OFF);
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(line_effect_channels, 0);
    wr8(TM, 0);
    wr8(TS, 0);
    wr8(CGADD, 0);
    wr8(CGDATA, LO(x));
    wr8(CGDATA, HI(x));
    wr8(line_interrupt_jump, RETURN_FROM_INTERRUPT);
    wr8(blank_interrupt_jump, RETURN_FROM_INTERRUPT);
    wr8(field_brightness, FULL_BRIGHTNESS);
    wr8(NMITIMEN, 0x81);
    wr8(INIDISP, FULL_BRIGHTNESS);
    for (;;) {
    }
}
