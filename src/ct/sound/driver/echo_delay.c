/*
 * echo_delay.c: changing the length of the echo without a burst of noise.
 *
 * The DSP picks a new echo length up only when it has gone round the old
 * one, and writes to the buffer all the while. So writes are switched off,
 * the old length is waited out, then the new. Timer 1 ticks every 16 ms, as
 * long as one unit of delay.
 */
#include "driver.h"

enum { ECHO_END_PAGE = 0xF1, ECHO_PAGES_SHIFT = 3 };

/* Timer 1 starts a new count. */
static void restart_echo_timer(void)
{
    wr8(CONTROL, 0x01);
    (void)rd8(COUNTER1);
    wr8(CONTROL, 0x03);
}

/*
 * @routine SPC:12F9 WaitEchoTime
 * WHAT IT DOES: Waits until as much time has gone by as an echo delay takes to go round.
 * HOW: The time gone by already is in zEchoWaited; from there timer 1's ticks are
 * counted up to the delay. Of several ticks read at once only one counts. Commands that
 * come in meanwhile are queued, and the queue is run at the end. It starts over at its
 * first place, but what it holds stays: when the wait comes from a command in the queue,
 * those before it in the queue run a second time here, and a new one takes the place of
 * the first.
 * WAITS: for timer 1.
 * Entry: X the zero page address of the delay, 0 for no wait. Exit: nothing kept.
 */
void WaitEchoTime(u16 delay)
{
    u8 ticks;

    wr8(zQueueEnd, 0);
    if (rd8(delay) == 0)
        return;
    ticks = rd8(zEchoWaited);
    while (ticks < rd8(delay)) {
        while (rd8(COUNTER1) == 0)
            QueueCommand();
        ticks++;
    }
    RunQueuedCommands();
}

/*
 * @routine SPC:1316 StartEchoChange
 * WHAT IT DOES: Begins a change of the echo's length whose waits are done later, so that
 * the upload of a song can go on meanwhile.
 * HOW: BeginEchoDelay, and the time counted from 0 on. An old length of 0 needs no wait:
 * the change goes straight on to FinishEchoDelay, and the bit for the first wait is
 * cleared.
 * WAITS: no.
 * Entry: zEchoDelay the length. Exit: X kept.
 */
void StartEchoChange(void)
{
    BeginEchoDelay();
    wr8(zEchoWaited, 0);
    if (rd8(zEchoDelayOld) != 0)
        return;
    clear_bits(zModeFlags, MODE_ECHO_FIRST_WAIT);
    FinishEchoDelay();
}

/*
 * @routine SPC:1326 CountEchoTime
 * WHAT IT DOES: Counts the time that goes by during an upload towards the echo's wait.
 * HOW: Adds timer 1's ticks since the last look to zEchoWaited; the timer counts to 15,
 * so a block that takes longer than a quarter of a second counts for less.
 * WAITS: no.
 * Entry: nothing. Exit: X and Y kept.
 */
void CountEchoTime(void)
{
    u8 ticks = rd8(COUNTER1);

    ticks += rd8(zEchoWaited);
    wr8(zEchoWaited, ticks);
}

/*
 * @routine SPC:132E SetEchoDelay
 * WHAT IT DOES: Command $FC, and part of the driver's start: sets the length of the
 * echo.
 * HOW: 0 to 15 units of 16 ms, each 2 KB of memory; the length it has already changes
 * nothing. BeginEchoDelay sets it with writes off, the old length is waited out,
 * FinishEchoDelay lets the echo sound again, and the new length is waited out. With no
 * music the echo volume goes to 0.
 * WAITS: for the echo to go round at the old and at the new length, and everything
 * stands still meanwhile.
 * Entry: zParam1 the delay. Exit: nothing kept.
 */
void SetEchoDelay(void)
{
    u8 delay = rd8(zParam1) & 0x0F;

    if (delay == rd8(zEchoDelay))
        return;
    wr8(zEchoWaited, 0);
    wr8(zEchoDelay, delay);
    BeginEchoDelay();
    WaitEchoTime(zEchoDelayOld);
    FinishEchoDelay();
    WaitEchoTime(zEchoDelay);
    if (rd8(zMusicVoices) == 0)
        wr8(zEchoVolume + 1, 0);
}

/*
 * @routine SPC:1352 BeginEchoDelay
 * WHAT IT DOES: Silences the echo, switches its writes off and sets its new length and
 * place.
 * HOW: No voice has echo, feedback and volumes are 0 until the next tick writes them
 * again. The old length is read back from the DSP. The buffer ends at $F100, just below
 * the drum kit, and starts eight pages a unit before. Timer 1 starts to count.
 * WAITS: no.
 * Entry: zEchoDelay the length. Exit: X kept.
 */
void BeginEchoDelay(void)
{
    u8 delay;

    wr8(DSP_ADDRESS, DSP_FLAGS);
    set_bits(DSP_DATA, DSP_ECHO_WRITES_OFF);
    WriteDsp(DSP_ECHO_ON, 0);
    WriteDsp(DSP_ECHO_FEEDBACK, 0);
    WriteDsp(DSP_ECHO_LEFT, 0);
    WriteDsp(DSP_ECHO_RIGHT, 0);
    wr8(DSP_ADDRESS, DSP_ECHO_DELAY);
    wr8(zEchoDelayOld, rd8(DSP_DATA) & 0x0F);
    delay = rd8(zEchoDelay);
    WriteDsp(DSP_ECHO_DELAY, delay);
    WriteDsp(DSP_ECHO_PAGE, ECHO_END_PAGE - (u8)(delay << ECHO_PAGES_SHIFT));
    restart_echo_timer();
}

/*
 * @routine SPC:1397 FinishEchoDelay
 * WHAT IT DOES: Switches the echo's writes on again once the old length has been waited
 * out.
 * HOW: Timer 1 starts to count again, for the new length.
 * WAITS: no.
 * Entry: nothing. Exit: X kept.
 */
void FinishEchoDelay(void)
{
    restart_echo_timer();
    wr8(DSP_ADDRESS, DSP_FLAGS);
    clear_bits(DSP_DATA, DSP_ECHO_WRITES_OFF);
}
