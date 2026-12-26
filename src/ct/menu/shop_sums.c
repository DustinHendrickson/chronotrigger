/* The shop's sums with money: how many can be bought, what several cost, and the purse with its limit. */
#include "ct.h"

enum {
    MOST_MONEY_LOW = 0x967F,    /* 9999999, the most the purse holds */
    MOST_MONEY_HIGH = 0x98
};

/* Shifts a word in memory left by one, the carry coming in and going out. */
static void rotate_left(u32 at, bool *carry)
{
    u16 value = rd16(at);

    wr16(at, (u16)(value << 1 | *carry));
    *carry = value >> 15;
}

/* Begins with one piece: the count, and the price as the price of one and as the sum. */
static void one_piece(void)
{
    wr8(pieces_chosen, 1);
    wr8(trade_sum + 2, 0);
}

static void set_price(u16 price)
{
    wr16(trade_sum, price);
    wr16(piece_price, price);
    wr16(menu_work + 4, price);
}

/*
 * @routine C2:FCB2 ShopBuyMost
 * WHAT IT DOES: Gets ready to choose how many pieces to buy, and works out how many the money is enough for.
 * HOW: Takes the item's price from the shop's table and divides the money by it.
 * WAITS: no.
 * Entry: the item's number. Exit: one piece is chosen; price and sum are set; the quotient is in work RAM.
 */
void ShopBuyMost(void)
{
    u16 item;

    one_piece();
    item = rd8(item_chosen);
    set_price(rd16(shop_prices_or_name_lines + item * 2));
    wr16(menu_work, rd16(party_money));
    wr8(menu_work + 2, rd8(party_money + 2));
    ShopDivide();
}

/*
 * @routine C2:FCE1 ShopSellMost
 * WHAT IT DOES: Gets ready to choose how many pieces to sell, and works out how many the purse has room for.
 * HOW: The shop pays half the item's value, rounded up. What is missing to 9999999 is divided by that. With
 * more than that in the purse nothing is divided and the old quotient stays.
 * WAITS: no.
 * Entry: the item's number. Exit: one piece is chosen; price and sum are set; the quotient is in work RAM.
 */
void ShopSellMost(void)
{
    u16 item;
    u16 value;
    bool carry;

    one_piece();
    item = rd8(item_chosen);
    value = rd16(item_values + item * 2);
    carry = value & 1;
    set_price(add16(value >> 1, rd16(menu_zero), &carry));
    wr16(menu_work, 0);
    carry = true;
    wr16(menu_work, sub16(MOST_MONEY_LOW, rd16(party_money), &carry));
    wr8(menu_work + 2, sub8(MOST_MONEY_HIGH, rd8(party_money + 2), &carry));
    if (carry) {
        ShopDivide();
    }
}

/*
 * @routine C2:FD1D ShopDivide
 * WHAT IT DOES: Divides an amount of money by a price.
 * HOW: Bit by bit, 24 times: the amount moves up into the rest, the price is taken off when it fits, and each
 * result bit comes in from below. The byte under the amount is moved along with it; what was in it does not
 * matter for the quotient's upper three bytes.
 * WAITS: no.
 * Entry: the amount (24 bits) and the price (16 bits) in the first work bytes. Exit: the quotient where the
 * amount was copied to, the rest behind it.
 */
void ShopDivide(void)
{
    int bit;
    bool carry = false;

    wr16(shop_quotient + 1, rd16(menu_work));
    wr16(shop_quotient + 3, rd16(menu_work + 2));
    wr16(shop_division_rest, 0);
    wr16(shop_division_rest + 2, 0);
    rotate_left(shop_quotient, &carry);
    rotate_left(shop_quotient + 2, &carry);
    for (bit = 0; bit < 24; bit++) {
        bool fits = true;

        rotate_left(shop_division_rest, &carry);
        rotate_left(shop_division_rest + 2, &carry);
        if (rd16(shop_division_rest + 2) == 0) {
            u16 rest = rd16(shop_division_rest);

            fits = rest >= rd16(menu_work + 4);
        }
        carry = fits;
        if (fits) {
            u16 rest = rd16(shop_division_rest);

            wr16(shop_division_rest, sub16(rest, rd16(menu_work + 4), &carry));
            wr16(shop_division_rest + 2, sub16(rd16(shop_division_rest + 2), 0, &carry));
        }
        rotate_left(shop_quotient, &carry);
        rotate_left(shop_quotient + 2, &carry);
    }
}

/*
 * @routine C2:FD58 ShopMultiplyWord
 * WHAT IT DOES: Multiplies a number of several bytes by a word.
 * HOW: By the low byte first, then by the high byte, whose products are added one place further up.
 * WAITS: no.
 * Entry: the word in the first two work bytes, the number behind them with its length in bytes before it.
 * Exit: the product, up to four bytes.
 */
void ShopMultiplyWord(void)
{
    ShopMultiplyByte();
    wr8(WRMPYA, rd8(menu_work + 1));
    ShopMultiplyAdd(1);
}

/*
 * @routine C2:FD68 ShopMultiplyByte
 * WHAT IT DOES: Multiplies a number of several bytes by a byte.
 * HOW: Clears the product and goes on into the adding up.
 * WAITS: no.
 * Entry: the byte, the number's length and the number in the first work bytes. Exit: the product.
 */
void ShopMultiplyByte(void)
{
    u16 place = rd16(menu_zero);

    wr16(shop_product, 0);
    wr16(row_below_or_product_middle, 0);
    wr8(WRMPYA, rd8(menu_work));
    ShopMultiplyAdd(LO(place));
}

/*
 * @routine C2:FD79 ShopMultiplyAdd
 * WHAT IT DOES: Adds the products of a number's bytes with one byte to the result.
 * HOW: The hardware multiplies; each product of two bytes is added one place further up than the one before.
 * A carry out of such a sum is lost.
 * WAITS: no.
 * Entry: the place in the result to begin at; the hardware has the first factor; the number and its length.
 * Exit: the sum in the result.
 */
void ShopMultiplyAdd(u8 place)
{
    u8 i = rd8(menu_zero);

    do {
        u16 sum;

        wr8(WRMPYB, rd8(DP(menu_work + 4, i)));
        sum = rd16(shop_product + place);
        wr16(shop_product + place, (u16)(sum + rd16(RDMPYL)));
        place++;
        i++;
    } while (i != rd8(menu_work + 2));
}

/*
 * @routine C2:FD97 ShopMoneyAdd
 * WHAT IT DOES: Puts what the shop pays into the purse.
 * HOW: Adds the sum of the sale; past 24 bits the purse is made full. Then its limit is kept.
 * WAITS: no.
 * Entry: the sum of the sale. Exit: the purse holds at most 9999999.
 */
void ShopMoneyAdd(void)
{
    bool carry = false;
    u16 money = rd16(party_money);
    u8 high;

    wr16(party_money, add16(money, rd16(trade_sum), &carry));
    high = rd8(party_money + 2);
    wr8(party_money + 2, add8(high, rd8(trade_sum + 2), &carry));
    if (carry) {
        wr8(party_money + 2, MOST_MONEY_HIGH);
    }
    ShopMoneyLimit();
}

/*
 * @routine C2:FDBB ShopMoneyTake
 * WHAT IT DOES: Takes the sum of a purchase from the purse.
 * HOW: Below zero the high byte would be set to that of the greatest amount, which is no good answer: the
 * purse would be nearly full. The shop does not let it come to that.
 * WAITS: no.
 * Entry: the sum of the purchase. Exit: the purse.
 */
void ShopMoneyTake(void)
{
    bool carry = true;
    u16 money = rd16(party_money);
    u8 high;

    wr16(party_money, sub16(money, rd16(trade_sum), &carry));
    high = rd8(party_money + 2);
    wr8(party_money + 2, sub8(high, rd8(trade_sum + 2), &carry));
    if (!carry) {
        wr8(party_money + 2, MOST_MONEY_HIGH);
    }
    ShopMoneyLimit();
}

/*
 * @routine C2:FDDF ShopMoneyLimit
 * WHAT IT DOES: Keeps the purse at 9999999 at most.
 * HOW: Compares the high byte, then the low word, and writes the limit.
 * WAITS: no.
 * Entry: nothing. Exit: the purse holds at most 9999999.
 */
void ShopMoneyLimit(void)
{
    u8 high = rd8(party_money + 2);

    if (high < MOST_MONEY_HIGH) {
        return;
    }
    if (high == MOST_MONEY_HIGH && rd16(party_money) < MOST_MONEY_LOW) {
        return;
    }
    wr16(party_money, MOST_MONEY_LOW);
    wr8(party_money + 2, MOST_MONEY_HIGH);
}
