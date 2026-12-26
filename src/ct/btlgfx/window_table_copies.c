/*
 * Copies of the battle's window edges. Two tables hold the edges of the two windows for all 224 lines of the
 * screen, four bytes a line: left and right edge of the first window, then of the second. The two tables take
 * turns: in odd frames the second is made while the first is shown, in even frames the other way round.
 */
#include "ct.h"

enum {
    WINDOW_LINE = 4             /* bytes of one line */
};

/*
 * @routine CE:E000 BattleGfxRepeatWindow
 * WHAT IT DOES: Copies the edges of one window from the last frame's table to the table made now, so that the
 * window stays as it is.
 * HOW: The operand of the screen script is the window, 0 or 1. The screen is copied as eight blocks of 27
 * lines side by side, the last 8 lines are left out.
 * WAITS: no.
 * Entry: the running script's place points at the operand. Exit: 0.
 */
u16 BattleGfxRepeatWindow(void)
{
    enum { BLOCKS = 8, BLOCK_SIZE = 27 * WINDOW_LINE };
    u8 at = (u8)(rd8(rd24(screen_script_pointer)) << 1);
    u32 from, to;
    u16 block;

    wr16(screen_scratch, (u16)(at + BLOCK_SIZE));
    if (rd16(battle_frame_count) & 0x0001) {
        from = line_table_one;
        to = line_table_two;
    } else {
        from = line_table_two;
        to = line_table_one;
    }
    do {
        for (block = 0; block < BLOCKS; block++) {
            wr16(to + block * BLOCK_SIZE + at, rd16(from + block * BLOCK_SIZE + at));
        }
        at += WINDOW_LINE;
    } while (at != rd8(screen_scratch));
    return 0;
}

/* Pairs of edges that lie close together go to every second word of a window table, the last pair first. */
static void spread_edges(u16 to, u16 from, u16 pairs)
{
    while (pairs != 0) {
        pairs--;
        wr16(gfx_scratch_00 + to + pairs * WINDOW_LINE, rd16(gfx_scratch_00 + from + pairs * 2));
    }
}

/*
 * @routine CE:E1C7 BattleGfxSpreadAllEdges
 * WHAT IT DOES: Copies 256 pairs of window edges, a pair for each line, into one window's half of a window
 * table.
 * HOW: In the original one long row of moves without a loop, from the last pair to the first. The routine for
 * fewer pairs enters the row further down; nothing calls the start itself.
 * WAITS: no.
 * Entry: the place of the first line in the window table, the place of the first pair. Exit: nothing.
 */
void BattleGfxSpreadAllEdges(u16 x, u16 y)
{
    spread_edges(x, y, 256);
}

/*
 * @routine CE:E7C8 BattleGfxSpreadEdgesFar
 * WHAT IT DOES: The same for as many pairs as the caller wants, for callers in other banks.
 * HOW: Calls the routine behind it.
 * WAITS: no.
 * Entry: the place of the first line in the window table, the place of the first pair; the number of pairs as
 * the next routine wants it. Exit: nothing.
 */
void BattleGfxSpreadEdgesFar(u16 x, u16 y)
{
    BattleGfxSpreadEdges(x, y);
}

/*
 * @routine CE:E7CC BattleGfxSpreadEdges
 * WHAT IT DOES: Copies a number of pairs of window edges into one window's half of a window table.
 * HOW: The original jumps into the long row of moves. The caller has made the address: 6 bytes of code before
 * the row's end for each pair, so the address says how many pairs there are.
 * WAITS: no.
 * Entry: the place of the first line in the window table, the place of the first pair; the address in work
 * RAM.
 * Exit: nothing.
 */
void BattleGfxSpreadEdges(u16 x, u16 y)
{
    enum { ROW_END = 0xE7C7, MOVE_SIZE = 6 };

    spread_edges(x, y, (u16)((ROW_END - rd16(screen_scratch + 6)) / MOVE_SIZE));
}
