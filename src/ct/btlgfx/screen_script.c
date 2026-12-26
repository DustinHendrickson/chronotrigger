/*
 * Full-screen effects of battle: the engine that runs their scripts. Two scripts run side by side,
 * each with a record of 16 bytes, and every step may show another tile map.
 *
 * In a script a byte below $7F shows a tile map and ends the step, $7F only ends the step, $FF ends
 * the script, and everything else is an opcode with its operands behind it. While an opcode runs, the
 * script pointer stands at its first operand. The engine moves it on by one afterwards, so an opcode
 * with several operands adds the rest itself, and one without takes one back.
 *
 * `kept` in these routines is the 16-bit accumulator the original is entered with. Reading a byte
 * leaves its high half alone, and that half goes into every index made from the byte.
 */
#include "ct.h"

enum {
    SCRIPT_RECORD = 0x10,           /* bytes a script's record takes */
    SCRIPT_RECORDS_END = 0x20,
    SHOW_NOTHING = 0x7F,
    END_OF_SCRIPT = 0xFF
};

/* An operand of the running opcode. */
static u8 operand(u16 n)
{
    return rd8(rd24(screen_script_pointer) + n);
}

/*
 * @routine CD:15D5 BattleGfxStartScreenScript
 * WHAT IT DOES: Starts one of the two scripts of a full-screen effect.
 * HOW: A table gives the script's place. Its first byte is the number of frames a step lasts; the
 * script proper follows. The countdown and the mark that it runs are counted up from 0.
 * WAITS: no.
 * Entry: the script's number, the record ($00 or $10). Exit: 0.
 */
u16 BattleGfxStartScreenScript(u16 script, u16 record)
{
    wr16(shake_setting, rd16(screen_script_addresses + (u16)(script << 1)));
    wr8(screen_scratch_offset, 0xD1);
    wr8(script_bank + record, 0xD1);
    wr8(script_step_frames + record, rd8(rd24(shake_setting)) & 0x0F);
    inc8(script_step_countdown + record);
    wr16(script_pointer + record, (u16)(rd16(shake_setting) + 1));
    inc8(script_running + record);
    return 0;
}

/*
 * @routine CD:1609 BattleGfxRunScreenScripts
 * WHAT IT DOES: The frame's work on a full-screen effect: gives each script whose time has come its
 * next step, and ends the effect when both have ended.
 * HOW: The kind of scroll table is set back first; opcodes choose another one every frame they need
 * it. A few effects start from 0, the others from 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxRunScreenScripts(void)
{
    struct r_a16_c kind;
    u16 ended = 0;
    u8 running;

    if (rd8(layers_to_restore) != 0) {
        return;
    }
    running = rd8(effect_running);
    if (running == 0) {
        return;
    }
    kind = BattleGfxEffectUsesLayers(running);
    wr8(scroll_builder, kind.c ? 1 : LO(kind.a));
    for (u16 record = 0; record != SCRIPT_RECORDS_END; record += SCRIPT_RECORD) {
        if (rd8(script_running + record) == 0) {
            ended++;
        } else if (dec8(script_step_countdown + record) == 0) {
            u8 frames = rd8(script_step_frames + record);

            wr8(script_step_countdown + record, frames);
            BattleGfxScreenScriptStep(frames, record);
        }
    }
    if (ended == 2) {
        wr8(effect_running, 0);
        inc8(layers_to_restore);
    }
}

/*
 * @routine CD:1654 BattleGfxScreenScriptStep
 * WHAT IT DOES: Runs a script up to the end of its step.
 * HOW: Opcodes are done one after the other until a byte that ends the step. The byte of a tile map,
 * plus the script's frame offset, is a number of maps of $200 bytes in the buffer; it is noted for
 * the transfer.
 * WAITS: no.
 * Entry: only the high byte of the accumulator, the record. Exit: nothing.
 */
void BattleGfxScreenScriptStep(u16 kept, u16 record)
{
    wr16(screen_script_pointer, rd16(script_pointer + record));
    wr8(screen_script_pointer + 2, rd8(script_bank + record));
    for (;;) {
        u8 code = operand(0);

        if (code == SHOW_NOTHING) {
            wr16(script_pointer + record, (u16)(rd16(screen_script_pointer) + 1));
            return;
        }
        if (code < 0x80) {
            u8 map = (u8)(code + rd8(script_frame_offset + record));

            wr16(effect_map_source, (u16)((W(map, HI(kept)) << 1) + 0xD000));
            wr16(script_pointer + record, (u16)(rd16(screen_script_pointer) + 1));
            inc8(effect_map_ready);
            return;
        }
        if (code == END_OF_SCRIPT) {
            wr8(script_running + record, 0);
            return;
        } else {
            struct r_a16_x16 after = BattleGfxScreenScriptOpcode(W(HI(kept), code), record);

            kept = after.a;
            record = after.x;
        }
        inc16(screen_script_pointer);
    }
}

/*
 * @routine CD:16A6 BattleGfxScreenScriptOpcode
 * WHAT IT DOES: Does one opcode of a screen script.
 * HOW: The byte without its top bit, doubled, is the index of the routine. The script pointer goes on
 * to the first operand, and the record's number is kept where every opcode finds it.
 * WAITS: no.
 * Entry: the opcode in the low byte, the record. Exit: the accumulator, of which only the high byte
 * counts, and the record.
 */
struct r_a16_x16 BattleGfxScreenScriptOpcode(u16 code, u16 record)
{
    struct r_a16_x16 after;
    u16 index = W(HI(code), LO(code) << 1);

    wr16(screen_script_record, record);
    inc16(screen_script_pointer);
    after.a = BattleGfxScreenOpcode(index, index, index, (code & 0x80) != 0);
    after.x = rd16(screen_script_record);
    return after;
}

/*
 * @routine CD:17A9 BattleGfxScreenSetByte
 * WHAT IT DOES: Screen script opcode: puts a byte anywhere in the first bank of work RAM.
 * HOW: Operands: the value, then the address as a word.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxScreenSetByte(void)
{
    u8 value = operand(0);
    u16 place = rd16(rd24(screen_script_pointer) + 1);

    inc16(screen_script_pointer);
    wr8(gfx_scratch_00 + place, value);
    return 0;
}

/*
 * @routine CD:2DCB BattleGfxScreenSetSpeed
 * WHAT IT DOES: Screen script opcode: sets how many frames each step of the script lasts from now on.
 * HOW: The number goes to the running countdown too.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenSetSpeed(void)
{
    u16 record = rd16(screen_script_record);
    u8 frames = operand(0);

    wr8(script_step_frames + record, frames);
    wr8(script_step_countdown + record, frames);
}

/*
 * @routine CD:1F4D BattleGfxScreenMapPlace
 * WHAT IT DOES: Screen script opcode: chooses where in video memory the next tile map goes.
 * HOW: The operand is the index the transfer uses once and then sets back to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenMapPlace(void)
{
    wr8(effect_map_place, operand(0));
}

/*
 * @routine CD:18C8 BattleGfxScreenCountUp
 * WHAT IT DOES: Screen script opcode: adds 1 to one of the 16 variables that screen scripts share
 * with the battle's animation scripts.
 * HOW: The operand is the variable's number.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenCountUp(u16 kept)
{
    inc8(script_variables + W(HI(kept), operand(0)));
}

/*
 * @routine CD:19C2 BattleGfxScreenAddToVariable
 * WHAT IT DOES: Screen script opcode: adds a number to one of the shared variables, or clears it.
 * HOW: With the top bit of the first operand set the variable is cleared and the second operand
 * goes unused.
 * WAITS: no.
 * Entry: only the high byte of the accumulator. Exit: nothing.
 */
void BattleGfxScreenAddToVariable(u16 kept)
{
    u8 variable = operand(0);

    if (variable & 0x80) {
        wr8(script_variables + W(HI(kept), variable & 0x7F), 0);
    } else {
        u32 place = script_variables + W(HI(kept), variable);
        u8 value;

        wr8(screen_scratch, operand(1));
        value = rd8(place);
        wr8(place, (u8)(value + rd8(screen_scratch)));
    }
    inc16(screen_script_pointer);
}

/*
 * @routine CD:1D4D BattleGfxScreenCountLast
 * WHAT IT DOES: Screen script opcode: adds 1 to the last of the shared variables, without an operand.
 * HOW: Animation scripts that wait for the variable go on. Other opcodes use it as a radius.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenCountLast(void)
{
    inc8(script_variables + 15);
    dec16(screen_script_pointer);
}
