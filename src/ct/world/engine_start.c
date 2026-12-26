/* The world map's entry points, and what it sets up once: registers, interrupts, its own variables. */
#include "ct.h"

/* Forced blank: the picture is off and video memory may be written. */
enum { SCREEN_OFF = 0x8F };

/* JML with a 24-bit address, written to the places the interrupt vectors lead to. */
enum { OPCODE_JML = 0x5C };

/* The low 16 bits of the two interrupt routines. */
enum { VERTICAL_BLANK_ROUTINE = 0x015E, IRQ_ROUTINE = 0x0345, ENGINE_BANK = 0xC2 };

/*
 * @routine C2:0000 WorldEntry
 * WHAT IT DOES: The bank's first entry: goes to the world map.
 * HOW: A jump to the start of the engine.
 * WAITS: see the engine's start; it does not come back.
 * Entry: nothing; the map to open is at $0100. Exit: never.
 */
void WorldEntry(void)
{
    WorldStart();
}

/*
 * @routine C2:0003 WorldTextStartEntry
 * WHAT IT DOES: The bank's entry for starting a text window, for the parts in other banks.
 * HOW: A jump to the routine that does it.
 * WAITS: no.
 * Entry: what the text routines keep in work RAM. Exit: the registers as that routine leaves them.
 */
struct r_a16_x8_y8 WorldTextStartEntry(void)
{
    return TextStart();
}

/*
 * @routine C2:0006 WorldTextStartEntryUnused
 * WHAT IT DOES: The same as the entry before it. Nothing is known to call it.
 * HOW: A jump to the start of a text window.
 * WAITS: no.
 * Entry: what the text routines keep in work RAM. Exit: nothing anybody reads.
 */
void WorldTextStartEntryUnused(void)
{
    (void)TextStart();
}

/*
 * @routine C2:0009 WorldTextStepEntry
 * WHAT IT DOES: The bank's entry for one step of a text window, for the parts in other banks.
 * HOW: A jump to the routine that does it.
 * WAITS: no.
 * Entry: what the text routines keep in work RAM. Exit: A as that routine leaves it.
 */
u16 WorldTextStepEntry(void)
{
    return TextStep();
}

/*
 * @routine C2:000C WorldTextStepEntryUnused
 * WHAT IT DOES: The same as the entry before it. Nothing is known to call it.
 * HOW: A jump to the step of a text window.
 * WAITS: no.
 * Entry: what the text routines keep in work RAM. Exit: nothing anybody reads.
 */
void WorldTextStepEntryUnused(void)
{
    (void)TextStep();
}

/*
 * @routine C2:000F WorldStart
 * WHAT IT DOES: Starts the world map engine: everything off, registers and variables set,
 * and on to opening the map.
 * HOW: Interrupts, DMA and the screen are switched off first. The program runs at the
 * fast speed from here.
 * WAITS: the main loop it ends in waits for every vertical blank and never comes back.
 * Entry: the map and the leader's place at $0100 to $0103. Exit: never.
 */
void WorldStart(void)
{
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, SCREEN_OFF);
    wr8(MEMSEL, 1);
    WorldSetRegisters();
    WorldClearVariables();
    WorldSetInterrupts();
    WorldClearTransfers();
    WorldClearColours();
    WorldOpenMap();
}

/* A register that takes two bytes, one after the other. */
static void write_twice(u32 reg, u8 low, u8 high)
{
    wr8(reg, low);
    wr8(reg, high);
}

/*
 * @routine C2:0043 WorldSetRegisters
 * WHAT IT DOES: Gives every picture register its first value for the world map: mode 1
 * with layers 1 and 2 as a 64 tile wide map and layer 3 for text.
 * HOW: Straight down the registers. The original reaches them through the direct page
 * register, so it works whatever the data bank is. Colour maths is set to add the
 * sub screen to layer 3 at half strength. Then the multiplier and the timers of the processor are cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSetRegisters(void)
{
    static const u32 scrolls[] = { BG1HOFS, BG1VOFS, BG2HOFS, BG2VOFS, BG3HOFS, BG3VOFS, BG4HOFS, BG4VOFS };
    static const u32 windows[] = { CGADD, W12SEL, W34SEL, WOBJSEL, WH0, WH1, WH2, WH3, WBGLOG, WOBJLOG };
    static const u32 arithmetic[] = {
        WRMPYA, WRMPYB, WRDIVL, WRDIVH, WRDIVB, HTIMEL, HTIMEH, VTIMEL, VTIMEH
    };
    u32 i;

    wr8(OBSEL, 0x60);
    wr16(OAMADDL, 0);
    wr8(BGMODE, 0x09);
    wr8(MOSAIC, 0);
    wr8(BG1SC, 0x61);
    wr8(BG2SC, 0x69);
    wr8(BG3SC, 0x79);
    wr8(BG4SC, 0x79);
    wr8(BG12NBA, 0x22);
    wr8(BG34NBA, 0x77);
    for (i = 0; i < sizeof scrolls / sizeof scrolls[0]; i++) {
        write_twice(scrolls[i], 0, 0);
    }
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0);
    wr8(M7SEL, 0);
    write_twice(M7A, 0, 1);
    write_twice(M7B, 0, 0);
    write_twice(M7C, 0, 0);
    write_twice(M7D, 0, 1);
    write_twice(M7X, 0, 0);
    write_twice(M7Y, 0, 0);
    for (i = 0; i < sizeof windows / sizeof windows[0]; i++) {
        wr8(windows[i], 0);
    }
    wr8(TM, 0x17);
    wr8(TS, 0x13);
    wr8(TMW, 0);
    wr8(TSW, 0);
    wr8(CGWSEL, 0x02);
    wr8(CGADSUB, 0x44);
    wr8(COLDATA, 0xE0);
    wr8(SETINI, 0);
    wr8(WRIO, 0xFF);
    for (i = 0; i < sizeof arithmetic / sizeof arithmetic[0]; i++) {
        wr8(arithmetic[i], 0);
    }
}

/*
 * @routine C2:0110 WorldSetInterrupts
 * WHAT IT DOES: Makes the vertical blank and the timer interrupt lead to the world map's
 * own routines.
 * HOW: The vectors in the ROM jump to two places in work RAM; a long jump is written to each.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSetInterrupts(void)
{
    wr8(blank_interrupt_jump, OPCODE_JML);
    wr8(line_interrupt_jump, OPCODE_JML);
    wr16(blank_interrupt_jump + 1, VERTICAL_BLANK_ROUTINE);
    wr16(line_interrupt_jump + 1, IRQ_ROUTINE);
    wr8(blank_interrupt_jump + 3, ENGINE_BANK);
    wr8(line_interrupt_jump + 3, ENGINE_BANK);
}

/*
 * @routine C2:012F WorldClearVariables
 * WHAT IT DOES: Clears the engine's variables at $0000 to $00EF and sets the copies of
 * the picture registers that do not start at 0.
 * HOW: A block move onto the next byte, which carries the two zero bytes at the start on
 * to the end. The screen starts dark, in mode 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldClearVariables(void)
{
    wr16(world_argument_1, 0);
    move_up(world_argument_2, world_argument_1, 0xEF);
    wr8(world_object_x_speed, 0x80);
    wr8(world_object_y_speed_fraction, 0x09);
    wr8(world_matrix_a_high, 1);
    wr8(world_matrix_d_high, 1);
    inc8(world_window_1_left);
    inc8(world_window_2_left);
    wr8(world_main_screen, 0x17);
    wr8(world_sub_screen, 0x13);
}
