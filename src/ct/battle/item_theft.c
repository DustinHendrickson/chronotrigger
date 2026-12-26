/* Taking an item from an enemy in the middle of a battle. */
#include "ct.h"

enum {
    ENEMY_LOOT_RECORD = 7,
    THIEF_ACCESSORY = 0xA5,
    ITEM_SLOTS_END = 0x0500,
    MOST_OF_ITEM = 99
};

static bool multiply(u16 a, u16 b, bool carry)
{
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, b);
    return BattleMultiply(carry).c;
}

/*
 * @routine C1:E9D5 BattleStealItem
 * WHAT IT DOES: Tries to take an item from an enemy, as charming does.
 * HOW: The chance, three times as high with one accessory, against a random number below 100. When it
 * comes, the attack's added effect is run once more to decide between the two things an enemy may have on
 * him. Each can be taken once: a mark for each is cleared even when the enemy's record has no item there.
 * WAITS: no.
 * Entry: the chance in the first number, attacker and target chosen; Y's low byte goes through. Exit: the
 * first number 0 for an item taken, 254 for a miss, 255 for nothing left to take; how it ended is also noted
 * for the display.
 */
void BattleStealItem(u8 y)
{
    struct r_a16_x16_y16_c random;
    u16 attacker;
    u16 target;
    u16 loot;
    u8 left;
    u8 chance;
    u8 item;
    bool found = false;
    bool carry;

    wr8(theft_outcome, 0);
    attacker = rd16(attacker_record);
    if (rd8(fighter_accessory + attacker) == THIEF_ACCESSORY) {
        chance = (u8)(rd8(attack_number_1) << 1);
        wr8(attack_number_1, (u8)(chance + rd8(attack_number_1)));
    }
    random = BattleRandomBetween(100, 0);
    chance = rd8(attack_number_1);
    if (LO(random.a) > chance) {
        wr8(attack_number_1, 0xFE);
        wr8(theft_outcome, 0xFE);
        return;
    }

    target = rd8(struck_fighter);
    wr16(battle_work_fourth, target);
    carry = multiply(rd8(who_takes_part + target), ENEMY_LOOT_RECORD, LO(random.a) == chance);
    wr16(battle_work_third, rd16(battle_product_or_quotient));
    wr8(added_effect_kept, rd8(step_effect));
    (void)BattleRunEffect(W(HI(random.y), y), carry);

    item = 0;
    if (rd8(attack_number_3) != 0) {
        target = rd16(battle_work_fourth);
        left = rd8(loot_marks_or_member_checked + target);
        if (left & 0x80) {
            wr8(loot_marks_or_member_checked + target, left & 0x7F);
            inc8(theft_outcome);
            loot = rd16(battle_work_third);
            item = rd8(enemy_loot_records + 5 + loot);
            found = true;
        }
    }
    if (!found) {
        target = rd16(battle_work_fourth);
        left = rd8(loot_marks_or_member_checked + target);
        if (left & 0x40) {
            inc8(theft_outcome);
            wr8(loot_marks_or_member_checked + target, left & 0xBF);
            loot = rd16(battle_work_third);
            item = rd8(enemy_loot_records + 4 + loot);
        }
    }
    if (item != 0) {
        wr8(battle_work_item, item);
        BattleWinItem(true);
        wr8(attack_number_1, 0);
    } else {
        wr8(attack_number_1, 0xFF);
        wr8(theft_outcome, 0xFF);
    }
}

/*
 * @routine C1:EFD3 BattleAddItemToMenu
 * WHAT IT DOES: Adds one of an item to the list the battle's item menu shows. Nothing is known to reach it.
 * HOW: The list has 256 places of 5 bytes. If the item is in it, its count goes up, to at most 99.
 * Otherwise it goes to the first empty place; with no empty place either, to the place in Y at the entry.
 * An item that cannot be used in battle goes to the store of items instead.
 * WAITS: no.
 * Entry: the item's number at $06; Y as said. Exit: nothing.
 */
void BattleAddItemToMenu(u16 y)
{
    u16 at;
    u16 high;

    wr16(battle_work_first, 0);
    wr16(battle_work_fighter, 0);
    wr16(battle_work_record, 0);
    wr16(battle_work_second, 0);
    wr16(battle_work_third, 0);
    do {
        u8 item;
        at = rd16(battle_work_record);
        item = rd8(battle_item_list + at);
        if (item == rd8(battle_work_item)) {
            u8 count;
            at = rd16(battle_work_record);
            count = (u8)(rd8(battle_item_list + 3 + at) + 1);
            wr8(battle_item_list + 3 + at, count < MOST_OF_ITEM ? count : MOST_OF_ITEM);
            return;
        }
        if (item == 0 && rd8(battle_work_fighter) == 0) {
            y = at;
            inc8(battle_work_fighter);
        }
        at = (u16)(rd16(battle_work_record) + 5);
        wr16(battle_work_record, at);
    } while (at < ITEM_SLOTS_END);

    wr16(battle_work_record, y);
    wr8(battle_work_table, 1);
    high = BattleListItem(rd8(battle_work_item)) & 0xFF00;
    if (rd8(action_failed) != 0) {
        high |= rd8(battle_work_item);
        (void)BattleAddItem(high);
        wr8(action_failed, 0);
    }
}
