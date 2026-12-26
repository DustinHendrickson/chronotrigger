/*
 * processor_entries.c: where the processor itself enters the game: the start
 * after power on or reset, the two interrupts, and the trap for software
 * breaks. The interrupts go through a jump in work RAM, so that every part of
 * the game can have its own handlers.
 */
#include "ct.h"

/* What stands first in the jump in work RAM. */
enum { OPCODE_RETURN = 0x40 };

/* The handlers the parts of the game write into it. */
enum vertical_blank_handler {
    BLANK_FIELD = 0xC0EA63,
    BLANK_WORLD = 0xC2015E,
    BLANK_MENU = 0xC2840E,
    BLANK_LOADING = VER(0xC30548, 0xC30589),
    BLANK_SCENE = VER(0xC308B3, 0xC308F4),
    BLANK_SCENE_BUSY = VER(0xC308C9, 0xC3090A),
    BLANK_BATTLE = 0xD1E77C,
    BLANK_BATTLE_SECOND = 0xD1F4C0,
    BLANK_TITLE = 0xFDDE15
};

enum line_handler {
    LINE_FIELD = 0xC0ECCC,
    LINE_WORLD = 0xC20345,
    LINE_MENU = VER(0xC28472, 0xC2846E),
    LINE_LOADING = VER(0xC30529, 0xC3056A),
    LINE_BATTLE = 0xD1FE97,
    LINE_TITLE = 0xFDDE87
};

/*
 * @routine C0:FF00 SystemReset
 * WHAT IT DOES: Where the game starts after power on or reset, and where the parts of the
 * game go to start it again.
 * HOW: Shuts interrupts out, leaves the old processor's mode and goes on with the setting
 * up of the machine, which does not come back.
 * WAITS: no.
 * Entry: Y, handed on; after power on it means nothing. Exit: never.
 */
void SystemReset(u8 y)
{
    SystemPowerOnRegisters(y);
}

/*
 * @routine C0:FF10 SystemVerticalBlank
 * WHAT IT DOES: The vertical blank interrupt: goes to the handler of the part of the game
 * that runs.
 * HOW: Jumps into work RAM, where four bytes hold a long jump to the handler. While an
 * error is shown the first byte is a return instead, and nothing happens. The handlers are
 * those the game writes there.
 * WAITS: no.
 * Entry: A, X, Y: whatever the interrupted code had, handed on. Exit: nothing.
 */
void SystemVerticalBlank(u8 a, u16 x, u16 y)
{
    if (rd8(blank_interrupt_jump) == OPCODE_RETURN) {
        return;
    }
    switch (rd24(blank_interrupt_jump + 1)) {
    case BLANK_FIELD:
        FieldVerticalBlank((u8)y);
        break;
    case BLANK_WORLD:
        WorldVerticalBlank((u8)y);
        break;
    case BLANK_MENU:
        MenuVerticalBlank(a, x, y);
        break;
    case BLANK_LOADING:
        SystemLoaderNmi();
        break;
    case BLANK_SCENE:
        SceneFrameNmi();
        break;
    case BLANK_SCENE_BUSY:
        SceneBusyNmi(a);
        break;
    case BLANK_BATTLE:
        BattleGfxBlankInterrupt();
        break;
    case BLANK_BATTLE_SECOND:
        BattleGfxLeavingInterrupt();
        break;
    case BLANK_TITLE:
        FieldTunnelVblank();
        break;
    default:
        break;
    }
}

/*
 * @routine C0:FF14 SystemLineInterrupt
 * WHAT IT DOES: The line interrupt: goes to the handler of the part of the game that runs.
 * HOW: As for the vertical blank, through a second jump in work RAM beside the first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SystemLineInterrupt(void)
{
    if (rd8(line_interrupt_jump) == OPCODE_RETURN) {
        return;
    }
    switch (rd24(line_interrupt_jump + 1)) {
    case LINE_FIELD:
        FieldLineInterrupt();
        break;
    case LINE_WORLD:
        WorldTimerInterrupt();
        break;
    case LINE_MENU:
        MenuTimerInterrupt();
        break;
    case LINE_LOADING:
        SystemLoaderLineIrq();
        break;
    case LINE_BATTLE:
        BattleGfxLineInterrupt();
        break;
    case LINE_TITLE:
        FieldTunnelIrq();
        break;
    default:
        break;
    }
}

/*
 * @routine C0:FF18 SystemBreakTrap
 * WHAT IT DOES: Where a software break leads: the game stands still.
 * HOW: Reads one byte of the ROM over and over, for ever. The place, $EB:CDEF, is likely
 * one that is easy to watch for on a test machine; nothing is done with the byte.
 * WAITS: for ever.
 * Entry: nothing. Exit: never.
 */
void SystemBreakTrap(void)
{
    for (;;) {
        (void)rd8(break_trap_mark);
    }
}
