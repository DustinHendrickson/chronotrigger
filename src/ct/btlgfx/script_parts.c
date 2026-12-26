/*
 * The animation scripts of the battle: running their sixteen parts, and the commands that end a part,
 * wait, and call one piece of script from another. Parts 0 to 2 are for who acts and the two helpers,
 * 3 for the first target, 4 for all targets, 8 to 15 for the effect's own sprites 0 to 7.
 */
#include "ct.h"

enum {
    FIRST_SPRITE = 8,
    PARTS = 16,
    FIRST_FRAME_END = 0xDB      /* bytes from here on end the frame and are not looked up */
};

/* Goes on to the byte so far behind the command's first one. */
static u16 advance(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

/* The byte of the script at an offset from the command. */
static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

/*
 * @routine C1:4BBE BattleGfxRunScriptParts
 * WHAT IT DOES: Gives every part of the action's script that is under way its turn in this frame.
 * HOW: The parts for fighters come first, that for all targets only if there are any, then those for
 * sprites. While the numbers of damage are up, the sprites' parts stand still.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxRunScriptParts(u16 a)
{
    u16 high = a;

    for (u16 part = 0; part < 4; part++) {
        if (rd8(script_part_active + part) != 0) {
            high = BattleGfxRunScriptPart(W(HI(high), 4 * part), part);
        }
    }
    if (rd8(script_part_active + 4) != 0) {
        u8 targets = rd8(number_records + 253);

        targets |= rd8(number_records + 254);
        if (targets != 0) {
            high = BattleGfxRunScriptPart(W(HI(high), 4 * 4), 4);
        }
    }
    if (rd8(numbers_shown) != 0) {
        return high;
    }
    for (u16 part = FIRST_SPRITE; part < PARTS; part++) {
        if (rd8(script_part_active + part) != 0) {
            wr8(script_sprite, LO(part - FIRST_SPRITE));
            high = BattleGfxRunScriptPart(W(HI(high), 4 * part), part);
        }
    }
    return high;
}

/*
 * @routine C1:4C9E BattleGfxRunScriptPart
 * WHAT IT DOES: Runs one part of a script until a command says that it is enough for this frame.
 * HOW: A part that waits only counts down. Else its commands are looked up one after the other; each
 * moves the script on by itself, and sets a mark if the next one is to be run at once. The place is
 * kept in a list of four bytes a part.
 * WAITS: no.
 * Entry: four times the part's number, and its number. Exit: A's high byte.
 */
u16 BattleGfxRunScriptPart(u16 a, u16 y)
{
    u16 high = a;
    u8 command;

    wr8(script_part_offset, LO(a));
    wr8(anim_script_pointer, rd8(script_part_pointers + a));
    wr8(anim_script_pointer + 1, rd8(script_part_pointers + 1 + a));
    wr8(anim_script_pointer + 2, rd8(script_part_pointers + 2 + a));
    wr16(anim_script_slot, y);
    if (rd8(script_part_waits + y) != 0) {
        dec8(script_part_waits + y);
        return high;
    }
    do {
        wr8(script_run_on, 0);
        high = 0;
        command = script_byte(0);
        wr8(anim_script_command, command);
        if (command >= FIRST_FRAME_END) {
            break;
        }
        high = BattleGfxScriptCommand((u16)(command << 1), 0, 0);
    } while (rd8(script_run_on) != 0);
    y = W(HI(high), rd8(script_part_offset));
    wr8(script_part_pointers + y, rd8(anim_script_pointer));
    wr8(script_part_pointers + 1 + y, rd8(anim_script_pointer + 1));
    wr8(script_part_pointers + 2 + y, rd8(anim_script_pointer + 2));
    return high;
}

/*
 * @routine C1:4CF0 BattleGfxScriptEndPart
 * WHAT IT DOES: The script's command that ends this part of it.
 * HOW: Takes the part's mark away; it gets no more turns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScriptEndPart(void)
{
    wr8(script_part_active + rd16(anim_script_slot), 0);
}

/*
 * @routine C1:4CF7 BattleGfxScriptEndAction
 * WHAT IT DOES: The script's command that ends the whole animation. All bytes without a command of
 * their own do this too.
 * HOW: Sets the mark the action's loop looks at, but stays at the command while the numbers of damage
 * are still up.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptEndAction(u16 a)
{
    if (rd8(numbers_shown) != 0) {
        return BattleGfxScriptAdvance(0);
    }
    inc8(action_ended);
    return a;
}

/*
 * @routine C1:56CC BattleGfxScriptCall
 * WHAT IT DOES: The script's command that runs a piece of script kept for all.
 * HOW: Keeps the place behind the command for this part, and goes on at the piece the operand picks
 * from the list of pointers at the bank's beginning. There is one place to keep: a piece cannot call
 * another.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptCall(u16 a, u16 y)
{
    u16 piece = W(HI(a), script_byte((u16)(y + 1)) << 1);
    u16 part = W(HI(a), rd8(script_part_offset));
    bool carry = false;

    wr16(script_part_return + part, add16(2, rd16(anim_script_pointer), &carry));
    wr16(script_part_return + 2 + part, add16(rd16(anim_script_pointer + 2), 0, &carry));
    wr16(anim_script_pointer, rd16(party_animation_bank + piece));
    wr16(anim_script_pointer + 2, BANK(party_animation_bank));
    inc8(script_run_on);
    return BattleGfxScriptAdvance(0);
}

/*
 * @routine C1:56FB BattleGfxScriptReturn
 * WHAT IT DOES: The script's command that goes back to where a common piece was called.
 * HOW: Takes the place kept for this part.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptReturn(u16 a)
{
    u16 part = W(HI(a), rd8(script_part_offset));

    wr16(anim_script_pointer, rd16(script_part_return + part));
    wr16(anim_script_pointer + 2, rd16(script_part_return + 2 + part));
    inc8(script_run_on);
    return BattleGfxScriptAdvance(0);
}

/*
 * @routine C1:5714 BattleGfxScriptWait
 * WHAT IT DOES: The script's command that waits a number of frames.
 * HOW: Sets the part's countdown.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptWait(u16 a, u16 y)
{
    u16 part = rd16(anim_script_slot);

    wr8(script_part_waits + part, script_byte((u16)(y + 1)));
    return advance(a, 2);
}

/*
 * @routine C1:5722 BattleGfxScriptReturnIfZero
 * WHAT IT DOES: The script's command that goes back from a common piece if the fourth of the numbers it
 * works with is 0.
 * HOW: Else goes on with the next command, in the next frame.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptReturnIfZero(u16 a)
{
    if (rd8(script_memory_y) == 0) {
        return BattleGfxScriptReturn(a);
    }
    return advance(a, 1);
}

/* Goes on at once if what was waited for has come, else stays at the command. */
static u16 wait_until(bool come, u16 high, u8 length)
{
    if (!come) {
        return BattleGfxScriptAdvance(0);
    }
    inc8(script_run_on);
    return advance(high, length);
}

/*
 * @routine C1:572C BattleGfxScriptWaitVariable
 * WHAT IT DOES: The script's command that waits until one of its variables has a certain value. The
 * parts of a script keep time with each other this way.
 * HOW: First operand the variable, second the value.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptWaitVariable(u16 a, u16 y)
{
    u16 variable = W(HI(a), script_byte((u16)(y + 1)));
    u8 value = rd8(script_variables + variable);

    return wait_until(value == script_byte((u16)(y + 2)), a, 3);
}

/*
 * @routine C1:5743 BattleGfxScriptWaitFirst
 * WHAT IT DOES: The script's command that waits until the first of the numbers it works with has a
 * certain value.
 * HOW: The operand is the value.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptWaitFirst(u16 a, u16 y)
{
    u8 value = script_byte((u16)(y + 1));

    return wait_until(value == rd8(script_number_1), a, 2);
}

/*
 * @routine C1:5756 BattleGfxScriptWaitSecond
 * WHAT IT DOES: The same with the second number.
 * HOW: The operand is the value.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptWaitSecond(u16 a, u16 y)
{
    u8 value = script_byte((u16)(y + 1));

    return wait_until(value == rd8(script_number_2), a, 2);
}

/*
 * @routine C1:5769 BattleGfxScriptEndIfNoTarget
 * WHAT IT DOES: The script's command that ends this part if the action has fewer targets than the
 * operand says, so that only as many sprites fly as there are enemies to hit.
 * HOW: The list of targets ends with a byte whose top bit is set.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptEndIfNoTarget(u16 a, u16 y)
{
    u16 target = W(HI(a), script_byte((u16)(y + 1)));

    if (rd8(action_targets + target) & 0x80) {
        BattleGfxScriptEndPart();
        return a;
    }
    inc8(script_run_on);
    return advance(a, 2);
}

/*
 * @routine C1:5D18 BattleGfxScriptSkipByte
 * WHAT IT DOES: A command of the script that does nothing for a frame.
 * HOW: Passes over itself and one operand.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptSkipByte(u16 a)
{
    return advance(a, 2);
}
