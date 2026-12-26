/* Drawing the party's order: the panels and figures of the active and the reserve members, and which of
   them can be moved. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    SEND_WINDOWS = VER(0xFBFF, 0xFCDE),
    SEND_TITLE_LINE = VER(0xFC37, 0xFD16),
    SEND_QUESTION = 0xCAD9,                 /* the US version alone */
    WINDOWS_ORDER = VER(0xBF05, 0xBD29),
    WINDOWS_ACTIVE_ALONE = VER(0xBF48, 0xBD6C),
    WINDOWS_CHOOSE = VER(0xBF7B, 0xBD9F)
};
/* Colours in bank FF, and the palettes of the menu's colours that they go to. */
enum { COLOURS_ORDER = VER(0xCC64, 0xCAFE), COLOURS_LETTERS = VER(0xCBB4, 0xCA4E) };
#define PALETTE(n) (menu_colours + 0x20 * (n))
/* Marks of a place in the party: nobody there, or somebody who has to stay. */
enum { PLACE_EMPTY = 0x80, PLACE_FIXED = 0x40, BOTH_MARKS = 0xC0 };
enum { ACTIVE_MEMBERS = 3, PARTY_PLACES = 9 };
/* Offsets in the tables of the panels' and the figures' places. */
enum { FIRST_RESERVE = 0x06, END_OF_RESERVE = 0x0E, ACTIVE_ALONE = 0x12 };
enum { FIRST_FIGURE = 0x1800, LAST_ORDER_FIGURE = 0x1980, FIGURE_BYTES = 0x40, SIGN_FIGURE = 0x19C0 };

/* A number times six; the double is left at $00. */
static u8 times_six(u8 n)
{
    u8 twice = (u8)(n << 1);
    bool carry = (twice & 0x80) != 0;

    wr8(menu_work, twice);
    return add8((u8)(twice << 1), rd8(menu_work), &carry);
}

/*
 * @routine C2:C9E5 MenuOrderDraw
 * WHAT IT DOES: Draws the party's order: when it is chosen in the menu's list, or for the screen of its
 * own.
 * HOW: One of two ways to lay it out, by $0D36. Then colours, the party's list, panels and figures; those
 * who have to stay are drawn in darker colours.
 * WAITS: two frames.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderDraw(void)
{
    u8 layout;
    u16 cleared;

    wr8(menu_tasks + 25, 3);
    layout = rd8(active_members_only) & 2;
    cleared = MenuFiguresClear();
    MenuOrderLayoutTable(W(HI(cleared), layout));
    move_up(PALETTE(6), AT(0xFF, COLOURS_ORDER), 0x10);
    move_up(PALETTE(2), AT(0xFF, COLOURS_LETTERS), 8);
    move_up(PALETTE(4), PALETTE(0), 0x20);
    MenuFigureColours();
    MenuHalveColours(PTR(PALETTE(4)));
    MenuOrderList();
    MenuTaskPause_a16x16();
    MenuOrderDrawPanels();
    MenuTaskPause_a16x16();
    wr16(figure_tiles_limit, 2);
    MenuFiguresTaskStart();
    MenuOrderMarkFixed();
    MenuBuildWindowShading();
    inc8(palettes_changed);
    wr8(line_table_marks, 0x01);
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuQueueTransfer(SEND_WINDOWS);
    (void)MenuQueueTransfer(SEND_TITLE_LINE);
}

/*
 * @routine C2:CA67 MenuOrderDrawBoth
 * WHAT IT DOES: Draws the windows for the active and the reserve members, with the line above that says
 * what to do.
 * HOW: The line is one of two, by $0D7C. In the US version it is written with the big letters and gets its
 * place in the map here; in the Japanese version it is a window list. A figure slot of its own shows a
 * picture beside it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderDrawBoth(void)
{
#if !JP
    enum { MENU_TEXTS = 0xCF3B, WHOM_TO_REPLACE = 4, CANNOT_BE_DONE = 5 };
    u8 text = WHOM_TO_REPLACE;
#else
    enum { WHOM_TO_REPLACE = 0xBD5E, CANNOT_BE_DONE = 0xBD65 };
    u16 text = WHOM_TO_REPLACE;
#endif

    (void)MenuCommandsRun(WINDOWS_ORDER);
    wr16(tile_map_place, PTR(layer_1_map));
#if !JP
    if (rd16(things_taken_away) != 0) {
        text = CANNOT_BE_DONE;
    }
    wr8(text_number, text);
    wr16(help_line, 0x5E00);
    wr16(text_list_pointer, MENU_TEXTS);
    wr8(text_list_bank, 0xFF);
    MenuTextDrawPlain();
#else
    if (rd8(things_taken_away) != 0) {
        text = CANNOT_BE_DONE;
    }
    (void)MenuCommandsRun(text);
#endif
    move_up(PALETTE(8), menu_colours + 384, 0x18);
    wr8(casting_figure, 0x48);
    wr8(casting_figure_kind, 0x01);
    wr16(casting_figure_place, 0x20CA);
    MenuFigureLoad(SIGN_FIGURE);
    wr8(casting_figure_colours, 0x20);
#if !JP
    (void)MenuTextTilesPlaceIn(0x0100, 0x334C, 8);
    (void)MenuTextTilesPlaceIn(0x0121, 0x33CC, 8);
    (void)MenuQueueTransfer(SEND_QUESTION);
#endif
}

/*
 * @routine C2:CAE0 MenuOrderDrawActive
 * WHAT IT DOES: Draws the windows for the active members alone.
 * HOW: A window list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderDrawActive(void)
{
    (void)MenuCommandsRun(WINDOWS_ACTIVE_ALONE);
}

/*
 * @routine C2:CAE6 MenuOrderClose
 * WHAT IT DOES: Takes the party's order away when the menu's list gets the cursor again.
 * HOW: Only the portraits' task has to start afresh.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderClose(void)
{
    wr8(line_table_marks, 0x01);
    MenuFiguresTaskStart();
}

/*
 * @routine C2:CAF3 MenuOrderOpen
 * WHAT IT DOES: Gives the cursor to the party's order.
 * HOW: The choosing window, the figures' colours and the bar at the reserve members' list: with more than
 * four its cursor gets a height by a division that goes on while the rest is set up. With the active
 * members alone the cursor's column is another one.
 * WAITS: only in what it calls.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderOpen(void)
{
    enum { ROWS_IN_SIGHT = 4, COLUMN_ALONE = 0x38 };
    u8 more;

    (void)MenuCommandsRun(WINDOWS_CHOOSE);
    MenuHideSprites();
    wr8(line_table_marks, 0x01);
    wr16(layer_3_scroll_down, 0x01F0);
    MenuFigureColours();
    MenuOrderMarkFixed();
    inc8(palettes_changed);
    if (rd8(active_members_only) != 0) {
        wr8(cursor_place_column, COLUMN_ALONE);
        wr8(second_place_column, COLUMN_ALONE);
        wr8(third_place_column, COLUMN_ALONE);
        wr16(window_registers + 3, 0xBF40);
    }
    wr16(WRDIVL, 0xA400);
    more = (u8)(rd8(setting_shown_or_movable_reserve) - ROWS_IN_SIGHT);
    wr8(scroll_bar_end, more);
    if (!((u8)(more - 1) & 0x80)) {
        u8 lines = times_six(rd8(scroll_bar_end));

        wr8(scroll_bar_end, lines);
        wr8(WRDIVB, lines);
        wr8(scroll_bar_position, times_six(rd8(order_list_scroll)));
        MenuStartScrollBar();
        wr16(scroll_bar_column, 0x12EC);
        wr16(scroll_bar_step_fraction, rd16(RDDIVL));
    }
    MenuHalveColours(PTR(PALETTE(4)));
    MenuOrderMove();
    (void)MenuQueueTransfer(SEND_TEXT);
    (void)MenuQueueTransfer(SEND_TITLE_LINE);
    (void)MenuQueueTransfer(SEND_WINDOWS);
}

/*
 * @routine C2:CC4F MenuOrderMarkFixed
 * WHAT IT DOES: Draws the active members who have to stay, and places with nobody, in darker colours.
 * HOW: The panel's lines get another palette in the map of the text and in that of the windows, and the
 * figure's colours are halved.
 * WAITS: no.
 * Entry: the places at $0F02. Exit: nothing.
 */
void MenuOrderMarkFixed(void)
{
    enum { PANEL_LINES = 6, PANEL_BYTES = 0x0180, WINDOW_MAP = 0x1000, COLUMN_ALONE = 0x38 };
    u16 place = 0x2E84;
    u16 change = 0x100E;

    if (rd8(active_members_only) != 0) {
        place = 0x2E90;
        change = 0x1010;
        wr8(cursor_place_column, COLUMN_ALONE);
        wr8(second_place_column, COLUMN_ALONE);
        wr8(third_place_column, COLUMN_ALONE);
    }
    wr16(menu_work + 4, place);
    wr16(menu_work + 2, change);
    wr16(menu_work, 0);
    do {
        u16 member = rd16(order_screen_places + rd16(menu_work)) & BOTH_MARKS;

        if (member != 0) {
            MenuOrderDarken(LO(rd16(menu_work)));
            wr16(tile_map_place, rd16(menu_work + 4));
            MenuTextRowsColour(rd16(menu_work + 2), PANEL_LINES);
            wr16(tile_map_place, (u16)(rd16(menu_work + 4) + WINDOW_MAP));
            MenuTextRowsColour(rd16(menu_work + 2), PANEL_LINES);
        }
        wr16(menu_work + 4, (u16)(rd16(menu_work + 4) + PANEL_BYTES));
    } while (inc16(menu_work) < ACTIVE_MEMBERS);
}

/*
 * @routine C2:CCB3 MenuOrderDarken
 * WHAT IT DOES: Halves the colours of a member's figure.
 * HOW: Fifteen colours, each part of a colour halved at once.
 * WAITS: no.
 * Entry: A is the member's place in the party. Exit: nothing.
 */
void MenuOrderDarken(u8 a)
{
    enum { COLOURS = 15, HALF_OF_EACH = 0x3DEF };
    u16 at, left;

    a &= (u8)~PLACE_FIXED;
    if (a & PLACE_EMPTY) {
        return;
    }
    at = (u16)((rd16(marching_order_word + a) & 0xFF00) >> 3);
    for (left = COLOURS; left != 0; left--) {
        wr16(menu_colours + 290 + at, (rd16(menu_colours + 290 + at) >> 1) & HALF_OF_EACH);
        at = (u16)(at + 2);
    }
}

/*
 * @routine C2:CCDB MenuOrderDrawPanels
 * WHAT IT DOES: Draws the panels of up to four reserve members, from the first row shown on, then those of
 * the active members.
 * HOW: Both use one routine and a table of places; $22 is the place in it, $24 counts.
 * WAITS: no.
 * Entry: the places at $0F02 and $0F05. Exit: nothing.
 */
void MenuOrderDrawPanels(void)
{
    u16 a = 0;
    u8 at, member;

    wr16(menu_work_22, FIRST_RESERVE);
    wr16(glide_second_shift, 0);
    member = rd8(party_count);
    member = (u8)(member + rd8(order_list_scroll));
    wr8(member_row, member);
    do {
        if (rd8(order_screen_places + 3 + rd8(glide_second_shift)) & BOTH_MARKS) {
            break;
        }
        a = MenuOrderDrawPanel(W(HI(a), 0));
        inc8(menu_work_22);
        inc8(menu_work_22);
        inc8(glide_second_shift);
        at = rd8(menu_work_22);
    } while (at < END_OF_RESERVE);
    wr8(menu_work_22, rd8(active_members_only) != 0 ? ACTIVE_ALONE : 0);
    wr8(member_row, 0);
    wr8(glide_second_shift, 0);
    do {
        member = rd8(order_screen_places + rd8(glide_second_shift));
        if (!(member & PLACE_EMPTY)) {
            a = MenuOrderDrawPanel(W(HI(a), member));
        }
        inc8(menu_work_22);
        inc8(menu_work_22);
        inc8(glide_second_shift);
        at = rd8(glide_second_shift);
    } while (at < ACTIVE_MEMBERS);
}

/*
 * @routine C2:CD2B MenuOrderList
 * WHAT IT DOES: Makes the list of the places in the party: who can be moved, who has to stay, and where
 * nobody is.
 * HOW: Of the active members those have to stay whose bit is set in the game's flags. The reserve members
 * follow without gaps; they can always be moved. With the active ones alone the reserve members are left
 * out. Behind the test for that stands an instruction that marks them all as having to stay, but nothing
 * leads there.
 * WAITS: no.
 * Entry: nothing. Exit: the list at $0F02, how many can be moved at $0F0B (active) and $0F0C (reserve).
 */
void MenuOrderList(void)
{
    u8 found = 0, place;

    wr16(order_screen_places, 0x8080);
    move_up(order_screen_places + 2, order_screen_places, 7);
    wr16(setting_shown_or_movable_active, 0);
    wr8(menu_work, 0);
    do {
        u8 character = rd8(party_members + rd8(menu_work));

        if (!(character & 0x80)) {
            u8 mark = 0, fixed;

            inc8(setting_shown_or_movable_active);
            fixed = rd8(members_who_stay);
            fixed &= rd8(bit_masks_high_first + character);
            if (fixed != 0) {
                dec8(setting_shown_or_movable_active);
                mark = PLACE_FIXED;
            }
            wr8(order_screen_places + found, mark | rd8(menu_work));
            found++;
        }
        place = inc8(menu_work);
    } while (place < ACTIVE_MEMBERS);
    if (rd8(active_members_only) != 0) {
        return;
    }
    wr8(menu_work, 0);
    found = 0;
    for (place = ACTIVE_MEMBERS; place < PARTY_PLACES; place++) {
        if (!(rd8(party_members + place) & 0x80)) {
            wr8(order_screen_places + 3 + found, place | rd8(menu_work));
            found++;
        }
    }
    if (!(rd8(menu_work) & PLACE_FIXED)) {
        wr8(setting_shown_or_movable_reserve, found);
    }
}

/*
 * @routine C2:CD9B MenuOrderDrawPanel
 * WHAT IT DOES: Draws one member's panel and gives the member's figure its place.
 * HOW: Two tables have the panel's place in the map and the figure's on the screen.
 * WAITS: no.
 * Entry: only the high byte of A means anything and is handed on; the member at $71, the place in the
 * tables at $22. Exit: only the high byte of A means anything; $71 is the next member.
 */
u16 MenuOrderDrawPanel(u16 a)
{
    u16 slot, at, place;
    u8 character;

    a = MenuCopyChosenMember_a16x16(a);
    a |= rd16(menu_zero);
    if (a != 0) {
        inc16(member_row);
        return a;
    }
    wr16(tile_map_place, rd16(order_panel_places + rd16(menu_work_22)));
    MenuDrawMemberWindow();
    slot = MenuFigureSlot_a16(LO(rd16(member_copy)));
    at = rd16(menu_work_22);
    place = rd16(order_figure_places + at);
    wr16(figure_place + slot, place);
    character = rd8(member_copy);
    wr8(figure_slot_character + slot, character);
    inc8(member_row);
    return W(HI(place), character);
}

/*
 * @routine C2:CDE3 MenuOrderPlaceFigures
 * WHAT IT DOES: Puts the figures of all members shown at their places again, after an exchange or a scroll.
 * HOW: All slots are emptied, then the active members come first and four reserve members from the first
 * row on.
 * WAITS: no.
 * Entry: the list at $0F02. Exit: nothing.
 */
void MenuOrderPlaceFigures(void)
{
    u8 at;

    wr16(menu_work + 2, (rd16(active_members_only) & 0x00FF) != 0 ? ACTIVE_ALONE : 0);
    wr16(menu_work, 0);
    MenuOrderClearFigures();
    do {
        if (MenuOrderPlaceFigure() == 0) {
            inc8(menu_work + 2);
            inc8(menu_work + 2);
        }
        at = rd8(menu_work);
    } while (at < ACTIVE_MEMBERS);
    if (rd8(active_members_only) != 0) {
        return;
    }
    wr8(menu_work + 2, FIRST_RESERVE);
    wr8(menu_work, (u8)(rd8(order_list_scroll) + ACTIVE_MEMBERS));
    do {
        (void)MenuOrderPlaceFigure();
        inc8(menu_work + 2);
        inc8(menu_work + 2);
        at = rd8(menu_work + 2);
    } while (at < END_OF_RESERVE);
}

/*
 * @routine C2:CE2A MenuOrderClearFigures
 * WHAT IT DOES: Empties the seven figure slots of the characters.
 * HOW: From the last to the first; $FF is no character.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderClearFigures(void)
{
    u16 before = LAST_ORDER_FIGURE - FIRST_FIGURE;

    for (;;) {
        wr8(last_order_figure - (LAST_ORDER_FIGURE - FIRST_FIGURE) + before, 0xFF);
        wr8(last_order_figure_pose - (LAST_ORDER_FIGURE - FIRST_FIGURE) + before, 0);
        wr8(last_order_figure_hidden - (LAST_ORDER_FIGURE - FIRST_FIGURE) + before, 0);
        if (before == 0) {
            break;
        }
        before -= FIGURE_BYTES;
    }
}

/*
 * @routine C2:CE49 MenuOrderPlaceFigure
 * WHAT IT DOES: Puts the figure of one place in the party on the screen.
 * HOW: A place with nobody is passed over.
 * WAITS: no.
 * Entry: the place at $00, the entry in the table of places at $02. Exit: A is 0 if there was a member; the
 * next place at $00.
 */
u8 MenuOrderPlaceFigure(void)
{
    struct r_a16_y16 figure;
    u8 member = rd8(order_screen_places + rd16(menu_work));

    if (member & PLACE_EMPTY) {
        inc8(menu_work);
        return member;
    }
    figure = MenuFigureSlot(rd8(party_members + (member & (u8)~PLACE_FIXED)));
    wr8(figure_slot_character + figure.y, LO(figure.a));
    wr16(figure_place + figure.y, rd16(order_figure_places + rd16(menu_work + 2)));
    inc16(menu_work);
    return 0;
}
