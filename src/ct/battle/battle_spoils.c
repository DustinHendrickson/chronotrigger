/* What a battle brings: collected as the enemies fall, and told to the player at the end. */
#include "ct.h"

enum {
    NOTHING = 0xFF,
    LOOT_RECORD = 7,
    /* what there is to tell, bits of one mark */
    TELL_EXPERIENCE = 0x80,
    TELL_MONEY = 0x40,
    TELL_ITEMS = 0x20,
    TELL_POINTS = 0x10
};

/* The messages after a battle, by the numbers the display knows. */
enum message {
    MESSAGE_EXPERIENCE,
    MESSAGE_POINTS,
    MESSAGE_MONEY,
    MESSAGE_ITEM,
    MESSAGE_LEVEL,
    MESSAGE_TECHNIQUE,
    MESSAGE_PAIR_TECHNIQUE,
    MESSAGE_TRIPLE_TECHNIQUE
};

/* Puts an item in the first free of three places, once. */
static void keep_item(u32 places)
{
    u16 i;

    for (i = 0; i < 3; i++) {
        u8 item = rd8(places + i);
        if (item == 0) {
            wr8(places + i, rd8(battle_work_fifth));
            wr8(spoils_to_tell, rd8(spoils_to_tell) | TELL_ITEMS);
            return;
        }
        if (item == rd8(battle_work_fifth)) {
            return;
        }
    }
}

/*
 * @routine FD:ABA2 BattleCollectSpoils
 * WHAT IT DOES: Collects what a fallen enemy leaves: experience, money, technique points and perhaps an item.
 * HOW: His record of 7 bytes has them. An enemy with a certain mark, or one already collected, leaves
 * nothing. If the item he drops is not the one he can be robbed of, he leaves it nine times out of ten and
 * only if he still has it; if both are the same, he always leaves it. Two lists of three items each keep what
 * was left, no item twice.
 * WAITS: no.
 * Entry: the fighter's number at $0E. Exit: nothing.
 */
void BattleCollectSpoils(void)
{
    u16 who = rd16(battle_work_table);
    u16 record;
    u16 word;
    u8 kind;
    u8 item;
    bool carry;

    if (rd8(fighter_place_flags + who) & 0x40) {
        return;
    }
    kind = rd8(who_takes_part + who);
    if (kind == NOTHING) {
        return;
    }
    wr16(battle_factor_or_dividend, kind);
    wr16(battle_factor_or_divisor, LOOT_RECORD);
    (void)BattleFarMultiply(false);
    wr16(battle_work_item, rd16(battle_product_or_quotient));
    wr16(battle_work_record, (u8)(rd8(battle_work_table) - 3));
    record = rd16(battle_work_item);
    word = rd16(enemy_loot_records + record);
    wr16(spoils_experience, (u16)(word + rd16(spoils_experience)));
    word = rd16(enemy_loot_records + 2 + record);
    wr16(spoils_money, (u16)(word + rd16(spoils_money)));
    word = rd8(enemy_loot_records + 6 + record);
    carry = false;
    word = add16(word, rd16(spoils_technique_points), &carry);
    if (carry) {
        inc8(spoils_technique_points + 2);
    }
    wr16(spoils_technique_points, word);

    item = rd8(enemy_loot_records + 4 + record);
    if (item == 0) {
        return;
    }
    wr8(battle_work_fifth, item);
    if (item == rd8(enemy_loot_records + 5 + record)) {
        keep_item(spoils_items + 3);
        return;
    }
    word = rd16(battle_work_record);
    if ((rd8(loot_marks_or_member_checked + 3 + word) & 0x40) && LO(BattleFarRandom(100, 0).a) < 90) {
        keep_item(spoils_items);
    }
}

/*
 * @routine FD:B201 BattleExperienceToMoney
 * WHAT IT DOES: Turns the experience of a battle into money if a member wears the accessory for it.
 * HOW: The experience is added to the money, and the marks for the messages are changed to fit.
 * WAITS: no.
 * Entry: the count of such accessories, the spoils. Exit: nothing.
 */
void BattleExperienceToMoney(void)
{
    if (rd8(money_for_experience) != 0) {
        u16 sum = rd16(spoils_experience);
        u8 tell;
        sum = (u16)(sum + rd16(spoils_money));
        wr16(spoils_money, sum);
        wr16(spoils_experience, 0);
        tell = rd8(spoils_to_tell) & 0x7F;
        wr8(spoils_to_tell, tell | TELL_MONEY);
    }
}

/* Has the display tell one message. A's high byte goes in and comes out. */
static u8 tell(u8 high, enum message number)
{
    return HI(BattleGfxMessageEntry(W(high, number)).a);
}

/* What the whole party has won. */
static u8 tell_spoils(u8 high)
{
    u16 amount;
    u16 i;

    if (rd8(spoils_to_tell) & TELL_EXPERIENCE) {
        amount = rd16(spoils_experience);
        if (amount != 0) {
            wr16(message_number, amount);
            wr8(message_number_high, 0);
            high = tell(high, MESSAGE_EXPERIENCE);
        }
    }
    if (rd8(spoils_to_tell) & TELL_POINTS) {
        u8 top = rd8(spoils_technique_points + 2);
        amount = rd16(spoils_technique_points);
        if (amount != 0) {
            wr16(message_number, amount);
            wr8(message_number_high, top);
            high = tell(high, MESSAGE_POINTS);
        }
    }
    if (rd8(spoils_to_tell) & TELL_MONEY) {
        amount = rd16(spoils_money);
        if (amount != 0) {
            wr16(message_number, amount);
            wr8(message_number_high, 0);
            high = tell(high, MESSAGE_MONEY);
        }
    }
    if (rd8(spoils_to_tell) & TELL_ITEMS) {
        high = 0;
        for (i = 0; i < 6; i++) {
            u8 item = rd8(spoils_items + i);
            if (item != 0) {
                wr8(message_value, item);
                high = tell(high, MESSAGE_ITEM);
            }
        }
    }
    return high;
}

/* A member's new levels: one message for each. */
static u8 tell_levels(u8 high)
{
    u8 left;

    do {
        u16 member = rd16(attacker_record);
        if (!(rd8(member_level_news + member) & 0x80)) {
            break;
        }
        member = rd16(attacker_record);
        wr8(message_number, rd8(who_stands + member));
        high = tell(high, MESSAGE_LEVEL);
        member = rd16(attacker_record);
        dec8(levels_reached + member);
        left = rd8(levels_reached + member);
    } while (left != 0);
    return high;
}

/* A member's own new techniques, from his list of 8. */
static u8 tell_techniques(void)
{
    u16 member;
    u16 at;
    u8 next = (u8)(rd8(attacker_record) << 3);
    u8 high = 0;

    wr8(tech_news_place, next);
    do {
        at = W(high, rd8(tech_news_place));
        if (rd8(member_techniques_new + at) == NOTHING) {
            break;
        }
        member = rd16(attacker_record);
        wr8(message_number, rd8(who_stands + member));
        at = rd8(tech_news_place);
        wr8(message_technique, rd8(member_techniques_new + at));
        high = tell(0, MESSAGE_TECHNIQUE);
        next = (u8)(rd8(tech_news_place) + 1);
        wr8(tech_news_place, next);
    } while ((next & 0x07) != 0);
    return high;
}

/* The new techniques of pairs. */
static u8 tell_pair_techniques(void)
{
    for (;;) {
        u16 at = rd8(pair_techniques_place);
        u8 technique = rd8(pair_techniques_new + at);
        if (technique == NOTHING) {
            return 0;
        }
        wr8(message_number, technique);
        (void)tell(0, MESSAGE_PAIR_TECHNIQUE);
        wr8(pair_techniques_place, (u8)(rd8(pair_techniques_place) + 1));
    }
}

/*
 * @routine FD:AD17 BattleTellSpoils
 * WHAT IT DOES: Tells the player what a battle has brought: experience, technique points, money, items, new
 * levels and new techniques.
 * HOW: A mark says what there is to tell; each number or name goes to the place the display reads before the
 * message is asked for. An item's number goes to another place than the rest.
 * WAITS: as long as the display's messages do.
 * Entry: the spoils, the lists of what is new; A only its high byte. Exit: the carry set.
 */
bool BattleTellSpoils(u16 a)
{
    u16 member;
    u8 high = HI(a);
    u8 next;

    wr8(pair_techniques_place, 0);
    (void)tell_spoils(high);
    high = 0;
    wr16(attacker_record, 0);
    do {
        member = rd16(attacker_record);
        if (rd8(who_stands + member) != NOTHING) {
            high = tell_levels(high);
            member = rd16(attacker_record);
            if (rd8(member_tech_news + member) & 0x08) {
                high = tell_techniques();
            }
            member = rd16(attacker_record);
            if (rd8(member_tech_news + member) & 0x04) {
                high = tell_pair_techniques();
            }
            member = rd16(attacker_record);
            if (rd8(member_tech_news + member) & 0x02) {
                wr8(message_number, rd8(triple_technique_new));
                high = tell(high, MESSAGE_TRIPLE_TECHNIQUE);
            }
        }
        next = (u8)(rd8(attacker_record) + 1);
        wr8(attacker_record, next);
    } while (next < 3);
    return true;
}
