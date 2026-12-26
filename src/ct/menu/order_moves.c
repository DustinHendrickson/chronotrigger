/* Moving about in the party's order: the exchange of two members, the cursor among the active and the
   reserve members, and the scrolling of the reserve members' list. */
#include "ct.h"

/* The records of what goes to video memory (bank C2). */
enum { SEND_TEXT = VER(0xFBE3, 0xFCC2), SEND_TITLE_LINE = VER(0xFC37, 0xFD16) };

enum { PAD_LEFT_RIGHT = 0x03, PAD_UP = 0x08, PAD_AT_EDGE = 0x80 };
/* Marks of a place in the party: nobody there, or somebody who has to stay. */
enum { PLACE_EMPTY = 0x80, PLACE_FIXED = 0x40 };
enum { ACTIVE_MEMBERS = 3, RESERVE_ROWS = 4, LAST_PLACE = 8 };
/* The two columns of panels, and how far a panel is from the next. */
enum { COLUMN_ACTIVE = 0x03, COLUMN_RESERVE = 0x13, COLUMN_ACTIVE_ALONE = 0x09 };
enum { PANEL_LINES = 6, FIRST_LINE = 2 };
/* How a figure is shown. */
enum { FIGURE_PLAIN = 0, FIGURE_UNDER_CURSOR = 1, FIGURE_TAKEN = 0x0B };

/*
 * @routine C2:C70C MenuOrderExchange
 * WHAT IT DOES: Exchanges the member who was taken with the one under the cursor.
 * HOW: The two change places in the party's list. In the map the two panels are swapped, unless the first
 * one has been scrolled out of sight; then a place outside the screen stands for it.
 * WAITS: no.
 * Entry: the two members' places at $0F00 and $0F01, the cursor's at $7F, the first one's at $0D9C. Exit:
 * nothing.
 */
void MenuOrderExchange(void)
{
    enum { AWAY_COLUMN = 0x02, AWAY_LINE = 0x20 };
    u8 first, second, member, place;
    bool in_sight = true;

    first = rd8(screen_work);
    wr8(menu_work, rd8(party_members + first));
    second = rd8(exchange_second_place);
    member = rd8(party_members + second);
    wr8(party_members + first, member);
    wr8(party_members + second, rd8(menu_work));
    MenuListMembers();
    place = rd8(second_hand_row);
    if (place >= ACTIVE_MEMBERS) {
        place = (u8)(place + rd8(second_hand_list_scroll));
        place = (u8)(place - rd8(order_list_scroll));
        wr8(second_hand_row, place);
        in_sight = (u8)(place - ACTIVE_MEMBERS) < RESERVE_ROWS;
    }
    if (in_sight) {
        MenuOrderPanelPlace(rd8(second_hand_row));
        wr8(window_command, rd8(menu_work));
        wr8(window_command + 1, rd8(menu_work + 1));
    } else {
        wr8(window_command, AWAY_COLUMN);
        wr8(window_command + 1, AWAY_LINE);
    }
    MenuOrderPanelPlace(rd8(list_scroll_first));
    wr8(window_command + 2, rd8(menu_work));
    wr8(window_command + 3, rd8(menu_work + 1));
    wr16(tile_map_place, PTR(layer_1_map));
    wr16(window_command + 4, 0x050A);
    MenuCommandSwap();
    (void)MenuQueueTransfer(SEND_TEXT);
    MenuOrderList();
    MenuOrderPlaceFigures();
}

/*
 * @routine C2:C784 MenuOrderPanelPlace
 * WHAT IT DOES: Says where the panel of a place in the party is on the screen.
 * HOW: The first three are the left column, the others the right one, six lines each. Without the reserve
 * members the only column is further to the middle.
 * WAITS: no.
 * Entry: A is the place as the cursor counts it. Exit: the column at $00, the line at $01.
 */
void MenuOrderPanelPlace(u8 a)
{
    u8 column = COLUMN_ACTIVE;

    if (a >= ACTIVE_MEMBERS) {
        a = (u8)(a - ACTIVE_MEMBERS);
        column = COLUMN_RESERVE;
    }
    wr8(menu_work, column);
    wr8(menu_work + 1, (u8)((a & 7) * PANEL_LINES + FIRST_LINE));
    if (rd8(active_members_only) != 0) {
        wr8(menu_work, COLUMN_ACTIVE_ALONE);
    }
}

/*
 * @routine C2:C805 MenuOrderMove
 * WHAT IT DOES: Puts the cursor on a member of the party after the pad was read, and shows the figures as
 * they stand.
 * HOW: With more than four reserve members the list can scroll at its edge. Places that are empty or whose
 * member has to stay are passed over in the direction pressed. If nobody can be moved, the cursor stays at
 * the first place.
 * WAITS: for the frames of a scroll.
 * Entry: the direction at $5A, the cursor at $54. Exit: the member's place at $0F0D, with the marks of a
 * place; the cursor also at $7F.
 */
void MenuOrderMove(void)
{
    u8 member, place;

    wr8(second_hand_shift, 0);
    if (rd8(setting_shown_or_movable_reserve) > RESERVE_ROWS && (rd8(pressed_directions) & PAD_AT_EDGE)) {
        MenuOrderScroll();
    }
    for (;;) {
        u8 members = rd8(setting_shown_or_movable_active);

        members |= rd8(setting_shown_or_movable_reserve);
        if (members == 0) {
            wr8(menu_cursor, 0);
            member = PLACE_FIXED;
            break;
        }
        place = rd8(menu_cursor);
        if (place >= ACTIVE_MEMBERS) {
            place = (u8)(place + rd8(order_list_scroll));
        }
        member = rd8(order_screen_places + place);
        if (!(member & (PLACE_EMPTY | PLACE_FIXED))) {
            break;
        }
        MenuOrderSkip();
    }
    wr8(gauge_chosen_or_order_place, member);
    MenuOrderShowFigures();
    clear8(line_table_marks, 0x04);
    wr8(cursor_mirrored, 0);
    place = rd8(menu_cursor);
    wr8(list_scroll_first, place);
    if (place >= ACTIVE_MEMBERS) {
        inc8(cursor_mirrored);
    }
    (void)MenuQueueTransfer(SEND_TITLE_LINE);
}

/*
 * @routine C2:C85B MenuOrderScroll
 * WHAT IT DOES: Scrolls the list of reserve members by one when the cursor leaves it at the top or the
 * bottom.
 * HOW: Sets which way the list and the figures move; the routine below does it. At the list's ends only the
 * cursor stays.
 * WAITS: for the frames of the scroll.
 * Entry: the direction at $5A, the first row shown at $80. Exit: the same place, and the cursor at $54.
 */
void MenuOrderScroll(void)
{
    enum { FIRST_ROW_PLACE = ACTIVE_MEMBERS, LAST_ROW_PLACE = ACTIVE_MEMBERS + 3 };
    u8 row;

    if (rd8(pressed_directions) & PAD_UP) {
        wr8(menu_cursor, FIRST_ROW_PLACE);
        if (rd8(order_list_scroll) == 0) {
            return;
        }
        dec8(order_list_scroll);
        wr8(second_hand_shift, 0xD0);
        wr16(glide_second_shift, 0x2613);
        wr16(slide_step, 0xFFF8);
        wr16(menu_work_22, 0x000E);
        MenuOrderScrollFrames(0x000E);
        return;
    }
    wr8(menu_work, (u8)(rd8(setting_shown_or_movable_reserve) - 3));
    wr8(menu_cursor, LAST_ROW_PLACE);
    row = (u8)(rd8(order_list_scroll) + 1);
    if (row >= rd8(menu_work)) {
        return;
    }
    wr8(order_list_scroll, row);
    wr8(second_hand_shift, 0x30);
    wr16(glide_second_shift, 0x2013);
    wr16(slide_step, 0x0008);
    wr16(menu_work_22, 0x0010);
    MenuOrderScrollFrames(0x0010);
}

/*
 * @routine C2:C8BA MenuOrderScrollFrames
 * WHAT IT DOES: Moves the list of reserve members by one panel, a line of letters each frame.
 * HOW: The panel that comes in is drawn first, below or above the others, and the whole column copied
 * aside. Each frame a window of it one line further is copied back, and the figures and the bar follow.
 * WAITS: five frames.
 * Entry: only the high byte of A means anything and is handed on; the step at $0D22, the window's place in
 * the copy at $24, the place of the new panel at $22. Exit: nothing.
 */
void MenuOrderScrollFrames(u16 a)
{
    enum { LIST_WINDOW = 0x0213, LIST_SIZE = 0x180A, SCROLL_FRAMES = 6 };
    u8 place;
    bool carry = false;

    place = (u8)(rd8(menu_cursor) - ACTIVE_MEMBERS);
    place = add8(place, rd8(order_list_scroll), &carry);
    wr8(menu_work, place);
    place = add8(place, rd8(party_count), &carry);
    wr8(member_row, place);
    a = MenuCopyChosenMember(W(HI(a), place));
    (void)MenuOrderDrawPanel(a);
    set8(line_table_marks, 0x04);
    wr16(tile_map_place, PTR(layer_1_map));
    wr16(window_command, LIST_WINDOW);
    wr16(window_command + 2, rd16(glide_second_shift));
    wr16(window_command + 4, LIST_SIZE);
    MenuCommandCopy();
    wr16(slide_distance, 0);
    wr16(slide_frames, SCROLL_FRAMES);
    for (;;) {
        u16 moved, step;

        inc16(glide_second_shift + 1);
        if (rd16(slide_step) & 0x8000) {
            dec16(glide_second_shift + 1);
            dec16(glide_second_shift + 1);
        }
        moved = rd16(second_hand_shift);
        step = rd16(slide_step);
        wr16(second_hand_shift, (u16)(moved - step));
        if (moved < step) {
            dec16(scroll_bar_position);
            dec16(scroll_bar_position);
        }
        inc16(scroll_bar_position);
        MenuOrderScrollFigures();
        wr16(tile_map_place, PTR(layer_1_map));
        wr16(window_command, rd16(glide_second_shift));
        wr16(window_command + 2, LIST_WINDOW);
        MenuCommandCopy();
        (void)MenuQueueTransfer(SEND_TEXT);
        if (dec16(slide_frames) == 0) {
            break;
        }
        MenuTaskPause_a16x16();
    }
    wr16(second_hand_shift, 0);
    wr16(slide_step, 0);
    MenuOrderPlaceFigures();
    (void)MenuCursorSound(0);
}

/*
 * @routine C2:C949 MenuOrderScrollFigures
 * WHAT IT DOES: Moves the figures of the reserve members by the step of a scroll.
 * HOW: Each one's height goes down by the step, and its colours are set back to the plain ones.
 * WAITS: no.
 * Entry: the step at $0D22, the number of reserve members at $0F0C. Exit: nothing.
 */
void MenuOrderScrollFigures(void)
{
    u8 left = rd8(setting_shown_or_movable_reserve);

    do {
        u8 place = rd8(order_screen_places + 2 + left);
        u16 slot = MenuFigureSlot(rd8(party_members + place)).y;
        u8 height = rd8(figure_place + slot);

        wr8(figure_place + slot, (u8)(height - rd8(slide_step)));
        wr8(figure_pose + slot, FIGURE_PLAIN);
        left--;
    } while (left != 0);
}

/*
 * @routine C2:C973 MenuOrderShowFigures
 * WHAT IT DOES: Shows with the figures who is under the cursor and who was taken.
 * HOW: All nine places plain first, then the one under the cursor, then the one taken, if there is one.
 * WAITS: no.
 * Entry: the member's place at $0F0D, the one taken at $0F00 ($FF for none). Exit: nothing.
 */
void MenuOrderShowFigures(void)
{
    u8 taken;

    wr8(menu_work, LAST_PLACE);
    do {
        MenuOrderShowFigure(rd8(menu_work), FIGURE_PLAIN);
    } while (!(dec8(menu_work) & 0x80));
    MenuOrderShowFigure(rd8(gauge_chosen_or_order_place), FIGURE_UNDER_CURSOR);
    taken = rd8(screen_work);
    if (taken & 0x80) {
        return;
    }
    MenuOrderShowFigure(rd8(screen_work), FIGURE_TAKEN);
}

/*
 * @routine C2:C997 MenuOrderShowFigure
 * WHAT IT DOES: Sets how the figure of one place in the party is shown.
 * HOW: The character's number gives the figure's slot; an empty place has none.
 * WAITS: no.
 * Entry: X is the place, Y the way to show it. Exit: nothing.
 */
void MenuOrderShowFigure(u8 x, u8 y)
{
    u8 character = rd8(party_members + x);

    if (character & 0x80) {
        return;
    }
    wr8(figure_pose + ((u16)(character << 8) >> 2), y);
}

/*
 * @routine C2:C9AE MenuOrderSkip
 * WHAT IT DOES: Moves the cursor on from a place it cannot stay at.
 * HOW: After left or right with nobody to be moved in the column it came to, it goes back to the column it
 * came from. Otherwise it goes to the next place up or down, by the table the cursor itself moves with.
 * WAITS: no.
 * Entry: the direction at $5A, the cursor at $54. Exit: the cursor at $54.
 */
void MenuOrderSkip(void)
{
    u8 next;
    u16 entry;

    if (rd8(pressed_directions) & PAD_LEFT_RIGHT) {
        u8 place = rd8(menu_cursor);

        if (place < ACTIVE_MEMBERS) {
            if (rd8(setting_shown_or_movable_active) == 0) {
                wr8(menu_cursor, (u8)(place + ACTIVE_MEMBERS));
                return;
            }
        } else if (rd8(setting_shown_or_movable_reserve) == 0) {
            wr8(menu_cursor, (u8)(place - ACTIVE_MEMBERS));
            return;
        }
    }
    entry = MenuCursorEntry(rd8(menu_cursor)).x;
    if (rd8(pressed_directions) & PAD_UP) {
        next = rd8(cursor_place_up + entry);
    } else {
        next = rd8(cursor_place_down + entry);
    }
    wr8(menu_cursor, next & 0x0F);
}
