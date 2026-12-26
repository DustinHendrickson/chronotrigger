/* The steps of the equipment screen: choosing a character, a place to wear something, and the thing
   to wear. */
#include "ct.h"

enum {
    WORK_RAM = 0x7E,
    /* buttons, as the pad routine sums them up; the last two are the page buttons */
    CONFIRM = 0x80, CANCEL = 0x40, FIRST_PAGE_BUTTON = 0x02, PAGE_BUTTONS = 0x03,
    /* the direction pad's bits, and the bit for a cursor that wants to leave its rows */
    PAD_RIGHT = 0x01, PAD_LEFT = 0x02, PAD_DOWN = 0x04, AT_EDGE = 0x80,
    SHOWN = 3,                          /* characters on the screen at a time */
    SEND_LAYER_1 = VER(0xFBE3, 0xFCC2), SEND_LAYER_2 = VER(0xFBFF, 0xFCDE),
    SEND_LIST = VER(0xFC1B, 0xFCFA), SEND_COLUMNS = VER(0xFC45, 0xFD24),
    VALUES_PLACE = VER(0x30A2, 0x30A8), /* where the values are written in the tile map */
    COLUMN_BYTES = 0x18,
    NO_SHIFT = 0x61FF,                  /* a column that is left where it is */
    NO_ROW = 0xFF                       /* forces the drawing of what depends on the cursor */
};

/* The numbers a list that is paged through works with: at other places in each version. */
#define LIST_SHOWN VER(list_rows_shown, help_dots_or_list_rows)
#define LIST_TOP VER(list_top, list_top_jp)
#define LIST_LAST_TOP VER(list_last_top, help_target_or_list_last_top)
#define LIST_FIRST_ROW VER(list_first_cursor, list_first_cursor_jp)
#define LIST_LAST_ROW VER(list_last_cursor, help_letters_or_list_last_cursor)

/* Let all columns stand where they are again. */
static void level_columns(void)
{
    wr16(column_shifts_down, NO_SHIFT);
    move_up(column_shifts_down + 2, column_shifts_down, COLUMN_BYTES - 2);
}

/*
 * @routine C2:93BF MenuPageList
 * WHAT IT DOES: Goes a whole page up or down in a list when one of the two page buttons is pressed.
 * HOW: The first row shown changes by the number of rows on the screen. Beyond the beginning or the end it
 * stops there and the cursor goes to the first or the last row.
 * WAITS: no.
 * Entry: nothing. Exit: $FF if the list has moved, with the new first row at $0D95 too; else 0.
 */
u8 MenuPageList(void)
{
    u8 buttons = rd8(menu_buttons) & PAGE_BUTTONS;
    u8 top;

    if (buttons == 0) {
        return 0;
    }
    top = rd8(LIST_TOP);
    if (buttons & FIRST_PAGE_BUTTON) {
        top = (u8)(top - rd8(LIST_SHOWN));
        if (top >= rd8(LIST_LAST_TOP)) {
            wr8(menu_cursor, rd8(LIST_FIRST_ROW));
            top = 0;
        }
    } else {
        bool over = false;

        top = add8(top, rd8(LIST_SHOWN), &over);
        if (over || top >= rd8(LIST_LAST_TOP)) {
            wr8(menu_cursor, rd8(LIST_LAST_ROW));
            top = rd8(LIST_LAST_TOP);
        }
    }
    if (top == rd8(LIST_TOP)) {
        return 0;
    }
    wr8(LIST_TOP, top);
    wr8(scroll_bar_position, top);
    wr8(cursor_before, NO_ROW);
    return 0xFF;
}

/*
 * @routine C2:9C31 MenuEquipBegin
 * WHAT IT DOES: Step 0 of the equipment screen: opens it.
 * HOW: A sound, then the opening; the next step is noted before.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipBegin(void)
{
    (void)MenuCursorSound(0);
    inc8(menu_step);
    MenuEquipOpen();
}

/*
 * @routine C2:9C39 MenuEquipChooseMember
 * WHAT IT DOES: Step 1: the player goes along the characters.
 * HOW: Confirming, or going right, opens the chosen one's four places and the list of what he can wear.
 * Cancelling goes back to the first screen. Anything else moves the cursor or the list.
 * WAITS: one frame when a character is chosen.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipChooseMember(void)
{
    (void)MenuReadButtons(0, 0);
    if (!(rd8(pressed_directions) & PAD_RIGHT)) {
        u8 buttons = rd8(menu_buttons);

        if (!(buttons & CONFIRM)) {
            if (buttons & CANCEL) {
                MenuBackToMain();
            } else {
                MenuEquipMoveMember();
            }
            return;
        }
    }
    wr8(place_and_member_before, NO_ROW);
    inc8(menu_step);
    (void)MenuCursorSound(0);
    MenuEquipMemberUp();
    MenuEquipOpenPlaces();
    (void)MenuTaskPause_x16();
    (void)MenuCursorSound(0);
    MenuListEquipment();
    (void)MenuEquipDrawList();
    (void)MenuQueueTransfer(SEND_LIST);
}

/*
 * @routine C2:9C70 MenuEquipChoosePlace
 * WHAT IT DOES: Step 2: the player goes along the four places where something can be worn.
 * HOW: Confirming goes into the list of things, or makes the sound of refusal if it is empty. Cancelling, or
 * going left, goes back to the characters.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipChoosePlace(void)
{
    (void)MenuReadButtons(0, 0);
    if (!(rd8(pressed_directions) & PAD_LEFT)) {
        u8 buttons = rd8(menu_buttons);

        if (buttons & CONFIRM) {
            wr8(menu_cursor, rd8(equipment_place));
            if (rd8(wearable_count) == 0) {
                MenuSoundOne();
                return;
            }
            (void)MenuCursorSound(0);
            inc8(menu_step);
            MenuEquipOpenList();
            return;
        }
        if (!(buttons & CANCEL)) {
            MenuEquipMovePlace();
            return;
        }
    }
    wr8(menu_step, 1);
    (void)MenuCursorSound(0);
    MenuEquipBackToMembers(MenuEquipMemberDown());
}

/* Take off what the character wears in the chosen place and put on what the copy of his record has there. */
static void put_on(void)
{
    u16 place;
    u8 item;

    wr8(pieces_chosen, 1);
    place = rd16(place_in_record_or_bag);
    item = rd8(AT(WORK_RAM, rd16(member_record_place)) + place);
    wr8(item_chosen, item);
    /* The bag's routine leaves the low byte of the place as it is. */
    place = W(HI(MenuBagAdd()), LO(place));
    item = rd8(member_copy + place);
    wr8(item_chosen, item);
    wr8(AT(WORK_RAM, rd16(member_record_place)) + place, item);
    MenuBagTake();
    MenuSound(0xB5);
    MenuWeaponChanged();
}

/*
 * @routine C2:9CA5 MenuEquipChooseItem
 * WHAT IT DOES: Step 3: the player goes along the things that can be worn in the chosen place, and puts one
 * on.
 * HOW: What the thing would change is shown from a copy of the record. Confirming puts what is worn into the
 * bag and takes the new thing out of it. Then, as after cancelling, step 2 comes again.
 * WAITS: while the list scrolls.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipChooseItem(void)
{
    u16 a = MenuReadButtons(0, 0).a;
    u8 buttons = rd8(menu_buttons);

    if (buttons & CONFIRM) {
        put_on();
    } else if (!(buttons & CANCEL)) {
        u8 before;

        (void)MenuEquipScrollItems(a);
        MenuEquipTryItem();
        before = rd8(cursor_before);
        if (before != rd8(menu_cursor)) {
            (void)MenuCursorSound(0);
        }
        return;
    }
    (void)MenuCursorSound(0);
    wr8(menu_cursor, rd8(equipment_place_before));
    (void)MenuEquipCloseList();
    wr8(place_and_member_before, NO_ROW);
    wr8(menu_step, 2);
    (void)MenuTasksStop(0x10, 0);
}

/*
 * @routine C2:9CFC MenuWeaponChanged
 * WHAT IT DOES: Notes in the event memory that a character has another weapon now.
 * HOW: Only for the weapon's place, and for the first six characters: a byte for each from $7F:00B4 becomes
 * 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWeaponChanged(void)
{
    enum { MEMBERS_NOTED = 6 };
    u8 member;

    if (rd8(equipment_place) != 0) {
        return;
    }
    member = rd8(member_cursor);
    member = rd8(member_list + member);
    if (member < MEMBERS_NOTED) {
        wr8(weapon_change_marks + member, 0);
    }
}

/*
 * @routine C2:9D17 MenuEquipMoveMember
 * WHAT IT DOES: Moves the cursor along the characters and shows the one it comes to.
 * HOW: With more than three characters the list scrolls when the cursor would leave the screen; with three or
 * fewer it goes round. The sound is made when the character is another one than before.
 * WAITS: while the list scrolls.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipMoveMember(void)
{
    u8 row, before;

    if (rd8(member_last_scroll) != 0) {
        if (rd8(pressed_directions) & AT_EDGE) {
            MenuEquipScrollMembers();
        }
    } else {
        row = rd8(menu_cursor);
        if (row >= rd8(members_shown_count)) {
            wr8(menu_cursor, 0);
        } else if (rd8(pressed_directions) & AT_EDGE) {
            row = 0;
            if (rd8(menu_cursor) == 0) {
                row = (u8)(rd8(members_shown_count) - 1);
            }
            wr8(menu_cursor, row);
        }
    }
    wr8(slide_step, 0);
    MenuMarkMember();
    row = rd8(menu_cursor);
    wr8(member_cursor, row);
    row = (u8)(row + rd8(member_scroll));
    wr8(member_row, row);
    before = rd8(member_before);
    wr8(member_before, row);
    if (row != before) {
        (void)MenuCursorSound(0);
    }
    MenuShowMemberValues();
}

/* A scroll by one character: how the tiles move, where the new one is drawn, the step, and the
   first shift. */
static void scroll_members(u16 corners, u16 place, u16 step, u16 shift)
{
    wr16(menu_work_26, corners);
    wr16(tile_map_place, place);
    wr16(slide_step, step);
    wr16(menu_work_22, shift);
    MenuEquipGlideMembers(shift);
}

/*
 * @routine C2:9D5B MenuEquipScrollMembers
 * WHAT IT DOES: Scrolls the characters by one, up or down, if there is one more that way.
 * HOW: Sets the numbers for the direction and lets them glide.
 * WAITS: eleven frames if it scrolls.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipScrollMembers(void)
{
    u8 scroll;

    if (!(rd8(pressed_directions) & PAD_DOWN)) {
        scroll = (u8)(rd8(member_scroll) - 1);
        if (scroll & 0x80) {
            return;
        }
        wr8(member_scroll, scroll);
        scroll_members(0x2602, 0x3580, (u16)-4, 0x611F);
    } else {
        scroll = rd8(member_scroll);
        if (scroll >= rd8(member_last_scroll)) {
            return;
        }
        inc8(member_scroll);
        scroll_members(0x2002, 0x3A00, 4, 0x60EF);
    }
}

/*
 * @routine C2:9DAF MenuEquipGlideMembers
 * WHAT IT DOES: Lets the characters' windows glide by one place.
 * HOW: The character who comes in is drawn above or below the three, and all are moved in the tile maps to
 * where the glide begins. Then in twelve steps of four lines the twelve columns with the windows are shifted,
 * each with a word of its own, and the scroll bar's place goes along by one. At the end the tile map gets the
 * new order and the columns stand still again.
 * WAITS: a frame after each step but the last.
 * Entry: only the high byte of A counts, and it only goes on to the copying of the record; the numbers for
 * the direction at $0D22, $22, $26 and $61. Exit: nothing.
 */
void MenuEquipGlideMembers(u16 a)
{
    enum { STEPS = 12, OTHER_WAY = 0x0600, SEND_1 = VER(0xFBEA, 0xFCC9), SEND_2 = VER(0xFC06, 0xFCE5) };
    u8 row = rd8(menu_cursor);

    row = (u8)(row + rd8(member_scroll));
    wr8(member_row, row);
    (void)MenuCopyChosenMember_x16(W(HI(a), row));
    MenuDrawMemberWindow();
    wr16(menu_work + 4, (u16)(rd16(tile_map_place) + 0x0084));
    MenuColourWindow(0x100C);
    wr16(tile_map_place, 0x2E00);
    wr16(window_command, 0x0202);
    wr16(window_command + 2, rd16(menu_work_26));
    wr16(window_command + 4, 0x120C);
    MenuCommandCopy();
    wr16(tile_map_place, 0x3E00);
    wr16(window_command + 2, rd16(menu_work_26));
    MenuCommandCopy();
    (void)MenuQueueTransfer(SEND_1);
    (void)MenuQueueTransfer(SEND_2);

    wr16(slide_distance, 0);
    wr16(slide_frames, STEPS);
    for (;;) {
        bool carry = false;
        u16 moved = rd16(slide_distance);
        u16 column;

        moved = (u16)(moved + rd16(slide_step));
        wr16(slide_distance, moved);
        moved = rd16(menu_work_22);
        moved = add16(moved, rd16(slide_step), &carry);
        wr16(menu_work_22, moved);
        if (!carry) {
            inc16(scroll_bar_position);
            inc16(scroll_bar_position);
        }
        dec16(scroll_bar_position);
        column = rd16(menu_zero);
        do {
            wr16(column_shifts_down + column, rd16(menu_work_22));
            column += 2;
        } while (column < COLUMN_BYTES);
        (void)MenuQueueTransfer(SEND_COLUMNS);
        if (dec16(slide_frames) == 0) {
            break;
        }
        MenuTaskPause_a16x16();
    }

    wr16(window_command, rd16(menu_work_26) ^ OTHER_WAY);
    MenuCommandCopy();
    wr16(tile_map_place, 0x2E00);
    wr16(window_command + 2, 0x0202);
    MenuCommandCopy();
    level_columns();
    (void)MenuQueueTransfer(SEND_COLUMNS);
    dec8(repeat_afresh);
}

/*
 * @routine C2:9E76 MenuMarkMember
 * WHAT IT DOES: Shows the chosen one of the three windows bright and the others dull.
 * HOW: Each window gets a palette, the chosen one the first. The second layer is sent.
 * WAITS: no.
 * Entry: the row at $0412. Exit: nothing.
 */
void MenuMarkMember(void)
{
    enum { DULL = 0x100C, BRIGHT = 0x000C, WINDOW_BYTES = 0x0180 };

    wr16(menu_work + 4, 0x2E84);
    wr16(menu_work + 2, rd16(member_cursor) & 0x00FF);
    wr16(menu_work, 0);
    do {
        u16 row = rd16(menu_work);

        MenuColourWindow(row == rd16(menu_work + 2) ? BRIGHT : DULL);
        inc16(menu_work);
        wr16(menu_work + 4, (u16)(rd16(menu_work + 4) + WINDOW_BYTES));
    } while (rd16(menu_work) < SHOWN);
    (void)MenuQueueTransfer(SEND_LAYER_2);
}

/*
 * @routine C2:9EB0 MenuColourWindow
 * WHAT IT DOES: Gives a character's window another palette in both layers.
 * HOW: The tiles from the place at $04, and those $1000 bytes further on, where the second layer's map lies.
 * WAITS: no.
 * Entry: the palette in the high byte and the width in the low one. Exit: nothing.
 */
void MenuColourWindow(u16 look)
{
    enum { ROWS = 6, OTHER_LAYER = 0x1000 };

    wr16(menu_work + 6, look);
    wr16(tile_map_place, rd16(menu_work + 4));
    MenuTextRowsColour(look, ROWS);
    wr16(tile_map_place, (u16)(rd16(menu_work + 4) + OTHER_LAYER));
    MenuTextRowsColour(rd16(menu_work + 6), ROWS);
}

/*
 * @routine C2:9ECD MenuEquipMovePlace
 * WHAT IT DOES: Moves the cursor along the four places, and shows what could be worn there.
 * HOW: The page buttons go on to the next character. The list of things is made again only when the sum of
 * the place and the character's row has changed.
 * WAITS: one frame before the list is made again.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipMovePlace(void)
{
    u8 now, before;

    MenuEquipPlaceName();
    MenuEquipNextMember();
    now = rd8(menu_cursor);
    before = rd8(equipment_place_before);
    wr8(equipment_place_before, now);
    if (now != before) {
        (void)MenuCursorSound(0);
    }
    MenuEquipMarkPlace();
    wr8(line_table_marks, 0x4D);
    (void)MenuQueueTransfer(SEND_LAYER_1);
    now = rd8(equipment_place);
    now = (u8)(now + rd8(member_row));
    before = rd8(place_and_member_before);
    wr8(place_and_member_before, now);
    if (now != before) {
        (void)MenuTaskPause_x16();
        MenuEquipPreviewList();
    }
}

/* Let the list glide by the row that comes in, and the scroll bar's place with it. */
static void glide_list(void)
{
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
            return;
        }
        MenuListSlideStep();
    }
}

/*
 * @routine C2:9F05 MenuEquipScrollItems
 * WHAT IT DOES: Pages and scrolls the list of things to wear.
 * HOW: A page button draws the whole list again. When the cursor wants to leave the screen and there is more
 * that way, the next thing is written into the row behind the edge and the list glides, unless the scrolling
 * is to be quick. The rows in work RAM are then moved to match.
 * WAITS: for the frames of the glide.
 * Entry: only the high byte of A counts and only goes on. Exit: again only the high byte, of the last thing
 * sent or as it came.
 */
u16 MenuEquipScrollItems(u16 a)
{
    struct r_a16_n edge;
    u8 paged, row;
    u16 item;

    wr8(LIST_TOP, rd8(wearable_scroll));
    paged = MenuPageList();
    if (paged != 0) {
        wr8(scroll_bar_position, MenuTimesFour(rd8(scroll_bar_position)));
        wr8(wearable_scroll, rd8(LIST_TOP));
        (void)MenuEquipDrawList();
        (void)MenuCursorSound(0);
        return MenuQueueTransfer(SEND_LIST).a;
    }
    edge = MenuListEdge(W(HI(a), paged));
    if (!edge.n) {
        return edge.a;
    }
    row = (u8)(rd8(menu_cursor) - 4);
    wr8(item_chosen, row);
    row = (u8)(row + rd8(wearable_scroll));
    if (row == 0) {
        return W(HI(edge.a), row);
    }
    row++;
    if (row >= rd8(wearable_count)) {
        return W(HI(edge.a), row);
    }

    wr16(line_table_target, 0x9303);
    wr16(line_table_bytes, 0x0025);
    wr8(slide_rows, 9);
    MenuListSlideStart();
    if (rd8(pressed_directions) & PAD_DOWN) {
        inc8(wearable_scroll);
    } else {
        dec8(wearable_scroll);
    }
    row = rd8(item_chosen);
    item = (u8)(row + rd8(wearable_scroll));
    wr8(item_count_shown, rd8(wearable_counts + item));
    wr8(item_chosen, rd8(screen_work + item));
    MenuEquipDrawRow(0x53C6);
    (void)MenuQueueTransfer(SEND_LIST);
    (void)MenuCursorSound(0);
    if (!(rd8(repeat_afresh) & 0x80)) {
        glide_list();
    }
    wr8(scroll_bar_position, MenuTimesFour(rd8(wearable_scroll)));
    wr8(transfer_queue_bytes, 0);
    wr16(line_table_source, 0x9710);
    set8(line_table_marks, 0x80);
    MenuShiftItemRows();
    wr16(slide_step, 0);
    return MenuQueueTransfer(SEND_LIST).a;
}

/*
 * @routine C2:9FDE MenuShiftItemRows
 * WHAT IT DOES: Moves the rows of the list in work RAM by one, after it has glided.
 * HOW: Going down all rows move up by one. Going up they move down, and the row that came in is copied to the
 * top.
 * WAITS: no.
 * Entry: the glide's step, whose sign says which way. Exit: nothing.
 */
void MenuShiftItemRows(void)
{
    if (!(rd16(fade_frames) & 0x8000)) {
        move_up(AT(WORK_RAM, 0x4F80), AT(WORK_RAM, 0x5000), 0x0400);
        return;
    }
    move_down(AT(WORK_RAM, 0x537F), AT(WORK_RAM, 0x52FF), 0x0380);
    move_up(AT(WORK_RAM, 0x4F80), AT(WORK_RAM, 0x5380), 0x0080);
}

/*
 * @routine C2:A00B MenuEquipNextMember
 * WHAT IT DOES: Goes to the next or the previous character with the page buttons.
 * HOW: Round from the last to the first and back. The cursor's row and the list's scroll are set to fit, and
 * the character's window, values and equipment are drawn.
 * WAITS: one frame if it is another character.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipNextMember(void)
{
    u8 member = rd8(member_row);
    u8 buttons = rd8(menu_buttons) & PAGE_BUTTONS;
    bool may_be_beyond = true;
    u8 before;

    if (buttons == 0) {
        return;
    }
    if (buttons & FIRST_PAGE_BUTTON) {
        member++;
    } else {
        member--;
        if (member & 0x80) {
            member = (u8)(rd8(members_shown_count) - 1);
        } else {
            may_be_beyond = false;
        }
    }
    if (may_be_beyond && member >= rd8(members_shown_count)) {
        member = 0;
    }
    before = rd8(member_row);
    wr8(member_row, member);
    wr8(member_cursor, member);
    if (member == before) {
        return;
    }
    wr8(member_scroll, 0);
    member -= SHOWN - 1;
    if (!(member & 0x80)) {
        wr8(member_scroll, member);
        wr8(member_cursor, SHOWN - 1);
    }
    (void)MenuCursorSound(0);
    MenuShowMember();
    MenuEquipMarkPlace();
    (void)MenuTaskPause();
}

/*
 * @routine C2:A2CD MenuEquipBackToMembers
 * WHAT IT DOES: Goes back from the four places to choosing a character.
 * HOW: The values are drawn as they are now, the windows for step 1 and the scroll bar come back, the columns
 * stand still and the first layer is sent.
 * WAITS: no.
 * Entry: only the high byte of A counts, and it only goes on to the copying of the record. Exit: nothing.
 */
void MenuEquipBackToMembers(u16 a)
{
    enum { WINDOWS_BACK = VER(0xBDEF, 0xBC13) };
    u8 row;

    wr8(slide_step, 0);
    row = rd8(member_cursor);
    wr8(menu_cursor, row);
    row = (u8)(row + rd8(member_scroll));
    wr8(member_row, row);
    (void)MenuCopyChosenMember_x16(W(HI(a), row));
    (void)MenuDrawWorn(VALUES_PLACE);
    (void)MenuCommandsRun(WINDOWS_BACK);
    MenuMemberScrollBar();
    wr16(line_table_source, 0x969A);
    wr16(line_table_target, 0x9300);
    wr16(line_table_bytes, 0x0013);
    level_columns();
    MenuMarkMember();
    (void)MenuQueueTransfer(SEND_LAYER_1);
}
