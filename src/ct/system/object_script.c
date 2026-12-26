/* The scenes' object scripts: how a script is read, and the commands that decide where it goes on. Two
   objects take turns, each with a page of low work RAM for its own: sixteen words it counts with, the place
   in its script, seven loop counters and a place to return to. The parameter page says which. */
#include "ct.h"

enum {
    SCRIPT_BANK = 0x7E,
    PLACE = 0x20,               /* in the object's page: where it is in its script */
    COUNTERS = 0x22,
    RETURN_PLACE = 0x30,
    WORK = 0xF0,                /* the command, or which of the sixteen words is meant */
    JUMPS = 0x80,               /* commands from here on do not work on the sixteen words */
    OTHER_WORD = 0x20,          /* the operand names another word instead of being a number */
    LOOP_AND_GO_ON = 0x80,
    LOOP_AND_END_FRAME = 0x90
};

/* The word at the object's place in its script. */
static u16 script_word(u16 page)
{
    return rd16(AT(SCRIPT_BANK, rd16(AT(0x00, page + PLACE))));
}

/*
 * @routine C3:0AFF SceneScriptRun
 * WHAT IT DOES: Runs one object's script for a frame; the door for the scene program.
 * HOW: A call to the interpreter in this bank.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptRun(u16 list, u16 page)
{
    return SceneScriptNext(list, page);
}

/*
 * @routine C3:0B03 SceneScriptNext
 * WHAT IT DOES: Reads and does the script's commands, one after the other, until one of them ends the frame.
 * HOW: Commands below $80 set one of the object's sixteen words (low four bits) or add to it: with bit 5
 * clear a number that follows, with bit 5 set another of the sixteen words. $8n and $9n are loops. The rest
 * go by the low four bits through a table of sixteen; only $F0 to $FF are used.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptNext(u16 list, u16 page)
{
    u32 place = AT(0x00, page + PLACE), work = AT(0x00, page + WORK);
    u16 command, kind, index;

    for (;;) {
        u16 value;

        command = script_word(page);
        (void)inc16(place);
        if (command & JUMPS) {
            break;
        }
        wr16(work, (u16)((command & 0x0F) << 1));
        wr16(work, (u16)(page + rd16(work)));
        kind = command & 0xF0;
        if ((kind & OTHER_WORD) == 0) {
            if (kind == 0) {
                value = script_word(page);
            } else {
                value = rd16(AT(SCRIPT_BANK, rd16(work)));
                value = (u16)(value + script_word(page));
            }
            (void)inc16(place);
        } else {
            u16 from = script_word(page) & 0x1E;

            if (kind == OTHER_WORD) {
                value = rd16(AT(0x00, page + from));
            } else {
                value = rd16(AT(SCRIPT_BANK, rd16(work)));
                value = (u16)(value + rd16(AT(0x00, page + from)));
            }
        }
        (void)inc16(place);
        wr16(AT(SCRIPT_BANK, rd16(work)), value);
    }

    wr16(work, command);
    kind = command & 0xF0;
    if (kind == LOOP_AND_GO_ON) {
        return SceneScriptLoop(list, page);
    }
    if (kind == LOOP_AND_END_FRAME) {
        struct r_a8_c looped = SceneScriptLoopCount(page);

        return (struct r_a8_y16_c){ looped.a, list, looped.c };
    }
    index = (u16)((rd16(work) & 0x0F) << 1);
    return SceneScriptCommands(index, LO(index), list, false, page);
}

/*
 * @routine C3:0B95 SceneScriptEndScene
 * WHAT IT DOES: Script command $FF: ends the scene.
 * HOW: Sets the mark the scene's main loop looks at and stays on the command.
 * WAITS: no.
 * Entry: page the object's page. Exit: 1.
 */
u8 SceneScriptEndScene(u16 page)
{
    (void)dec16(AT(0x00, page + PLACE));
    wr16(scene_over, 1);
    return 1;
}

/*
 * @routine C3:0B9F SceneScriptGoTo
 * WHAT IT DOES: Script command $FE: goes on at another place at once.
 * HOW: The word that follows is the new place.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptGoTo(u16 list, u16 page)
{
    wr16(AT(0x00, page + PLACE), script_word(page));
    return SceneScriptNext(list, page);
}

/*
 * @routine C3:0BA6 SceneScriptGoToNextFrame
 * WHAT IT DOES: Script command $FD: ends the frame and goes on at another place in the next.
 * HOW: The word that follows is the new place.
 * WAITS: no.
 * Entry: page the object's page. Exit: the low byte of the new place.
 */
u8 SceneScriptGoToNextFrame(u16 page)
{
    u16 target = script_word(page);

    wr16(AT(0x00, page + PLACE), target);
    SceneScriptEndFrame();
    return LO(target);
}

/*
 * @routine C3:0BAA SceneScriptEndFrame
 * WHAT IT DOES: Script command $FC: ends the frame; the script goes on after it in the next.
 * HOW: It only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneScriptEndFrame(void)
{
}

/*
 * @routine C3:0BB1 SceneScriptSkipWord
 * WHAT IT DOES: Goes on with the script after a command's last word.
 * HOW: Steps over one byte here and one in the routine it goes on with.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptSkipWord(u16 list, u16 page)
{
    (void)inc16(AT(0x00, page + PLACE));
    return SceneScriptSkipByte(list, page);
}

/*
 * @routine C3:0BB5 SceneScriptSkipByte
 * WHAT IT DOES: Goes on with the script after a command's last byte.
 * HOW: Steps over it.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptSkipByte(u16 list, u16 page)
{
    (void)inc16(AT(0x00, page + PLACE));
    return SceneScriptNext(list, page);
}

/*
 * @routine C3:0C28 SceneScriptSkipByteFar
 * WHAT IT DOES: Goes on with the script after a command's last byte.
 * HOW: A stepping stone: a short branch on to the routine above, which the commands near it use too.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptSkipByteFar(u16 list, u16 page)
{
    return SceneScriptSkipByte(list, page);
}

/*
 * @routine C3:0C7C SceneScriptCall
 * WHAT IT DOES: Script command $F3: runs another piece of script and comes back.
 * HOW: Notes the place after its word, then goes there. There is room for one return place only.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptCall(u16 list, u16 page)
{
    wr16(AT(0x00, page + RETURN_PLACE), (u16)(rd16(AT(0x00, page + PLACE)) + 2));
    return SceneScriptGoTo(list, page);
}

/*
 * @routine C3:0C85 SceneScriptReturn
 * WHAT IT DOES: Script command $F4: goes back to where the script was called from.
 * HOW: Takes the place noted by the call.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptReturn(u16 list, u16 page)
{
    wr16(AT(0x00, page + PLACE), rd16(AT(0x00, page + RETURN_PLACE)));
    return SceneScriptNext(list, page);
}

/*
 * @routine C3:0C8C SceneScriptLoop
 * WHAT IT DOES: Script commands $80 to $8F: a loop, all of whose turns come in the same frame.
 * HOW: Does the loop command below and goes on with the script.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptLoop(u16 list, u16 page)
{
    (void)SceneScriptLoopCount(page);
    return SceneScriptNext(list, page);
}

/*
 * @routine C3:0C92 SceneScriptLoopCount
 * WHAT IT DOES: Script commands $90 to $9F: a loop, one turn a frame.
 * HOW: The low bits choose one of the loop counters. While it is 0 or below the count that follows, it goes
 * up and the script goes back to the place in the second word; then it is cleared and both words are stepped
 * over. The loop's body so runs once more than the count says. There are seven counters before the return
 * place, so a loop numbered 7 would use that instead.
 * WAITS: no.
 * Entry: page the object's page. Exit: the low byte of the new place, and the last carry.
 */
struct r_a8_c SceneScriptLoopCount(u16 page)
{
    u32 place = AT(0x00, page + PLACE);
    u32 counter;
    u16 turns, target;
    bool carry = false;

    counter = (u16)((rd16(AT(0x00, page + WORK)) & 0x0F) << 1);
    counter = AT(0x00, page + COUNTERS + counter);
    turns = rd16(counter);
    if (turns != 0) {
        u16 most = script_word(page);

        carry = turns >= most;
        if (((u16)(turns - most) & 0x8000) == 0) {
            wr16(counter, 0);
            carry = false;
            target = add16(rd16(place), 4, &carry);
            wr16(place, target);
            return (struct r_a8_c){ LO(target), carry };
        }
    }
    wr16(counter, (u16)(turns + 1));
    (void)inc16(place);
    (void)inc16(place);
    target = script_word(page);
    wr16(place, target);
    return (struct r_a8_c){ LO(target), carry };
}
