/* What the party learns from technique points after a battle: a member's own techniques, and those that two
   or three members have together. */
#include "ct.h"

enum {
    TECHNIQUE_RECORD = 11,
    NOBODY = 0xFF,
    NONE = 0xFF,
    LEARNS_NO_MORE = 0x10
};

static bool multiply(u16 a, u16 b, bool carry)
{
    wr16(battle_factor_or_dividend, a);
    wr16(battle_factor_or_divisor, b);
    return BattleMultiply(carry).c;
}

/* The bit of one party member, bit 7 for the first character. */
static void member_bit(u32 who, u32 bit)
{
    u8 character;

    wr8(battle_work_third, 0x80);
    character = rd8(who);
    if (character != NOBODY) {
        for (; character != 0; character--) {
            wr8(battle_work_third, rd8(battle_work_third) >> 1);
        }
        wr8(bit, rd8(battle_work_third));
    }
}

/* Puts the smaller of two bytes first. */
static void put_in_order(u32 first, u32 second)
{
    u8 a = rd8(first);
    if (a >= rd8(second)) {
        a = rd8(first);
        wr8(first, rd8(second));
        wr8(second, a);
    }
}

/* Three bits put together. */
static void combine(u32 a, u32 b, u32 to)
{
    u8 bits = rd8(a);
    bits |= rd8(b);
    wr8(to, bits);
}

/*
 * @routine C1:F205 BattleLearnTechniques
 * WHAT IT DOES: Gives the party the technique points of a battle and finds the techniques they bring.
 * HOW: Each member present who has not learned all takes the points for himself. Then the pairs the party
 * can form and the whole three are looked up in a list of groups; for a group that is found, the
 * techniques its members know enough for are added. What is new is left in lists for the messages.
 * WAITS: no.
 * Entry: the points of the battle, the party's records. Exit: the carry set.
 */
bool BattleLearnTechniques(void)
{
    u16 i;
    u16 word;
    u8 member;
    u8 high = 0;

    for (i = 0; i < 10; i++) {
        wr8(pair_techniques_new + i, NONE);
    }
    wr8(triple_technique_new, NONE);
    wr8(pair_techniques_place, 0);
    wr8(battle_count_in_hand, 0);
    member = 0;
    do {
        if (rd8(who_stands + W(high, member)) != NOBODY) {
            u16 record;
            wr16(tech_news_place, W(high, rd8(battle_count_in_hand) << 3));
            word = W(high, rd8(battle_count_in_hand));
            wr16(attacker_record, word);
            record = W(LO(word), HI(word)) >> 1;
            wr16(battle_work_first, record);
            high = 0;
            if (!(rd8(fighter_marks + record) & LEARNS_NO_MORE)) {
                wr8(learning_character, rd8(fighter_record + record));
                high = HI(BattleMemberTechniquePoints());
            }
        }
        inc8(battle_count_in_hand);
        member = rd8(battle_count_in_hand);
    } while (member < 3);

    BattlePartyGroups();
    wr8(battle_count_in_hand, 0);
    do {
        u16 at;
        u8 group;
        wr16(battle_work_fighter, VER(0x2778, 0x2435));
        wr8(group_in_hand, 0);
        for (;;) {
            at = rd16(battle_work_fighter);
            group = rd8(battle_data_bank + at);
            if (group == NONE) {
                break;
            }
            wr8(battle_work_second, group);
            i = rd8(battle_count_in_hand);
            group = rd8(battle_work_second);
            if (group == rd8(group_character_bits + i)) {
                break;
            }
            wr16(battle_work_fighter, (u16)(at + 5));
            inc8(group_in_hand);
        }
        if (group != NONE) {
            at = rd16(battle_work_fighter);
            if (rd8(item_entry_1 + at) != NONE) {
                word = rd8(group_in_hand);
                wr16(battle_work_first, (u16)(word + PTR(group_techs_known)));
                i = rd8(battle_count_in_hand);
                wr8(group_bits_in_hand, rd8(group_character_bits + i));
                at = rd16(battle_work_fighter);
                wr8(group_technique_number, rd8(item_entry_1 + at));
                at = rd16(battle_work_fighter);
                wr8(group_techniques_left, rd8(item_entry_2 + at));
                at = rd16(battle_work_fighter);
                wr16(battle_work_record, rd16(item_entry_3 + at));
                BattleLearnGroupTechniques();
            }
        }
        inc8(battle_count_in_hand);
        member = rd8(battle_count_in_hand);
    } while (member < 4);
    return true;
}

/*
 * @routine C1:F2DB BattlePartyGroups
 * WHAT IT DOES: Finds the groups the party can form: the three pairs and all three together.
 * HOW: Each character has a bit, the first the highest. The three bits are put in order, the smallest first,
 * and combined to four bytes.
 * WAITS: no.
 * Entry: the party's three characters, 255 for an empty place. Exit: nothing.
 */
void BattlePartyGroups(void)
{
    u8 bits;

    wr8(fighter_checked_or_character_bits, 0);
    wr8(fighter_checked_or_character_bits + 1, 0);
    wr8(walk_kept_for_answer, 0);
    member_bit(who_stands, fighter_checked_or_character_bits);
    member_bit(who_stands + 1, fighter_checked_or_character_bits + 1);
    member_bit(who_stands + 2, walk_kept_for_answer);
    put_in_order(fighter_checked_or_character_bits, fighter_checked_or_character_bits + 1);
    put_in_order(fighter_checked_or_character_bits, walk_kept_for_answer);
    put_in_order(fighter_checked_or_character_bits + 1, walk_kept_for_answer);
    combine(fighter_checked_or_character_bits, fighter_checked_or_character_bits + 1, group_character_bits);
    combine(fighter_checked_or_character_bits, walk_kept_for_answer, group_character_bits + 1);
    combine(fighter_checked_or_character_bits + 1, walk_kept_for_answer, group_character_bits + 2);
    bits = rd8(fighter_checked_or_character_bits);
    bits |= rd8(fighter_checked_or_character_bits + 1);
    bits |= rd8(walk_kept_for_answer);
    wr8(group_character_bits + 3, bits);
}

/*
 * @routine C1:F39A BattleMemberTechniquePoints
 * WHAT IT DOES: Gives one member the technique points of the battle, and with them as many techniques as they
 * are enough for.
 * HOW: The record holds how many points are still wanted for the next technique. Each time that is reached
 * the technique is learned and the rest counts for the one after it. The sum of all his points grows by the
 * points of the battle and stops at 9999999. The battle's points are as before afterwards.
 * WAITS: no.
 * Entry: the character's number and the place of his record. Exit: A only its high byte.
 */
u16 BattleMemberTechniquePoints(void)
{
    u16 member;
    u16 word;
    bool carry;

    wr16(battle_kept_number, rd16(spoils_technique_points));
    for (;;) {
        u16 cost;
        u16 at;
        u8 known;
        wr8(technique_learnt, NONE);
        BattleTryTechnique();
        if (rd8(technique_learnt) == NONE) {
            break;
        }
        word = rd8(learning_character);
        wr16(battle_work_fighter, (u16)(word + PTR(techniques_counted)));
        word = (u8)(rd8(learning_character) << 1);
        wr16(battle_work_record, (u16)(word + VER(0x276A, 0x2427)));
        member = rd16(battle_work_first);
        if (rd8(fighter_marks + member) & LEARNS_NO_MORE) {
            break;
        }
        BattleLearnTechnique(0);
        word = rd8(learning_character);
        wr16(battle_work_third, (u16)(word << 4));
        at = rd16(battle_work_fighter);
        known = (u8)(rd8(battle_work_first + at) << 1);
        at = (u16)(known + rd16(battle_work_third));
        cost = rd16(points_for_technique + at);
        member = rd16(battle_work_first);
        word = rd16(fighter_points_wanted + member);
        if (cost < word) {
            /* The rest is enough for the next one too: it becomes the points to give. */
            wr16(battle_factor_or_dividend, cost);
            wr16(spoils_technique_points, rd16(fighter_points_wanted + member));
            wr16(fighter_points_wanted + member, rd16(battle_factor_or_dividend));
        } else {
            wr16(fighter_points_wanted + member, (u16)(cost - rd16(fighter_points_wanted + member)));
        }
    }
    wr16(spoils_technique_points, rd16(battle_kept_number));

    word = rd16(spoils_technique_points);
    member = rd16(battle_work_first);
    carry = false;
    word = add16(word, rd16(fighter_technique_points + member), &carry);
    wr16(fighter_technique_points + member, word);
    if (carry) {
        inc8(fighter_technique_points + 2 + member);
    }
    member = rd16(battle_work_first);
    if (rd16(fighter_technique_points + member) >= 0x967F
        && rd8(fighter_technique_points + 2 + member) >= 0x98) {
        wr8(fighter_technique_points + member, 0x7F);
        wr8(fighter_technique_points + 1 + member, 0x96);
        wr8(fighter_technique_points + 2 + member, 0x98);
    }
    return 0;
}

/*
 * @routine C1:F45F BattleTryTechnique
 * WHAT IT DOES: Puts the points in hand toward a member's next technique and tells whether he learns it.
 * HOW: Some techniques can only be learned once the story has given the character leave; until then the
 * points do nothing for them. If the points are enough, the record keeps for the moment what is left over;
 * if not, how many are still wanted.
 * WAITS: no.
 * Entry: the character's number, the place of his record, the points. Exit: the answer in its place, 0 for
 * learned, unchanged if not.
 */
void BattleTryTechnique(void)
{
    u16 at;
    u16 word;
    u8 technique;
    bool carry;

    at = (u8)(rd8(learning_character) << 1);
    wr8(area_entry_or_evasion, rd8(first_technique_numbers + at));
    at = rd8(learning_character);
    technique = rd8(techniques_counted + at);
    carry = false;
    technique = add8(technique, rd8(area_entry_or_evasion), &carry);
    (void)multiply(technique, TECHNIQUE_RECORD, carry);
    at = rd16(battle_product_or_quotient);
    if (rd8(tech_data_records + at) & 0x80) {
        u8 bit = 1;
        for (at = rd8(learning_character); at != 0; at--) {
            bit = (u8)(bit << 1);
        }
        if (!(bit & rd8(magic_taught))) {
            return;
        }
    }
    wr8(spoils_to_tell, rd8(spoils_to_tell) | 0x10);
    at = rd16(battle_work_first);
    word = rd16(fighter_points_wanted + at);
    if (word <= rd16(spoils_technique_points)) {
        wr8(technique_learnt, 0);
        word = rd16(spoils_technique_points);
        at = rd16(battle_work_first);
        wr16(fighter_points_wanted + at, (u16)(word - rd16(fighter_points_wanted + at)));
    } else {
        word = rd16(fighter_points_wanted + at);
        wr16(fighter_points_wanted + at, (u16)(word - rd16(spoils_technique_points)));
    }
}

/*
 * @routine C1:F4DF BattleLearnTechnique
 * WHAT IT DOES: Adds the next technique to those a member knows.
 * HOW: Sets its bit in the byte of known techniques, notes it for the messages, and counts it. When the
 * count reaches the character's number of techniques, he is marked as learning no more.
 * WAITS: no.
 * Entry: the places of the member's count and of the character's table entry; A only its high byte. Exit:
 * nothing.
 */
void BattleLearnTechnique(u16 a)
{
    u16 at;
    u8 known;
    u8 technique;

    wr8(battle_work_third, 0x80);
    at = rd16(battle_work_fighter);
    for (known = rd8(battle_work_first + at); known != 0; known--) {
        wr8(battle_work_third, rd8(battle_work_third) >> 1);
    }
    at = rd16(battle_work_fighter);
    known = rd8(known_count_to_bits + at);
    wr8(known_count_to_bits + at, known | rd8(battle_work_third));
    at = rd16(attacker_record);
    wr8(member_tech_news + at, rd8(member_tech_news + at) | 0x08);
    at = W(HI(a), rd8(learning_character));
    technique = rd8(techniques_counted + at);
    technique = (u8)(technique + rd8(area_entry_or_evasion));
    at = rd16(tech_news_place);
    wr8(member_techniques_new + at, technique);
    inc8(tech_news_place);
    at = rd16(battle_work_fighter);
    known = (u8)(rd8(battle_work_first + at) + 1);
    wr8(battle_work_first + at, known);
    at = rd16(battle_work_record);
    if (known >= rd8(item_entry_1 + at)) {
        at = rd16(battle_work_first);
        wr8(fighter_marks + at, rd8(fighter_marks + at) | LEARNS_NO_MORE);
    }
}

/* Whether every member of the group knows enough techniques for the one in hand. */
static bool group_knows_enough(void)
{
    u16 at;
    u8 known;

    wr16(battle_work_table, 0);
    wr16(battle_work_fifth, 0);
    wr8(group_knows_too_little, 0);
    for (;;) {
        at = rd16(battle_work_fifth);
        known = rd8(known_by_character + at);
        if (known == NONE) {
            return true;
        }
        wr8(battle_work_table, known);
        at = rd16(battle_work_record);
        at = (u16)(at + rd16(battle_work_fifth));
        known = rd8(battle_work_table);
        if (known < rd8(battle_data_bank + at)) {
            wr8(group_knows_too_little, 0xFF);
            return false;
        }
        inc8(battle_work_fifth);
    }
}

/* Enters a new technique of a group, if the story allows it. */
static void learn_group_technique(void)
{
    u16 at;
    u8 bits;

    (void)multiply(rd8(group_technique_number), TECHNIQUE_RECORD, true);
    at = rd16(battle_product_or_quotient);
    if (rd8(tech_data_records + at) & 0x80) {
        return;
    }
    at = rd16(battle_work_first);
    bits = rd8(battle_work_first + at);
    wr8(battle_work_first + at, bits | rd8(group_technique_bit));
    if (rd8(battle_work_fifth) == 2) {
        at = rd8(pair_techniques_place);
        wr8(pair_techniques_new + at, rd8(group_technique_number));
        inc8(pair_techniques_place);
        at = rd16(attacker_record);
        wr8(member_tech_news + at, rd8(member_tech_news + at) | 0x04);
    } else if (rd8(battle_work_fifth) == 3) {
        wr8(triple_technique_new, rd8(group_technique_number));
        at = rd16(attacker_record);
        wr8(member_tech_news + at, rd8(member_tech_news + at) | 0x02);
    }
}

/*
 * @routine C1:F533 BattleLearnGroupTechniques
 * WHAT IT DOES: Finds which techniques of a group of two or three members are new.
 * HOW: First the counts of techniques of the group's members are put side by side. Each of the group's
 * techniques has three bytes, how many each member must know. One that is not known yet and for which all
 * know enough is added, unless its record keeps it back; pairs and threes are noted apart for the messages.
 * The note goes to the member who was dealt with last.
 * WAITS: no.
 * Entry: the group's bits, the place of its known techniques, its first technique, how many there are, and
 * where the needs are listed. Exit: nothing.
 */
void BattleLearnGroupTechniques(void)
{
    u16 at;
    u16 bits;
    u8 count;

    wr16(battle_work_fifth, 0);
    wr16(battle_work_sixth, 0);
    wr8(battle_work_fourth, rd8(group_bits_in_hand));
    do {
        bits = (u16)(rd8(battle_work_fourth) << 1);
        wr8(battle_work_fourth, LO(bits));
        if (bits & 0x100) {
            at = rd16(battle_work_sixth);
            count = rd8(techniques_counted + at);
            at = rd16(battle_work_fifth);
            wr8(known_by_character + at, count);
            inc8(battle_work_fifth);
        }
        inc8(battle_work_sixth);
        count = rd8(battle_work_sixth);
    } while (count < 7);
    at = rd16(battle_work_fifth);
    wr8(known_by_character + at, NONE);

    wr8(group_technique_bit, 0x80);
    do {
        at = rd16(battle_work_first);
        count = rd8(battle_work_first + at);
        count &= rd8(group_technique_bit);
        if (count == 0 && group_knows_enough()) {
            learn_group_technique();
        }
        inc8(group_technique_number);
        inc16(battle_work_record);
        inc16(battle_work_record);
        inc16(battle_work_record);
        wr8(group_technique_bit, rd8(group_technique_bit) >> 1);
        dec8(group_techniques_left);
        count = rd8(group_techniques_left);
    } while (count != 0);
}
