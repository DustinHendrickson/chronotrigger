/* The first registers written after the machine is switched on. */
#include "ct.h"

/* The scroll and matrix registers take two bytes, one after the other. */
static void write_zero_twice(u32 reg)
{
    wr8(reg, 0);
    wr8(reg, 0);
}

/*
 * @routine FD:C000 SystemPowerOnRegisters
 * WHAT IT DOES: Puts every register of the picture and of the interrupts in a known state, the picture
 * dark, and goes on to the game's start.
 * HOW: Fast ROM is chosen first, then interrupts, block copies, the multiplier and the timers are cleared,
 * then the picture's registers in the order of their addresses. The mode 7 matrix is set to one to one. The
 * original also sets its stack to the top here.
 * WAITS: no.
 * Entry: the second index register, handed on as it is. Exit: never returns.
 */
void SystemPowerOnRegisters(u8 y)
{
    enum {
        FAST_ROM = 1,
        SCREEN_DARK = 0x80,
        MODE_1_BG3_FIRST = 0x09,
        ALL_LAYERS = 0x1F,
        GREEN_BLUE_BLACK = 0xC0
    };

    wr8(MEMSEL, FAST_ROM);
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(WRMPYA, 0);
    wr8(WRMPYB, 0);
    wr8(WRDIVL, 0);
    wr8(WRDIVH, 0);
    wr8(WRDIVB, 0);
    wr8(HTIMEL, 0);
    wr8(HTIMEH, 0);
    wr8(VTIMEL, 0);
    wr8(VTIMEH, 0);
    wr8(WRIO, 0xFF);
    wr8(INIDISP, SCREEN_DARK);
    wr8(OBSEL, 0x63);
    wr8(OAMADDL, 0);
    wr8(OAMADDH, 0);
    wr8(BGMODE, MODE_1_BG3_FIRST);
    wr8(MOSAIC, 0);
    wr8(BG1SC, 0);
    wr8(BG2SC, 0);
    wr8(BG3SC, 0);
    wr8(BG4SC, 0);
    wr8(BG12NBA, 0);
    wr8(BG34NBA, 0);
    write_zero_twice(BG1HOFS);
    write_zero_twice(BG1VOFS);
    write_zero_twice(BG2HOFS);
    write_zero_twice(BG2VOFS);
    write_zero_twice(BG3HOFS);
    write_zero_twice(BG3VOFS);
    write_zero_twice(BG4HOFS);
    write_zero_twice(BG4VOFS);
    wr8(VMAIN, 0);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0);
    wr8(M7SEL, 0);
    wr8(M7A, 0);
    wr8(M7A, 1);
    write_zero_twice(M7B);
    write_zero_twice(M7C);
    wr8(M7D, 0);
    wr8(M7D, 1);
    write_zero_twice(M7X);
    write_zero_twice(M7Y);
    wr8(CGADD, 0);
    wr8(W12SEL, 0);
    wr8(W34SEL, 0x03);
    wr8(WOBJSEL, 0);
    wr8(WH0, 0);
    wr8(WH1, 0);
    wr8(WH2, 0);
    wr8(WH3, 0);
    wr8(WBGLOG, 0);
    wr8(WOBJLOG, 0);
    wr8(TMW, 0);
    wr8(TSW, 0);
    wr8(CGWSEL, 0);
    wr8(CGADSUB, 0);
    wr8(TM, ALL_LAYERS);
    wr8(TS, ALL_LAYERS);
    wr8(COLDATA, GREEN_BLUE_BLACK);
    wr8(SETINI, 0);
    FieldStartGame(y);
}
