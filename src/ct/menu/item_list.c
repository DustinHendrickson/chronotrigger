/* The bag's list on the item screen: moving the cursor in it, scrolling it, and writing its rows. */
#include "ct.h"

enum {
    WORK_RAM = 0x7E,
    PAD_SIDEWAYS = 0x03, PAD_DOWN = 0x04, AT_EDGE = 0x80,
    SEND_LAYER_1 = VER(0xFBE3, 0xFCC2),
    FIRST_LINE = VER(0x2F4A, 0x2F46),       /* where the first row stands in the tile map */
    LINE_BYTES = 0x80,
    ROW_STEP = VER(1, 2),                   /* places of the bag in a row of the screen */
    PLACES_SHOWN = 10 * ROW_STEP,
    USABLE_IN_MENU = 0x02
};

#define LIST_TOP VER(list_top, list_top_jp)

/* The place in the bag the cursor is at, as a sum that can run over a byte only in its high bits. */
static u16 cursor_place(void)
{
    u16 place = rd16(bag_scroll);

    place = (u16)(place * ROW_STEP);
    return (u16)(place + rd16(menu_cursor)) & 0x00FF;
}

/* Is the cursor at an edge and the pad pressed that way? */
static bool wants_to_scroll(u8 paged)
{
#if JP
    (void)paged;
    wr8(repeat_afresh, 0);
    if (rd8(pad_held) & 1) {
        dec8(repeat_afresh);
    }
    return (rd8(pressed_directions) & AT_EDGE) != 0;
#else
    return MenuListEdge(paged).n;
#endif
}

/*
 * @routine C2:AC3A MenuItemListMove
 * WHAT IT DOES: Moves the cursor in the bag's list: by pages, by rows, and scrolling at the edges.
 * HOW: After a page the whole list is drawn again. In the Japanese version, with two items to a row, the
 * cursor's column is kept while paging, and whether the scrolling is to be quick is found out here.
 * WAITS: while the list scrolls.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListMove(void)
{
    u8 paged;

    wr8(LIST_TOP, rd8(bag_scroll));
#if JP
    wr8(menu_work, rd8(menu_cursor) & 1);
#endif
    paged = MenuPageList();
#if JP
    set8(menu_cursor, rd8(menu_work));
#endif
    if (paged != 0) {
        wr8(bag_scroll, rd8(LIST_TOP));
        MenuItemListDraw();
        MenuItemListKeepCursor();
        return;
    }
    if (wants_to_scroll(paged)) {
        MenuItemListScroll();
        return;
    }
    MenuItemListShow();
}

/*
 * @routine C2:AC59 MenuItemListShow
 * WHAT IT DOES: Shows what the item under the cursor is, and keeps the cursor's place.
 * HOW: The help text first, then the rest.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListShow(void)
{
    MenuItemListHelp();
    MenuItemListKeepCursor();
}

/*
 * @routine C2:AC5C MenuItemListKeepCursor
 * WHAT IT DOES: Keeps the cursor's place in the list for the next time and sends the list.
 * HOW: A sound if the cursor has moved.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListKeepCursor(void)
{
    u8 row = rd8(menu_cursor);

    wr8(bag_cursor, row);
    if (row != rd8(cursor_before)) {
        (void)MenuCursorSound(0);
    }
    (void)MenuQueueTransfer(SEND_LAYER_1);
}

/* Is the row that is to come in below the list? */
static bool goes_down(void)
{
#if JP
    return (rd8(menu_cursor) & 0xFE) != 0;
#else
    return (rd8(pressed_directions) & PAD_DOWN) != 0;
#endif
}

/* Let the list glide by a row; the second hand goes along with it. */
static void glide(void)
{
    wr16(slide_distance, 0);
    for (;;) {
        u16 moved = rd16(slide_distance);

        moved = (u16)(moved + rd16(slide_step));
        wr16(slide_distance, moved);
        moved = rd16(second_hand_shift);
        moved = (u16)(moved - rd16(slide_step));
        wr16(second_hand_shift, moved);
        if (dec16(slide_frames) == 0) {
            return;
        }
        MenuListSlideStep();
    }
}

/*
 * @routine C2:AC6E MenuItemListScroll
 * WHAT IT DOES: Scrolls the bag's list by a row when the cursor wants to leave the screen.
 * HOW: Nothing scrolls at the ends of the bag. The row that comes in is written behind the last one and the
 * list glides, unless the scrolling is to be quick; then the rows in work RAM are moved to match. In the
 * Japanese version going sideways over the edge changes the column too.
 * WAITS: for the frames of the glide.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListScroll(void)
{
    enum { LAST_TOP = VER(0xF0, 0x77), ROW_LINES = 12, NEW_LINE = VER(0x344A, 0x3446) };
    u8 row = (u8)(rd8(menu_cursor) / ROW_STEP);

    row = (u8)(row + rd8(bag_scroll) - 1);
    if (row >= LAST_TOP) {
        MenuItemListShow();
        return;
    }
#if JP
    if (rd8(pressed_directions) & PAD_SIDEWAYS) {
        row = rd8(menu_cursor) ^ 1;
        wr8(menu_cursor, row);
        wr8(cursor_before, row);
    }
#endif
    wr16(line_table_target, 0x9186);
    wr16(line_table_bytes, 0x0025);
    wr8(slide_rows, 0x0B);
    MenuListSlideStart();
    if (!goes_down()) {
        dec8(bag_scroll);
#if JP
        wr8(slide_first_entry, 0);
#endif
        wr16(second_hand_shift, (u16)-ROW_LINES);
#if JP
        wr16(slide_step, (u16)-3);
#endif
    } else {
        inc8(bag_scroll);
#if JP
        wr8(slide_first_entry, 3);
#endif
        wr16(second_hand_shift, ROW_LINES);
#if JP
        wr16(slide_step, 3);
#endif
    }
    wr8(scroll_bar_position, rd8(bag_scroll));
    MenuItemListDrawRow(NEW_LINE);
    (void)MenuQueueTransfer(SEND_LAYER_1);
    (void)MenuCursorSound(0);
    if (!(rd8(repeat_afresh) & 0x80)) {
        glide();
    }
    wr8(second_hand_shift, 0);
    wr8(transfer_queue_bytes, 0);
    MenuItemListShow();
    wr16(line_table_source, 0x9710);
    set8(line_table_marks, 0x80);
    MenuItemListShiftRows();
    wr16(slide_step, 0);
}

/*
 * @routine C2:AD01 MenuItemListShiftRows
 * WHAT IT DOES: Moves the rows of the list in work RAM by one, after it has glided.
 * HOW: Going down all rows move up by one. Going up they move down, and the row that came in is copied to the
 * top.
 * WAITS: no.
 * Entry: the glide's step, whose sign says which way. Exit: nothing.
 */
void MenuItemListShiftRows(void)
{
    if (!(rd16(fade_frames) & 0x8000)) {
        move_up(AT(WORK_RAM, 0x2F00), AT(WORK_RAM, 0x2F80), 0x0500);
        return;
    }
    move_down(AT(WORK_RAM, 0x33FF), AT(WORK_RAM, 0x337F), 0x0480);
    move_up(AT(WORK_RAM, 0x2F00), AT(WORK_RAM, 0x3400), 0x0080);
}

/*
 * @routine C2:AD2E MenuItemListHelp
 * WHAT IT DOES: Starts the help text for the item under the cursor.
 * HOW: The place in the bag is kept at $0D26, item and count at $04C9 and $04CA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListHelp(void)
{
    u16 place = cursor_place();
    u8 item;

    wr16(place_in_record_or_bag, place);
    wr8(item_count_shown, rd8(bag_counts + place));
    item = rd8(bag_items + place);
    wr8(item_chosen, item);
    (void)MenuHelpShow(item);
}

/*
 * @routine C2:AE20 MenuItemListRedrawRow
 * WHAT IT DOES: Writes the row with the cursor's place again, after its count has changed.
 * HOW: The cursor's word is put by, for on the screen for using an item it stands elsewhere; the row
 * comes from the place kept for the list.
 * WAITS: no.
 * Entry: nothing. Exit: the cursor's word; only its high byte counts, and only for a call it is handed on to.
 */
u16 MenuItemListRedrawRow(void)
{
    u16 kept = rd16(menu_cursor);
    u8 place = rd8(bag_cursor);

    wr8(menu_cursor, place);
    MenuItemListDrawRow((u16)((place / ROW_STEP & VER(0x0F, 0x7F)) * LINE_BYTES + FIRST_LINE));
    (void)MenuQueueTransfer(SEND_LAYER_1);
    wr16(menu_cursor, kept);
    return kept;
}

/*
 * @routine C2:AE43 MenuItemListDraw
 * WHAT IT DOES: Writes the ten rows of the bag that are on the screen.
 * HOW: The cursor's word is used to count and gets its value back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemListDraw(void)
{
    u16 kept = rd16(menu_cursor);
    u16 at = FIRST_LINE;

    wr16(menu_cursor, 0);
    do {
        MenuItemListDrawRow(at);
        at += LINE_BYTES;
        inc16(menu_cursor);
#if JP
        inc16(menu_cursor);
#endif
    } while (rd16(menu_cursor) < PLACES_SHOWN);
    wr16(menu_cursor, kept);
}

/*
 * @routine C2:AE65 MenuItemListDrawRow
 * WHAT IT DOES: Writes one row of the list: one item, in the Japanese version two side by side.
 * HOW: The place in the bag is the first row shown and the row at $54. The second item stands two tiles
 * behind the first.
 * WAITS: no.
 * Entry: where in the tile map. Exit: nothing.
 */
void MenuItemListDrawRow(u16 at)
{
    u8 top = (u8)(rd8(bag_scroll) * ROW_STEP);
    u8 place = (u8)(top + rd8(menu_cursor));

#if JP
    place &= 0xFE;
    at = (u16)(MenuItemListDrawPlace(at, place) + 4);
    (void)MenuItemListDrawPlace(at, (u16)(place + 1));
#else
    (void)MenuItemListDrawPlace(at, place);
#endif
}

/*
 * @routine C2:AE75 MenuItemListDrawPlace
 * WHAT IT DOES: Writes the item at one place of the bag.
 * HOW: Item and count are laid out for the text. What can be used in the menu is written in another palette.
 * WAITS: no.
 * Entry: where in the tile map; the place in the bag. Exit: the place in the tile map behind it.
 */
u16 MenuItemListDrawPlace(u16 at, u16 place)
{
    enum { OTHER_PALETTE = 0x08 };
    u8 item;

    wr8(text_values + 1, rd8(bag_counts + place));
    item = rd8(bag_items + place);
    wr8(text_values, item);
    if (rd8(item_or_tech_flags + item) & USABLE_IN_MENU) {
        set8(letter_attributes, OTHER_PALETTE);
    }
    return MenuItemListWrite(at);
}

/*
 * @routine C2:B04B MenuItemListWrite
 * WHAT IT DOES: Writes an item's name and its count, and in the American version what kind of thing it is.
 * HOW: The name lies in bank $CC, a sign and the count follow. The American version clears nine tiles behind
 * them and writes the kind's word there, from a table of texts in bank $FF. An empty place gets blanks.
 * WAITS: no.
 * Entry: where in the tile map; the item at $0D4D, the count at $0D4E. Exit: the place behind it.
 */
u16 MenuItemListWrite(u16 at)
{
    enum {
        NAME = VER(0xCC0B, 0xCC09), COUNT = 0x7E11, TIMES_SIGN = 0x002D,
        BLANKS = 0x9B76, BLANK_ROW = VER(0x7E18, 0x7E0C)
    };
    u8 item = rd8(text_values);
    u16 name;

    if (item == 0) {
        return MenuTextWrite(BLANK_ROW, at, BLANKS).x;
    }
    name = rd16(item_names + (u16)(item << 1));
    at = MenuTextWrite(NAME, at, name).x;
    wr16(menu_work + at, (rd16(text_tile) & 0xFF00) | TIMES_SIGN);
    at += 2;
    at = MenuNumberWrite(COUNT, at, PTR(text_values + 1)).x;
#if !JP
    {
        enum { KIND = 0xFF09 };
        u16 kind;

        at += 2;
        wr16(menu_work + at, 0);
        move_up(AT(WORK_RAM, at + 2), AT(WORK_RAM, at), 16);
        kind = rd16(text_values) & 0x00FF;
        at = MenuTextWrite(KIND, at, rd16(item_kind_words + (u16)(kind << 1))).x;
    }
#endif
    return at;
}
