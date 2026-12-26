/* Tasks that keep a second pointing hand or a scroll bar on the screen beside what the screens do. */
#include "ct.h"

enum {
    HAND_TASK = 0x30, BAR_TASK = 0x20,      /* the slots these tasks have */
    HAND_TILE = 0x3020,
    BLINK = 0xFC,                           /* all but the count of four frames */
    ROWS_SHOWN = VER(10, 20)                /* places of the bag on the screen: ten lines */
};

/*
 * @routine C2:89E4 MenuStartBagHand
 * WHAT IT DOES: Leaves a blinking hand at the first of two things to be exchanged in the bag.
 * HOW: Starts the task below, with no extra shift.
 * WAITS: no.
 * Entry: the row and the list's scroll at $0D9C. Exit: nothing.
 */
void MenuStartBagHand(void)
{
    wr16(second_hand_shift, 0);
    MenuTaskStart(at_MenuBagHandTask, HAND_TASK);
}

/*
 * @routine C2:89F2 MenuBagHandTask
 * WHAT IT DOES: The task that keeps the hand at the first thing.
 * HOW: Draws it, once a frame.
 * WAITS: one frame each time round.
 * Entry: nothing. Exit: it does not come back; the bag's screen stops it.
 */
void MenuBagHandTask(void)
{
    for (;;) {
        MenuDrawBagHand();
        (void)MenuTaskPause_x16();
    }
}

/*
 * @routine C2:89FA MenuDrawBagHand
 * WHAT IT DOES: Draws the hand at the first thing, if its row is on the screen.
 * HOW: It is there only in every other four frames. The row is the one it was chosen at, moved by what the
 * list has scrolled since; its place on the screen comes from the table for the hand, moved by the rest of a
 * scroll.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawBagHand(void)
{
    u8 row, left, top;
    u16 at;

    if (!MenuBlink()) {
        return;
    }
    row = rd8(second_hand_scroll);
    row = (u8)(row - rd8(bag_scroll));
#if JP
    row = (u8)(row << 1);
#endif
    row = (u8)(row + rd8(second_hand_row));
    if (row >= ROWS_SHOWN) {
        return;
    }
    at = MenuCursorEntry_x16(row);
    left = rd8(cursor_place_column + at);
    wr8(sprite_table + 116, (u8)(left + 2));
    top = (u8)(rd8(cursor_place_line + at) - 1);
    wr8(sprite_table + 117, (u8)(top + rd8(second_hand_shift)));
    wr16(sprite_table + 118, 0x2020);
}

/*
 * @routine C2:8A31 MenuStartOrderHand
 * WHAT IT DOES: Leaves a blinking hand at the first of two characters who are to change places.
 * HOW: Keeps the look of the hand's sprite and starts the task below.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStartOrderHand(void)
{
    wr16(second_hand_look, rd16(sprite_table + 114));
    MenuTaskStart(at_MenuOrderHandTask, HAND_TASK);
}

/* The place of a row of the characters who wait, moved with their list. False if it is off the screen. */
static bool scrolled_top(u8 *top)
{
    enum { ROW_LINES = 0x30, LAST_LINE = 0xF0 };
    bool below, carry = false;
    u8 rows, product;

    wr8(WRMPYA, ROW_LINES);
    rows = rd8(second_hand_list_scroll);
    below = true;
    rows = sub8(rows, rd8(order_list_scroll), &below);
    wr8(WRMPYB, rows);
    product = rd8(RDMPYL);
    *top = add8(*top, product, &carry);
    if (below) {
        if (carry) {
            return false;
        }
    } else if (!carry && *top < LAST_LINE) {
        return false;
    }
    *top = (u8)(*top + rd8(second_hand_shift));
    return true;
}

/*
 * @routine C2:8A45 MenuOrderHandTask
 * WHAT IT DOES: The task that keeps the hand at the first character.
 * HOW: It is drawn in every other four frames, where the table for the hand has the row. The first three rows
 * stand still. The others move with their list: 48 lines for each row it has scrolled, and the rest of a
 * scroll; if that is off the screen the hand is not drawn.
 * WAITS: one frame each time round.
 * Entry: nothing. Exit: it does not come back; the screen stops it.
 */
void MenuOrderHandTask(void)
{
    enum { FIXED_ROWS = 3 };

    for (;;) {
        if (!MenuBlink()) {
            u16 place = MenuHandPlace(rd8(second_hand_row));
            u8 top = HI(place);

            wr8(sprite_table + 116, LO(place));
            if (rd8(second_hand_row) < FIXED_ROWS || scrolled_top(&top)) {
                wr8(sprite_table + 117, top);
                wr16(sprite_table + 118, rd16(second_hand_look));
            }
        }
        (void)MenuTaskPause_x16();
    }
}

/*
 * @routine C2:8A96 MenuUnusedReturn
 * WHAT IT DOES: Nothing: two instructions nothing goes to.
 * HOW: It would take the flags off the stack and return. Entered by a call it would return to a wrong place.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuUnusedReturn(void)
{
}

/*
 * @routine C2:8A98 MenuStartShopHand
 * WHAT IT DOES: Leaves a blinking hand at the shop's choice.
 * HOW: Keeps the look of the hand's sprite, has it blink every four frames and starts the task below.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStartShopHand(void)
{
    wr16(second_hand_speed, BLINK);
    wr16(second_hand_look, rd16(sprite_table + 114));
    MenuTaskStart(at_MenuShopHandTask, HAND_TASK);
}

/*
 * @routine C2:8AB2 MenuShopHandTask
 * WHAT IT DOES: The task that keeps the hand at the shop's choice.
 * HOW: Draws it, once a frame.
 * WAITS: one frame each time round.
 * Entry: nothing. Exit: it does not come back; the shop stops it.
 */
void MenuShopHandTask(void)
{
    for (;;) {
        MenuDrawShopHand();
        (void)MenuTaskPause_x16();
    }
}

/*
 * @routine C2:8ABA MenuDrawShopHand
 * WHAT IT DOES: Draws the hand at the row in $0D9C.
 * HOW: Only while the blinking shows it. $0DA6 says which bits of the count are cleared, so how fast it
 * blinks.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawShopHand(void)
{
    if (MenuBlinkAtSpeed()) {
        return;
    }
    wr16(sprite_table + 116, MenuHandPlace(rd8(second_hand_row)));
    wr16(sprite_table + 118, rd16(second_hand_look));
}

/*
 * @routine C2:8AD5 MenuStartAllHands
 * WHAT IT DOES: Shows a hand at every character, for something that works on the whole party.
 * HOW: Starts the task below with three counts a frame apart, so that the hands blink one after the other.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStartAllHands(void)
{
    MenuTaskStart(at_MenuAllHandsTask, HAND_TASK);
    wr16(second_hand_clocks, 0x0103);
    wr8(second_hand_clocks + 2, 2);
    wr8(second_hand_blink, 2);
}

/*
 * @routine C2:8AF5 MenuAllHandsTask
 * WHAT IT DOES: The task that keeps a hand at every character.
 * HOW: Draws them, once a frame.
 * WAITS: one frame each time round.
 * Entry: nothing. Exit: it does not come back; the screen stops it.
 */
void MenuAllHandsTask(void)
{
    for (;;) {
        MenuDrawAllHands();
        (void)MenuTaskPause_x16();
    }
}

/*
 * @routine C2:8AFD MenuDrawAllHands
 * WHAT IT DOES: Draws a blinking hand at each character of the active party.
 * HOW: Each of the three has a count of its own; when it runs over, the hand's bit at $0DA0 changes. Those
 * whose bit is 0 get the place of their row, beginning with the one at $0D9C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawAllHands(void)
{
    static const u32 counts[3] = { second_hand_clocks, second_hand_clocks + 1, second_hand_clocks + 2 };
    u8 turned = 0;
    u16 sprite;
    int i;

    wr16(sprite_table + 118, HAND_TILE);
    wr16(sprite_table + 122, HAND_TILE);
    wr16(sprite_table + 126, HAND_TILE);
    wr8(cursor_hidden, LO(HAND_TILE));
    for (i = 0; i < 3; i++) {
        clear8(counts[i], BLINK);
    }
    for (i = 0; i < 3; i++) {
        if (dec8(counts[i]) & 0x80) {
            turned |= (u8)(1 << i);
        }
    }
    wr8(second_hand_blink, rd8(second_hand_blink) ^ turned);

    wr8(menu_work + 4, rd8(second_hand_row));
    wr16(menu_work, rd16(second_hand_blink) & 0x00FF);
    wr16(menu_work + 2, rd16(party_count) & 0x00FF);
    sprite = rd16(menu_zero);
    do {
        u16 hidden = rd16(menu_work);

        wr16(menu_work, hidden >> 1);
        if (!(hidden & 1)) {
            wr16(sprite_table + 116 + sprite, MenuHandPlace_a16(LO(rd16(menu_work + 4))));
        }
        sprite += 4;
        inc16(menu_work + 4);
    } while (dec16(menu_work + 2) != 0);
}

/*
 * @routine C2:8B69 MenuBlinkAtSpeed
 * WHAT IT DOES: Tells whether something that blinks is to be hidden now, at a speed the screen chooses.
 * HOW: The count is cut by the mask at $0DA6.
 * WAITS: no.
 * Entry: nothing. Exit: true if it is hidden.
 */
bool MenuBlinkAtSpeed(void)
{
    return MenuBlinkCount(rd8(second_hand_speed));
}

/*
 * @routine C2:8B6E MenuBlink
 * WHAT IT DOES: Tells whether something that blinks every four frames is to be hidden now.
 * HOW: The count is cut to 0 to 3.
 * WAITS: no.
 * Entry: nothing. Exit: the blinking's state.
 */
bool MenuBlink(void)
{
    return MenuBlinkCount(BLINK);
}

/*
 * @routine C2:8B70 MenuBlinkCount
 * WHAT IT DOES: Counts for the blinking of the second hand.
 * HOW: The count loses the bits of the mask and goes down by one; when it runs below 0 the state at $0DA0
 * turns.
 * WAITS: no.
 * Entry: mask, the bits to clear. Exit: the state, bit 0 of $0DA0.
 */
bool MenuBlinkCount(u8 mask)
{
    clear8(second_hand_clocks, mask);
    if (dec8(second_hand_clocks) & 0x80) {
        wr8(second_hand_blink, rd8(second_hand_blink) ^ 0x01);
    }
    return rd8(second_hand_blink) & 0x01;
}

/*
 * @routine C2:8B85 MenuHandPlace
 * WHAT IT DOES: Tells where the second hand stands for a row.
 * HOW: The place in the table for the hand at $9380, two dots to the right and one line up. Entered with a
 * wide accumulator it takes the word as it stands and adds 2 to it, so the line is not moved up there.
 * WAITS: no.
 * Entry: row. Exit: the column in the low byte, the line in the high one.
 */
u16 MenuHandPlace(u8 row)
{
    u16 at = MenuCursorEntry_x16(row);
    u8 top = (u8)(rd8(cursor_place_line + at) - 1);
    u8 left = (u8)(rd8(cursor_place_column + at) + 2);

    return W(top, left);
}

u16 MenuHandPlace_a16(u8 row)
{
    u16 at = MenuCursorEntry_x16(row);

    (void)rd16(cursor_place_line + at);
    return (u16)(rd16(cursor_place_column + at) + 2);
}

/*
 * @routine C2:8B93 MenuStartScrollBar
 * WHAT IT DOES: Starts the mark that shows how far a long list has been scrolled.
 * HOW: Starts the task below and lets it draw.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStartScrollBar(void)
{
    wr8(scroll_bar_off, 0);
    MenuTaskStart(at_MenuScrollBarTask, BAR_TASK);
}

/*
 * @routine C2:8BA6 MenuTimesFour
 * WHAT IT DOES: Multiplies a number by four.
 * HOW: With the multiplier.
 * WAITS: no.
 * Entry: the number. Exit: the low byte of the product.
 */
u8 MenuTimesFour(u8 number)
{
    wr8(WRMPYA, number);
    wr8(WRMPYB, 4);
    return rd8(RDMPYL);
}

/* The places of the two arrows, one above and one below where the list stands. False if it cannot scroll. */
static bool place_arrows(void)
{
    bool carry = false;
    u8 column, high, top, at;

    wr8(WRMPYA, rd8(scroll_bar_position));
    wr8(WRMPYB, rd8(scroll_bar_step_fraction));
    column = rd8(scroll_bar_column);
    wr8(menu_work, column);
    wr8(menu_work + 2, column);
    high = rd8(RDMPYH);
    wr8(WRMPYB, rd8(scroll_bar_step));
    top = add8(high, rd8(scroll_bar_line), &carry);
    top = add8(top, rd8(RDMPYL), &carry);
    wr8(menu_work + 1, top);
    top = add8(top, 8, &carry);
    wr8(menu_work + 3, top);

    if (rd8(scroll_bar_end) == 0) {
        return false;
    }
    at = rd8(scroll_bar_position);
    if (at != 0) {
        wr16(sprite_table + 120, rd16(menu_work));
    }
    if (at < rd8(scroll_bar_end)) {
        wr16(sprite_table + 124, rd16(menu_work + 2));
    }
    return true;
}

/*
 * @routine C2:8BB8 MenuScrollBarTask
 * WHAT IT DOES: The task that shows with two blinking arrows how far a list has been scrolled and which way
 * it goes on.
 * HOW: Eight frames shown, eight frames not. The line is the list's position times the step at $0D98 (in
 * lines and 256ths) from the first line at $0D93; the lower arrow stands eight lines further down, one more
 * if the sum ran over. The upper is drawn only if something lies above, the lower only if something lies
 * below.
 * WAITS: one frame each time round.
 * Entry: nothing. Exit: it does not come back; the screens stop it.
 */
void MenuScrollBarTask(void)
{
    enum { UP = 0x3022, DOWN = 0xB022 };

    for (;;) {
        bool shown, looks = true;

        clear8(scroll_bar_clock, 0xF8);
        if (dec8(scroll_bar_clock) & 0x80) {
            wr8(scroll_bar_shown, rd8(scroll_bar_shown) ^ 0x01);
        }
        shown = rd8(scroll_bar_shown) & 0x01;
        if (shown) {
            looks = rd8(scroll_bar_off) == 0 && place_arrows();
        }
        if (looks) {
            wr16(sprite_table + 122, UP);
            wr16(sprite_table + 126, DOWN);
        }
        (void)MenuTaskPause_x16();
    }
}
