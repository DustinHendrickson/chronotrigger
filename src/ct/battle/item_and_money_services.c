/* Services for the rest of the game: items in the bag, and the party's money. */
#include "ct.h"

enum { BAG = 0x100, MOST_OF_AN_ITEM = 0x63, FAILED = 0x00, DONE = 0xFF };

/*
 * @routine C1:CFC2 BattleItemMoneyService
 * WHAT IT DOES: Carries out one of six services with items or money, for the field and events.
 * HOW: The number picks the routine: 0 is an item in the bag, 1 add one, 2 take one away, 3 is there enough
 * money, 4 add money, 5 pay. Bank, direct page and register widths of the caller are kept.
 * WAITS: no.
 * Entry: a the service, y the item or the amount. Exit: a the routine's answer.
 */
u8 BattleItemMoneyService(u8 a, u16 y)
{
    return BattleItemMoneyTask((u16)(a << 1), y);
}

/*
 * @routine C1:CFE9 BattleHasItem
 * WHAT IT DOES: Tells whether an item is in the bag.
 * HOW: Looks through all 256 places.
 * WAITS: no.
 * Entry: y the item. Exit: a the item, or 0 if it is not there or y was 0.
 */
u8 BattleHasItem(u16 y)
{
    u16 i;
    u8 item;

    wr16(service_argument, y);
    if (y != 0) {
        for (i = 0; i < BAG; i++) {
            item = rd8(bag_items + i);
            if (item == rd8(service_argument)) {
                return item;
            }
        }
    }
    return FAILED;
}

/*
 * @routine C1:D005 BattleAddItem
 * WHAT IT DOES: Puts one of an item into the bag.
 * HOW: The first empty place is noted while the bag is looked through. An item that is there counts one more,
 * up to 99; a new one goes into the empty place. In a full bag a new one would overwrite the first place.
 * WAITS: no.
 * Entry: y the item. Exit: a how many there are now, or 0 if none was added.
 */
u8 BattleAddItem(u16 y)
{
    u16 i;
    u8 item, count;

    wr16(service_argument, y);
    if (y == 0) {
        return FAILED;
    }
    wr16(service_place_or_rest, 0);
    wr8(service_place_found, 0);
    for (i = 0; i < BAG; i++) {
        if (rd8(bag_items + i) == 0 && rd8(service_place_found) == 0) {
            wr16(service_place_or_rest, i);
            inc8(service_place_found);
        }
        item = rd8(bag_items + i);
        if (item == rd8(service_argument)) {
            count = rd8(bag_counts + i);
            if (count >= MOST_OF_AN_ITEM) {
                return FAILED;
            }
            count++;
            wr8(bag_counts + i, count);
            return count;
        }
    }
    i = rd16(service_place_or_rest);
    wr8(bag_items + i, rd8(service_argument));
    return inc8(bag_counts + i);
}

/*
 * @routine C1:D056 BattleTakeItem
 * WHAT IT DOES: Takes one of an item out of the bag.
 * HOW: With the last one gone the place is emptied.
 * WAITS: no.
 * Entry: y the item. Exit: a how many are left, 255 if that was the last, 0 if there was none.
 */
u8 BattleTakeItem(u16 y)
{
    u16 i;
    u8 item, count;

    wr16(service_argument, y);
    if (y == 0) {
        return FAILED;
    }
    for (i = 0; i < BAG; i++) {
        item = rd8(bag_items + i);
        if (item == rd8(service_argument)) {
            count = rd8(bag_counts + i);
            if (count == 0) {
                return FAILED;
            }
            count--;
            wr8(bag_counts + i, count);
            if (count != 0) {
                return count;
            }
            wr8(bag_items + i, 0);
            return DONE;
        }
    }
    return FAILED;
}

/*
 * @routine C1:D086 BattleCanPay
 * WHAT IT DOES: Tells whether the party has an amount of money.
 * HOW: Enough if the lower 16 bits of the money hold it, or if there is anything above them.
 * WAITS: no.
 * Entry: y the amount. Exit: a 255 for yes, 0 for no.
 */
u8 BattleCanPay(u16 y)
{
    u16 money;

    wr16(service_argument, y);
    if (y == 0) {
        return DONE;
    }
    money = rd16(party_money);
    if (money >= rd16(service_argument)) {
        return DONE;
    }
    return rd8(party_money + 2) != 0 ? DONE : FAILED;
}

/*
 * @routine C1:D0A2 BattleAddMoney
 * WHAT IT DOES: Adds an amount to the party's money, up to 9,999,999.
 * HOW: A sum of 24 bits. If it goes over the limit it is set to that and the answer is 0.
 * WAITS: no.
 * Entry: y the amount. Exit: a 255, or 0 if the limit was reached.
 */
u8 BattleAddMoney(u16 y)
{
    enum { LIMIT_HIGH = 0x98, LIMIT_LOW = 0x9680 };
    u16 money;
    bool c = false;

    wr16(service_argument, y);
    if (y == 0) {
        return DONE;
    }
    money = rd16(party_money);
    money = add16(money, rd16(service_argument), &c);
    wr16(party_money, money);
    if (c) {
        inc8(party_money + 2);
    }
    if (rd8(party_money + 2) < LIMIT_HIGH) {
        return DONE;
    }
    wr8(party_money + 2, LIMIT_HIGH);
    if (rd16(party_money) < LIMIT_LOW) {
        return DONE;
    }
    wr16(party_money, LIMIT_LOW - 1);
    return FAILED;
}

/*
 * @routine C1:D0ED BattlePay
 * WHAT IT DOES: Takes an amount from the party's money if there is enough.
 * HOW: The difference is kept aside; if it had to borrow and nothing is above the lower 16 bits, the money
 * stays.
 * WAITS: no.
 * Entry: y the amount. Exit: a 255 if paid, 0 if not.
 */
u8 BattlePay(u16 y)
{
    u16 left;
    bool c = true;

    wr16(service_argument, y);
    if (y == 0) {
        return DONE;
    }
    left = rd16(party_money);
    left = sub16(left, rd16(service_argument), &c);
    wr16(service_place_or_rest, left);
    if (!c) {
        if (rd8(party_money + 2) == 0) {
            return FAILED;
        }
        dec8(party_money + 2);
    }
    wr16(party_money, rd16(service_place_or_rest));
    return DONE;
}
