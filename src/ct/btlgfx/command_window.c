/* The small command windows over the panel, one for each member who may choose: attack, tech and
   item, their frames, the pointing hand, and the mark on the active member's name. */
#include "ct.h"

enum {
    ROW = 0x40,                 /* 32 cells of two bytes */
    WHITE = 0x29,
    WINDOWS = 3, WINDOW_ROWS = 6, NOBODY = 0x80
};

/* Where a window begins in the panel's row: twelve bytes, six cells, for each member. The place
   used for the sum is left with four times the number. `over` is the carry of the 8-bit sum. */
static u16 window_offset(u16 member, u32 scratch, bool *over)
{
    u8 four = (u8)(member << 2);
    u8 eight = (u8)(member << 3);

    wr8(scratch, four);
    *over = false;
    return W(HI(member), add8(eight, rd8(scratch), over));
}

/*
 * @routine C1:0785 BattleGfxWriteCommands
 * WHAT IT DOES: Writes the text of one command window: attack, tech and item, or attack, combo
 * and item.
 * HOW: The second line says combo when others may choose as well and this member is flagged for
 * combined techs of two or of three. If one member is noted as standing apart, then with two
 * windows open it says so only when his is the one that is closed. Two tables hold the text of six
 * rows of seven cells.
 * WAITS: no.
 * Entry: a, the member. Exit: 0.
 */
u16 BattleGfxWriteCommands(u16 a)
{
    enum { WINDOW_CELLS = 7 };
    bool over;
    bool combo = false;
    u32 text;
    u16 at, i;

    wr8(gfx_work_1, LO(a));
    wr16(gfx_work_2, window_offset(a, gfx_work_2, &over));
    if (rd8(open_windows_less_one) != 0) {
        u16 member = W(HI(a), rd8(gfx_work_1));
        u8 partners = rd8(has_double_techs + member);

        partners |= rd8(has_triple_tech + member);
        if (partners != 0) {
            if (rd8(magus_present) == 0 || rd8(open_window_count) == WINDOWS) {
                combo = true;
            } else {
                u8 self = rd8(gfx_work_1);

                if (self != rd8(magus_place)) {
                    combo = (rd8(command_window_members + rd16(magus_place)) & NOBODY) != 0;
                }
            }
        }
    }

    text = combo ? command_window_combo_text : command_window_text;
    i = 0;
    wr8(gfx_work_1, WINDOW_ROWS);
    do {
        wr8(gfx_work_1 + 1, WINDOW_CELLS);
        at = rd16(gfx_work_2);
        do {
            wr8(command_window_map + at, rd8(text + i));
            wr8(command_window_map + 1 + at, WHITE);
            at += 2;
            i++;
        } while (dec8(gfx_work_1 + 1) != 0);
        wr16(gfx_work_2, (u16)(rd16(gfx_work_2) + ROW));
    } while (dec8(gfx_work_1) != 0);
    return 0;
}

/*
 * @routine C1:081E BattleGfxDrawCommandWindows
 * WHAT IT DOES: Draws the frames of all open command windows, marks the active member's name and
 * puts the hand at his command.
 * HOW: A window whose left neighbour is open too is drawn without its left edge, so that the two
 * share one. Runs on into the routine that places the hand.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the carry as the hand's routine leaves it.
 */
bool BattleGfxDrawCommandWindows(u16 a)
{
    u16 window;
    struct r_a16_c marked;

    wr8(gfx_work_3, 0);
    if (!(rd8(command_window_members) & NOBODY)) {
        wr16(gfx_work_2, 0);
        a = BattleGfxDrawWindowFrame();
    }
    if (!(rd8(command_window_members + 1) & NOBODY)) {
        u16 at = 0x0C;

        if (!(rd8(command_window_members) & NOBODY)) {
            wr8(gfx_work_3, 1);
            at = 0x0E;
        }
        wr16(gfx_work_2, at);
        a = BattleGfxDrawWindowFrame();
        wr8(gfx_work_3, 0);
    }
    if (!(rd8(command_window_members + 2) & NOBODY)) {
        u16 at = 0x18;

        if (!(rd8(command_window_members + 1) & NOBODY)) {
            wr8(gfx_work_3, 1);
            at = 0x1A;
        }
        wr16(gfx_work_2, at);
        a = BattleGfxDrawWindowFrame();
    }
    window = W(HI(a), rd8(active_window));
    marked = BattleGfxWhitenName(W(HI(a), rd8(command_window_members + window)));
    inc8(command_hand_redraw);
    return BattleGfxPlaceCommandHand(marked.a);
}

/*
 * @routine C1:0872 BattleGfxPlaceCommandHand
 * WHAT IT DOES: Puts the pointing hand beside the command chosen in the active window.
 * HOW: The two cells at the left of all six rows are cleared. If a redraw was asked for and no
 * target is being picked, the hand's four characters go to the row of the member's command.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the carry of the last sum that placed something.
 */
bool BattleGfxPlaceCommandHand(u16 a)
{
    bool over;
    u16 at = window_offset(W(HI(a), rd8(active_menu_member)), gfx_work_1, &over);
    u16 row;

    for (row = 0; row != WINDOW_ROWS * ROW; row += ROW) {
        wr8(command_window_map + at + row, 0);
    }
    for (row = 0; row != WINDOW_ROWS * ROW; row += ROW) {
        wr8(command_window_map + 2 + at + row, 0);
    }
    if (rd8(command_hand_redraw) != 0) {
        u16 window = W(HI(a), rd8(active_window));
        u16 member, command, place;

        wr16(gfx_work_1, window_offset(window, gfx_work_1, &over));
        member = W(HI(a), rd8(command_window_members + window));
        command = W(HI(a), rd8(command_hands + member) << 1);
        place = rd16(command_hand_cells + command);
        over = false;
        at = add16(place, rd16(gfx_work_1), &over);
        if (rd8(picking_target) == 0) {
            wr8(command_window_map + at, 0x60);
            wr8(command_window_map + 2 + at, 0x61);
            wr8(command_window_map + 64 + at, 0x62);
            wr8(command_window_map + 66 + at, 0x63);
        }
    }
    wr8(command_hand_redraw, 0);
    return over;
}

/*
 * @routine C1:08E8 BattleGfxWhitenName
 * WHAT IT DOES: Turns one member's name in the panel white: he is the active one, or the target
 * pointed at. The other names are yellow.
 * HOW: Where the name stands depends on the way the gauges are shown. Five cells in each of its
 * two rows get the colour.
 * WAITS: no.
 * Entry: a, the member. Exit: 0, and the top bit of the member's number as the carry.
 */
struct r_a16_c BattleGfxWhitenName(u16 a)
{
    enum { NAME = 5 };
    u16 member = W(HI(a), LO(a) << 1);
    u16 at = rd16((rd16(gauge_style) == 1 ? name_cells_with_gauge : name_cells) + member);
    u16 i;

    for (i = 0; i != NAME * 2; i += 2) {
        wr8(command_window_map + at + i, WHITE);
    }
    for (i = 0; i != NAME * 2; i += 2) {
        wr8(command_window_map + 64 + at + i, WHITE);
    }
    return (struct r_a16_c){ 0, (LO(a) & 0x80) != 0 };
}

/*
 * @routine C1:0929 BattleGfxDrawWindowFrame
 * WHAT IT DOES: Draws the frame of one command window.
 * HOW: Six rows of 14 bytes from a table. With the flag for a shared edge up, the first cell of
 * each row is left out.
 * WAITS: no.
 * Entry: where to draw, and the flag, have places of their own. Exit: 0.
 */
u16 BattleGfxDrawWindowFrame(void)
{
    u16 i = 0;

    wr8(gfx_work_1 + 1, WINDOW_ROWS);
    do {
        u16 at;

        if (rd8(gfx_work_3) == 0) {
            wr8(gfx_work_1, 14);
        } else {
            i += 2;
            wr8(gfx_work_1, 12);
        }
        at = rd16(gfx_work_2);
        do {
            wr8(lower_window_map + at, rd8(command_window_frame + i));
            i++;
            at++;
        } while (dec8(gfx_work_1) != 0);
        wr16(gfx_work_2, (u16)(rd16(gfx_work_2) + ROW));
    } while (dec8(gfx_work_1 + 1) != 0);
    return 0;
}

/*
 * @routine C1:1C3A BattleGfxClearWindowLayer
 * WHAT IT DOES: Puts the panel's frame back to how it is without any window.
 * HOW: Copies the panel's six rows of frame cells from a table.
 * WAITS: no.
 * Entry: nothing. Exit: 0, and the carry, always true.
 */
struct r_a16_c BattleGfxClearWindowLayer(void)
{
    u16 i;

    for (i = 0; i != WINDOW_ROWS * ROW; i++) {
        wr8(lower_window_map + i, rd8(lower_window_map_source + i));
    }
    return (struct r_a16_c){ 0, true };
}
