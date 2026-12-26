/* The item window of the battle menu: the rows of the list and moving through them. */
#include "ct.h"

enum {
    ITEM_SIZE = 5,              /* number, kind of target, flags, how many, who may use it */
    ROW = 0x40, WHITE = 0x29, GREY = 0x2D, BLANK = 0xFF,
    LAST_SCROLL = 0xFA
};

/*
 * @routine C1:095D BattleGfxDrawItemList
 * WHAT IT DOES: Draws the three visible lines of the item window.
 * HOW: The window's text is cleared, then a line for every item from the one at the top on. A
 * line is two rows, for the marks above the letters. The Japanese version has two items a line.
 * WAITS: no.
 * Entry: the high byte of A; the item at the top has a place of its own. Exit: 0, and the carry,
 * always true.
 */
struct r_a16_c BattleGfxDrawItemList(u16 a)
{
    enum { LINES = 3 };
    u16 i, item, record;

    wr16(members_magic_points, W(HI(a), rd8(active_menu_member)));
    for (i = 0; i != 2 * LINES * ROW; i++) {
        wr8(command_window_map + 448 + i, 0);
    }
    wr8(gfx_work_1 + 1, 0);
    wr16(gfx_work_2, 0);
    item = rd16(gfx_work_1);
    wr16(gfx_work_3, item);
    record = (u16)(item << 2);
    record = (u16)(record + rd16(gfx_work_3));
    wr16(gfx_work_1, record);
    wr16(gfx_work_4, 0);
    do {
        BattleGfxDrawItemLine(0);
#if JP
        wr16(gfx_work_2, (u16)(rd16(gfx_work_2) + 0x1C));
        wr16(gfx_work_1, (u16)(rd16(gfx_work_1) + ITEM_SIZE));
        BattleGfxDrawItemLine(0);
#endif
        wr16(gfx_work_2, (u16)((rd16(gfx_work_4) + 1) << 7));
        wr16(gfx_work_1, (u16)(rd16(gfx_work_1) + ITEM_SIZE));
        inc8(gfx_work_4);
    } while (rd8(gfx_work_4) != LINES);
    return (struct r_a16_c){ 0, true };
}

/* Letters, each with the line's colour. The place wraps inside 64 KB; says where it ends. */
static u16 put_letters(u32 row, u16 at, u32 letters, u16 count)
{
    u16 i;

    for (i = 0; i != count; i++) {
        wr8(row + at, rd8(letters + i));
        at++;
        wr8(row + at, rd8(members_magic_points + 2));
        at++;
    }
    return at;
}

/* A character and the line's colour. */
static void put_cell(u32 to, u8 character)
{
    wr8(to, character);
    wr8(to + 1, rd8(members_magic_points + 2));
}

/*
 * @routine C1:09B0 BattleGfxDrawItemLine
 * WHAT IT DOES: Draws one item of the battle's item list: its name and how many there are.
 * HOW: Nothing for an empty place. The name comes from the table of item names (11 letters; 9 in
 * the Japanese version) and is split into letters and marks. It is grey if the item goes to
 * chosen members only and the active one is not among them, else white. The US version leaves out
 * the picture letter a name begins with, and writes the word "Item" at the line's right end.
 * WAITS: no.
 * Entry: the high byte of A; the item's record and the place on the screen have places of their
 * own. Exit: nothing.
 */
void BattleGfxDrawItemLine(u16 a)
{
    enum { NAME = VER(11, 9), SHOWN = VER(10, 9), MARKS = VER(11, 9) };
    u16 record = rd16(gfx_work_1);
    u16 item, at;
    u32 name;
    u8 colour = WHITE;
    bool carry;

    if (rd8(held_items + 3 + record) == 0) {
        return;
    }
    item = W(HI(a), rd8(held_items + record));
    if (LO(item) == 0) {
        return;
    }
    wr16(gfx_work_3, item);
#if JP
    carry = false;
    at = add16((u16)(item << 3), rd16(gfx_work_3), &carry);
#else
    at = (u16)(item << 2);
    wr16(gfx_work_11, at);
    carry = false;
    at = add16((u16)(at << 1), rd16(gfx_work_11), &carry);
    carry = true;
    at = sub16(at, rd16(gfx_work_3), &carry);         /* the carry it leaves skips the picture letter */
#endif
    name = AT(0xCC, add16(at, 0x0B5E, &carry));
    move_up(text_letters, name, NAME);
    wr8(text_letters + NAME, 0);
    BattleGfxSplitMarks();

    record = rd16(gfx_work_1);
    if (rd8(held_items + 2 + record) & 0x80) {
        u8 members = rd8(held_items + 4 + record);

        if ((members & rd8(member_bits + rd16(members_magic_points))) == 0) {
            colour = GREY;
        }
    }
    wr8(members_magic_points + 2, colour);

    at = put_letters(command_window_map + 518, rd16(gfx_work_2), text_letters, SHOWN);
    put_cell(VER(command_window_map + 520, command_window_map + 518) + at, 0x5F);
    put_letters(command_window_map + 454, rd16(gfx_work_2), text_marks, MARKS);

    wr16(number_to_print, rd8(held_items + 3 + rd16(gfx_work_1)));
    BattleGfxTwoDigits();
    BattleGfxBlankZeros();
    at = rd16(gfx_work_2);
    put_cell(VER(command_window_map + 542, command_window_map + 538) + at, rd8(printed_digits + 2));
    put_cell(VER(command_window_map + 544, command_window_map + 540) + at, rd8(printed_digits + 3));
#if !JP
    put_cell(command_window_map + 556 + at, 0xA8);
    put_cell(command_window_map + 558 + at, 0xCD);
    put_cell(command_window_map + 560 + at, 0xBE);
    put_cell(command_window_map + 562 + at, 0xC6);
#endif
}

/*
 * @routine C1:17A1 BattleGfxItemListUp
 * WHAT IT DOES: Moves the item list one line up.
 * HOW: Not when the first item is at the top; the list is drawn again all the same. The second
 * branch on zero there can never be taken. The Japanese version moves by two items.
 * WAITS: no.
 * Entry: the high byte of A, and the carry. Exit: the high byte and the carry of the drawing.
 */
struct r_a16_c BattleGfxItemListUp(u16 a, bool c)
{
    u8 top = rd8(item_list_top);

    (void)c;
    if (top != 0) {
        top = (u8)(rd8(item_list_top) - VER(1, 2));
        wr8(item_list_top, top);
    }
    wr8(gfx_work_1, top);
    return BattleGfxItemListRedrawUp(a);
}

/*
 * @routine C1:17B3 BattleGfxItemListRedrawUp
 * WHAT IT DOES: Draws the item list anew after a move up.
 * HOW: Draws it, and runs on into the routine that asks for the hand and the frame anew.
 * WAITS: no.
 * Entry: the high byte of A; the item at the top has a place of its own. Exit: the high byte and
 * the carry of the drawing.
 */
struct r_a16_c BattleGfxItemListRedrawUp(u16 a)
{
    struct r_a16_c drawn = BattleGfxDrawItemList(a);

    BattleGfxItemListForgetUp();
    return drawn;
}

/* Forgets where the hand and the list were, so that both are drawn anew. */
static void forget_item_hand(void)
{
    wr8(drawn_item_hand, 0xFF);
    wr8(drawn_item_row, 0xFF);
}

/*
 * @routine C1:17B6 BattleGfxItemListForgetUp
 * WHAT IT DOES: Has the item window's hand and arrows drawn anew.
 * HOW: Sets the line and the scroll that were drawn last to $FF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxItemListForgetUp(void)
{
    forget_item_hand();
}

/*
 * @routine C1:17BF BattleGfxItemListDown
 * WHAT IT DOES: Moves the item list one line down.
 * HOW: Not when item 250 or a later one is at the top. The Japanese version moves by two items.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the high byte and the carry of the drawing, or, if there was
 * nothing to do, the high byte as it came and true.
 */
struct r_a16_c BattleGfxItemListDown(u16 a)
{
    u8 top;

    if (rd8(item_list_top) >= LAST_SCROLL) {
        BattleGfxItemListForgetDown();
        return (struct r_a16_c){ a, true };
    }
    top = (u8)(rd8(item_list_top) + VER(1, 2));
    wr8(item_list_top, top);
    wr8(gfx_work_1, top);
    return BattleGfxItemListRedrawDown(a);
}

/*
 * @routine C1:17D1 BattleGfxItemListRedrawDown
 * WHAT IT DOES: Draws the item list anew after a move down.
 * HOW: Draws it, and runs on into the routine that asks for the hand and the frame anew.
 * WAITS: no.
 * Entry: the high byte of A; the item at the top has a place of its own. Exit: the high byte and
 * the carry of the drawing.
 */
struct r_a16_c BattleGfxItemListRedrawDown(u16 a)
{
    struct r_a16_c drawn = BattleGfxDrawItemList(a);

    BattleGfxItemListForgetDown();
    return drawn;
}

/*
 * @routine C1:17D4 BattleGfxItemListForgetDown
 * WHAT IT DOES: Has the item window's hand and arrows drawn anew. The same as for a move up.
 * HOW: Sets the line and the scroll that were drawn last to $FF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxItemListForgetDown(void)
{
    forget_item_hand();
}
