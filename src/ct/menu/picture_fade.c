/* Letting the menu's picture come up out of the dark and go back into it. */
#include "ct.h"

enum { BRIGHTNESS = 0x0F };

/*
 * @routine C2:83B2 MenuStartFadeIn
 * WHAT IT DOES: Has a screen come up out of the dark while its steps already run.
 * HOW: Starts the task below in slot 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStartFadeIn(void)
{
    MenuTaskStart(at_MenuFadeInTask, 0);
}

/*
 * @routine C2:83BD MenuFadeInTask
 * WHAT IT DOES: The task that makes the picture brighter.
 * HOW: One frame's pause, then two steps of brightness a frame until it is full.
 * WAITS: a frame for each step.
 * Entry: x and y are only kept. Exit: it ends itself.
 */
void MenuFadeInTask(u16 x, u16 y)
{
    (void)MenuTaskPause_x16();
    MenuFade(2, x, y);
    MenuTaskEnd();
}

/*
 * @routine C2:83CA MenuFadeOut
 * WHAT IT DOES: Lets the picture go dark.
 * HOW: Two steps of brightness less a frame until there is none.
 * WAITS: a frame for each step.
 * Entry: x and y are only kept. Exit: nothing.
 */
void MenuFadeOut(u16 x, u16 y)
{
    MenuFade((u8)-2, x, y);
}

/*
 * @routine C2:83D0 MenuFade
 * WHAT IT DOES: Changes the brightness step by step until it is full or gone.
 * HOW: The step goes to $0D20 and the frames between two steps, one, to $0D21. The brightness bits of $0D10
 * are taken out and put back changed. At 0 or below they stay 0 and one more frame passes; at 15 or above
 * they are set to 15.
 * WAITS: a frame for each step.
 * Entry: the step, which may be negative; x and y are only kept. Exit: nothing.
 */
void MenuFade(u8 step, u16 x, u16 y)
{
    (void)y;
    wr8(fade_step, step);
    wr8(fade_frames, 1);
    for (;;) {
        u8 level = rd8(menu_brightness) & BRIGHTNESS;

        clear8(menu_brightness, BRIGHTNESS);
        level = (u8)(level + rd8(fade_step));
        if (level == 0 || level & 0x80) {
            (void)MenuTaskPause_x16();
            return;
        }
        if (level >= BRIGHTNESS) {
            set8(menu_brightness, BRIGHTNESS);
            return;
        }
        set8(menu_brightness, level);
        MenuTaskPauseFrames(rd8(fade_frames), x);
    }
}
