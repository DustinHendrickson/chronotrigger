/*
 * The animation scripts' commands that count and add. A script has a row of variables that all its parts
 * share, and four numbers it works with; the third and fourth of these are also the place it sets aside.
 */
#include "ct.h"

/* The next command is run in the same frame. */
static u16 advance_at_once(u16 high, u8 length)
{
    inc8(script_run_on);
    return BattleGfxScriptAdvance(W(HI(high), length));
}

static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

/* The variable an operand names. */
static u32 variable_at(u16 high, u16 offset)
{
    return script_variables + W(HI(high), script_byte(offset));
}

/*
 * @routine C1:58EC BattleGfxScriptSetVariable
 * WHAT IT DOES: The script's command that sets a variable.
 * HOW: The first operand is the variable, the second the value.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptSetVariable(u16 a, u16 y)
{
    u32 variable = variable_at(a, (u16)(y + 1));

    wr8(variable, script_byte((u16)(y + 2)));
    return advance_at_once(a, 3);
}

/*
 * @routine C1:58FE BattleGfxScriptSetFirst
 * WHAT IT DOES: The script's command that sets the first of the numbers it works with.
 * HOW: The operand is the value.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptSetFirst(u16 a, u16 y)
{
    wr8(script_number_1, script_byte((u16)(y + 1)));
    return advance_at_once(a, 2);
}

/*
 * @routine C1:590C BattleGfxScriptSetSecond
 * WHAT IT DOES: The script's command that sets the second of the numbers it works with.
 * HOW: The operand is the value.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptSetSecond(u16 a, u16 y)
{
    wr8(script_number_2, script_byte((u16)(y + 1)));
    return advance_at_once(a, 2);
}

/*
 * @routine C1:5931 BattleGfxScriptCountUpVariable
 * WHAT IT DOES: The script's command that adds 1 to a variable.
 * HOW: The operand is the variable.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptCountUpVariable(u16 a, u16 y)
{
    inc8(variable_at(a, (u16)(y + 1)));
    return advance_at_once(a, 2);
}

/*
 * @routine C1:5940 BattleGfxScriptCountUpFirst
 * WHAT IT DOES: The script's command that adds 1 to the first number.
 * HOW: The command has no operands.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptCountUpFirst(u16 a)
{
    inc8(script_number_1);
    return advance_at_once(a, 1);
}

/*
 * @routine C1:594B BattleGfxScriptCountUpSecond
 * WHAT IT DOES: The script's command that adds 1 to the second number.
 * HOW: The command has no operands.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptCountUpSecond(u16 a)
{
    inc8(script_number_2);
    return advance_at_once(a, 1);
}

/*
 * @routine C1:5956 BattleGfxScriptCountDownVariable
 * WHAT IT DOES: The script's command that takes 1 from a variable.
 * HOW: The operand is the variable.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptCountDownVariable(u16 a, u16 y)
{
    dec8(variable_at(a, (u16)(y + 1)));
    return advance_at_once(a, 2);
}

/*
 * @routine C1:5965 BattleGfxScriptCountDownFirst
 * WHAT IT DOES: The script's command that takes 1 from the first number.
 * HOW: The command has no operands.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptCountDownFirst(u16 a)
{
    dec8(script_number_1);
    return advance_at_once(a, 1);
}

/*
 * @routine C1:5970 BattleGfxScriptCountDownSecond
 * WHAT IT DOES: The script's command that takes 1 from the second number.
 * HOW: The command has no operands.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptCountDownSecond(u16 a)
{
    dec8(script_number_2);
    return advance_at_once(a, 1);
}

/*
 * @routine C1:597B BattleGfxScriptAddToVariable
 * WHAT IT DOES: The script's command that adds a value to a variable.
 * HOW: The first operand is the variable, the second the value. The sum goes round at 256.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptAddToVariable(u16 a, u16 y)
{
    u32 variable = variable_at(a, (u16)(y + 1));
    u8 value = script_byte((u16)(y + 2));

    wr8(variable, value + rd8(variable));
    return advance_at_once(a, 3);
}

/*
 * @routine C1:5991 BattleGfxScriptAddToFirst
 * WHAT IT DOES: The script's command that adds a value to the first number.
 * HOW: The operand is the value.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptAddToFirst(u16 a, u16 y)
{
    u8 value = script_byte((u16)(y + 1));

    wr8(script_number_1, value + rd8(script_number_1));
    return advance_at_once(a, 2);
}

/*
 * @routine C1:59A3 BattleGfxScriptAddVariableToFirst
 * WHAT IT DOES: The script's command that adds a variable to the first number.
 * HOW: The operand is the variable.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptAddVariableToFirst(u16 a, u16 y)
{
    u8 value = rd8(variable_at(a, (u16)(y + 1)));

    wr8(script_number_1, value + rd8(script_number_1));
    return advance_at_once(a, 2);
}

/*
 * @routine C1:59E4 BattleGfxScriptCopyVariable
 * WHAT IT DOES: The script's command that copies one variable to another.
 * HOW: The first operand is where from, the second where to.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptCopyVariable(u16 a, u16 y)
{
    u32 from = variable_at(a, (u16)(y + 1));
    u32 to = variable_at(a, (u16)(y + 2));

    wr8(to, rd8(from));
    return advance_at_once(a, 3);
}

/*
 * @routine C1:59FA BattleGfxScriptKeepFirst
 * WHAT IT DOES: The script's command that copies the first number to a variable.
 * HOW: The operand is the variable.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptKeepFirst(u16 a, u16 y)
{
    u32 variable = variable_at(a, (u16)(y + 1));

    wr8(variable, rd8(script_number_1));
    return advance_at_once(a, 2);
}

/*
 * @routine C1:5A70 BattleGfxScriptAddWithin
 * WHAT IT DOES: The script's command that adds to a variable or takes away from it, without going past
 * 0 or 255.
 * HOW: The first operand is the variable, the second the value, from 128 on a negative one.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptAddWithin(u16 a, u16 y)
{
    u16 high = a;
    u32 variable = variable_at(high, (u16)(y + 1));
    u8 value = script_byte((u16)(y + 2));
    u8 sum;
    bool over = false;

    wr8(gfx_work_1, value);
    if (value & 0x80) {
        value = rd8(gfx_work_1);
        sum = add8(value, rd8(variable), &over);
        if (!over) {
            sum = 0;
            high = 0;
        }
    } else {
        sum = add8(value, rd8(variable), &over);
        if (over) {
            sum = 0xFF;
        }
    }
    wr8(variable, sum);
    return advance_at_once(high, 3);
}

/* Exchanges the first number with another one. */
static void swap_with_first(u32 other)
{
    u8 first = rd8(script_number_1);

    wr8(script_number_1, rd8(other));
    wr8(other, first);
}

/*
 * @routine C1:5A99 BattleGfxScriptSwapSecond
 * WHAT IT DOES: The script's command that exchanges the first and the second number.
 * HOW: Two commands do this.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptSwapSecond(u16 a)
{
    swap_with_first(script_number_2);
    return advance_at_once(a, 1);
}

/*
 * @routine C1:5AAF BattleGfxScriptSwapThird
 * WHAT IT DOES: The script's command that exchanges the first number and the third, which is also how
 * far across the place set aside is.
 * HOW: The command has no operands.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptSwapThird(u16 a)
{
    swap_with_first(script_memory_x);
    return advance_at_once(a, 1);
}

/*
 * @routine C1:5AC5 BattleGfxScriptSwapFourth
 * WHAT IT DOES: The script's command that exchanges the first number and the fourth, which is also how
 * far down the place set aside is.
 * HOW: The command has no operands.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptSwapFourth(u16 a)
{
    swap_with_first(script_memory_y);
    return advance_at_once(a, 1);
}
