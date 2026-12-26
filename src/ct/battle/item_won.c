/* An item taken from an enemy during the battle: shown by the display, and put where it belongs. */
#include "ct.h"

enum {
    FIRST_USABLE = 0xBC,
    WEAPON_RECORD = 6,
    USABLE = 0x80
};

/*
 * @routine FD:B655 BattleWinItem
 * WHAT IT DOES: Gives the party an item in the middle of a battle.
 * HOW: Finds the place of the acting member in a list of 8 bytes for each, then goes on by the kind of the
 * item. The number is tested, but both ways lead to the same place.
 * WAITS: no.
 * Entry: the item at $06, the member who acts; the carry goes through the product. Exit: nothing.
 */
void BattleWinItem(bool c)
{
    wr16(battle_work_first, 0);
    wr16(battle_work_fighter, 0);
    wr16(battle_work_record, 0);
    wr16(battle_work_second, 0);
    wr16(battle_work_third, 0);
    wr16(battle_factor_or_dividend, rd8(turn_actor));
    wr16(battle_factor_or_divisor, 8);
    (void)BattleFarMultiply(c);
    wr16(battle_work_record, rd16(battle_product_or_quotient));
    wr8(action_failed, 0);
    BattleWinUsableItem(rd8(battle_work_item));
}

/*
 * @routine FD:B67F BattleWinWeapon
 * WHAT IT DOES: Would enter a weapon that was won, with the bit of the member who can use it.
 * HOW: As when the item menu's list is made. Nothing is known to reach it.
 * WAITS: no.
 * Entry: A the weapon, the place at $04; the carry goes through the product. Exit: nothing.
 */
void BattleWinWeapon(u16 a, bool c)
{
    u16 to = rd16(battle_work_record);
    u16 record;
    u16 i;
    u8 users;
    u8 place;

    wr8(items_picked + to, LO(a));
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, W(HI(a), WEAPON_RECORD));
    (void)BattleFarMultiply(c);
    wr16(battle_work_fighter, rd16(battle_product_or_quotient));
    record = rd16(battle_work_fighter);
    users = rd8(weapon_users + record);
    for (i = 0; !(users & 0x80); i++) {
        users = (u8)(users << 1);
        if (i == 7) {
            to = rd16(battle_work_record);
            wr8(items_picked + to, 0);
            BattleWinItemForMenu(0);
            return;
        }
    }
    place = rd8(member_place_of + i);
    if (!(place & 0x80)) {
        u8 bit = 0x80;
        for (; place != 0; place--) {
            bit >>= 1;
        }
        to = rd16(battle_work_record);
        wr8(items_picked + 4 + to, bit);
    }
    to = rd16(battle_work_record);
    wr8(items_picked + 2 + to, 0x80);
    BattleWinOneItem(0x80);
}

/*
 * @routine FD:B6CB BattleWinUsableItem
 * WHAT IT DOES: Enters an item that was won, if it can be used in battle.
 * HOW: The same tests as when the item menu's list is made. Any other item only goes to the store.
 * WAITS: no.
 * Entry: the item at $06, the place at $04; A only its high byte. Exit: nothing.
 */
void BattleWinUsableItem(u16 a)
{
    u8 item = rd8(battle_work_item);
    u8 record;
    u16 at;
    u16 to;

    if (item < FIRST_USABLE) {
        BattleWinItemForStore(a);
        return;
    }
    item = (u8)(rd8(battle_work_item) - FIRST_USABLE);
    wr16(battle_work_third, W(HI(a), item));
    record = (u8)(item << 1);
    record = (u8)(record + rd8(battle_work_third));
    wr16(battle_work_fighter, W(HI(a), record));
    at = rd16(battle_work_fighter);
    if (!(rd8(item_use_records + at) & USABLE)) {
        BattleWinItemForStore(a);
        return;
    }
    item = rd8(battle_work_item);
    to = rd16(battle_work_record);
    wr8(items_picked + to, item);
    at = rd16(battle_work_third);
    item = rd8(item_reach + at);
    to = rd16(battle_work_record);
    wr8(items_picked + 1 + to, item);
    at = rd16(battle_work_fighter);
    item = rd8(item_use_records + at) & 0x7F;
    to = rd16(battle_work_record);
    wr8(items_picked + 2 + to, item);
    BattleWinOneItem(a);
}

/*
 * @routine FD:B709 BattleWinOneItem
 * WHAT IT DOES: Writes that one of the item was won.
 * HOW: The fourth byte of the place.
 * WAITS: no.
 * Entry: the place at $04; A only its high byte. Exit: nothing.
 */
void BattleWinOneItem(u16 a)
{
    u16 to = rd16(battle_work_record);

    wr8(items_picked + 3 + to, 1);
    BattleWinItemForMenu(a);
}

/*
 * @routine FD:B710 BattleWinItemForMenu
 * WHAT IT DOES: Marks for the display that the item goes into the item menu.
 * HOW: One bit of the note on how the theft ended.
 * WAITS: no.
 * Entry: A only its high byte. Exit: nothing.
 */
void BattleWinItemForMenu(u16 a)
{
    wr8(theft_outcome, rd8(theft_outcome) | 0x02);
    BattleWinItemNotForStore(a);
}

/*
 * @routine FD:B71A BattleWinItemForStore
 * WHAT IT DOES: Has the item put in the party's store, because it cannot be used in battle.
 * HOW: Sets the mark the last step looks at.
 * WAITS: no.
 * Entry: A only its high byte. Exit: nothing.
 */
void BattleWinItemForStore(u16 a)
{
    inc8(action_failed);
    BattleWinItemDone(a);
}

/*
 * @routine FD:B71F BattleWinItemNotForStore
 * WHAT IT DOES: Keeps the item out of the store: the menu has it.
 * HOW: Clears the mark the last step looks at.
 * WAITS: no.
 * Entry: A only its high byte. Exit: nothing.
 */
void BattleWinItemNotForStore(u16 a)
{
    wr8(action_failed, 0);
    BattleWinItemDone(a);
}

/*
 * @routine FD:B722 BattleWinItemDone
 * WHAT IT DOES: Puts the item in the party's store if it was marked for it.
 * HOW: Calls the routine for that and clears the mark.
 * WAITS: no.
 * Entry: the mark, the item at $06; A only its high byte. Exit: nothing.
 */
void BattleWinItemDone(u16 a)
{
    if (rd8(action_failed) != 0) {
        BattleFarStoreItem(W(HI(a), rd8(battle_work_item)));
        wr8(action_failed, 0);
    }
}
