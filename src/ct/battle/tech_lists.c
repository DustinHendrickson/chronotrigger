/*
 * The lists of techs in the battle menu: alone, with one partner, with two; who takes part, and what it
 * costs.
 */
#include "ct.h"

enum { NONE = 0xFF, TECH_RECORD = 11, LIST_ENTRY = 7 };

/* Reads the MP one of those who take part pays. `part` is his byte in the tech's record. */
static u16 cost_of_part(u16 a, bool c, u32 part)
{
    struct r_a16_c r;
    u16 at;

    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, W(HI(a), TECH_RECORD));
    r = BattleMultiply(c);
    at = W(HI(r.a), rd8(part + rd16(battle_product_or_quotient)) & 0x7F);
    return W(HI(r.a), rd8(tech_costs + at));
}

/*
 * Enters a member's MP cost in the list, after his way of saving MP. `first`, `second` and `third` are the
 * bytes of the entry for the three places of the party.
 */
static bool enter_cost(u16 a, u8 cost, u32 first, u32 second, u32 third)
{
    u8 who = rd8(member_place_of + a);
    u32 saver = who == 0 ? member_accessories : who == 1 ? member_accessories + 1 : member_accessories + 2;
    u32 byte = who == 0 ? first : who == 1 ? second : third;
    struct r_y16_c paid = BattleSaveMp(W(HI(a), rd8(saver)), cost);
    u16 entry = rd16(battle_work_record);

    wr8(byte + entry, LO(paid.y));
    return paid.c;
}

/*
 * Writes the first bytes of a list entry: the tech, its reach and its area, with no costs yet. The places
 * given are those of the entry.
 */
static void enter_tech(u32 tech, u32 reach, u32 area)
{
    u16 at = rd16(battle_work_fighter);
    u8 v = rd8(tech_reach + 1 + at) & 0x3F;

    at = rd16(battle_work_record);
    wr8(area + at, v);
    at = rd16(battle_work_fighter);
    v = rd8(tech_reach + at);
    at = rd16(battle_work_record);
    wr8(reach + at, v);
    at = rd16(battle_work_record);
    wr8(tech + at, rd8(battle_work_second));
}

/* The three costs of an entry start as none. */
static void clear_costs(u32 first, u32 second, u32 third)
{
    u16 at = rd16(battle_work_record);

    wr8(first + at, NONE);
    wr8(second + at, NONE);
    wr8(third + at, NONE);
}

/*
 * @routine C1:C96A BattleListSingleTechs
 * WHAT IT DOES: Makes the menu's list of the techs a party member can use alone.
 * HOW: Each character has a range of tech numbers and a byte of bits for those he knows. An entry of 7 bytes
 * holds the tech, its reach, its area and what it costs. Techs he does not know leave their entry as it is.
 * WAITS: no.
 * Entry: the member in the scratch place. Exit: nothing.
 */
void BattleListSingleTechs(void)
{
    struct r_a16_c r;
    u16 at, cost;
    u8 who;

    wr16(battle_work_first, 0);
    wr16(battle_work_second, 0);
    wr16(battle_work_table, 0);
    at = rd8(battle_work_item);
    who = rd8(who_stands + at);
    if (who == NONE) {
        return;
    }
    wr8(battle_work_first, who);
    wr8(battle_work_second, rd8(character_tech_ranges + who));
    wr8(battle_work_table, rd8(character_tech_ranges + 1 + who));
    wr16(battle_work_fighter, (u16)(rd8(battle_work_second) << 1));
    at = (u16)(rd8(battle_work_item) << 1);
    wr16(battle_work_record, rd16(member_tech_list_places + at));
    at = rd16(battle_work_first);
    wr8(battle_work_fourth, rd8(techs_known + at));
    do {
        if (rd8(battle_work_fourth) & 0x80) {
            r = BattleTechCharacters(rd8(battle_work_second), false);
            enter_tech(battle_work_first, figure_page_byte, battle_work_fighter);
            clear_costs(battle_work_fighter + 1, saved_most_hit_points, battle_work_item);
            cost = BattleTechCostFirst(rd8(battle_work_second), r.c);
            BattleEnterSingleCost(rd8(tech_characters), LO(cost));
            at = rd16(battle_work_record);
            wr8(battle_work_record + at, NONE);
        }
        wr8(battle_work_fourth, (u8)(rd8(battle_work_fourth) << 1));
        wr16(battle_work_record, (u16)(rd16(battle_work_record) + LIST_ENTRY));
        inc16(battle_work_fighter);
        inc16(battle_work_fighter);
        inc8(battle_work_second);
        who = rd8(battle_work_second);
    } while (who < rd8(battle_work_table));
}

/*
 * The fighter who takes a part in the tech, or a number with bit 7 set if the character is not in the party.
 */
static u8 fighter_for(u32 part)
{
    u8 character = rd8(part);

    if (character == NONE) {
        return NONE;
    }
    return rd8(member_place_of + character);
}

/* The same, for a part that is known to be filled. */
static u8 fighter_of(u32 part)
{
    u8 character = rd8(part);

    return rd8(member_place_of + character);
}

/* Whether the member the list is for has one of the two parts of a double tech, with both in the party. */
static bool double_is_for_member(void)
{
    u8 who;

    if (fighter_for(tech_characters) & 0x80) {
        return false;
    }
    if (fighter_for(tech_characters + 1) & 0x80) {
        return false;
    }
    who = fighter_of(tech_characters);
    if (who == rd8(battle_work_item)) {
        return true;
    }
    who = fighter_of(tech_characters + 1);
    return who == rd8(battle_work_item);
}

/* The other one of two: the first, unless he is the member himself. */
static u8 other_than_member(u32 part)
{
    u8 who = fighter_of(part);

    if (who == rd8(battle_work_item)) {
        who = fighter_of(tech_characters);
    }
    return who;
}

/*
 * @routine C1:CA1A BattleListDoubleTechs
 * WHAT IT DOES: Makes the menu's list of the double techs a party member can use with those who are there.
 * HOW: Goes through all 45 of them, three to a byte of the bits for those that are known. At most six are
 * listed, with both costs and the partner's number.
 * WAITS: no.
 * Entry: the member in the scratch place. Exit: nothing.
 */
void BattleListDoubleTechs(void)
{
    enum { FIRST_DOUBLE = 0x39, AFTER_DOUBLES = 0x66, A_BYTE = 3, MOST = 6 };
    u16 at, cost;
    u8 who;
    bool c;

    wr16(battle_work_second, 0);
    wr16(battle_work_first, 0);
    wr16(battle_work_fifth, 0);
    wr16(battle_work_table, 0);
    wr16(partner_in_hand, 0);
    at = rd8(battle_work_item);
    if (rd8(who_stands + at) == NONE) {
        return;
    }
    wr8(battle_work_second, FIRST_DOUBLE);
    wr8(battle_work_table, AFTER_DOUBLES);
    wr16(battle_work_fighter, (u16)(rd8(battle_work_second) << 1));
    at = (u16)(rd8(battle_work_item) << 1);
    wr16(battle_work_record, rd16(member_tech_list_places + at));
    at = rd16(battle_work_first);
    wr8(battle_work_fourth, rd8(group_techs_known + at));
    do {
        if (rd8(battle_work_fourth) & 0x80) {
            BattleTechCharacters(rd8(battle_work_second), false);
            if (double_is_for_member()) {
                enter_tech(double_tech_entry, double_tech_entry + 1, record_armour_defence);
                clear_costs(double_tech_entry + 3, double_tech_entry + 5, record_accessory_switches);
                cost = BattleTechCostFirst(rd8(battle_work_second), true);
                c = BattleEnterDoubleCost(rd8(tech_characters), LO(cost));
                cost = BattleTechCostSecond(rd8(battle_work_second), c);
                BattleEnterDoubleCost(rd8(tech_characters + 1), LO(cost));
                who = other_than_member(tech_characters + 1) | 0xF0;
                at = rd16(battle_work_record);
                wr8(double_tech_entry + 4 + at, who);
                inc8(partner_in_hand);
                if (rd8(partner_in_hand) >= MOST) {
                    return;
                }
                wr16(battle_work_record, (u16)(rd16(battle_work_record) + LIST_ENTRY));
            }
        }
        wr8(battle_work_fourth, (u8)(rd8(battle_work_fourth) << 1));
        inc8(battle_work_second);
        inc8(battle_work_fifth);
        if (rd8(battle_work_fifth) >= A_BYTE) {
            at = (u16)(rd16(battle_work_first) + 1);
            wr16(battle_work_first, at);
            wr8(battle_work_fourth, rd8(group_techs_known + at));
            wr8(battle_work_fifth, 0);
        }
        inc16(battle_work_fighter);
        inc16(battle_work_fighter);
        wr16(battle_work_third, (u16)(rd16(battle_work_third) + 12));
        who = rd8(battle_work_second);
    } while (who < rd8(battle_work_table));
}

/*
 * @routine C1:CB48 BattleTechCostFirst
 * WHAT IT DOES: Gives the MP the first of those who use a tech pays.
 * HOW: The sixth byte of the tech's 11 names an entry in the table of costs.
 * WAITS: no.
 * Entry: A the tech; the carry goes into the product's leftover. Exit: A the cost, high byte 0.
 */
u16 BattleTechCostFirst(u16 a, bool c)
{
    return cost_of_part(a, c, tech_data_records + 5);
}

/*
 * @routine C1:CB61 BattleTechCostSecond
 * WHAT IT DOES: Gives the MP the second of those who use a tech pays.
 * HOW: As for the first, with the seventh byte.
 * WAITS: no.
 * Entry: A the tech; the carry goes into the product's leftover. Exit: A the cost, high byte 0.
 */
u16 BattleTechCostSecond(u16 a, bool c)
{
    return cost_of_part(a, c, tech_data_records + 6);
}

/*
 * @routine C1:CB7A BattleTechCostThird
 * WHAT IT DOES: Gives the MP the third of those who use a tech pays.
 * HOW: As for the first, with the eighth byte.
 * WAITS: no.
 * Entry: A the tech; the carry goes into the product's leftover. Exit: A the cost, high byte 0.
 */
u16 BattleTechCostThird(u16 a, bool c)
{
    return cost_of_part(a, c, tech_data_records + 7);
}

/*
 * @routine C1:CB93 BattleTechCharacters
 * WHAT IT DOES: Finds the characters who take part in a tech.
 * HOW: The first byte of the tech's 11 names one of the groups of three; 255 is nobody.
 * WAITS: no.
 * Entry: A the tech; the carry goes into the product's leftover. Exit: the three characters; A's high byte 0;
 * the carry of three times the group's number as a byte.
 */
struct r_a16_c BattleTechCharacters(u16 a, bool c)
{
    struct r_a16_c r;
    u16 group;
    u8 v;

    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, W(HI(a), TECH_RECORD));
    r = BattleMultiply(c);
    v = rd8(tech_data_records + rd16(battle_product_or_quotient)) & 0x7F;
    wr8(battle_product_or_quotient, v);
    group = (u16)(v << 1);
    group = (u16)(group + rd8(battle_product_or_quotient));
    r.c = group > 0xFF;
    group = W(HI(r.a), group);
    wr8(tech_characters, rd8(tech_groups + group));
    wr8(tech_characters + 1, rd8(tech_groups + 1 + group));
    v = rd8(tech_groups + 2 + group);
    wr8(tech_characters + 2, v);
    r.a = W(HI(r.a), v);
    return r;
}

/*
 * @routine C1:CBC3 BattleEnterSingleCost
 * WHAT IT DOES: Enters the cost of a tech used alone into the member's list.
 * HOW: Which byte of the entry depends on his place in the party.
 * WAITS: no.
 * Entry: A the character, y the cost. Exit: nothing.
 */
void BattleEnterSingleCost(u16 a, u8 y)
{
    enter_cost(a, y, battle_work_fighter + 1, saved_most_hit_points, battle_work_item);
}

/*
 * @routine C1:CBF6 BattleSaveMp
 * WHAT IT DOES: Lowers an MP cost for one who wears something that saves MP.
 * HOW: Accessory A2 halves it, A3 makes it a quarter, each half rounded up. With any other it stays.
 * WAITS: no.
 * Entry: A the accessory, y the cost. Exit: y the cost; carry true only for an accessory above A3.
 */
struct r_y16_c BattleSaveMp(u16 a, u16 y)
{
    enum { HALF_MP = 0xA2, QUARTER_MP = 0xA3 };
    struct r_y16_c r = { y, false };
    u8 cost = LO(y);

    if (LO(a) == HALF_MP) {
        cost = (u8)((cost >> 1) + (cost & 1));
        r.y = W(HI(a), cost);
    } else if (LO(a) == QUARTER_MP) {
        cost = (u8)((cost >> 1) + (cost & 1));
        cost = (u8)((cost >> 1) + (cost & 1));
        r.y = W(HI(a), cost);
    } else {
        r.c = LO(a) > QUARTER_MP;
    }
    return r;
}

/*
 * @routine C1:CC0B BattleEnterDoubleCost
 * WHAT IT DOES: Enters what one of two pays for a double tech into the list.
 * HOW: Which byte of the entry depends on his place in the party.
 * WAITS: no.
 * Entry: A the character, y the cost. Exit: the carry of the compare with the accessory.
 */
bool BattleEnterDoubleCost(u16 a, u8 y)
{
    return enter_cost(a, y, double_tech_entry + 3, double_tech_entry + 5, record_accessory_switches);
}

/*
 * @routine C1:CC3E BattleEnterTripleCost
 * WHAT IT DOES: Enters what one of three pays for a triple tech into the list.
 * HOW: Which byte of the entry depends on his place in the party.
 * WAITS: no.
 * Entry: A the character, y the cost. Exit: the carry of the compare with the accessory.
 */
bool BattleEnterTripleCost(u16 a, u8 y)
{
    return enter_cost(a, y, triple_tech_entry + 3, triple_tech_entry + 5, triple_tech_entry + 6);
}

/*
 * @routine C1:CC71 BattlePayMp
 * WHAT IT DOES: Takes the MP for a tech from one of those who use it.
 * HOW: The cost is lowered by what he wears. Nobody checks here that he has as much.
 * WAITS: no.
 * Entry: A the character, or 255 for nobody; y the cost. Exit: A's high byte as it was for nobody, else 0;
 * the carry false if more was taken than there was.
 */
struct r_a16_c BattlePayMp(u16 a, u8 y)
{
    struct r_a16_c r = { a, true };
    u32 saver, mp;
    u16 left;
    u8 who;

    if (LO(a) == NONE) {
        return r;
    }
    who = rd8(member_place_of + a);
    saver = who == 0 ? member_accessories : who == 1 ? member_accessories + 1 : member_accessories + 2;
    mp = who == 0 ? fighter_mp : who == 1 ? second_member_mp : third_member_mp;
    y = LO(BattleSaveMp(W(HI(a), rd8(saver)), y).y);
    wr16(battle_work_table, W(HI(a), y));
    left = rd16(mp);
    left = sub16(left, rd16(battle_work_table), &r.c);
    wr16(mp, left);
    r.a = 0;
    return r;
}

/* Whether all three who take part in a triple tech are in the party. */
static bool triple_is_for_party(void)
{
    if (fighter_for(tech_characters) & 0x80) {
        return false;
    }
    if (fighter_for(tech_characters + 1) & 0x80) {
        return false;
    }
    return !(fighter_for(tech_characters + 2) & 0x80);
}

/*
 * @routine C1:CCCB BattleListTripleTechs
 * WHAT IT DOES: Finds the one triple tech the party can use and puts it into the member's list.
 * HOW: Goes through all 15 of them until the first whose three characters are all there and that is known.
 * Its three costs are entered, and the two partners in the halves of one byte.
 * WAITS: no.
 * Entry: the member in the scratch place. Exit: nothing.
 */
void BattleListTripleTechs(void)
{
    enum { FIRST_TRIPLE = 0x66, AFTER_TRIPLES = 0x75 };
    u16 at, cost;
    u8 who;
    bool c;

    wr16(battle_work_second, 0);
    wr16(battle_work_table, 0);
    wr16(battle_work_first, 0);
    wr16(battle_work_fifth, 0);
    wr16(partner_in_hand, 0);
    at = rd8(battle_work_item);
    if (rd8(who_stands + at) == NONE) {
        return;
    }
    wr8(battle_work_second, FIRST_TRIPLE);
    wr8(battle_work_table, AFTER_TRIPLES);
    wr16(battle_work_fighter, (u16)(rd8(battle_work_second) << 1));
    at = (u16)(rd8(battle_work_item) << 1);
    wr16(battle_work_record, rd16(member_tech_list_places + at));
    at = rd16(battle_work_first);
    wr8(battle_work_fourth, rd8(group_techs_known + 15 + at));
    do {
        if (rd8(battle_work_fourth) & 0x80) {
            BattleTechCharacters(rd8(battle_work_second), false);
            if (triple_is_for_party()) {
                enter_tech(triple_tech_entry, triple_tech_entry + 1, triple_tech_entry + 2);
                clear_costs(triple_tech_entry + 3, triple_tech_entry + 5, triple_tech_entry + 6);
                cost = BattleTechCostFirst(rd8(battle_work_second), false);
                c = BattleEnterTripleCost(rd8(tech_characters), LO(cost));
                cost = BattleTechCostSecond(rd8(battle_work_second), c);
                c = BattleEnterTripleCost(rd8(tech_characters + 1), LO(cost));
                cost = BattleTechCostThird(rd8(battle_work_second), c);
                BattleEnterTripleCost(rd8(tech_characters + 2), LO(cost));
                who = other_than_member(tech_characters + 2);
                wr8(battle_work_first, (u8)(who << 4));
                who = other_than_member(tech_characters + 1);
                who |= rd8(battle_work_first);
                at = rd16(battle_work_record);
                wr8(triple_tech_entry + 4 + at, who);
                return;
            }
        }
        inc16(battle_work_fighter);
        inc16(battle_work_fighter);
        inc8(battle_work_second);
        inc8(battle_work_fifth);
        if (rd8(battle_work_fifth) >= 1) {
            at = (u16)(rd16(battle_work_first) + 1);
            wr16(battle_work_first, at);
            wr8(battle_work_fourth, rd8(group_techs_known + 15 + at));
            wr8(battle_work_fifth, 0);
        }
        who = rd8(battle_work_second);
    } while (who < rd8(battle_work_table));
}
