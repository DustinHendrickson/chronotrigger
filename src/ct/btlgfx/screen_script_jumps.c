/*
 * Full-screen effects of battle, script opcodes: jumps, loops and calls. Most jumps go a number of
 * bytes back, and so make a loop that waits for something, one step at a time.
 *
 * `kept` is the 16-bit accumulator a routine is entered with; only its high byte counts, which is
 * part of the indexes made from operands.
 */
#include "ct.h"

/* An operand of the running opcode, alone or below the accumulator's high byte. */
static u8 operand(u16 n)
{
    return rd8(rd24(screen_script_pointer) + n);
}

static u16 index_operand(u16 kept, u16 n)
{
    return W(HI(kept), operand(n));
}

/* Takes the script back by the number of bytes in an operand. */
static u16 go_back(u16 kept, u16 n)
{
    u16 at;

    wr16(screen_scratch, index_operand(kept, n));
    at = rd16(screen_script_pointer);
    wr16(screen_script_pointer, (u16)(at - rd16(screen_scratch)));
    return 0;
}

/* Remembers where a counted loop starts and how often it runs. */
static u16 start_loop(void)
{
    u16 record = rd16(screen_script_record);

    wr8(script_loop_count + record, (u8)(operand(0) + 1));
    wr16(script_loop_start + record, rd16(screen_script_pointer));
    return record;
}

/*
 * @routine CD:17E5 BattleGfxScreenBackUntilSignal
 * WHAT IT DOES: Screen script opcode: goes back until the signal of the special effects comes.
 * HOW: The operand is the number of bytes. The signal is cleared either way.
 * WAITS: no; the script goes round once a step.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
 */
u16 BattleGfxScreenBackUntilSignal(u16 kept)
{
    if (rd8(script_signal) == 0) {
        kept = go_back(kept, 0);
    }
    wr8(script_signal, 0);
    return kept;
}

/*
 * @routine CD:1813 BattleGfxScreenBackWhileLoading
 * WHAT IT DOES: Screen script opcode: goes back while graphics asked for are not loaded yet.
 * HOW: The operand is the number of bytes.
 * WAITS: no; the script goes round once a step.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
 */
u16 BattleGfxScreenBackWhileLoading(u16 kept)
{
    if (rd8(extra_tiles_wanted) == 0) {
        return kept;
    }
    return go_back(kept, 0);
}

/*
 * @routine CD:1A51 BattleGfxScreenGoBack
 * WHAT IT DOES: Takes the script back by the second operand; the end of two conditional jumps.
 * HOW: The number is a byte below the accumulator's high byte.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenGoBack(u16 kept)
{
    return go_back(kept, 1);
}

/*
 * @routine CD:1A66 BattleGfxScreenBackUntilWide
 * WHAT IT DOES: Screen script opcode: goes back until a circle has grown to its full radius.
 * HOW: Operands: the circle, the number of bytes. The full radius is one of the shared variables.
 * WAITS: no; the script goes round once a step.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
 */
u16 BattleGfxScreenBackUntilWide(u16 kept)
{
    u8 radius = rd8(circle_radius + index_operand(kept, 0));

    if (radius != rd8(script_variables + 14)) {
        return BattleGfxScreenGoBack(W(HI(kept), radius));
    }
    inc16(screen_script_pointer);
    return kept;
}

/*
 * @routine CD:1A7A BattleGfxScreenBackUntilGone
 * WHAT IT DOES: Screen script opcode: goes back until a circle has shrunk to nothing.
 * HOW: Operands: the circle, the number of bytes.
 * WAITS: no; the script goes round once a step.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
 */
u16 BattleGfxScreenBackUntilGone(u16 kept)
{
    u8 radius = rd8(circle_radius + index_operand(kept, 0));

    if (radius != 0) {
        return BattleGfxScreenGoBack(W(HI(kept), radius));
    }
    inc16(screen_script_pointer);
    return kept;
}

/*
 * @routine CD:1ABE BattleGfxScreenJumpByHighNibble
 * WHAT IT DOES: Screen script opcode: jumps by the upper four bits of a shared variable.
 * HOW: The operand is the variable; a list of addresses follows it.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenJumpByHighNibble(u16 kept)
{
    u8 value = rd8(script_variables + index_operand(kept, 0));

    return BattleGfxScreenJumpFromList(W(HI(kept), (value & 0xF0) >> 3));
}

/*
 * @routine CD:1ACB BattleGfxScreenJumpByLowNibble
 * WHAT IT DOES: Screen script opcode: jumps by the lower four bits of a shared variable.
 * HOW: The operand is the variable; a list of addresses follows it.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: 0.
 */
u16 BattleGfxScreenJumpByLowNibble(u16 kept)
{
    u8 value = rd8(script_variables + index_operand(kept, 0));

    return BattleGfxScreenJumpFromList(W(HI(kept), (value & 0x0F) << 1));
}

/*
 * @routine CD:1AD4 BattleGfxScreenJumpFromList
 * WHAT IT DOES: Goes on at an address from the list behind the opcode's operand.
 * HOW: One less than the address is stored, as the engine adds 1 after every opcode.
 * WAITS: no.
 * Entry: twice the entry's number. Exit: 0.
 */
u16 BattleGfxScreenJumpFromList(u16 entry)
{
    u16 target = rd16(rd24(screen_script_pointer) + (u16)(entry + 1));

    wr16(screen_script_pointer, (u16)(target - 1));
    return 0;
}

/*
 * @routine CD:1B5E BattleGfxScreenJumpIfSpecialEnemy
 * WHAT IT DOES: Screen script opcode: jumps if the battle has a special enemy of the first kind, one
 * whose colours lie among the background's.
 * HOW: The operand is the address. The top bit of the kind, which stops the sparing of its colours,
 * does not matter here.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
 */
u16 BattleGfxScreenJumpIfSpecialEnemy(u16 kept)
{
    if ((rd8(special_enemy_kind) & 0x7F) == 1) {
        return BattleGfxScreenJump();
    }
    inc16(screen_script_pointer);
    return kept;
}

/*
 * @routine CD:1B6D BattleGfxScreenJump
 * WHAT IT DOES: Screen script opcode: jumps.
 * HOW: The operand is the address, a word.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenJump(void)
{
    wr16(screen_script_pointer, (u16)(rd16(rd24(screen_script_pointer)) - 1));
    return 0;
}

/*
 * @routine CD:1E07 BattleGfxScreenBackWhileColors
 * WHAT IT DOES: Screen script opcode: goes back while one of the last four colour changes still runs.
 * HOW: The operand is the number of bytes. Their mode bytes are all 0 once they are through.
 * WAITS: no; the script goes round once a step.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
 */
u16 BattleGfxScreenBackWhileColors(u16 kept)
{
    u8 busy = rd8(colour_change_entries + 36);

    busy |= rd8(colour_change_entries + 24);
    busy |= rd8(colour_change_entries + 12);
    busy |= rd8(colour_change_entries);
    if (busy == 0) {
        return kept;
    }
    return go_back(kept, 0);
}

/*
 * @routine CD:2518 BattleGfxScreenBackUntilVariable
 * WHAT IT DOES: Screen script opcode: goes back until a shared variable is no longer 0.
 * HOW: Operands: the variable, the number of bytes. So a screen script waits for an animation script.
 * WAITS: no; the script goes round once a step.
 * Entry: only the high byte of the accumulator. Exit: the same, or 0 after a jump.
 */
u16 BattleGfxScreenBackUntilVariable(u16 kept)
{
    if (rd8(script_variables + index_operand(kept, 0)) == 0) {
        return go_back(kept, 1);
    }
    inc16(screen_script_pointer);
    return kept;
}

/*
 * @routine CD:2EA2 BattleGfxScreenLoopStart
 * WHAT IT DOES: Screen script opcode: starts a counted loop.
 * HOW: The operand is how often to repeat; 1 is added, as the first time counts too. One loop a
 * script, no loop inside a loop.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenLoopStart(void)
{
    start_loop();
    return 0;
}

/*
 * @routine CD:2EB5 BattleGfxScreenLoopEnd
 * WHAT IT DOES: Screen script opcode: the end of a counted loop.
 * HOW: Back to the start while times are left.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenLoopEnd(void)
{
    u16 record = rd16(screen_script_record);

    if (dec8(script_loop_count + record) != 0) {
        wr16(screen_script_pointer, rd16(script_loop_start + record));
    } else {
        dec16(screen_script_pointer);
    }
}

/*
 * @routine CD:2EC8 BattleGfxScreenFrameLoopStart
 * WHAT IT DOES: Screen script opcode: starts a counted loop that shows other tile maps each time.
 * HOW: As the plain loop, and the script's frame offset starts at 0.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenFrameLoopStart(void)
{
    u16 record = start_loop();

    wr8(script_frame_offset + record, 0);
    return 0;
}

/*
 * @routine CD:2EDE BattleGfxScreenFrameLoopEnd
 * WHAT IT DOES: Screen script opcode: the end of a counted loop that shows other tile maps each time.
 * HOW: While times are left it goes back to the start with the frame offset one higher; at the end
 * the offset is 0 again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenFrameLoopEnd(void)
{
    u16 record = rd16(screen_script_record);

    if (dec8(script_loop_count + record) != 0) {
        wr16(screen_script_pointer, rd16(script_loop_start + record));
        inc8(script_frame_offset + record);
    } else {
        wr8(script_frame_offset + record, 0);
        dec16(screen_script_pointer);
    }
}

/*
 * @routine CD:2F4E BattleGfxScreenCall
 * WHAT IT DOES: Screen script opcode: calls a part of the scripts.
 * HOW: The operand is the address, a word. One place to come back to is kept, so a part cannot call
 * another.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenCall(void)
{
    u16 record = rd16(screen_script_record);

    wr16(script_return_place + record, (u16)(rd16(screen_script_pointer) + 1));
    wr16(screen_script_pointer, (u16)(rd16(rd24(screen_script_pointer)) - 1));
    return 0;
}

/*
 * @routine CD:2F61 BattleGfxScreenReturn
 * WHAT IT DOES: Screen script opcode: goes back behind the last call.
 * HOW: The kept place is the last byte of the call, and the engine adds 1.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenReturn(void)
{
    u16 record = rd16(screen_script_record);

    wr16(screen_script_pointer, rd16(script_return_place + record));
    return 0;
}
