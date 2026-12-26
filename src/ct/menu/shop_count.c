/* How many of a ware: opening and closing that window, and counting up and down with the price that belongs
   to it. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and a window list (bank FF). */
enum {
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    SEND_LOWER_TEXT = VER(0xFBEA, 0xFCC9),
    SEND_BOTTOM_LINE = VER(0xFC3E, 0xFD1D),
    WINDOWS_COUNT = VER(0xC2DE, 0xC11D)
};
enum { STEP_OF_TEN = 10 };
/* The part of the bottom line that the ware's name is written over. */
enum { NAME_LINE_BYTES = VER(0x1E, 0x1C) };

/*
 * @routine C2:DA01 ShopCountMove
 * WHAT IT DOES: Changes how many are to be bought or sold when a direction is pressed.
 * HOW: Right and left by one, up and down by ten, through a table. The sum changes with it by a multiple of
 * the price for one.
 * WAITS: no.
 * Entry: the direction at $0D1E, the price for one at $1047. Exit: the number at $04CB, the sum at $1044.
 */
void ShopCountMove(void)
{
    enum { PRICE_BYTES = 3 };
    u8 direction, before;

    wr16(menu_work + 4, rd16(piece_price));
    wr16(menu_work + 6, 0);
    wr16(menu_work + 2, PRICE_BYTES);
    wr8(cursor_stays, 0xFF);
    direction = rd8(direction_number);
    if (direction & 0x80) {
        return;
    }
    wr8(member_before, rd8(pieces_chosen));
    ShopCountDirectionTable((u8)(direction << 1));
    ShopCountWrite();
    before = rd8(member_before);
    if (before != rd8(pieces_chosen)) {
        (void)MenuCursorSound(0);
    }
}

/*
 * @routine C2:DA3D ShopCountOneMore
 * WHAT IT DOES: One more, if the limit is not reached.
 * HOW: The limit is the first number that is too many.
 * WAITS: no.
 * Entry: the number at $04CB, the limit at $04CA. Exit: the number and the sum.
 */
void ShopCountOneMore(void)
{
    u8 number;

    wr8(menu_work, 1);
    number = (u8)(rd8(pieces_chosen) + 1);
    if (number >= rd8(item_count_shown)) {
        ShopCountStays();
        return;
    }
    wr8(pieces_chosen, number);
    ShopSumMore();
}

/*
 * @routine C2:DA4F ShopCountStays
 * WHAT IT DOES: Nothing: the number is at its limit and stays.
 * HOW: Only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopCountStays(void)
{
}

/*
 * @routine C2:DA50 ShopCountOneLess
 * WHAT IT DOES: One less, but never none.
 * HOW: The sum goes down by the price for one.
 * WAITS: no.
 * Entry: the number at $04CB. Exit: the number and the sum.
 */
void ShopCountOneLess(void)
{
    u8 number;

    wr8(menu_work, 1);
    number = (u8)(rd8(pieces_chosen) - 1);
    if (number == 0 || number >= rd8(item_count_shown)) {
        ShopCountStays();
        return;
    }
    wr8(pieces_chosen, number);
    ShopSumLess();
}

/*
 * @routine C2:DA64 ShopCountTenMore
 * WHAT IT DOES: Ten more, or as many as the limit still allows.
 * HOW: The step that is really made is what the price is multiplied by.
 * WAITS: no.
 * Entry: the number at $04CB, the limit at $04CA. Exit: the number and the sum.
 */
void ShopCountTenMore(void)
{
    u8 number;

    wr8(menu_work, STEP_OF_TEN);
    number = (u8)(STEP_OF_TEN + rd8(pieces_chosen));
    if (number >= rd8(item_count_shown)) {
        number = (u8)(rd8(item_count_shown) - 1);
        wr8(menu_work, (u8)(number - rd8(pieces_chosen)));
        number = (u8)(rd8(item_count_shown) - 1);
    }
    wr8(pieces_chosen, number);
    ShopSumMore();
}

/*
 * @routine C2:DA83 ShopCountTenLess
 * WHAT IT DOES: Ten less, or down to one.
 * HOW: A number that has gone below zero is seen by being above the limit.
 * WAITS: no.
 * Entry: the number at $04CB, the limit at $04CA. Exit: the number and the sum.
 */
void ShopCountTenLess(void)
{
    u8 number;

    wr8(menu_work, STEP_OF_TEN);
    number = (u8)(rd8(pieces_chosen) - STEP_OF_TEN);
    if (number == 0 || number >= rd8(item_count_shown)) {
        wr8(menu_work, (u8)(rd8(pieces_chosen) - 1));
        number = 1;
    }
    wr8(pieces_chosen, number);
    ShopSumLess();
}

/*
 * @routine C2:DA9F ShopSumLess
 * WHAT IT DOES: Takes a step's price off the sum.
 * HOW: Makes the price for one a negative number of three bytes and goes on into the adding.
 * WAITS: no.
 * Entry: the price for one at $04, the step at $00. Exit: the sum at $1044.
 */
void ShopSumLess(void)
{
    u16 price = (u16)-rd16(menu_work + 4);

    wr16(menu_work + 4, price);
    wr8(menu_work + 6, price != 0 ? 0xFF : 0);
    ShopSumMore();
}

/*
 * @routine C2:DAB1 ShopSumMore
 * WHAT IT DOES: Adds a step's price to the sum.
 * HOW: The price for one times the step, three bytes.
 * WAITS: no.
 * Entry: the price for one at $04, the step at $00. Exit: the sum at $1044.
 */
void ShopSumMore(void)
{
    bool carry = false;
    u16 sum;
    u8 top;

    ShopMultiplyByte();
    sum = rd16(trade_sum);
    wr16(trade_sum, add16(sum, rd16(shop_product), &carry));
    top = rd8(trade_sum + 2);
    wr8(trade_sum + 2, add8(top, rd8(row_below_or_product_middle), &carry));
}

/*
 * @routine C2:DF76 ShopCountOpen
 * WHAT IT DOES: Opens the window in which it is chosen how many.
 * HOW: The ware's name goes into it with the number and the sum; which window list is drawn last depends on
 * the class of the ware.
 * WAITS: no.
 * Entry: the ware at $04C9. Exit: nothing.
 */
void ShopCountOpen(void)
{
    enum { PLACE_COUNT = 0x0A, NAME_PLACE = 0x3BDE };

    wr8(text_values, rd8(item_strengths + rd8(item_chosen)));
    wr8(list_scroll_first, rd8(menu_cursor));
    wr8(menu_cursor, PLACE_COUNT);
    wr16(column_shifts_down + 24, 0x216F);
    move_up(column_shifts_down + 24 + 2, column_shifts_down + 24, NAME_LINE_BYTES);
    (void)MenuItemNameWrite(LO(rd16(item_chosen)), NAME_PLACE);
    ShopCountWrite();
    (void)MenuItemClass(LO(rd16(item_chosen)));
    (void)MenuCommandsRun(rd16(item_class_windows + (u16)(rd16(item_class) << 1)));
    (void)MenuQueueTransfer(SEND_BOTTOM_LINE);
}

/*
 * @routine C2:DFCF ShopCountClose
 * WHAT IT DOES: Closes the window in which it was chosen how many, and writes the money as it is now.
 * HOW: The cursor goes back to the ware, and the ware is shown anew in the next frame.
 * WAITS: no.
 * Entry: the cursor's place at $7F. Exit: nothing.
 */
void ShopCountClose(void)
{
    enum { SEVEN_FIGURES = 0x7E63, MONEY_PLACE = 0x3046 };

    wr8(menu_cursor, rd8(list_scroll_first));
    wr16(column_shifts_down + 24, 0);
    move_up(column_shifts_down + 24 + 2, column_shifts_down + 24, NAME_LINE_BYTES);
    wr16(member_before, 0xFFFF);
    (void)MenuNumberWrite(SEVEN_FIGURES, MONEY_PLACE, PTR(party_money));
    (void)MenuQueueTransfer(SEND_BOTTOM_LINE);
    (void)MenuQueueTransfer(SEND_TEXT);
}

/*
 * @routine C2:E001 ShopCountWrite
 * WHAT IT DOES: Writes how many are chosen and what they cost.
 * HOW: A window list has both numbers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopCountWrite(void)
{
    (void)MenuCommandsRun(WINDOWS_COUNT);
    (void)MenuQueueTransfer(SEND_LOWER_TEXT);
}

/*
 * @routine C2:E012 ShopNoExplanation
 * WHAT IT DOES: Empties the line that explains an item.
 * HOW: Shows the explanation of item 0. With 16-bit registers it does the same.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopNoExplanation(void)
{
    (void)MenuHelpShow(rd8(menu_zero));
}

void ShopNoExplanation_a16(void)
{
    (void)MenuHelpShow(rd16(menu_zero));
}
