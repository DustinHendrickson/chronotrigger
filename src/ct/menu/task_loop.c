/* The menus' tasks: eight of them take turns within a frame, each on a stack of its own. */
#include "ct.h"

enum {
    TASK_BYTES = 8,
    TASKS_END = 8 * TASK_BYTES,
    /* a task's state */
    ENDED = 0, WAITING = 2, RUNNING = 3,
    /* a new task's word for state and countdown: to be started, on the next turn */
    START_NOW = 0x0101,
    /* the slots given out here, by their offset */
    MAIN_TASK = 0x08, HAND_TASK = 0x18
};

/*
 * @routine C2:8190 MenuTasksBegin
 * WHAT IT DOES: Sets the menus' tasks going.
 * HOW: All eight slots are emptied. The main task, which runs the screens, gets slot 1, and the task of the
 * pointing hand slot 3. Then the loop begins.
 * WAITS: it does not come back.
 * Entry: nothing. Exit: none.
 */
void MenuTasksBegin(void)
{
    wr16(menu_tasks, 0);
    move_up(menu_tasks + 2, menu_tasks, 0x3E);
    MenuTaskStart(at_MenuMainTask, MAIN_TASK);
    wr16(cursor_tile, 0x3020);
    MenuTaskStart(at_MenuSpriteTask, HAND_TASK);
    (void)MenuTasksNextFrame();
}

/*
 * @routine C2:81B9 MenuTasksNextFrame
 * WHAT IT DOES: Waits for the next frame and gives the tasks their turns.
 * HOW: The loop has the stack at $09FF to itself. The mark the vertical blank sets is waited for, then the
 * slots are gone through from the first.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: it does not come back to who jumped here.
 */
u16 MenuTasksNextFrame(void)
{
    while (rd8(menu_frame_ready) == 0) {
    }
    return MenuTaskTry(0);
}

/*
 * @routine C2:81D1 MenuTaskTry
 * WHAT IT DOES: Looks whether the task of a slot has its turn in this frame.
 * HOW: A free slot is passed over. Otherwise its countdown goes down by one, and at 0 the task runs.
 * WAITS: no.
 * Entry: slot is its offset. Exit: it does not come back to who jumped here.
 */
u16 MenuTaskTry(u8 slot)
{
    u8 before = (u8)(rd8(DP(menu_tasks, slot)) - 1);

    if (before & 0x80) {
        return MenuTaskNextSlot(slot);
    }
    if (dec8(DP(menu_tasks + 1, slot)) == 0) {
        return MenuTaskRun(slot, before);
    }
    return MenuTaskNextSlot(slot);
}

/*
 * @routine C2:81DA MenuTaskNextSlot
 * WHAT IT DOES: Goes on to the next slot, or ends the frame's work after the last.
 * HOW: Eight bytes on. After the eighth slot the vertical blank's mark is cleared and the next frame waited
 * for.
 * WAITS: no.
 * Entry: slot just done, as its offset. Exit: it does not come back to who jumped here.
 */
u16 MenuTaskNextSlot(u8 slot)
{
    slot = (u8)(slot + TASK_BYTES);
    if (slot < TASKS_END) {
        return MenuTaskTry(slot);
    }
    wr8(menu_frame_ready, 0);
    return MenuTasksNextFrame();
}

/*
 * @routine C2:81E8 MenuTaskRun
 * WHAT IT DOES: Starts a task, or has it go on where it gave up its turn.
 * HOW: The slot is noted as the running one and marked so. A new task gets the $40 bytes of stack that go
 * with its slot and is entered at its routine with step 0. One that was waiting gets back its stack pointer
 * and its step; the registers and the way back lie on that stack.
 * WAITS: no.
 * Entry: slot is its offset; state is the task's, less one. Exit: it goes on in the task: where that gave up
 * its turn, with the high byte of the stack pointer in the accumulator's.
 */
u16 MenuTaskRun(u8 slot, u8 state)
{
    u16 routine, stack;

    wr8(task_running, slot);
    wr8(DP(menu_tasks, slot), RUNNING);
    if (state != WAITING - 1) {
        wr16(DP(menu_tasks + 6, slot), 0);
        wr16(menu_step, 0);
        routine = rd16(DP(menu_tasks + 2, slot));
        wr16(menu_work, routine);
        (void)MenuTaskGoOn(rd16(menu_work), routine, slot, (u16)(state - 1));
        return stack_pointer();             /* here once the task below has its turn again */
    }
    stack = rd16(DP(menu_tasks + 4, slot));
    slot = rd8(task_running);
    wr8(menu_step, rd8(DP(menu_tasks + 6, slot)));
    if (stack == stack_pointer()) {     /* the task that gave up its turn itself: back to where it did */
        return stack;
    }
    resume_stack(stack);
}

/*
 * @routine C2:8216 MenuTaskEnd
 * WHAT IT DOES: Ends the task that calls it.
 * HOW: Its slot becomes free, and the loop goes on with the next one.
 * WAITS: no.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuTaskEnd(void)
{
    u8 slot = rd8(task_running);

    wr8(DP(menu_tasks, slot), ENDED);
    (void)MenuTaskNextSlot(slot);
}

/*
 * @routine C2:821E MenuTaskPause
 * WHAT IT DOES: A task gives up its turn until the next frame.
 * HOW: State and countdown are made one word, waiting for one frame, and the registers stay on the task's own
 * stack. Whichever widths it is called with, it does the same; the task gets its registers back.
 * WAITS: one frame, in which the other tasks run.
 * Entry: nothing. Exit: every register but A as before; the accumulator holds nothing of use.
 */
u16 MenuTaskPause(void)
{
    return MenuTaskStop(W(1, WAITING), 0, 0);
}

u16 MenuTaskPause_x16(void)
{
    return MenuTaskStop(W(1, WAITING), 0, 0);
}

void MenuTaskPause_a16x16(void)
{
    (void)MenuTaskStop(W(1, WAITING), 0, 0);
}

/*
 * @routine C2:822B MenuTaskPauseFrames
 * WHAT IT DOES: A task gives up its turn for some frames.
 * HOW: Like the pause for one frame, with the number given as the countdown.
 * WAITS: that many frames, in which the other tasks run.
 * Entry: frames; x is kept on the stack for the task. Exit: the index registers as before.
 */
void MenuTaskPauseFrames(u8 frames, u16 x)
{
    (void)MenuTaskStop(W(frames, WAITING), 0, LO(x));
}

/*
 * @routine C2:8236 MenuTaskStop
 * WHAT IT DOES: Puts the running task aside until its countdown is over.
 * HOW: State and countdown, its stack pointer and its step go into its slot, and the loop goes on.
 * WAITS: no; the task that called goes on when its turn comes.
 * Entry: state in the low byte, frames in the high one; the two others are the registers the task left on its
 * stack, which are taken off again when it goes on. Exit: it does not come back by itself.
 */
u16 MenuTaskStop(u16 state_and_frames, u8 s1, u8 s2)
{
    u8 slot = rd8(task_running);

    (void)s1;
    (void)s2;
    wr16(DP(menu_tasks, slot), state_and_frames);
    wr16(DP(menu_tasks + 4, slot), stack_pointer());
    wr8(DP(menu_tasks + 6, slot), rd8(menu_step));
    return MenuTaskNextSlot(slot);
}

/*
 * @routine C2:8249 MenuTaskStart
 * WHAT IT DOES: Starts a task.
 * HOW: Its routine goes into the slot, and the slot's state and countdown say that it begins at its next
 * turn.
 * WAITS: no.
 * Entry: routine is its address in this bank; slot is the slot's offset. Exit: nothing.
 */
void MenuTaskStart(u16 routine, u16 slot)
{
    wr16(DP(menu_tasks + 2, slot), routine);
    wr16(DP(menu_tasks, slot), START_NOW);
}

/*
 * @routine C2:8255 MenuTasksStop
 * WHAT IT DOES: Stops several tasks.
 * HOW: The mask is shifted out bit by bit, the lowest for slot 0; each set bit frees its slot.
 * WAITS: no.
 * Entry: mask; x comes back if no bit is set. Exit: x the last slot freed; of y only the high byte counts, 0.
 */
struct r_x16_y16 MenuTasksStop(u8 mask, u8 x)
{
    u8 slot;

    wr8(menu_work, mask);
    for (slot = 0; slot < TASKS_END; slot += TASK_BYTES) {
        u8 left = rd8(menu_work);

        wr8(menu_work, left >> 1);
        if (left & 1) {
            x = slot;
            wr8(DP(menu_tasks, slot), ENDED);
        }
    }
    return (struct r_x16_y16){ x, 0 };
}

/*
 * @routine C2:826C MenuMainTaskPause
 * WHAT IT DOES: The end of the main task's loop: the other tasks have their turn before the screen's next
 * step.
 * HOW: A pause of one frame, then the loop's beginning. The steps of the screens come back to here.
 * WAITS: one frame, in which the other tasks run.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuMainTaskPause(void)
{
    MenuTaskPause_a16x16();
    MenuMainTask();
}

/*
 * @routine C2:826F MenuMainTask
 * WHAT IT DOES: The main task: runs the current step of the current screen, once a frame.
 * HOW: The screen's number picks one of sixteen step tables, the step's number a routine in it. The game puts
 * the address of the pause above on the stack, so that a step that ends goes on there.
 * WAITS: the pause does, one frame.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuMainTask(void)
{
    u8 step, screen;
    u16 routine;

    wr8(screen_steps_bank, 0xC2);
    step = (u8)(rd8(menu_step) << 1);
    screen = (u8)(rd8(menu_screen) << 1);
    wr16(menu_work_pointer, rd16(screen_step_lists + screen));
    routine = rd16(rd24(menu_work_pointer) + step);
    wr16(menu_work, routine);
    MenuScreenStep(rd16(menu_work), routine, step);
    MenuMainTaskPause();
}
