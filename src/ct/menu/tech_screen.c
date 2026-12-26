/* The tech screen itself: drawing and leaving it, the cursor on the list of techs, and the list's
   smooth scrolling. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    SEND_WINDOWS = VER(0xFBFF, 0xFCDE),
    SEND_TITLES = VER(0xFC1B, 0xFCFA),
    SEND_BOTTOM_LINE = VER(0xFC3E, 0xFD1D),
    WINDOWS_SCREEN = VER(0xBFA0, 0xBDC4),
    WINDOWS_CLOSED = VER(0xC037, 0xBE5B),
    WINDOWS_CHOOSE = VER(0xBFDA, 0xBDFE)
};
/* Colours in bank FF, and the palettes of the menu's colours that they go to. */
enum {
    COLOURS_LETTERS = VER(0xCBB4, 0xCA4E),
    COLOURS_LOW = 0x9C70,
    COLOURS_SCREEN_1 = VER(0xCE04, 0xCC5E),
    COLOURS_SCREEN_2 = VER(0xCDF4, 0xCC4E)
};
#define PALETTE(n) (menu_colours + 0x20 * (n))
enum { PAD_DOWN = 0x04, EMPTY_TILE = 0x21FF };

/* The list's first row: at another address in each version. */
#define LIST_ROW VER(list_top, list_top_jp)

static void copy_colours(u32 to, u16 from, u16 bytes)
{
    move_up(to, AT(0xFF, from), bytes);
}

/*
 * @routine C2:B6AE MenuTechMarkKind
 * WHAT IT DOES: Marks which kind of tech the list shows: single, dual or triple.
 * HOW: The line with the three gets the plain colours, then the chosen one its own.
 * WAITS: no.
 * Entry: the kind at $0418. Exit: nothing.
 */
void MenuTechMarkKind(void)
{
    u16 kind;

    wr16(tile_map_place, 0x2EE4);
    MenuTextLineAttributes(0x150A);
    kind = (u16)((rd16(tech_kind) & 0x00FF) << 1);
    wr16(menu_work, kind);
    wr16(tile_map_place, (u16)((kind << 2) + rd16(tile_map_place)));
    MenuTextLineAttributes(0x1102);
}

/*
 * @routine C2:B6D3 MenuTechListStep
 * WHAT IT DOES: The tech screen while the cursor is on the list: pages, scrolls, and shows what the tech
 * under the cursor costs, who takes part and what it does.
 * HOW: The page buttons move the list by eight and draw it again. At the edge the list scrolls by a row.
 * WAITS: for a frame after a page, and for the frames of the scrolling.
 * Entry: A's high byte is only handed on; the pad read. Exit: nothing.
 */
void MenuTechListStep(u16 a)
{
    u8 position, cursor;

    position = rd8(tech_member_cursor);
    position = (u8)(position + rd8(tech_member_scroll));
    wr8(member_row, position);
    a = MenuCopyChosenMember_x16(W(HI(a), position));
    wr8(LIST_ROW, rd8(tech_list_scroll));
    if (MenuPageList() != 0) {
        u8 row;

        wr8(scroll_bar_position, MenuTimesFour(rd8(scroll_bar_position)));
        row = rd8(LIST_ROW);
        wr8(tech_list_scroll, row);
        wr8(menu_work, row);
        wr8(menu_work + 1, 0);
        MenuTechListWrite();
        a = MenuTaskPause_x16();
    } else {
        struct r_a16_n edge = MenuListEdge(W(HI(a), 0));

        a = edge.a;
        if (edge.n) {
            MenuTechListScroll();
        }
    }
    cursor = rd8(menu_cursor);
    wr8(tech_first_cursor, cursor);
    if (cursor != rd8(cursor_before)) {
        (void)MenuCursorSound(W(HI(a), cursor));
    }
    MenuTechShowPartners();
    MenuTechExplain();
    MenuTechShowMark();
    (void)MenuQueueTransfer(SEND_TITLES);
}

/*
 * @routine C2:B72F MenuTechListScroll
 * WHAT IT DOES: Scrolls the list of techs by one row, smoothly.
 * HOW: Nothing at the list's ends. The line table that moves the rows is put aside, the row that comes in
 * is written below the list, and each frame moves the list and its bar; when the button is held the
 * movement is left out. Then the map's rows are moved to where they belong and the table comes back.
 * WAITS: for the frames of the movement.
 * Entry: the direction at $5A, the cursor at $54. Exit: the first row at $0F4A.
 */
void MenuTechListScroll(void)
{
    u8 row, held;

    if (rd8(menu_cursor) == 0) {
        if (rd8(tech_list_scroll) == 0) {
            return;
        }
    } else {
        row = rd8(tech_list_scroll);
        if (row >= rd8(list_can_scroll)) {
            return;
        }
    }
    wr16(line_table_target, 0x9303);
    wr16(line_table_bytes, 0x0022);
    wr8(slide_rows, 9);
    MenuListSlideStart();
    if (rd8(pressed_directions) & PAD_DOWN) {
        inc8(tech_list_scroll);
    } else {
        dec8(tech_list_scroll);
    }
    row = rd8(menu_cursor);
    row = (u8)(row + rd8(tech_list_scroll));
    wr8(tech_chosen, rd8(screen_work + row));
    wr16(tile_map_place, 0x3424);
    MenuTechWriteRow(0x3424);
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuCursorSound(0);
    held = rd8(repeat_afresh);
    if (!(held & 0x80)) {
        wr16(slide_distance, 0);
        for (;;) {
            u16 moved = rd16(slide_distance);

            moved = (u16)(moved + rd16(slide_step));
            wr16(slide_distance, moved);
            if (!(moved & 0x8000)) {
                inc16(scroll_bar_position);
                inc16(scroll_bar_position);
            }
            dec16(scroll_bar_position);
            if (dec16(slide_frames) == 0) {
                break;
            }
            MenuListSlideStep();
        }
    }
    MenuTechListMoveRows();
    wr16(slide_step, 0);
    wr8(transfer_queue_bytes, 0);
    wr8(scroll_bar_position, MenuTimesFour(rd8(tech_list_scroll)));
    wr16(line_table_source, 0x9710);
    set8(line_table_marks, 0x80);
}

/*
 * @routine C2:B7CC MenuTechListMoveRows
 * WHAT IT DOES: Moves the rows of the tech list in the map by one, after a scroll.
 * HOW: The word read starts one byte before the step, so that its top bit is the step's sign. Down: sixteen
 * lines go up by two, block by block. Up: fourteen lines go down from the last one, and the new row is
 * copied to the top from below the list.
 * WAITS: no.
 * Entry: the step at $0D22. Exit: nothing.
 */
void MenuTechListMoveRows(void)
{
    if (!(rd16(fade_frames) & 0x8000)) {
        wr16(block_place, 0x3064);
        wr16(second_block_place, 0x2FE4);
        wr16(block_height, 16);
        wr16(block_width, 0x0015);
        MenuTileRowsCopy();
        return;
    }
    wr16(menu_work, 0x3338);
    wr16(menu_work + 2, 0x33B8);
    wr16(menu_work + 4, 14);
    do {
        u16 from = rd16(menu_work);
        u16 to = rd16(menu_work + 2);

        move_down(AT(0x7E, to), AT(0x7E, from), 0x16);
        wr16(menu_work, (u16)(rd16(menu_work) - 0x40));
        wr16(menu_work + 2, (u16)(rd16(menu_work + 2) - 0x40));
    } while (dec16(menu_work + 4) != 0);
    move_up(layer_1_map + 448, layer_1_map + 1472, 0x80);
}

/*
 * @routine C2:B8DA MenuTechDraw
 * WHAT IT DOES: Draws the tech screen when it is chosen in the menu's list.
 * HOW: The windows from their list, the colours of the figures, the members' panels, the mark of the kind
 * of tech and the screen's own colours. A remembered member who is not in the party any more becomes the
 * first.
 * WAITS: one frame.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechDraw(void)
{
    u8 member;

    (void)MenuCommandsRun(WINDOWS_SCREEN);
    member = rd8(tech_member_cursor);
    if (member >= rd8(party_count)) {
        member = 0;
    }
    wr8(tech_member_cursor, member);
    MenuFigureColours();
    (void)MenuTaskPause_x16();
    MenuFiguresTaskStart();
    MenuTechDrawMembers();
    MenuTechMarkKind();
    copy_colours(PALETTE(2), COLOURS_LETTERS, 8);
    copy_colours(PALETTE(2) + 8, COLOURS_LETTERS, 8);
    copy_colours(PALETTE(3), COLOURS_LOW, 8);
    copy_colours(PALETTE(3) + 8, COLOURS_LOW, 8);
    copy_colours(PALETTE(5), COLOURS_SCREEN_1, 16);
    copy_colours(PALETTE(4), COLOURS_SCREEN_2, 16);
    wr8(line_table_marks, 0x01);
    MenuBuildWindowShading();
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuQueueTransfer(SEND_WINDOWS);
}

/*
 * @routine C2:B960 MenuTechClose
 * WHAT IT DOES: Takes the tech screen away when the menu's list gets the cursor again.
 * HOW: The portraits' task starts afresh and a window list draws what stays.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechClose(void)
{
    wr8(line_table_marks, 0x01);
    MenuFiguresTaskStart();
    (void)MenuCommandsRun(WINDOWS_CLOSED);
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:B979 MenuTechOpen
 * WHAT IT DOES: Gives the cursor to the tech screen: first a member is chosen.
 * HOW: Draws the choosing window, forgets what was shown last so that all is drawn, notes the accessories
 * that are worn, and empties the bottom line. Ends with the cursor's sprite.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechOpen(void)
{
    (void)MenuCommandsRun(WINDOWS_CHOOSE);
    wr8(menu_cursor, (u8)(rd8(tech_member_cursor) + 0x0B));
    inc8(palettes_changed);
    wr8(place_and_member_before, 0xFF);
    wr8(help_text_part, 0xFF);
    wr8(line_table_marks, 0x6D);
    (void)MenuQueueTransfer(SEND_BOTTOM_LINE);
    (void)MenuQueueTransfer(SEND_WINDOWS);
    (void)MenuQueueTransfer(SEND_TITLES);
    (void)MenuMarkWornAccessories();
    move_up(techs_shown + 32, accessories_worn, 5);
    wr16(column_shifts_down + 2, EMPTY_TILE);
    move_up(column_shifts_down + 2 + 2, column_shifts_down + 2, 0x16);
    move_up(column_shifts_rest + 2, column_shifts_down + 2, 0x18);
    MenuStartScrollBar();
    MenuCursorShow();
}
