/* The scenes' two lists of tasks, one for each frame and one for each vertical blank, and the tasks that run
   the object scripts. */
#include "ct.h"

enum {
    OBJECT_A = 0x0A00,          /* the pages of low work RAM the two objects count on */
    OBJECT_B = 0x0B00,
    FRAME_LIST_END = 0x20,      /* sixteen tasks */
    BLANK_LIST_END = 0x10       /* eight */
};

/* Both searches go on through work RAM until they find what they look for. */
static void take_out(u32 list, u16 task)
{
    u16 at = 0;

    while (rd16(list + at) != task) {
        at += 2;
    }
    wr16(list + at, 0);
}

static void put_in(u32 list, u16 task)
{
    u16 at = 0;

    while (rd16(list + at) != 0) {
        at += 2;
    }
    wr16(list + at, task);
}

/*
 * @routine 7E:3749 SceneObjectA
 * WHAT IT DOES: A frame task: runs the first object's script.
 * HOW: Sets the direct page to the object's own and calls the interpreter in the ROM.
 * WAITS: no.
 * Entry: list carried through. Exit: what the script's last command left.
 */
struct r_a8_y16_c SceneObjectA(u16 list)
{
    return SceneScriptRun(list, OBJECT_A);
}

/*
 * @routine 7E:3754 SceneObjectB
 * WHAT IT DOES: A frame task: runs the second object's script.
 * HOW: Sets the direct page to the object's own and calls the interpreter in the ROM.
 * WAITS: no.
 * Entry: list carried through. Exit: the same, as the script's last command left it.
 */
u16 SceneObjectB(u16 list)
{
    return SceneScriptRun(list, OBJECT_B).y;
}

/*
 * @routine 7E:37F3 SceneRunForScript
 * WHAT IT DOES: Runs a routine of this program for an object's script.
 * HOW: A call through the address the interpreter has put into work RAM.
 * WAITS: whatever the routine waits for.
 * Entry: list and carry handed to it; page the object's page. Exit: list as it left it.
 */
u16 SceneRunForScript(u16 list, bool carry, u16 page)
{
    return SceneScriptRoutine(rd16(scene_scratch), list, carry, page);
}

/*
 * @routine 7E:37FA SceneRunSoundSystem
 * WHAT IT DOES: A frame task: lets the sound system of the field do its work of a frame.
 * HOW: Calls it through the jump table of its bank, and puts what stands at the multiplier's registers back
 * after it. Those registers cannot really be read, so what is put back is what the bus held; and a caller
 * whose data bank is work RAM only keeps the word that lies there at the same address.
 * WAITS: no.
 * Entry: bank and page the data bank and direct page of the task or script that calls. Exit: the last index
 * the sound system used.
 */
u16 SceneRunSoundSystem(u8 bank, u16 page)
{
    u32 kept = AT(0x00, page + 0xF0);
    struct r_a16_y16 done;

    wr16(kept, rd16(AT(bank, WRMPYA)));
    done = FieldMoveColoursEntry();
    wr16(AT(bank, WRMPYA), rd16(kept));
    return done.y;
}

/*
 * @routine 7E:3934 SceneRemoveFrameTask
 * WHAT IT DOES: Takes a routine out of the list of those that run every frame.
 * HOW: Looks through the list and clears its word. If it is not there, the search runs on through work RAM.
 * WAITS: no.
 * Entry: task the routine. Exit: nothing.
 */
void SceneRemoveFrameTask(u16 task)
{
    take_out(frame_tasks, task);
}

/*
 * @routine 7E:3949 SceneRemoveBlankTask
 * WHAT IT DOES: Takes a routine out of the list of those that run in every vertical blank.
 * HOW: Looks through the list and clears its word. If it is not there, the search runs on through work RAM.
 * WAITS: no.
 * Entry: task the routine. Exit: nothing.
 */
void SceneRemoveBlankTask(u16 task)
{
    take_out(vblank_tasks, task);
}

/*
 * @routine 7E:395E SceneAddFrameTask
 * WHAT IT DOES: Puts a routine into the list of those that run every frame.
 * HOW: Takes the first free word; a full list is not looked for.
 * WAITS: no.
 * Entry: task the routine. Exit: nothing.
 */
void SceneAddFrameTask(u16 task)
{
    put_in(frame_tasks, task);
}

/*
 * @routine 7E:3974 SceneAddBlankTask
 * WHAT IT DOES: Puts a routine into the list of those that run in every vertical blank.
 * HOW: Takes the first free word; a full list is not looked for.
 * WAITS: no.
 * Entry: task the routine. Exit: nothing.
 */
void SceneAddBlankTask(u16 task)
{
    put_in(vblank_tasks, task);
}

/*
 * @routine 7E:398A SceneRunFrameTasks
 * WHAT IT DOES: Runs the frame's tasks, one after the other.
 * HOW: Begins the loop below at the list's start.
 * WAITS: no.
 * Entry: list handed to the first task; carry the last one. Exit: the last carry.
 */
bool SceneRunFrameTasks(u16 list, bool carry)
{
    return SceneRunFrameTask(0, list, carry).c;
}

/*
 * @routine 7E:398F SceneRunFrameTask
 * WHAT IT DOES: Runs one of the frame's tasks and goes on with the rest.
 * HOW: The list looked at is the copy made at the start of the frame. The original puts its registers on the
 * stack around the call; a task that ends itself takes them from there and goes on with the loop on its own,
 * so there is nothing left to do here after it.
 * WAITS: no.
 * Entry: task the place in the list; list handed to the task; carry the last one. Exit: list as the last task
 * left it, and the last carry.
 */
struct r_y16_c SceneRunFrameTask(u16 task, u16 list, bool carry)
{
    u16 routine = rd16(frame_tasks_running + task);

    if (routine != 0) {
        struct r_y16_drop done;

        done = SceneFrameTask(rd16(frame_tasks_running + task), routine, task, list, carry, 0x00, 0, task);
        if (done.drop) {
            return (struct r_y16_c){ done.y, true };
        }
        list = done.y;
    }
    return SceneNextFrameTask(task, list);
}

/*
 * @routine 7E:399F SceneNextFrameTask
 * WHAT IT DOES: Goes on to the next of the frame's tasks, or ends after the sixteenth.
 * HOW: The place in the list goes on by a word.
 * WAITS: no.
 * Entry: task the place in the list; list handed to the next task. Exit: list as the last task left it, carry
 * set.
 */
struct r_y16_c SceneNextFrameTask(u16 task, u16 list)
{
    task += 2;
    if (task != FRAME_LIST_END) {
        return SceneRunFrameTask(task, list, task >= FRAME_LIST_END);
    }
    return (struct r_y16_c){ list, true };
}

/*
 * @routine 7E:39A7 SceneEndFrameTask
 * WHAT IT DOES: The way out for a frame task that is done for good: it is taken off the list.
 * HOW: Clears its word and goes on with the tasks after it.
 * WAITS: no.
 * Entry: list carried through; task its place in the list. Exit: list as the last task left it.
 */
u16 SceneEndFrameTask(u16 list, u16 task)
{
    wr16(frame_tasks + task, 0);
    return SceneNextFrameTask(task, list).y;
}

/*
 * @routine 7E:39B1 SceneReplaceFrameTask
 * WHAT IT DOES: The way out for a frame task that leaves its place to another, from the next frame on.
 * HOW: Writes the other's address over its own and goes on with the tasks after it.
 * WAITS: no.
 * Entry: next the other routine; list carried through; task the place in the list. Exit: list as the last
 * task left it.
 */
u16 SceneReplaceFrameTask(u16 next, u16 list, u16 task)
{
    wr16(frame_tasks + task, next);
    return SceneNextFrameTask(task, list).y;
}

/*
 * @routine 7E:39BE SceneRunBlankTasks
 * WHAT IT DOES: Runs the tasks of the vertical blank, one after the other.
 * HOW: Begins the loop below at the list's start.
 * WAITS: no.
 * Entry: carry the last one, handed to the first task. Exit: nothing.
 */
void SceneRunBlankTasks(bool carry)
{
    SceneRunBlankTask(0, carry);
}

/*
 * @routine 7E:39C3 SceneRunBlankTask
 * WHAT IT DOES: Runs one task of the vertical blank and goes on with the rest.
 * HOW: The list is the living one, so a task put into it further on runs in the same blank. A task that ends
 * itself goes on with the loop on its own.
 * WAITS: no.
 * Entry: task the place in the list; carry the last one. Exit: nothing.
 */
void SceneRunBlankTask(u16 task, bool carry)
{
    if (rd16(vblank_tasks + task) != 0) {
        if (SceneBlankTask(rd16(vblank_tasks + task), carry, task)) {
            return;
        }
    }
    SceneNextBlankTask(task);
}

/*
 * @routine 7E:39D6 SceneNextBlankTask
 * WHAT IT DOES: Goes on to the next task of the vertical blank, or ends after the eighth.
 * HOW: The place in the list goes on by a word.
 * WAITS: no.
 * Entry: task the place in the list. Exit: nothing.
 */
void SceneNextBlankTask(u16 task)
{
    task += 2;
    if (task != BLANK_LIST_END) {
        SceneRunBlankTask(task, task >= BLANK_LIST_END);
    }
}

/*
 * @routine 7E:39DE SceneEndBlankTask
 * WHAT IT DOES: The way out for a blank task that is done for good: it is taken off the list.
 * HOW: Clears its word and goes on with the tasks after it.
 * WAITS: no.
 * Entry: task its place in the list. Exit: nothing.
 */
void SceneEndBlankTask(u16 task)
{
    wr16(vblank_tasks + task, 0);
    SceneNextBlankTask(task);
}

/*
 * @routine 7E:39E8 SceneReplaceBlankTask
 * WHAT IT DOES: The way out for a blank task that leaves its place to another. Nothing found calls it.
 * HOW: Writes the other's address over its own, but then goes on in the loop of the frame's tasks instead of
 * its own: an original slip that would have run those in the vertical blank.
 * WAITS: no.
 * Entry: next the other routine; list carried through; task the place in the list. Exit: nothing.
 */
void SceneReplaceBlankTask(u16 next, u16 list, u16 task)
{
    wr16(vblank_tasks + task, next);
    (void)SceneNextFrameTask(task, list);
}
